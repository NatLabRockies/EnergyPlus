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

// EnergyPlus::Fans Unit Tests

#include <array>
#include <string>
#include <string_view>
#include <vector>

// Google Test Headers
#include <gtest/gtest.h>

// EnergyPlus Headers
#include "Fixtures/EnergyPlusFixture.hh"
#include <EnergyPlus/CurveManager.hh>
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataEnvironment.hh>
#include <EnergyPlus/DataHeatBalance.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/DataSizing.hh>
#include <EnergyPlus/EMSManager.hh>
#include <EnergyPlus/Fans.hh>
#include <EnergyPlus/FaultsManager.hh>
#include <EnergyPlus/HeatBalanceManager.hh>
#include <EnergyPlus/InternalHeatGains.hh>
#include <EnergyPlus/OutputProcessor.hh>
#include <EnergyPlus/Psychrometrics.hh>
#include <EnergyPlus/ScheduleManager.hh>

namespace EnergyPlus {

using namespace EnergyPlus::EMSManager;

TEST_F(EnergyPlusFixture, SystemFanObj_TestGetFunctions1)
{
    // this unit test checks some get functions
    // the idea is to set up a fan and run its sizing routine
    // the size is filled by the value in DataSizing::DataNonZoneNonAirloopValue
    // then check three getter functions
    std::string const idf_objects = delimited_string({

        "  Fan:SystemModel,",
        "    Test Fan ,                   !- Name",
        "    ,                            !- Availability Schedule Name",
        "    TestFanAirInletNode,         !- Air Inlet Node Name",
        "    TestFanOutletNode,           !- Air Outlet Node Name",
        "    1.0 ,                        !- Design Maximum Air Flow Rate",
        "    Discrete ,                   !- Speed Control Method",
        "    0.0,                         !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                       !- Design Pressure Rise",
        "    0.9 ,                        !- Motor Efficiency",
        "    1.0 ,                        !- Motor In Air Stream Fraction",
        "    AUTOSIZE,                    !- Design Electric Power Consumption",
        "    TotalEfficiencyAndPressure,  !- Design Power Sizing Method",
        "    ,                            !- Electric Power Per Unit Flow Rate",
        "    ,                            !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    0.50;                        !- Fan Total Efficiency",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    state->init_state(*state);

    Fans::GetFanInput(*state);
    state->dataSize->CurZoneEqNum = 0;
    state->dataSize->CurSysNum = 0;
    state->dataSize->CurOASysNum = 0;
    state->dataEnvrn->StdRhoAir = 1.2;

    auto *fanSystem = dynamic_cast<Fans::FanSystem *>(state->dataFans->fans(1));
    assert(fanSystem != nullptr);

    fanSystem->simulate(*state, false, _, _);          // triggers sizing call
    Real64 locFanSizeVdot = fanSystem->maxAirFlowRate; // get function
    EXPECT_NEAR(1.0000, locFanSizeVdot, 0.00000001);
    Real64 locDesignTempRise = fanSystem->getDesignTemperatureRise(*state);
    EXPECT_NEAR(locDesignTempRise, 0.166, 0.001);
    Real64 locDesignHeatGain = fanSystem->getDesignHeatGain(*state, locFanSizeVdot);
    EXPECT_NEAR(locDesignHeatGain, 200.0, 0.1);
    EXPECT_FALSE(fanSystem->speedControl == Fans::SpeedControl::Continuous);
}

// Verify night performance overrides and motor heat calculations for continuous and discrete fans.
TEST_F(EnergyPlusFixture, SystemFanObj_NightVentilationPerformance)
{
    std::string const idf_objects = delimited_string({

        "  Fan:SystemModel,",
        "    Test Fan,                    !- Name",
        "    ,                            !- Availability Schedule Name",
        "    TestFanAirInletNode,         !- Air Inlet Node Name",
        "    TestFanOutletNode,           !- Air Outlet Node Name",
        "    1.0,                         !- Design Maximum Air Flow Rate",
        "    Continuous,                  !- Speed Control Method",
        "    0.0,                         !- Electric Power Minimum Flow Rate Fraction",
        "    300.0,                       !- Design Pressure Rise",
        "    0.8,                         !- Motor Efficiency",
        "    1.0,                         !- Motor In Air Stream Fraction",
        "    AUTOSIZE,                    !- Design Electric Power Consumption",
        "    TotalEfficiencyAndPressure,  !- Design Power Sizing Method",
        "    ,                            !- Electric Power Per Unit Flow Rate",
        "    ,                            !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    ,                            !- Fan Total Efficiency",
        "    simple cubic,                !- Electric Power Function of Flow Fraction Curve Name",
        "    0.5,                         !- Night Ventilation Mode Fan Total Efficiency",
        "    100.0,                       !- Night Ventilation Mode Pressure Rise",
        "    0.6,                         !- Night Ventilation Mode Motor Efficiency",
        "    0.25;                        !- Night Ventilation Mode Motor In Air Stream Fraction",

        "  Curve:Cubic,",
        "    simple cubic,                !- Name",
        "    0.0,                         !- Coefficient1 Constant",
        "    0.0,                         !- Coefficient2 x",
        "    0.0,                         !- Coefficient3 x**2",
        "    1.0,                         !- Coefficient4 x**3",
        "    0.0,                         !- Minimum Value of x",
        "    1.0,                         !- Maximum Value of x",
        "    0.0,                         !- Minimum Curve Output",
        "    1.0;                         !- Maximum Curve Output",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    state->init_state(*state);
    state->dataEnvrn->StdRhoAir = 1.0;
    state->dataHVACGlobal->TurnFansOn = true;
    state->dataHVACGlobal->NightVentOn = false;

    Fans::GetFanInput(*state);
    state->dataSize->CurZoneEqNum = 0;
    state->dataSize->CurSysNum = 0;
    state->dataSize->CurOASysNum = 0;

    auto *fanSystem = dynamic_cast<Fans::FanSystem *>(state->dataFans->fans(1));
    ASSERT_NE(fanSystem, nullptr);

    auto &inletNode = state->dataLoopNodes->Node(fanSystem->inletNodeNum);
    auto &outletNode = state->dataLoopNodes->Node(fanSystem->outletNodeNum);
    inletNode.MassFlowRateMaxAvail = 1.0;
    outletNode.MassFlowRateMax = 1.0;
    outletNode.MassFlowRateMaxAvail = 1.0;
    EXPECT_DOUBLE_EQ(0.5, fanSystem->nightVentTotalEff);
    EXPECT_DOUBLE_EQ(100.0, fanSystem->nightVentPressureDelta);
    EXPECT_DOUBLE_EQ(0.6, fanSystem->nightVentMotorEff);
    EXPECT_DOUBLE_EQ(0.25, fanSystem->nightVentMotorInAirFrac);
    EXPECT_TRUE(fanSystem->nightVentMotorInAirFracSpecified);

    for (auto const speedControl : {Fans::SpeedControl::Continuous, Fans::SpeedControl::Discrete}) {
        fanSystem->speedControl = speedControl;
        state->dataHVACGlobal->NightVentOn = false;
        inletNode.MassFlowRate = 1.0;
        fanSystem->simulate(*state, false, _, _);

        EXPECT_DOUBLE_EQ(300.0 / 0.7, fanSystem->designElecPower);
        EXPECT_DOUBLE_EQ(1.0, fanSystem->outletAirMassFlowRate);
        EXPECT_DOUBLE_EQ(fanSystem->designElecPower, fanSystem->totalPower);
        EXPECT_DOUBLE_EQ(fanSystem->designElecPower, fanSystem->powerLossToAir);

        state->dataHVACGlobal->NightVentOn = true;
        inletNode.MassFlowRate = 0.75;
        fanSystem->simulate(*state, false, _, _);

        EXPECT_DOUBLE_EQ(0.75, fanSystem->outletAirMassFlowRate);
        EXPECT_DOUBLE_EQ(150.0, fanSystem->totalPower);
        EXPECT_DOUBLE_EQ(105.0, fanSystem->powerLossToAir);

        fanSystem->nightVentMotorInAirFrac = 0.0;
        fanSystem->simulate(*state, false, _, _);
        EXPECT_DOUBLE_EQ(150.0, fanSystem->totalPower);
        EXPECT_DOUBLE_EQ(90.0, fanSystem->powerLossToAir);
        fanSystem->nightVentMotorInAirFrac = 0.25;

        inletNode.MassFlowRate = 1.0;
        fanSystem->simulate(*state, false, _, _);
        EXPECT_DOUBLE_EQ(1.0, fanSystem->outletAirMassFlowRate);
        EXPECT_DOUBLE_EQ(200.0, fanSystem->totalPower);
    }

    fanSystem->numSpeeds = 2;
    fanSystem->flowFracAtSpeed = {0.5, 1.0};
    fanSystem->massFlowAtSpeed = {0.5, 1.0};
    fanSystem->totalEffAtSpeed = {0.9, 0.7};
    fanSystem->runtimeFracAtSpeed.resize(2, 0.0);
    for (Real64 const massFlowRate : {0.25, 0.75}) {
        inletNode.MassFlowRate = massFlowRate;
        fanSystem->simulate(*state, false, _, _);
        EXPECT_DOUBLE_EQ(massFlowRate, fanSystem->outletAirMassFlowRate);
        EXPECT_DOUBLE_EQ(massFlowRate * 100.0 / 0.5, fanSystem->totalPower);
        EXPECT_NEAR(0.7 * fanSystem->totalPower, fanSystem->powerLossToAir, 0.0001);
    }
}

// In night mode, a SystemModel fan without a night pressure override uses design pressure and scales power with actual flow.
TEST_F(EnergyPlusFixture, SystemFanObj_NightVentPressureFallsBackToDesignPressure)
{
    state->init_state(*state);
    state->dataHVACGlobal->NightVentOn = true;
    state->dataHVACGlobal->TurnFansOn = true;

    Fans::FanSystem fanSystem;
    fanSystem.availSched = Sched::GetScheduleAlwaysOff(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.2;
    fanSystem.inletAirMassFlowRate = 0.36;
    fanSystem.rhoAirStdInit = 1.2;
    fanSystem.deltaPress = 300.0;
    fanSystem.totalEff = 0.6;
    fanSystem.motorEff = 0.9;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;
    fanSystem.numSpeeds = 1;
    fanSystem.runtimeFracAtSpeed.resize(1, 0.0);

    for (auto const speedControl : {Fans::SpeedControl::Continuous, Fans::SpeedControl::Discrete}) {
        fanSystem.speedControl = speedControl;
        fanSystem.calcSimpleSystemFan(*state, _, _, _, _, _, _, _);
        EXPECT_DOUBLE_EQ(0.36, fanSystem.outletAirMassFlowRate);
        EXPECT_NEAR(150.0, fanSystem.totalPower, 0.0001);
        EXPECT_NEAR(150.0, fanSystem.powerLossToAir, 0.0001);
    }
}

// Verify PLF-corrected runtime is preserved when a discrete fan splits operation across adjacent speeds.
TEST_F(EnergyPlusFixture, SystemFanObj_DiscreteSpeedRuntimeIncludesPLFCorrection)
{
    state->init_state(*state);
    state->dataEnvrn->StdRhoAir = 1.0;
    state->dataHVACGlobal->TurnFansOn = true;
    state->dataHVACGlobal->TurnFansOff = false;
    state->dataHVACGlobal->OnOffFanPartLoadFraction = 0.8;

    // Use fixed efficiencies and airflow values so runtime allocation determines power directly.
    Fans::FanSystem fanSystem;
    fanSystem.speedControl = Fans::SpeedControl::Discrete;
    fanSystem.availSched = Sched::GetScheduleAlwaysOff(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.0;
    fanSystem.rhoAirStdInit = 1.0;
    fanSystem.motorEff = 1.0;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;
    fanSystem.numSpeeds = 2;
    // A 0.75 flow ratio is halfway between these speeds.
    fanSystem.flowFracAtSpeed = {0.5, 1.0};
    fanSystem.massFlowAtSpeed = {0.5, 1.0};
    fanSystem.totalEffAtSpeed = {1.0, 1.0};
    fanSystem.runtimeFracAtSpeed = {0.0, 0.0};

    // Supplying both modes selects the flow-ratio path; mode 2 remains inactive.
    fanSystem.calcSimpleSystemFan(*state, _, 100.0, 0.75, 0.4, 0.0, 0.0, _);

    // The 0.4 parent runtime is corrected to 0.5 by the 0.8 PLF, then split evenly.
    EXPECT_DOUBLE_EQ(0.25, fanSystem.runtimeFracAtSpeed[0]);
    EXPECT_DOUBLE_EQ(0.25, fanSystem.runtimeFracAtSpeed[1]);
    // PLF changes fan runtime and power, not the airflow requested by the parent.
    EXPECT_DOUBLE_EQ(0.3, fanSystem.outletAirMassFlowRate);
    EXPECT_DOUBLE_EQ(37.5, fanSystem.totalPower);
}

// Verify overall discrete runtime sums per-speed runtimes across operating modes, including PLF correction and off-state resets,
// and is capped at 1.0 when PLF-corrected operating modes would sum to more than one timestep.
TEST_F(EnergyPlusFixture, SystemFanObj_DiscreteRuntimeFraction)
{
    state->init_state(*state);
    state->dataHVACGlobal->OnOffFanPartLoadFraction = 0.8;

    Fans::FanSystem fanSystem;
    fanSystem.speedControl = Fans::SpeedControl::Discrete;
    fanSystem.availSched = Sched::GetScheduleAlwaysOn(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.0;
    fanSystem.rhoAirStdInit = 1.0;
    fanSystem.totalEff = 1.0;
    fanSystem.motorEff = 1.0;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;
    fanSystem.numSpeeds = 2;
    fanSystem.flowFracAtSpeed = {0.5, 1.0};
    fanSystem.massFlowAtSpeed = {0.5, 1.0};
    fanSystem.totalEffAtSpeed = {1.0, 1.0};
    fanSystem.runtimeFracAtSpeed = {0.0, 0.0};

    fanSystem.calcSimpleSystemFan(*state, _, 100.0, 0.75, 0.4, 0.0, 0.0, _);
    EXPECT_DOUBLE_EQ(0.25, fanSystem.runtimeFracAtSpeed[0]);
    EXPECT_DOUBLE_EQ(0.25, fanSystem.runtimeFracAtSpeed[1]);
    EXPECT_DOUBLE_EQ(0.5, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(fanSystem.runtimeFracAtSpeed[0] + fanSystem.runtimeFracAtSpeed[1], fanSystem.runtimeFrac);

    fanSystem.calcSimpleSystemFan(*state, _, 100.0, 0.25, 0.4, 1.0, 0.3, _);
    EXPECT_DOUBLE_EQ(0.2, fanSystem.runtimeFracAtSpeed[0]);
    EXPECT_DOUBLE_EQ(0.3, fanSystem.runtimeFracAtSpeed[1]);
    EXPECT_DOUBLE_EQ(0.5, fanSystem.runtimeFrac);

    // Two half-timestep modes fill the timestep even when the PLF increases both per-speed runtimes.
    state->dataHVACGlobal->OnOffFanPartLoadFraction = 0.8;
    fanSystem.calcSimpleSystemFan(*state, _, 100.0, 0.5, 0.5, 1.0, 0.5, 100.0);
    EXPECT_DOUBLE_EQ(0.625, fanSystem.runtimeFracAtSpeed[0]);
    EXPECT_DOUBLE_EQ(0.625, fanSystem.runtimeFracAtSpeed[1]);
    EXPECT_DOUBLE_EQ(1.0, fanSystem.runtimeFrac);

    fanSystem.calcSimpleSystemFan(*state, 0.75, 100.0, _, _, _, _, _);
    EXPECT_DOUBLE_EQ(1.0, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(fanSystem.runtimeFracAtSpeed[0] + fanSystem.runtimeFracAtSpeed[1], fanSystem.runtimeFrac);

    fanSystem.calcSimpleSystemFan(*state, 0.25, 100.0, _, _, _, _, _);
    EXPECT_DOUBLE_EQ(0.5, fanSystem.runtimeFrac);

    state->dataHVACGlobal->TurnFansOff = true;
    fanSystem.calcSimpleSystemFan(*state, 0.75, 100.0, _, _, _, _, _);
    EXPECT_DOUBLE_EQ(0.0, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(0.0, fanSystem.runtimeFracAtSpeed[0]);
    EXPECT_DOUBLE_EQ(0.0, fanSystem.runtimeFracAtSpeed[1]);

    state->dataHVACGlobal->TurnFansOff = false;
    fanSystem.numSpeeds = 1;
    fanSystem.runtimeFracAtSpeed.resize(1);
    fanSystem.totalEff = 1.0;
    fanSystem.calcSimpleSystemFan(*state, 0.4, 100.0, _, _, _, _, _);
    EXPECT_DOUBLE_EQ(0.4, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(fanSystem.runtimeFracAtSpeed[0], fanSystem.runtimeFrac);

    fanSystem.numSpeeds = 2;
    fanSystem.runtimeFracAtSpeed.resize(2);
    state->dataHVACGlobal->OnOffFanPartLoadFraction = 0.8;
    // Synthetic direct-call case: the two corrected mode runtimes sum to 1.25, a combination not expected
    // from parent control. The per-speed outputs keep their corrected values; the overall runtime is limited to 1.0.
    fanSystem.calcSimpleSystemFan(*state, _, 100.0, 0.5, 0.5, 1.0, 0.5, 100.0);
    EXPECT_DOUBLE_EQ(0.625, fanSystem.runtimeFracAtSpeed[0]);
    EXPECT_DOUBLE_EQ(0.625, fanSystem.runtimeFracAtSpeed[1]);
    EXPECT_GT(fanSystem.runtimeFracAtSpeed[0] + fanSystem.runtimeFracAtSpeed[1], 1.0);
    EXPECT_DOUBLE_EQ(1.0, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(93.75, fanSystem.totalPower);
    EXPECT_DOUBLE_EQ(0.75, fanSystem.outletAirMassFlowRate);
}

// Verify continuous runtime follows parent on-time rather than airflow: parent-supplied mode runtimes are summed, an average-flow
// call reports 1.0 unless the parent passes its on-time, EMS airflow overrides and night ventilation are counted once, and the
// runtime is zero when the fan is off.
TEST_F(EnergyPlusFixture, SystemFanObj_ContinuousRuntimeFraction)
{
    state->init_state(*state);

    Fans::FanSystem fanSystem;
    fanSystem.speedControl = Fans::SpeedControl::Continuous;
    fanSystem.availSched = Sched::GetScheduleAlwaysOn(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.0;
    fanSystem.rhoAirStdInit = 1.0;
    fanSystem.deltaPress = 100.0;
    fanSystem.totalEff = 1.0;
    fanSystem.motorEff = 1.0;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;

    auto *powerCurve = Curve::AddCurve(*state, "Runtime Fraction Power Curve");
    powerCurve->curveType = Curve::CurveType::Cubic;
    powerCurve->coeff[3] = 1.0;
    powerCurve->inputLimits[0].min = 0.0;
    powerCurve->inputLimits[0].max = 1.0;
    fanSystem.powerModFuncFlowFracCurveNum = powerCurve->Num;

    fanSystem.calcSimpleSystemFan(*state, 0.25, _, _, _, _, _, _);
    EXPECT_DOUBLE_EQ(1.0, fanSystem.runtimeFrac);

    fanSystem.calcSimpleSystemFan(*state, 0.25, _, _, 0.4, _, _, _);
    EXPECT_DOUBLE_EQ(0.4, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(1.5625, fanSystem.totalPower);

    // Mode 2 has a parent runtime but no airflow, so it does not contribute to the reported runtime.
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.4, 0.0, 0.6, _);
    EXPECT_DOUBLE_EQ(0.4, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(5.0, fanSystem.totalPower);

    fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.25, 1.0, 0.5, _);
    EXPECT_DOUBLE_EQ(0.75, fanSystem.runtimeFrac);

    fanSystem.calcSimpleSystemFan(*state, _, _, 0.0, 0.25, 0.5, 0.5, _);
    EXPECT_DOUBLE_EQ(0.5, fanSystem.runtimeFrac);

    fanSystem.calcSimpleSystemFan(*state, _, _, 0.0, 0.0, 1.0, 0.85, _);
    EXPECT_DOUBLE_EQ(0.85, fanSystem.runtimeFrac);

    fanSystem.calcSimpleSystemFan(*state, 0.0, _, _, _, _, _, _);
    EXPECT_DOUBLE_EQ(0.0, fanSystem.runtimeFrac);

    fanSystem.EMSMaxMassFlowOverrideOn = true;
    fanSystem.EMSAirMassFlowValue = 0.25;
    fanSystem.calcSimpleSystemFan(*state, 0.0, _, _, 0.0, _, _, _);
    EXPECT_DOUBLE_EQ(1.0, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(0.25, fanSystem.outletAirMassFlowRate);
    EXPECT_DOUBLE_EQ(1.5625, fanSystem.totalPower);
    fanSystem.calcSimpleSystemFan(*state, 0.0, _, _, 0.4, _, _, _);
    EXPECT_DOUBLE_EQ(0.4, fanSystem.runtimeFrac);
    fanSystem.EMSAirMassFlowValue = 0.0;
    fanSystem.calcSimpleSystemFan(*state, 1.0, _, _, 0.4, _, _, _);
    EXPECT_DOUBLE_EQ(0.0, fanSystem.runtimeFrac);
    fanSystem.EMSMaxMassFlowOverrideOn = false;

    state->dataHVACGlobal->NightVentOn = true;
    fanSystem.inletAirMassFlowRate = 0.25;
    fanSystem.calcSimpleSystemFan(*state, _, _, _, _, _, _, _);
    EXPECT_DOUBLE_EQ(1.0, fanSystem.runtimeFrac);

    fanSystem.EMSMaxMassFlowOverrideOn = true;
    fanSystem.EMSAirMassFlowValue = 0.25;
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.5, 1.0, 0.5, _);
    EXPECT_DOUBLE_EQ(1.0, fanSystem.runtimeFrac);
    fanSystem.EMSMaxMassFlowOverrideOn = false;

    fanSystem.isSecondaryDriver = true;
    state->dataHVACGlobal->TurnFansOff = true;
    fanSystem.calcSimpleSystemFan(*state, _, _, _, _, _, _, _);
    EXPECT_DOUBLE_EQ(0.0, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(0.25, fanSystem.outletAirMassFlowRate);
}

// Verify a continuously speed-controlled fan can cycle: PLF adjusts runtime and power, but not requested airflow or curve input.
TEST_F(EnergyPlusFixture, SystemFanObj_ContinuousCyclingRuntimeIncludesPLFCorrection)
{
    state->init_state(*state);

    Fans::FanSystem fanSystem;
    fanSystem.speedControl = Fans::SpeedControl::Continuous;
    fanSystem.availSched = Sched::GetScheduleAlwaysOn(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.0;
    fanSystem.rhoAirStdInit = 1.0;
    fanSystem.deltaPress = 100.0;
    fanSystem.totalEff = 1.0;
    fanSystem.motorEff = 1.0;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;

    auto *powerCurve = Curve::AddCurve(*state, "PLF Continuous Fan Power Fraction");
    powerCurve->curveType = Curve::CurveType::Cubic;
    powerCurve->coeff[3] = 1.0;
    powerCurve->inputLimits[0].min = 0.0;
    powerCurve->inputLimits[0].max = 1.0;
    fanSystem.powerModFuncFlowFracCurveNum = powerCurve->Num;

    for (Real64 plf : {0.8, 0.5, 0.0, -0.1, 1.0, 1.2}) {
        SCOPED_TRACE(plf);
        state->dataHVACGlobal->OnOffFanPartLoadFraction = plf;
        // Model cycling with 0.4 active runtime and a zero-airflow off mode for the remaining 0.6.
        fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.4, 0.0, 0.6, _);
        Real64 expectedRuntime = 0.4;
        if (plf > 0.0 && plf < 1.0) {
            expectedRuntime /= max(0.7, plf);
        }
        EXPECT_NEAR(expectedRuntime, fanSystem.runtimeFrac, 1e-12);
        EXPECT_NEAR(12.5 * expectedRuntime, fanSystem.totalPower, 1e-12);
        EXPECT_DOUBLE_EQ(0.2, fanSystem.outletAirMassFlowRate);
        EXPECT_DOUBLE_EQ(1.0, state->dataHVACGlobal->OnOffFanPartLoadFraction);
    }

    state->dataHVACGlobal->OnOffFanPartLoadFraction = 0.8;
    // PLF raises both active-mode runtimes from 0.2 to 0.25; their aggregate remains 0.5.
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.2, 1.0, 0.2, 200.0);
    EXPECT_DOUBLE_EQ(0.5, fanSystem.runtimeFrac);
    EXPECT_NEAR(0.75 * 0.75 * 0.75 * (0.25 * 100.0 + 0.25 * 200.0), fanSystem.totalPower, 1e-12);
    EXPECT_NEAR(0.3, fanSystem.outletAirMassFlowRate, 1e-12);
    EXPECT_LE(fanSystem.runtimeFrac, 1.0);

    state->dataHVACGlobal->OnOffFanPartLoadFraction = 0.8;
    // Both modes move air for the whole timestep (constant-fan operation), so the fan does not cycle and a
    // leftover coil PLF must not raise runtime or power above one timestep's worth.
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.5, 1.0, 0.5, 200.0);
    EXPECT_DOUBLE_EQ(1.0, fanSystem.runtimeFrac);
    EXPECT_NEAR(0.75 * 0.75 * 0.75 * (0.5 * 100.0 + 0.5 * 200.0), fanSystem.totalPower, 1e-12);
    EXPECT_DOUBLE_EQ(0.75, fanSystem.outletAirMassFlowRate);

    state->dataHVACGlobal->OnOffFanPartLoadFraction = 0.8;
    // Synthetic direct-call case: a 0.9 runtime divided by PLF 0.8 would exceed 1.0; the zero-flow
    // mode is excluded. Parent control is not expected to supply this combination.
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.9, 0.0, 0.1, _);
    EXPECT_DOUBLE_EQ(1.0, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(12.5, fanSystem.totalPower);
    EXPECT_DOUBLE_EQ(0.45, fanSystem.outletAirMassFlowRate);

    state->dataHVACGlobal->OnOffFanPartLoadFraction = 0.8;
    fanSystem.calcSimpleSystemFan(*state, 0.5, _, _, _, _, _, _);
    EXPECT_DOUBLE_EQ(1.0, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(12.5, fanSystem.totalPower);

    state->dataHVACGlobal->OnOffFanPartLoadFraction = 0.8;
    state->dataHVACGlobal->TurnFansOff = true;
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.4, 0.0, 0.0, _);
    EXPECT_DOUBLE_EQ(0.0, fanSystem.runtimeFrac);
    EXPECT_DOUBLE_EQ(0.0, fanSystem.totalPower);
    EXPECT_DOUBLE_EQ(1.0, state->dataHVACGlobal->OnOffFanPartLoadFraction);
}

// Verify all SystemModel fans expose overall runtime, with per-speed outputs limited to multispeed discrete fans.
TEST_F(EnergyPlusFixture, SystemFanObj_RuntimeFractionOutputRegistration)
{
    std::string const idf_objects = delimited_string({
        "  Fan:SystemModel,",
        "    Single Speed Fan,            !- Name",
        "    ,                            !- Availability Schedule Name",
        "    Single Inlet,                !- Air Inlet Node Name",
        "    Single Outlet,               !- Air Outlet Node Name",
        "    1.0,                         !- Design Maximum Air Flow Rate",
        "    Discrete,                    !- Speed Control Method",
        "    0.0,                         !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                       !- Design Pressure Rise",
        "    0.9,                         !- Motor Efficiency",
        "    1.0,                         !- Motor In Air Stream Fraction",
        "    100.0;                       !- Design Electric Power Consumption",
        "",
        "  Fan:SystemModel,",
        "    Multi Speed Fan,             !- Name",
        "    ,                            !- Availability Schedule Name",
        "    Multi Inlet,                 !- Air Inlet Node Name",
        "    Multi Outlet,                !- Air Outlet Node Name",
        "    1.0,                         !- Design Maximum Air Flow Rate",
        "    Discrete,                    !- Speed Control Method",
        "    0.0,                         !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                       !- Design Pressure Rise",
        "    0.9,                         !- Motor Efficiency",
        "    1.0,                         !- Motor In Air Stream Fraction",
        "    100.0,                       !- Design Electric Power Consumption",
        "    TotalEfficiencyAndPressure,  !- Design Power Sizing Method",
        "    ,                            !- Electric Power Per Unit Flow Rate",
        "    ,                            !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    0.5,                         !- Fan Total Efficiency",
        "    ,                            !- Electric Power Function of Flow Fraction Curve Name",
        "    ,                            !- Night Ventilation Mode Fan Total Efficiency",
        "    ,                            !- Night Ventilation Mode Pressure Rise",
        "    ,                            !- Night Ventilation Mode Motor Efficiency",
        "    ,                            !- Night Ventilation Mode Motor In Air Stream Fraction",
        "    ,                            !- Motor Loss Zone Name",
        "    ,                            !- Motor Loss Radiative Fraction",
        "    Fan Energy,                  !- End-Use Subcategory",
        "    2,                           !- Number of Speeds",
        "    0.5,                         !- Speed 1 Flow Fraction",
        "    0.125,                       !- Speed 1 Electric Power Fraction",
        "    1.0,                         !- Speed 2 Flow Fraction",
        "    1.0;                         !- Speed 2 Electric Power Fraction",
        "",
        "  Fan:SystemModel,",
        "    Continuous Fan,              !- Name",
        "    ,                            !- Availability Schedule Name",
        "    Continuous Inlet,            !- Air Inlet Node Name",
        "    Continuous Outlet,           !- Air Outlet Node Name",
        "    1.0,                         !- Design Maximum Air Flow Rate",
        "    Continuous,                  !- Speed Control Method",
        "    0.0,                         !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                       !- Design Pressure Rise",
        "    0.9,                         !- Motor Efficiency",
        "    1.0,                         !- Motor In Air Stream Fraction",
        "    100.0,                       !- Design Electric Power Consumption",
        "    TotalEfficiencyAndPressure,  !- Design Power Sizing Method",
        "    ,                            !- Electric Power Per Unit Flow Rate",
        "    ,                            !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    0.5,                         !- Fan Total Efficiency",
        "    Runtime Power Curve;         !- Electric Power Function of Flow Fraction Curve Name",
        "",
        "  Curve:Cubic,",
        "    Runtime Power Curve,         !- Name",
        "    0.0,                         !- Coefficient1 Constant",
        "    0.0,                         !- Coefficient2 x",
        "    0.0,                         !- Coefficient3 x**2",
        "    1.0,                         !- Coefficient4 x**3",
        "    0.0,                         !- Minimum Value of x",
        "    1.0;                         !- Maximum Value of x",
        "",
        "  Output:Variable,",
        "    *,                           !- Key Value",
        "    Fan Runtime Fraction,        !- Variable Name",
        "    Detailed;                    !- Reporting Frequency",
        "",
        "  Output:Variable,",
        "    *,                           !- Key Value",
        "    Fan Runtime Fraction Speed 1, !- Variable Name",
        "    Detailed;                    !- Reporting Frequency",
        "",
        "  Output:Variable,",
        "    *,                           !- Key Value",
        "    Fan Runtime Fraction Speed 2, !- Variable Name",
        "    Detailed;                    !- Reporting Frequency",
    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);
    Fans::GetFanInput(*state);

    ASSERT_EQ(3u, state->dataFans->fans.size());
    for (auto *fan : state->dataFans->fans) {
        auto *fanSystem = dynamic_cast<Fans::FanSystem *>(fan);
        ASSERT_NE(nullptr, fanSystem);
        int overallOutputCount = 0;
        int speedOutputCount = 0;
        for (auto *output : state->dataOutputProcessor->outVars) {
            if (output->keyUC != fanSystem->Name) {
                continue;
            }
            if (output->nameUC == "FAN RUNTIME FRACTION") {
                ++overallOutputCount;
                auto *realOutput = dynamic_cast<OutputProcessor::OutVarReal *>(output);
                ASSERT_NE(nullptr, realOutput);
                EXPECT_EQ(&fanSystem->runtimeFrac, realOutput->Which);
            } else if (output->nameUC == "FAN RUNTIME FRACTION SPEED 1" || output->nameUC == "FAN RUNTIME FRACTION SPEED 2") {
                ++speedOutputCount;
            }
        }
        EXPECT_EQ(1, overallOutputCount);
        EXPECT_EQ(fanSystem->speedControl == Fans::SpeedControl::Discrete && fanSystem->numSpeeds > 1 ? 2 : 0, speedOutputCount);
    }
}

// Verify fouled-filter operation preserves night pressure while validating its curve against rated pressure.
TEST_F(EnergyPlusFixture, SystemFanObj_NightVentFouledFilterUsesNightPressure)
{
    state->init_state(*state);
    state->dataHVACGlobal->NightVentOn = true;
    state->dataHVACGlobal->TurnFansOn = true;
    state->dataGlobal->DoWeathSim = true;

    Fans::FanSystem fanSystem;
    fanSystem.speedControl = Fans::SpeedControl::Continuous;
    fanSystem.availSched = Sched::GetScheduleAlwaysOff(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.0;
    fanSystem.inletAirMassFlowRate = 1.0;
    fanSystem.rhoAirStdInit = 1.0;
    fanSystem.deltaPress = 300.0;
    fanSystem.nightVentPressureDelta = 100.0;
    fanSystem.totalEff = 0.5;
    fanSystem.motorEff = 1.0;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;
    fanSystem.faultyFilterFlag = true;
    fanSystem.faultyFilterIndex = 1;

    auto *fanCurve = Curve::AddCurve(*state, "Night Pressure Fan Curve");
    fanCurve->curveType = Curve::CurveType::Quadratic;
    fanCurve->coeff[0] = 800.0;
    fanCurve->coeff[1] = -500.0;
    fanCurve->inputLimits[0].min = 0.0;
    fanCurve->inputLimits[0].max = 1.0;

    Sched::ScheduleConstant faultAvailableSchedule;
    faultAvailableSchedule.currentVal = 1.0;
    Sched::ScheduleConstant pressureFractionSchedule;
    pressureFractionSchedule.currentVal = 1.1;
    state->dataFaultsMgr->NumFaultyAirFilter = 1;
    state->dataFaultsMgr->FaultsFouledAirFilters.allocate(1);
    auto &fault = state->dataFaultsMgr->FaultsFouledAirFilters(1);
    fault.availSched = &faultAvailableSchedule;
    fault.pressFracSched = &pressureFractionSchedule;
    fault.fanCurveNum = fanCurve->Num;

    fanSystem.calcSimpleSystemFan(*state, _, _, _, _, _, _, _);

    EXPECT_NEAR(0.94, fanSystem.outletAirMassFlowRate, 0.01);
    EXPECT_NEAR(206.8, fanSystem.totalPower, 0.01);
    EXPECT_NEAR(206.8, fanSystem.powerLossToAir, 0.01);
}

// Verify continuous SystemModel night power follows actual flow below the normal low-flow heat-safeguard threshold.
TEST_F(EnergyPlusFixture, SystemFanObj_NightVentPowerScalesWithLowFlow)
{
    state->init_state(*state);
    state->dataHVACGlobal->NightVentOn = true;
    state->dataHVACGlobal->TurnFansOn = true;

    Fans::FanSystem fanSystem;
    fanSystem.speedControl = Fans::SpeedControl::Continuous;
    fanSystem.availSched = Sched::GetScheduleAlwaysOff(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.2;
    fanSystem.inletAirMassFlowRate = 0.012;
    fanSystem.rhoAirStdInit = 1.2;
    fanSystem.deltaPress = 20000.0;
    fanSystem.totalEff = 0.6;
    fanSystem.motorEff = 0.9;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;

    auto *powerCurve = Curve::AddCurve(*state, "Night Vent Cubic Power Curve");
    powerCurve->curveType = Curve::CurveType::Cubic;
    powerCurve->coeff[3] = 1.0;
    powerCurve->inputLimits[0].min = 0.0;
    powerCurve->inputLimits[0].max = 1.0;
    fanSystem.powerModFuncFlowFracCurveNum = powerCurve->Num;

    for (Real64 const minPowerFlowFrac : {0.0, 0.2}) {
        fanSystem.minPowerFlowFrac = minPowerFlowFrac;
        fanSystem.calcSimpleSystemFan(*state, _, _, _, _, _, _, _);
        EXPECT_DOUBLE_EQ(0.012, fanSystem.outletAirMassFlowRate);
        EXPECT_NEAR(333.333333, fanSystem.totalPower, 0.001);
    }
}

// Verify a continuous SystemModel fan evaluates its power curve at average flow across operating modes.
TEST_F(EnergyPlusFixture, SystemFanObj_ContinuousPowerCurveUsesAverageFlow)
{
    state->init_state(*state);
    state->dataEnvrn->StdRhoAir = 1.2;
    state->dataHVACGlobal->TurnFansOn = true;
    state->dataHVACGlobal->TurnFansOff = false;

    auto *powerCurve = Curve::AddCurve(*state, "Cubic Continuous Fan Power Fraction");
    powerCurve->curveType = Curve::CurveType::Cubic;
    powerCurve->coeff[3] = 1.0;
    powerCurve->inputLimits[0].min = 0.0;
    powerCurve->inputLimits[0].max = 1.0;

    Fans::FanSystem fanSystem;
    fanSystem.speedControl = Fans::SpeedControl::Continuous;
    fanSystem.availSched = Sched::GetScheduleAlwaysOff(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.2;
    fanSystem.inletAirMassFlowRate = 0.9;
    fanSystem.rhoAirStdInit = 1.2;
    fanSystem.deltaPress = 100.0;
    fanSystem.totalEff = 1.0;
    fanSystem.motorEff = 1.0;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;
    fanSystem.powerModFuncFlowFracCurveNum = powerCurve->Num;

    // Half runtime at 0.5 flow and half at 1.0 flow gives 0.75 average flow.
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.5, 1.0, 0.5, _);

    Real64 expectedPower = pow(0.75, 3) * fanSystem.maxAirMassFlowRate * fanSystem.deltaPress / (fanSystem.totalEff * fanSystem.rhoAirStdInit);
    EXPECT_NEAR(expectedPower, fanSystem.totalPower, 0.01);
    EXPECT_NEAR(0.75 * fanSystem.maxAirMassFlowRate, fanSystem.outletAirMassFlowRate, 1e-12);

    // The 1.5 flow ratio is limited to 1.0 before averaging with the 0.5 flow ratio.
    fanSystem.calcSimpleSystemFan(*state, _, _, 1.5, 0.5, 0.5, 0.5, _);
    EXPECT_NEAR(expectedPower, fanSystem.totalPower, 0.01);
    EXPECT_NEAR(0.75 * fanSystem.maxAirMassFlowRate, fanSystem.outletAirMassFlowRate, 1e-12);
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.5, 1.5, 0.5, _);
    EXPECT_NEAR(expectedPower, fanSystem.totalPower, 0.01);
    EXPECT_NEAR(0.75 * fanSystem.maxAirMassFlowRate, fanSystem.outletAirMassFlowRate, 1e-12);

    state->dataHVACGlobal->OnOffFanPartLoadFraction = 0.8;
    // Both modes move air for the whole timestep, so the fan does not cycle and PLF does not apply.
    fanSystem.calcSimpleSystemFan(*state, _, _, 1.5, 0.5, 0.5, 0.5, _);
    EXPECT_DOUBLE_EQ(1.0, fanSystem.runtimeFrac);
    EXPECT_NEAR(expectedPower, fanSystem.totalPower, 0.01);
    EXPECT_NEAR(0.75 * fanSystem.maxAirMassFlowRate, fanSystem.outletAirMassFlowRate, 1e-12);

    fanSystem.calcSimpleSystemFan(*state, _, _, 1.0, 0.5, 0.0, 0.5, _);
    Real64 expectedZeroFlowModePower = 0.5 * fanSystem.maxAirMassFlowRate * fanSystem.deltaPress / (fanSystem.totalEff * fanSystem.rhoAirStdInit);
    EXPECT_NEAR(expectedZeroFlowModePower, fanSystem.totalPower, 0.01);
}

// Verify the continuous low-flow temperature safeguard linearizes fan power and limits temperature rise.
TEST_F(EnergyPlusFixture, SystemFanObj_ContinuousLowFlowTemperatureSafeguard)
{
    state->init_state(*state);
    state->dataEnvrn->StdRhoAir = 1.2;
    state->dataHVACGlobal->TurnFansOn = true;
    state->dataHVACGlobal->TurnFansOff = false;

    auto *powerCurve = Curve::AddCurve(*state, "Constant Continuous Fan Power Fraction");
    powerCurve->curveType = Curve::CurveType::Cubic;
    powerCurve->coeff[0] = 1.0;
    powerCurve->inputLimits[0].min = 0.0;
    powerCurve->inputLimits[0].max = 1.0;

    Fans::FanSystem fanSystem;
    fanSystem.speedControl = Fans::SpeedControl::Continuous;
    fanSystem.availSched = Sched::GetScheduleAlwaysOff(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.2;
    fanSystem.rhoAirStdInit = 1.2;
    fanSystem.deltaPress = 1000.0;
    fanSystem.totalEff = 1.0;
    fanSystem.motorEff = 1.0;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.minPowerFlowFrac = 0.2;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;
    fanSystem.powerModFuncFlowFracCurveNum = powerCurve->Num;

    // Two low-flow modes have a 1% average flow and 50% total runtime.
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.005, 0.25, 0.015, 0.25, _);

    Real64 expectedPower = 0.5 * 0.01 * fanSystem.maxAirMassFlowRate * fanSystem.deltaPress / (fanSystem.totalEff * fanSystem.rhoAirStdInit * 0.1);
    EXPECT_NEAR(expectedPower, fanSystem.totalPower, 0.01);
    EXPECT_LT(fanSystem.outletAirTemp - fanSystem.inletAirTemp, 20.0);

    Real64 splitModePower = fanSystem.totalPower;
    Real64 splitModeTemperatureRise = fanSystem.outletAirTemp - fanSystem.inletAirTemp;
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.0075, 0.25, 0.0125, 0.25, _);
    EXPECT_NEAR(splitModePower, fanSystem.totalPower, 0.01);
    EXPECT_NEAR(splitModeTemperatureRise, fanSystem.outletAirTemp - fanSystem.inletAirTemp, 0.01);
}

// Verify the low-flow temperature safeguard retains PLF-corrected cycling runtimes when weighting power across operating modes.
TEST_F(EnergyPlusFixture, SystemFanObj_ContinuousLowFlowSafeguardIncludesPLFCorrection)
{
    state->init_state(*state);
    state->dataHVACGlobal->OnOffFanPartLoadFraction = 0.8;

    auto *powerCurve = Curve::AddCurve(*state, "PLF Low Flow Fan Power Fraction");
    powerCurve->curveType = Curve::CurveType::Cubic;
    powerCurve->coeff[0] = 1.0;
    powerCurve->inputLimits[0].min = 0.0;
    powerCurve->inputLimits[0].max = 1.0;

    Fans::FanSystem fanSystem;
    fanSystem.speedControl = Fans::SpeedControl::Continuous;
    fanSystem.availSched = Sched::GetScheduleAlwaysOn(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.0;
    fanSystem.rhoAirStdInit = 1.0;
    fanSystem.deltaPress = 1000.0;
    fanSystem.totalEff = 1.0;
    fanSystem.motorEff = 1.0;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.minPowerFlowFrac = 0.2;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;
    fanSystem.powerModFuncFlowFracCurveNum = powerCurve->Num;

    // Two active low-flow modes are corrected to 0.25 runtime each; their aggregate remains below one.
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.005, 0.2, 0.015, 0.2, 2000.0);

    EXPECT_DOUBLE_EQ(0.5, fanSystem.runtimeFrac);
    EXPECT_LE(fanSystem.runtimeFrac, 1.0);
    EXPECT_NEAR(0.01 * (0.25 * 1000.0 + 0.25 * 2000.0) / 0.1, fanSystem.totalPower, 1e-12);
    EXPECT_NEAR(0.004, fanSystem.outletAirMassFlowRate, 1e-12);
    EXPECT_LT(fanSystem.outletAirTemp - fanSystem.inletAirTemp, 20.0);
    EXPECT_DOUBLE_EQ(1.0, state->dataHVACGlobal->OnOffFanPartLoadFraction);
}

// Verify the low-flow temperature safeguard uses the EMS total efficiency override, like the normal continuous power calculation.
TEST_F(EnergyPlusFixture, SystemFanObj_ContinuousLowFlowSafeguardUsesEMSTotalEfficiency)
{
    state->init_state(*state);

    auto *powerCurve = Curve::AddCurve(*state, "EMS Eff Low Flow Fan Power Fraction");
    powerCurve->curveType = Curve::CurveType::Cubic;
    powerCurve->coeff[0] = 1.0;
    powerCurve->inputLimits[0].min = 0.0;
    powerCurve->inputLimits[0].max = 1.0;

    Fans::FanSystem fanSystem;
    fanSystem.speedControl = Fans::SpeedControl::Continuous;
    fanSystem.availSched = Sched::GetScheduleAlwaysOn(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.0;
    fanSystem.rhoAirStdInit = 1.0;
    fanSystem.deltaPress = 1000.0;
    fanSystem.totalEff = 1.0;
    fanSystem.motorEff = 1.0;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.minPowerFlowFrac = 0.0;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;
    fanSystem.powerModFuncFlowFracCurveNum = powerCurve->Num;
    fanSystem.EMSTotalEffOverrideOn = true;
    fanSystem.EMSTotalEffValue = 0.5;

    // 1% average flow over 0.5 total runtime triggers the safeguard.
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.005, 0.25, 0.015, 0.25, _);

    Real64 expectedPower = 0.01 * (0.25 * 1000.0 + 0.25 * 1000.0) / (fanSystem.EMSTotalEffValue * 0.1);
    EXPECT_NEAR(expectedPower, fanSystem.totalPower, 1e-9);
}

// Verify the EMS air mass flow actuator is not cut back by the parent runtime limit on a continuous fan.
TEST_F(EnergyPlusFixture, SystemFanObj_ContinuousEMSFlowNotLimitedByParentRuntime)
{
    state->init_state(*state);

    auto *powerCurve = Curve::AddCurve(*state, "EMS Flow Fan Power Fraction");
    powerCurve->curveType = Curve::CurveType::Cubic;
    powerCurve->coeff[3] = 1.0;
    powerCurve->inputLimits[0].min = 0.0;
    powerCurve->inputLimits[0].max = 1.0;

    Fans::FanSystem fanSystem;
    fanSystem.speedControl = Fans::SpeedControl::Continuous;
    fanSystem.availSched = Sched::GetScheduleAlwaysOn(*state);
    fanSystem.maxAirFlowRate = 1.0;
    fanSystem.maxAirMassFlowRate = 1.0;
    fanSystem.rhoAirStdInit = 1.0;
    fanSystem.deltaPress = 100.0;
    fanSystem.totalEff = 1.0;
    fanSystem.motorEff = 1.0;
    fanSystem.motorInAirFrac = 1.0;
    fanSystem.inletAirTemp = 20.0;
    fanSystem.inletAirHumRat = 0.008;
    fanSystem.inletAirEnthalpy = 40000.0;
    fanSystem.powerModFuncFlowFracCurveNum = powerCurve->Num;
    fanSystem.EMSMaxMassFlowOverrideOn = true;
    fanSystem.EMSAirMassFlowValue = 0.9;

    // The parent asks for zero on-time, but EMS drives the fan, so it must keep moving air.
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.0, 0.0, 0.0, _);
    EXPECT_GE(fanSystem.outletAirMassFlowRate, fanSystem.EMSAirMassFlowValue);

    // The EMS flow above full flow over the 0.5 parent runtime must not be cut back to 0.5.
    fanSystem.calcSimpleSystemFan(*state, _, _, 0.5, 0.5, 0.0, 0.5, _);
    EXPECT_GE(fanSystem.outletAirMassFlowRate, fanSystem.EMSAirMassFlowValue);
}

TEST_F(EnergyPlusFixture, SystemFanObj_FanSizing1)
{
    // this unit test mimics "EnergyPlusFixture.Fans_FanSizing"
    // the idea is to set up a fan and run its sizing routine
    // the size is filled by the value in DataSizing::DataNonZoneNonAirloopValue
    std::string const idf_objects = delimited_string({

        "  Fan:SystemModel,",
        "    Test Fan ,                   !- Name",
        "    ,                            !- Availability Schedule Name",
        "    TestFanAirInletNode,         !- Air Inlet Node Name",
        "    TestFanOutletNode,           !- Air Outlet Node Name",
        "    AUTOSIZE ,                   !- Design Maximum Air Flow Rate",
        "    Discrete ,                   !- Speed Control Method",
        "    0.0,                         !- Electric Power Minimum Flow Rate Fraction",
        "    75.0,                        !- Design Pressure Rise",
        "    0.9 ,                        !- Motor Efficiency",
        "    1.0 ,                        !- Motor In Air Stream Fraction",
        "    AUTOSIZE,                    !- Design Electric Power Consumption",
        "    TotalEfficiencyAndPressure,  !- Design Power Sizing Method",
        "    ,                            !- Electric Power Per Unit Flow Rate",
        "    ,                            !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    0.50;                        !- Fan Total Efficiency",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    state->init_state(*state);

    state->dataEnvrn->StdRhoAir = 1.0;
    Fans::GetFanInput(*state);
    state->dataSize->CurZoneEqNum = 0;
    state->dataSize->CurSysNum = 0;
    state->dataSize->CurOASysNum = 0;
    state->dataSize->DataNonZoneNonAirloopValue = 1.00635;

    auto *fanSystem = dynamic_cast<Fans::FanSystem *>(state->dataFans->fans(1));
    assert(fanSystem != nullptr);

    fanSystem->simulate(*state, false, _, _);          // triggers sizing call
    Real64 locFanSizeVdot = fanSystem->maxAirFlowRate; // get function
    EXPECT_NEAR(1.00635, locFanSizeVdot, 0.00001);
    state->dataSize->DataNonZoneNonAirloopValue = 0.0;
}

TEST_F(EnergyPlusFixture, SystemFanObj_TwoSpeedFanPowerCalc1)
{
    // this unit test checks the power averaging when cycling between a hi and low speed
    // this uses discrete power fractions at the speed levels
    std::string const idf_objects = delimited_string({

        "  Fan:SystemModel,",
        "    Test Fan ,                   !- Name",
        "    ,                            !- Availability Schedule Name",
        "    TestFanAirInletNode,         !- Air Inlet Node Name",
        "    TestFanOutletNode,           !- Air Outlet Node Name",
        "    1.0 ,                        !- Design Maximum Air Flow Rate",
        "    Discrete ,                   !- Speed Control Method",
        "    0.0,                         !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                       !- Design Pressure Rise",
        "    0.9 ,                        !- Motor Efficiency",
        "    0.25,                        !- Motor In Air Stream Fraction",
        "    100.0,                       !- Design Electric Power Consumption",
        "    ,                            !- Design Power Sizing Method",
        "    ,                            !- Electric Power Per Unit Flow Rate",
        "    ,                            !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    ,                            !- Fan Total Efficiency",
        "    ,                            !- Electric Power Function of Flow Fraction Curve Name",
        "    ,                            !- Night Ventilation Mode Fan Total Efficiency",
        "    ,                            !- Night Ventilation Mode Pressure Rise",
        "    ,                            !- Night Ventilation Mode Motor Efficiency",
        "    ,                            !- Night Ventilation Mode Motor In Air Stream Fraction",
        "    ,                            !- Motor Loss Zone Name",
        "    ,                            !- Motor Loss Radiative Fraction ",
        "    Fan Energy,                  !- End-Use Subcategory",
        "    2,                           !- Number of Speeds",
        "    0.5,                         !- Speed 1 Flow Fraction",
        "    0.125,                       !- Speed 1 Electric Power Fraction",
        "    1.0,                         !- Speed 2 Flow Fraction",
        "    1.0;                         !- Speed 2 Electric Power Fraction",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    state->init_state(*state);

    Fans::GetFanInput(*state);
    state->dataSize->CurZoneEqNum = 0;
    state->dataSize->CurSysNum = 0;
    state->dataSize->CurOASysNum = 0;
    state->dataEnvrn->StdRhoAir = 1.2;

    auto *fanSystem = dynamic_cast<Fans::FanSystem *>(state->dataFans->fans(1));
    assert(fanSystem != nullptr);

    fanSystem->simulate(*state, false, _, _);
    Real64 locFanSizeVdot = fanSystem->maxAirFlowRate; // get function
    EXPECT_NEAR(1.00, locFanSizeVdot, 0.00001);

    fanSystem->simulate(*state, false, _, _, 0.75); // call for flow fraction of 0.75
    Real64 locFanElecPower = fanSystem->totalPower;
    Real64 locExpectPower = (0.5 * 0.125 * 100.0) + (0.5 * 1.0 * 100.0);
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    fanSystem->simulate(*state, false, _, _, 0.5); // call for flow fraction of 0.5
    locFanElecPower = fanSystem->totalPower;
    locExpectPower = 0.125 * 100.0;
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    EXPECT_DOUBLE_EQ(0.0, fanSystem->nightVentMotorEff);
    EXPECT_FALSE(fanSystem->nightVentMotorInAirFracSpecified);
    state->dataHVACGlobal->NightVentOn = true;
    auto &inletNode = state->dataLoopNodes->Node(fanSystem->inletNodeNum);
    inletNode.MassFlowRateMaxAvail = fanSystem->maxAirMassFlowRate;
    inletNode.MassFlowRate = 0.75 * fanSystem->maxAirMassFlowRate;
    state->dataLoopNodes->Node(fanSystem->outletNodeNum).MassFlowRateMax = fanSystem->maxAirMassFlowRate;
    fanSystem->simulate(*state, false, _, _);
    EXPECT_NEAR(0.75 * fanSystem->maxAirMassFlowRate, fanSystem->outletAirMassFlowRate, 0.0001);
    EXPECT_NEAR(56.25, fanSystem->totalPower, 0.01);
    EXPECT_NEAR(52.03125, fanSystem->powerLossToAir, 0.01);
}

TEST_F(EnergyPlusFixture, SystemFanObj_TwoSpeedFanPowerCalc2)
{
    // this unit test checks the power averaging when cycling between a hi and low speed
    // this uses fan power curve instead of speed level power fractions

    std::string const idf_objects = delimited_string({

        "  Fan:SystemModel,",
        "    Test Fan ,                   !- Name",
        "    ,                            !- Availability Schedule Name",
        "    TestFanAirInletNode,         !- Air Inlet Node Name",
        "    TestFanOutletNode,           !- Air Outlet Node Name",
        "    1.0 ,                        !- Design Maximum Air Flow Rate",
        "    Discrete ,                   !- Speed Control Method",
        "    0.0,                         !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                       !- Design Pressure Rise",
        "    0.9 ,                        !- Motor Efficiency",
        "    1.0 ,                        !- Motor In Air Stream Fraction",
        "    100.0,                       !- Design Electric Power Consumption",
        "    ,                            !- Design Power Sizing Method",
        "    ,                            !- Electric Power Per Unit Flow Rate",
        "    ,                            !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    ,                            !- Fan Total Efficiency",
        "    simple cubic,                !- Electric Power Function of Flow Fraction Curve Name",
        "    ,                            !- Night Ventilation Mode Fan Total Efficiency",
        "    ,                            !- Night Ventilation Mode Pressure Rise",
        "    ,                            !- Night Ventilation Mode Motor Efficiency",
        "    ,                            !- Night Ventilation Mode Motor In Air Stream Fraction",
        "    ,                            !- Motor Loss Zone Name",
        "    ,                            !- Motor Loss Radiative Fraction ",
        "    Fan Energy,                  !- End-Use Subcategory",
        "    2,                           !- Number of Speeds",
        "    0.5,                         !- Speed 1 Flow Fraction",
        "    ,                            !- Speed 1 Electric Power Fraction",
        "    1.0,                         !- Speed 2 Flow Fraction",
        "    ;                            !- Speed 2 Electric Power Fraction",

        "  Curve:Cubic,",
        "    simple cubic,  !- Name",
        "    0.0,                     !- Coefficient1 Constant",
        "    0.0,                     !- Coefficient2 x",
        "    0.0,                     !- Coefficient3 x**2",
        "    1.0,                     !- Coefficient4 x**3",
        "    0.0,                     !- Minimum Value of x",
        "    1.0,                     !- Maximum Value of x",
        "    0.0,                     !- Minimum Curve Output",
        "    1.0,                     !- Maximum Curve Output",
        "    Dimensionless,           !- Input Unit Type for X",
        "    Dimensionless;           !- Output Unit Type",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    state->init_state(*state);

    Fans::GetFanInput(*state);
    state->dataSize->CurZoneEqNum = 0;
    state->dataSize->CurSysNum = 0;
    state->dataSize->CurOASysNum = 0;
    state->dataEnvrn->StdRhoAir = 1.2;

    auto *fanSystem = dynamic_cast<Fans::FanSystem *>(state->dataFans->fans(1));
    assert(fanSystem != nullptr);

    fanSystem->simulate(*state, false, _, _);
    Real64 locFanSizeVdot = fanSystem->maxAirFlowRate;
    EXPECT_NEAR(1.00, locFanSizeVdot, 0.00001);

    fanSystem->simulate(*state, false, _, _, 0.75); // call for flow fraction of 0.75
    Real64 locFanElecPower = fanSystem->totalPower;
    Real64 locExpectPower = (0.5 * 0.125 * 100.0) + (0.5 * 1.0 * 100.0);
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    fanSystem->simulate(*state, false, _, _, 0.5); // call for flow fraction of 0.5
    locFanElecPower = state->dataFans->fans(1)->totalPower;
    locExpectPower = 0.125 * 100.0;
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);
}

TEST_F(EnergyPlusFixture, SystemFanObj_TwoSpeedFanPowerCalc3)
{
    // this unit test checks the power averaging when cycling between a hi and low speed
    // this uses discrete power fractions at the speed levels
    // this unit test uses the optional two-mode arguments
    std::string const idf_objects = delimited_string({

        "  Fan:SystemModel,",
        "    Test Fan ,                   !- Name",
        "    ,                            !- Availability Schedule Name",
        "    TestFanAirInletNode,         !- Air Inlet Node Name",
        "    TestFanOutletNode,           !- Air Outlet Node Name",
        "    1.0 ,                        !- Design Maximum Air Flow Rate",
        "    Discrete ,                   !- Speed Control Method",
        "    0.0,                         !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                       !- Design Pressure Rise",
        "    0.9 ,                        !- Motor Efficiency",
        "    1.0 ,                        !- Motor In Air Stream Fraction",
        "    100.0,                       !- Design Electric Power Consumption",
        "    ,                            !- Design Power Sizing Method",
        "    ,                            !- Electric Power Per Unit Flow Rate",
        "    ,                            !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    ,                            !- Fan Total Efficiency",
        "    ,                            !- Electric Power Function of Flow Fraction Curve Name",
        "    ,                            !- Night Ventilation Mode Fan Total Efficiency",
        "    ,                            !- Night Ventilation Mode Pressure Rise",
        "    ,                            !- Night Ventilation Mode Motor Efficiency",
        "    ,                            !- Night Ventilation Mode Motor In Air Stream Fraction",
        "    ,                            !- Motor Loss Zone Name",
        "    ,                            !- Motor Loss Radiative Fraction ",
        "    Fan Energy,                  !- End-Use Subcategory",
        "    2,                           !- Number of Speeds",
        "    0.5,                         !- Speed 1 Flow Fraction",
        "    0.125,                       !- Speed 1 Electric Power Fraction",
        "    1.0,                         !- Speed 2 Flow Fraction",
        "    1.0;                         !- Speed 2 Electric Power Fraction",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    state->init_state(*state);

    Fans::GetFanInput(*state);
    state->dataSize->CurZoneEqNum = 0;
    state->dataSize->CurSysNum = 0;
    state->dataSize->CurOASysNum = 0;
    state->dataEnvrn->StdRhoAir = 1.2;

    auto *fanSystem = dynamic_cast<Fans::FanSystem *>(state->dataFans->fans(1));
    assert(fanSystem != nullptr);

    fanSystem->simulate(*state, false, _, _);
    Real64 locFanSizeVdot = fanSystem->maxAirFlowRate; // get function
    EXPECT_NEAR(1.00, locFanSizeVdot, 0.00001);

    // 50% of the time at speed 1 (0.5 flow) and 50% of the time at speed 2 (1.0 flow), average flow 0.75, on for entire timestep
    Real64 designMassFlowRate = locFanSizeVdot * state->dataEnvrn->StdRhoAir;
    Real64 massFlow1 = 0.5 * designMassFlowRate;
    Real64 massFlow2 = designMassFlowRate;
    Real64 runTimeFrac1 = 0.5;
    Real64 runTimeFrac2 = 0.5;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    Real64 locFanElecPower = fanSystem->totalPower;
    Real64 locExpectPower = (runTimeFrac1 * 0.125 * 100.0) + (runTimeFrac2 * 1.0 * 100.0);
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    // 100% of the time at average flow 0.75, on for entire timestep
    massFlow1 = 0.0;
    massFlow2 = 0.75 * designMassFlowRate;
    runTimeFrac1 = 0.0;
    runTimeFrac2 = 1.0;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    locFanElecPower = fanSystem->totalPower;
    // locExpectPower expect the same power as the previous case
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    // 100% of the time at full flow, on for the entire timestep
    massFlow1 = 0.0;
    massFlow2 = 1.0 * designMassFlowRate;
    runTimeFrac1 = 0.0;
    runTimeFrac2 = 1.0;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    locFanElecPower = fanSystem->totalPower;
    locExpectPower = fanSystem->designElecPower; // expect full power
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    // 85% of the time at full flow, on for the entire timestep
    massFlow1 = 0.0;
    massFlow2 = 1.0 * designMassFlowRate;
    runTimeFrac1 = 0.0;
    runTimeFrac2 = 0.85;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    locFanElecPower = fanSystem->totalPower;
    locExpectPower = 0.85 * fanSystem->designElecPower; // expect 85% of full power
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    // reverse the 1 and 2 arguments, expect the same result
    fanSystem->simulate(*state, false, _, _, _, massFlow2, runTimeFrac2, massFlow1, runTimeFrac1);
    locFanElecPower = fanSystem->totalPower;
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);
}

TEST_F(EnergyPlusFixture, SystemFanObj_TwoSpeedFanPowerCalc4)
{
    // this unit test checks the power averaging when cycling between a hi and low speed
    // this uses fan power curve instead of speed level power fractions
    // this unit test uses the optional two-mode arguments

    std::string const idf_objects = delimited_string({

        "  Fan:SystemModel,",
        "    Test Fan,               !- Name",
        "    ,                       !- Availability Schedule Name",
        "    TestFanAirInletNode,    !- Air Inlet Node Name",
        "    TestFanOutletNode,      !- Air Outlet Node Name",
        "    1.0,                    !- Design Maximum Air Flow Rate",
        "    Continuous,             !- Speed Control Method",
        "    0.0,                    !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                  !- Design Pressure Rise",
        "    0.9,                    !- Motor Efficiency",
        "    1.0,                    !- Motor In Air Stream Fraction",
        "    100.0,                  !- Design Electric Power Consumption",
        "    ,                       !- Design Power Sizing Method",
        "    ,                       !- Electric Power Per Unit Flow Rate",
        "    ,                       !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    ,                       !- Fan Total Efficiency",
        "    simple cubic;           !- Electric Power Function of Flow Fraction Curve Name",

        "  Curve:Cubic,",
        "    simple cubic,           !- Name",
        "    0.0,                    !- Coefficient1 Constant",
        "    0.0,                    !- Coefficient2 x",
        "    0.0,                    !- Coefficient3 x**2",
        "    1.0,                    !- Coefficient4 x**3",
        "    0.0,                    !- Minimum Value of x",
        "    1.0,                    !- Maximum Value of x",
        "    0.0,                    !- Minimum Curve Output",
        "    1.0,                    !- Maximum Curve Output",
        "    Dimensionless,          !- Input Unit Type for X",
        "    Dimensionless;          !- Output Unit Type",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    state->init_state(*state);

    Fans::GetFanInput(*state);
    state->dataSize->CurZoneEqNum = 0;
    state->dataSize->CurSysNum = 0;
    state->dataSize->CurOASysNum = 0;
    state->dataEnvrn->StdRhoAir = 1.2;

    auto *fanSystem = dynamic_cast<Fans::FanSystem *>(state->dataFans->fans(1));
    fanSystem->simulate(*state, false, _, _);
    Real64 locFanSizeVdot = fanSystem->maxAirFlowRate;
    EXPECT_NEAR(1.00, locFanSizeVdot, 0.00001);

    // 50% of the time at speed 1 (0.5 flow) and 50% of the time at speed 2 (1.0 flow), average flow 0.75, on for entire timestep
    Real64 designMassFlowRate = locFanSizeVdot * state->dataEnvrn->StdRhoAir;
    Real64 massFlow1 = 0.5 * designMassFlowRate;
    Real64 massFlow2 = designMassFlowRate;
    Real64 runTimeFrac1 = 0.5;
    Real64 runTimeFrac2 = 0.5;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    Real64 locFanElecPower = fanSystem->totalPower;
    // Continuous evaluates the curve at average flow, not P_design * sum(runtime_i * curve(flow_i)).
    Real64 locExpectPower = pow(0.75, 3) * fanSystem->designElecPower;
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    // 100% of the time at average flow 0.75, on for entire timestep
    massFlow1 = 0.0;
    massFlow2 = 0.75 * designMassFlowRate;
    runTimeFrac1 = 0.0;
    runTimeFrac2 = 1.0;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    locFanElecPower = fanSystem->totalPower;
    locExpectPower = pow(0.75, 3) * fanSystem->designElecPower;
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    // 100% of the time at full flow, on for the entire timestep
    massFlow1 = 0.0;
    massFlow2 = 1.0 * designMassFlowRate;
    runTimeFrac1 = 0.0;
    runTimeFrac2 = 1.0;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    locFanElecPower = fanSystem->totalPower;
    locExpectPower = fanSystem->designElecPower; // expect full power
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    // 85% of the time at full flow, on for the entire timestep
    massFlow1 = 0.0;
    massFlow2 = 1.0 * designMassFlowRate;
    runTimeFrac1 = 0.0;
    runTimeFrac2 = 0.85;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    locFanElecPower = fanSystem->totalPower;
    locExpectPower = 0.85 * fanSystem->designElecPower; // expect 85% of full power
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);
}

TEST_F(EnergyPlusFixture, SystemFanObj_FanEnergyIndex)
{
    // this unit test checks the functions calculating FEI
    // expanded for test of correction to defect #10509
    Real64 designFlow;
    Real64 designPower;
    Real64 designDeltaP;
    Real64 testFEI;
    Real64 expectedAnswer;
    Real64 constexpr allowedTolerance = 0.001;

    // Test 1: (already existing) normal operation of function
    designFlow = 1.0;
    designPower = 1000.0;
    designDeltaP = 100.0;
    expectedAnswer = 0.4892;
    testFEI = Fans::FanSystem::report_fei(*state, designFlow, designPower, designDeltaP);
    EXPECT_NEAR(testFEI, expectedAnswer, allowedTolerance);

    // Test 2a: Zero power-->should result in zero result
    designFlow = 1.0;
    designPower = 0.0;
    designDeltaP = 100.0;
    expectedAnswer = 0.0;
    testFEI = Fans::FanSystem::report_fei(*state, designFlow, designPower, designDeltaP);
    EXPECT_NEAR(testFEI, expectedAnswer, allowedTolerance);

    // Test 2b: Negative power-->should also result in zero result
    designFlow = 1.0;
    designPower = -1000.0;
    designDeltaP = 100.0;
    expectedAnswer = 0.0;
    testFEI = Fans::FanSystem::report_fei(*state, designFlow, designPower, designDeltaP);
    EXPECT_NEAR(testFEI, expectedAnswer, allowedTolerance);

    // Test 3: Lower design power-->higher FEI
    designFlow = 1.0;
    designPower = 500.0;
    designDeltaP = 100.0;
    expectedAnswer = 0.9784;
    testFEI = Fans::FanSystem::report_fei(*state, designFlow, designPower, designDeltaP);
    EXPECT_NEAR(testFEI, expectedAnswer, allowedTolerance);

    // Test 4: Lower flow rate-->lower FEI
    designFlow = 0.5;
    designPower = 1000.0;
    designDeltaP = 100.0;
    expectedAnswer = 0.2990;
    testFEI = Fans::FanSystem::report_fei(*state, designFlow, designPower, designDeltaP);
    EXPECT_NEAR(testFEI, expectedAnswer, allowedTolerance);

    // Test 5: Lower pressure differential-->lower FEI
    designFlow = 1.0;
    designPower = 1000.0;
    designDeltaP = 50.0;
    expectedAnswer = 0.3833;
    testFEI = Fans::FanSystem::report_fei(*state, designFlow, designPower, designDeltaP);
    EXPECT_NEAR(testFEI, expectedAnswer, allowedTolerance);

    // Test 6: Test at altitude (roughly Denver at a pressure of 82 kPa)-->slightly lower FEI if power stays the same
    state->dataEnvrn->StdBaroPress = 82000.0;
    designFlow = 1.0;
    designPower = 1000.0;
    designDeltaP = 100.0;
    expectedAnswer = 0.4491;
    testFEI = Fans::FanSystem::report_fei(*state, designFlow, designPower, designDeltaP);
    EXPECT_NEAR(testFEI, expectedAnswer, allowedTolerance);

    // Test 7: High values to trigger high motor efficiency limit
    state->dataEnvrn->StdBaroPress = 82000.0;
    designFlow = 100.0;
    designPower = 5000000.0;
    designDeltaP = 10000.0;
    expectedAnswer = 0.3311;
    testFEI = Fans::FanSystem::report_fei(*state, designFlow, designPower, designDeltaP);
    EXPECT_NEAR(testFEI, expectedAnswer, allowedTolerance);
}

TEST_F(EnergyPlusFixture, SystemFanObj_DiscreteMode_noPowerFFlowCurve)
{
    // this unit test checks the power averaging when cycling between a hi and low speed
    // this uses fan speed level power fractions
    // this unit test uses the optional two-mode arguments

    std::string const idf_objects = delimited_string({

        "  Fan:SystemModel,",
        "    Test Fan ,              !- Name",
        "    ,                       !- Availability Schedule Name",
        "    TestFanAirInletNode,    !- Air Inlet Node Name",
        "    TestFanOutletNode,      !- Air Outlet Node Name",
        "    1.0 ,                   !- Design Maximum Air Flow Rate",
        "    Discrete,               !- Speed Control Method",
        "    0.0,                    !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                  !- Design Pressure Rise",
        "    0.9 ,                   !- Motor Efficiency",
        "    1.0 ,                   !- Motor In Air Stream Fraction",
        "    100.0,                  !- Design Electric Power Consumption",
        "    ,                       !- Design Power Sizing Method",
        "    ,                       !- Electric Power Per Unit Flow Rate",
        "    ,                       !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    ,                       !- Fan Total Efficiency",
        "    ;                       !- Electric Power Function of Flow Fraction Curve Name",

    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    Fans::GetFanInput(*state);
    state->dataSize->CurZoneEqNum = 0;
    state->dataSize->CurSysNum = 0;
    state->dataSize->CurOASysNum = 0;
    state->dataEnvrn->StdRhoAir = 1.2;

    auto *fanSystem = dynamic_cast<Fans::FanSystem *>(state->dataFans->fans(1));
    assert(fanSystem != nullptr);
    fanSystem->simulate(*state, false, _, _);
    Real64 locFanSizeVdot = fanSystem->maxAirFlowRate;
    EXPECT_NEAR(1.00, locFanSizeVdot, 0.00001);

    // 50% of the time at speed 1 (0.5 flow) and 50% of the time at speed 2 (1.0 flow), average flow 0.75, on for entire timestep
    Real64 designMassFlowRate = locFanSizeVdot * state->dataEnvrn->StdRhoAir;
    Real64 massFlow1 = 0.5 * designMassFlowRate;
    Real64 massFlow2 = designMassFlowRate;
    Real64 runTimeFrac1 = 0.5;
    Real64 runTimeFrac2 = 0.5;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    Real64 locFanElecPower = fanSystem->totalPower;
    // uses flow weighted power calculation. 50% of time at 50% flow and 50% of time at 100% flow
    Real64 locExpectPower = (0.5 * 0.5 + 0.5 * 1.0) * fanSystem->designElecPower; // expect 75% of power
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    // 100% of the time at average flow 0.75, on for entire timestep
    massFlow1 = 0.0;
    massFlow2 = 0.75 * designMassFlowRate;
    runTimeFrac1 = 0.0;
    runTimeFrac2 = 1.0;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    locFanElecPower = fanSystem->totalPower;
    // uses flow weighted power calculation. 0% of time at 0% flow and 100% of time at 75% flow
    locExpectPower = (0.0 * 0.0 + 1.0 * 0.75) * fanSystem->designElecPower; // expect 75% of power
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    // 100% of the time at full flow, on for the entire timestep
    massFlow1 = 0.0;
    massFlow2 = 1.0 * designMassFlowRate;
    runTimeFrac1 = 0.0;
    runTimeFrac2 = 1.0;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    locFanElecPower = fanSystem->totalPower;
    // uses flow weighted power calculation. 0% of time at 0% flow and 100% of time at 100% flow
    locExpectPower = (0.0 * 0.0 + 1.0 * 1.0) * fanSystem->designElecPower; // expect full power
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    // 85% of the time at full flow, on for the entire timestep
    massFlow1 = 0.0;
    massFlow2 = 1.0 * designMassFlowRate;
    runTimeFrac1 = 0.0;
    runTimeFrac2 = 0.85;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    locFanElecPower = fanSystem->totalPower;
    // uses flow weighted power calculation. 0% of time at 0% flow and 85% of time at 100% flow
    locExpectPower = (0.0 * 0.25 + 0.85 * 1.0) * fanSystem->designElecPower; // expect 85% of full power
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);
}

TEST_F(EnergyPlusFixture, SystemFanObj_DiscreteMode_EMSPressureRiseResetTest)
{
    // this unit test checks the power when EMS actuator is used to reset pressure rise
    // adopted from unit test "SystemFanObj_DiscreteMode_noPowerFFlowCurve" and modified

    std::string const idf_objects = delimited_string({

        "  Fan:SystemModel,",
        "    Test Fan,                       !- Name",
        "    ,                               !- Availability Schedule Name",
        "    TestFanAirInletNode,            !- Air Inlet Node Name",
        "    TestFanOutletNode,              !- Air Outlet Node Name",
        "    1.0 ,                           !- Design Maximum Air Flow Rate",
        "    Discrete,                       !- Speed Control Method",
        "    0.0,                            !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                          !- Design Pressure Rise",
        "    0.9 ,                           !- Motor Efficiency",
        "    1.0 ,                           !- Motor In Air Stream Fraction",
        "    100.0,                          !- Design Electric Power Consumption",
        "    ,                               !- Design Power Sizing Method",
        "    ,                               !- Electric Power Per Unit Flow Rate",
        "    ,                               !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    ,                               !- Fan Total Efficiency",
        "    ;                               !- Electric Power Function of Flow Fraction Curve Name",

        "    EnergyManagementSystem:Actuator,",
        "      FanPressureRise_ResetValue,   !- Name",
        "      TEST FAN,                     !- Actuated Component Unique Name",
        "      Fan,                          !- Actuated Component Type",
        "      Fan Pressure Rise;            !- Actuated Component Control Type",

        "    EnergyManagementSystem:Program,",
        "      ResetFanPressureRise,                     !- Name",
        "      SET FanPressureRise_ResetValue = -100.0;  !- <none>",

        "    EnergyManagementSystem:ProgramCallingManager,",
        "      FanSystemModel_FanMainManager,  !- Name",
        "      BeginTimestepBeforePredictor,   !- EnergyPlus Model Calling Point",
        "      ResetFanPressureRise;           !- Program Name 1",
    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    EMSManager::CheckIfAnyEMS(*state);
    state->dataEMSMgr->FinishProcessingUserInput = true;

    Fans::GetFanInput(*state);
    state->dataSize->CurZoneEqNum = 0;
    state->dataSize->CurSysNum = 0;
    state->dataSize->CurOASysNum = 0;
    state->dataEnvrn->StdRhoAir = 1.0;

    auto *fanSystem = dynamic_cast<Fans::FanSystem *>(state->dataFans->fans(1));
    assert(fanSystem != nullptr);

    fanSystem->simulate(*state, false, _, _);
    Real64 locFanSizeVdot = fanSystem->maxAirFlowRate;
    EXPECT_NEAR(1.00, locFanSizeVdot, 0.00001);

    // 50% of the time at speed 1 (0.5 flow) and 50% of the time at speed 2 (1.0 flow)
    // average flow 0.75, on for entire timestep
    Real64 designMassFlowRate = locFanSizeVdot * state->dataEnvrn->StdRhoAir;
    Real64 massFlow1 = 0.5 * designMassFlowRate;
    Real64 massFlow2 = designMassFlowRate;
    Real64 runTimeFrac1 = 0.5;
    Real64 runTimeFrac2 = 0.5;
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    Real64 locFanElecPower = fanSystem->totalPower;
    // uses flow weighted power calculation. 50% of time at 50% flow and 50% of time at 100% flow
    Real64 locExpectPower = (0.5 * 0.5 + 0.5 * 1.0) * fanSystem->designElecPower; // expect 75% of power
    EXPECT_NEAR(locFanElecPower, locExpectPower, 0.01);

    // reset the pressure rise to -100.0 using EMS program
    bool anyRan(false);
    EMSManager::ManageEMS(*state, EMSManager::EMSCallFrom::SetupSimulation, anyRan, ObjexxFCL::Optional_int_const());
    EMSManager::ManageEMS(*state, EMSManager::EMSCallFrom::BeginTimestepBeforePredictor, anyRan, ObjexxFCL::Optional_int_const());
    EXPECT_TRUE(anyRan);
    // simulate the fan with -100.0 Pa fan pressure rise
    fanSystem->simulate(*state, false, _, _, _, massFlow1, runTimeFrac1, massFlow2, runTimeFrac2);
    locFanElecPower = fanSystem->totalPower;
    // negative fan pressure rise results in zero fan power
    locExpectPower = 0.0;
    EXPECT_DOUBLE_EQ(locFanElecPower, locExpectPower); // expects zero fan power
}

// Verify all four Fan:SystemModel EMS actuators for one-speed discrete, multi-speed discrete, and continuous fans.
TEST_F(EnergyPlusFixture, SystemFanObj_EMSActuators)
{
    std::vector<std::string> idf_lines = {
        // The first fan exercises the one-speed discrete calculation path.
        "  Fan:SystemModel,",
        "    One-Speed Discrete Fan,         !- Name",
        "    ,                               !- Availability Schedule Name",
        "    OneSpeedInletNode,              !- Air Inlet Node Name",
        "    OneSpeedOutletNode,             !- Air Outlet Node Name",
        "    AUTOSIZE,                       !- Design Maximum Air Flow Rate",
        "    Discrete,                       !- Speed Control Method",
        "    0.0,                            !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                          !- Design Pressure Rise",
        "    0.9,                            !- Motor Efficiency",
        "    1.0,                            !- Motor In Air Stream Fraction",
        "    100.0,                          !- Design Electric Power Consumption",
        "    ,                               !- Design Power Sizing Method",
        "    ,                               !- Electric Power Per Unit Flow Rate",
        "    ,                               !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    ,                               !- Fan Total Efficiency",
        "    ;                               !- Electric Power Function of Flow Fraction Curve Name",

        // The second fan exercises per-speed efficiency calculations.
        "  Fan:SystemModel,",
        "    Multi-Speed Discrete Fan,       !- Name",
        "    ,                               !- Availability Schedule Name",
        "    MultiSpeedInletNode,            !- Air Inlet Node Name",
        "    MultiSpeedOutletNode,           !- Air Outlet Node Name",
        "    AUTOSIZE,                       !- Design Maximum Air Flow Rate",
        "    Discrete,                       !- Speed Control Method",
        "    0.0,                            !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                          !- Design Pressure Rise",
        "    0.9,                            !- Motor Efficiency",
        "    1.0,                            !- Motor In Air Stream Fraction",
        "    100.0,                          !- Design Electric Power Consumption",
        "    ,                               !- Design Power Sizing Method",
        "    ,                               !- Electric Power Per Unit Flow Rate",
        "    ,                               !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    ,                               !- Fan Total Efficiency",
        "    ,                               !- Electric Power Function of Flow Fraction Curve Name",
        "    ,                               !- Night Ventilation Mode Fan Total Efficiency",
        "    ,                               !- Night Ventilation Mode Pressure Rise",
        "    ,                               !- Night Ventilation Mode Motor Efficiency",
        "    ,                               !- Night Ventilation Mode Motor In Air Stream Fraction",
        "    ,                               !- Motor Loss Zone Name",
        "    ,                               !- Motor Loss Radiative Fraction",
        "    Fan Energy,                     !- End-Use Subcategory",
        "    2,                              !- Number of Speeds",
        "    0.5,                            !- Speed 1 Flow Fraction",
        "    0.5,                            !- Speed 1 Electric Power Fraction",
        "    1.0,                            !- Speed 2 Flow Fraction",
        "    1.0;                            !- Speed 2 Electric Power Fraction",

        // The third fan exercises the continuous-speed power-curve calculation.
        "  Fan:SystemModel,",
        "    Continuous Fan,                 !- Name",
        "    ,                               !- Availability Schedule Name",
        "    ContinuousInletNode,            !- Air Inlet Node Name",
        "    ContinuousOutletNode,           !- Air Outlet Node Name",
        "    AUTOSIZE,                       !- Design Maximum Air Flow Rate",
        "    Continuous,                     !- Speed Control Method",
        "    0.0,                            !- Electric Power Minimum Flow Rate Fraction",
        "    100.0,                          !- Design Pressure Rise",
        "    0.9,                            !- Motor Efficiency",
        "    1.0,                            !- Motor In Air Stream Fraction",
        "    100.0,                          !- Design Electric Power Consumption",
        "    ,                               !- Design Power Sizing Method",
        "    ,                               !- Electric Power Per Unit Flow Rate",
        "    ,                               !- Electric Power Per Unit Flow Rate Per Unit Pressure",
        "    ,                               !- Fan Total Efficiency",
        "    Flat Fan Power Curve;           !- Electric Power Function of Flow Fraction Curve Name",

        // A linear power curve makes the continuous-mode half-flow result explicit.
        "  Curve:Cubic,",
        "    Flat Fan Power Curve,",
        "    0.0,                            !- Coefficient1 Constant",
        "    1.0,                            !- Coefficient2 x",
        "    0.0,                            !- Coefficient3 x**2",
        "    0.0,                            !- Coefficient4 x**3",
        "    0.0,                            !- Minimum Value of x",
        "    1.0,                            !- Maximum Value of x",
        "    0.0,                            !- Minimum Curve Output",
        "    1.0,                            !- Maximum Curve Output",
        "    Dimensionless,",
        "    Dimensionless;",
    };

    // Generate the same four EMS actuator mappings for each fan configuration.
    std::array<std::string_view, 3> const fanNames = {"One-Speed Discrete Fan", "Multi-Speed Discrete Fan", "Continuous Fan"};
    std::array<std::string_view, 3> const actuatorPrefixes = {"OneSpeed", "MultiSpeed", "Continuous"};
    std::array<std::string_view, 4> const actuatorSuffixes = {"MassFlow", "Pressure", "Efficiency", "AutosizedFlow"};
    std::array<std::string_view, 4> const controlTypes = {
        "Fan Air Mass Flow Rate", "Fan Pressure Rise", "Fan Total Efficiency", "Fan Autosized Air Flow Rate"};
    std::array<std::string_view, 4> const actuatorValues = {"0.4", "200.0", "0.5", "0.8"};

    auto appendActuatorField = [&idf_lines](std::string_view value, std::string_view fieldName, char delimiter) {
        std::string line = "    ";
        line.append(value);
        if (value.size() < 30) {
            line.append(30 - value.size(), ' ');
        }
        line += delimiter;
        line += " !- ";
        line.append(fieldName);
        idf_lines.emplace_back(line);
    };

    for (std::size_t fanIndex = 0; fanIndex < fanNames.size(); ++fanIndex) {
        for (std::size_t actuatorIndex = 0; actuatorIndex < actuatorSuffixes.size(); ++actuatorIndex) {
            idf_lines.emplace_back("  EnergyManagementSystem:Actuator,");
            appendActuatorField(std::string(actuatorPrefixes[fanIndex]) + std::string(actuatorSuffixes[actuatorIndex]), "Name", ',');
            appendActuatorField(fanNames[fanIndex], "Actuated Component Unique Name", ',');
            appendActuatorField("Fan", "Actuated Component Type", ',');
            appendActuatorField(controlTypes[actuatorIndex], "Actuated Component Control Type", ';');
        }
    }

    // Assign the same test values to all three fans in one EMS program.
    idf_lines.emplace_back("  EnergyManagementSystem:Program,");
    idf_lines.emplace_back("    SetFanActuators,");
    for (std::size_t fanIndex = 0; fanIndex < fanNames.size(); ++fanIndex) {
        for (std::size_t actuatorIndex = 0; actuatorIndex < actuatorSuffixes.size(); ++actuatorIndex) {
            std::string assignment = "    SET ";
            assignment += actuatorPrefixes[fanIndex];
            assignment += actuatorSuffixes[actuatorIndex];
            assignment += " = ";
            assignment += actuatorValues[actuatorIndex];
            bool const isLastAssignment = fanIndex + 1 == fanNames.size() && actuatorIndex + 1 == actuatorSuffixes.size();
            assignment += isLastAssignment ? ";" : ",";
            idf_lines.emplace_back(assignment);
        }
    }
    idf_lines.emplace_back("  EnergyManagementSystem:ProgramCallingManager,");
    idf_lines.emplace_back("    FanActuatorManager,");
    idf_lines.emplace_back("    BeginTimestepBeforePredictor,");
    idf_lines.emplace_back("    SetFanActuators;");

    // Parse all three fan configurations and prepare sizing before running EMS.
    ASSERT_TRUE(process_idf(delimited_string(idf_lines)));
    state->init_state(*state);

    EMSManager::CheckIfAnyEMS(*state);
    state->dataEMSMgr->FinishProcessingUserInput = true;
    Fans::GetFanInput(*state);
    state->dataSize->CurZoneEqNum = 0;
    state->dataSize->CurSysNum = 0;
    state->dataSize->CurOASysNum = 0;
    state->dataEnvrn->StdRhoAir = 1.0;

    // Run EMS before fan initialization so each autosized-flow command is used during sizing.
    bool anyRan(false);
    EMSManager::ManageEMS(*state, EMSManager::EMSCallFrom::SetupSimulation, anyRan, ObjexxFCL::Optional_int_const());
    EMSManager::ManageEMS(*state, EMSManager::EMSCallFrom::BeginTimestepBeforePredictor, anyRan, ObjexxFCL::Optional_int_const());
    ASSERT_TRUE(anyRan);

    // Verify each actuator assignment and simulated power for every fan configuration.
    for (std::size_t fanIndex = 0; fanIndex < fanNames.size(); ++fanIndex) {
        int const fanNum = static_cast<int>(fanIndex + 1);
        auto *fanSystem = dynamic_cast<Fans::FanSystem *>(state->dataFans->fans(fanNum));
        ASSERT_NE(nullptr, fanSystem);
        SCOPED_TRACE(fanSystem->Name);

        fanSystem->init(*state);
        EXPECT_DOUBLE_EQ(0.8, fanSystem->maxAirFlowRate);
        EXPECT_TRUE(fanSystem->EMSMaxMassFlowOverrideOn);
        EXPECT_DOUBLE_EQ(0.4, fanSystem->EMSAirMassFlowValue);
        EXPECT_TRUE(fanSystem->EMSPressureOverrideOn);
        EXPECT_DOUBLE_EQ(200.0, fanSystem->EMSPressureValue);
        EXPECT_TRUE(fanSystem->EMSTotalEffOverrideOn);
        EXPECT_DOUBLE_EQ(0.5, fanSystem->EMSTotalEffValue);
        EXPECT_TRUE(fanSystem->EMSMaxAirFlowRateOverrideOn);
        EXPECT_DOUBLE_EQ(0.8, fanSystem->EMSMaxAirFlowRateValue);

        fanSystem->calcSimpleSystemFan(*state, _, _, _, _, _, _, _);
        EXPECT_NEAR(160.0, fanSystem->totalPower, 0.00001);

        // EMS pressure and efficiency overrides take precedence over the alternate night performance.
        state->dataHVACGlobal->NightVentOn = true;
        fanSystem->nightVentTotalEff = 0.25;
        fanSystem->nightVentPressureDelta = 50.0;
        fanSystem->calcSimpleSystemFan(*state, _, _, _, _, _, _, _);
        EXPECT_NEAR(160.0, fanSystem->totalPower, 0.00001);

        // Releasing those overrides restores night pressure and efficiency while EMS still sets airflow.
        fanSystem->EMSTotalEffOverrideOn = false;
        fanSystem->EMSPressureOverrideOn = false;
        fanSystem->calcSimpleSystemFan(*state, _, _, _, _, _, _, _);
        EXPECT_NEAR(80.0, fanSystem->totalPower, 0.00001);

        fanSystem->EMSTotalEffOverrideOn = true;
        fanSystem->EMSPressureOverrideOn = true;
        state->dataHVACGlobal->NightVentOn = false;

        if (fanIndex == 1) {
            // Exercise below-first-speed cycling and power contributions from both speeds.
            fanSystem->EMSAirMassFlowValue = 0.6;
            fanSystem->calcSimpleSystemFan(*state, _, _, _, _, _, _, _);
            EXPECT_NEAR(240.0, fanSystem->totalPower, 0.00001);

            fanSystem->EMSAirMassFlowValue = 0.2;
            fanSystem->calcSimpleSystemFan(*state, _, _, _, _, _, _, _);
            EXPECT_NEAR(80.0, fanSystem->totalPower, 0.00001);

            // Use the parent-provided flow ratios and runtimes instead of EMS flow.
            fanSystem->EMSMaxMassFlowOverrideOn = false;
            fanSystem->calcSimpleSystemFan(*state, _, _, 0.75, 0.4, 0.25, 0.6, _);
            EXPECT_NEAR(144.0, fanSystem->totalPower, 0.00001);
        }
    }
}

TEST_F(EnergyPlusFixture, ZoneExhaustFan_InputTest)
{

    std::string const idf_objects = delimited_string({

        "  Zone,",
        "    Exhaust Zone;           !- Name",

        "  Fan:ZoneExhaust,",
        "    Exhaust Fan ,           !- Name",
        "    ,                       !- Availability Schedule Name",
        "    ,                       !- Fan Total Efficiency",
        "    100.0,                  !- Pressure Rise",
        "    1.0 ,                   !- Maximum Air Flow Rate",
        "    TestFanAirInletNode,    !- Air Inlet Node Name",
        "    TestFanOutletNode,      !- Air Outlet Node Name",
        "    ,                       !- End-Use Subcategory",
        "    ,                       !- Flow Fraction Schedule Name",
        "    ,                       !- System Availability Manager Coupling Mode",
        "    ,                       !- Minimum Zone Temperature Limit Schedule Name",
        "    ,                       !- Balanced Exhaust Fraction Schedule Name",
        "    Zone,                   !- Motor Loss Location",
        "    0.9 ,                   !- Motor In Air Stream Fraction",
        "    Exhaust Zone;           !- Motor Loss Zone Name",

    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    bool errorsFound = false;
    HeatBalanceManager::GetZoneData(*state, errorsFound);
    ASSERT_FALSE(errorsFound);
    DataHeatBalance::AllocateIntGains(*state);

    Fans::GetFanInput(*state);
    state->dataSize->CurZoneEqNum = 0;
    state->dataSize->CurSysNum = 0;
    state->dataSize->CurOASysNum = 0;
    state->dataEnvrn->StdRhoAir = 1.2;

    auto *fanExhaust = dynamic_cast<Fans::FanComponent *>(state->dataFans->fans(1));
    assert(fanExhaust != nullptr);
    EXPECT_ENUM_EQ(Fans::HeatLossDest::Zone, fanExhaust->heatLossDest);
    EXPECT_EQ(0.9, fanExhaust->motorInAirFrac);
    EXPECT_EQ(1, fanExhaust->zoneNum);
    EXPECT_EQ(0.6, fanExhaust->totalEff);
    EXPECT_EQ(1.0, fanExhaust->maxAirFlowRate);

    fanExhaust->inletAirTemp = 20.0;
    fanExhaust->inletAirHumRat = 0.008;
    fanExhaust->inletAirEnthalpy = Psychrometrics::PsyHFnTdbW(fanExhaust->inletAirTemp, fanExhaust->inletAirHumRat);
    fanExhaust->inletAirMassFlowRate = 1.0;

    fanExhaust->simulateZoneExhaust(*state);

    EXPECT_EQ(fanExhaust->inletAirMassFlowRate, fanExhaust->outletAirMassFlowRate);
    Real64 const shaftPower = fanExhaust->inletAirMassFlowRate * 100.0 / state->dataEnvrn->StdRhoAir;
    EXPECT_NEAR(83.3333, shaftPower, 0.0001);
    Real64 const powerLostToAir = shaftPower + (fanExhaust->totalPower - shaftPower) * fanExhaust->motorInAirFrac;
    EXPECT_NEAR(138.8888, fanExhaust->totalPower, 0.0001);
    EXPECT_NEAR(133.3333, fanExhaust->powerLossToAir, 0.0001);
    EXPECT_NEAR(powerLostToAir, fanExhaust->powerLossToAir, 0.0001);

    EXPECT_NEAR(5.5555, fanExhaust->powerLossToZone, 0.0001);
    EXPECT_NEAR(20.1307, fanExhaust->outletAirTemp, 0.0001);
    EXPECT_GT(fanExhaust->outletAirTemp, fanExhaust->inletAirTemp);
    EXPECT_GT(fanExhaust->outletAirEnthalpy, fanExhaust->inletAirEnthalpy);
    EXPECT_EQ(fanExhaust->outletAirHumRat, fanExhaust->inletAirHumRat);

    InternalHeatGains::UpdateInternalGainValues(*state);
    EXPECT_NEAR(5.5555, InternalHeatGains::zoneSumAllInternalConvectionGains(*state, fanExhaust->zoneNum), 0.0001);

    // Check that remaining motor heat is rejected outdoors when requested.
    fanExhaust->heatLossDest = Fans::HeatLossDest::Outside;
    fanExhaust->simulateZoneExhaust(*state);
    EXPECT_NEAR(0.0, fanExhaust->powerLossToZone, 0.0001);
    InternalHeatGains::UpdateInternalGainValues(*state);
    EXPECT_NEAR(0.0, InternalHeatGains::zoneSumAllInternalConvectionGains(*state, fanExhaust->zoneNum), 0.0001);
}
} // namespace EnergyPlus
