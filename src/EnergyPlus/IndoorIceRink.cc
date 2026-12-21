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

#include <EnergyPlus/IndoorIceRink.hh>

#include <EnergyPlus/BranchNodeConnections.hh>
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataHeatBalSurface.hh>
#include <EnergyPlus/DataGlobalConstants.hh>
#include <EnergyPlus/DataIPShortCuts.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/DataSurfaces.hh>
#include <EnergyPlus/FluidProperties.hh>
#include <EnergyPlus/InputProcessing/InputProcessor.hh>
#include <EnergyPlus/NodeInputManager.hh>
#include <EnergyPlus/OutputProcessor.hh>
#include <EnergyPlus/Plant/DataPlant.hh>
#include <EnergyPlus/PlantUtilities.hh>
#include <EnergyPlus/ScheduleManager.hh>
#include <EnergyPlus/UtilityRoutines.hh>

#include <algorithm>
#include <cmath>
#include <format>

namespace EnergyPlus::IndoorIceRink {

namespace {

std::string const ObjectType = "IceRink:Indoor";
constexpr Real64 WaterSpecificHeat = 4180.0;
constexpr Real64 IceSpecificHeat = 2100.0;
constexpr Real64 WaterFusionEnthalpy = 333550.0;

} // namespace

PlantComponent *IceRinkData::factory(EnergyPlusData &state, std::string const &objectName)
{
    if (state.dataIndoorIceRink->getInput) {
        GetIndoorIceRink(state);
        state.dataIndoorIceRink->getInput = false;
    }

    for (auto &rink : state.dataIndoorIceRink->Rinks) {
        if (rink.Name == objectName) {
            return &rink;
        }
    }

    ShowFatalError(state, std::format("Indoor ice rink factory could not find rink named \"{}\".", objectName));
}

void IceRinkData::oneTimeInit([[maybe_unused]] EnergyPlusData &state)
{
}

void IceRinkData::simulate(EnergyPlusData &state,
                           [[maybe_unused]] const PlantLocation &calledFromLocation,
                           [[maybe_unused]] bool FirstHVACIteration,
                           Real64 &CurLoad,
                           bool RunFlag)
{
    static constexpr std::string_view RoutineName = "IceRink:Indoor";

    if (this->PlantScanFlag && allocated(state.dataPlnt->PlantLoop)) {
        bool errFlag = false;
        PlantUtilities::ScanPlantLoopsForObject(state,
                                                this->Name,
                                                DataPlant::PlantEquipmentType::IceRink_Indoor,
                                                this->plantLoc,
                                                errFlag,
                                                _,
                                                _,
                                                _,
                                                this->InletNodeNum,
                                                _);
        if (errFlag) {
            ShowFatalError(state, std::format("{}: plant-loop scan failed for rink \"{}\".", RoutineName, this->Name));
        }

        Real64 const density = this->plantLoc.loop->glycol->getDensity(state, Constant::InitConvTemp, RoutineName);
        Real64 const maximumMassFlowRate = this->DesignVolFlowRate * density;
        PlantUtilities::InitComponentNodes(state, 0.0, maximumMassFlowRate, this->InletNodeNum, this->OutletNodeNum);
        PlantUtilities::RegisterPlantCompDesignFlow(state, this->InletNodeNum, this->DesignVolFlowRate);

        this->PlantScanFlag = false;
    }

    if (!this->OutputVariablesSet) {
        SetupOutputVariable(state,
                            "Ice Rink Cooling Rate",
                            Constant::Units::W,
                            this->CoolingRate,
                            OutputProcessor::TimeStepType::System,
                            OutputProcessor::StoreType::Average,
                            this->Name);
        SetupOutputVariable(state,
                            "Ice Rink Cooling Energy",
                            Constant::Units::J,
                            this->CoolingEnergy,
                            OutputProcessor::TimeStepType::System,
                            OutputProcessor::StoreType::Sum,
                            this->Name);
        SetupOutputVariable(state,
                            "Ice Rink Plant Mass Flow Rate",
                            Constant::Units::kg_s,
                            this->MassFlowRate,
                            OutputProcessor::TimeStepType::System,
                            OutputProcessor::StoreType::Average,
                            this->Name);
        SetupOutputVariable(state,
                            "Ice Rink Floor Inside Surface Temperature",
                            Constant::Units::C,
                            this->IceSurfaceTemperature,
                            OutputProcessor::TimeStepType::System,
                            OutputProcessor::StoreType::Average,
                            this->Name);
        SetupOutputVariable(state,
                            "Ice Rink Plant Inlet Temperature",
                            Constant::Units::C,
                            this->PlantInletTemperature,
                            OutputProcessor::TimeStepType::System,
                            OutputProcessor::StoreType::Average,
                            this->Name);
        SetupOutputVariable(state,
                            "Ice Rink Plant Outlet Temperature",
                            Constant::Units::C,
                            this->PlantOutletTemperature,
                            OutputProcessor::TimeStepType::System,
                            OutputProcessor::StoreType::Average,
                            this->Name);
        SetupOutputVariable(state,
                            "Ice Rink Resurfacing Heat Rate",
                            Constant::Units::W,
                            this->ResurfacingHeatRate,
                            OutputProcessor::TimeStepType::System,
                            OutputProcessor::StoreType::Average,
                            this->Name);
        this->OutputVariablesSet = true;
    }

    auto &inletNode = state.dataLoopNodes->Node(this->InletNodeNum);
    auto &outletNode = state.dataLoopNodes->Node(this->OutletNodeNum);
    this->PlantInletTemperature = inletNode.Temp;
    this->PlantOutletTemperature = inletNode.Temp;
    this->IceSurfaceTemperature = state.dataHeatBalSurf->SurfInsideTempHist(1)(this->SurfaceNum);

    Real64 const availability = this->availabilitySched->getCurrentVal();
    Real64 const setpointTemperature = this->iceSurfaceTempSched->getCurrentVal();
    if (!std::isfinite(availability) || availability < 0.0 || availability > 1.0) {
        ShowFatalError(state, std::format("{}: availability schedule for rink \"{}\" must be between 0 and 1.", RoutineName, this->Name));
    }
    if (!std::isfinite(setpointTemperature) || setpointTemperature >= 0.0) {
        ShowFatalError(state, std::format("{}: ice-surface setpoint for rink \"{}\" must be below 0 C.", RoutineName, this->Name));
    }

    this->ResurfacingHeatRate = 0.0;
    if (this->resurfacingSched != nullptr) {
        auto const resurfacingRate = resurfacingHeatRate(this->ResurfacingWaterMass,
                                                         this->ResurfacingWaterTemperature,
                                                         setpointTemperature,
                                                         this->ResurfacingDuration,
                                                         this->resurfacingSched->getCurrentVal());
        if (!resurfacingRate.has_value()) {
            ShowFatalError(state, std::format("{}: invalid resurfacing schedule or parameters for rink \"{}\".", RoutineName, this->Name));
        }
        this->ResurfacingHeatRate = *resurfacingRate;
    }

    auto const iceToSlabRate = iceToSlabHeatTransferRate(
        this->IceConductivity, state.dataSurface->Surface(this->SurfaceNum).Area, this->IceThickness, setpointTemperature, this->IceSurfaceTemperature);
    if (!iceToSlabRate.has_value()) {
        ShowFatalError(state, std::format("{}: invalid ice-layer inputs for rink \"{}\".", RoutineName, this->Name));
    }

    Real64 requestedCoolingRate = std::max(0.0, -*iceToSlabRate) + this->ResurfacingHeatRate;
    Real64 requestedMassFlowRate = 0.0;
    Real64 cp = this->plantLoc.loop->glycol->getSpecificHeat(state, inletNode.Temp, RoutineName);
    Real64 const deltaT = std::max(0.0, this->IceSurfaceTemperature - inletNode.Temp);
    if (RunFlag && availability > 0.0 && deltaT > 0.0) {
        requestedCoolingRate *= availability;
        requestedMassFlowRate = requestedCoolingRate / (this->HeatExchangerEffectiveness * cp * deltaT);
    } else {
        requestedCoolingRate = 0.0;
    }

    PlantUtilities::SetComponentFlowRate(
        state, requestedMassFlowRate, this->InletNodeNum, this->OutletNodeNum, this->plantLoc);
    this->MassFlowRate = inletNode.MassFlowRate;
    this->CoolingRate = std::min(requestedCoolingRate, this->HeatExchangerEffectiveness * this->MassFlowRate * cp * deltaT);
    this->PlantOutletTemperature =
        this->MassFlowRate > 0.0 ? inletNode.Temp + this->CoolingRate / (this->MassFlowRate * cp) : inletNode.Temp;
    PlantUtilities::SafeCopyPlantNode(state, this->InletNodeNum, this->OutletNodeNum);
    outletNode.Temp = this->PlantOutletTemperature;

    this->CoolingEnergy = this->CoolingRate * state.dataHVACGlobal->TimeStepSysSec;
    CurLoad = -this->CoolingRate;
    state.dataIndoorIceRink->SurfaceHeatFlux(this->SurfaceNum) =
        (this->ResurfacingHeatRate - this->CoolingRate) / state.dataSurface->Surface(this->SurfaceNum).Area;
}

void GetIndoorIceRink(EnergyPlusData &state)
{
    static constexpr std::string_view RoutineName = "GetIndoorIceRink";
    auto &data = *state.dataIndoorIceRink;
    auto &inputProcessor = state.dataInputProcessing->inputProcessor;
    auto &shortCut = *state.dataIPShortCut;
    bool errorsFound = false;
    int numAlphas = 0;
    int numNumbers = 0;
    int ioStatus = 0;

    int const numRinks = inputProcessor->getNumObjectsFound(state, ObjectType);
    if (numRinks == 0) {
        ShowSevereError(state, std::format("{}: no {} objects were found.", RoutineName, ObjectType));
        ShowFatalError(state, std::format("{}: errors found in input.", RoutineName));
    }

    data.Rinks.allocate(numRinks);
    data.SurfaceHeatFlux.dimension(state.dataSurface->TotSurfaces, 0.0);

    for (int rinkNum = 1; rinkNum <= numRinks; ++rinkNum) {
        inputProcessor->getObjectItem(state,
                                      ObjectType,
                                      rinkNum,
                                      shortCut.cAlphaArgs,
                                      numAlphas,
                                      shortCut.rNumericArgs,
                                      numNumbers,
                                      ioStatus,
                                      _,
                                      shortCut.lAlphaFieldBlanks,
                                      shortCut.cAlphaFieldNames,
                                      shortCut.cNumericFieldNames);

        auto &rink = data.Rinks(rinkNum);
        rink.Name = shortCut.cAlphaArgs(1);
        rink.availabilitySched = Sched::GetSchedule(state, shortCut.cAlphaArgs(2));
        rink.SurfaceName = shortCut.cAlphaArgs(3);
        rink.InletNodeName = shortCut.cAlphaArgs(4);
        rink.OutletNodeName = shortCut.cAlphaArgs(5);
        rink.iceSurfaceTempSched = Sched::GetSchedule(state, shortCut.cAlphaArgs(6));

        if (rink.availabilitySched == nullptr) {
            ShowSevereItemNotFound(state, {RoutineName, ObjectType, rink.Name}, shortCut.cAlphaFieldNames(2), shortCut.cAlphaArgs(2));
            errorsFound = true;
        }
        if (rink.iceSurfaceTempSched == nullptr) {
            ShowSevereItemNotFound(state, {RoutineName, ObjectType, rink.Name}, shortCut.cAlphaFieldNames(6), shortCut.cAlphaArgs(6));
            errorsFound = true;
        }

        rink.SurfaceNum = Util::FindItemInList(rink.SurfaceName, state.dataSurface->Surface);
        if (rink.SurfaceNum == 0) {
            ShowSevereItemNotFound(state, {RoutineName, ObjectType, rink.Name}, shortCut.cAlphaFieldNames(3), rink.SurfaceName);
            errorsFound = true;
        }

        rink.InletNodeNum = Node::GetOnlySingleNode(state,
                                                    rink.InletNodeName,
                                                    errorsFound,
                                                    Node::ConnectionObjectType::IceRinkIndoor,
                                                    rink.Name,
                                                    Node::FluidType::Water,
                                                    Node::ConnectionType::Inlet,
                                                    Node::CompFluidStream::Primary,
                                                    Node::ObjectIsNotParent);
        rink.OutletNodeNum = Node::GetOnlySingleNode(state,
                                                     rink.OutletNodeName,
                                                     errorsFound,
                                                     Node::ConnectionObjectType::IceRinkIndoor,
                                                     rink.Name,
                                                     Node::FluidType::Water,
                                                     Node::ConnectionType::Outlet,
                                                     Node::CompFluidStream::Primary,
                                                     Node::ObjectIsNotParent);
        Node::TestCompSet(state, ObjectType, rink.Name, rink.InletNodeName, rink.OutletNodeName, "Chilled Water Nodes");

        rink.DesignVolFlowRate = shortCut.rNumericArgs(1);
        rink.IceThickness = shortCut.rNumericArgs(2);
        rink.IceConductivity = shortCut.rNumericArgs(3);
        rink.HeatExchangerEffectiveness = shortCut.rNumericArgs(4);
        rink.ResurfacingWaterMass = shortCut.rNumericArgs(5);
        rink.ResurfacingWaterTemperature = shortCut.rNumericArgs(6);
        rink.ResurfacingDuration = shortCut.rNumericArgs(7) * 60.0;

        if (shortCut.lAlphaFieldBlanks(7)) {
            if (rink.ResurfacingWaterMass != 0.0 || rink.ResurfacingWaterTemperature != 0.0 || rink.ResurfacingDuration != 0.0) {
                ShowSevereError(state, std::format("{}: resurfacing data require a resurfacing schedule for rink \"{}\".", RoutineName, rink.Name));
                errorsFound = true;
            }
        } else {
            rink.resurfacingSched = Sched::GetSchedule(state, shortCut.cAlphaArgs(7));
            if (rink.resurfacingSched == nullptr) {
                ShowSevereItemNotFound(state, {RoutineName, ObjectType, rink.Name}, shortCut.cAlphaFieldNames(7), shortCut.cAlphaArgs(7));
                errorsFound = true;
            } else if (rink.ResurfacingWaterMass <= 0.0 || rink.ResurfacingWaterTemperature <= 0.0 || rink.ResurfacingDuration <= 0.0) {
                ShowSevereError(state,
                                std::format("{}: resurfacing water mass, water temperature and duration must be positive for rink \"{}\".",
                                            RoutineName,
                                            rink.Name));
                errorsFound = true;
            }
        }

        if (rink.DesignVolFlowRate <= 0.0 || rink.IceThickness <= 0.0 || rink.IceConductivity <= 0.0 ||
            rink.HeatExchangerEffectiveness <= 0.0 || rink.HeatExchangerEffectiveness > 1.0) {
            ShowSevereError(state,
                            std::format("{}: design flow, ice thickness, conductivity and heat exchanger effectiveness are invalid for rink \"{}\".",
                                        RoutineName,
                                        rink.Name));
            errorsFound = true;
        }
    }

    if (errorsFound) {
        ShowFatalError(state, std::format("{}: errors found in input.", RoutineName));
    }
}

std::optional<Real64>
iceToSlabHeatTransferRate(Real64 iceConductivity, Real64 rinkArea, Real64 iceThickness, Real64 iceTemperature, Real64 slabTemperature)
{
    if (!std::isfinite(iceConductivity) || !std::isfinite(rinkArea) || !std::isfinite(iceThickness) || !std::isfinite(iceTemperature) ||
        !std::isfinite(slabTemperature) || iceConductivity <= 0.0 || rinkArea <= 0.0 || iceThickness <= 0.0) {
        return std::nullopt;
    }

    return iceConductivity * rinkArea / iceThickness * (iceTemperature - slabTemperature);
}

std::optional<Real64> resurfacingHeatRate(Real64 waterMass,
                                          Real64 waterTemperature,
                                          Real64 iceSurfaceTemperature,
                                          Real64 durationSeconds,
                                          Real64 scheduleFraction)
{
    if (!std::isfinite(waterMass) || !std::isfinite(waterTemperature) || !std::isfinite(iceSurfaceTemperature) ||
        !std::isfinite(durationSeconds) || !std::isfinite(scheduleFraction) || waterMass < 0.0 || waterTemperature < 0.0 ||
        iceSurfaceTemperature > 0.0 || durationSeconds <= 0.0 || scheduleFraction < 0.0 || scheduleFraction > 1.0) {
        return std::nullopt;
    }

    Real64 const energyPerMass = WaterSpecificHeat * waterTemperature + WaterFusionEnthalpy - IceSpecificHeat * iceSurfaceTemperature;
    return waterMass * scheduleFraction * energyPerMass / durationSeconds;
}

} // namespace EnergyPlus::IndoorIceRink
