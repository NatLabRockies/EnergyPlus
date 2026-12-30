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

// EnergyPlus::EarthTube Unit Tests

// C++ Headers
#include <array>
#include <cmath>
#include <string>

// Google Test Headers
#include <gtest/gtest.h>

// EnergyPlus Headers
#include "Fixtures/EnergyPlusFixture.hh"
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataEnvironment.hh>
#include <EnergyPlus/DataGlobalConstants.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/DataHeatBalFanSys.hh>
#include <EnergyPlus/DataHeatBalance.hh>
#include <EnergyPlus/EarthTube.hh>
#include <EnergyPlus/Psychrometrics.hh>
#include <EnergyPlus/ScheduleManager.hh>
#include <EnergyPlus/ZoneTempPredictorCorrector.hh>

using namespace EnergyPlus;
using namespace EnergyPlus::EarthTube;
using namespace EnergyPlus::DataHeatBalFanSys;
using namespace EnergyPlus::DataEnvironment;

namespace EnergyPlus {

TEST_F(EnergyPlusFixture, EarthTube_CalcEarthTubeHumRatTest)
{

    // AUTHOR: R. Strand, UIUC
    // DATE WRITTEN: June 2017

    // Set subroutine arguments
    int ETnum = 1;
    int ZNnum = 1;

    // Set environmental variables for all cases
    state->dataEnvrn->OutHumRat = 0.009;
    state->dataEnvrn->OutBaroPress = 101400.0;

    // Allocate and set earth tube parameters necessary to run the tests
    state->dataEarthTube->EarthTubeSys.allocate(ETnum);
    state->dataEarthTube->EarthTubeSys(ETnum).InsideAirTemp = 21.0;
    state->dataEarthTube->EarthTubeSys(ETnum).FanType = Ventilation::Natural;
    state->dataEarthTube->EarthTubeSys(ETnum).AirTemp = 20.0;
    state->dataEarthTube->EarthTubeSys(ETnum).FanPower = 0.05;

    // Allocate and set any zone variables necessary to run the tests
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(ZNnum);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(ZNnum).MCPE = 0.05;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(ZNnum).EAMFL = 0.05;

    // First case--no condensation so inside humidity ratio should be the same as the outdoor humidity ratio
    state->dataEarthTube->EarthTubeSys(ETnum).CalcEarthTubeHumRat(*state, ZNnum);
    EXPECT_EQ(state->dataEarthTube->EarthTubeSys(ETnum).HumRat, state->dataEnvrn->OutHumRat);

    // Second case--condensation so inside humidity should be less than outdoor humidity ratio
    state->dataEarthTube->EarthTubeSys(ETnum).InsideAirTemp = 10.0;
    state->dataEarthTube->EarthTubeSys(ETnum).CalcEarthTubeHumRat(*state, ZNnum);
    EXPECT_GT(state->dataEnvrn->OutHumRat, state->dataEarthTube->EarthTubeSys(ETnum).HumRat);
}

TEST_F(EnergyPlusFixture, EarthTube_CheckEarthTubesInZonesTest)
{

    // AUTHOR: R. Strand, UIUC
    // DATE WRITTEN: June 2017

    // Set subroutine arguments
    std::string ZoneName = "ZONE 1";
    std::string InputName = "ZoneEarthtube";
    bool ErrorsFound = false;

    // Allocate and set earth tube parameters necessary to run the tests
    int TotEarthTube = 3;
    state->dataEarthTube->EarthTubeSys.allocate(TotEarthTube);
    state->dataEarthTube->EarthTubeSys(1).ZonePtr = 1;
    state->dataEarthTube->EarthTubeSys(2).ZonePtr = 2;
    state->dataEarthTube->EarthTubeSys(3).ZonePtr = 3;

    // First case--no conflicts, only one earth tube per zone (ErrorsFound = false)
    CheckEarthTubesInZones(*state, ZoneName, InputName, ErrorsFound);
    EXPECT_EQ(ErrorsFound, false);

    // Second case--conflict with the last earth tube and first (ErrorsFound = true)
    state->dataEarthTube->EarthTubeSys(3).ZonePtr = 1;
    CheckEarthTubesInZones(*state, ZoneName, InputName, ErrorsFound);
    EXPECT_EQ(ErrorsFound, true);
}

TEST_F(EnergyPlusFixture, EarthTube_initCPrime0Test)
{
    // Test of initCPrime0 subroutine used by the Earth Tube Vertical model
    int TotEarthTube = 1;
    state->dataEarthTube->EarthTubeSys.allocate(TotEarthTube);
    auto &thisEarthTube = state->dataEarthTube->EarthTubeSys(1);
    thisEarthTube.totNodes = 3;
    thisEarthTube.aCoeff.resize(thisEarthTube.totNodes);
    thisEarthTube.bCoeff.resize(thisEarthTube.totNodes);
    thisEarthTube.cCoeff0.resize(thisEarthTube.totNodes);
    thisEarthTube.cPrime0.resize(thisEarthTube.totNodes);

    // Test 1
    thisEarthTube.aCoeff[0] = 0.0;
    thisEarthTube.bCoeff[0] = 2.0;
    thisEarthTube.cCoeff0[0] = -1.0;
    thisEarthTube.aCoeff[1] = -1.0;
    thisEarthTube.bCoeff[1] = 2.0;
    thisEarthTube.cCoeff0[1] = -1.0;
    thisEarthTube.aCoeff[2] = -1.0;
    thisEarthTube.bCoeff[2] = 2.0;
    thisEarthTube.cCoeff0[2] = 0.0;
    Real64 expectedResult0 = -0.5;
    Real64 expectedResult1 = -0.6666667;
    Real64 expectedResult2 = 0.0;
    Real64 diffTol = 0.0001;

    // Run the test and check the results
    thisEarthTube.initCPrime0();
    EXPECT_NEAR(expectedResult0, thisEarthTube.cPrime0[0], diffTol);
    EXPECT_NEAR(expectedResult1, thisEarthTube.cPrime0[1], diffTol);
    EXPECT_NEAR(expectedResult2, thisEarthTube.cPrime0[2], diffTol);

    // Test 2
    thisEarthTube.aCoeff[0] = 0.0;
    thisEarthTube.bCoeff[0] = 1.0;
    thisEarthTube.cCoeff0[0] = -2.0;
    thisEarthTube.aCoeff[1] = -1.5;
    thisEarthTube.bCoeff[1] = 4.0;
    thisEarthTube.cCoeff0[1] = -1.5;
    thisEarthTube.aCoeff[2] = -1.5;
    thisEarthTube.bCoeff[2] = 3.0;
    thisEarthTube.cCoeff0[2] = 0.0;
    expectedResult0 = -2.0;
    expectedResult1 = -1.5;
    expectedResult2 = 0.0;

    // Run the test and check the results
    thisEarthTube.initCPrime0();
    EXPECT_NEAR(expectedResult0, thisEarthTube.cPrime0[0], diffTol);
    EXPECT_NEAR(expectedResult1, thisEarthTube.cPrime0[1], diffTol);
    EXPECT_NEAR(expectedResult2, thisEarthTube.cPrime0[2], diffTol);
}

TEST_F(EnergyPlusFixture, EarthTube_calcUndisturbedGroundTemperatureTest)
{
    int TotEarthTube = 1;
    state->dataEarthTube->EarthTubeSys.allocate(TotEarthTube);
    auto &thisEarthTube = state->dataEarthTube->EarthTubeSys(1);

    // Test 1
    thisEarthTube.AverSoilSurTemp = 12.0;
    thisEarthTube.ApmlSoilSurTemp = 6.0;
    thisEarthTube.SoilThermDiff = 0.05;
    state->dataEnvrn->DayOfYear = 23;
    thisEarthTube.SoilSurPhaseConst = 2.0;
    Real64 depth = 3.0;
    Real64 expectedResult = 10.9032;
    Real64 diffTol = 0.0001;

    Real64 calculatedResult = thisEarthTube.calcUndisturbedGroundTemperature(*state, depth);
    EXPECT_NEAR(calculatedResult, expectedResult, diffTol);

    // Test 2
    thisEarthTube.AverSoilSurTemp = 10.0;
    thisEarthTube.ApmlSoilSurTemp = 5.0;
    thisEarthTube.SoilThermDiff = 0.08;
    state->dataEnvrn->DayOfYear = 234;
    thisEarthTube.SoilSurPhaseConst = 3.0;
    depth = 2.0;
    expectedResult = 12.5532;

    calculatedResult = thisEarthTube.calcUndisturbedGroundTemperature(*state, depth);
    EXPECT_NEAR(calculatedResult, expectedResult, diffTol);
}

TEST_F(EnergyPlusFixture, EarthTube_VerticalNTUTest)
{
    // Test for #12029: OverallHeatTransCoef is per unit length of pipe (W/m-K), so NTU = U*L/(mdot*cp) for any pipe radius.
    // An extra 2*Pi*r1 in NTU makes it too small for r1 < 1/(2*Pi) = 0.159 m and too large for bigger pipes, so check one radius on each side.
    struct TestCase
    {
        Real64 r1;         // inner pipe radius (m)
        Real64 pipeLength; // pipe length (m)
        Real64 flowRate;   // air volume flow rate (m3/s), low enough for laminar flow (Re < 2300)
    };
    constexpr std::array<TestCase, 2> testCases = {{{0.05, 10.0, 0.002}, {0.25, 50.0, 0.01}}};

    Real64 constexpr outTdb = 30.0;
    Real64 constexpr groundTemp = 10.0;
    state->dataEnvrn->OutDryBulbTemp = outTdb;
    state->dataEnvrn->OutHumRat = 0.005;
    state->dataEnvrn->OutBaroPress = 101325.0;

    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MAT = 22.0;

    // One node on each side of the earth tube node. There is no conduction between the nodes and airFlowCoeff is zero,
    // so the earth tube node stays at groundTemp and the outlet air temperature depends only on the effectiveness.
    state->dataEarthTube->EarthTubePars.allocate(1);
    state->dataEarthTube->EarthTubePars(1).numNodesAbove = 1;
    state->dataEarthTube->EarthTubePars(1).numNodesBelow = 1;
    state->dataEarthTube->EarthTubeSys.allocate(1);
    auto &thisEarthTube = state->dataEarthTube->EarthTubeSys(1);
    thisEarthTube.ZonePtr = 1;
    thisEarthTube.availSched = Sched::GetScheduleAlwaysOn(*state);
    thisEarthTube.FanType = Ventilation::Natural;
    thisEarthTube.MinTemperature = -100.0;
    thisEarthTube.MaxTemperature = 100.0;
    thisEarthTube.ConstantTermCoef = 1.0;
    thisEarthTube.ModelType = EarthTubeModelType::Vertical;
    thisEarthTube.vertParametersPtr = 1;
    thisEarthTube.r2 = 0.005;
    thisEarthTube.r3 = 0.0;
    thisEarthTube.PipeThermCond = 0.4;
    thisEarthTube.airFlowCoeff = 0.0;
    thisEarthTube.totNodes = 3;
    thisEarthTube.aCoeff.assign(3, 0.0);
    thisEarthTube.bCoeff.assign(3, 1.0);
    thisEarthTube.cCoeff.assign(3, 0.0);
    thisEarthTube.dCoeff.assign(3, 0.0);
    thisEarthTube.cPrime.assign(3, 0.0);
    thisEarthTube.dPrime.assign(3, 0.0);
    thisEarthTube.cPrime0.assign(3, 0.0);
    thisEarthTube.tLast.assign(3, groundTemp);
    thisEarthTube.tCurrent.assign(3, groundTemp);

    Real64 const airDensity = Psychrometrics::PsyRhoAirFnPbTdbW(*state, state->dataEnvrn->OutBaroPress, outTdb, state->dataEnvrn->OutHumRat);
    Real64 const airSpecHeat = Psychrometrics::PsyCpAirFnW(state->dataEnvrn->OutHumRat);
    Real64 constexpr airThermCond = 0.02442 + 0.6992 * outTdb / 10000.0;
    Real64 constexpr nusseltLaminar = 3.66;

    for (auto const &testCase : testCases) {
        thisEarthTube.r1 = testCase.r1;
        thisEarthTube.PipeLength = testCase.pipeLength;
        thisEarthTube.DesignLevel = testCase.flowRate;

        // Resistances of one meter of pipe (m-K/W): convection, Rc = 1/(2*Pi*r1*h) with h = Nu*k/(2*r1), and conduction in the pipe wall
        Real64 const resConv = 1.0 / (Constant::Pi * nusseltLaminar * airThermCond);
        Real64 const resPipe = std::log((testCase.r1 + thisEarthTube.r2) / testCase.r1) / (2.0 * Constant::Pi * thisEarthTube.PipeThermCond);
        Real64 const heatTransCoefPerLength = 1.0 / (resConv + resPipe);
        Real64 const expectedNTU = heatTransCoefPerLength * testCase.pipeLength / (testCase.flowRate * airDensity * airSpecHeat);

        CalcEarthTube(*state);

        EXPECT_NEAR(thisEarthTube.tCurrent[1], groundTemp, 1.0e-10);
        Real64 const effectiveness = (outTdb - thisEarthTube.InsideAirTemp) / (outTdb - groundTemp);
        EXPECT_NEAR(-std::log(1.0 - effectiveness), expectedNTU, 1.0e-8) << "r1 = " << testCase.r1;
    }
}

class EarthTubeFixture : public EnergyPlusFixture
{
protected:
    void SetUp() override
    {
        EnergyPlusFixture::SetUp();
        ASSERT_TRUE(process_idf(delimited_string({
            "ZoneEarthtube:Parameters, Shared, 3, 3, 1, 1, 8;",
            "ZoneEarthtube, ZONE 1, Constant-1.0, 0.5, -100, 100, 0, Intake, 100, 0.5,",
            "  0.25, 0.01, 100, 50, 3, HeavyAndSaturated, 10, 0, 0, 1, 0, 0, 0, Vertical, Shared;",
            "ZoneEarthtube, ZONE 2, Constant-1.0, 0.5, -100, 100, 0, Intake, 100, 0.5,",
            "  0.125, 0.01, 100, 50, 3, HeavyAndSaturated, 10, 0, 0, 1, 0, 0, 0, Vertical, Shared;",
            "ZoneEarthtube, ZONE 3, Constant-1.0, 0.5, -100, 100, 0, Intake, 100, 0.5,",
            "  0.25, 0.01, 100, 50, 3, HeavyAndSaturated, 10, 0, 0, 1, 0, 0, 0, Basic;",
        })));
        state->init_state(*state);
        state->dataGlobal->NumOfZones = 3;
        state->dataGlobal->TimeStepZone = 0.25;
        state->dataGlobal->HourOfDay = 1;
        state->dataGlobal->BeginEnvrnFlag = true;
        state->dataEnvrn->OutDryBulbTemp = 30.0;
        state->dataEnvrn->OutHumRat = 0.005;
        state->dataEnvrn->OutBaroPress = 101325.0;
        state->dataEnvrn->WindSpeed = 2.0;
        state->dataHeatBal->Zone.allocate(3);
        state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(3);
        for (int i = 1; i <= 3; ++i) {
            state->dataHeatBal->Zone(i).Name = "ZONE " + std::to_string(i);
            state->dataZoneTempPredictorCorrector->zoneHeatBalance(i).MAT = 20.0;
        }
        bool errorsFound = false;
        GetEarthTube(*state, errorsFound);
        ASSERT_FALSE(errorsFound);
        initEarthTubeVertical(*state);
    }
};

TEST_F(EarthTubeFixture, VerticalSolutionSpaceWidth)
{
    // Both tubes use a width of eight radii. The node height is four radii and the length is 100 m.
    // The air flow coefficient is the timestep (s) divided by the heat capacity of the soil node (J/K).
    Real64 constexpr volumetricHeatCapacity = 2.42 * Constant::rSecsInDay / 0.0781056; // J/(m3 K) for HeavyAndSaturated
    auto const &tubes = state->dataEarthTube->EarthTubeSys;
    EXPECT_NEAR(900.0 / (volumetricHeatCapacity * 1.0 * 2.0 * 100.0), tubes(1).airFlowCoeff, 1.0e-14);
    EXPECT_NEAR(900.0 / (volumetricHeatCapacity * 0.5 * 1.0 * 100.0), tubes(2).airFlowCoeff, 1.0e-14);
}

TEST_F(EarthTubeFixture, EquivalentAirFlows)
{
    // Compare two ways of supplying 0.5 m3/s at the same timestep, including the soil response.
    CalcEarthTube(*state);
    auto &tubes = state->dataEarthTube->EarthTubeSys;
    std::array<Real64, 3> const outletTemps = {tubes(1).AirTemp, tubes(2).AirTemp, tubes(3).AirTemp};
    Real64 const nodeTemp = tubes(1).tCurrent[3];
    auto *halfSchedule = Sched::AddScheduleConstant(*state, "Half Flow", 0.5);
    for (auto &tube : tubes) {
        tube.DesignLevel = 2.0;
        tube.availSched = halfSchedule;
        // 0.1 + 0.01 * 10 K + 0.05 * 2 m/s + 0.05 * (2 m/s)^2 = 0.5
        tube.ConstantTermCoef = 0.1;
        tube.TemperatureTermCoef = 0.01;
        tube.VelocityTermCoef = 0.05;
        tube.VelocitySQTermCoef = 0.05;
    }
    CalcEarthTube(*state);

    Real64 const density = Psychrometrics::PsyRhoAirFnPbTdbW(*state, 101325.0, 30.0, 0.005);
    for (int i = 1; i <= 3; ++i) {
        EXPECT_NEAR(0.5 * density, state->dataZoneTempPredictorCorrector->zoneHeatBalance(i).EAMFL, 1.0e-12);
        EXPECT_NEAR(100.0, tubes(i).FanPower, 1.0e-10);
        EXPECT_NEAR(outletTemps[i - 1], tubes(i).AirTemp, 1.0e-10);
    }
    EXPECT_NEAR(nodeTemp, tubes(1).tCurrent[3], 1.0e-10);
}

TEST_F(EarthTubeFixture, NonpositiveFlowModifier)
{
    auto &tubes = state->dataEarthTube->EarthTubeSys;
    tubes(1).ConstantTermCoef = 0.0;
    tubes(2).ConstantTermCoef = -0.5;
    CalcEarthTube(*state);

    // With uniform 10 C soil, no air flow means no heat exchange with the soil.
    for (int i = 1; i <= 2; ++i) {
        EXPECT_EQ(0.0, state->dataZoneTempPredictorCorrector->zoneHeatBalance(i).EAMFL);
        EXPECT_EQ(0.0, tubes(i).FanPower);
        EXPECT_EQ(state->dataEnvrn->OutDryBulbTemp, tubes(i).InsideAirTemp);
        EXPECT_NEAR(10.0, tubes(i).tCurrent[3], 1.0e-10);
    }
}

} // namespace EnergyPlus
