#include "GradientsGTM.hh"

// C++ Headers
#include <format>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <limits>
#include <utility>

#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataEnvironment.hh>
#include <EnergyPlus/InputProcessing/InputProcessor.hh>
#include <EnergyPlus/GroundTemperatureModeling/KusudaAchenbachGroundTemperatureModel.hh>
#include <EnergyPlus/UtilityRoutines.hh>

namespace EnergyPlus {
namespace GroundTemp {

std::unique_ptr<BaseGroundTempsModel> GradientsGTM::factory(
    EnergyPlusData &state,
    std::string const &objectName)
{
        auto model = std::make_unique<GradientsGTM>();

    auto const &epJSON = state.dataInputProcessing->inputProcessor->epJSON;

    auto it = epJSON.find("Site:GroundTemperature:Undisturbed:GradientSegments");
    if (it != epJSON.end()) {
        for (auto const &item : it.value().items()) {
            if (Util::makeUPPER(item.key()) == Util::makeUPPER(objectName)) {
                model->parseGradientSegments(state, item.value());
                break;
            }
        }
    }

    // Instantiate the paired KusudaAchenbach model (if present) so that
    // getHybridFarfieldTemp* can blend with a real seasonal temperature.
    auto kusudaIt = epJSON.find("Site:GroundTemperature:Undisturbed:KusudaAchenbach");
    if (kusudaIt != epJSON.end() && !kusudaIt.value().empty()) {
        std::string kusudaName = kusudaIt.value().begin().key();
        GroundTemp::GetGroundTempModelAndInit(
            state,
            GroundTemp::ModelType::Kusuda,
            Util::makeUPPER(kusudaName));
    }

    return model;
}

void GradientsGTM::parseGradientSegments(EnergyPlusData &state, nlohmann::json const &object)
{
    // Paired-extensible IDD layout:
    //   upper_depth_1: first upper boundary (fixed field)
    //   segments: [{lower_depth, gradient}, ...]
    // Each subsequent upper boundary is the preceding lower boundary.
    // Flat lower_depth_N/gradient_N fields are supported only for direct
    // parser callers; this does not add a flat epJSON schema representation.
    idfSegments_.clear();
    segments_.clear();
    transitionDepth = 15.0;
    blendWidth = 5.0;
    referenceTemp = 15.0;

    bool errorsFound = false;
    auto error = [&](std::string const &message) {
        ShowSevereError(state, "GradientsGTM: " + message);
        errorsFound = true;
    };
    auto finishWithError = [&]() {
        ShowFatalError(state, "GradientsGTM: Invalid paired-segment input; no ground-temperature profile was initialized.");
    };
    if (!object.is_object()) {
        error("Expected an object containing Number of Segments, Upper Depth 1 and lower-depth/gradient pairs.");
        finishWithError();
        return;
    }

    auto readReal = [&](nlohmann::json const &container, std::string const &key, Real64 defaultValue, bool required) -> Real64 {
        auto it = container.find(key);
        if (it == container.end()) {
            if (required) error("Missing required field '" + key + "'.");
            return defaultValue;
        }
        if (!it->is_number()) {
            error("Field '" + key + "' must be numeric.");
            return defaultValue;
        }
        Real64 value = it->get<Real64>();
        if (!std::isfinite(value)) {
            error("Field '" + key + "' must be finite.");
            return defaultValue;
        }
        return value;
    };

    int expectedSegments = 0;
    auto numberIt = object.find("number_of_segments");
    if (numberIt == object.end() || !numberIt->is_number()) {
        error("Number of Segments is required and must be an integer of at least 1.");
    } else {
        Real64 number = numberIt->get<Real64>();
        if (!std::isfinite(number) || number < 1.0 || number > static_cast<Real64>(std::numeric_limits<int>::max()) ||
            std::floor(number) != number) {
            error("Number of Segments must be a whole number within the supported positive integer range.");
        } else {
            expectedSegments = static_cast<int>(number);
        }
    }

    transitionDepth = readReal(object, "transition_depth", 15.0, false);
    blendWidth = readReal(object, "blend_width", 5.0, false);
    referenceTemp = readReal(object, "reference_temperature", 15.0, false);
    if (blendWidth < 0.0) error("Blend Width must not be negative.");
    Real64 upper = readReal(object, "upper_depth_1", 0.0, true);
    if (upper < 0.0) error("Upper Depth 1 must not be negative.");

    // Do not silently accept an old triplet object and discard its boundaries.
    for (auto const &item : object.items()) {
        std::string const &key = item.key();
        if (key.rfind("upper_depth_", 0) == 0 && key != "upper_depth_1") {
            error("Legacy field '" + key + "' is not supported by the paired layout. Remove repeated upper depths only after checking continuity.");
        }
    }

    std::vector<GradientSegment> parsedSegments;
    auto appendPair = [&](nlohmann::json const &pair, std::string const &lowerKey, std::string const &gradientKey) {
        if (!pair.is_object()) {
            error("Each segment must be an object containing lower_depth and gradient.");
            return;
        }
        if (pair.contains("upper_depth")) {
            error("Legacy per-segment upper_depth is not supported. Supply Upper Depth 1 once, outside the segments array.");
        }
        Real64 lower = readReal(pair, lowerKey, upper, true);
        Real64 gradient = readReal(pair, gradientKey, 0.0, true);
        if (lower <= upper) {
            error("Each lower depth must be greater than the preceding boundary (segment " + std::to_string(parsedSegments.size() + 1) + ").");
        }
        parsedSegments.push_back({upper, lower, gradient});
        upper = lower;
    };

    auto segmentsIt = object.find("segments");
    if (segmentsIt != object.end()) {
        if (!segmentsIt->is_array()) {
            error("The 'segments' field must be an array of lower-depth/gradient pairs.");
        } else {
            for (auto const &pair : *segmentsIt) appendPair(pair, "lower_depth", "gradient");
        }
        for (auto const &item : object.items()) {
            if (item.key().rfind("lower_depth_", 0) == 0 || item.key().rfind("gradient_", 0) == 0) {
                error("Do not mix a segments array with flat segment fields.");
            }
        }
    } else {
        // Walk the actual contiguous pair fields rather than allocating from
        // an untrusted declared count. Extra/missing pairs are rejected below.
        for (int i = 1;; ++i) {
            std::string const suffix = std::to_string(i);
            std::string const lowerKey = "lower_depth_" + suffix;
            std::string const gradientKey = "gradient_" + suffix;
            if (!object.contains(lowerKey) && !object.contains(gradientKey)) break;
            appendPair(object, lowerKey, gradientKey);
        }
        // Detect nonconsecutive fields that would otherwise be ignored.
        for (auto const &item : object.items()) {
            std::string const &key = item.key();
            for (std::string const &prefix : {std::string("lower_depth_"), std::string("gradient_")}) {
                if (key.rfind(prefix, 0) != 0) continue;
                bool recognized = false;
                for (std::size_t i = 1; i <= parsedSegments.size(); ++i) {
                    if (key == prefix + std::to_string(i)) {
                        recognized = true;
                        break;
                    }
                }
                if (!recognized) error("Nonconsecutive or invalid flat field '" + key + "'.");
            }
        }
    }

    if (parsedSegments.empty()) error("No lower-depth/gradient pairs were supplied.");
    if (expectedSegments > 0 && static_cast<std::size_t>(expectedSegments) != parsedSegments.size()) {
        error("Declared Number of Segments (" + std::to_string(expectedSegments) + ") does not match parsed pair count (" +
              std::to_string(parsedSegments.size()) + ").");
    }
    if (errorsFound) {
        finishWithError();
        return;
    }
    idfSegments_ = std::move(parsedSegments);
}

void GradientsGTM::initialize(EnergyPlusData &state,
                              const std::vector<GradientSegment> &idfSegments,
                              Real64 H)
{
    idfSegments_.clear();
    for (const auto &s : idfSegments) {
        idfSegments_.push_back(s);
    }
    setBoreholeDepth(state, H);
}

void GradientsGTM::setBoreholeDepth(EnergyPlusData &state, Real64 H)
{
    boreholeDepth = H;

    segments_.clear();
    for (const auto &s : idfSegments_) {
        segments_.push_back(s);
    }
    std::sort(segments_.begin(), segments_.end(),
              [](const GradientSegment &a, const GradientSegment &b) {
                  return a.upperDepth < b.upperDepth;
              });


    // --- Check that the deepest segment reaches the borehole bottom ---
    if (!segments_.empty() && H > 0.0) {
        Real64 const lastLower = segments_.back().lowerDepth;
        if (lastLower < H - 0.5) {
            ShowWarningError(state,
                "GradientsGTM: The deepest gradient segment ends above the borehole bottom.");
             ShowContinueError(state,
                "  Borehole length H = " + std::to_string(H) +
                " m; last segment lower depth = " + std::to_string(lastLower) + " m.");           
            ShowContinueError(state,
                "  The final segment's gradient will be extrapolated below its lower depth.");
        } else if (lastLower > H + 0.5) {
            ShowWarningError(state,
                "GradientsGTM: The deepest gradient segment extends below the borehole bottom.");
             ShowContinueError(state,
                 "  Borehole length H = " + std::to_string(H) +
                " m; last segment lower depth = " + std::to_string(lastLower) + " m.");
 ShowContinueError(state,
                "  This is permitted but may indicate a data-entry mistake.");
        }
    }
}

Real64 GradientsGTM::segmentTemperatureAt(Real64 depth) const
{  
if (segments_.empty()) {
        return referenceTemp;
    }

    Real64 T = referenceTemp;
    Real64 zRef = segments_.front().upperDepth;

    if (depth < zRef) {
        return referenceTemp + segments_.front().gradient * (depth - zRef);
    }

    for (const auto &seg : segments_) {
        if (depth < seg.upperDepth) break;
        Real64 zTop    = seg.upperDepth;
        Real64 zBottom = seg.lowerDepth;
        Real64 zEff    = std::min(depth, zBottom);
        if (zEff > zTop) {
            T += seg.gradient * (zEff - zTop);
        }
        if (depth <= zBottom) {
            return T;
        }
    }

    const auto &last = segments_.back();
    T += last.gradient * (depth - last.lowerDepth);
    return T;
}

Real64 GradientsGTM::blendWeight(Real64 depth) const
{
    Real64 low  = transitionDepth - blendWidth / 2.0;
    Real64 high = transitionDepth + blendWidth / 2.0;
    if (depth <= low)  return 0.0;
    if (depth >= high) return 1.0;
    Real64 w = (depth - low) / (high - low);
    return std::clamp(w, 0.0, 1.0);
}

Real64 GradientsGTM::getHybridFarfieldTempAtTime(EnergyPlusData &state,
                                                 Real64 timeInSeconds,
                                                 Real64 depth) const
{
    Real64 kaTemp = referenceTemp;
    if (state.dataGrndTempModelMgr) {
        for (const auto &m : state.dataGrndTempModelMgr->groundTempModels) {
            if (m && m != this && m->modelType == ModelType::Kusuda) {
                kaTemp = m->getGroundTempAtTimeInSeconds(state, depth, timeInSeconds);
                break;
            }
        }
    }

    Real64 gradTemp = segmentTemperatureAt(depth);
    Real64 w = blendWeight(depth);

    // --- START OF DEBUG BLOCK ---
    if (state.dataGlobal && state.dataGlobal->HourOfDay == 12 && state.dataGlobal->TimeStep == 1) {
        std::vector<Real64> depths = {1.0, 12.5, 15.0, 17.5, 26.0, 51.0, 76.0, 101.0};
        std::ostringstream debugMsg;
        debugMsg << "GTM DEBUG Day:" << state.dataEnvrn->DayOfYear 
                 << " | RefT:" << referenceTemp 
                 << " | TransD:" << transitionDepth 
                 << " | BlendW:" << blendWidth
                 << " | NumSegments:" << segments_.size() << " | ";
        
        for (Real64 z : depths) {
            Real64 kaT = referenceTemp;
            if (state.dataGrndTempModelMgr) {
                for (const auto &m : state.dataGrndTempModelMgr->groundTempModels) {
                    if (m && m != this && m->modelType == ModelType::Kusuda) {
                        kaT = m->getGroundTempAtTimeInSeconds(state, z, timeInSeconds);
                        break;
                    }
                }
            }
            Real64 gradT = segmentTemperatureAt(z);
            Real64 weight = blendWeight(z);
            Real64 finalT = (1.0 - weight) * kaT + weight * gradT;
            
            debugMsg << std::fixed << std::setprecision(2) 
                     << " " << z << "m:" << finalT << "C (K:" << kaT << ", G:" << gradT << ", W:" << std::setprecision(1) << weight << ") |";
        }
      //  ShowWarningError(state, debugMsg.str());
    }
    // --- END OF DEBUG BLOCK ---

    return (1.0 - w) * kaTemp + w * gradTemp; 
 }

Real64 GradientsGTM::getHybridFarfieldTemp(EnergyPlusData &state,
                                           int month,
                                           Real64 depth) const
{
    Real64 kaTemp = referenceTemp;
    if (state.dataGrndTempModelMgr) {
        for (const auto &m : state.dataGrndTempModelMgr->groundTempModels) {
            if (m && m != this && m->modelType == ModelType::Kusuda) {
                kaTemp = m->getGroundTempAtTimeInMonths(state, depth, month);
                break;
            }
        }
    }

    Real64 gradTemp = segmentTemperatureAt(depth);
    Real64 w = blendWeight(depth);
    return (1.0 - w) * kaTemp + w * gradTemp;
}

Real64 GradientsGTM::getGroundTemp(EnergyPlusData &state)
{
    Real64 depth = (boreholeDepth > 0.0) ? (boreholeDepth / 2.0) : 0.0;
    int month = 1;
    if (state.dataEnvrn) month = state.dataEnvrn->Month;
    return getHybridFarfieldTemp(state, month, depth);
}

Real64 GradientsGTM::getGroundTempAtTimeInSeconds(EnergyPlusData &state,
                                                  Real64 depth,
                                                  Real64 timeInSeconds)
{
    return getHybridFarfieldTempAtTime(state, timeInSeconds, depth);
}

Real64 GradientsGTM::getGroundTempAtTimeInMonths(EnergyPlusData &state,
                                                 Real64 depth,
                                                 int month)
{
    return getHybridFarfieldTemp(state, month, depth);
}
void GradientsGTM::setSurfaceTemperature(Real64 T_surface)
{
    referenceTemp = T_surface;
}

void GradientsGTM::setVerticalGradient(Real64 gradient)
{
    uniformGradient = gradient;
}

void GradientsGTM::initializeSegments(EnergyPlusData &state)
{
    if (uniformGradient != 0.0) {
        idfSegments_.clear();
        GradientSegment seg;
        seg.upperDepth = 0.0;
        seg.lowerDepth = 200.0;
        seg.gradient = uniformGradient;
        idfSegments_.push_back(seg);
    }
    if (boreholeDepth > 0.0) {
        initialize(state, idfSegments_, boreholeDepth);
    }
}

} // namespace GroundTemp
} // namespace EnergyPlus