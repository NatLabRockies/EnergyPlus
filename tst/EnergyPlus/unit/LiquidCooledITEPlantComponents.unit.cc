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

// EnergyPlus::LiquidCooledITEPlantComponents Unit Tests

// C++ Headers
#include <algorithm>
#include <cmath>
#include <format>
#include <string>

// Google Test Headers
#include <gtest/gtest.h>

// EnergyPlus Headers
#include "Fixtures/EnergyPlusFixture.hh"
#include <EnergyPlus/CurveManager.hh>
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataBranchAirLoopPlant.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/DataHVACGlobals.hh>
#include <EnergyPlus/DataHeatBalance.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/DataSizing.hh>
#include <EnergyPlus/ElectricPowerServiceManager.hh>
#include <EnergyPlus/FluidProperties.hh>
#include <EnergyPlus/HeatBalanceManager.hh>
#include <EnergyPlus/InternalHeatGains.hh>
#include <EnergyPlus/LiquidCooledITEPlantComponents.hh>
#include <EnergyPlus/OutputProcessor.hh>
#include <EnergyPlus/Plant/DataPlant.hh>
#include <EnergyPlus/Plant/PlantManager.hh>
#include <EnergyPlus/ScheduleManager.hh>
#include <EnergyPlus/SurfaceGeometry.hh>
#include <EnergyPlus/ZoneTempPredictorCorrector.hh>

namespace EnergyPlus {

using namespace LiquidCooledITEPlantComponents;

namespace {
    constexpr Real64 designInletTemp = 30.0;    // Sizing:Plant design loop exit (cold plate inlet) temperature [C]
    constexpr Real64 loopDeltaT = 10.0;         // Sizing:Plant loop design temperature difference [K]
    constexpr Real64 nominalResistance = 0.025; // nominal thermal resistance [K/W]
    constexpr Real64 maxCaseTemp = 85.0;        // maximum case temperature [C]
    constexpr Real64 targetCaseTemp = 80.0;     // target case operating temperature [C]

    // A plant loop with the cold plate alone on the demand side, and a cold plate with both flow rates autosized
    void setupColdPlate(EnergyPlusData &state,
                        CoilCoolingITEColdPlateData &coldPlate,
                        ThermalResistanceMethod const method,
                        Real64 const sizingFactor = 1.0,
                        NominalFlowSizingBasis const basis = NominalFlowSizingBasis::ColdPlateCapacity,
                        std::string const &loadScheduleName = "")
    {
        state.init_state(state);

        state.dataPlnt->TotNumLoops = 1;
        state.dataPlnt->PlantLoop.allocate(1);
        auto &loop = state.dataPlnt->PlantLoop(1);
        loop.FluidName = "PG25";
        loop.glycol = Fluid::GetGlycol(state, "PG25");
        EXPECT_NE(nullptr, loop.glycol);
        loop.MaxVolFlowRate = DataSizing::AutoSize;
        loop.PlantSizNum = 1;
        auto &demandSide = loop.LoopSide(DataPlant::LoopSideLocation::Demand);
        demandSide.TotalBranches = 1;
        demandSide.Branch.allocate(1);
        demandSide.Branch(1).TotalComponents = 1;
        demandSide.Branch(1).Comp.allocate(1);

        state.dataSize->PlantSizData.allocate(1);
        state.dataSize->PlantSizData(1).ExitTemp = designInletTemp;
        state.dataSize->PlantSizData(1).DeltaT = loopDeltaT;

        state.dataLoopNodes->Node.allocate(2);
        state.dataLoopNodes->Node(1).Temp = designInletTemp;
        state.dataLoopNodes->Node(1).MassFlowRateMax = 10.0;
        state.dataLoopNodes->Node(1).MassFlowRateMaxAvail = 10.0;

        coldPlate.name = "COLD PLATE";
        coldPlate.plantLoc.loopNum = 1;
        coldPlate.plantLoc.loopSideNum = DataPlant::LoopSideLocation::Demand;
        coldPlate.plantLoc.branchNum = 1;
        coldPlate.plantLoc.compNum = 1;
        coldPlate.plantLoc.loop = &loop;
        coldPlate.plantLoc.side = &demandSide;
        coldPlate.plantLoc.branch = &demandSide.Branch(1);
        coldPlate.plantLoc.comp = &demandSide.Branch(1).Comp(1);
        coldPlate.availabilitySchedule = Sched::GetScheduleAlwaysOn(state);
        coldPlate.inletNode = 1;
        coldPlate.outletNode = 2;
        coldPlate.thermalResistanceMethod = method;
        coldPlate.thermalResistance = nominalResistance;
        coldPlate.maximumCaseTemperature = maxCaseTemp;
        coldPlate.targetCaseOperatingTemperature = targetCaseTemp;
        coldPlate.nominalFlowRate = DataSizing::AutoSize;
        coldPlate.nominalFlowRateWasAutoSized = true;
        coldPlate.maximumFlowRate = DataSizing::AutoSize;
        coldPlate.maximumFlowRateWasAutoSized = true;
        coldPlate.sizingFactor = sizingFactor;
        coldPlate.nominalFlowSizingBasis = basis;
        coldPlate.itLoadSchedule = loadScheduleName.empty() ? nullptr : Sched::GetSchedule(state, loadScheduleName);

        coldPlate.onInitLoopEquip(state, coldPlate.plantLoc);
    }

    // Hard-size the maximum flow rate to a fraction of the (autosized) nominal flow rate
    void capMaximumFlow(EnergyPlusData &state, CoilCoolingITEColdPlateData &coldPlate, Real64 const fractionOfNominal)
    {
        coldPlate.maximumFlowRateWasAutoSized = false;
        coldPlate.maximumFlowRate = fractionOfNominal * coldPlate.nominalFlowRate;
        coldPlate.setMassFlowRates(state);
    }

    // Size the same cold plate again with another basis, load schedule and sizing factor, both flow rates autosized
    void resizeColdPlate(EnergyPlusData &state,
                         CoilCoolingITEColdPlateData &coldPlate,
                         NominalFlowSizingBasis const basis,
                         std::string const &loadScheduleName,
                         Real64 const sizingFactor = 1.0)
    {
        coldPlate.nominalFlowSizingBasis = basis;
        coldPlate.itLoadSchedule = loadScheduleName.empty() ? nullptr : Sched::GetSchedule(state, loadScheduleName);
        coldPlate.sizingFactor = sizingFactor;
        coldPlate.nominalFlowRate = DataSizing::AutoSize;
        coldPlate.nominalFlowRateWasAutoSized = true;
        coldPlate.maximumFlowRate = DataSizing::AutoSize;
        coldPlate.maximumFlowRateWasAutoSized = true;
        coldPlate.sizeColdPlate(state);
    }
} // namespace

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_StandardMethod)
{
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Schedule:Compact,
          Peak1500,              !- Name
          ,                      !- Schedule Type Limits Name
          Through: 12/31,        !- Field 1
          For: AllDays,          !- Field 2
          Until: 08:00,          !- Field 3
          500,                   !- Field 4
          Until: 16:00,          !- Field 5
          1500,                  !- Field 6
          Until: 24:00,          !- Field 7
          800;                   !- Field 8

        Schedule:Compact,
          Peak3000,              !- Name
          ,                      !- Schedule Type Limits Name
          Through: 12/31,        !- Field 1
          For: AllDays,          !- Field 2
          Until: 08:00,          !- Field 3
          1000,                  !- Field 4
          Until: 16:00,          !- Field 5
          3000,                  !- Field 6
          Until: 24:00,          !- Field 7
          2000;                  !- Field 8

        Schedule:Compact,
          Zero,                  !- Name
          ,                      !- Schedule Type Limits Name
          Through: 12/31,        !- Field 1
          For: AllDays,          !- Field 2
          Until: 08:00,          !- Field 3
          0,                     !- Field 4
          Until: 16:00,          !- Field 5
          0,                     !- Field 6
          Until: 24:00,          !- Field 7
          0;                     !- Field 8
    )IDF"));
    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::Standard);

    auto *glycol = state->dataPlnt->PlantLoop(1).glycol;
    Real64 const rho = glycol->getDensity(*state, designInletTemp, "UnitTest");
    Real64 const cp = glycol->getSpecificHeat(*state, designInletTemp, "UnitTest");

    // Sizing: the design load is (Ttarget - Tin) / R, carried by the loop design temperature difference
    Real64 const designLoad = (targetCaseTemp - designInletTemp) / nominalResistance;
    Real64 const designFlow = designLoad / (rho * cp * loopDeltaT);
    EXPECT_NEAR(designFlow, coldPlate.nominalFlowRate, 1.0e-10);
    EXPECT_NEAR(designFlow, coldPlate.maximumFlowRate, 1.0e-10);
    EXPECT_NEAR(designFlow * rho, coldPlate.nominalMassFlowRate, 1.0e-8);

    // Constant flow: the nominal flow is requested, the case temperature is Tin + q * R
    coldPlate.flowMode = FlowMode::Constant;
    coldPlate.loadFromITEquipment = 1500.0;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(coldPlate.nominalMassFlowRate, coldPlate.massFlowRate, 1.0e-8);
    EXPECT_NEAR(1500.0, coldPlate.heatRemovedByFluid, 1.0e-6);
    EXPECT_NEAR(0.0, coldPlate.zoneHeatGainRate, 1.0e-6);
    EXPECT_NEAR(designInletTemp + 1500.0 / (coldPlate.massFlowRate * cp), coldPlate.outletTemp, 1.0e-6);
    EXPECT_NEAR(designInletTemp + 1500.0 * nominalResistance, coldPlate.caseTemperature, 1.0e-6);
    // mdot * cp is above 1/R: the effective resistance is the resistance
    EXPECT_NEAR(nominalResistance, coldPlate.effectiveThermalResistance, 1.0e-9);
    Real64 const constantFlow = coldPlate.massFlowRate;

    // Variable flow: the capacity at the target case temperature is min(1/R, mdot*cp) * (Ttarget - Tin),
    // so a load below the design load is met when mdot*cp = load / (Ttarget - Tin) and the coolant leaves at the case temperature
    coldPlate.flowMode = FlowMode::Variable;
    coldPlate.loadFromITEquipment = 1000.0;
    coldPlate.doPhysics(*state);
    EXPECT_LT(coldPlate.massFlowRate, constantFlow); // at part load the variable flow is below the constant flow
    EXPECT_NEAR(1000.0 / (targetCaseTemp - designInletTemp) / cp, coldPlate.massFlowRate, 1.0e-5);
    EXPECT_NEAR(1000.0, coldPlate.heatRemovedByFluid, 1.0e-6);
    EXPECT_NEAR(0.0, coldPlate.zoneHeatGainRate, 1.0e-6);
    EXPECT_NEAR(targetCaseTemp, coldPlate.caseTemperature, 1.0e-3);
    EXPECT_NEAR(targetCaseTemp, coldPlate.outletTemp, 1.0e-3);
    // mdot * cp is below 1/R: the effective resistance is (Tcase - Tin) / q = 1 / (mdot * cp), above the resistance
    EXPECT_NEAR(1.0 / (coldPlate.massFlowRate * cp), coldPlate.effectiveThermalResistance, 1.0e-9);
    EXPECT_NEAR((coldPlate.caseTemperature - designInletTemp) / 1000.0, coldPlate.effectiveThermalResistance, 1.0e-9);
    EXPECT_GT(coldPlate.effectiveThermalResistance, nominalResistance);

    // At and just below each capacity limit. Above the target capacity, VariableFlow requests the maximum flow and the case is at Tin + q * R,
    // and VariableFlowMinimumFlow requests the lowest flow that holds the maximum case temperature.
    for (FlowMode const mode : {FlowMode::Variable, FlowMode::VariableMinimumFlow}) {
        coldPlate.flowMode = mode;
        for (Real64 const load : {1999.0, 2000.0, 2199.0, 2200.0}) {
            SCOPED_TRACE(std::format("mode {}, load {}", static_cast<int>(mode), load));
            coldPlate.loadFromITEquipment = load;
            coldPlate.doPhysics(*state);
            Real64 const flowRequest = state->dataLoopNodes->Node(coldPlate.inletNode).MassFlowRateRequest;
            if (load <= designLoad) {
                EXPECT_NEAR(targetCaseTemp, coldPlate.caseTemperature, 1.0e-3);
                EXPECT_NEAR(load / (cp * (targetCaseTemp - designInletTemp)), flowRequest, 1.0e-8);
            } else if (mode == FlowMode::Variable) {
                EXPECT_NEAR(designInletTemp + load * nominalResistance, coldPlate.caseTemperature, 1.0e-6);
                EXPECT_NEAR(coldPlate.maximumMassFlowRate, flowRequest, 1.0e-8);
            } else {
                EXPECT_NEAR(maxCaseTemp, coldPlate.caseTemperature, 1.0e-3);
                EXPECT_NEAR(load / (cp * (maxCaseTemp - designInletTemp)), flowRequest, 1.0e-8);
            }
            EXPECT_NEAR(load, coldPlate.heatRemovedByFluid, 1.0e-3);
            EXPECT_NEAR(0.0, coldPlate.zoneHeatGainRate, 1.0e-3);
        }
    }
    coldPlate.flowMode = FlowMode::Variable;

    // Maximum flow: the load cannot be met, so the maximum flow is used and the remainder goes to the zone
    capMaximumFlow(*state, coldPlate, 0.1);
    coldPlate.loadFromITEquipment = 2000.0;
    coldPlate.doPhysics(*state);
    Real64 const maxCapacity = std::min(1.0 / nominalResistance, coldPlate.maximumMassFlowRate * cp) * (maxCaseTemp - designInletTemp);
    ASSERT_LT(maxCapacity, 2000.0);
    EXPECT_NEAR(coldPlate.maximumMassFlowRate, coldPlate.massFlowRate, 1.0e-8);
    EXPECT_NEAR(maxCapacity, coldPlate.heatRemovedByFluid, 1.0e-6);
    EXPECT_NEAR(2000.0 - maxCapacity, coldPlate.zoneHeatGainRate, 1.0e-6);
    EXPECT_NEAR(maxCaseTemp, coldPlate.caseTemperature, 1.0e-6);

    // Case temperature without a load or without cooling: it cannot be calculated, so the last value is held
    capMaximumFlow(*state, coldPlate, 1.0);
    coldPlate.flowMode = FlowMode::Variable;
    coldPlate.loadFromITEquipment = 1000.0;
    coldPlate.doPhysics(*state);
    ASSERT_NEAR(targetCaseTemp, coldPlate.caseTemperature, 1.0e-3);
    // (a) Idle: nothing changes, and 0 is not reported
    coldPlate.loadFromITEquipment = 0.0;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(targetCaseTemp, coldPlate.caseTemperature, 1.0e-3);
    EXPECT_NEAR(0.0, coldPlate.massFlowRate, 1.0e-12);
    // (b) A load but the cold plate is not available: all of the load goes to the zone, the case temperature is held
    coldPlate.availabilitySchedule = Sched::GetScheduleAlwaysOff(*state);
    coldPlate.loadFromITEquipment = 1500.0;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(1500.0, coldPlate.zoneHeatGainRate, 1.0e-9);
    EXPECT_NEAR(targetCaseTemp, coldPlate.caseTemperature, 1.0e-3);
    coldPlate.availabilitySchedule = Sched::GetScheduleAlwaysOn(*state);
    // (c) Available again: the case temperature is calculated again, and is then the held value when the load stops
    coldPlate.flowMode = FlowMode::Constant;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(designInletTemp + 1500.0 * nominalResistance, coldPlate.caseTemperature, 1.0e-6);
    coldPlate.loadFromITEquipment = 0.0;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(designInletTemp + 1500.0 * nominalResistance, coldPlate.caseTemperature, 1.0e-6);
    // (d) The start of an environment resets the case temperature to the target case operating temperature
    state->dataGlobal->BeginEnvrnFlag = true;
    coldPlate.myEnvrnFlag = true;
    Real64 curLoad = 0.0;
    coldPlate.simulate(*state, coldPlate.plantLoc, true, curLoad, true);
    EXPECT_NEAR(targetCaseTemp, coldPlate.caseTemperature, 1.0e-9);
    state->dataGlobal->BeginEnvrnFlag = false;

    // MaximumITELoad: the design load is the maximum of the load schedule, limited to the heat transferred at the maximum case temperature
    constexpr Real64 loadLimit = (maxCaseTemp - designInletTemp) / nominalResistance; // 2,200 W
    (void)has_err_output(true);
    (void)has_eio_output(true);

    // (a) The schedule maximum (1,500 W, mid-day) is below the limit: no limit, no warning
    state->dataPlnt->PlantFinalSizesOkayToReport = true;
    resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::MaximumITELoad, "PEAK1500");
    EXPECT_NEAR(1500.0 / (rho * cp * loopDeltaT), coldPlate.nominalFlowRate, 1.0e-10);
    EXPECT_NEAR(coldPlate.nominalFlowRate, coldPlate.maximumFlowRate, 1.0e-10);
    EXPECT_FALSE(has_err_output(true));
    EXPECT_TRUE(compare_eio_stream_substring("Design Size Design Load [W], 1500", true));

    // (b) The schedule maximum (3,000 W) is above the limit: the sizing load is limited, and the warning is issued only for the final sizes
    state->dataPlnt->PlantFinalSizesOkayToReport = false;
    resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::MaximumITELoad, "PEAK3000");
    coldPlate.sizeColdPlate(*state);
    EXPECT_NEAR(loadLimit / (rho * cp * loopDeltaT), coldPlate.nominalFlowRate, 1.0e-10);
    EXPECT_NEAR(coldPlate.nominalFlowRate, coldPlate.maximumFlowRate, 1.0e-10);
    EXPECT_FALSE(has_err_output(true));
    state->dataPlnt->PlantFinalSizesOkayToReport = true;
    coldPlate.sizeColdPlate(*state);
    EXPECT_TRUE(compare_err_stream_substring("cannot transfer the maximum IT load (3000.00 W)", false));
    EXPECT_TRUE(compare_err_stream_substring("the plate can transfer 2200.00 W at the Maximum Case Temperature", false));
    EXPECT_TRUE(
        compare_err_stream_substring("Calculated design load = 2200.00 W. Thermal-resistance upper bound for nominal flow sizing = 2200.00 W", true));
    EXPECT_TRUE(compare_eio_stream_substring("Design Size Design Load [W], 2200", true));
    EXPECT_NEAR(loadLimit / (rho * cp * loopDeltaT), coldPlate.nominalFlowRate, 1.0e-10); // flows are still set

    // (c) A hard-sized nominal flow rate is compared with the load-based design flow rate
    coldPlate.nominalFlowRateWasAutoSized = false;
    coldPlate.nominalFlowRate = 0.5 * 1500.0 / (rho * cp * loopDeltaT);
    coldPlate.nominalFlowSizingBasis = NominalFlowSizingBasis::MaximumITELoad;
    coldPlate.itLoadSchedule = Sched::GetSchedule(*state, "PEAK1500");
    coldPlate.sizeColdPlate(*state);
    // The design flow rate in the comparison is the load-based one (1,500 W), not the capacity-based one (2,000 W)
    EXPECT_TRUE(
        compare_eio_stream_substring(std::format("Design Size Nominal Liquid Flow Rate [m3/s], {:.6G}", 1500.0 / (rho * cp * loopDeltaT)), false));
    EXPECT_EQ(std::string::npos, state->files.eio.get_output().find(std::format("Design Size Nominal Liquid Flow Rate [m3/s], {:.6G}", designFlow)));
    EXPECT_TRUE(
        compare_eio_stream_substring(std::format("User-Specified Nominal Liquid Flow Rate [m3/s], {:.6G}", coldPlate.nominalFlowRate), false));
    EXPECT_TRUE(compare_eio_stream_substring("Design Size Design Load [W], 1500", true));
    EXPECT_FALSE(has_err_output(true));

    // (d) With a hard-sized nominal flow rate a schedule that is 0 everywhere is only warned about: the comparison is skipped
    coldPlate.itLoadSchedule = Sched::GetSchedule(*state, "ZERO");
    coldPlate.sizeColdPlate(*state);
    EXPECT_TRUE(compare_err_stream_substring("The design flow rate is not calculated for comparison", true));
    EXPECT_EQ(std::string::npos, state->files.eio.get_output().find("Design Size Nominal Liquid Flow Rate"));
    EXPECT_TRUE(compare_eio_stream_substring("User-Specified Nominal Liquid Flow Rate [m3/s]", true));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_VariableFlowAboveTargetCapacity)
{
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration
    )IDF"));
    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::Standard);

    // A 60 C target and an 85 C maximum, with q * R = 25 K. The plate conductance min(mdot * cp, 1/R) reaches 1/R at 40% of the maximum flow.
    constexpr Real64 target = 60.0;
    constexpr Real64 load = 1000.0;
    coldPlate.targetCaseOperatingTemperature = target;
    coldPlate.loadFromITEquipment = load;
    auto *glycol = state->dataPlnt->PlantLoop(1).glycol;
    coldPlate.maximumMassFlowRate = 1.0 / (0.4 * nominalResistance * glycol->getSpecificHeat(*state, 35.0, "UnitTest"));
    auto &inletNode = state->dataLoopNodes->Node(coldPlate.inletNode);

    for (FlowMode const mode : {FlowMode::Variable, FlowMode::VariableMinimumFlow}) {
        SCOPED_TRACE(static_cast<int>(mode));
        coldPlate.flowMode = mode;

        // At 35.0 C the target is just met with 40% of the maximum flow
        inletNode.Temp = 35.0;
        coldPlate.doPhysics(*state);
        EXPECT_NEAR(target, coldPlate.caseTemperature, 1.0e-3);
        EXPECT_NEAR(0.4, coldPlate.massFlowRate / coldPlate.maximumMassFlowRate, 1.0e-4);

        // At 35.1 C the target cannot be met
        inletNode.Temp = 35.1;
        coldPlate.doPhysics(*state);
        Real64 const cp = glycol->getSpecificHeat(*state, inletNode.Temp, "UnitTest");
        if (mode == FlowMode::Variable) {
            // The maximum flow is used and the case floats just above the target
            EXPECT_NEAR(coldPlate.maximumMassFlowRate, coldPlate.massFlowRate, 1.0e-8);
            EXPECT_NEAR(inletNode.Temp + load * nominalResistance, coldPlate.caseTemperature, 1.0e-6);
        } else {
            // The lowest flow that holds the maximum case temperature, about 20% of the maximum flow
            EXPECT_NEAR(load / (cp * (maxCaseTemp - inletNode.Temp)), coldPlate.massFlowRate, 1.0e-8);
            EXPECT_NEAR(0.2, coldPlate.massFlowRate / coldPlate.maximumMassFlowRate, 1.0e-3);
            EXPECT_NEAR(maxCaseTemp, coldPlate.caseTemperature, 1.0e-3);
        }
        EXPECT_NEAR(load, coldPlate.heatRemovedByFluid, 1.0e-3);
        EXPECT_NEAR(0.0, coldPlate.zoneHeatGainRate, 1.0e-3);
    }
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_StandardDesignReturnAtMaximumCaseTemperature)
{
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Schedule:Compact,
          Peak450,               !- Name
          ,                      !- Schedule Type Limits Name
          Through: 12/31,        !- Field 1
          For: AllDays,          !- Field 2
          Until: 08:00,          !- Field 3
          0,                     !- Field 4
          Until: 16:00,          !- Field 5
          450,                   !- Field 6
          Until: 24:00,          !- Field 7
          0;                     !- Field 8
    )IDF"));
    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::Standard, 1.0, NominalFlowSizingBasis::MaximumITELoad, "PEAK450");
    auto &plantSizing = state->dataSize->PlantSizData(1);
    plantSizing.ExitTemp = 30.1;
    plantSizing.DeltaT = 14.3;
    coldPlate.maximumCaseTemperature = 44.4;
    coldPlate.targetCaseOperatingTemperature = 44.4;
    state->dataPlnt->PlantFinalSizesOkayToReport = true;
    (void)has_err_output(true);

    // The design outlet and required case temperature both reach the limit, within roundoff.
    coldPlate.sizeColdPlate(*state);
    EXPECT_FALSE(has_err_output(true));

    plantSizing.DeltaT = 14.4;
    coldPlate.sizeColdPlate(*state);
    EXPECT_TRUE(compare_err_stream_substring("must be at least the Sizing:Plant loop design return temperature (44.50 C)", false));
    EXPECT_TRUE(compare_err_stream_substring("cannot transfer the maximum IT load (450.00 W)", true));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_StandardCapacitySizingDesignOutlet)
{
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration
    )IDF"));
    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::Standard);
    auto &plantSizing = state->dataSize->PlantSizData(1);
    plantSizing.ExitTemp = 30.1;
    plantSizing.DeltaT = 14.3;
    coldPlate.targetCaseOperatingTemperature = 44.4;
    state->dataPlnt->PlantFinalSizesOkayToReport = true;
    (void)has_err_output(true);
    (void)has_eio_output(true);

    // At the target case temperature the Standard plate can reach the design outlet, including roundoff.
    coldPlate.sizeColdPlate(*state);
    EXPECT_FALSE(has_err_output(true));
    EXPECT_TRUE(compare_eio_stream_substring("Design Size Design Load [W], 572", true));

    // A warmer design outlet is infeasible even though it is below the maximum case temperature.
    plantSizing.ExitTemp = 30.0;
    plantSizing.DeltaT = 15.0;
    coldPlate.targetCaseOperatingTemperature = 40.0;
    constexpr Real64 specifiedFlow = 0.0001; // m3/s
    coldPlate.nominalFlowRateWasAutoSized = false;
    coldPlate.nominalFlowRate = specifiedFlow;
    state->dataPlnt->PlantFinalSizesOkayToReport = false;
    coldPlate.sizeColdPlate(*state);
    EXPECT_FALSE(has_err_output(true));

    state->dataPlnt->PlantFinalSizesOkayToReport = true;
    coldPlate.sizeColdPlate(*state);
    EXPECT_DOUBLE_EQ(specifiedFlow, coldPlate.nominalFlowRate);
    EXPECT_DOUBLE_EQ(specifiedFlow, coldPlate.maximumFlowRate);
    EXPECT_TRUE(compare_err_stream_substring("The design flow comparison is skipped.", true));
    EXPECT_EQ(std::string::npos, state->files.eio.get_output().find("Design Size Nominal Liquid Flow Rate"));
    EXPECT_EQ(std::string::npos, state->files.eio.get_output().find("Design Size Design Load"));
    EXPECT_TRUE(compare_eio_stream_substring("User-Specified Nominal Liquid Flow Rate [m3/s]", true));

    ASSERT_THROW(resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::ColdPlateCapacity, ""), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("Target Case Operating Temperature (40.00 C) must be at least the design coolant outlet temperature "
                                             "(45.00 C) for Standard sizing.",
                                             true));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_ImposedFlowWithoutRequest)
{
    // A cold plate that requests no flow can still have coolant flowing through it, e.g. when it is in series with another component
    // on the same branch. The reported mass flow rate is the flow that passes through it, and the coolant picks up no heat.
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration
    )IDF"));
    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::Standard);
    coldPlate.flowMode = FlowMode::Variable;

    // The branch flow is set by the other component and locked
    constexpr Real64 branchFlow = 0.03; // [kg/s]
    state->dataPlnt->PlantLoop(1).LoopSide(DataPlant::LoopSideLocation::Demand).FlowLock = DataPlant::FlowLock::Locked;
    state->dataLoopNodes->Node(coldPlate.inletNode).MassFlowRate = branchFlow;

    // (a) A load but the cold plate is not available: all of the load goes to the zone
    coldPlate.availabilitySchedule = Sched::GetScheduleAlwaysOff(*state);
    coldPlate.loadFromITEquipment = 1500.0;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(branchFlow, coldPlate.massFlowRate, 1.0e-12);
    EXPECT_NEAR(0.0, coldPlate.heatRemovedByFluid, 1.0e-12);
    EXPECT_NEAR(1500.0, coldPlate.zoneHeatGainRate, 1.0e-9);
    EXPECT_NEAR(designInletTemp, coldPlate.outletTemp, 1.0e-12);
    coldPlate.report(*state);
    EXPECT_NEAR(branchFlow, state->dataLoopNodes->Node(coldPlate.outletNode).MassFlowRate, 1.0e-12);
    EXPECT_NEAR(designInletTemp, state->dataLoopNodes->Node(coldPlate.outletNode).Temp, 1.0e-12);

    // (b) Available without a load
    coldPlate.availabilitySchedule = Sched::GetScheduleAlwaysOn(*state);
    coldPlate.loadFromITEquipment = 0.0;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(branchFlow, coldPlate.massFlowRate, 1.0e-12);
    EXPECT_NEAR(0.0, coldPlate.heatRemovedByFluid, 1.0e-12);
    EXPECT_NEAR(0.0, coldPlate.zoneHeatGainRate, 1.0e-12);
    EXPECT_NEAR(designInletTemp, coldPlate.outletTemp, 1.0e-12);

    // (c) Nothing imposes a flow: no flow is reported
    state->dataPlnt->PlantLoop(1).LoopSide(DataPlant::LoopSideLocation::Demand).FlowLock = DataPlant::FlowLock::Unlocked;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(0.0, coldPlate.massFlowRate, 1.0e-12);
    EXPECT_NEAR(0.0, state->dataLoopNodes->Node(coldPlate.inletNode).MassFlowRate, 1.0e-12);
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_SizingFactor)
{
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Schedule:Compact,
          Peak4000,              !- Name
          ,                      !- Schedule Type Limits Name
          Through: 12/31,        !- Field 1
          For: AllDays,          !- Field 2
          Until: 08:00,          !- Field 3
          1000,                  !- Field 4
          Until: 16:00,          !- Field 5
          4000,                  !- Field 6
          Until: 24:00,          !- Field 7
          2000;                  !- Field 8

        Schedule:Compact,
          Peak10000,             !- Name
          ,                      !- Schedule Type Limits Name
          Through: 12/31,        !- Field 1
          For: AllDays,          !- Field 2
          Until: 08:00,          !- Field 3
          1000,                  !- Field 4
          Until: 16:00,          !- Field 5
          10000,                 !- Field 6
          Until: 24:00,          !- Field 7
          2000;                  !- Field 8

        Schedule:Compact,
          Zero,                  !- Name
          ,                      !- Schedule Type Limits Name
          Through: 12/31,        !- Field 1
          For: AllDays,          !- Field 2
          Until: 08:00,          !- Field 3
          0,                     !- Field 4
          Until: 16:00,          !- Field 5
          0,                     !- Field 6
          Until: 24:00,          !- Field 7
          0;                     !- Field 8
    )IDF"));
    constexpr Real64 sizingFactor = 0.25; // e.g. four identical cold plates sharing the load

    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::Standard, sizingFactor);

    auto *glycol = state->dataPlnt->PlantLoop(1).glycol;
    Real64 const rho = glycol->getDensity(*state, designInletTemp, "UnitTest");
    Real64 const cp = glycol->getSpecificHeat(*state, designInletTemp, "UnitTest");

    // The autosized flow rates are the full design flow rate scaled by the sizing factor
    Real64 const designLoad = (targetCaseTemp - designInletTemp) / nominalResistance;
    Real64 const designFlow = designLoad / (rho * cp * loopDeltaT);
    EXPECT_NEAR(sizingFactor * designFlow, coldPlate.nominalFlowRate, 1.0e-10);
    EXPECT_NEAR(sizingFactor * designFlow, coldPlate.maximumFlowRate, 1.0e-10);
    EXPECT_NEAR(sizingFactor * designFlow * rho, coldPlate.nominalMassFlowRate, 1.0e-8);

    // MaximumITELoad: the sizing factor multiplies the schedule maximum, then the heat transferred at the maximum case temperature is the limit
    constexpr Real64 loadLimit = (maxCaseTemp - designInletTemp) / nominalResistance; // 2,200 W
    // (a) 0.25 * 4,000 W = 1,000 W is below the limit
    resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::MaximumITELoad, "PEAK4000", sizingFactor);
    EXPECT_NEAR(1000.0 / (rho * cp * loopDeltaT), coldPlate.nominalFlowRate, 1.0e-10);
    // (b) 0.25 * 10,000 W = 2,500 W is above the limit, which shows that the limit is applied after the sizing factor
    resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::MaximumITELoad, "PEAK10000", sizingFactor);
    EXPECT_NEAR(loadLimit / (rho * cp * loopDeltaT), coldPlate.nominalFlowRate, 1.0e-10);
    // (c) A schedule that is 0 everywhere is a fatal error when the nominal flow rate is autosized
    ASSERT_THROW(resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::MaximumITELoad, "ZERO", sizingFactor), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("requires a maximum IT load greater than 0 W", true));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_SeriesBranchWarning)
{
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration
    )IDF"));
    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::Standard);
    auto &branch = *coldPlate.plantLoc.branch;
    branch.Name = "PLATE BRANCH";
    branch.TotalComponents = 2;
    branch.Comp.allocate(2);
    coldPlate.plantLoc.comp = &branch.Comp(1);
    branch.Comp(1).Type = DataPlant::PlantEquipmentType::CoilCoolingITEColdPlate;
    for (auto &comp : branch.Comp) {
        comp.FlowCtrl = DataBranchAirLoopPlant::ControlType::SeriesActive;
    }
    state->dataPlnt->PlantFinalSizesOkayToReport = true;

    // Pumps and pipes do not request flow
    for (auto const type : {DataPlant::PlantEquipmentType::PumpVariableSpeed, DataPlant::PlantEquipmentType::Pipe}) {
        branch.Comp(2).Type = type;
        resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::ColdPlateCapacity, "");
        EXPECT_FALSE(compare_err_stream_substring("more than one component that requests flow", true, false));
    }

    branch.Comp(2).Type = DataPlant::PlantEquipmentType::CoilWaterCooling;
    resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::ColdPlateCapacity, "");
    EXPECT_TRUE(compare_err_stream_substring("Coil:Cooling:ITE:ColdPlate \"COLD PLATE\"", false));
    EXPECT_TRUE(compare_err_stream_substring("Branch=\"PLATE BRANCH\" has more than one component that requests flow", false));
    EXPECT_TRUE(compare_err_stream_substring("Place each cold plate on its own branch, in parallel", true));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_LMTDDesignOutletAtTarget)
{
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration
    )IDF"));
    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::LMTD);
    coldPlate.targetCaseOperatingTemperature = designInletTemp + loopDeltaT;
    constexpr Real64 specifiedFlow = 0.0001; // m3/s
    coldPlate.nominalFlowRate = specifiedFlow;
    coldPlate.nominalFlowRateWasAutoSized = false;
    (void)has_err_output(true);
    (void)has_eio_output(true);

    state->dataPlnt->PlantFinalSizesOkayToReport = false;
    coldPlate.sizeColdPlate(*state);
    EXPECT_FALSE(has_err_output(true));

    state->dataPlnt->PlantFinalSizesOkayToReport = true;
    coldPlate.sizeColdPlate(*state);
    EXPECT_DOUBLE_EQ(specifiedFlow, coldPlate.nominalFlowRate);
    EXPECT_DOUBLE_EQ(specifiedFlow, coldPlate.maximumFlowRate);
    EXPECT_TRUE(compare_err_stream_substring("The design flow comparison is skipped.", true));
    EXPECT_EQ(std::string::npos, state->files.eio.get_output().find("Design Size Nominal Liquid Flow Rate"));
    EXPECT_EQ(std::string::npos, state->files.eio.get_output().find("Design Size Design Load"));
    EXPECT_TRUE(compare_eio_stream_substring("User-Specified Nominal Liquid Flow Rate [m3/s]", true));

    ASSERT_THROW(resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::ColdPlateCapacity, ""), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("the design coolant outlet temperature (40.00 C) for LMTD sizing", true));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_LMTDMethod)
{
    // The linear modifier curve is 1.0 at a flow ratio of 1, 0.6 at 3 and negative above 6
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Schedule:Compact,
          Peak2100,              !- Name
          ,                      !- Schedule Type Limits Name
          Through: 12/31,        !- Field 1
          For: AllDays,          !- Field 2
          Until: 08:00,          !- Field 3
          500,                   !- Field 4
          Until: 16:00,          !- Field 5
          2100,                  !- Field 6
          Until: 24:00,          !- Field 7
          1000;                  !- Field 8

        Schedule:Compact,
          Peak1900,              !- Name
          ,                      !- Schedule Type Limits Name
          Through: 12/31,        !- Field 1
          For: AllDays,          !- Field 2
          Until: 24:00,          !- Field 3
          1900;                  !- Field 4

        Curve:Linear,
          NegativeAboveSix,      !- Name
          1.2,                   !- Coefficient1 Constant
          -0.2,                  !- Coefficient2 x
          0.0,                   !- Minimum Value of x
          10.0;                  !- Maximum Value of x
    )IDF"));
    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::LMTD);

    auto *glycol = state->dataPlnt->PlantLoop(1).glycol;
    Real64 const rho = glycol->getDensity(*state, designInletTemp, "UnitTest");
    Real64 const cp = glycol->getSpecificHeat(*state, designInletTemp, "UnitTest");

    // Sizing: the design load is LMTD / R, carried by the loop design temperature difference
    Real64 const designOutletTemp = designInletTemp + loopDeltaT;
    Real64 const caseToOutlet = targetCaseTemp - designOutletTemp;
    Real64 const caseToInlet = targetCaseTemp - designInletTemp;
    Real64 const lmtd = (caseToOutlet - caseToInlet) / std::log(caseToOutlet / caseToInlet);
    Real64 const designLoad = lmtd / nominalResistance;
    Real64 const designFlow = designLoad / (rho * cp * loopDeltaT);
    EXPECT_NEAR(designFlow, coldPlate.nominalFlowRate, 1.0e-10);
    EXPECT_NEAR(designFlow, coldPlate.maximumFlowRate, 1.0e-10);
    EXPECT_NEAR(designFlow * rho, coldPlate.nominalMassFlowRate, 1.0e-8);

    // Constant flow at the design load: the sizing and the operation are consistent, so the case is at the target temperature
    // and the coolant leaves at the design outlet temperature
    coldPlate.flowMode = FlowMode::Constant;
    coldPlate.loadFromITEquipment = designLoad;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(coldPlate.nominalMassFlowRate, coldPlate.massFlowRate, 1.0e-8);
    EXPECT_NEAR(designLoad, coldPlate.heatRemovedByFluid, 1.0e-6);
    EXPECT_NEAR(0.0, coldPlate.zoneHeatGainRate, 1.0e-6);
    EXPECT_NEAR(designOutletTemp, coldPlate.outletTemp, 1.0e-6);
    EXPECT_NEAR(targetCaseTemp, coldPlate.caseTemperature, 1.0e-6);
    // The effective resistance is (Tcase - Tin) / q, above the LMTD resistance
    EXPECT_NEAR((targetCaseTemp - designInletTemp) / designLoad, coldPlate.effectiveThermalResistance, 1.0e-9);
    EXPECT_GT(coldPlate.effectiveThermalResistance, nominalResistance);

    // Variable flow at the design load: the flow rate that holds the case at the target temperature is the nominal flow rate.
    // The maximum flow is above the nominal flow so that the load is not exactly at the capacity limit.
    coldPlate.flowMode = FlowMode::Variable;
    capMaximumFlow(*state, coldPlate, 2.0);
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(coldPlate.nominalMassFlowRate, coldPlate.massFlowRate, 1.0e-5);
    EXPECT_NEAR(designLoad, coldPlate.heatRemovedByFluid, 1.0e-6);
    EXPECT_NEAR(0.0, coldPlate.zoneHeatGainRate, 1.0e-6);
    EXPECT_NEAR(targetCaseTemp, coldPlate.caseTemperature, 1.0e-3);

    // Variable flow at half the design load: the flow rate drops below the constant (nominal) flow rate and the case stays at the target
    coldPlate.loadFromITEquipment = 0.5 * designLoad;
    coldPlate.doPhysics(*state);
    EXPECT_LT(coldPlate.massFlowRate, coldPlate.nominalMassFlowRate);
    EXPECT_NEAR(0.5 * designLoad, coldPlate.heatRemovedByFluid, 1.0e-6);
    EXPECT_NEAR(0.0, coldPlate.zoneHeatGainRate, 1.0e-6);
    EXPECT_NEAR(targetCaseTemp, coldPlate.caseTemperature, 1.0e-3);

    // Maximum flow: the load cannot be met, so the maximum flow is used and the remainder goes to the zone
    coldPlate.loadFromITEquipment = designLoad;
    capMaximumFlow(*state, coldPlate, 0.25);
    coldPlate.doPhysics(*state);
    Real64 const capacityRate = coldPlate.maximumMassFlowRate * cp;
    Real64 const maxCapacity = capacityRate * (1.0 - std::exp(-1.0 / (capacityRate * nominalResistance))) * (maxCaseTemp - designInletTemp);
    ASSERT_LT(maxCapacity, designLoad);
    EXPECT_NEAR(coldPlate.maximumMassFlowRate, coldPlate.massFlowRate, 1.0e-8);
    EXPECT_NEAR(maxCapacity, coldPlate.heatRemovedByFluid, 1.0e-6);
    EXPECT_NEAR(designLoad - maxCapacity, coldPlate.zoneHeatGainRate, 1.0e-6);
    EXPECT_NEAR(maxCaseTemp, coldPlate.caseTemperature, 1.0e-6);

    // MaximumITELoad with a 2,100 W schedule maximum. The most the plate carries at the maximum case temperature with the flow sized for that
    // heat is LMTD / R with the maximum case temperature, 1,993 W, below the 2,200 W Standard limit (Tmax - Tin) / R
    (void)has_err_output(true);
    state->dataPlnt->PlantFinalSizesOkayToReport = true;
    Real64 const lmtdLoadLimit = loopDeltaT / (nominalResistance * std::log((maxCaseTemp - designInletTemp) / (maxCaseTemp - designOutletTemp)));
    ASSERT_NEAR(1993.31, lmtdLoadLimit, 0.01);

    // (a) The design load is limited to the LMTD limit, and the plate carries it at the maximum case temperature with the nominal flow rate
    resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::MaximumITELoad, "PEAK2100");
    EXPECT_NEAR(lmtdLoadLimit / (rho * cp * loopDeltaT), coldPlate.nominalFlowRate, 1.0e-10);
    EXPECT_TRUE(compare_err_stream_substring("cannot transfer the maximum IT load (2100.00 W)", false));
    EXPECT_TRUE(compare_err_stream_substring(std::format("the plate can transfer {:.2f} W at the Maximum Case Temperature", lmtdLoadLimit), false));
    EXPECT_TRUE(compare_err_stream_substring(
        std::format(
            "Calculated design load = {:.2f} W. Thermal-resistance upper bound for nominal flow sizing = {:.2f} W", lmtdLoadLimit, lmtdLoadLimit),
        true));

    // A schedule maximum below the limit is not limited, and the plate carries it at the nominal flow rate without a warning
    resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::MaximumITELoad, "PEAK1900");
    EXPECT_NEAR(1900.0 / (rho * cp * loopDeltaT), coldPlate.nominalFlowRate, 1.0e-10);
    EXPECT_FALSE(has_err_output(true));
    resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::MaximumITELoad, "PEAK2100");
    (void)has_err_output(true);

    // (b) Only variable flow can use a higher maximum to carry 2100 W below the case temperature limit.
    coldPlate.maximumFlowRateWasAutoSized = false;
    coldPlate.maximumFlowRate = 3.0 * coldPlate.nominalFlowRate;
    coldPlate.sizeColdPlate(*state);
    EXPECT_FALSE(has_err_output(true));
    EXPECT_NEAR(3.0 * coldPlate.nominalFlowRate * rho, coldPlate.maximumMassFlowRate, 1.0e-8);
    EXPECT_NEAR(lmtdLoadLimit / (rho * cp * loopDeltaT), coldPlate.nominalFlowRate, 1.0e-10); // the flows are still set

    coldPlate.flowMode = FlowMode::Constant;
    coldPlate.sizeColdPlate(*state);
    EXPECT_TRUE(compare_err_stream_substring("cannot transfer the maximum IT load (2100.00 W) at its nominal liquid flow rate", true));

    // (c) LMTD requires the maximum case temperature to exceed the design return temperature.
    for (Real64 const returnTemperature : {maxCaseTemp, maxCaseTemp + 5.0}) {
        state->dataSize->PlantSizData(1).DeltaT = returnTemperature - designInletTemp;
        resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::MaximumITELoad, "PEAK2100");
        EXPECT_TRUE(compare_err_stream_substring("must be greater than the Sizing:Plant loop design return temperature", true));
    }

    // (d) The modifier is positive at nominal flow and negative at seven times nominal flow.
    state->dataSize->PlantSizData(1).DeltaT = loopDeltaT;
    coldPlate.thermalResistanceModifierCurveIndex = Curve::GetCurveIndex(*state, "NEGATIVEABOVESIX");
    ASSERT_GT(coldPlate.thermalResistanceModifierCurveIndex, 0);
    resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::MaximumITELoad, "PEAK2100");
    coldPlate.maximumFlowRateWasAutoSized = false;
    coldPlate.maximumFlowRate = 7.0 * coldPlate.nominalFlowRate;
    ASSERT_NO_THROW(coldPlate.sizeColdPlate(*state));

    coldPlate.flowMode = FlowMode::Variable;
    ASSERT_THROW(coldPlate.sizeColdPlate(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("is 0 or negative", true));
    // Operation: the load is above what one plate removes below the negative range, so the flow search reaches it
    coldPlate.setMassFlowRates(*state);
    coldPlate.loadFromITEquipment = 2100.0;
    ASSERT_THROW(coldPlate.doPhysics(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("is 0 or negative", true));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_ResistanceCheckedOverFlowRange)
{
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Curve:Linear,
          NegativeBelowOneThird, !- Name
          -0.5,                  !- Coefficient1 Constant
          1.5,                   !- Coefficient2 x
          0.0,                   !- Minimum Value of x
          10.0;                  !- Maximum Value of x

        Curve:Linear,
          LimitedBelowOneHalf,   !- Name
          -0.5,                  !- Coefficient1 Constant
          1.5,                   !- Coefficient2 x
          0.5,                   !- Minimum Value of x
          10.0;                  !- Maximum Value of x
    )IDF"));
    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::Standard);
    state->dataPlnt->PlantFinalSizesOkayToReport = true;

    // The modifier is 1 at nominal flow and negative below a flow ratio of 1/3: the final sizing stops before the simulation
    coldPlate.thermalResistanceModifierCurveIndex = Curve::GetCurveIndex(*state, "NEGATIVEBELOWONETHIRD");
    ASSERT_GT(coldPlate.thermalResistanceModifierCurveIndex, 0);
    for (FlowMode const mode : {FlowMode::Constant, FlowMode::Variable, FlowMode::VariableMinimumFlow}) {
        SCOPED_TRACE(static_cast<int>(mode));
        coldPlate.flowMode = mode;
        ASSERT_THROW(coldPlate.sizeColdPlate(*state), std::runtime_error);
        EXPECT_TRUE(compare_err_stream_substring("is 0 or negative (-0.01250 K/W) for a flow ratio of 0.000", true));
    }

    // The minimum value of x of the curve limits the flow ratio, so the same coefficients are accepted
    coldPlate.thermalResistanceModifierCurveIndex = Curve::GetCurveIndex(*state, "LIMITEDBELOWONEHALF");
    ASSERT_GT(coldPlate.thermalResistanceModifierCurveIndex, 0);
    EXPECT_NO_THROW(coldPlate.sizeColdPlate(*state));
    EXPECT_FALSE(has_err_output(true));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_InputChecks)
{
    // Three cold plates: MaximumITELoad without a load schedule, ColdPlateCapacity with a negative load schedule, and MaximumITELoad with a
    // negative load schedule
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Schedule:Compact,
          Negative,              !- Name
          ,                      !- Schedule Type Limits Name
          Through: 12/31,        !- Field 1
          For: AllDays,          !- Field 2
          Until: 08:00,          !- Field 3
          -100,                  !- Field 4
          Until: 16:00,          !- Field 5
          1500,                  !- Field 6
          Until: 24:00,          !- Field 7
          800;                   !- Field 8

        Curve:Biquadratic,
          Two Inputs,            !- Name
          1,                     !- Coefficient1 Constant
          0,                     !- Coefficient2 x
          0,                     !- Coefficient3 x**2
          0,                     !- Coefficient4 y
          0,                     !- Coefficient5 y**2
          0,                     !- Coefficient6 x*y
          0,                     !- Minimum Value of x
          2,                     !- Maximum Value of x
          0,                     !- Minimum Value of y
          2;                     !- Maximum Value of y

        Coil:Cooling:ITE:ColdPlate,
          Plate1,                !- Name
          ,                      !- Availability Schedule Name
          Plate1 Inlet,          !- Inlet Node
          Plate1 Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          Two Inputs,            !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          VariableFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          MaximumITELoad;        !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          Plate2,                !- Name
          ,                      !- Availability Schedule Name
          Plate2 Inlet,          !- Inlet Node
          Plate2 Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          VariableFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          Negative,              !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity;     !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          Plate3,                !- Name
          ,                      !- Availability Schedule Name
          Plate3 Inlet,          !- Inlet Node
          Plate3 Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          VariableFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          Negative,              !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          MaximumITELoad;        !- Nominal Flow Rate Sizing Basis
    )IDF"));
    state->init_state(*state);
    state->dataGlobal->NumOfZones = 1;
    state->dataHeatBal->Zone.allocate(1);
    state->dataHeatBal->Zone(1).Name = "ZONE ONE";

    ASSERT_THROW(CoilCoolingITEColdPlateData::processInputForCoilCoolingITEColdPlate(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("Nominal Flow Rate Sizing Basis = MaximumITELoad requires an IT Equipment Load Schedule Name or a "
                                             "paired ElectricEquipment:ITE:LiquidCooled object for object \"PLATE1\"",
                                             false));
    EXPECT_TRUE(compare_err_stream_substring("has a negative value for object \"PLATE2\"", false));
    EXPECT_TRUE(compare_err_stream_substring("has a negative value for object \"PLATE3\"", false));
    EXPECT_TRUE(compare_err_stream_substring("Invalid curve for Thermal Resistance Modifier Curve Name.", false));
    EXPECT_TRUE(compare_err_stream_substring("Input curve=\"TWO INPUTS\" has dimension 2.", false));
    EXPECT_TRUE(compare_err_stream_substring("Curve type must have dimension 1.", false));
    EXPECT_TRUE(compare_err_stream_substring("Errors found in processing input for Coil:Cooling:ITE:ColdPlate", true));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_Multipliers)
{
    // One cold plate object standing for N = nIte * nZone identical plates: 5 racks (IT equipment multiplier) in 2 copies of the zone
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration
    )IDF"));
    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::Standard);
    coldPlate.auxPower = 30.0;

    auto *glycol = state->dataPlnt->PlantLoop(1).glycol;
    Real64 const cp = glycol->getSpecificHeat(*state, designInletTemp, "UnitTest");
    constexpr Real64 plates = 10.0;

    // Reference results of one plate (N = 1) in constant flow at 1,500 W and in variable flow at 1,000 W
    coldPlate.flowMode = FlowMode::Constant;
    coldPlate.loadFromITEquipment = 1500.0;
    coldPlate.doPhysics(*state);
    Real64 const constantMassFlow = coldPlate.massFlowRate;
    Real64 const constantHeat = coldPlate.heatRemovedByFluid;
    Real64 const constantCaseTemp = coldPlate.caseTemperature;
    Real64 const constantOutletTemp = coldPlate.outletTemp;
    EXPECT_NEAR(30.0, coldPlate.auxElecPower, 1.0e-9);
    coldPlate.flowMode = FlowMode::Variable;
    coldPlate.loadFromITEquipment = 1000.0;
    coldPlate.doPhysics(*state);
    Real64 const variableMassFlow = coldPlate.massFlowRate;
    Real64 const variableHeat = coldPlate.heatRemovedByFluid;
    Real64 const variableCaseTemp = coldPlate.caseTemperature;
    Real64 const variableOutletTemp = coldPlate.outletTemp;
    ASSERT_GT(variableMassFlow, 0.0);

    // Sizing: the flow rates stay per plate, the flow registered with the plant is that of all plates
    Real64 const nominalFlowPerPlate = coldPlate.nominalFlowRate;
    coldPlate.nIte = 5.0;
    coldPlate.nZone = 2.0;
    coldPlate.plateZoneMultiplier = 2.0;
    resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::ColdPlateCapacity, "");
    EXPECT_NEAR(nominalFlowPerPlate, coldPlate.nominalFlowRate, 1.0e-12);
    EXPECT_NEAR(coldPlate.nominalFlowRate, coldPlate.maximumFlowRate, 1.0e-12);
    auto registeredFlow = [&]() {
        for (int i = 1; i <= state->dataSize->SaveNumPlantComps; ++i) {
            if (state->dataSize->CompDesWaterFlow(i).SupNode == coldPlate.inletNode) {
                return state->dataSize->CompDesWaterFlow(i).DesVolFlowRate;
            }
        }
        return 0.0;
    };
    EXPECT_NEAR(plates * nominalFlowPerPlate, registeredFlow(), 1.0e-12);

    // A hard-sized maximum flow rate above the nominal flow rate is registered in the variable flow modes only
    coldPlate.maximumFlowRateWasAutoSized = false;
    coldPlate.maximumFlowRate = 2.0 * nominalFlowPerPlate;
    for (FlowMode const mode : {FlowMode::Variable, FlowMode::VariableMinimumFlow, FlowMode::Constant}) {
        SCOPED_TRACE(static_cast<int>(mode));
        coldPlate.flowMode = mode;
        coldPlate.sizeColdPlate(*state);
        EXPECT_NEAR(plates * ((mode == FlowMode::Constant) ? nominalFlowPerPlate : coldPlate.maximumFlowRate), registeredFlow(), 1.0e-12);
    }
    resizeColdPlate(*state, coldPlate, NominalFlowSizingBasis::ColdPlateCapacity, "");

    // Constant flow: the load of the equipment (7,500 W, includes the 5 racks) is 1,500 W per plate. The plant sees 10 plates,
    // the case and coolant outlet temperatures are those of one plate and nothing is added to the zone
    coldPlate.flowMode = FlowMode::Constant;
    coldPlate.loadFromITEquipment = 5.0 * 1500.0;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(plates * constantMassFlow, coldPlate.massFlowRate, 1.0e-9);
    EXPECT_NEAR(plates * constantHeat, coldPlate.heatRemovedByFluid, 1.0e-6);
    EXPECT_NEAR(constantCaseTemp, coldPlate.caseTemperature, 1.0e-9);
    EXPECT_NEAR(constantOutletTemp, coldPlate.outletTemp, 1.0e-9);
    EXPECT_NEAR(0.0, coldPlate.zoneHeatGainRate, 1.0e-9);
    EXPECT_NEAR(plates * 30.0, coldPlate.auxElecPower, 1.0e-9);

    // Variable flow: 5,000 W of equipment load is 1,000 W per plate
    coldPlate.flowMode = FlowMode::Variable;
    coldPlate.loadFromITEquipment = 5.0 * 1000.0;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(plates * variableMassFlow, coldPlate.massFlowRate, 1.0e-6);
    EXPECT_NEAR(plates * variableHeat, coldPlate.heatRemovedByFluid, 1.0e-6);
    EXPECT_NEAR(variableCaseTemp, coldPlate.caseTemperature, 1.0e-6);
    EXPECT_NEAR(variableOutletTemp, coldPlate.outletTemp, 1.0e-6);
    EXPECT_NEAR(0.0, coldPlate.zoneHeatGainRate, 1.0e-6);

    // Saturation: 10,000 W of equipment load is 2,000 W per plate, which one plate cannot remove at its (capped) maximum flow
    capMaximumFlow(*state, coldPlate, 0.1);
    coldPlate.loadFromITEquipment = 5.0 * 2000.0;
    coldPlate.doPhysics(*state);
    Real64 const maxCapacity = std::min(1.0 / nominalResistance, coldPlate.maximumMassFlowRate * cp) * (maxCaseTemp - designInletTemp);
    Real64 const shortfallPerPlate = 2000.0 - maxCapacity;
    ASSERT_GT(shortfallPerPlate, 0.0);
    EXPECT_NEAR(plates * coldPlate.maximumMassFlowRate, coldPlate.massFlowRate, 1.0e-8);
    EXPECT_NEAR(plates * maxCapacity, coldPlate.heatRemovedByFluid, 1.0e-6);
    EXPECT_NEAR(maxCaseTemp, coldPlate.caseTemperature, 1.0e-6);
    // The zone heat gain is per copy of the zone that receives it: the total shortfall divided by its multiplier
    EXPECT_NEAR(plates * shortfallPerPlate / 2.0, coldPlate.zoneHeatGainRate, 1.0e-6); // 2 copies: 1,500 W each when the shortfall is 300 W
    coldPlate.plateZoneMultiplier = 1.0;
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(plates * shortfallPerPlate, coldPlate.zoneHeatGainRate, 1.0e-6); // 1 copy: all of the shortfall of both zone copies
    coldPlate.plateZoneMultiplier = 2.0;

    // Not available: all of the load goes to the zone, per copy
    coldPlate.availabilitySchedule = Sched::GetScheduleAlwaysOff(*state);
    coldPlate.doPhysics(*state);
    EXPECT_NEAR(0.0, coldPlate.massFlowRate, 1.0e-12);
    EXPECT_NEAR(0.0, coldPlate.heatRemovedByFluid, 1.0e-12);
    EXPECT_NEAR(plates * 2000.0 / 2.0, coldPlate.zoneHeatGainRate, 1.0e-6);
    EXPECT_NEAR(0.0, coldPlate.auxElecPower, 1.0e-12);
    coldPlate.availabilitySchedule = Sched::GetScheduleAlwaysOn(*state);

    // Flow-limited loop: the plant delivers only half of the nominal flow of ONE plate (one twentieth per plate): the per-plate
    // physics uses the flow that was delivered, divided by the number of plates
    coldPlate.flowMode = FlowMode::Constant;
    coldPlate.maximumFlowRateWasAutoSized = true;
    coldPlate.maximumFlowRate = coldPlate.nominalFlowRate;
    coldPlate.setMassFlowRates(*state);
    state->dataPlnt->PlantLoop(1).MaxVolFlowRate = 1.0; // a sized loop, so that the plant limits the flow of the component
    state->dataLoopNodes->Node(coldPlate.inletNode).MassFlowRateMaxAvail = 0.5 * coldPlate.nominalMassFlowRate;
    coldPlate.loadFromITEquipment = 5.0 * 1500.0;
    coldPlate.doPhysics(*state);
    Real64 const deliveredPerPlate = 0.5 * coldPlate.nominalMassFlowRate / plates;
    Real64 const limitedCapacity = std::min(1.0 / nominalResistance, deliveredPerPlate * cp) * (maxCaseTemp - designInletTemp);
    ASSERT_LT(limitedCapacity, 1500.0);
    EXPECT_NEAR(0.5 * coldPlate.nominalMassFlowRate, coldPlate.massFlowRate, 1.0e-9);
    EXPECT_NEAR(plates * limitedCapacity, coldPlate.heatRemovedByFluid, 1.0e-6);
    EXPECT_NEAR(plates * (1500.0 - limitedCapacity) / 2.0, coldPlate.zoneHeatGainRate, 1.0e-6);
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_ZoneMultiplierInput)
{
    // A cold plate without paired IT equipment in a zone with multipliers stands for every copy of the zone
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Coil:Cooling:ITE:ColdPlate,
          Plate1,                !- Name
          ,                      !- Availability Schedule Name
          Plate1 Inlet,          !- Inlet Node
          Plate1 Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          VariableFlowMinimumFlow, !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity;     !- Nominal Flow Rate Sizing Basis
    )IDF"));
    state->init_state(*state);
    state->dataGlobal->NumOfZones = 1;
    state->dataHeatBal->Zone.allocate(1);
    state->dataHeatBal->Zone(1).Name = "ZONE ONE";
    state->dataHeatBal->Zone(1).Multiplier = 3;
    state->dataHeatBal->Zone(1).ListMultiplier = 2;

    CoilCoolingITEColdPlateData::processInputForCoilCoolingITEColdPlate(*state);
    ASSERT_EQ(1u, state->dataLiquidCooledITE->coldPlates.size());
    auto const &coldPlate = state->dataLiquidCooledITE->coldPlates[0];
    EXPECT_EQ(6.0, coldPlate.plateZoneMultiplier);
    EXPECT_EQ(6.0, coldPlate.nZone);
    EXPECT_EQ(1.0, coldPlate.nIte);
    EXPECT_EQ(6.0, coldPlate.plateCount());
    EXPECT_EQ(FlowMode::VariableMinimumFlow, coldPlate.flowMode);
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_ConstantResistanceVariableFlowWarning)
{
    // Only the Standard method with a variable flow mode and no modifier curve has a flow set by an energy balance only
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Curve:Exponent,
          Modifier,              !- Name
          0,                     !- Coefficient1 Constant
          1,                     !- Coefficient2 Constant
          -0.452,                !- Coefficient3 Constant
          0.2,                   !- Minimum Value of x
          999;                   !- Maximum Value of x

        Coil:Cooling:ITE:ColdPlate,
          StandardVariable,      !- Name
          ,                      !- Availability Schedule Name
          StandardVariable Inlet,!- Inlet Node
          StandardVariable Outlet,!- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          VariableFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity;     !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          StandardMinimum,       !- Name
          ,                      !- Availability Schedule Name
          StandardMinimum Inlet, !- Inlet Node
          StandardMinimum Outlet,!- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          VariableFlowMinimumFlow,!- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity;     !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          StandardConstant,      !- Name
          ,                      !- Availability Schedule Name
          StandardConstant Inlet,!- Inlet Node
          StandardConstant Outlet,!- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          ConstantFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity;     !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          LMTDVariable,          !- Name
          ,                      !- Availability Schedule Name
          LMTDVariable Inlet,    !- Inlet Node
          LMTDVariable Outlet,   !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          LMTD,                  !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          VariableFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity;     !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          CurveVariable,         !- Name
          ,                      !- Availability Schedule Name
          CurveVariable Inlet,   !- Inlet Node
          CurveVariable Outlet,  !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          Modifier,              !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          VariableFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity;     !- Nominal Flow Rate Sizing Basis
    )IDF"));
    state->init_state(*state);
    state->dataGlobal->NumOfZones = 1;
    state->dataHeatBal->Zone.allocate(1);
    state->dataHeatBal->Zone(1).Name = "ZONE ONE";

    CoilCoolingITEColdPlateData::processInputForCoilCoolingITEColdPlate(*state);
    ASSERT_EQ(5u, state->dataLiquidCooledITE->coldPlates.size());
    // Search the warnings without resetting the error stream and without an expectation
    auto warned = [this](std::string const &name) {
        return compare_err_stream_substring(std::format("Coil:Cooling:ITE:ColdPlate = {}\n", name), false, false);
    };
    EXPECT_TRUE(warned("STANDARDVARIABLE"));
    EXPECT_TRUE(warned("STANDARDMINIMUM"));
    EXPECT_FALSE(warned("STANDARDCONSTANT"));
    EXPECT_FALSE(warned("LMTDVARIABLE"));
    EXPECT_FALSE(warned("CURVEVARIABLE"));
    EXPECT_TRUE(compare_err_stream_substring("the coolant leaves at the case temperature", true));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_ZoneOrSpaceNameInput)
{
    // The heat not removed by the coolant goes to the Zone or Space named by the cold plate: a Zone name spreads it over the Spaces of the
    // Zone, a Space name puts all of it in that Space. The zone multipliers are those of the zone of the space.
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Coil:Cooling:ITE:ColdPlate,
          Plate1,                !- Name
          ,                      !- Availability Schedule Name
          Plate1 Inlet,          !- Inlet Node
          Plate1 Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          VariableFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity;     !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          Plate2,                !- Name
          ,                      !- Availability Schedule Name
          Plate2 Inlet,          !- Inlet Node
          Plate2 Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Space B,               !- Zone or Space Name
          VariableFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity;     !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          Plate3,                !- Name
          ,                      !- Availability Schedule Name
          Plate3 Inlet,          !- Inlet Node
          Plate3 Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Nowhere,               !- Zone or Space Name
          VariableFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity;     !- Nominal Flow Rate Sizing Basis
    )IDF"));
    state->init_state(*state);
    state->dataGlobal->NumOfZones = 1;
    state->dataHeatBal->Zone.allocate(1);
    auto &zone = state->dataHeatBal->Zone(1);
    zone.Name = "ZONE ONE";
    zone.Multiplier = 2;
    zone.numSpaces = 2;
    zone.spaceIndexes.emplace_back(1);
    zone.spaceIndexes.emplace_back(2);
    zone.FloorArea = 100.0;
    state->dataGlobal->numSpaces = 2;
    state->dataHeatBal->space.allocate(2);
    state->dataHeatBal->space(1).Name = "SPACE A";
    state->dataHeatBal->space(1).zoneNum = 1;
    state->dataHeatBal->space(1).FloorArea = 25.0;
    state->dataHeatBal->space(2).Name = "SPACE B";
    state->dataHeatBal->space(2).zoneNum = 1;
    state->dataHeatBal->space(2).FloorArea = 75.0;
    state->dataHeatBal->spaceIntGainDevices.allocate(2);

    // A name that is neither a Zone nor a Space is an input error
    ASSERT_THROW(CoilCoolingITEColdPlateData::processInputForCoilCoolingITEColdPlate(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("Zone or Space Name = NOWHERE, item not found.", false));

    auto const &plates = state->dataLiquidCooledITE->coldPlates;
    ASSERT_EQ(3u, plates.size());
    for (int i : {0, 1}) {
        EXPECT_EQ(2.0, plates[i].plateZoneMultiplier);
        EXPECT_EQ(2.0, plates[i].plateCount());
    }
    // PLATE1 (Zone) is a device of both Spaces with their floor area fractions; PLATE2 (Space B) of Space B only
    auto const &spaceA = state->dataHeatBal->spaceIntGainDevices(1);
    auto const &spaceB = state->dataHeatBal->spaceIntGainDevices(2);
    ASSERT_EQ(1, spaceA.numberOfDevices);
    ASSERT_EQ(2, spaceB.numberOfDevices);
    EXPECT_EQ("PLATE1", spaceA.device(1).CompObjectName);
    EXPECT_NEAR(0.25, spaceA.device(1).spaceGainFrac, 1.0e-12);
    EXPECT_EQ("PLATE1", spaceB.device(1).CompObjectName);
    EXPECT_NEAR(0.75, spaceB.device(1).spaceGainFrac, 1.0e-12);
    EXPECT_EQ("PLATE2", spaceB.device(2).CompObjectName);
    EXPECT_NEAR(1.0, spaceB.device(2).spaceGainFrac, 1.0e-12);
    EXPECT_EQ(&plates[1].zoneHeatGainRate, spaceB.device(2).PtrConvectGainRate);
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_MultiSpaceZoneWithoutSpaceFloorArea)
{
    ASSERT_TRUE(process_idf(R"IDF(
        Zone,
          Server Room,           !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          1,                     !- Multiplier
          3,                     !- Ceiling Height
          300,                   !- Volume
          100;                   !- Floor Area

        Space,
          East,                  !- Name
          Server Room,           !- Zone Name
          3,                     !- Ceiling Height
          150,                   !- Volume
          0;                     !- Floor Area

        Space,
          West,                  !- Name
          Server Room,           !- Zone Name
          3,                     !- Ceiling Height
          150,                   !- Volume
          0;                     !- Floor Area

        Coil:Cooling:ITE:ColdPlate,
          Server Plate,          !- Name
          ,                      !- Availability Schedule Name
          Plate Inlet,           !- Inlet Node
          Plate Outlet,          !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          0.001,                 !- Nominal Liquid Flow Rate
          0.001,                 !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Server Room;           !- Zone or Space Name
    )IDF"));
    state->init_state(*state);
    bool errorsFound = false;
    HeatBalanceManager::GetZoneData(*state, errorsFound);
    SurfaceGeometry::SetupZoneGeometry(*state, errorsFound);
    ASSERT_FALSE(errorsFound);
    // Neither space has floor surfaces, so the zone override alone cannot determine their shares.
    ASSERT_DOUBLE_EQ(100.0, state->dataHeatBal->Zone(1).FloorArea);
    ASSERT_DOUBLE_EQ(0.0, state->dataHeatBal->space(1).FloorArea);
    ASSERT_DOUBLE_EQ(0.0, state->dataHeatBal->space(2).FloorArea);
    ASSERT_THROW(InternalHeatGains::GetInternalHeatGainsInput(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("Cannot distribute cold plate heat by floor area among the spaces in Zone=\"SERVER ROOM\"."));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_FollowMultipliersInput)
{
    // Follow IT Equipment Multipliers = None: N is 1 in a zone without multipliers
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Coil:Cooling:ITE:ColdPlate,
          Plate1,                !- Name
          ,                      !- Availability Schedule Name
          Plate1 Inlet,          !- Inlet Node
          Plate1 Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          VariableFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity,     !- Nominal Flow Rate Sizing Basis
          None;                  !- Follow IT Equipment Multipliers

        Coil:Cooling:ITE:ColdPlate,
          Plate2,                          !- Name
          ,                                !- Availability Schedule Name
          Plate2 Inlet,                    !- Inlet Node
          Plate2 Outlet,                   !- Outlet Node
          0.025,                           !- Nominal Thermal Resistance
          85,                              !- Maximum Case Temperature
          80,                              !- Target Case Operating Temperature
          ,                                !- Thermal Resistance Modifier Curve Name
          Standard,                        !- Thermal Resistance Method
          Autosize,                        !- Nominal Liquid Flow Rate
          Autosize,                        !- Maximum Liquid Flow Rate
          0,                               !- Auxiliary Electric Power
          Zone One,                        !- Zone or Space Name
          VariableFlow,                    !- Flow Mode
          General,                         !- End-Use Subcategory
          ,                                !- IT Equipment Load Schedule Name
          1,                               !- Sizing Factor
          ColdPlateCapacity,               !- Nominal Flow Rate Sizing Basis
          ITEMultiplierAndZoneMultiplier;  !- Follow IT Equipment Multipliers

        Coil:Cooling:ITE:ColdPlate,
          Plate3,                          !- Name
          ,                                !- Availability Schedule Name
          Plate3 Inlet,                    !- Inlet Node
          Plate3 Outlet,                   !- Outlet Node
          0.025,                           !- Nominal Thermal Resistance
          85,                              !- Maximum Case Temperature
          80,                              !- Target Case Operating Temperature
          ,                                !- Thermal Resistance Modifier Curve Name
          Standard,                        !- Thermal Resistance Method
          Autosize,                        !- Nominal Liquid Flow Rate
          Autosize,                        !- Maximum Liquid Flow Rate
          0,                               !- Auxiliary Electric Power
          Zone Two,                        !- Zone or Space Name
          VariableFlow,                    !- Flow Mode
          General,                         !- End-Use Subcategory
          ,                                !- IT Equipment Load Schedule Name
          1,                               !- Sizing Factor
          ColdPlateCapacity,               !- Nominal Flow Rate Sizing Basis
          ITEMultiplierAndZoneMultiplier;  !- Follow IT Equipment Multipliers

        Coil:Cooling:ITE:ColdPlate,
          Plate4,                !- Name
          ,                      !- Availability Schedule Name
          Plate4 Inlet,          !- Inlet Node
          Plate4 Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone Two,              !- Zone or Space Name
          VariableFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          ColdPlateCapacity,     !- Nominal Flow Rate Sizing Basis
          None;                  !- Follow IT Equipment Multipliers
    )IDF"));
    state->init_state(*state);
    state->dataGlobal->NumOfZones = 2;
    state->dataHeatBal->Zone.allocate(2);
    state->dataHeatBal->Zone(1).Name = "ZONE ONE";
    state->dataHeatBal->Zone(2).Name = "ZONE TWO";
    state->dataHeatBal->Zone(2).Multiplier = 3;

    // None in a zone with a zone multiplier greater than 1 is a severe error
    ASSERT_THROW(CoilCoolingITEColdPlateData::processInputForCoilCoolingITEColdPlate(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring(
        "Follow IT Equipment Multipliers = None is not allowed for object \"PLATE4\" because zone \"ZONE TWO\" has a zone "
        "multiplier of 3.",
        false));
    EXPECT_FALSE(compare_err_stream_substring("object \"PLATE1\"", false, false));
    EXPECT_FALSE(compare_err_stream_substring("object \"PLATE3\"", false, false));

    // The plates in the unmultiplied zone and the plate that follows the multipliers in the multiplied zone
    auto const &plates = state->dataLiquidCooledITE->coldPlates;
    ASSERT_EQ(4u, plates.size());
    EXPECT_EQ(FollowMultipliers::None, plates[0].followMultipliers);
    EXPECT_EQ(1.0, plates[0].plateCount());
    EXPECT_EQ(FollowMultipliers::ITEMultiplierAndZoneMultiplier, plates[1].followMultipliers);
    EXPECT_EQ(1.0, plates[1].plateCount());
    EXPECT_EQ(3.0, plates[2].plateCount());
    EXPECT_EQ(3.0, plates[2].plateZoneMultiplier);
}

namespace {
    void getPairedITEquipmentInput(EnergyPlusData &state)
    {
        bool errorsFound = false;
        state.dataGlobal->TimeStepsInHour = 1;
        state.dataGlobal->MinutesInTimeStep = 60;
        state.init_state(state);
        HeatBalanceManager::GetZoneData(state, errorsFound);
        ASSERT_FALSE(errorsFound);
        state.dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(2);
        state.dataZoneTempPredictorCorrector->zoneHeatBalance(1).MAT = 24.0;
        state.dataZoneTempPredictorCorrector->zoneHeatBalance(2).MAT = 24.0;
        // The IT equipment input pairs the cold plates, before the plant input is read
        InternalHeatGains::GetInternalHeatGainsInput(state);
        state.dataInternalHeatGains->GetInternalHeatGainsInputFlag = false;
    }

    // Put a cold plate read from the input alone on the demand side of a plant loop, as in setupColdPlate, to size it
    void connectToPlantLoop(EnergyPlusData &state, CoilCoolingITEColdPlateData &coldPlate)
    {
        state.dataPlnt->TotNumLoops = 1;
        state.dataPlnt->PlantLoop.allocate(1);
        auto &loop = state.dataPlnt->PlantLoop(1);
        loop.FluidName = "PG25";
        loop.glycol = Fluid::GetGlycol(state, "PG25");
        ASSERT_NE(nullptr, loop.glycol);
        loop.PlantSizNum = 1;
        auto &demandSide = loop.LoopSide(DataPlant::LoopSideLocation::Demand);
        demandSide.TotalBranches = 1;
        demandSide.Branch.allocate(1);
        demandSide.Branch(1).TotalComponents = 1;
        demandSide.Branch(1).Comp.allocate(1);
        state.dataSize->PlantSizData.allocate(1);
        state.dataSize->PlantSizData(1).ExitTemp = designInletTemp;
        state.dataSize->PlantSizData(1).DeltaT = loopDeltaT;
        coldPlate.plantLoc.loopNum = 1;
        coldPlate.plantLoc.loopSideNum = DataPlant::LoopSideLocation::Demand;
        coldPlate.plantLoc.branchNum = 1;
        coldPlate.plantLoc.compNum = 1;
        coldPlate.plantLoc.loop = &loop;
        coldPlate.plantLoc.side = &demandSide;
        coldPlate.plantLoc.branch = &demandSide.Branch(1);
        coldPlate.plantLoc.comp = &demandSide.Branch(1).Comp(1);
    }

    // Design load of one cold plate that gives its autosized nominal flow rate
    Real64 designLoadFromFlow(EnergyPlusData &state, CoilCoolingITEColdPlateData const &coldPlate)
    {
        auto *glycol = coldPlate.plantLoc.loop->glycol;
        Real64 const cp = glycol->getSpecificHeat(state, designInletTemp, "designLoadFromFlow");
        Real64 const rho = glycol->getDensity(state, coldPlate.getReferenceTemperature(state), "designLoadFromFlow");
        return coldPlate.nominalFlowRate * rho * cp * loopDeltaT;
    }
} // namespace

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_PairedITEquipment)
{
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Zone,
          ZONE ONE,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          2,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Zone,
          ZONE TWO,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          1,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Schedule:Constant,
          AlwaysOn,              !- Name
          ,                      !- Schedule Type Limits Name
          1.0;                   !- Hourly Value

        Schedule:Constant,
          PlateB Load,           !- Name
          ,                      !- Schedule Type Limits Name
          400.0;                 !- Hourly Value

        ElectricEquipment:ITE:LiquidCooled,
          Rack,                        !- Name
          ZONE ONE,                    !- Zone or Space Name
          AlwaysOn,                    !- Availability Schedule Name
          AlwaysOn,                    !- Compute Load Schedule Name
          1500,                        !- Design Power Input
          5,                           !- Multiplier
          0.0,                         !- Design Fan Power Input Fraction
          ,                            !- IT Equipment Power Modifier Curve Name
          0.8,                         !- Liquid Heat Capture Fraction
          ,                            !- Liquid Heat Capture Fraction Schedule Name
          ,                            !- CPU End-Use Subcategory
          ,                            !- Fan End-Use Subcategory
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 1 Object Type
          PlateA,                      !- Cooling Coil 1 Name
          0.75,                        !- Cooling Coil 1 Load Fraction
          ,                            !- Cooling Coil 1 Load Fraction Schedule Name
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 2 Object Type
          PlateB,                      !- Cooling Coil 2 Name
          0.25,                        !- Cooling Coil 2 Load Fraction
          ;                            !- Cooling Coil 2 Load Fraction Schedule Name

        Coil:Cooling:ITE:ColdPlate,
          PlateA,                !- Name
          ,                      !- Availability Schedule Name
          PlateA Inlet,          !- Inlet Node
          PlateA Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          ,                      !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          ZONE ONE,              !- Zone or Space Name
          ConstantFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          MaximumITELoad;        !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          PlateB,                          !- Name
          ,                                !- Availability Schedule Name
          PlateB Inlet,                    !- Inlet Node
          PlateB Outlet,                   !- Outlet Node
          0.025,                           !- Nominal Thermal Resistance
          85,                              !- Maximum Case Temperature
          80,                              !- Target Case Operating Temperature
          ,                                !- Thermal Resistance Modifier Curve Name
          Standard,                        !- Thermal Resistance Method
          Autosize,                        !- Nominal Liquid Flow Rate
          Autosize,                        !- Maximum Liquid Flow Rate
          0,                               !- Auxiliary Electric Power
          ZONE TWO,                        !- Zone or Space Name
          ConstantFlow,                    !- Flow Mode
          General,                         !- End-Use Subcategory
          PlateB Load,                     !- IT Equipment Load Schedule Name
          1,                               !- Sizing Factor
          MaximumITELoad,                  !- Nominal Flow Rate Sizing Basis
          ITEMultiplierAndZoneMultiplier;  !- Follow IT Equipment Multipliers
    )IDF"));
    getPairedITEquipmentInput(*state);
    EXPECT_FALSE(compare_err_stream_substring("not yet simulated", false, false));

    // Pairing: each coil of the rack knows its cold plate, and each cold plate takes N from the rack and its zone
    auto &plates = state->dataLiquidCooledITE->coldPlates;
    ASSERT_EQ(2u, plates.size());
    auto &plateA = plates[0];
    auto &plateB = plates[1];
    auto const &rack = state->dataHeatBal->ZoneITELiquidCooled(1);
    EXPECT_EQ(0, rack.CoolingCoils[0].coldPlateIndex);
    EXPECT_EQ(1, rack.CoolingCoils[1].coldPlateIndex);
    for (auto const *plate : {&plateA, &plateB}) {
        EXPECT_EQ(1, plate->pairedITEquipmentNum);
        EXPECT_EQ(5.0, plate->nIte);
        EXPECT_EQ(2.0, plate->nZone); // the zone multiplier of the zone of the rack, also for PLATEB in ZONE TWO
        EXPECT_EQ(10.0, plate->plateCount());
    }
    EXPECT_EQ(2.0, plateA.plateZoneMultiplier);
    EXPECT_EQ(1.0, plateB.plateZoneMultiplier);

    // Nominal electric load per zone copy includes the rack at its location and the plate schedule at its location.
    EXPECT_DOUBLE_EQ(5.0 * 1500.0, state->dataHeatBal->Zone(1).InternalHeatGains);
    EXPECT_DOUBLE_EQ(10.0 * 400.0, state->dataHeatBal->Zone(2).InternalHeatGains);

    // Each time step the rack passes its share to each cold plate: 5 x 1500 W x 0.8 = 6000 W, split 4500 W / 1500 W
    InternalHeatGains::CalcZoneITEqLiquidCooled(*state);
    constexpr Real64 tol = 1.0e-6;
    EXPECT_NEAR(4500.0, plateA.loadFromITEquipment, tol);
    EXPECT_NEAR(1500.0, plateB.loadFromITEquipment, tol);
    EXPECT_DOUBLE_EQ(0.0, rack.PowerRpt[(int)DataHeatBalance::LiquidITERptVars::LiquidHeatGain]);
    EXPECT_NEAR(1500.0, rack.directConvectiveGainRate, tol);

    // MaximumITELoad sizing uses the design load of the rack for one cold plate: 1500 W x 0.8 x 0.75 = 900 W for PLATEA (no schedule),
    // and 1500 W x 0.8 x 0.25 = 300 W plus the 400 W schedule for PLATEB
    state->dataPlnt->PlantFinalSizesOkayToReport = true;
    connectToPlantLoop(*state, plateA);
    plateA.sizeColdPlate(*state);
    EXPECT_NEAR(900.0, designLoadFromFlow(*state, plateA), 1.0e-6);
    EXPECT_DOUBLE_EQ(plateA.nominalFlowRate, plateA.maximumFlowRate);
    EXPECT_TRUE(compare_eio_stream_substring("PLATEA, Design Size Maximum Liquid Flow Rate [m3/s]", false));
    connectToPlantLoop(*state, plateB);
    plateB.sizeColdPlate(*state);
    EXPECT_NEAR(700.0, designLoadFromFlow(*state, plateB), 1.0e-6);
    EXPECT_DOUBLE_EQ(plateB.nominalFlowRate, plateB.maximumFlowRate);
    EXPECT_TRUE(compare_eio_stream_substring("PLATEB, Design Size Maximum Liquid Flow Rate [m3/s]", false));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_ZoneSizingUnavailablePlateGains)
{
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Zone,
          ZONE ONE,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          2,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Zone,
          ZONE TWO,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          1,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Schedule:Constant,
          AlwaysOn,              !- Name
          ,                      !- Schedule Type Limits Name
          1.0;                   !- Hourly Value

        Schedule:Constant,
          PlateB Load,           !- Name
          ,                      !- Schedule Type Limits Name
          400.0;                 !- Hourly Value

        ElectricEquipment:ITE:LiquidCooled,
          Rack,                        !- Name
          ZONE ONE,                    !- Zone or Space Name
          AlwaysOn,                    !- Availability Schedule Name
          AlwaysOn,                    !- Compute Load Schedule Name
          1500,                        !- Design Power Input
          5,                           !- Multiplier
          0.0,                         !- Design Fan Power Input Fraction
          ,                            !- IT Equipment Power Modifier Curve Name
          0.8,                         !- Liquid Heat Capture Fraction
          ,                            !- Liquid Heat Capture Fraction Schedule Name
          ,                            !- CPU End-Use Subcategory
          ,                            !- Fan End-Use Subcategory
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 1 Object Type
          PlateA,                      !- Cooling Coil 1 Name
          0.75,                        !- Cooling Coil 1 Load Fraction
          ,                            !- Cooling Coil 1 Load Fraction Schedule Name
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 2 Object Type
          PlateB,                      !- Cooling Coil 2 Name
          0.25,                        !- Cooling Coil 2 Load Fraction
          ;                            !- Cooling Coil 2 Load Fraction Schedule Name

        Coil:Cooling:ITE:ColdPlate,
          PlateA,                !- Name
          ,                      !- Availability Schedule Name
          PlateA Inlet,          !- Inlet Node
          PlateA Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          ZONE ONE,              !- Zone or Space Name
          ConstantFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          MaximumITELoad;        !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          PlateB,                          !- Name
          ,                                !- Availability Schedule Name
          PlateB Inlet,                    !- Inlet Node
          PlateB Outlet,                   !- Outlet Node
          0.025,                           !- Nominal Thermal Resistance
          85,                              !- Maximum Case Temperature
          80,                              !- Target Case Operating Temperature
          ,                                !- Thermal Resistance Modifier Curve Name
          Standard,                        !- Thermal Resistance Method
          Autosize,                        !- Nominal Liquid Flow Rate
          Autosize,                        !- Maximum Liquid Flow Rate
          0,                               !- Auxiliary Electric Power
          ZONE TWO,                        !- Zone or Space Name
          ConstantFlow,                    !- Flow Mode
          General,                         !- End-Use Subcategory
          PlateB Load,                     !- IT Equipment Load Schedule Name
          1,                               !- Sizing Factor
          MaximumITELoad,                  !- Nominal Flow Rate Sizing Basis
          ITEMultiplierAndZoneMultiplier;  !- Follow IT Equipment Multipliers
    )IDF"));
    getPairedITEquipmentInput(*state);
    state->dataZoneTempPredictorCorrector->spaceHeatBalance.allocate(2);
    createFacilityElectricPowerServiceObject(*state);
    state->dataGlobal->ZoneSizingCalc = true;
    auto &plates = state->dataLiquidCooledITE->coldPlates;
    ASSERT_EQ(2u, plates.size());
    for (auto &plate : plates) {
        plate.availabilitySchedule = Sched::GetScheduleAlwaysOff(*state);
    }

    InternalHeatGains::InitInternalHeatGains(*state);
    // Each copy of the rack zone receives 1500 W directly and 4500 W at Plate A.
    EXPECT_DOUBLE_EQ(6000.0, InternalHeatGains::zoneSumAllInternalConvectionGains(*state, 1));
    // Plate B releases 300 W from the rack and 400 W from its schedule for each of ten plates in Zone Two.
    EXPECT_DOUBLE_EQ(7000.0, InternalHeatGains::zoneSumAllInternalConvectionGains(*state, 2));

    plates[1].availabilitySchedule = Sched::GetScheduleAlwaysOn(*state);
    InternalHeatGains::InitInternalHeatGains(*state);
    EXPECT_DOUBLE_EQ(6000.0, InternalHeatGains::zoneSumAllInternalConvectionGains(*state, 1));
    EXPECT_DOUBLE_EQ(0.0, InternalHeatGains::zoneSumAllInternalConvectionGains(*state, 2));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_ZoneSizingCapacity)
{
    // During zone sizing, an available plate releases the part of its load above its capacity at the Sizing:Plant design inlet temperature
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration
    )IDF"));
    CoilCoolingITEColdPlateData coldPlate;
    setupColdPlate(*state, coldPlate, ThermalResistanceMethod::Standard);
    constexpr Real64 load = 3000.0;
    Real64 const temperatureDifference = maxCaseTemp - designInletTemp;
    Real64 const resistanceLimit = temperatureDifference / nominalResistance; // 2200 W
    auto *glycol = coldPlate.plantLoc.loop->glycol;
    Real64 const cp = glycol->getSpecificHeat(*state, designInletTemp, "ZoneSizingCapacity");
    Real64 const rho = glycol->getDensity(*state, coldPlate.getReferenceTemperature(*state), "ZoneSizingCapacity");

    // Autosized flow rates: the thermal resistance limits the heat removed
    coldPlate.loadFromITEquipment = load;
    coldPlate.calcZoneSizingGain(*state);
    EXPECT_NEAR(load - resistanceLimit, coldPlate.zoneHeatGainRate, 1.0e-9);
    EXPECT_NEAR(resistanceLimit / load, coldPlate.loadFractionRemoved, 1.0e-12);

    // A load below the capacity is removed
    coldPlate.loadFromITEquipment = 1000.0;
    coldPlate.calcZoneSizingGain(*state);
    EXPECT_DOUBLE_EQ(0.0, coldPlate.zoneHeatGainRate);
    EXPECT_DOUBLE_EQ(1.0, coldPlate.loadFractionRemoved);

    // Hard-sized nominal flow rate with ConstantFlow: the capacity rate of the coolant (below 1/R) limits the heat removed
    constexpr Real64 capacityRate = 20.0; // W/K
    coldPlate.loadFromITEquipment = load;
    coldPlate.flowMode = FlowMode::Constant;
    coldPlate.nominalFlowRateWasAutoSized = false;
    coldPlate.nominalFlowRate = capacityRate / (rho * cp);
    coldPlate.calcZoneSizingGain(*state);
    EXPECT_NEAR(load - capacityRate * temperatureDifference, coldPlate.zoneHeatGainRate, 1.0e-6);

    // VariableFlow uses the hard-sized maximum flow rate
    coldPlate.flowMode = FlowMode::Variable;
    coldPlate.maximumFlowRateWasAutoSized = false;
    coldPlate.maximumFlowRate = 1.5 * coldPlate.nominalFlowRate;
    coldPlate.calcZoneSizingGain(*state);
    EXPECT_NEAR(load - 1.5 * capacityRate * temperatureDifference, coldPlate.zoneHeatGainRate, 1.0e-6);

    // LMTD uses the effectiveness at the hard-sized flow rate
    coldPlate.thermalResistanceMethod = ThermalResistanceMethod::LMTD;
    Real64 const maximumCapacityRate = 1.5 * capacityRate;
    Real64 const lmtdCapacity = maximumCapacityRate * (1.0 - std::exp(-1.0 / (maximumCapacityRate * nominalResistance))) * temperatureDifference;
    coldPlate.calcZoneSizingGain(*state);
    EXPECT_NEAR(load - lmtdCapacity, coldPlate.zoneHeatGainRate, 1.0e-6);

    // Before plant sizing, an autosized LMTD plate has the same attainable capacity as one with the equivalent specified flow.
    coldPlate.nominalFlowSizingBasis = NominalFlowSizingBasis::MaximumITELoad;
    coldPlate.itLoadSchedule = Sched::AddScheduleConstant(*state, "Plate load", load);
    coldPlate.loadFromITEquipment = 0.0;
    coldPlate.nominalFlowRateWasAutoSized = true;
    coldPlate.nominalFlowRate = DataSizing::AutoSize;
    coldPlate.maximumFlowRateWasAutoSized = true;
    coldPlate.maximumFlowRate = DataSizing::AutoSize;
    Real64 const lmtdLoadLimit = loopDeltaT / (nominalResistance * std::log(temperatureDifference / (temperatureDifference - loopDeltaT)));
    coldPlate.calcZoneSizingGain(*state);
    EXPECT_NEAR(load - lmtdLoadLimit, coldPlate.zoneHeatGainRate, 1.0e-6);
    EXPECT_NEAR(lmtdLoadLimit / load, coldPlate.loadFractionRemoved, 1.0e-9);

    coldPlate.nominalFlowRateWasAutoSized = false;
    coldPlate.nominalFlowRate = lmtdLoadLimit / (loopDeltaT * cp * rho);
    coldPlate.calcZoneSizingGain(*state);
    EXPECT_NEAR(load - lmtdLoadLimit, coldPlate.zoneHeatGainRate, 1.0e-6);

    // An unavailable plate releases its whole load
    coldPlate.availabilitySchedule = Sched::GetScheduleAlwaysOff(*state);
    coldPlate.calcZoneSizingGain(*state);
    EXPECT_DOUBLE_EQ(load, coldPlate.zoneHeatGainRate);
    EXPECT_DOUBLE_EQ(0.0, coldPlate.loadFractionRemoved);

    // Without a Sizing:Plant object, an available plate is assumed to remove its whole load
    coldPlate.availabilitySchedule = Sched::GetScheduleAlwaysOn(*state);
    coldPlate.plantLoc.loop->PlantSizNum = 0;
    coldPlate.calcZoneSizingGain(*state);
    EXPECT_DOUBLE_EQ(0.0, coldPlate.zoneHeatGainRate);
    EXPECT_DOUBLE_EQ(1.0, coldPlate.loadFractionRemoved);
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_ScheduleLoadElectricity)
{
    // The IT equipment of the load schedule is interior equipment electricity in the zone of the plate, also when the plate is unavailable
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Zone,
          ZONE ONE,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          2,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Schedule:Constant,
          Plate Load,            !- Name
          ,                      !- Schedule Type Limits Name
          400.0;                 !- Hourly Value

        Coil:Cooling:ITE:ColdPlate,
          Plate,                 !- Name
          ,                      !- Availability Schedule Name
          Plate Inlet,           !- Inlet Node
          Plate Outlet,          !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          0.001,                 !- Nominal Liquid Flow Rate
          0.001,                 !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          ZONE ONE,              !- Zone or Space Name
          ConstantFlow,          !- Flow Mode
          Supplemental ITE,      !- End-Use Subcategory
          Plate Load;            !- IT Equipment Load Schedule Name
    )IDF"));
    getPairedITEquipmentInput(*state);
    auto &plate = state->dataLiquidCooledITE->coldPlates[0];
    plate.oneTimeInit_new(*state);
    int const meter = GetMeterIndex(*state, "SUPPLEMENTAL ITE:INTERIOREQUIPMENT:ELECTRICITY");
    ASSERT_GE(meter, 0);

    connectToPlantLoop(*state, plate);
    plate.sizeColdPlate(*state);
    plate.availabilitySchedule = Sched::GetScheduleAlwaysOff(*state);
    plate.plantLoc.side->FlowLock = DataPlant::FlowLock::Locked;
    state->dataHVACGlobal->TimeStepSysSec = 300.0;
    Real64 plantLoad = 0.0;
    plate.simulate(*state, plate.plantLoc, true, plantLoad, true);

    // Two plates, one in each copy of the zone; the meter applies the zone multiplier
    EXPECT_DOUBLE_EQ(400.0, state->dataHeatBal->Zone(1).InternalHeatGains);
    EXPECT_DOUBLE_EQ(2.0, plate.plateCount());
    EXPECT_DOUBLE_EQ(400.0, plate.itScheduleElecPower);
    EXPECT_DOUBLE_EQ(400.0 * 300.0, plate.itScheduleElecEnergy);
    EXPECT_DOUBLE_EQ(2.0 * 400.0 * 300.0, GetInstantMeterValue(*state, meter, OutputProcessor::TimeStepType::System));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_ZoneWithSharedSpaceType)
{
    ASSERT_TRUE(process_idf(R"IDF(
        Zone,
          Zone One,              !- Name
          0, 0, 0, 0,            !- Rotation and origin
          1,                     !- Type
          2;                     !- Multiplier

        Space, Server A, Zone One, 3, 60, 20, Server;
        Space, Server B, Zone One, 3, 120, 40, Server;

        Schedule:Constant, IT Load, , 400;

        Coil:Cooling:ITE:ColdPlate,
          Plate,                 !- Name
          ,                      !- Availability Schedule Name
          Plate Inlet,           !- Inlet Node
          Plate Outlet,          !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          0.001,                 !- Nominal Liquid Flow Rate
          0.001,                 !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          Zone One,              !- Zone or Space Name
          ConstantFlow,          !- Flow Mode
          Supplemental ITE,      !- End-Use Subcategory
          IT Load;               !- IT Equipment Load Schedule Name
    )IDF"));
    state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->MinutesInTimeStep = 60;
    state->init_state(*state);
    bool errorsFound = false;
    HeatBalanceManager::GetZoneData(*state, errorsFound);
    SurfaceGeometry::SetupZoneGeometry(*state, errorsFound);
    ASSERT_FALSE(errorsFound);
    InternalHeatGains::GetInternalHeatGainsInput(*state);
    ASSERT_EQ(1u, state->dataLiquidCooledITE->coldPlates.size());
    auto &plate = state->dataLiquidCooledITE->coldPlates.front();
    plate.oneTimeInit_new(*state);
    ASSERT_EQ(2u, plate.spaceGainDevices.size());
    state->dataHVACGlobal->TimeStepSysSec = 300.0;
    plate.report(*state);

    Real64 const reportedEnergy = 400.0 * 300.0;
    Real64 const totalEnergy = 2.0 * reportedEnergy;
    EXPECT_DOUBLE_EQ(reportedEnergy, plate.itScheduleElecEnergy);
    auto checkMeter = [&](std::string const &name, Real64 energy) {
        int const meter = GetMeterIndex(*state, name);
        ASSERT_GE(meter, 0) << name;
        EXPECT_DOUBLE_EQ(energy, GetInstantMeterValue(*state, meter, OutputProcessor::TimeStepType::System)) << name;
    };
    checkMeter("ELECTRICITY:FACILITY", totalEnergy);
    checkMeter("INTERIOREQUIPMENT:ELECTRICITY:ZONE:ZONE ONE", totalEnergy);
    checkMeter("ELECTRICITY:SPACETYPE:SERVER", totalEnergy);
    checkMeter("INTERIOREQUIPMENT:ELECTRICITY:SPACETYPE:SERVER", totalEnergy);
    checkMeter("SUPPLEMENTAL ITE:INTERIOREQUIPMENT:ELECTRICITY:SPACETYPE:SERVER", totalEnergy);
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_RackReportsDeliveredCooling)
{
    using DataHeatBalance::LiquidITERptVars;
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Zone,
          ZONE ONE,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          2,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Zone,
          ZONE TWO,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          1,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Schedule:Constant,
          AlwaysOn,              !- Name
          ,                      !- Schedule Type Limits Name
          1.0;                   !- Hourly Value

        Schedule:Constant,
          PlateB Load,           !- Name
          ,                      !- Schedule Type Limits Name
          400.0;                 !- Hourly Value

        ElectricEquipment:ITE:LiquidCooled,
          Rack,                        !- Name
          ZONE ONE,                    !- Zone or Space Name
          AlwaysOn,                    !- Availability Schedule Name
          AlwaysOn,                    !- Compute Load Schedule Name
          1500,                        !- Design Power Input
          5,                           !- Multiplier
          0.0,                         !- Design Fan Power Input Fraction
          ,                            !- IT Equipment Power Modifier Curve Name
          0.8,                         !- Liquid Heat Capture Fraction
          ,                            !- Liquid Heat Capture Fraction Schedule Name
          ,                            !- CPU End-Use Subcategory
          ,                            !- Fan End-Use Subcategory
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 1 Object Type
          PlateA,                      !- Cooling Coil 1 Name
          0.75,                        !- Cooling Coil 1 Load Fraction
          ,                            !- Cooling Coil 1 Load Fraction Schedule Name
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 2 Object Type
          PlateB,                      !- Cooling Coil 2 Name
          0.25,                        !- Cooling Coil 2 Load Fraction
          ;                            !- Cooling Coil 2 Load Fraction Schedule Name

        Coil:Cooling:ITE:ColdPlate,
          PlateA,                !- Name
          ,                      !- Availability Schedule Name
          PlateA Inlet,          !- Inlet Node
          PlateA Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          ZONE ONE,              !- Zone or Space Name
          ConstantFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          MaximumITELoad;        !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          PlateB,                          !- Name
          ,                                !- Availability Schedule Name
          PlateB Inlet,                    !- Inlet Node
          PlateB Outlet,                   !- Outlet Node
          0.025,                           !- Nominal Thermal Resistance
          85,                              !- Maximum Case Temperature
          80,                              !- Target Case Operating Temperature
          ,                                !- Thermal Resistance Modifier Curve Name
          Standard,                        !- Thermal Resistance Method
          Autosize,                        !- Nominal Liquid Flow Rate
          Autosize,                        !- Maximum Liquid Flow Rate
          0,                               !- Auxiliary Electric Power
          ZONE TWO,                        !- Zone or Space Name
          ConstantFlow,                    !- Flow Mode
          General,                         !- End-Use Subcategory
          PlateB Load,                     !- IT Equipment Load Schedule Name
          1,                               !- Sizing Factor
          MaximumITELoad,                  !- Nominal Flow Rate Sizing Basis
          ITEMultiplierAndZoneMultiplier;  !- Follow IT Equipment Multipliers
    )IDF"));
    getPairedITEquipmentInput(*state);
    auto &plateA = state->dataLiquidCooledITE->coldPlates[0];
    auto &plateB = state->dataLiquidCooledITE->coldPlates[1];
    auto const &rack = state->dataHeatBal->ZoneITELiquidCooled(1);
    state->dataGlobal->TimeStepZoneSec = 900.0;
    InternalHeatGains::CalcZoneITEqLiquidCooled(*state);

    plateA.oneTimeInit_new(*state);
    plateB.oneTimeInit_new(*state);
    int const coolingDemandMeter = GetMeterIndex(*state, "PLANTLOOPCOOLINGDEMAND:FACILITY");
    ASSERT_GE(coolingDemandMeter, 0);

    // Plate A has imposed flow while unavailable. Plate B sees 300 W of rack load and 400 W of supplemental load per plate.
    connectToPlantLoop(*state, plateA);
    plateA.sizeColdPlate(*state);
    plateA.availabilitySchedule = Sched::GetScheduleAlwaysOff(*state);
    plateA.plantLoc.side->FlowLock = DataPlant::FlowLock::Locked;
    state->dataLoopNodes->Node(plateA.inletNode).MassFlowRate = 1.0;
    // The predictor samples the previous timestep's plate gain before the plant runs.
    plateB.zoneHeatGainRate = 1000.0;
    InternalHeatGains::UpdateInternalGainValues(*state);
    InternalHeatGains::ReportInternalHeatGains(*state);
    Real64 plantLoad = 0.0;
    plateA.simulate(*state, plateA.plantLoc, true, plantLoad, true);
    EXPECT_DOUBLE_EQ(6000.0, InternalHeatGains::zoneSumAllInternalConvectionGains(*state, 1)); // direct rack heat plus plate A
    EXPECT_DOUBLE_EQ(0.0, plateA.heatRemovedByFluid);
    EXPECT_DOUBLE_EQ(4500.0, plateA.zoneHeatGainRate);

    connectToPlantLoop(*state, plateB);
    plateB.sizeColdPlate(*state);
    plateB.plantLoc.side->FlowLock = DataPlant::FlowLock::Locked;
    auto &inlet = state->dataLoopNodes->Node(plateB.inletNode);
    inlet.MassFlowRate = 1.0;
    inlet.Temp = 76.25; // (85 - 76.25) / 0.025 = 350 W per plate, half the combined load
    state->dataHVACGlobal->TimeStepSysSec = 300.0;
    plateB.simulate(*state, plateB.plantLoc, true, plantLoad, true);
    EXPECT_DOUBLE_EQ(3500.0, plateB.heatRemovedByFluid); // ten plates including the zone multiplier
    EXPECT_DOUBLE_EQ(3500.0 * 300.0, GetInstantMeterValue(*state, coolingDemandMeter, OutputProcessor::TimeStepType::System));
    EXPECT_DOUBLE_EQ(3500.0, InternalHeatGains::zoneSumAllInternalConvectionGains(*state, 2));
    InternalHeatGains::UpdateITELiquidCoolingReports(*state);

    // With zero flow for the remaining 600 s only the first substep contributes: 5 racks x 150 W x 300 s.
    inlet.MassFlowRate = 0.0;
    state->dataHVACGlobal->TimeStepSysSec = 600.0;
    plateB.simulate(*state, plateB.plantLoc, true, plantLoad, true);
    plateB.simulate(*state, plateB.plantLoc, false, plantLoad, true); // repeated HVAC iteration at the same flow
    EXPECT_DOUBLE_EQ(0.0, plateB.heatRemovedByFluid);
    EXPECT_DOUBLE_EQ(0.0, GetInstantMeterValue(*state, coolingDemandMeter, OutputProcessor::TimeStepType::System));
    EXPECT_DOUBLE_EQ(7000.0, InternalHeatGains::zoneSumAllInternalConvectionGains(*state, 2));
    InternalHeatGains::UpdateITELiquidCoolingReports(*state);
    EXPECT_DOUBLE_EQ(225000.0, rack.EnergyRpt[(int)LiquidITERptVars::LiquidHeatGain]);
    EXPECT_DOUBLE_EQ(250.0, rack.PowerRpt[(int)LiquidITERptVars::LiquidHeatGain]);
    EXPECT_DOUBLE_EQ(7250.0, rack.PowerRpt[(int)LiquidITERptVars::AirHeatGain]);
    EXPECT_DOUBLE_EQ(7250.0 * 900.0, rack.EnergyRpt[(int)LiquidITERptVars::AirHeatGain]);
    EXPECT_DOUBLE_EQ(250.0 / 7500.0, rack.LiquidHeatCaptureFraction);
    EXPECT_DOUBLE_EQ(1500.0, rack.directConvectiveGainRate); // the plates account for the rest at their own locations
    auto const &rackZone = state->dataHeatBal->ZoneRpt(rack.ZonePtr);
    auto const &rackSpace = state->dataHeatBal->spaceRpt(rack.spaceIndex);
    auto const &plateZone = state->dataHeatBal->ZoneRpt(2);
    auto const &plateSpace = state->dataHeatBal->spaceRpt(state->dataHeatBal->Zone(2).spaceIndexes[0]);
    constexpr int air = (int)LiquidITERptVars::AirHeatGain;
    // Each copy of Zone One receives 1500 W directly from the racks and 4500 W at A.
    EXPECT_DOUBLE_EQ(6000.0, rackZone.LiquidITEPowerRpt[air]);
    EXPECT_DOUBLE_EQ(6000.0 * 900.0, rackZone.LiquidITEEnergyRpt[air]);
    // The single copy of Zone Two receives the rack share of B's shortfall from both copies of Zone One.
    EXPECT_DOUBLE_EQ(2500.0, plateZone.LiquidITEPowerRpt[air]);
    EXPECT_DOUBLE_EQ(2500.0 * 900.0, plateZone.LiquidITEEnergyRpt[air]);

    // The overall reports include direct rack heat and the full plate shortfall, including supplemental heat.
    for (auto const *report : {&rackSpace, &rackZone}) {
        EXPECT_DOUBLE_EQ(6000.0, report->TotConvectiveGainRate);
        EXPECT_DOUBLE_EQ(6000.0 * 900.0, report->TotConvectiveGain);
        EXPECT_DOUBLE_EQ(6000.0, report->TotTotalHeatGainRate);
        EXPECT_DOUBLE_EQ(6000.0 * 900.0, report->TotTotalHeatGain);
    }
    constexpr Real64 plateEnergy = 3500.0 * 300.0 + 7000.0 * 600.0;
    for (auto const *report : {&plateSpace, &plateZone}) {
        EXPECT_DOUBLE_EQ(plateEnergy / 900.0, report->TotConvectiveGainRate);
        EXPECT_DOUBLE_EQ(plateEnergy, report->TotConvectiveGain);
        EXPECT_DOUBLE_EQ(plateEnergy / 900.0, report->TotTotalHeatGainRate);
        EXPECT_DOUBLE_EQ(plateEnergy, report->TotTotalHeatGain);
    }
    EXPECT_DOUBLE_EQ(2.0 * rack.EnergyRpt[air], 2.0 * rackZone.LiquidITEEnergyRpt[air] + plateZone.LiquidITEEnergyRpt[air]);
    EXPECT_EQ(rackZone.LiquidITEPowerRpt, rackSpace.LiquidITEPowerRpt);
    EXPECT_EQ(rackZone.LiquidITEEnergyRpt, rackSpace.LiquidITEEnergyRpt);
    EXPECT_EQ(plateZone.LiquidITEPowerRpt, plateSpace.LiquidITEPowerRpt);
    EXPECT_EQ(plateZone.LiquidITEEnergyRpt, plateSpace.LiquidITEEnergyRpt);
    EXPECT_DOUBLE_EQ(rack.LiquidHeatCaptureFraction, rackZone.LiquidITEHeatCaptureFraction);

    inlet.MassFlowRate = 1.0;
    inlet.Temp = designInletTemp;
    plateB.simulate(*state, plateB.plantLoc, true, plantLoad, true);
    EXPECT_DOUBLE_EQ(0.0, InternalHeatGains::zoneSumAllInternalConvectionGains(*state, 2)); // first iteration after cooling recovers

    InternalHeatGains::CalcZoneITEqLiquidCooled(*state);
    InternalHeatGains::ReportInternalHeatGains(*state);
    state->dataHVACGlobal->TimeStepSysSec = 900.0;
    InternalHeatGains::UpdateITELiquidCoolingReports(*state);
    EXPECT_DOUBLE_EQ(0.0, rack.EnergyRpt[(int)LiquidITERptVars::LiquidHeatGain]);
    EXPECT_DOUBLE_EQ(0.0, rack.LiquidHeatCaptureFraction);
    EXPECT_DOUBLE_EQ(0.0, plateZone.LiquidITEEnergyRpt[air]);
    EXPECT_DOUBLE_EQ(0.0, plateSpace.LiquidITEPowerRpt[air]);
    EXPECT_DOUBLE_EQ(0.0, plateZone.TotConvectiveGain);
    EXPECT_DOUBLE_EQ(0.0, plateSpace.TotTotalHeatGainRate);
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_PairedITEquipmentMissingColdPlate)
{
    // A cold plate named by the rack that does not exist is an input error of the rack. The cold plates are then not processed, so the
    // unpaired PLATEA (MaximumITELoad without a load schedule) does not add an error that would hide the cause.
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Zone,
          ZONE ONE,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          2,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Zone,
          ZONE TWO,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          1,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Schedule:Constant,
          AlwaysOn,              !- Name
          ,                      !- Schedule Type Limits Name
          1.0;                   !- Hourly Value

        Schedule:Constant,
          PlateB Load,           !- Name
          ,                      !- Schedule Type Limits Name
          400.0;                 !- Hourly Value

        ElectricEquipment:ITE:LiquidCooled,
          Rack,                        !- Name
          ZONE ONE,                    !- Zone or Space Name
          AlwaysOn,                    !- Availability Schedule Name
          AlwaysOn,                    !- Compute Load Schedule Name
          1500,                        !- Design Power Input
          5,                           !- Multiplier
          0.0,                         !- Design Fan Power Input Fraction
          ,                            !- IT Equipment Power Modifier Curve Name
          0.8,                         !- Liquid Heat Capture Fraction
          ,                            !- Liquid Heat Capture Fraction Schedule Name
          ,                            !- CPU End-Use Subcategory
          ,                            !- Fan End-Use Subcategory
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 1 Object Type
          Missing Plate,               !- Cooling Coil 1 Name
          0.75,                        !- Cooling Coil 1 Load Fraction
          ,                            !- Cooling Coil 1 Load Fraction Schedule Name
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 2 Object Type
          PlateB,                      !- Cooling Coil 2 Name
          0.25,                        !- Cooling Coil 2 Load Fraction
          ;                            !- Cooling Coil 2 Load Fraction Schedule Name

        Coil:Cooling:ITE:ColdPlate,
          PlateA,                !- Name
          ,                      !- Availability Schedule Name
          PlateA Inlet,          !- Inlet Node
          PlateA Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          ZONE ONE,              !- Zone or Space Name
          ConstantFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          MaximumITELoad;        !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          PlateB,                          !- Name
          ,                                !- Availability Schedule Name
          PlateB Inlet,                    !- Inlet Node
          PlateB Outlet,                   !- Outlet Node
          0.025,                           !- Nominal Thermal Resistance
          85,                              !- Maximum Case Temperature
          80,                              !- Target Case Operating Temperature
          ,                                !- Thermal Resistance Modifier Curve Name
          Standard,                        !- Thermal Resistance Method
          Autosize,                        !- Nominal Liquid Flow Rate
          Autosize,                        !- Maximum Liquid Flow Rate
          0,                               !- Auxiliary Electric Power
          ZONE TWO,                        !- Zone or Space Name
          ConstantFlow,                    !- Flow Mode
          General,                         !- End-Use Subcategory
          PlateB Load,                     !- IT Equipment Load Schedule Name
          1,                               !- Sizing Factor
          MaximumITELoad,                  !- Nominal Flow Rate Sizing Basis
          ITEMultiplierAndZoneMultiplier;  !- Follow IT Equipment Multipliers
    )IDF"));
    ASSERT_THROW(getPairedITEquipmentInput(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("ElectricEquipment:ITE:LiquidCooled = RACK", false));
    EXPECT_TRUE(compare_err_stream_substring("(coil 1) = MISSING PLATE, item not found.", false));
    EXPECT_TRUE(compare_err_stream_substring("Errors found in Getting Internal Gains Input", false));
    EXPECT_FALSE(compare_err_stream_substring("PLATEA", false, false));
    EXPECT_TRUE(state->dataLiquidCooledITE->coldPlates.empty());
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_PairedITEquipmentColdPlateUsedByTwoRacks)
{
    // A cold plate serves one rack: a second rack that references it is an input error of the second rack
    ASSERT_TRUE(process_idf(R"IDF(
        Zone,
          Server Room;                 !- Name

        Schedule:Constant,
          AlwaysOn,                    !- Name
          ,                            !- Schedule Type Limits Name
          1.0;                         !- Hourly Value

        ElectricEquipment:ITE:LiquidCooled,
          Rack One,                    !- Name
          Server Room,                 !- Zone or Space Name
          AlwaysOn,                    !- Availability Schedule Name
          AlwaysOn,                    !- Compute Load Schedule Name
          1000,                        !- Design Power Input
          1,                           !- Multiplier
          0,                           !- Design Fan Power Input Fraction
          ,                            !- IT Equipment Power Modifier Curve Name
          0.8,                         !- Liquid Heat Capture Fraction
          ,                            !- Liquid Heat Capture Fraction Schedule Name
          ,                            !- CPU End-Use Subcategory
          ,                            !- Fan End-Use Subcategory
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 1 Object Type
          PlateA,                      !- Cooling Coil 1 Name
          1.0;                         !- Cooling Coil 1 Load Fraction

        ElectricEquipment:ITE:LiquidCooled,
          Rack Two,                    !- Name
          Server Room,                 !- Zone or Space Name
          AlwaysOn,                    !- Availability Schedule Name
          AlwaysOn,                    !- Compute Load Schedule Name
          1000,                        !- Design Power Input
          1,                           !- Multiplier
          0,                           !- Design Fan Power Input Fraction
          ,                            !- IT Equipment Power Modifier Curve Name
          0.8,                         !- Liquid Heat Capture Fraction
          ,                            !- Liquid Heat Capture Fraction Schedule Name
          ,                            !- CPU End-Use Subcategory
          ,                            !- Fan End-Use Subcategory
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 1 Object Type
          PlateA,                      !- Cooling Coil 1 Name
          1.0;                         !- Cooling Coil 1 Load Fraction

        Coil:Cooling:ITE:ColdPlate,
          PlateA,                      !- Name
          ,                            !- Availability Schedule Name
          Plate Inlet,                 !- Inlet Node
          Plate Outlet,                !- Outlet Node
          0.025,                       !- Nominal Thermal Resistance
          85,                          !- Maximum Case Temperature
          80,                          !- Target Case Operating Temperature
          ,                            !- Thermal Resistance Modifier Curve Name
          Standard,                    !- Thermal Resistance Method
          0.001,                       !- Nominal Liquid Flow Rate
          0.001,                       !- Maximum Liquid Flow Rate
          0,                           !- Auxiliary Electric Power
          Server Room;                 !- Zone or Space Name
    )IDF"));
    ASSERT_THROW(getPairedITEquipmentInput(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("ElectricEquipment:ITE:LiquidCooled = RACK TWO", false));
    EXPECT_TRUE(compare_err_stream_substring("= PLATEA, field previously assigned to RACK ONE.", false));
    EXPECT_FALSE(compare_err_stream_substring("ElectricEquipment:ITE:LiquidCooled = RACK ONE", false, false));
    EXPECT_TRUE(state->dataLiquidCooledITE->coldPlates.empty());
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_RackPlateOnUnusedBranch)
{
    ASSERT_TRUE(process_idf(R"IDF(
        Zone,
          Server Room;                 !- Name

        Schedule:Constant,
          AlwaysOn,                    !- Name
          ,                            !- Schedule Type Limits Name
          1.0;                         !- Hourly Value

        ElectricEquipment:ITE:LiquidCooled,
          Rack,                        !- Name
          Server Room,                 !- Zone or Space Name
          AlwaysOn,                    !- Availability Schedule Name
          AlwaysOn,                    !- Compute Load Schedule Name
          1000,                        !- Design Power Input
          1,                           !- Multiplier
          0,                           !- Design Fan Power Input Fraction
          ,                            !- IT Equipment Power Modifier Curve Name
          0.8,                         !- Liquid Heat Capture Fraction
          ,                            !- Liquid Heat Capture Fraction Schedule Name
          ,                            !- CPU End-Use Subcategory
          ,                            !- Fan End-Use Subcategory
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 1 Object Type
          PlateA,                      !- Cooling Coil 1 Name
          1.0;                         !- Cooling Coil 1 Load Fraction

        Coil:Cooling:ITE:ColdPlate,
          PlateA,                      !- Name
          ,                            !- Availability Schedule Name
          Plate Inlet,                 !- Inlet Node
          Plate Outlet,                !- Outlet Node
          0.025,                       !- Nominal Thermal Resistance
          85,                          !- Maximum Case Temperature
          80,                          !- Target Case Operating Temperature
          ,                            !- Thermal Resistance Modifier Curve Name
          Standard,                    !- Thermal Resistance Method
          0.001,                       !- Nominal Liquid Flow Rate
          0.001,                       !- Maximum Liquid Flow Rate
          0,                           !- Auxiliary Electric Power
          Server Room;                 !- Zone or Space Name

        Branch,
          Unused Branch,               !- Name
          ,                            !- Pressure Drop Curve Name
          Coil:Cooling:ITE:ColdPlate,  !- Component 1 Object Type
          PlateA,                      !- Component 1 Name
          Plate Inlet,                 !- Component 1 Inlet Node Name
          Plate Outlet;                !- Component 1 Outlet Node Name
    )IDF"));
    getPairedITEquipmentInput(*state);
    ASSERT_THROW(PlantManager::GetPlantInput(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("ElectricEquipment:ITE:LiquidCooled=\"RACK\" references Coil:Cooling:ITE:ColdPlate=\"PLATEA\", "
                                             "which is missing from all plant and condenser loop branches."));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_RejectsSupplySideBranch)
{
    ASSERT_TRUE(process_idf(R"IDF(
        Zone,
          Server Room;                 !- Name

        Coil:Cooling:ITE:ColdPlate,
          Server Plate,                !- Name
          ,                            !- Availability Schedule Name
          Plate Inlet,                 !- Inlet Node
          Plate Outlet,                !- Outlet Node
          0.025,                       !- Nominal Thermal Resistance
          85,                          !- Maximum Case Temperature
          ,                            !- Target Case Operating Temperature
          ,                            !- Thermal Resistance Modifier Curve Name
          Standard,                    !- Thermal Resistance Method
          0.001,                       !- Nominal Liquid Flow Rate
          0.001,                       !- Maximum Liquid Flow Rate
          0,                           !- Auxiliary Electric Power
          Server Room;                 !- Zone or Space Name

        Pump:ConstantSpeed,
          Loop Pump,                   !- Name
          Pump Inlet,                  !- Inlet Node Name
          Pump Outlet,                 !- Outlet Node Name
          0.001;                       !- Design Flow Rate

        Branch,
          Pump Branch,                 !- Name
          ,                            !- Pressure Drop Curve Name
          Pump:ConstantSpeed,          !- Component 1 Object Type
          Loop Pump,                   !- Component 1 Name
          Pump Inlet,                  !- Component 1 Inlet Node Name
          Pump Outlet;                 !- Component 1 Outlet Node Name

        BranchList,
          Pump Branches,               !- Name
          Pump Branch;                 !- Branch 1 Name

        Branch,
          Plate Branch,                !- Name
          ,                            !- Pressure Drop Curve Name
          Coil:Cooling:ITE:ColdPlate,  !- Component 1 Object Type
          Server Plate,                !- Component 1 Name
          Plate Inlet,                 !- Component 1 Inlet Node Name
          Plate Outlet;                !- Component 1 Outlet Node Name

        BranchList,
          Plate Branches,              !- Name
          Plate Branch;                !- Branch 1 Name
    )IDF"));
    state->init_state(*state);
    bool errorsFound = false;
    HeatBalanceManager::GetZoneData(*state, errorsFound);
    ASSERT_FALSE(errorsFound);
    InternalHeatGains::GetInternalHeatGainsInput(*state);

    state->dataPlnt->TotNumLoops = 1;
    state->dataPlnt->PlantLoop.allocate(1);
    auto &loop = state->dataPlnt->PlantLoop(1);
    loop.Name = "SERVER LOOP";
    loop.TypeOfLoop = DataPlant::LoopType::Plant;
    loop.LoopSide(DataPlant::LoopSideLocation::Demand).BranchList = "PUMP BRANCHES";
    loop.LoopSide(DataPlant::LoopSideLocation::Supply).BranchList = "PLATE BRANCHES";
    EXPECT_THROW(PlantManager::GetPlantInput(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring(
        "Coil:Cooling:ITE:ColdPlate=\"SERVER PLATE\" is on supply-side Branch=\"PLATE BRANCH\" of loop=\"SERVER LOOP\"."));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_StandalonePlatesOnUnusedBranch)
{
    ASSERT_TRUE(process_idf(R"IDF(
        Zone,
          Server Room;                 !- Name

        Schedule:Constant,
          Server Load,                 !- Name
          ,                            !- Schedule Type Limits Name
          1000;                        !- Hourly Value

        Coil:Cooling:ITE:ColdPlate,
          Server Plate,                !- Name
          ,                            !- Availability Schedule Name
          Plate Inlet,                 !- Inlet Node
          Plate Outlet,                !- Outlet Node
          0.025,                       !- Nominal Thermal Resistance
          85,                          !- Maximum Case Temperature
          80,                          !- Target Case Operating Temperature
          ,                            !- Thermal Resistance Modifier Curve Name
          Standard,                    !- Thermal Resistance Method
          0.001,                       !- Nominal Liquid Flow Rate
          0.001,                       !- Maximum Liquid Flow Rate
          0,                           !- Auxiliary Electric Power
          Server Room,                 !- Zone or Space Name
          ConstantFlow,                !- Flow Mode
          ,                            !- End-Use Subcategory
          Server Load;                 !- IT Equipment Load Schedule Name

        Coil:Cooling:ITE:ColdPlate,
          Auxiliary Plate,             !- Name
          ,                            !- Availability Schedule Name
          Plate Outlet,                !- Inlet Node
          Auxiliary Plate Outlet,      !- Outlet Node
          0.025,                       !- Nominal Thermal Resistance
          85,                          !- Maximum Case Temperature
          80,                          !- Target Case Operating Temperature
          ,                            !- Thermal Resistance Modifier Curve Name
          Standard,                    !- Thermal Resistance Method
          0.001,                       !- Nominal Liquid Flow Rate
          0.001,                       !- Maximum Liquid Flow Rate
          30,                          !- Auxiliary Electric Power
          Server Room;                 !- Zone or Space Name

        Branch,
          Unused Branch,               !- Name
          ,                            !- Pressure Drop Curve Name
          Coil:Cooling:ITE:ColdPlate,  !- Component 1 Object Type
          Server Plate,                !- Component 1 Name
          Plate Inlet,                 !- Component 1 Inlet Node Name
          Plate Outlet,                !- Component 1 Outlet Node Name
          Coil:Cooling:ITE:ColdPlate,  !- Component 2 Object Type
          Auxiliary Plate,             !- Component 2 Name
          Plate Outlet,                !- Component 2 Inlet Node Name
          Auxiliary Plate Outlet;      !- Component 2 Outlet Node Name

        BranchList,
          Unused Branches,             !- Name
          Unused Branch;               !- Branch 1 Name
    )IDF"));
    state->init_state(*state);
    bool errorsFound = false;
    HeatBalanceManager::GetZoneData(*state, errorsFound);
    ASSERT_FALSE(errorsFound);
    InternalHeatGains::GetInternalHeatGainsInput(*state);

    ASSERT_THROW(PlantManager::GetPlantInput(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("Coil:Cooling:ITE:ColdPlate=\"SERVER PLATE\" has IT Equipment Load Schedule Name=\"SERVER LOAD\" "
                                             "but is missing from all plant and condenser loop branches.",
                                             false));
    EXPECT_TRUE(compare_err_stream_substring("Coil:Cooling:ITE:ColdPlate=\"AUXILIARY PLATE\" has Auxiliary Electric Power=30 W "
                                             "but is missing from all plant and condenser loop branches."));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_PairedITEquipmentNoColdPlateObjects)
{
    // The same error when the input has no Coil:Cooling:ITE:ColdPlate object at all
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Zone,
          ZONE ONE,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          1,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Schedule:Constant,
          AlwaysOn,              !- Name
          ,                      !- Schedule Type Limits Name
          1.0;                   !- Hourly Value

        ElectricEquipment:ITE:LiquidCooled,
          Rack,                        !- Name
          ZONE ONE,                    !- Zone or Space Name
          AlwaysOn,                    !- Availability Schedule Name
          AlwaysOn,                    !- Compute Load Schedule Name
          1500,                        !- Design Power Input
          1,                           !- Multiplier
          0.0,                         !- Design Fan Power Input Fraction
          ,                            !- IT Equipment Power Modifier Curve Name
          0.8,                         !- Liquid Heat Capture Fraction
          ,                            !- Liquid Heat Capture Fraction Schedule Name
          ,                            !- CPU End-Use Subcategory
          ,                            !- Fan End-Use Subcategory
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 1 Object Type
          PlateA,                      !- Cooling Coil 1 Name
          1.0,                         !- Cooling Coil 1 Load Fraction
          ;                            !- Cooling Coil 1 Load Fraction Schedule Name
    )IDF"));
    ASSERT_THROW(getPairedITEquipmentInput(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring("(coil 1) = PLATEA, item not found.", false));
    EXPECT_TRUE(compare_err_stream_substring("Errors found in Getting Internal Gains Input", false));
}

TEST_F(EnergyPlusFixture, CoilCoolingITEColdPlate_PairedITEquipmentNoneInMultipliedZone)
{
    // None is checked against the zone of the rack, which has a zone multiplier of 2, even though the zone of PLATEB has none
    ASSERT_TRUE(process_idf(R"IDF(
        FluidProperties:GlycolConcentration,
          PG25,                  !- Name
          PropyleneGlycol,       !- Glycol Type
          ,                      !- User Defined Glycol Name
          0.25;                  !- Glycol Concentration

        Zone,
          ZONE ONE,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          2,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Zone,
          ZONE TWO,              !- Name
          0,                     !- Direction of Relative North
          0,                     !- X Origin
          0,                     !- Y Origin
          0,                     !- Z Origin
          1,                     !- Type
          1,                     !- Multiplier
          autocalculate,         !- Ceiling Height
          autocalculate;         !- Volume

        Schedule:Constant,
          AlwaysOn,              !- Name
          ,                      !- Schedule Type Limits Name
          1.0;                   !- Hourly Value

        Schedule:Constant,
          PlateB Load,           !- Name
          ,                      !- Schedule Type Limits Name
          400.0;                 !- Hourly Value

        ElectricEquipment:ITE:LiquidCooled,
          Rack,                        !- Name
          ZONE ONE,                    !- Zone or Space Name
          AlwaysOn,                    !- Availability Schedule Name
          AlwaysOn,                    !- Compute Load Schedule Name
          1500,                        !- Design Power Input
          5,                           !- Multiplier
          0.0,                         !- Design Fan Power Input Fraction
          ,                            !- IT Equipment Power Modifier Curve Name
          0.8,                         !- Liquid Heat Capture Fraction
          ,                            !- Liquid Heat Capture Fraction Schedule Name
          ,                            !- CPU End-Use Subcategory
          ,                            !- Fan End-Use Subcategory
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 1 Object Type
          PlateA,                      !- Cooling Coil 1 Name
          0.75,                        !- Cooling Coil 1 Load Fraction
          ,                            !- Cooling Coil 1 Load Fraction Schedule Name
          Coil:Cooling:ITE:ColdPlate,  !- Cooling Coil 2 Object Type
          PlateB,                      !- Cooling Coil 2 Name
          0.25,                        !- Cooling Coil 2 Load Fraction
          ;                            !- Cooling Coil 2 Load Fraction Schedule Name

        Coil:Cooling:ITE:ColdPlate,
          PlateA,                !- Name
          ,                      !- Availability Schedule Name
          PlateA Inlet,          !- Inlet Node
          PlateA Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          ZONE ONE,              !- Zone or Space Name
          ConstantFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          ,                      !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          MaximumITELoad;        !- Nominal Flow Rate Sizing Basis

        Coil:Cooling:ITE:ColdPlate,
          PlateB,                !- Name
          ,                      !- Availability Schedule Name
          PlateB Inlet,          !- Inlet Node
          PlateB Outlet,         !- Outlet Node
          0.025,                 !- Nominal Thermal Resistance
          85,                    !- Maximum Case Temperature
          80,                    !- Target Case Operating Temperature
          ,                      !- Thermal Resistance Modifier Curve Name
          Standard,              !- Thermal Resistance Method
          Autosize,              !- Nominal Liquid Flow Rate
          Autosize,              !- Maximum Liquid Flow Rate
          0,                     !- Auxiliary Electric Power
          ZONE TWO,              !- Zone or Space Name
          ConstantFlow,          !- Flow Mode
          General,               !- End-Use Subcategory
          PlateB Load,           !- IT Equipment Load Schedule Name
          1,                     !- Sizing Factor
          MaximumITELoad,        !- Nominal Flow Rate Sizing Basis
          None;                  !- Follow IT Equipment Multipliers
    )IDF"));
    ASSERT_THROW(getPairedITEquipmentInput(*state), std::runtime_error);
    EXPECT_TRUE(compare_err_stream_substring(
        "Follow IT Equipment Multipliers = None is not allowed for object \"PLATEB\" because zone \"ZONE ONE\" has a zone multiplier of 2.", false));
}

} // namespace EnergyPlus
