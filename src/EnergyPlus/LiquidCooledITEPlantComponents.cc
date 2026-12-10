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
#include <cassert>
#include <format>
#include <string>
#include <string_view>
#include <vector>

// EnergyPlus Headers
#include <EnergyPlus/Autosizing/Base.hh>
#include <EnergyPlus/BranchNodeConnections.hh>
#include <EnergyPlus/CurveManager.hh>
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/DataHVACGlobals.hh>
#include <EnergyPlus/DataHeatBalance.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/DataSizing.hh>
#include <EnergyPlus/General.hh>
#include <EnergyPlus/HeatBalanceInternalHeatGains.hh>
#include <EnergyPlus/InputProcessing/InputProcessor.hh>
#include <EnergyPlus/InternalHeatGains.hh>
#include <EnergyPlus/LiquidCooledITEPlantComponents.hh>
#include <EnergyPlus/NodeInputManager.hh>
#include <EnergyPlus/OutputProcessor.hh>
#include <EnergyPlus/Plant/DataPlant.hh>
#include <EnergyPlus/PlantUtilities.hh>
#include <EnergyPlus/ScheduleManager.hh>
#include <EnergyPlus/UtilityRoutines.hh>

namespace EnergyPlus::LiquidCooledITEPlantComponents {

void getColdPlateInput(EnergyPlusData &state)
{
    if (state.dataLiquidCooledITE->getInputs) {
        state.dataLiquidCooledITE->getInputs = false;
        CoilCoolingITEColdPlateData::processInputForCoilCoolingITEColdPlate(state);
    }
}

PlantComponent *CoilCoolingITEColdPlateData::factory(EnergyPlusData &state, const std::string &objectName)
{
    getColdPlateInput(state);
    for (auto &coldPlate : state.dataLiquidCooledITE->coldPlates) {
        if (coldPlate.name == Util::makeUPPER(objectName)) {
            return &coldPlate;
        }
    }
    ShowFatalError(state, std::format("Coil:Cooling:ITE:ColdPlate factory: could not find object named: {}", objectName));
    return nullptr;
}

void CoilCoolingITEColdPlateData::setupOutputVariables(EnergyPlusData &state)
{
    SetupOutputVariable(state,
                        "Coil Cooling ITE Cold Plate Heat Transfer Rate",
                        Constant::Units::W,
                        this->heatRemovedByFluid,
                        OutputProcessor::TimeStepType::System,
                        OutputProcessor::StoreType::Average,
                        this->name);
    SetupOutputVariable(state,
                        "Coil Cooling ITE Cold Plate Heat Transfer Energy",
                        Constant::Units::J,
                        this->heatRemovedByFluidEnergy,
                        OutputProcessor::TimeStepType::System,
                        OutputProcessor::StoreType::Sum,
                        this->name);
    SetupOutputVariable(state,
                        "Coil Cooling ITE Cold Plate Zone Heat Gain Rate",
                        Constant::Units::W,
                        this->zoneHeatGainRate,
                        OutputProcessor::TimeStepType::System,
                        OutputProcessor::StoreType::Average,
                        this->name);
    SetupOutputVariable(state,
                        "Coil Cooling ITE Cold Plate Zone Heat Gain Energy",
                        Constant::Units::J,
                        this->zoneHeatGainEnergy,
                        OutputProcessor::TimeStepType::System,
                        OutputProcessor::StoreType::Sum,
                        this->name);
    SetupOutputVariable(state,
                        "Coil Cooling ITE Cold Plate Case Temperature",
                        Constant::Units::C,
                        this->caseTemperature,
                        OutputProcessor::TimeStepType::System,
                        OutputProcessor::StoreType::Average,
                        this->name);
    SetupOutputVariable(state,
                        "Coil Cooling ITE Cold Plate Inlet Temperature",
                        Constant::Units::C,
                        this->inletTemp,
                        OutputProcessor::TimeStepType::System,
                        OutputProcessor::StoreType::Average,
                        this->name);
    SetupOutputVariable(state,
                        "Coil Cooling ITE Cold Plate Outlet Temperature",
                        Constant::Units::C,
                        this->outletTemp,
                        OutputProcessor::TimeStepType::System,
                        OutputProcessor::StoreType::Average,
                        this->name);
    SetupOutputVariable(state,
                        "Coil Cooling ITE Cold Plate Mass Flow Rate",
                        Constant::Units::kg_s,
                        this->massFlowRate,
                        OutputProcessor::TimeStepType::System,
                        OutputProcessor::StoreType::Average,
                        this->name);
    SetupOutputVariable(state,
                        "Coil Cooling ITE Cold Plate Auxiliary Electric Power",
                        Constant::Units::W,
                        this->auxElecPower,
                        OutputProcessor::TimeStepType::System,
                        OutputProcessor::StoreType::Average,
                        this->name);
    SetupOutputVariable(state,
                        "Coil Cooling ITE Cold Plate Auxiliary Electric Energy",
                        Constant::Units::J,
                        this->auxElecEnergy,
                        OutputProcessor::TimeStepType::System,
                        OutputProcessor::StoreType::Sum,
                        this->name,
                        Constant::eResource::Electricity,
                        OutputProcessor::Group::Plant,
                        OutputProcessor::EndUseCat::Cooling,
                        this->endUseSubcategory);
    SetupOutputVariable(state,
                        "Coil Cooling ITE Cold Plate Effective Thermal Resistance",
                        Constant::Units::K_W,
                        this->effectiveThermalResistance,
                        OutputProcessor::TimeStepType::System,
                        OutputProcessor::StoreType::Average,
                        this->name);
}

void CoilCoolingITEColdPlateData::simulate(EnergyPlusData &state,
                                           [[maybe_unused]] const PlantLocation &calledFromLocation,
                                           [[maybe_unused]] bool FirstHVACIteration,
                                           [[maybe_unused]] Real64 &CurLoad,
                                           [[maybe_unused]] bool RunFlag)
{
    if (this->myEnvrnFlag && state.dataGlobal->BeginEnvrnFlag) {
        this->setMassFlowRates(state);
        PlantUtilities::InitComponentNodes(state, 0.0, this->plateCount() * this->maximumMassFlowRate, this->inletNode, this->outletNode);
        this->heatRemovedByFluid = 0.0;
        this->heatRemovedByFluidEnergy = 0.0;
        this->zoneHeatGainRate = 0.0;
        this->zoneHeatGainEnergy = 0.0;
        this->caseTemperature = this->targetCaseOperatingTemperature; // the chip starts at the target case operating temperature
        this->outletTemp = state.dataLoopNodes->Node(this->inletNode).Temp;
        this->massFlowRate = 0.0;
        this->auxElecPower = 0.0;
        this->auxElecEnergy = 0.0;
        this->myEnvrnFlag = false;
    }
    if (!state.dataGlobal->BeginEnvrnFlag) {
        this->myEnvrnFlag = true;
    }

    this->doPhysics(state);
    this->report(state);
}

void CoilCoolingITEColdPlateData::onInitLoopEquip(EnergyPlusData &state, [[maybe_unused]] const PlantLocation &calledFromLocation)
{
    if (this->myPlantScanFlag) {
        bool errFlag = false;
        PlantUtilities::ScanPlantLoopsForObject(state, this->name, DataPlant::PlantEquipmentType::CoilCoolingITEColdPlate, this->plantLoc, errFlag);
        if (errFlag) {
            ShowFatalError(state, std::format("Coil:Cooling:ITE:ColdPlate: plant loop scan failed for object \"{}\"", this->name));
        }
        this->myPlantScanFlag = false;
    }

    this->sizeColdPlate(state);
}

void CoilCoolingITEColdPlateData::oneTimeInit_new(EnergyPlusData &state)
{
    this->setupOutputVariables(state);
}

Real64 CoilCoolingITEColdPlateData::getAdjustedThermalResistance(EnergyPlusData &state, Real64 flowRatio) const
{
    Real64 const modifier =
        (this->thermalResistanceModifierCurveIndex > 0) ? Curve::CurveValue(state, this->thermalResistanceModifierCurveIndex, flowRatio) : 1.0;
    return this->thermalResistance * modifier;
}

void CoilCoolingITEColdPlateData::checkThermalResistance(EnergyPlusData &state, Real64 const resistance, Real64 const flowRatio) const
{
    // The thermal resistance is checked where it is applied, not in getAdjustedThermalResistance, because the curve is also evaluated at flow
    // ratios where the resistance is not used (no flow). A curve that is positive at a flow ratio of 1.0 can be zero or negative at others.
    if (resistance <= 0.0) {
        ShowFatalError(state,
                       std::format("Thermal resistance for the Coil:Cooling:ITE:ColdPlate \"{}\" is 0 or negative ({:.5f} K/W) for a flow ratio of "
                                   "{:.3f}. Check the nominal thermal resistance and the thermal resistance modifier curve.",
                                   this->name,
                                   resistance,
                                   flowRatio));
    }
}

Real64 CoilCoolingITEColdPlateData::getReferenceTemperature(EnergyPlusData &state) const
{
    int const plantSizingNum = this->plantLoc.loop->PlantSizNum;
    return (plantSizingNum > 0) ? state.dataSize->PlantSizData(plantSizingNum).ExitTemp : Constant::CWInitConvTemp;
}

Real64 CoilCoolingITEColdPlateData::getDesignResistance(EnergyPlusData &state) const
{
    Real64 const designResistance = this->getAdjustedThermalResistance(state, 1.0);

    if (designResistance <= 0.0) {
        ShowFatalError(state,
                       std::format("Thermal resistance for the Coil:Cooling:ITE:ColdPlate \"{}\" is 0 or negative for a flow ratio of 1.0. "
                                   "Check the nominal thermal resistance and the thermal resistance modifier curve.",
                                   this->name));
    }
    return designResistance;
}

Real64 CoilCoolingITEColdPlateData::getDesignLoad(EnergyPlusData &state, Real64 inletFluidTemperature, Real64 outletFluidTemperature)
{
    Real64 const adjustedThermalResistance = this->getDesignResistance(state);

    if (this->thermalResistanceMethod == ThermalResistanceMethod::Standard) {
        return (this->targetCaseOperatingTemperature - inletFluidTemperature) / adjustedThermalResistance;
    }

    if (this->thermalResistanceMethod == ThermalResistanceMethod::LMTD) {
        if (this->targetCaseOperatingTemperature <= outletFluidTemperature) {
            ShowFatalError(state,
                           std::format("Coil:Cooling:ITE:ColdPlate \"{}\": Target Case Operating Temperature ({:.2f} C) must be greater than "
                                       "the plant loop design outlet temperature ({:.2f} C) when using the LMTD method.",
                                       this->name,
                                       this->targetCaseOperatingTemperature,
                                       outletFluidTemperature));
        }
        Real64 const caseToOutlet = this->targetCaseOperatingTemperature - outletFluidTemperature;
        Real64 const caseToInlet = this->targetCaseOperatingTemperature - inletFluidTemperature;
        Real64 logMeanTemperatureDifference = (caseToOutlet - caseToInlet) / std::log(caseToOutlet / caseToInlet);
        return logMeanTemperatureDifference / adjustedThermalResistance;
    }

    ShowFatalError(state, std::format("CoilCoolingITEColdPlateData: Unknown thermal resistance method for object \"{}\"", this->name));
    return 0.0;
}

void CoilCoolingITEColdPlateData::sizeColdPlate(EnergyPlusData &state)
{
    static constexpr std::string_view routineName("sizeColdPlate");
    static constexpr std::string_view objectType("Coil:Cooling:ITE:ColdPlate");

    int const plantSizingNum = this->plantLoc.loop->PlantSizNum;

    // Nominal flow rate from the plant loop design conditions, also used for hard-sized comparison reporting
    Real64 designFlowRate = 0.0;
    Real64 designLoad = 0.0;
    bool const loadBased = (this->nominalFlowSizingBasis == NominalFlowSizingBasis::MaximumITELoad);
    Real64 maxITELoad = 0.0;     // maximum IT load of one cold plate: paired object design load plus load schedule maximum [W]
    Real64 loadLimit = 0.0;      // heat the cold plate transfers at the maximum case temperature [W]
    bool loadWasLimited = false; // true if the design load was limited to loadLimit
    if (loadBased) {
        if (this->pairedITEquipmentNum > 0) {
            // The design load of the paired object is for one rack; the load it passes at run time includes its Multiplier and is divided
            // by nIte, so the same applies here (nIte is 1 for Follow IT Equipment Multipliers = None)
            Real64 const iteMultiplier = state.dataHeatBal->ZoneITELiquidCooled(this->pairedITEquipmentNum).Multiplier;
            maxITELoad += InternalHeatGains::GetITEColdPlateDesignLoadPerPlate(state, this->name) * iteMultiplier / this->nIte;
        }
        if (this->itLoadSchedule != nullptr) {
            maxITELoad += this->itLoadSchedule->getMaxVal(state);
        }
        if (maxITELoad <= 0.0 && this->nominalFlowRateWasAutoSized) {
            ShowSevereError(state, std::format("{}: Coil:Cooling:ITE:ColdPlate \"{}\"", routineName, this->name));
            ShowContinueError(state,
                              std::format("Nominal Flow Rate Sizing Basis = MaximumITELoad requires a maximum IT load greater than 0 W from the "
                                          "paired ElectricEquipment:ITE:LiquidCooled object and the IT Equipment Load Schedule, but the maximum "
                                          "is {:.2f} W.",
                                          maxITELoad));
            ShowFatalError(state, std::format("{}: Preceding condition causes termination.", routineName));
        } else if (maxITELoad <= 0.0 && state.dataPlnt->PlantFinalSizesOkayToReport) {
            // The nominal flow rate is hard-sized, so the basis is only used for the comparison report, which is skipped
            ShowWarningError(state, std::format("{}: Coil:Cooling:ITE:ColdPlate \"{}\"", routineName, this->name));
            ShowContinueError(state,
                              std::format("Nominal Flow Rate Sizing Basis = MaximumITELoad, but the maximum IT load from the paired "
                                          "ElectricEquipment:ITE:LiquidCooled object and the IT Equipment Load Schedule is {:.2f} W. The design "
                                          "flow rate is not calculated for comparison with the specified nominal flow rate.",
                                          maxITELoad));
        }
    }
    if (plantSizingNum > 0) {
        auto const &plantSizing = state.dataSize->PlantSizData(plantSizingNum);
        if (plantSizing.DeltaT > 0.0) {
            Real64 const cp = this->plantLoc.loop->glycol->getSpecificHeat(state, plantSizing.ExitTemp, routineName);
            Real64 const rho = this->plantLoc.loop->glycol->getDensity(state, this->getReferenceTemperature(state), routineName);
            // ExitTemp is the loop supply (inlet to cold plate); ExitTemp+DeltaT is the return (outlet from cold plate)
            if (loadBased) {
                // The maximum IT load, limited to the heat one cold plate can transfer at the maximum case temperature
                loadLimit = (this->maximumCaseTemperature - plantSizing.ExitTemp) / this->getDesignResistance(state);
                loadWasLimited = (this->sizingFactor * maxITELoad > loadLimit);
                designLoad = std::min(this->sizingFactor * maxITELoad, loadLimit);
            } else {
                designLoad = this->sizingFactor * this->getDesignLoad(state, plantSizing.ExitTemp, plantSizing.ExitTemp + plantSizing.DeltaT);
            }
            if (designLoad > 0.0) {
                designFlowRate = designLoad / (plantSizing.DeltaT * cp * rho);
            }
        }
    }

    if (this->nominalFlowRateWasAutoSized) {
        if (plantSizingNum == 0) {
            ShowFatalError(
                state,
                std::format("sizeColdPlate: A Sizing:Plant object could not be found for the loop that includes this Cold Plate object  =\"{}\"",
                            this->name));
        }
        if (designFlowRate <= 0.0) {
            ShowSevereError(state, std::format("{}: Coil:Cooling:ITE:ColdPlate \"{}\"", routineName, this->name));
            ShowContinueError(state,
                              std::format("Autosizing the nominal liquid flow rate requires a design load greater than 0 W, but the calculated "
                                          "design load is {:.2f} W.",
                                          designLoad));
            if (loadBased) {
                ShowContinueError(state,
                                  std::format("Maximum Case Temperature = {:.2f} C; plant loop design supply (cold plate inlet) temperature "
                                              "from Sizing:Plant = {:.2f} C.",
                                              this->maximumCaseTemperature,
                                              state.dataSize->PlantSizData(plantSizingNum).ExitTemp));
                ShowContinueError(state,
                                  "Check that the Maximum Case Temperature is greater than the Sizing:Plant Design Loop Exit Temperature, "
                                  "and that the cold plate thermal resistance (and thermal resistance modifier curve) is positive.");
            } else {
                ShowContinueError(state,
                                  std::format("Target Case Operating Temperature = {:.2f} C; plant loop design supply (cold plate inlet) "
                                              "temperature from Sizing:Plant = {:.2f} C.",
                                              this->targetCaseOperatingTemperature,
                                              state.dataSize->PlantSizData(plantSizingNum).ExitTemp));
                ShowContinueError(state,
                                  "Check that the Target Case Operating Temperature is greater than the Sizing:Plant Design Loop Exit "
                                  "Temperature, and that the cold plate thermal resistance (and thermal resistance modifier curve) is positive.");
            }
            ShowContinueError(state, "Alternatively, enter a hard-sized Nominal Liquid Flow Rate instead of Autosize.");
            ShowFatalError(state, std::format("{}: Preceding condition causes termination.", routineName));
        }
        this->nominalFlowRate = designFlowRate;
        if (state.dataPlnt->PlantFinalSizesOkayToReport) {
            BaseSizer::reportSizerOutput(state, objectType, this->name, "Design Size Nominal Liquid Flow Rate [m3/s]", this->nominalFlowRate);
        }
        if (state.dataPlnt->PlantFirstSizesOkayToReport) {
            BaseSizer::reportSizerOutput(state, objectType, this->name, "Initial Design Size Nominal Liquid Flow Rate [m3/s]", this->nominalFlowRate);
        }
    } else if (state.dataPlnt->PlantFinalSizesOkayToReport) {
        if (designFlowRate > 0.0) {
            BaseSizer::reportSizerOutput(state,
                                         objectType,
                                         this->name,
                                         "Design Size Nominal Liquid Flow Rate [m3/s]",
                                         designFlowRate,
                                         "User-Specified Nominal Liquid Flow Rate [m3/s]",
                                         this->nominalFlowRate);
            if (state.dataGlobal->DisplayExtraWarnings &&
                (std::abs(designFlowRate - this->nominalFlowRate) / this->nominalFlowRate) > state.dataSize->AutoVsHardSizingThreshold) {
                ShowMessage(state, std::format("sizeColdPlate: Potential issue with equipment sizing for {}", this->name));
                ShowContinueError(state, std::format("User-Specified Nominal Liquid Flow Rate of {:.5f} [m3/s]", this->nominalFlowRate));
                ShowContinueError(state, std::format("differs from Design Size Nominal Liquid Flow Rate of {:.5f} [m3/s]", designFlowRate));
                ShowContinueError(state, "This may, or may not, indicate mismatched component sizes.");
                ShowContinueError(state, "Verify that the value entered is intended and is consistent with other components.");
            }
        } else {
            BaseSizer::reportSizerOutput(state, objectType, this->name, "User-Specified Nominal Liquid Flow Rate [m3/s]", this->nominalFlowRate);
        }
    }

    if (this->maximumFlowRateWasAutoSized) {
        this->maximumFlowRate = this->nominalFlowRate;
        if (state.dataPlnt->PlantFinalSizesOkayToReport) {
            BaseSizer::reportSizerOutput(state, objectType, this->name, "Design Size Maximum Liquid Flow Rate [m3/s]", this->maximumFlowRate);
        }
        if (state.dataPlnt->PlantFirstSizesOkayToReport) {
            BaseSizer::reportSizerOutput(state, objectType, this->name, "Initial Design Size Maximum Liquid Flow Rate [m3/s]", this->maximumFlowRate);
        }
    } else if (this->maximumFlowRate > 0.0) {
        if (state.dataPlnt->PlantFinalSizesOkayToReport) {
            BaseSizer::reportSizerOutput(state, objectType, this->name, "User-Specified Maximum Liquid Flow Rate [m3/s]", this->maximumFlowRate);
        }
        if (this->nominalFlowRateWasAutoSized && state.dataPlnt->PlantFirstSizesOkayToFinalize && this->maximumFlowRate < this->nominalFlowRate) {
            ShowSevereError(state,
                            std::format("{}: Maximum Liquid Flow Rate ({:.6f} m3/s) is less than the autosized Nominal Liquid Flow Rate "
                                        "({:.6f} m3/s) for object \"{}\"",
                                        objectType,
                                        this->maximumFlowRate,
                                        this->nominalFlowRate,
                                        this->name));
            ShowFatalError(state, "Preceding sizing errors cause program termination");
        }
    }

    if (designLoad > 0.0 && state.dataPlnt->PlantFinalSizesOkayToReport) {
        BaseSizer::reportSizerOutput(state, objectType, this->name, "Design Size Design Load [W]", designLoad);
    }

    // The sizing results are for one cold plate; N tells how many cold plates the object stands for
    if (state.dataPlnt->PlantFinalSizesOkayToReport) {
        BaseSizer::reportSizerOutput(state, objectType, this->name, "Number of Cold Plates Represented", this->plateCount());
    }

    if (loadBased && maxITELoad > 0.0 && plantSizingNum > 0 && state.dataPlnt->PlantFinalSizesOkayToReport) {
        this->checkDesignLoadCapability(state, maxITELoad, loadLimit, loadWasLimited);
    }

    PlantUtilities::RegisterPlantCompDesignFlow(state, this->inletNode, this->plateCount() * this->nominalFlowRate);
    this->setMassFlowRates(state);
}

void CoilCoolingITEColdPlateData::checkDesignLoadCapability(EnergyPlusData &state,
                                                            Real64 const maxITELoad,
                                                            Real64 const loadLimit,
                                                            bool const loadWasLimited)
{
    // Warns if the cold plate cannot carry the maximum IT load at its maximum flow without exceeding the maximum case temperature
    static constexpr std::string_view routineName("checkDesignLoadCapability");
    static constexpr std::string_view objectType("Coil:Cooling:ITE:ColdPlate");

    auto const &plantSizing = state.dataSize->PlantSizData(this->plantLoc.loop->PlantSizNum);
    if (plantSizing.DeltaT <= 0.0) {
        return;
    }
    Real64 const inletTemperature = plantSizing.ExitTemp;

    if (this->maximumCaseTemperature <= inletTemperature + plantSizing.DeltaT) {
        ShowWarningError(state, std::format("{}: {} \"{}\"", routineName, objectType, this->name));
        ShowContinueError(state,
                          std::format("Maximum Case Temperature ({:.2f} C) is not greater than the Sizing:Plant loop design return temperature "
                                      "({:.2f} C).",
                                      this->maximumCaseTemperature,
                                      inletTemperature + plantSizing.DeltaT));
        ShowContinueError(state,
                          "The coolant cannot reach the loop design temperature difference without the case exceeding its maximum temperature.");
    }

    // The flow rates are greater than 0 here: the inputs have a minimum greater than 0 and an autosized nominal flow rate is checked in sizeColdPlate
    Real64 const maximumFlow = (this->maximumFlowRate > 0.0) ? this->maximumFlowRate : this->nominalFlowRate;
    assert(this->nominalFlowRate > 0.0 && maximumFlow > 0.0);
    Real64 const cp = this->plantLoc.loop->glycol->getSpecificHeat(state, inletTemperature, routineName);
    Real64 const rho = this->plantLoc.loop->glycol->getDensity(state, this->getReferenceTemperature(state), routineName);
    Real64 const capacityRate = rho * maximumFlow * cp; // m_dot * cp at the maximum flow [W/K]
    Real64 const resistance = this->getAdjustedThermalResistance(state, maximumFlow / this->nominalFlowRate);
    this->checkThermalResistance(state, resistance, maximumFlow / this->nominalFlowRate);

    Real64 requiredCaseTemperature = 0.0; // case temperature needed to transfer the maximum IT load at the maximum flow [C]
    if (this->thermalResistanceMethod == ThermalResistanceMethod::LMTD) {
        Real64 const effectiveness = 1.0 - std::exp(-1.0 / (capacityRate * resistance));
        requiredCaseTemperature = inletTemperature + maxITELoad / (capacityRate * effectiveness);
    } else {
        requiredCaseTemperature = inletTemperature + maxITELoad * std::max(resistance, 1.0 / capacityRate);
    }

    if (requiredCaseTemperature > this->maximumCaseTemperature) {
        ShowWarningError(state, std::format("{}: {} \"{}\"", routineName, objectType, this->name));
        ShowContinueError(state,
                          std::format("The cold plate cannot transfer the maximum IT load ({:.2f} W) at its maximum "
                                      "liquid flow rate without the case temperature ({:.2f} C) exceeding the Maximum Case Temperature ({:.2f} C).",
                                      maxITELoad,
                                      requiredCaseTemperature,
                                      this->maximumCaseTemperature));
        ShowContinueError(state,
                          std::format("The heat the cold plate transfers at the Maximum Case Temperature is limited to {:.2f} W. The design "
                                      "load used for autosizing {} limited to this value.",
                                      loadLimit,
                                      loadWasLimited ? "was" : "was not"));
        ShowContinueError(state, "During operation the heat that is not removed by the coolant is added to the zone.");
    }
}

void CoilCoolingITEColdPlateData::setMassFlowRates(EnergyPlusData &state)
{
    static constexpr std::string_view routineName("CoilCoolingITEColdPlateData::setMassFlowRates");
    Real64 const rho = this->plantLoc.loop->glycol->getDensity(state, this->getReferenceTemperature(state), routineName);
    this->nominalMassFlowRate = this->nominalFlowRate * rho;
    this->maximumMassFlowRate = (this->maximumFlowRate > 0.0) ? this->maximumFlowRate * rho : this->nominalMassFlowRate;
}

void CoilCoolingITEColdPlateData::doPhysics(EnergyPlusData &state)
{
    Real64 coolantFlow = 0.0;

    Real64 const loadFromSchedule = (this->itLoadSchedule != nullptr) ? this->itLoadSchedule->getCurrentVal() : 0.0;
    if (loadFromSchedule < 0.0) {
        ShowFatalError(state,
                       std::format("Coil:Cooling:ITE:ColdPlate \"{}\": IT equipment load schedule value is negative ({:.2f} W). "
                                   "The load schedule must be non-negative.",
                                   this->name,
                                   loadFromSchedule));
    }
    if (this->loadFromITEquipment < 0.0) {
        ShowFatalError(state,
                       std::format("Coil:Cooling:ITE:ColdPlate \"{}\": IT equipment load from paired equipment is negative ({:.2f} W). "
                                   "This is an unexpected condition; check the paired ElectricEquipment:ITE:LiquidCooled object.",
                                   this->name,
                                   this->loadFromITEquipment));
    }
    // The load of the paired equipment includes its multiplier, so one plate sees its share of it; the schedule is already per plate.
    // Everything below is per plate. The plant-side results are N times the per-plate values, and the zone heat gain is the total
    // shortfall divided by the multiplier of the zone that receives it, because the gain is applied to every copy of the zone.
    Real64 const plates = this->plateCount();
    Real64 const load = this->loadFromITEquipment / this->nIte + loadFromSchedule;
    Real64 const zoneGainPerPlate = plates / this->plateZoneMultiplier; // converts a per-plate shortfall to the zone heat gain per zone copy

    // Check if the component is running
    Real64 const running = this->availabilitySchedule->getCurrentVal();

    // Auxiliary power runs whenever the cold plate is available, regardless of IT load
    this->auxElecPower = (running > 0.0) ? plates * this->auxPower : 0.0;

    // No load or not running
    if (load <= 0.0 || running <= 0.0) {
        this->heatRemovedByFluid = 0.0;
        this->zoneHeatGainRate = zoneGainPerPlate * load; // unmet load goes to zone when unavailable
        this->effectiveThermalResistance = 0.0;
        // The case temperature cannot be computed without cooling or without a load, so the last value is held (the target case operating
        // temperature at the start of each environment). This is a reporting convention, not a prediction: there is no transient chip
        // model (Tc = f(t, load)), and the chip is assumed to stay at its last temperature while the heat goes to the zone.
        this->inletTemp = state.dataLoopNodes->Node(this->inletNode).Temp;
        this->outletTemp = this->inletTemp;
        // No flow is requested, but the plant can still impose flow (e.g. another component on the same branch), and the coolant then passes
        // through without picking up heat: the reported flow is what was delivered
        PlantUtilities::SetComponentFlowRate(state, coolantFlow, this->inletNode, this->outletNode, this->plantLoc);
        this->massFlowRate = coolantFlow;
        return;
    }

    this->inletTemp = state.dataLoopNodes->Node(this->inletNode).Temp;
    Real64 const coolantInletTemp = this->inletTemp;
    Real64 const cp = this->plantLoc.loop->glycol->getSpecificHeat(state, coolantInletTemp, "CoilCoolingITEColdPlateData::doPhysics");

    Real64 const nominalFlow = this->nominalMassFlowRate;
    Real64 const maximumFlow = this->maximumMassFlowRate;

    // Heat removal capacity at a given flow, thermal resistance and case temperature. The coolant cannot leave warmer than the case,
    // so the Standard method is limited by mdot * cp * (T_case - T_in); the LMTD effectiveness already enforces this limit.
    auto heatTransferCapacity = [this, cp, coolantInletTemp](Real64 const massFlow, Real64 const resistance, Real64 const caseTemp) {
        if (massFlow <= 0.0) {
            return 0.0;
        }
        Real64 const capacity = (this->thermalResistanceMethod == ThermalResistanceMethod::LMTD)
                                    ? massFlow * cp * (1.0 - std::exp(-1.0 / (massFlow * cp * resistance))) * (caseTemp - coolantInletTemp)
                                    : std::min(1.0 / resistance, massFlow * cp) * (caseTemp - coolantInletTemp);
        // Coolant warmer than the case cannot remove heat; it must not add heat to the chip either
        return std::max(0.0, capacity);
    };

    // Determine the mass flow rate based on the flow mode and the load to be removed
    if (this->flowMode == DataPlant::FlowMode::Constant) {
        coolantFlow = nominalFlow;
    } else { // Variable flow mode
        // returns the load achievable at a given mass flow rate and target temperature
        auto loadCalculated = [this, &state, &heatTransferCapacity, nominalFlow](Real64 const massFlow, Real64 const targetTemp) {
            Real64 coldPlateThermalResistance = this->getAdjustedThermalResistance(state, massFlow / nominalFlow);
            if (massFlow > 0.0) { // the resistance is not used at zero flow
                this->checkThermalResistance(state, coldPlateThermalResistance, massFlow / nominalFlow);
            }
            return heatTransferCapacity(massFlow, coldPlateThermalResistance, targetTemp);
        };

        // Finds the flow that removes the load at the given case temperature; false if the load cannot be met at maximum flow.
        // The capacity is zero at zero flow, so the search always starts from zero flow.
        auto solveForFlow = [&](Real64 const targetTemp) {
            auto residual = [&loadCalculated, targetTemp, load](Real64 const massFlow) { return loadCalculated(massFlow, targetTemp) - load; };
            if (residual(maximumFlow) < 0.0) {
                return false;
            }
            int SolFla;
            General::SolveRoot(state, 1.0e-3, 500, SolFla, coolantFlow, residual, 0.0, maximumFlow);
            return SolFla >= 0;
        };

        // First meet the target operating temperature, then allow the case to rise to the maximum temperature;
        // otherwise use the maximum flow rate and the heat that cannot be removed is added to the zone heat gain
        if (!solveForFlow(this->targetCaseOperatingTemperature) && !solveForFlow(this->maximumCaseTemperature)) {
            coolantFlow = maximumFlow;
        }
    }
    // The plant is asked for the flow of all plates and can deliver less (a flow-limited loop): the per-plate flow is what was delivered
    Real64 plantFlow = plates * coolantFlow;
    PlantUtilities::SetComponentFlowRate(state, plantFlow, this->inletNode, this->outletNode, this->plantLoc);
    coolantFlow = plantFlow / plates;
    this->massFlowRate = plantFlow;

    // If the flow is zero, all of the load goes to the zone and the last case temperature is held (see above).
    if (coolantFlow <= 0.0) {
        this->heatRemovedByFluid = 0.0;
        this->zoneHeatGainRate = zoneGainPerPlate * load;
        this->effectiveThermalResistance = 0.0;
        this->outletTemp = coolantInletTemp;
        return;
    }

    // Flow is known check cold plate maximum heat transfer rate
    Real64 coldPlateThermalResistance = this->getAdjustedThermalResistance(state, coolantFlow / nominalFlow);
    this->checkThermalResistance(state, coldPlateThermalResistance, coolantFlow / nominalFlow);
    this->effectiveThermalResistance = coldPlateThermalResistance;
    Real64 const maxHeatTransferRate = heatTransferCapacity(coolantFlow, coldPlateThermalResistance, this->maximumCaseTemperature);

    // Determine how much of the load is met by the fluid and how much spills to the zone
    Real64 const heatRemovedPerPlate = std::min(load, maxHeatTransferRate);
    this->heatRemovedByFluid = plates * heatRemovedPerPlate;
    this->zoneHeatGainRate = zoneGainPerPlate * (load - heatRemovedPerPlate);

    // Chip case temperature
    if (this->thermalResistanceMethod == ThermalResistanceMethod::LMTD && coolantFlow > 0.0) {
        Real64 const effectiveness = 1.0 - std::exp(-1.0 / (coolantFlow * cp * coldPlateThermalResistance));
        this->caseTemperature = coolantInletTemp + heatRemovedPerPlate / (coolantFlow * cp * effectiveness);
    } else {
        // When limited by the coolant energy balance, the coolant leaves at the case temperature
        this->caseTemperature = coolantInletTemp + heatRemovedPerPlate * std::max(coldPlateThermalResistance, 1.0 / (coolantFlow * cp));
    }

    // Store outlet temperature — node update happens in report() via SafeCopyPlantNode
    this->outletTemp = (coolantFlow > 0.0) ? coolantInletTemp + heatRemovedPerPlate / (coolantFlow * cp) : coolantInletTemp;
}

void CoilCoolingITEColdPlateData::report(EnergyPlusData &state)
{
    Real64 const reportingInterval = state.dataHVACGlobal->TimeStepSysSec;

    this->heatRemovedByFluidEnergy = this->heatRemovedByFluid * reportingInterval;
    this->auxElecEnergy = this->auxElecPower * reportingInterval;
    this->zoneHeatGainEnergy = this->zoneHeatGainRate * reportingInterval;

    PlantUtilities::SafeCopyPlantNode(state, this->inletNode, this->outletNode);
    state.dataLoopNodes->Node(this->outletNode).Temp = this->outletTemp;
}

void CoilCoolingITEColdPlateData::processInputForCoilCoolingITEColdPlate(EnergyPlusData &state)
{
    static constexpr std::string_view routineName("processInputForCoilCoolingITEColdPlate");
    bool errorsFound = false;
    const std::string cCurrentModuleObject = "Coil:Cooling:ITE:ColdPlate";
    auto *ip = state.dataInputProcessing->inputProcessor.get();

    auto const instances = ip->epJSON.find(cCurrentModuleObject);
    if (instances == ip->epJSON.end()) {
        return;
    }
    auto const &schemaProps = ip->getObjectSchemaProps(state, cCurrentModuleObject);
    state.dataLiquidCooledITE->coldPlates.reserve(instances.value().size());
    std::vector<std::string> plateZoneNames; // zone of each cold plate (the zone of the space for a space name), for the multiplier messages
    plateZoneNames.reserve(instances.value().size());

    for (auto instance = instances.value().begin(); instance != instances.value().end(); ++instance) {
        auto const &fields = instance.value();
        std::string const thisObjectName = instance.key();
        ip->markObjectAsUsed(cCurrentModuleObject, thisObjectName);

        CoilCoolingITEColdPlateData thisColdPlate;
        thisColdPlate.name = Util::makeUPPER(thisObjectName);

        ErrorObjectHeader const eoh{routineName, cCurrentModuleObject, thisColdPlate.name};

        // Get schedules
        std::string const availSchedName = ip->getAlphaFieldValue(fields, schemaProps, "availability_schedule_name");
        if (availSchedName.empty()) {
            thisColdPlate.availabilitySchedule = Sched::GetScheduleAlwaysOn(state);
        } else if ((thisColdPlate.availabilitySchedule = Sched::GetSchedule(state, availSchedName)) == nullptr) {
            ShowSevereItemNotFound(state, eoh, "Availability Schedule Name", availSchedName);
            errorsFound = true;
        }
        std::string const loadSchedName = ip->getAlphaFieldValue(fields, schemaProps, "it_equipment_load_schedule_name");
        if (!loadSchedName.empty() && (thisColdPlate.itLoadSchedule = Sched::GetSchedule(state, loadSchedName)) == nullptr) {
            ShowSevereItemNotFound(state, eoh, "IT Equipment Load Schedule Name", loadSchedName);
            errorsFound = true;
        }

        // Get the numeric fields
        thisColdPlate.thermalResistance = ip->getRealFieldValue(fields, schemaProps, "nominal_thermal_resistance");
        thisColdPlate.maximumCaseTemperature = ip->getRealFieldValue(fields, schemaProps, "maximum_case_temperature");
        thisColdPlate.nominalFlowRate = ip->getRealFieldValue(fields, schemaProps, "nominal_liquid_flow_rate");
        thisColdPlate.nominalFlowRateWasAutoSized = (thisColdPlate.nominalFlowRate == DataSizing::AutoSize);
        thisColdPlate.maximumFlowRate = ip->getRealFieldValue(fields, schemaProps, "maximum_liquid_flow_rate");
        thisColdPlate.maximumFlowRateWasAutoSized = (thisColdPlate.maximumFlowRate == DataSizing::AutoSize);
        if (!thisColdPlate.nominalFlowRateWasAutoSized && !thisColdPlate.maximumFlowRateWasAutoSized && thisColdPlate.maximumFlowRate > 0.0 &&
            thisColdPlate.maximumFlowRate < thisColdPlate.nominalFlowRate) {
            ShowSevereError(
                state,
                std::format("{}: Maximum Liquid Flow Rate ({:.6f} m3/s) is less than Nominal Liquid Flow Rate ({:.6f} m3/s) for object \"{}\"",
                            cCurrentModuleObject,
                            thisColdPlate.maximumFlowRate,
                            thisColdPlate.nominalFlowRate,
                            thisColdPlate.name));
            errorsFound = true;
        }
        thisColdPlate.targetCaseOperatingTemperature = fields.contains("target_case_operating_temperature")
                                                           ? ip->getRealFieldValue(fields, schemaProps, "target_case_operating_temperature")
                                                           : thisColdPlate.maximumCaseTemperature;
        if (thisColdPlate.targetCaseOperatingTemperature > thisColdPlate.maximumCaseTemperature) {
            ShowSevereError(
                state,
                std::format("{}: Target Case Operating Temperature ({:.2f} C) exceeds Maximum Case Temperature ({:.2f} C) for object \"{}\"",
                            cCurrentModuleObject,
                            thisColdPlate.targetCaseOperatingTemperature,
                            thisColdPlate.maximumCaseTemperature,
                            thisColdPlate.name));
            errorsFound = true;
        }
        thisColdPlate.auxPower = ip->getRealFieldValue(fields, schemaProps, "auxiliary_electric_power");
        thisColdPlate.sizingFactor = ip->getRealFieldValue(fields, schemaProps, "sizing_factor");
        thisColdPlate.endUseSubcategory = ip->getAlphaFieldValue(fields, schemaProps, "end_use_subcategory");

        // Get the curve (optional — absent or blank means modifier = 1.0)
        if (fields.contains("thermal_resistance_modifier_curve_name")) {
            std::string const thermalResistanceModifierCurveName =
                Util::makeUPPER(fields.at("thermal_resistance_modifier_curve_name").get<std::string>());
            if (!thermalResistanceModifierCurveName.empty()) {
                thisColdPlate.thermalResistanceModifierCurveIndex = Curve::GetCurveIndex(state, thermalResistanceModifierCurveName);
                if (thisColdPlate.thermalResistanceModifierCurveIndex == 0) {
                    ShowSevereError(state,
                                    std::format("{}: curve \"{}\" not found for object \"{}\"",
                                                cCurrentModuleObject,
                                                thermalResistanceModifierCurveName,
                                                thisColdPlate.name));
                    errorsFound = true;
                } else {
                    errorsFound |= Curve::CheckCurveDims(state,
                                                         thisColdPlate.thermalResistanceModifierCurveIndex,
                                                         {1},
                                                         routineName,
                                                         cCurrentModuleObject,
                                                         thisColdPlate.name,
                                                         "Thermal Resistance Modifier Curve Name");
                }
            }
        }

        // Get enums
        thisColdPlate.thermalResistanceMethod = (ip->getAlphaFieldValue(fields, schemaProps, "thermal_resistance_method") == "LMTD")
                                                    ? ThermalResistanceMethod::LMTD
                                                    : ThermalResistanceMethod::Standard;
        thisColdPlate.flowMode = (ip->getAlphaFieldValue(fields, schemaProps, "flow_mode") == "VARIABLEFLOW") ? DataPlant::FlowMode::Variable
                                                                                                              : DataPlant::FlowMode::Constant;
        thisColdPlate.nominalFlowSizingBasis = (ip->getAlphaFieldValue(fields, schemaProps, "nominal_flow_rate_sizing_basis") == "MAXIMUMITELOAD")
                                                   ? NominalFlowSizingBasis::MaximumITELoad
                                                   : NominalFlowSizingBasis::ColdPlateCapacity;
        thisColdPlate.followMultipliers = (ip->getAlphaFieldValue(fields, schemaProps, "follow_it_equipment_multipliers") == "NONE")
                                              ? FollowMultipliers::None
                                              : FollowMultipliers::ITEMultiplierAndZoneMultiplier;
        if (thisColdPlate.itLoadSchedule != nullptr && thisColdPlate.itLoadSchedule->getMinVal(state) < 0.0) {
            ShowSevereError(state,
                            std::format("{}: IT Equipment Load Schedule Name \"{}\" has a negative value for object \"{}\"; the load schedule "
                                        "must be non-negative.",
                                        cCurrentModuleObject,
                                        loadSchedName,
                                        thisColdPlate.name));
            errorsFound = true;
        }
        // Get the node names and validate them
        std::string const inletNodeName = ip->getAlphaFieldValue(fields, schemaProps, "inlet_node");
        std::string const outletNodeName = ip->getAlphaFieldValue(fields, schemaProps, "outlet_node");

        thisColdPlate.inletNode = Node::GetOnlySingleNode(state,
                                                          inletNodeName,
                                                          errorsFound,
                                                          Node::ConnectionObjectType::CoilCoolingITEColdPlate,
                                                          thisColdPlate.name,
                                                          Node::FluidType::Water,
                                                          Node::ConnectionType::Inlet,
                                                          Node::CompFluidStream::Primary,
                                                          Node::ObjectIsNotParent);
        thisColdPlate.outletNode = Node::GetOnlySingleNode(state,
                                                           outletNodeName,
                                                           errorsFound,
                                                           Node::ConnectionObjectType::CoilCoolingITEColdPlate,
                                                           thisColdPlate.name,
                                                           Node::FluidType::Water,
                                                           Node::ConnectionType::Outlet,
                                                           Node::CompFluidStream::Primary,
                                                           Node::ObjectIsNotParent);

        Node::TestCompSet(state, cCurrentModuleObject, thisColdPlate.name, inletNodeName, outletNodeName, "Liquid Coolant Nodes");

        // Get the zone or space that receives the heat not removed by the coolant. A Zone name is looked up first, as for the internal gain
        // objects: a Zone without Space objects has a Space of the same name.
        std::string const zoneOrSpaceName = Util::makeUPPER(ip->getAlphaFieldValue(fields, schemaProps, "zone_or_space_name"));
        int zoneIndex = Util::FindItemInList(zoneOrSpaceName, state.dataHeatBal->Zone);
        int spaceIndex = 0;
        if (zoneIndex == 0) {
            spaceIndex = Util::FindItemInList(zoneOrSpaceName, state.dataHeatBal->space);
            if (spaceIndex > 0) {
                zoneIndex = state.dataHeatBal->space(spaceIndex).zoneNum;
            } else {
                ShowSevereItemNotFound(state, eoh, "Zone or Space Name", zoneOrSpaceName);
                errorsFound = true;
            }
        }

        state.dataLiquidCooledITE->coldPlates.push_back(thisColdPlate);

        auto &stored = state.dataLiquidCooledITE->coldPlates.back();

        // Set up zone heat gains
        if (zoneIndex > 0) {
            // The object stands for every copy of its zone: the heat removed by the coolant is the heat of all copies, and the zone heat
            // gain is per copy
            stored.plateZoneMultiplier = state.dataHeatBal->Zone(zoneIndex).Multiplier * state.dataHeatBal->Zone(zoneIndex).ListMultiplier;
            if (spaceIndex > 0) {
                SetupSpaceInternalGain(
                    state, spaceIndex, 1.0, stored.name, DataHeatBalance::IntGainType::CoilCoolingITEColdPlate, &stored.zoneHeatGainRate);
            } else {
                SetupZoneInternalGain(state, zoneIndex, stored.name, DataHeatBalance::IntGainType::CoilCoolingITEColdPlate, &stored.zoneHeatGainRate);
            }
        }
        // The zone multipliers apply to the zone of a space, so messages about them name the zone
        plateZoneNames.push_back(zoneIndex > 0 ? state.dataHeatBal->Zone(zoneIndex).Name : zoneOrSpaceName);
    }

    // Pair each cold plate with the ElectricEquipment:ITE:LiquidCooled object that refers to it.
    auto &coldPlates = state.dataLiquidCooledITE->coldPlates;
    for (int itEqNum = 1; itEqNum <= state.dataHeatBal->TotITELiquidCooledEquip; ++itEqNum) {
        for (auto &coil : state.dataHeatBal->ZoneITELiquidCooled(itEqNum).CoolingCoils) {
            if (coil.CoilType != DataHeatBalance::ITECoolingCoilType::ColdPlate) {
                continue;
            }
            int const plateNum = Util::FindItemInList(
                Util::makeUPPER(coil.CoilName), coldPlates, &CoilCoolingITEColdPlateData::name, static_cast<int>(coldPlates.size()));
            if (plateNum > 0) {
                coil.coldPlateIndex = plateNum - 1;
                coldPlates[plateNum - 1].pairedITEquipmentNum = itEqNum;
            }
        }
    }

    for (std::size_t i = 0; i < coldPlates.size(); ++i) {
        auto &coldPlate = coldPlates[i];

        // Number of plates the object represents, N = nIte * nZone. With a paired ElectricEquipment:ITE:LiquidCooled object, nIte is its
        // Multiplier and nZone the multipliers of its zone. Without one, nIte = 1 and nZone follows the zone of this object.
        Real64 iteMultiplier = 1.0;
        Real64 zoneMultiplier = coldPlate.plateZoneMultiplier;
        std::string_view multipliedZoneName = plateZoneNames[i];
        if (coldPlate.pairedITEquipmentNum > 0) {
            auto const &itEquip = state.dataHeatBal->ZoneITELiquidCooled(coldPlate.pairedITEquipmentNum);
            auto const &itEquipZone = state.dataHeatBal->Zone(itEquip.ZonePtr);
            iteMultiplier = itEquip.Multiplier;
            zoneMultiplier = itEquipZone.Multiplier * itEquipZone.ListMultiplier;
            multipliedZoneName = itEquipZone.Name;
        }
        if (coldPlate.followMultipliers == FollowMultipliers::ITEMultiplierAndZoneMultiplier) {
            coldPlate.nIte = iteMultiplier;
            coldPlate.nZone = zoneMultiplier;
        } else {
            coldPlate.nIte = 1.0;
            coldPlate.nZone = 1.0;
            if (zoneMultiplier > 1.0) {
                ShowSevereError(state,
                                std::format("{}: Follow IT Equipment Multipliers = None is not allowed for object \"{}\" because zone \"{}\" has a "
                                            "zone multiplier of {:.0f}.",
                                            cCurrentModuleObject,
                                            coldPlate.name,
                                            multipliedZoneName,
                                            zoneMultiplier));
                ShowContinueError(state, "Use ITEMultiplierAndZoneMultiplier, or a zone without a zone multiplier.");
                errorsFound = true;
            }
        }

        if (coldPlate.nominalFlowSizingBasis == NominalFlowSizingBasis::MaximumITELoad && coldPlate.itLoadSchedule == nullptr &&
            coldPlate.pairedITEquipmentNum == 0) {
            ShowSevereError(state,
                            std::format("{}: Nominal Flow Rate Sizing Basis = MaximumITELoad requires an IT Equipment Load Schedule Name or a "
                                        "paired ElectricEquipment:ITE:LiquidCooled object for object \"{}\".",
                                        cCurrentModuleObject,
                                        coldPlate.name));
            errorsFound = true;
        }
    }
    if (errorsFound) {
        ShowFatalError(state, std::format("Errors found in processing input for {}", cCurrentModuleObject));
    }
}

} // namespace EnergyPlus::LiquidCooledITEPlantComponents
