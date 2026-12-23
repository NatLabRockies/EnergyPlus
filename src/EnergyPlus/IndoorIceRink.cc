// EnergyPlus, Copyright (c) 1996-present, The Board of Trustees of the University of Illinois,
// The Regents of the University of California, through Lawrence Berkeley National Laboratory
// (subject to receipt of any required approvals from the U.S. Dept. of Energy), Oak Ridge
// National Laboratory, managed by UT-Battelle, Alliance for Energy Innovation, LLC, and other
// contributors. All rights reserved.
//
// NOTICE: This Software was developed under funding from the U.S. Department of Energy and the
// U.S. Government consequently retains certain rights. As such, the U.S. Government has been
// granted for itself and others acting on its behalf a paid-up, nonexclusive, irrevocable,
// worldwide license in the Software to reproduce, distribute copies to the public, prepare
// derivative works, and perform publicly and display publicly, and to permit others to do so.
//
// Redistribution and use in source and binary forms, with or without modification, are permitted
// provided that the following conditions are met:
//
// (1) Redistributions of source code must retain the above copyright notice, this list of
//     conditions and the following disclaimer.
//
// (2) Redistributions in binary form must reproduce the above copyright notice, this list of
//     conditions and the following disclaimer in the documentation and/or other materials
//     provided with the distribution.
//
// (3) Neither the name of the University of California, Lawrence Berkeley National Laboratory,
//     the University of Illinois, U.S. Dept. of Energy nor the names of its contributors may be
//     used to endorse or promote products derived from this software without specific prior
//     written permission.
//
// (4) Use of EnergyPlus(TM) Name. If Licensee (i) distributes the software in stand-alone form
//     without changes from the version obtained under this License, or (ii) Licensee makes a
//     reference solely to the software portion of its product, Licensee must refer to the
//     software as "EnergyPlus version X" software, where "X" is the version number Licensee
//     obtained under this License and may not use a different name for the software. Except as
//     specifically required in this Section (4), Licensee shall not use in a company name, a
//     product name, in advertising, publicity, or other promotional activities any name, trade
//     name, trademark, logo, or other designation of "EnergyPlus", "E+", "e+" or confusingly
//     similar designation, without the U.S. Department of Energy's prior written consent.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR
// IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY
// AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
// CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
// CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
// OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
// POSSIBILITY OF SUCH DAMAGE.

// C++ Headers
#include <algorithm>
#include <cmath>
#include <format>
#include <string>
#include <string_view>

// ObjexxFCL Headers
#include <ObjexxFCL/Fmath.hh>

// EnergyPlus Headers
#include <EnergyPlus/Autosizing/Base.hh>
#include <EnergyPlus/BranchNodeConnections.hh>
#include <EnergyPlus/Construction.hh>
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataEnvironment.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/DataHVACGlobals.hh>
#include <EnergyPlus/DataHeatBalFanSys.hh>
#include <EnergyPlus/DataHeatBalSurface.hh>
#include <EnergyPlus/DataHeatBalance.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/DataSizing.hh>
#include <EnergyPlus/DataSurfaces.hh>
#include <EnergyPlus/FluidProperties.hh>
#include <EnergyPlus/General.hh>
#include <EnergyPlus/HeatBalanceSurfaceManager.hh>
#include <EnergyPlus/IndoorIceRink.hh>
#include <EnergyPlus/InputProcessing/InputProcessor.hh>
#include <EnergyPlus/Material.hh>
#include <EnergyPlus/NodeInputManager.hh>
#include <EnergyPlus/OutputProcessor.hh>
#include <EnergyPlus/Plant/DataPlant.hh>
#include <EnergyPlus/PlantUtilities.hh>
#include <EnergyPlus/Psychrometrics.hh>
#include <EnergyPlus/ScheduleManager.hh>
#include <EnergyPlus/UtilityRoutines.hh>
#include <EnergyPlus/ZoneTempPredictorCorrector.hh>

namespace EnergyPlus::IndoorIceRink {

static constexpr std::string_view objectType("IceRink:Indoor");

Real64 pipeNusseltNumber(Real64 const reynolds, Real64 const prandtl, Real64 const diameterOverLength)
{
    static constexpr Real64 laminarLimit = 2300.0;
    static constexpr Real64 turbulentLimit = 4000.0;

    // Hausen (1943): laminar flow with a developing temperature profile
    auto laminar = [&](Real64 const re) {
        Real64 const graetz = re * prandtl * diameterOverLength;
        return 3.66 + 0.0668 * graetz / (1.0 + 0.04 * std::pow(graetz, 2.0 / 3.0));
    };

    // Gnielinski (1976)
    auto turbulent = [&](Real64 const re) {
        Real64 const frictionOver8 = 0.125 / pow_2(0.79 * std::log(re) - 1.64);
        return frictionOver8 * (re - 1000.0) * prandtl / (1.0 + 12.7 * std::sqrt(frictionOver8) * (std::pow(prandtl, 2.0 / 3.0) - 1.0));
    };

    if (reynolds <= laminarLimit) {
        return laminar(reynolds);
    }
    if (reynolds >= turbulentLimit) {
        return turbulent(reynolds);
    }
    // Gnielinski (2013): linear interpolation in the transition region
    Real64 const turbulentFraction = (reynolds - laminarLimit) / (turbulentLimit - laminarLimit);
    return (1.0 - turbulentFraction) * laminar(laminarLimit) + turbulentFraction * turbulent(turbulentLimit);
}

Real64 pipeRowResistance(Real64 const pipeSpacing, Real64 const pipeOutsideDiameter, Real64 const conductivity, Real64 const pipeResistance)
{
    // The logarithm is the resistance of a row of line sinks (Koschenz and Lehmann 2000, ISO 11855-2). Those references limit it to pipe diameters
    // below 0.2 times the spacing, and rinks have larger pipes. The second term is the first-order multipole of a row of pipes that takes heat from
    // one side. Together they are within 0.3% of a two-dimensional solution for diameters up to 0.4 times the spacing.
    Real64 const twoPiK = 2.0 * Constant::Pi * conductivity;
    Real64 const beta = twoPiK * pipeResistance;
    Real64 const dipole = (1.0 - beta) / (1.0 + beta) * pow_2(Constant::PiOvr2 * pipeOutsideDiameter / pipeSpacing);
    return (std::log(pipeSpacing / (Constant::Pi * pipeOutsideDiameter)) - dipole / (1.0 + dipole / 3.0)) / twoPiK;
}

Real64 pipeExchangeConductance(Real64 const capacityFlux, Real64 const exchangeResistance, Real64 const coverResistance)
{
    static constexpr Real64 minResistance = 1.0e-4; // Only reached at flow rates far above the range of ice rinks [m2-K/W]

    if (capacityFlux <= 0.0) {
        return 0.0;
    }
    // Along the pipe, the temperature of the fluid approaches the ice surface temperature (Koschenz and Lehmann 2000)
    Real64 const effectiveness = -std::expm1(-1.0 / (capacityFlux * (exchangeResistance + coverResistance)));
    return 1.0 / std::max(1.0 / (capacityFlux * effectiveness) - coverResistance, minResistance);
}

FloorSolution solveFloor(EnergyPlusData &state, FloorResponse const &floor, PipeExchange const &pipes, SurfaceWater const &water)
{
    static constexpr std::string_view routineName("IceRink:Indoor solveFloor");

    // Eliminate the pipe level temperature. The source and the ice surface temperature then depend on the film only.
    Real64 const pipeFactor = 1.0 / (1.0 + pipes.conductance * floor.pipeLevel.perSource);
    Real64 const sourceConstant = pipeFactor * (pipes.fixedFlux + pipes.conductance * (pipes.fluidTemp - floor.pipeLevel.constant));
    Real64 const sourcePerFilm = -pipeFactor * pipes.conductance * floor.pipeLevel.perFilm;
    Real64 const surfaceConstant = floor.iceSurface.at(sourceConstant, 0.0);
    Real64 const surfacePerFilm = floor.iceSurface.perFilm + floor.iceSurface.perSource * sourcePerFilm;

    FloorSolution solution;

    if (!water.icePresent) {
        solution.iceSurfaceTemp = surfaceConstant;
        solution.liquidMass = water.liquidMax; // The next season starts with freezing the ice sheet
    } else {
        Real64 const vaporEnthalpy = Psychrometrics::PsyHgAirFnWTdb(water.airHumRat, water.airTemp);
        Real64 const floodHeatFlux = water.floodRate * waterSpecificHeat * water.floodTemp;

        // Heat fluxes when all of the water at the surface has the same phase. This water has an enthalpy of enthalpyAt0C + specificHeat *
        // temperature. The liquid water of waterRate and the vapor reach that enthalpy, and otherFlux is independent of the temperature.
        auto setSinglePhase = [&](Real64 const enthalpyAt0C, Real64 const specificHeat, Real64 const waterRate, Real64 const otherFlux) {
            static constexpr Real64 gasConstant = 461.52; // Water vapor [J/kg-K]
            Real64 const enthalpy = enthalpyAt0C + specificHeat * solution.iceSurfaceTemp;
            solution.surfaceHumRat = Psychrometrics::PsyWFnTdbRhPb(state, solution.iceSurfaceTemp, 1.0, state.dataEnvrn->OutBaroPress, routineName);
            solution.vaporRate = water.vaporConductance * (water.airHumRat - solution.surfaceHumRat);
            solution.vaporHeatFlux = solution.vaporRate * (vaporEnthalpy - enthalpy);
            solution.filmFlux = otherFlux - waterRate * enthalpy + solution.vaporHeatFlux;
            // Change of the film heat flux with the temperature; the Clausius-Clapeyron equation gives the change of the humidity ratio
            Real64 const humRatSlope =
                solution.surfaceHumRat * (vaporEnthalpy - enthalpy) / (gasConstant * pow_2(solution.iceSurfaceTemp + Constant::Kelvin));
            return -specificHeat * (waterRate + solution.vaporRate) - water.vaporConductance * humRatSlope * (vaporEnthalpy - enthalpy);
        };

        // Newton iteration for the surface temperature. The film heat flux decreases smoothly with the temperature, so it always converges.
        auto solveSinglePhase = [&](Real64 const enthalpyAt0C, Real64 const specificHeat, Real64 const waterRate, Real64 const otherFlux) {
            static constexpr Real64 tolerance = 1.0e-6; // [K]
            static constexpr int maxIterations = 30;
            for (int iteration = 1; iteration <= maxIterations; ++iteration) {
                Real64 const filmSlope = setSinglePhase(enthalpyAt0C, specificHeat, waterRate, otherFlux);
                Real64 const change =
                    (surfaceConstant + surfacePerFilm * solution.filmFlux - solution.iceSurfaceTemp) / (1.0 - surfacePerFilm * filmSlope);
                if (std::abs(change) < tolerance) {
                    break;
                }
                solution.iceSurfaceTemp += change;
            }
        };

        // All of the liquid water freezes in this time step if the surface is then below 0 C
        Real64 const allLiquidRate = water.liquidStart / water.timeStep + water.floodRate;
        solution.freezingRate = allLiquidRate;
        setSinglePhase(-heatOfFusion, iceSpecificHeat, allLiquidRate, floodHeatFlux);
        if (surfaceConstant + surfacePerFilm * solution.filmFlux <= 0.0) {
            solveSinglePhase(-heatOfFusion, iceSpecificHeat, allLiquidRate, floodHeatFlux);
        } else {
            // Water and ice are both present, so the surface is at 0 C. The remaining heat flux freezes water or melts ice.
            solution.vaporHeatFlux = solution.vaporRate * vaporEnthalpy;
            solution.filmFlux = -surfaceConstant / surfacePerFilm;
            solution.freezingRate = (solution.filmFlux - floodHeatFlux - solution.vaporHeatFlux) / heatOfFusion;
            solution.liquidMass = water.liquidStart + water.timeStep * (water.floodRate + solution.vaporRate - solution.freezingRate);
            if (solution.liquidMass > water.liquidMax) {
                // All of the ice melts, and the water that does not fit on the rink runs off
                solution.liquidMass = water.liquidMax;
                solution.freezingRate = std::min(0.0, (water.liquidStart - water.liquidMax) / water.timeStep);
                solveSinglePhase(0.0, waterSpecificHeat, water.floodRate, floodHeatFlux + solution.freezingRate * heatOfFusion);
            }
        }
    }

    solution.sourceFlux = sourceConstant + sourcePerFilm * solution.filmFlux;
    solution.pipeLevelTemp = floor.pipeLevel.at(solution.sourceFlux, solution.filmFlux);
    solution.surfaceFlux = floor.surfaceFlux.at(solution.sourceFlux, solution.filmFlux);
    return solution;
}

void ZoneTimeStepAverage::add(EnergyPlusData const &state, Real64 const value)
{
    Real64 const timeStepZone = state.dataGlobal->TimeStepZone;
    Real64 const timeStepSys = state.dataHVACGlobal->TimeStepSys;
    if (this->lastSysTimeElapsed == state.dataHVACGlobal->SysTimeElapsed) {
        // Same system time step as the last call: replace its contribution
        this->average -= this->lastValue * this->lastTimeStepSys / timeStepZone;
    }
    this->average += value * timeStepSys / timeStepZone;
    this->lastValue = value;
    this->lastSysTimeElapsed = state.dataHVACGlobal->SysTimeElapsed;
    this->lastTimeStepSys = timeStepSys;
}

static ZoneTempPredictorCorrector::ZoneSpaceHeatBalanceData const &getAirState(EnergyPlusData const &state, IceRinkData const &rink)
{
    auto const &predictorCorrector = *state.dataZoneTempPredictorCorrector;
    return state.dataHeatBal->doSpaceHeatBalance
               ? static_cast<ZoneTempPredictorCorrector::ZoneSpaceHeatBalanceData const &>(predictorCorrector.spaceHeatBalance(rink.spaceNum))
               : static_cast<ZoneTempPredictorCorrector::ZoneSpaceHeatBalanceData const &>(predictorCorrector.zoneHeatBalance(rink.zoneNum));
}

PlantComponent *IceRinkData::factory(EnergyPlusData &state, std::string const &objectName, const PlantLocation &location)
{
    getIceRinkInput(state);
    for (auto &rink : state.dataIndoorIceRink->rinks) {
        if (Util::SameString(rink.name, objectName)) {
            rink.plantLoc = location;
            return &rink;
        }
    }
    ShowFatalError(state, std::format("{} factory: could not find object named: {}", objectType, objectName));
}

void getIceRinkInput(EnergyPlusData &state)
{
    static constexpr std::string_view routineName("getIceRinkInput");

    if (!state.dataIndoorIceRink->getInput) {
        return;
    }
    state.dataIndoorIceRink->getInput = false;

    std::string const moduleObject(objectType);
    auto *ip = state.dataInputProcessing->inputProcessor.get();
    auto const instances = ip->epJSON.find(moduleObject);
    if (instances == ip->epJSON.end()) {
        return;
    }
    auto const &schemaProps = ip->getObjectSchemaProps(state, moduleObject);
    auto &rinks = state.dataIndoorIceRink->rinks;
    rinks.reserve(instances.value().size());
    bool errorsFound = false;

    for (auto instance = instances.value().begin(); instance != instances.value().end(); ++instance) {
        auto const &fields = instance.value();
        ip->markObjectAsUsed(moduleObject, instance.key());

        auto &rink = rinks.emplace_back();
        rink.name = Util::makeUPPER(instance.key());
        ErrorObjectHeader const eoh{routineName, objectType, rink.name};

        auto getSchedule = [&](std::string const &key, std::string_view const fieldName) {
            std::string const scheduleName = ip->getAlphaFieldValue(fields, schemaProps, key);
            Sched::Schedule *schedule = nullptr;
            if (!scheduleName.empty() && (schedule = Sched::GetSchedule(state, scheduleName)) == nullptr) {
                ShowSevereItemNotFound(state, eoh, fieldName, scheduleName);
                errorsFound = true;
            }
            return schedule;
        };
        auto getNode = [&](std::string const &key, Node::ConnectionType const connectionType) {
            return Node::GetOnlySingleNode(state,
                                           ip->getAlphaFieldValue(fields, schemaProps, key),
                                           errorsFound,
                                           Node::ConnectionObjectType::IceRinkIndoor,
                                           rink.name,
                                           Node::FluidType::Water,
                                           connectionType,
                                           Node::CompFluidStream::Primary,
                                           Node::ObjectIsNotParent);
        };

        rink.availSched = getSchedule("availability_schedule_name", "Availability Schedule Name");
        if (rink.availSched == nullptr) {
            rink.availSched = Sched::GetScheduleAlwaysOn(state);
        }

        rink.inletNode = getNode("fluid_inlet_node_name", Node::ConnectionType::Inlet);
        rink.outletNode = getNode("fluid_outlet_node_name", Node::ConnectionType::Outlet);
        Node::TestCompSet(state,
                          objectType,
                          rink.name,
                          ip->getAlphaFieldValue(fields, schemaProps, "fluid_inlet_node_name"),
                          ip->getAlphaFieldValue(fields, schemaProps, "fluid_outlet_node_name"),
                          "Ice Rink Fluid Nodes");
        rink.designVolFlowRate = ip->getRealFieldValue(fields, schemaProps, "design_fluid_flow_rate");
        rink.designVolFlowRateWasAutoSized = (rink.designVolFlowRate == DataSizing::AutoSize);
        rink.designHeatExtractionFlux = ip->getRealFieldValue(fields, schemaProps, "design_heat_extraction_rate_per_area");
        rink.minFlowFraction = ip->getRealFieldValue(fields, schemaProps, "minimum_fluid_flow_fraction");

        rink.pipeInsideDiameter = ip->getRealFieldValue(fields, schemaProps, "pipe_inside_diameter");
        rink.pipeOutsideDiameter = ip->getRealFieldValue(fields, schemaProps, "pipe_outside_diameter");
        rink.pipeConductivity = ip->getRealFieldValue(fields, schemaProps, "pipe_thermal_conductivity");
        rink.circuitLength = ip->getRealFieldValue(fields, schemaProps, "pipe_circuit_length");
        if (rink.pipeInsideDiameter >= rink.pipeOutsideDiameter) {
            ShowSevereCustom(state,
                             eoh,
                             std::format("Pipe Inside Diameter = {:.4f} m must be less than Pipe Outside Diameter = {:.4f} m.",
                                         rink.pipeInsideDiameter,
                                         rink.pipeOutsideDiameter));
            errorsFound = true;
        }

        rink.controlType = static_cast<ControlType>(
            getEnumValue(controlTypeNamesUC, Util::makeUPPER(ip->getAlphaFieldValue(fields, schemaProps, "temperature_control_type"))));
        rink.setpointSched = getSchedule("temperature_setpoint_schedule_name", "Temperature Setpoint Schedule Name");
        if (rink.controlType != ControlType::ConstantFlow &&
            ip->getAlphaFieldValue(fields, schemaProps, "temperature_setpoint_schedule_name").empty()) {
            ShowSevereEmptyField(state,
                                 eoh,
                                 "Temperature Setpoint Schedule Name",
                                 "Temperature Control Type",
                                 ip->getAlphaFieldValue(fields, schemaProps, "temperature_control_type"));
            errorsFound = true;
        }

        rink.resurfacingSched = getSchedule("resurfacing_schedule_name", "Resurfacing Schedule Name");
        if (rink.resurfacingSched != nullptr && !rink.resurfacingSched->checkMinVal(state, Clusive::In, 0.0)) {
            Sched::ShowSevereBadMin(state, eoh, "Resurfacing Schedule Name", rink.resurfacingSched->Name, Clusive::In, 0.0);
            errorsFound = true;
        }
        rink.resurfacingDepth = ip->getRealFieldValue(fields, schemaProps, "resurfacing_water_depth");
        rink.resurfacingTemp = ip->getRealFieldValue(fields, schemaProps, "resurfacing_water_temperature");

        rink.setupFloor(state, eoh, ip->getAlphaFieldValue(fields, schemaProps, "rink_surface_name"), errorsFound);
    }

    if (errorsFound) {
        ShowFatalError(state, std::format("{}: Errors found in {} input. Preceding conditions cause termination.", routineName, objectType));
    }
}

void IceRinkData::setupFloor(EnergyPlusData &state, ErrorObjectHeader const &eoh, std::string const &surfaceName, bool &errorsFound)
{
    static constexpr std::string_view fieldName("Rink Surface Name");

    auto showError = [&](std::string_view const message) {
        ShowSevereCustomField(state, eoh, fieldName, surfaceName, message);
        errorsFound = true;
    };

    this->surfaceNum = Util::FindItemInList(surfaceName, state.dataSurface->Surface);
    if (this->surfaceNum == 0) {
        ShowSevereItemNotFound(state, eoh, fieldName, surfaceName);
        errorsFound = true;
        return;
    }
    auto const &surface = state.dataSurface->Surface(this->surfaceNum);
    if (surface.Class != DataSurfaces::SurfaceClass::Floor) {
        showError("The surface must be a floor.");
        return;
    }
    if (state.dataSurface->SurfIsRadSurfOrVentSlabOrPool(this->surfaceNum)) {
        showError("The surface is already part of a radiant system, a ventilated slab, a pool or another ice rink.");
    }
    state.dataSurface->SurfIsRadSurfOrVentSlabOrPool(this->surfaceNum) = true;
    if (surface.HeatTransferAlgorithm != DataSurfaces::HeatTransferModel::CTF) {
        showError("The surface must use the ConductionTransferFunction heat balance algorithm.");
    }
    if (state.dataSurface->intMovInsuls(this->surfaceNum).matNum > 0) {
        showError("The surface cannot have movable insulation.");
    }
    if (surface.insideHeatSourceTermSched != nullptr) {
        showError("The surface cannot have an Inside Face Heat Source Term Schedule Name in SurfaceProperty:HeatBalanceSourceTerm.");
    }
    this->zoneNum = surface.Zone;
    this->spaceNum = surface.spaceNum;
    this->area = surface.Area;
    auto const &zone = state.dataHeatBal->Zone(this->zoneNum);
    this->zoneMultiplier = static_cast<Real64>(zone.Multiplier * zone.ListMultiplier);

    auto const &construct = state.dataConstruction->Construct(surface.Construction);
    if (!construct.SourceSinkPresent) {
        showError(
            std::format("Its Construction = \"{}\" needs a ConstructionProperty:InternalHeatSource at the depth of the pipes.", construct.Name));
        return;
    }
    if (construct.SolutionDimensions != 1) {
        showError("Dimensions for the CTF Calculation in ConstructionProperty:InternalHeatSource must be 1. The rink model adds the "
                  "two-dimensional conduction around the pipes.");
    }

    auto const getLayer = [&](int const layer) -> Material::MaterialBase const & {
        return *state.dataMaterial->materials(construct.LayerPoint(layer));
    };
    auto const &ice = getLayer(construct.TotLayers);
    this->iceMass = ice.Density * ice.Thickness;
    if (this->iceMass <= 0.0) {
        showError(std::format("The inside layer of its Construction = \"{}\" is the ice, so it must be a Material with a density.", construct.Name));
    } else if (ice.Conductivity < 1.5 || ice.Conductivity > 3.0 || ice.Density < 800.0 || ice.Density > 1000.0) {
        ShowWarningCustom(
            state, eoh, std::format("The inside layer of a rink floor is the ice, but Material = \"{}\" is not similar to ice.", ice.Name));
        ShowContinueError(state,
                          std::format("Its conductivity is {:.2f} W/m-K and its density is {:.0f} kg/m3. Ice has about 2.2 W/m-K and 917 kg/m3.",
                                      ice.Conductivity,
                                      ice.Density));
    }

    Real64 coverThickness = 0.0;
    this->coverResistance = 0.0;
    for (int layer = construct.SourceAfterLayer + 1; layer <= construct.TotLayers; ++layer) {
        this->coverResistance += getLayer(layer).Resistance;
        coverThickness += getLayer(layer).Thickness;
    }
    this->floorConductivity = 0.5 * (getLayer(construct.SourceAfterLayer).Conductivity + getLayer(construct.SourceAfterLayer + 1).Conductivity);
    this->pipeSpacing = 2.0 * construct.ThicknessPerpend;
    if (this->floorConductivity <= 0.0) {
        showError("The layers next to the pipes must have a thermal conductivity.");
    }
    if (this->pipeOutsideDiameter >= std::min(this->pipeSpacing, 2.0 * coverThickness)) {
        showError(
            std::format("Pipe Outside Diameter = {:.4f} m does not fit in the floor. The tube spacing is {:.4f} m, and the center of the pipes is "
                        "{:.4f} m below the ice surface.",
                        this->pipeOutsideDiameter,
                        this->pipeSpacing,
                        coverThickness));
    }
}

FloorResponse IceRinkData::calcFloorResponse(EnergyPlusData const &state) const
{
    int const surfNum = this->surfaceNum;
    auto const &surface = state.dataSurface->Surface(surfNum);
    auto const &construct = state.dataConstruction->Construct(surface.Construction);
    auto const &fanSys = *state.dataHeatBalFanSys;
    auto const &balSurf = *state.dataHeatBalSurf;

    // The surface heat balance gives inside = a0 + a1 * outside + a2 * source and outside = b0 + b1 * inside + b2 * source
    Real64 const a0 = fanSys.RadSysTiHBConstCoef(surfNum);
    Real64 const a1 = fanSys.RadSysTiHBToutCoef(surfNum);
    Real64 const a2 = fanSys.RadSysTiHBQsrcCoef(surfNum);
    Real64 const b0 = fanSys.RadSysToHBConstCoef(surfNum);
    Real64 const b1 = fanSys.RadSysToHBTinCoef(surfNum);
    Real64 const b2 = fanSys.RadSysToHBQsrcCoef(surfNum);
    Real64 const determinant = 1.0 - a1 * b1;

    LinearResponse inside;
    LinearResponse outside;
    inside.perSource = (a2 + a1 * b2) / determinant;
    outside.perSource = (b2 + b1 * a2) / determinant;
    if (surface.ExtBoundCond == surfNum) { // Adiabatic: both faces have the same temperature
        inside.perFilm = 1.0 / (construct.CTFInside[0] - construct.CTFCross[0] + balSurf.SurfHConvInt(surfNum));
        outside.perFilm = inside.perFilm;
    } else {
        inside.perFilm = 1.0 / ((construct.CTFInside[0] + balSurf.SurfHConvInt(surfNum)) * determinant);
        outside.perFilm = b1 * inside.perFilm;
    }
    // The coefficients include the film heat flux that the last surface heat balance used
    Real64 const lastFilmFlux = balSurf.SurfQAdditionalHeatSourceInside(surfNum);
    inside.constant = (a0 + a1 * b0) / determinant - inside.perFilm * lastFilmFlux;
    outside.constant = (b0 + b1 * a0) / determinant - outside.perFilm * lastFilmFlux;

    auto combine = [&](Real64 const constant, Real64 const insideCoeff, Real64 const outsideCoeff, Real64 const sourceCoeff) {
        return LinearResponse{constant + insideCoeff * inside.constant + outsideCoeff * outside.constant,
                              sourceCoeff + insideCoeff * inside.perSource + outsideCoeff * outside.perSource,
                              insideCoeff * inside.perFilm + outsideCoeff * outside.perFilm};
    };
    FloorResponse response;
    response.iceSurface = inside;
    response.pipeLevel = combine(fanSys.CTFTsrcConstPart(surfNum), construct.CTFTSourceIn[0], construct.CTFTSourceOut[0], construct.CTFTSourceQ[0]);
    response.surfaceFlux = combine(-balSurf.SurfCTFConstInPart(surfNum), construct.CTFInside[0], -construct.CTFCross[0], -construct.CTFSourceIn[0]);
    return response;
}

void IceRinkData::updateSurfaceWater(EnergyPlusData const &state, Real64 const airTemp, Real64 const airHumRat)
{
    auto &water = this->surfaceWater;
    water.icePresent = this->availSched->getCurrentVal() > 0.0;
    water.timeStep = state.dataGlobal->TimeStepZoneSec;
    water.liquidMax = this->iceMass;
    water.airTemp = airTemp;
    water.airHumRat = airHumRat;
    water.floodTemp = this->resurfacingTemp;
    water.floodRate = 0.0;
    water.vaporConductance = 0.0;
    if (water.icePresent) {
        water.vaporConductance =
            state.dataHeatBalSurf->SurfHConvInt(this->surfaceNum) / (Psychrometrics::PsyCpAirFnW(airHumRat) * lewisNumberTwoThirds);
        if (this->resurfacingSched != nullptr) {
            water.floodRate = this->resurfacingSched->getCurrentVal() * this->resurfacingDepth * Psychrometrics::RhoH2O(this->resurfacingTemp) /
                              Constant::rSecsInHour;
        }
    }
}

PipeExchange IceRinkData::calcPipeExchange(EnergyPlusData &state, Real64 const rinkMassFlowRate)
{
    static constexpr std::string_view routineName("IceRink:Indoor calcPipeExchange");

    PipeExchange exchange;
    exchange.fluidTemp = state.dataLoopNodes->Node(this->inletNode).Temp;
    this->reynoldsNumber = 0.0;
    if (rinkMassFlowRate < DataBranchAirLoopPlant::MassFlowTolerance) {
        return exchange;
    }

    auto *glycol = this->plantLoc.loop->glycol;
    Real64 const specificHeat = glycol->getSpecificHeat(state, exchange.fluidTemp, routineName);
    Real64 const conductivity = glycol->getConductivity(state, exchange.fluidTemp, routineName);
    Real64 const viscosity = glycol->getViscosity(state, exchange.fluidTemp, routineName);

    Real64 const numCircuits = this->area / (this->pipeSpacing * this->circuitLength);
    this->reynoldsNumber = 4.0 * rinkMassFlowRate / (numCircuits * Constant::Pi * this->pipeInsideDiameter * viscosity);
    Real64 const nusselt =
        pipeNusseltNumber(this->reynoldsNumber, specificHeat * viscosity / conductivity, this->pipeInsideDiameter / this->circuitLength);

    // Resistances per unit of pipe length [m-K/W]
    Real64 const pipeResistance = 1.0 / (Constant::Pi * nusselt * conductivity) +
                                  std::log(this->pipeOutsideDiameter / this->pipeInsideDiameter) / (2.0 * Constant::Pi * this->pipeConductivity);
    Real64 const rowResistance = pipeRowResistance(this->pipeSpacing, this->pipeOutsideDiameter, this->floorConductivity, pipeResistance);

    exchange.conductance = pipeExchangeConductance(
        rinkMassFlowRate * specificHeat / this->area, (pipeResistance + rowResistance) * this->pipeSpacing, this->coverResistance);
    return exchange;
}

Real64 IceRinkData::calcSteadyIceTemperature(FloorSolution const &floorSolution) const
{
    return floorSolution.pipeLevelTemp + floorSolution.surfaceFlux * this->coverResistance;
}

PipeExchange IceRinkData::calcZoneSizingExchange() const
{
    PipeExchange exchange;
    if (!this->surfaceWater.icePresent) {
        return exchange;
    }
    // Find the source for a steady ice surface temperature at the setpoint. The response of the ice surface temperature itself within one time step
    // is small, and using it would make the source unstable.
    Real64 const iceTemp =
        (this->controlType == ControlType::IceSurfaceTemperature) ? this->setpointSched->getCurrentVal() : zoneSizingIceTemperature;
    auto const &pipeLevel = this->floorResponse.pipeLevel;
    auto const &surfaceFlux = this->floorResponse.surfaceFlux;
    Real64 const tempWithoutSource =
        pipeLevel.at(0.0, this->solution.filmFlux) + this->coverResistance * surfaceFlux.at(0.0, this->solution.filmFlux);
    exchange.fixedFlux = std::min(0.0, (iceTemp - tempWithoutSource) / (pipeLevel.perSource + this->coverResistance * surfaceFlux.perSource));
    return exchange;
}

Real64 IceRinkData::calcRequestedMassFlowRate(EnergyPlusData &state)
{
    static constexpr std::string_view routineName("IceRink:Indoor calcRequestedMassFlowRate");

    Real64 const maxFlowRate = this->designMassFlowRate / this->zoneMultiplier;
    if (!this->surfaceWater.icePresent) {
        return 0.0;
    }
    if (this->controlType == ControlType::ConstantFlow) {
        return maxFlowRate;
    }

    Real64 const setpoint = this->setpointSched->getCurrentVal();
    auto calcTemperatureError = [&](Real64 const flowRate) {
        PipeExchange const exchange = this->calcPipeExchange(state, flowRate);
        FloorSolution const trial = solveFloor(state, this->floorResponse, exchange, this->surfaceWater);
        if (this->controlType == ControlType::IceSurfaceTemperature) {
            return this->calcSteadyIceTemperature(trial) - setpoint;
        }
        if (this->controlType == ControlType::FluidOutletTemperature && exchange.conductance > 0.0) {
            Real64 const specificHeat = this->plantLoc.loop->glycol->getSpecificHeat(state, exchange.fluidTemp, routineName);
            return exchange.fluidTemp - trial.sourceFlux * this->area / (flowRate * specificHeat) - setpoint;
        }
        return trial.pipeLevelTemp - setpoint;
    };

    // More flow gives a lower temperature. When the fluid is too warm to reach the setpoint, full flow lets the chiller cool the loop.
    Real64 const minFlowRate = this->minFlowFraction * maxFlowRate;
    if (calcTemperatureError(minFlowRate) <= 0.0) {
        return minFlowRate;
    }
    if (calcTemperatureError(maxFlowRate) >= 0.0) {
        return maxFlowRate;
    }
    static constexpr Real64 tolerance = 0.001; // [K]
    static constexpr int maxIterations = 50;
    int solutionFlag = 0;
    Real64 flowRate = maxFlowRate;
    General::SolveRoot(state, tolerance, maxIterations, solutionFlag, flowRate, calcTemperatureError, minFlowRate, maxFlowRate);
    return flowRate;
}

void IceRinkData::setFloorHeatFluxes(EnergyPlusData &state) const
{
    auto &sources = state.dataHeatBalFanSys->QRadSysSource;
    sources(this->surfaceNum) = this->solution.sourceFlux * this->area;
    int const otherSideSurfNum = state.dataSurface->Surface(this->surfaceNum).ExtBoundCond;
    if (otherSideSurfNum > 0 && otherSideSurfNum != this->surfaceNum) {
        sources(otherSideSurfNum) = sources(this->surfaceNum); // The other zone solves the same floor from below
    }
    state.dataHeatBalSurf->SurfQAdditionalHeatSourceInside(this->surfaceNum) = this->solution.filmFlux;
}

void IceRinkData::simulate(EnergyPlusData &state,
                           [[maybe_unused]] const PlantLocation &calledFromLocation,
                           [[maybe_unused]] bool FirstHVACIteration,
                           [[maybe_unused]] Real64 &CurLoad,
                           [[maybe_unused]] bool RunFlag)
{
    static constexpr std::string_view routineName("IceRink:Indoor simulate");
    auto *glycol = this->plantLoc.loop->glycol;

    if (this->plantEnvrnFlag && state.dataGlobal->BeginEnvrnFlag) {
        this->designMassFlowRate = this->designVolFlowRate * glycol->getDensity(state, Constant::CWInitConvTemp, routineName);
        PlantUtilities::InitComponentNodes(state, 0.0, this->designMassFlowRate, this->inletNode, this->outletNode);
        this->plantEnvrnFlag = false;
    }
    if (!state.dataGlobal->BeginEnvrnFlag) {
        this->plantEnvrnFlag = true;
    }

    auto const &air = getAirState(state, *this);
    this->floorResponse = this->calcFloorResponse(state);
    this->updateSurfaceWater(state, air.MAT, air.airHumRat);

    this->massFlowRate = this->calcRequestedMassFlowRate(state) * this->zoneMultiplier;
    PlantUtilities::SetComponentFlowRate(state, this->massFlowRate, this->inletNode, this->outletNode, this->plantLoc);

    this->pipeExchange = this->calcPipeExchange(state, this->massFlowRate / this->zoneMultiplier);
    this->solution = solveFloor(state, this->floorResponse, this->pipeExchange, this->surfaceWater);
    this->sourceFluxAverage.add(state, this->solution.sourceFlux);
    this->setFloorHeatFluxes(state);
    HeatBalanceSurfaceManager::CalcHeatBalanceOutsideSurf(state, this->zoneNum);
    HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(state, this->zoneNum);

    this->inletTemp = this->pipeExchange.fluidTemp;
    this->outletTemp = this->inletTemp;
    this->heatExtractionRate = -this->solution.sourceFlux * this->area * this->zoneMultiplier;
    this->heatExtractionEnergy = this->heatExtractionRate * state.dataHVACGlobal->TimeStepSysSec;
    if (this->massFlowRate > DataBranchAirLoopPlant::MassFlowTolerance) {
        this->outletTemp += this->heatExtractionRate / (this->massFlowRate * glycol->getSpecificHeat(state, this->inletTemp, routineName));
    }
    PlantUtilities::SafeCopyPlantNode(state, this->inletNode, this->outletNode);
    state.dataLoopNodes->Node(this->outletNode).Temp = this->outletTemp;
}

void IceRinkData::onInitLoopEquip(EnergyPlusData &state, [[maybe_unused]] const PlantLocation &calledFromLocation)
{
    this->sizeDesignFlowRate(state);
}

void IceRinkData::oneTimeInit([[maybe_unused]] EnergyPlusData &state)
{
}

void IceRinkData::oneTimeInit_new(EnergyPlusData &state)
{
    if (this->plantLoc.loop->glycol == nullptr || Util::SameString(this->plantLoc.loop->FluidName, "WATER")) {
        ShowSevereError(state,
                        std::format("{}=\"{}\" is on PlantLoop=\"{}\" with Fluid Type = {}, which freezes at 0 C.",
                                    objectType,
                                    this->name,
                                    this->plantLoc.loop->Name,
                                    this->plantLoc.loop->FluidName));
        ShowContinueError(state, "Use a glycol or a brine that stays liquid below the temperature of the ice.");
        ShowFatalError(state, "Preceding condition causes termination.");
    }
    auto const &construct = state.dataConstruction->Construct(state.dataSurface->Surface(this->surfaceNum).Construction);
    if (construct.NumHistories > 1) {
        ShowWarningError(state,
                         std::format("{}=\"{}\": the zone time step is shorter than the time step of the conduction transfer functions for "
                                     "Construction=\"{}\", which is {:.1f} minutes.",
                                     objectType,
                                     this->name,
                                     construct.Name,
                                     construct.CTFTimeStep * Constant::rMinutesInHour));
        ShowContinueError(state, "EnergyPlus then interpolates the heat fluxes and loses part of short loads, such as those of resurfacing.");
        ShowContinueError(state, "Use fewer time steps per hour in the Timestep object.");
    }
    this->setupOutputVariables(state);
}

void IceRinkData::sizeDesignFlowRate(EnergyPlusData &state)
{
    static constexpr std::string_view routineName("IceRink:Indoor sizeDesignFlowRate");

    Real64 sizedFlowRate = 0.0;
    int const plantSizNum = this->plantLoc.loop->PlantSizNum;
    if (plantSizNum > 0) {
        auto const &plantSizing = state.dataSize->PlantSizData(plantSizNum);
        auto *glycol = this->plantLoc.loop->glycol;
        Real64 const density = glycol->getDensity(state, Constant::CWInitConvTemp, routineName);
        Real64 const specificHeat = glycol->getSpecificHeat(state, plantSizing.ExitTemp, routineName);
        sizedFlowRate = this->designHeatExtractionFlux * this->area * this->zoneMultiplier / (density * specificHeat * plantSizing.DeltaT);
    } else if (this->designVolFlowRateWasAutoSized) {
        ShowSevereError(state,
                        std::format("{}=\"{}\": autosizing the Design Fluid Flow Rate requires a Sizing:Plant object.", objectType, this->name));
        ShowFatalError(state, "Preceding condition causes termination.");
    }

    if (this->designVolFlowRateWasAutoSized) {
        this->designVolFlowRate = sizedFlowRate;
        if (state.dataPlnt->PlantFinalSizesOkayToReport) {
            BaseSizer::reportSizerOutput(state, objectType, this->name, "Design Size Design Fluid Flow Rate [m3/s]", sizedFlowRate);
        }
        if (state.dataPlnt->PlantFirstSizesOkayToReport) {
            BaseSizer::reportSizerOutput(state, objectType, this->name, "Initial Design Size Design Fluid Flow Rate [m3/s]", sizedFlowRate);
        }
    } else if (state.dataPlnt->PlantFinalSizesOkayToReport) {
        if (sizedFlowRate > 0.0) {
            BaseSizer::reportSizerOutput(state,
                                         objectType,
                                         this->name,
                                         "Design Size Design Fluid Flow Rate [m3/s]",
                                         sizedFlowRate,
                                         "User-Specified Design Fluid Flow Rate [m3/s]",
                                         this->designVolFlowRate);
        } else {
            BaseSizer::reportSizerOutput(state, objectType, this->name, "User-Specified Design Fluid Flow Rate [m3/s]", this->designVolFlowRate);
        }
    }
    PlantUtilities::RegisterPlantCompDesignFlow(state, this->inletNode, this->designVolFlowRate);
}

void IceRinkData::startZoneTimeStep(EnergyPlusData &state)
{
    this->sourceFluxAverage = {};
    if (state.dataGlobal->BeginEnvrnFlag) {
        if (this->floorEnvrnFlag) {
            if (this->plantLoc.loop == nullptr && !state.dataGlobal->DoingSizing && !state.dataGlobal->KickOffSimulation) {
                ShowFatalError(state, std::format("{}=\"{}\" is not on a Branch on the demand side of a PlantLoop.", objectType, this->name));
            }
            this->floorResponse = {};
            this->pipeExchange = {};
            this->surfaceWater = {};
            this->solution = {};
            this->floorEnvrnFlag = false;
        }
    } else {
        this->floorEnvrnFlag = true;
        // The zone load predictor needs the ice before the plant runs, so solve the floor with its last response and heat exchange
        auto const &air = getAirState(state, *this);
        this->updateSurfaceWater(state, air.MAT, air.airHumRat);
        this->solution = solveFloor(state, this->floorResponse, this->pipeExchange, this->surfaceWater);
    }
    this->setFloorHeatFluxes(state);
}

void IceRinkData::endZoneTimeStep(EnergyPlusData &state)
{
    static constexpr Real64 tolerance = 0.01; // [K]
    static constexpr int maxIterations = 5;

    auto const &air = getAirState(state, *this);
    this->updateSurfaceWater(state, air.ZTAV, air.airHumRatAvg);
    PipeExchange averageExchange;
    averageExchange.fixedFlux = this->sourceFluxAverage.average;

    // The long-wave exchange of the ice with the other surfaces changes with the ice surface temperature
    for (int iteration = 1; iteration <= maxIterations; ++iteration) {
        this->floorResponse = this->calcFloorResponse(state);
        if (state.dataGlobal->ZoneSizingCalc) {
            averageExchange = this->calcZoneSizingExchange();
            this->pipeExchange = averageExchange;
        }
        this->solution = solveFloor(state, this->floorResponse, averageExchange, this->surfaceWater);
        this->setFloorHeatFluxes(state);
        HeatBalanceSurfaceManager::CalcHeatBalanceOutsideSurf(state, this->zoneNum);
        HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(state, this->zoneNum);
        if (std::abs(state.dataHeatBalSurf->SurfTempIn(this->surfaceNum) - this->solution.iceSurfaceTemp) < tolerance) {
            break;
        }
    }
    auto &water = this->surfaceWater;
    water.liquidStart = this->solution.liquidMass; // Of the next zone time step

    bool const melting = water.icePresent && water.floodRate == 0.0 && this->solution.freezingRate < 0.0;
    if (melting && !state.dataGlobal->WarmupFlag && !state.dataGlobal->DoingSizing) {
        if (this->meltingWarningIndex == 0) {
            ShowWarningMessage(state, std::format("{}=\"{}\": the ice is melting.", objectType, this->name));
            ShowContinueError(state, "The fluid does not remove enough heat. Check its temperature and flow rate, and the capacity of the chiller.");
            ShowContinueErrorTimeStamp(state, "");
        }
        ShowRecurringWarningErrorAtEnd(state,
                                       std::format("{}=\"{}\": the ice is melting", objectType, this->name),
                                       this->meltingWarningIndex,
                                       water.liquidStart,
                                       water.liquidStart,
                                       _,
                                       "[kg/m2]",
                                       "[kg/m2]");
    }

    Real64 const timeStep = water.timeStep;
    this->iceSurfaceTemp = this->solution.iceSurfaceTemp;
    this->slabTemp = this->solution.pipeLevelTemp;
    this->vaporDepositionRate = this->solution.vaporRate * this->area;
    this->vaporDepositionMass = this->vaporDepositionRate * timeStep;
    this->vaporHeatRate = this->solution.vaporHeatFlux * this->area;
    this->vaporHeatEnergy = this->vaporHeatRate * timeStep;
    this->resurfacingWaterVolume = water.floodRate * this->area * timeStep / Psychrometrics::RhoH2O(this->resurfacingTemp);
    this->surfaceWaterHeatRate = (this->solution.filmFlux - this->solution.vaporHeatFlux) * this->area;
    this->surfaceWaterHeatEnergy = this->surfaceWaterHeatRate * timeStep;
    this->surfaceWaterMass = water.liquidStart * this->area;
    this->unfrozenTime = (water.icePresent && water.liquidStart > 0.0) ? state.dataGlobal->TimeStepZone : 0.0;
}

void IceRinkData::setupOutputVariables(EnergyPlusData &state)
{
    using Constant::Units;
    using OutputProcessor::StoreType;
    using OutputProcessor::TimeStepType;

    SetupOutputVariable(state, "Ice Rink Fluid Inlet Temperature", Units::C, this->inletTemp, TimeStepType::System, StoreType::Average, this->name);
    SetupOutputVariable(state, "Ice Rink Fluid Outlet Temperature", Units::C, this->outletTemp, TimeStepType::System, StoreType::Average, this->name);
    SetupOutputVariable(
        state, "Ice Rink Fluid Mass Flow Rate", Units::kg_s, this->massFlowRate, TimeStepType::System, StoreType::Average, this->name);
    SetupOutputVariable(
        state, "Ice Rink Pipe Reynolds Number", Units::None, this->reynoldsNumber, TimeStepType::System, StoreType::Average, this->name);
    SetupOutputVariable(
        state, "Ice Rink Heat Extraction Rate", Units::W, this->heatExtractionRate, TimeStepType::System, StoreType::Average, this->name);
    SetupOutputVariable(state,
                        "Ice Rink Heat Extraction Energy",
                        Units::J,
                        this->heatExtractionEnergy,
                        TimeStepType::System,
                        StoreType::Sum,
                        this->name,
                        Constant::eResource::PlantLoopCoolingDemand,
                        OutputProcessor::Group::Plant,
                        OutputProcessor::EndUseCat::CoolingCoils);

    SetupOutputVariable(
        state, "Ice Rink Ice Surface Temperature", Units::C, this->iceSurfaceTemp, TimeStepType::Zone, StoreType::Average, this->name);
    SetupOutputVariable(state, "Ice Rink Slab Temperature", Units::C, this->slabTemp, TimeStepType::Zone, StoreType::Average, this->name);
    SetupOutputVariable(
        state, "Ice Rink Vapor Deposition Rate", Units::kg_s, this->vaporDepositionRate, TimeStepType::Zone, StoreType::Average, this->name);
    SetupOutputVariable(
        state, "Ice Rink Vapor Deposition Mass", Units::kg, this->vaporDepositionMass, TimeStepType::Zone, StoreType::Sum, this->name);
    SetupOutputVariable(
        state, "Ice Rink Vapor Deposition Heat Transfer Rate", Units::W, this->vaporHeatRate, TimeStepType::Zone, StoreType::Average, this->name);
    SetupOutputVariable(
        state, "Ice Rink Vapor Deposition Heat Transfer Energy", Units::J, this->vaporHeatEnergy, TimeStepType::Zone, StoreType::Sum, this->name);
    SetupOutputVariable(
        state, "Ice Rink Resurfacing Water Volume", Units::m3, this->resurfacingWaterVolume, TimeStepType::Zone, StoreType::Sum, this->name);
    SetupOutputVariable(
        state, "Ice Rink Surface Water Heat Transfer Rate", Units::W, this->surfaceWaterHeatRate, TimeStepType::Zone, StoreType::Average, this->name);
    SetupOutputVariable(
        state, "Ice Rink Surface Water Heat Transfer Energy", Units::J, this->surfaceWaterHeatEnergy, TimeStepType::Zone, StoreType::Sum, this->name);
    SetupOutputVariable(state, "Ice Rink Surface Water Mass", Units::kg, this->surfaceWaterMass, TimeStepType::Zone, StoreType::Average, this->name);
    SetupOutputVariable(state, "Ice Rink Unfrozen Time", Units::hr, this->unfrozenTime, TimeStepType::Zone, StoreType::Sum, this->name);
}

void InitIceRinkHeatFluxes(EnergyPlusData &state)
{
    getIceRinkInput(state);
    for (auto &rink : state.dataIndoorIceRink->rinks) {
        rink.startZoneTimeStep(state);
    }
}

bool UpdateIceRinkSourceValAvg(EnergyPlusData &state)
{
    auto &rinks = state.dataIndoorIceRink->rinks;
    for (auto &rink : rinks) {
        rink.endZoneTimeStep(state);
    }
    return !rinks.empty();
}

void AddIceRinkVaporTransfer(EnergyPlusData &state)
{
    auto &rinks = state.dataIndoorIceRink->rinks;
    auto &predictorCorrector = *state.dataZoneTempPredictorCorrector;

    // The surface heat balance only resets the zone sums when a surface uses the EMPD or HAMT algorithm
    bool const resetZoneSums = !state.dataHeatBal->AnyEMPD && !state.dataHeatBal->AnyHAMT;
    for (auto const &rink : rinks) {
        if (resetZoneSums) {
            auto &zoneHB = predictorCorrector.zoneHeatBalance(rink.zoneNum);
            zoneHB.SumHmAW = zoneHB.SumHmARa = zoneHB.SumHmARaW = 0.0;
        }
        auto &spaceHB = predictorCorrector.spaceHeatBalance(rink.spaceNum);
        spaceHB.SumHmAW = spaceHB.SumHmARa = spaceHB.SumHmARaW = 0.0;
    }

    for (auto const &rink : rinks) {
        Real64 const massConductance = rink.surfaceWater.vaporConductance * rink.area; // [kg/s]
        auto add = [&](ZoneTempPredictorCorrector::ZoneSpaceHeatBalanceData &heatBalance) {
            heatBalance.SumHmAW -= rink.solution.vaporRate * rink.area;
            heatBalance.SumHmARa += massConductance;
            heatBalance.SumHmARaW += massConductance * rink.solution.surfaceHumRat;
        };
        add(predictorCorrector.zoneHeatBalance(rink.zoneNum));
        add(predictorCorrector.spaceHeatBalance(rink.spaceNum));
    }
}

} // namespace EnergyPlus::IndoorIceRink
