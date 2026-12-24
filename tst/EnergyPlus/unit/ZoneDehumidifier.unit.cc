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

// EnergyPlus::ZoneHVAC:Dehumidifier:DX Unit Tests

// Google Test Headers
#include <gtest/gtest.h>

// EnergyPlus Headers
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataEnvironment.hh>
#include <EnergyPlus/DataHVACGlobals.hh>
#include <EnergyPlus/DataHeatBalance.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/DataZoneEnergyDemands.hh>
#include <EnergyPlus/DataZoneEquipment.hh>
#include <EnergyPlus/HeatBalanceManager.hh>
#include <EnergyPlus/Psychrometrics.hh>
#include <EnergyPlus/ZoneDehumidifier.hh>
#include <EnergyPlus/ZoneTempPredictorCorrector.hh>

#include "Fixtures/EnergyPlusFixture.hh"

using namespace EnergyPlus;

namespace EnergyPlus {

namespace {

    // A zone with a ZoneHVAC:Dehumidifier:DX whose performance doesn't depend on the inlet air conditions
    std::vector<std::string> zoneDehumidifierIdfObjects(std::string const &ratedWaterRemoval)
    {
        return {
            "Zone,",
            "  Living_Unit1,             !- Name",
            "  0,                        !- Direction of Relative North {deg}",
            "  0,                        !- X Origin {m}",
            "  0,                        !- Y Origin {m}",
            "  0,                        !- Z Origin {m}",
            "  1,                        !- Type",
            "  1,                        !- Multiplier",
            "  autocalculate,            !- Ceiling Height {m}",
            "  autocalculate;            !- Volume {m3}",

            "ZoneHVAC:Dehumidifier:DX,",
            "  North Zone Dehumidifier,  !- Name",
            "  ,                         !- Availability Schedule Name",
            "  Zone3DehumidifierInlet,   !- Air Inlet Node Name",
            "  Dehumidifier Outlet Node, !- Air Outlet Node Name",
            "  " + ratedWaterRemoval + ",                    !- Rated Water Removal {L/day}",
            "  3.412,                    !- Rated Energy Factor {L/kWh}",
            "  0.12036,                  !- Rated Air Flow Rate {m3/s}",
            "  ZoneDehumidWaterRemoval,  !- Water Removal Curve Name",
            "  ZoneDehumidEnergyFactor,  !- Energy Factor Curve Name",
            "  ZoneDehumidPLFFPLR,       !- Part Load Fraction Correlation Curve Name",
            "  10.0,                     !- Minimum Dry-Bulb Temperature for Dehumidifier Operation {C}",
            "  32.0,                     !- Maximum Dry-Bulb Temperature for Dehumidifier Operation {C}",
            "  0.0;                      !- Off-Cycle Parasitic Electric Load {W}",

            "Curve:Biquadratic,",
            "  ZoneDehumidWaterRemoval,  !- Name",
            "  1.0,                      !- Coefficient1 Constant",
            "  0.0,                      !- Coefficient2 x",
            "  0.0,                      !- Coefficient3 x**2",
            "  0.0,                      !- Coefficient4 y",
            "  0.0,                      !- Coefficient5 y**2",
            "  0.0,                      !- Coefficient6 x*y",
            "  0.0,                      !- Minimum Value of x",
            "  100.0,                    !- Maximum Value of x",
            "  0.0,                      !- Minimum Value of y",
            "  100.0;                    !- Maximum Value of y",

            "Curve:Biquadratic,",
            "  ZoneDehumidEnergyFactor,  !- Name",
            "  1.0,                      !- Coefficient1 Constant",
            "  0.0,                      !- Coefficient2 x",
            "  0.0,                      !- Coefficient3 x**2",
            "  0.0,                      !- Coefficient4 y",
            "  0.0,                      !- Coefficient5 y**2",
            "  0.0,                      !- Coefficient6 x*y",
            "  0.0,                      !- Minimum Value of x",
            "  100.0,                    !- Maximum Value of x",
            "  0.0,                      !- Minimum Value of y",
            "  100.0;                    !- Maximum Value of y",

            "Curve:Quadratic,",
            "  ZoneDehumidPLFFPLR,       !- Name",
            "  1.0,                      !- Coefficient1 Constant",
            "  0.0,                      !- Coefficient2 x",
            "  0.0,                      !- Coefficient3 x**2",
            "  0.0,                      !- Minimum Value of x",
            "  1.0;                      !- Maximum Value of x",
        };
    }

} // namespace

TEST_F(EnergyPlusFixture, ZoneDehumidifierDX_MissingHumidistatSevere)
{
    std::string const idf_objects = delimited_string({
        "Zone,",
        "  Living_Unit1,             !- Name",
        "  0,                        !- Direction of Relative North {deg}",
        "  0,                        !- X Origin {m}",
        "  0,                        !- Y Origin {m}",
        "  0,                        !- Z Origin {m}",
        "  1,                        !- Type",
        "  1,                        !- Multiplier",
        "  autocalculate,            !- Ceiling Height {m}",
        "  autocalculate;            !- Volume {m3}",

        "ZoneHVAC:Dehumidifier:DX,",
        "  North Zone Dehumidifier,  !- Name",
        "  ,                         !- Availability Schedule Name",
        "  Zone3DehumidifierInlet,   !- Air Inlet Node Name",
        "  Dehumidifier Outlet Node, !- Air Outlet Node Name",
        "  50.16,                    !- Rated Water Removal {L/day}",
        "  3.412,                    !- Rated Energy Factor {L/kWh}",
        "  0.12036,                  !- Rated Air Flow Rate {m3/s}",
        "  ZoneDehumidWaterRemoval,  !- Water Removal Curve Name",
        "  ZoneDehumidEnergyFactor,  !- Energy Factor Curve Name",
        "  ZoneDehumidPLFFPLR,       !- Part Load Fraction Correlation Curve Name",
        "  10.0,                     !- Minimum Dry-Bulb Temperature for Dehumidifier Operation {C}",
        "  32.0,                     !- Maximum Dry-Bulb Temperature for Dehumidifier Operation {C}",
        "  0.0;                      !- Off-Cycle Parasitic Electric Load {W}",

        "Curve:Biquadratic,",
        "  ZoneDehumidWaterRemoval,  !- Name",
        "  1.0,                      !- Coefficient1 Constant",
        "  0.0,                      !- Coefficient2 x",
        "  0.0,                      !- Coefficient3 x**2",
        "  0.0,                      !- Coefficient4 y",
        "  0.0,                      !- Coefficient5 y**2",
        "  0.0,                      !- Coefficient6 x*y",
        "  0.0,                      !- Minimum Value of x",
        "  100.0,                    !- Maximum Value of x",
        "  0.0,                      !- Minimum Value of y",
        "  100.0;                    !- Maximum Value of y",

        "Curve:Biquadratic,",
        "  ZoneDehumidEnergyFactor,  !- Name",
        "  1.0,                      !- Coefficient1 Constant",
        "  0.0,                      !- Coefficient2 x",
        "  0.0,                      !- Coefficient3 x**2",
        "  0.0,                      !- Coefficient4 y",
        "  0.0,                      !- Coefficient5 y**2",
        "  0.0,                      !- Coefficient6 x*y",
        "  0.0,                      !- Minimum Value of x",
        "  100.0,                    !- Maximum Value of x",
        "  0.0,                      !- Minimum Value of y",
        "  100.0;                    !- Maximum Value of y",

        "Curve:Quadratic,",
        "  ZoneDehumidPLFFPLR,       !- Name",
        "  1.0,                      !- Coefficient1 Constant",
        "  0.0,                      !- Coefficient2 x",
        "  0.0,                      !- Coefficient3 x**2",
        "  0.0,                      !- Minimum Value of x",
        "  1.0;                      !- Maximum Value of x",
    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    bool errorsFound = false;
    HeatBalanceManager::GetZoneData(*state, errorsFound);
    ASSERT_FALSE(errorsFound);
    ASSERT_EQ(1, state->dataGlobal->NumOfZones);

    ZoneDehumidifier::GetZoneDehumidifierInput(*state);
    ASSERT_EQ(1u, state->dataZoneDehumidifier->ZoneDehumid.size());

    state->dataEnvrn->StdBaroPress = DataEnvironment::StdPressureSeaLevel;
    state->dataGlobal->BeginEnvrnFlag = false;
    state->dataGlobal->DoingInputProcessing = false;
    state->dataHVACGlobal->DoSetPointTest = true;
    state->dataHVACGlobal->SetPointErrorFlag = false;
    ASSERT_EQ(0, state->dataHeatBal->Zone(1).humidityControlZoneIndex);

    ZoneDehumidifier::InitZoneDehumidifier(*state, 1, 1);

    EXPECT_TRUE(state->dataHVACGlobal->SetPointErrorFlag);
    EXPECT_TRUE(compare_err_stream_substring("Missing ZoneControl:Humidistat for", false));
    EXPECT_TRUE(compare_err_stream_substring("ZoneHVAC:Dehumidifier:DX: NORTH ZONE DEHUMIDIFIER", false));
    EXPECT_TRUE(compare_err_stream_substring("Zone: LIVING_UNIT1", true));
}

TEST_F(EnergyPlusFixture, ZoneDehumidifierDX_AdjustRHSetPointRequiresLastSequentialLoad)
{
    // The relative humidity setpoint is only re-evaluated at the end-of-time-step air temperature when the dehumidifier is simulated after
    // all other zone equipment with the SequentialLoad scheme
    ASSERT_TRUE(process_idf(delimited_string(zoneDehumidifierIdfObjects("50.16"))));
    state->init_state(*state);

    bool errorsFound = false;
    HeatBalanceManager::GetZoneData(*state, errorsFound);
    ASSERT_FALSE(errorsFound);
    ZoneDehumidifier::GetZoneDehumidifierInput(*state);
    ASSERT_EQ(1u, state->dataZoneDehumidifier->ZoneDehumid.size());
    auto &dehumid = state->dataZoneDehumidifier->ZoneDehumid(1);

    state->dataZoneEquip->ZoneEquipConfig.allocate(1);
    state->dataZoneEquip->ZoneEquipConfig(1).EquipListIndex = 1;
    state->dataZoneEquip->ZoneEquipList.allocate(1);
    auto &equipList = state->dataZoneEquip->ZoneEquipList(1);
    equipList.Name = "LIVING_UNIT1 EQUIPMENT";
    equipList.LoadDistScheme = DataZoneEquipment::LoadDist::Sequential;
    equipList.NumOfEquipTypes = 3;
    equipList.EquipTypeName.allocate(3);
    equipList.EquipType.allocate(3);
    equipList.EquipName.allocate(3);
    equipList.CoolingPriority.allocate(3);
    equipList.HeatingPriority.allocate(3);
    equipList.EquipTypeName(1) = "ZoneHVAC:Baseboard:Convective:Electric";
    equipList.EquipType(1) = DataZoneEquipment::ZoneEquipType::BaseboardConvectiveElectric;
    equipList.EquipName(1) = "BASEBOARD";
    equipList.EquipTypeName(2) = "ZoneHVAC:Dehumidifier:DX";
    equipList.EquipType(2) = DataZoneEquipment::ZoneEquipType::DehumidifierDX;
    equipList.EquipName(2) = "NORTH ZONE DEHUMIDIFIER";
    equipList.EquipTypeName(3) = "Fan:ZoneExhaust";
    equipList.EquipType(3) = DataZoneEquipment::ZoneEquipType::ExhaustFan;
    equipList.EquipName(3) = "EXHAUST FAN";
    for (int i = 1; i <= 3; ++i) {
        equipList.CoolingPriority(i) = i;
        equipList.HeatingPriority(i) = i;
    }
    state->dataZoneEquip->ZoneEquipInputsFilled = true;
    has_err_output(true); // clear any messages from the input processing

    // The exhaust fan has no sensible output to the zone, so the dehumidifier is effectively last
    ZoneDehumidifier::InitZoneDehumidifier(*state, 1, 1);
    EXPECT_TRUE(dehumid.ZoneEquipmentListChecked);
    EXPECT_TRUE(dehumid.AdjustRHSetPoint);
    EXPECT_FALSE(has_err_output(true));

    // The baseboard is simulated after the dehumidifier for heating
    equipList.HeatingPriority(1) = 3;
    equipList.HeatingPriority(3) = 1;
    dehumid.ZoneEquipmentListChecked = false;
    ZoneDehumidifier::InitZoneDehumidifier(*state, 1, 1);
    EXPECT_FALSE(dehumid.AdjustRHSetPoint);
    EXPECT_TRUE(compare_err_stream(delimited_string({
        "   ** Warning ** ZoneHVAC:Dehumidifier:DX = NORTH ZONE DEHUMIDIFIER:",
        "   **   ~~~   ** Zone dehumidifiers should be simulated last, after all other zone equipment.",
        "   **   ~~~   ** Poor humidity control may result because ZoneHVAC:Baseboard:Convective:Electric = BASEBOARD has a higher Cooling or "
        "Heating sequence number in the ZoneHVAC:EquipmentList.",
    })));

    // The sensible output of the zone equipment simulated so far is only known with the SequentialLoad scheme
    equipList.HeatingPriority(1) = 1;
    equipList.HeatingPriority(3) = 3;
    equipList.LoadDistScheme = DataZoneEquipment::LoadDist::Uniform;
    dehumid.ZoneEquipmentListChecked = false;
    ZoneDehumidifier::InitZoneDehumidifier(*state, 1, 1);
    EXPECT_FALSE(dehumid.AdjustRHSetPoint);
    EXPECT_TRUE(compare_err_stream(delimited_string({
        "   ** Warning ** ZoneHVAC:Dehumidifier:DX = NORTH ZONE DEHUMIDIFIER:",
        "   **   ~~~   ** ZoneHVAC:EquipmentList = LIVING_UNIT1 EQUIPMENT does not use the SequentialLoad Load Distribution Scheme.",
        "   **   ~~~   ** The relative humidity setpoint will be evaluated at the previous time step's zone air temperature, so poor humidity "
        "control may result.",
    })));
}

TEST_F(EnergyPlusFixture, ZoneDehumidifierDX_RHSetPointAtEndOfTimeStep)
{
    // The predictor converts the relative humidity setpoint to a humidity ratio at the previous time step's air temperature. When the
    // dehumidifier is simulated last, it re-evaluates the setpoint at the end-of-time-step air temperature implied by the sensible output of
    // the other zone equipment so that the zone relative humidity is at the setpoint at the end of the time step.
    ASSERT_TRUE(process_idf(delimited_string(zoneDehumidifierIdfObjects("200.0"))));
    state->init_state(*state);

    bool errorsFound = false;
    HeatBalanceManager::GetZoneData(*state, errorsFound);
    ASSERT_FALSE(errorsFound);
    ZoneDehumidifier::GetZoneDehumidifierInput(*state);
    state->dataZoneDehumidifier->GetInputFlag = false;
    auto &dehumid = state->dataZoneDehumidifier->ZoneDehumid(1);
    dehumid.ZoneEquipmentListChecked = true; // the zone equipment list checks are tested above
    dehumid.AdjustRHSetPoint = true;

    int constexpr zoneNum = 1;
    Real64 constexpr baroPress = 101325.0;
    state->dataGlobal->BeginEnvrnFlag = true;
    state->dataEnvrn->StdBaroPress = baroPress;
    state->dataEnvrn->OutBaroPress = baroPress;
    state->dataHVACGlobal->TimeStepSysSec = Constant::rSecsInHour;
    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::ThirdOrder;

    constexpr Real64 zoneTemp = 24.0;
    Real64 const zoneHumRat = Psychrometrics::PsyWFnTdbRhPb(*state, zoneTemp, 0.52, baroPress);
    auto &inletNode = state->dataLoopNodes->Node(dehumid.AirInletNodeNum);
    inletNode.Temp = zoneTemp;
    inletNode.HumRat = zoneHumRat;

    // Heat and moisture balance coefficients from the predictor. Without any system output, the zone air would heat up to 26.3 C.
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    auto &zoneHB = state->dataZoneTempPredictorCorrector->zoneHeatBalance(zoneNum);
    zoneHB.ZT = zoneTemp;
    zoneHB.ZTM = {zoneTemp, zoneTemp, zoneTemp, zoneTemp};
    zoneHB.AirPowerCap = 500.0;
    zoneHB.TempDepCoef = 300.0;
    zoneHB.TempIndCoef = 10000.0;
    zoneHB.AirMoistCap = 0.15;
    zoneHB.MoistDepCoef = 0.03;
    zoneHB.MoistIndCoef = 0.0006;
    zoneHB.WPrevZoneTSTemp = {zoneHumRat, zoneHumRat, zoneHumRat, zoneHumRat};
    zoneHB.dehumidSetPointRH = 50.0;
    zoneHB.dehumidSetPointW = Psychrometrics::PsyWFnTdbRhPb(*state, zoneTemp, 0.5, baroPress);
    zoneHB.dehumidSupplyFrac = 1.0;
    Real64 const loadAtPrevTemp = zoneHB.calcMoistLoadToSetPoint(*state, zoneHB.dehumidSetPointW);
    ASSERT_LT(loadAtPrevTemp, 0.0);

    // Zone relative humidity at the end of the time step [%]
    auto endRH = [&](Real64 const endTemp, Real64 const moistLoad) {
        Real64 const endHumRat = (zoneHB.MoistIndCoef + moistLoad + zoneHB.AirMoistCap * (11.0 / 6.0) * zoneHumRat) /
                                 ((11.0 / 6.0) * zoneHB.AirMoistCap + zoneHB.MoistDepCoef);
        return 100.0 * Psychrometrics::PsyRhFnTdbWPb(*state, endTemp, endHumRat, baroPress);
    };

    // Other zone equipment simulated before the dehumidifier provided 4000 W of sensible cooling
    constexpr Real64 sysSensOutput = -4000.0;
    state->dataZoneEnergyDemand->ZoneSysEnergyDemand.allocate(1);
    auto &energyDemand = state->dataZoneEnergyDemand->ZoneSysEnergyDemand(zoneNum);
    energyDemand.OutputRequiredToHeatingSP = -3000.0;
    energyDemand.UnadjRemainingOutputReqToHeatSP = energyDemand.OutputRequiredToHeatingSP - sysSensOutput;
    Real64 const endTemp = zoneHB.solveAirTemp(*state, zoneHB.TempDepCoef, zoneHB.TempIndCoef + sysSensOutput);
    EXPECT_LT(endTemp, zoneTemp - 0.5);
    Real64 const loadAtEndTemp = zoneHB.calcMoistLoadToSetPoint(*state, Psychrometrics::PsyWFnTdbRhPb(*state, endTemp, 0.5, baroPress));

    state->dataZoneEnergyDemand->ZoneSysMoistureDemand.allocate(1);
    auto &moistDemand = state->dataZoneEnergyDemand->ZoneSysMoistureDemand(zoneNum);
    moistDemand.RemainingOutputReqToDehumidSP = loadAtPrevTemp;
    moistDemand.UnadjRemainingOutputReqToDehumidSP = loadAtPrevTemp;

    Real64 QSensOut = 0.0;
    Real64 QLatOut = 0.0;
    int compIndex = 0;
    ZoneDehumidifier::SimZoneDehumidifier(*state, "NORTH ZONE DEHUMIDIFIER", zoneNum, false, QSensOut, QLatOut, compIndex);
    EXPECT_EQ(1, compIndex);
    EXPECT_GT(dehumid.DehumidPLR, 0.0);
    EXPECT_LT(dehumid.DehumidPLR, 1.0);
    EXPECT_GT(QSensOut, 0.0);
    EXPECT_NEAR(loadAtEndTemp, QLatOut, 1.0e-10);
    EXPECT_NEAR(50.0, endRH(endTemp, QLatOut), 1.0e-6);

    // Without the adjustment, the zone air would be too humid at the end of the time step
    dehumid.AdjustRHSetPoint = false;
    ZoneDehumidifier::SimZoneDehumidifier(*state, "NORTH ZONE DEHUMIDIFIER", zoneNum, false, QSensOut, QLatOut, compIndex);
    EXPECT_NEAR(loadAtPrevTemp, QLatOut, 1.0e-10);
    EXPECT_GT(endRH(endTemp, QLatOut), 52.0);
    dehumid.AdjustRHSetPoint = true;

    // The adjustment is scaled by any sequential load fraction
    moistDemand.RemainingOutputReqToDehumidSP = 0.5 * loadAtPrevTemp;
    ZoneDehumidifier::SimZoneDehumidifier(*state, "NORTH ZONE DEHUMIDIFIER", zoneNum, false, QSensOut, QLatOut, compIndex);
    EXPECT_NEAR(0.5 * loadAtEndTemp, QLatOut, 1.0e-10);
    moistDemand.RemainingOutputReqToDehumidSP = loadAtPrevTemp;

    // Zone multipliers are applied to the zone loads and system output
    state->dataHeatBal->Zone(zoneNum).Multiplier = 2;
    energyDemand.OutputRequiredToHeatingSP *= 2.0;
    energyDemand.UnadjRemainingOutputReqToHeatSP *= 2.0;
    moistDemand.RemainingOutputReqToDehumidSP *= 2.0;
    moistDemand.UnadjRemainingOutputReqToDehumidSP *= 2.0;
    ZoneDehumidifier::SimZoneDehumidifier(*state, "NORTH ZONE DEHUMIDIFIER", zoneNum, false, QSensOut, QLatOut, compIndex);
    EXPECT_NEAR(2.0 * loadAtEndTemp, QLatOut, 1.0e-10);
    EXPECT_NEAR(50.0, endRH(endTemp, QLatOut / 2.0), 1.0e-6);
    state->dataHeatBal->Zone(zoneNum).Multiplier = 1;
    energyDemand.OutputRequiredToHeatingSP /= 2.0;
    energyDemand.UnadjRemainingOutputReqToHeatSP /= 2.0;
    moistDemand.RemainingOutputReqToDehumidSP /= 2.0;
    moistDemand.UnadjRemainingOutputReqToDehumidSP /= 2.0;

    // With the RoomAirflowNetwork model, only a fraction of the zone equipment output reaches the control node, and the predictor's loads
    // were divided by that fraction
    constexpr Real64 supplyFrac = 0.5;
    zoneHB.dehumidSupplyFrac = supplyFrac;
    moistDemand.RemainingOutputReqToDehumidSP = loadAtPrevTemp / supplyFrac;
    moistDemand.UnadjRemainingOutputReqToDehumidSP = loadAtPrevTemp / supplyFrac;
    Real64 const nodeEndTemp = zoneHB.solveAirTemp(*state, zoneHB.TempDepCoef, zoneHB.TempIndCoef + sysSensOutput * supplyFrac);
    ZoneDehumidifier::SimZoneDehumidifier(*state, "NORTH ZONE DEHUMIDIFIER", zoneNum, false, QSensOut, QLatOut, compIndex);
    EXPECT_NEAR(50.0, endRH(nodeEndTemp, QLatOut * supplyFrac), 1.0e-6);

    // Nothing to re-evaluate without a relative humidity setpoint (e.g., dew-point setpoints)
    zoneHB.dehumidSupplyFrac = 1.0;
    zoneHB.dehumidSetPointRH = 0.0;
    moistDemand.RemainingOutputReqToDehumidSP = loadAtPrevTemp;
    moistDemand.UnadjRemainingOutputReqToDehumidSP = loadAtPrevTemp;
    ZoneDehumidifier::SimZoneDehumidifier(*state, "NORTH ZONE DEHUMIDIFIER", zoneNum, false, QSensOut, QLatOut, compIndex);
    EXPECT_NEAR(loadAtPrevTemp, QLatOut, 1.0e-10);
}

} // namespace EnergyPlus
