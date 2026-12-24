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

// EnergyPlus::ZoneTempPredictorCorrector Unit Tests

// Google Test Headers
#include <gtest/gtest.h>

#include "Fixtures/EnergyPlusFixture.hh"

// EnergyPlus Headers
#include <AirflowNetwork/Solver.hpp>
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataDefineEquip.hh>
#include <EnergyPlus/DataEnvironment.hh>
#include <EnergyPlus/DataHVACGlobals.hh>
#include <EnergyPlus/DataHeatBalFanSys.hh>
#include <EnergyPlus/DataHeatBalSurface.hh>
#include <EnergyPlus/DataHeatBalance.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/DataRoomAirModel.hh>
#include <EnergyPlus/DataSizing.hh>
#include <EnergyPlus/DataSurfaces.hh>
#include <EnergyPlus/DataZoneControls.hh>
#include <EnergyPlus/DataZoneEnergyDemands.hh>
#include <EnergyPlus/DataZoneEquipment.hh>
#include <EnergyPlus/HeatBalanceManager.hh>
#include <EnergyPlus/HybridModel.hh>
#include <EnergyPlus/OutputReportPredefined.hh>
#include <EnergyPlus/PoweredInductionUnits.hh>
#include <EnergyPlus/ScheduleManager.hh>
#include <EnergyPlus/SimulationManager.hh>
#include <EnergyPlus/UtilityRoutines.hh>
#include <EnergyPlus/WeatherManager.hh>
#include <EnergyPlus/ZonePlenum.hh>
#include <EnergyPlus/ZoneTempPredictorCorrector.hh>

using namespace EnergyPlus;
using namespace EnergyPlus::DataHeatBalance;
using namespace EnergyPlus::DataHeatBalFanSys;
using namespace DataStringGlobals;
using namespace EnergyPlus::DataZoneControls;
using namespace EnergyPlus::DataZoneEquipment;
using namespace EnergyPlus::DataZoneEnergyDemands;
using namespace EnergyPlus::DataSizing;
using namespace EnergyPlus::HeatBalanceManager;
using namespace EnergyPlus::ZonePlenum;
using namespace EnergyPlus::ZoneTempPredictorCorrector;
using namespace EnergyPlus::DataSurfaces;
using namespace EnergyPlus::DataEnvironment;
using namespace EnergyPlus::Psychrometrics;
using namespace EnergyPlus::RoomAir;
using namespace EnergyPlus::HybridModel;
using namespace SimulationManager;

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_CorrectZoneHumRatTest)
{

    state->dataHVACGlobal->TimeStepSys = 15.0 / 60.0; // System timestep in hours
    state->dataHVACGlobal->TimeStepSysSec = state->dataHVACGlobal->TimeStepSys * Constant::rSecsInHour;

    state->init_state(*state);

    state->dataZoneEquip->ZoneEquipConfig.allocate(1);
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneName = "Zone 1";

    state->dataZoneEquip->ZoneEquipConfig(1).NumInletNodes = 2;
    state->dataZoneEquip->ZoneEquipConfig(1).InletNode.allocate(2);
    state->dataZoneEquip->ZoneEquipConfig(1).InletNode(1) = 1;
    state->dataZoneEquip->ZoneEquipConfig(1).InletNode(2) = 2;
    state->dataZoneEquip->ZoneEquipConfig(1).NumExhaustNodes = 1;
    state->dataZoneEquip->ZoneEquipConfig(1).ExhaustNode.allocate(1);
    state->dataZoneEquip->ZoneEquipConfig(1).ExhaustNode(1) = 3;
    state->dataZoneEquip->ZoneEquipConfig(1).NumReturnNodes = 1;
    state->dataZoneEquip->ZoneEquipConfig(1).ReturnNode.allocate(1);
    state->dataZoneEquip->ZoneEquipConfig(1).ReturnNode(1) = 4;
    state->dataZoneEquip->ZoneEquipConfig(1).FixedReturnFlow.allocate(1);

    state->dataLoopNodes->Node.allocate(5);

    state->dataHeatBal->Zone.allocate(1);
    state->dataHeatBal->Zone(1).Name = state->dataZoneEquip->ZoneEquipConfig(1).ZoneName;
    state->dataSize->ZoneEqSizing.allocate(1);
    state->dataSize->CurZoneEqNum = 1;
    state->dataHeatBal->Zone(1).Multiplier = 1.0;
    state->dataHeatBal->Zone(1).Volume = 1000.0;
    state->dataHeatBal->Zone(1).SystemZoneNodeNumber = 5;
    state->dataHeatBal->Zone(1).ZoneVolCapMultpMoist = 1.0;
    state->dataHeatBalFanSys->SumLatentHTRadSys.allocate(1);
    state->dataHeatBalFanSys->SumLatentHTRadSys(1) = 0.0;
    state->dataHeatBalFanSys->SumLatentPool.allocate(1);
    state->dataHeatBalFanSys->SumLatentPool(1) = 0.0;
    state->dataEnvrn->OutBaroPress = 101325.0;
    state->dataZoneTempPredictorCorrector->spaceHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    auto &thisZoneHB = state->dataZoneTempPredictorCorrector->zoneHeatBalance(1);
    thisZoneHB.ZT = 24.0;

    state->dataHeatBal->space.allocate(1);
    state->dataHeatBal->spaceIntGainDevices.allocate(1);
    state->dataHeatBal->Zone(1).spaceIndexes.emplace_back(1);
    state->dataHeatBal->space(1).HTSurfaceFirst = 1;
    state->dataHeatBal->space(1).HTSurfaceLast = 2;
    state->dataSurface->Surface.allocate(2);

    state->dataZonePlenum->NumZoneReturnPlenums = 0;
    state->dataZonePlenum->NumZoneSupplyPlenums = 0;

    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::EulerMethod;

    state->dataRoomAir->AirModel.allocate(1);
    state->dataHeatBal->ZoneIntGain.allocate(1);

    // Case 1 - All flows at the same humrat
    thisZoneHB.W1 = 0.008;
    state->dataLoopNodes->Node(1).MassFlowRate = 0.01; // Zone inlet node 1
    state->dataLoopNodes->Node(1).HumRat = 0.008;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.02; // Zone inlet node 2
    state->dataLoopNodes->Node(2).HumRat = 0.008;
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneExhBalanced = 0.0;
    state->dataLoopNodes->Node(3).MassFlowRate = 0.00; // Zone exhaust node 1
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneExh = state->dataLoopNodes->Node(3).MassFlowRate;
    state->dataLoopNodes->Node(3).HumRat = thisZoneHB.W1;
    state->dataLoopNodes->Node(4).MassFlowRate = 0.03; // Zone return node
    state->dataLoopNodes->Node(4).HumRat = 0.000;
    state->dataLoopNodes->Node(5).HumRat = 0.000;
    thisZoneHB.airHumRat = 0.008;
    thisZoneHB.OAMFL = 0.0;
    thisZoneHB.VAMFL = 0.0;
    thisZoneHB.EAMFL = 0.0;
    thisZoneHB.EAMFLxHumRat = 0.0;
    thisZoneHB.CTMFL = 0.0;
    state->dataEnvrn->OutHumRat = 0.008;
    thisZoneHB.MixingMassFlowXHumRat = 0.0;
    thisZoneHB.MixingMassFlowZone = 0.0;
    thisZoneHB.MDotOA = 0.0;

    thisZoneHB.correctHumRat(*state, 1);
    EXPECT_NEAR(0.008, state->dataLoopNodes->Node(5).HumRat, 0.00001);

    // Case 2 - Unbalanced exhaust flow
    thisZoneHB.W1 = 0.008;
    state->dataLoopNodes->Node(1).MassFlowRate = 0.01; // Zone inlet node 1
    state->dataLoopNodes->Node(1).HumRat = 0.008;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.02; // Zone inlet node 2
    state->dataLoopNodes->Node(2).HumRat = 0.008;
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneExhBalanced = 0.0;
    state->dataLoopNodes->Node(3).MassFlowRate = 0.02; // Zone exhaust node 1
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneExh = state->dataLoopNodes->Node(3).MassFlowRate;
    state->dataLoopNodes->Node(3).HumRat = thisZoneHB.W1;
    state->dataLoopNodes->Node(4).MassFlowRate = 0.01; // Zone return node
    state->dataLoopNodes->Node(4).HumRat = thisZoneHB.W1;
    state->dataLoopNodes->Node(5).HumRat = 0.000;
    thisZoneHB.airHumRat = 0.008;
    thisZoneHB.OAMFL = 0.0;
    thisZoneHB.VAMFL = 0.0;
    thisZoneHB.EAMFL = 0.0;
    thisZoneHB.EAMFLxHumRat = 0.0;
    thisZoneHB.CTMFL = 0.0;
    state->dataEnvrn->OutHumRat = 0.004;
    thisZoneHB.MixingMassFlowXHumRat = 0.0;
    thisZoneHB.MixingMassFlowZone = 0.0;
    thisZoneHB.MDotOA = 0.0;

    thisZoneHB.correctHumRat(*state, 1);
    EXPECT_NEAR(0.008, state->dataLoopNodes->Node(5).HumRat, 0.00001);

    // Case 3 - Balanced exhaust flow with proper source flow from mixing
    thisZoneHB.W1 = 0.008;
    state->dataLoopNodes->Node(1).MassFlowRate = 0.01; // Zone inlet node 1
    state->dataLoopNodes->Node(1).HumRat = 0.008;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.02; // Zone inlet node 2
    state->dataLoopNodes->Node(2).HumRat = 0.008;
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneExhBalanced = 0.02;
    state->dataLoopNodes->Node(3).MassFlowRate = 0.02; // Zone exhaust node 1
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneExh = state->dataLoopNodes->Node(3).MassFlowRate;
    state->dataLoopNodes->Node(3).HumRat = thisZoneHB.W1;
    state->dataLoopNodes->Node(4).MassFlowRate = 0.03; // Zone return node
    state->dataLoopNodes->Node(4).HumRat = thisZoneHB.W1;
    state->dataLoopNodes->Node(5).HumRat = 0.000;
    thisZoneHB.airHumRat = 0.008;
    thisZoneHB.OAMFL = 0.0;
    thisZoneHB.VAMFL = 0.0;
    thisZoneHB.EAMFL = 0.0;
    thisZoneHB.EAMFLxHumRat = 0.0;
    thisZoneHB.CTMFL = 0.0;
    state->dataEnvrn->OutHumRat = 0.004;
    thisZoneHB.MixingMassFlowXHumRat = 0.02 * 0.008;
    thisZoneHB.MixingMassFlowZone = 0.02;
    thisZoneHB.MDotOA = 0.0;

    thisZoneHB.correctHumRat(*state, 1);
    EXPECT_NEAR(0.008, state->dataLoopNodes->Node(5).HumRat, 0.00001);

    // Case 4 - Balanced exhaust flow without source flow from mixing
    thisZoneHB.W1 = 0.008;
    state->dataLoopNodes->Node(1).MassFlowRate = 0.01; // Zone inlet node 1
    state->dataLoopNodes->Node(1).HumRat = 0.008;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.02; // Zone inlet node 2
    state->dataLoopNodes->Node(2).HumRat = 0.008;
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneExhBalanced = 0.02;
    state->dataLoopNodes->Node(3).MassFlowRate = 0.02; // Zone exhaust node 1
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneExh = state->dataLoopNodes->Node(3).MassFlowRate;
    state->dataLoopNodes->Node(3).HumRat = thisZoneHB.W1;
    state->dataLoopNodes->Node(4).MassFlowRate = 0.01; // Zone return node
    state->dataLoopNodes->Node(4).HumRat = thisZoneHB.W1;
    state->dataLoopNodes->Node(5).HumRat = 0.000;
    thisZoneHB.airHumRat = 0.008;
    thisZoneHB.OAMFL = 0.0;
    thisZoneHB.VAMFL = 0.0;
    thisZoneHB.EAMFL = 0.0;
    thisZoneHB.EAMFLxHumRat = 0.0;
    thisZoneHB.CTMFL = 0.0;
    state->dataEnvrn->OutHumRat = 0.004;
    thisZoneHB.MixingMassFlowXHumRat = 0.0;
    thisZoneHB.MixingMassFlowZone = 0.0;
    thisZoneHB.MDotOA = 0.0;

    thisZoneHB.correctHumRat(*state, 1);
    EXPECT_NEAR(0.008, state->dataLoopNodes->Node(5).HumRat, 0.00001);

    // Add a section to check #6119 by L. Gu on 5/16/17
    thisZoneHB.correctHumRat(*state, 1);
    EXPECT_NEAR(0.008, state->dataLoopNodes->Node(5).HumRat, 0.00001);

    // Issue 6233
    state->dataHeatBal->Zone(1).IsControlled = true;
    thisZoneHB.correctHumRat(*state, 1);
    EXPECT_NEAR(0.008, state->dataLoopNodes->Node(5).HumRat, 0.00001);
}

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_ReportingTest)
{
    // AUTHOR: R. Raustad, FSEC
    // DATE WRITTEN: Aug 2015

    std::string const idf_objects = delimited_string({
        "Zone,",
        "  Core_top,             !- Name",
        "  0.0000,                  !- Direction of Relative North {deg}",
        "  0.0000,                  !- X Origin {m}",
        "  0.0000,                  !- Y Origin {m}",
        "  0.0000,                  !- Z Origin {m}",
        "  1,                       !- Type",
        "  1,                       !- Multiplier",
        "  ,                        !- Ceiling Height {m}",
        "  ,                        !- Volume {m3}",
        "  autocalculate,           !- Floor Area {m2}",
        "  ,                        !- Zone Inside Convection Algorithm",
        "  ,                        !- Zone Outside Convection Algorithm",
        "  Yes;                     !- Part of Total Floor Area",
        " ",
        "ZoneControl:Thermostat,",
        "  Core_top Thermostat,     !- Name",
        "  Core_top,                !- Zone or ZoneList Name",
        "  Single Heating Control Type Sched,  !- Control Type Schedule Name",
        "  ,                        !- Temperature Difference Between Cutout And Setpoint",
        "  ThermostatSetpoint:SingleHeating,  !- Control 1 Object Type",
        "  Core_top HeatSPSched;    !- Control 1 Name",
        " ",
        "ZoneControl:Humidistat,",
        "  Core_top Humidistat,     !- Name",
        "  Core_top,                !- Zone Name",
        "  Humidification Seasonal Dew-Point Temperature Sch,    !- Humidifying Setpoint Schedule Name",
        "  Dehumidification Seasonal Dew-Point Temperature Sch,  !- Dehumidifying Setpoint Schedule Name",
        "  Dewpoint;                                             !- Control Variable",
        " ",
        "ZoneControl:Humidistat,",
        "  Core_bottom Humidistat,     !- Name",
        "  Core_bottom,                !- Zone Name",
        "  Humidification Seasonal Dew-Point Temperature Sch,    !- Humidifying Setpoint Schedule Name",
        "  Dehumidification Seasonal Dew-Point Temperature Sch,  !- Dehumidifying Setpoint Schedule Name",
        "  Dewpoint;                                             !- Control Variable",
        " ",
        "ZoneControl:Humidistat,",
        "  Core_middle Humidistat,     !- Name",
        "  Core_middle,                !- Zone Name",
        "  Humidification Seasonal Dew-Point Temperature Sch,    !- Humidifying Setpoint Schedule Name",
        "  Dehumidification Seasonal Dew-Point Temperature Sch,  !- Dehumidifying Setpoint Schedule Name",
        "  Dewpoint;                                             !- Control Variable",
        " ",
        "ZoneControl:Humidistat,",
        "  Core_basement Humidistat,     !- Name",
        "  Core_basement,                !- Zone Name",
        "  Humidification Seasonal Dew-Point Temperature Sch,    !- Humidifying Setpoint Schedule Name",
        "  Dehumidification Seasonal Dew-Point Temperature Sch,  !- Dehumidifying Setpoint Schedule Name",
        "  Dewpoint;                                             !- Control Variable",
        " ",
        "Schedule:Constant,",
        "  Dehumidification Seasonal Dew-Point Temperature Sch,,14.0;",
        " ",
        "Schedule:Constant,",
        "  Humidification Seasonal Dew-Point Temperature Sch,,10.0;",
        " ",
        "Schedule:Compact,",
        "  Single Heating Control Type Sched,  !- Name",
        "  Control Type,            !- Schedule Type Limits Name",
        "  Through: 12/31,          !- Field 1",
        "  For: AllDays,            !- Field 2",
        "  Until: 24:00,1;          !- Field 3",
        " ",
        "ThermostatSetpoint:SingleHeating,",
        "  Core_top HeatSPSched,    !- Name",
        "  SNGL_HTGSETP_SCH;        !- Heating Setpoint Temperature Schedule Name",
        " ",
        "Schedule:Compact,",
        "  SNGL_HTGSETP_SCH,        !- Name",
        "  Temperature,             !- Schedule Type Limits Name",
        "  Through: 12/31,          !- Field 1",
        "  For: AllDays,            !- Field 2",
        "  Until: 24:00,15.0;       !- Field 3",
        " ",
        "Zone,",
        "  Core_middle,             !- Name",
        "  0.0000,                  !- Direction of Relative North {deg}",
        "  0.0000,                  !- X Origin {m}",
        "  0.0000,                  !- Y Origin {m}",
        "  0.0000,                  !- Z Origin {m}",
        "  1,                       !- Type",
        "  1,                       !- Multiplier",
        "  ,                        !- Ceiling Height {m}",
        "  ,                        !- Volume {m3}",
        "  autocalculate,           !- Floor Area {m2}",
        "  ,                        !- Zone Inside Convection Algorithm",
        "  ,                        !- Zone Outside Convection Algorithm",
        "  Yes;                     !- Part of Total Floor Area",
        " ",
        "ZoneControl:Thermostat,",
        "  Core_middle Thermostat,  !- Name",
        "  Core_middle,             !- Zone or ZoneList Name",
        "  Single Cooling Control Type Sched,  !- Control Type Schedule Name",
        "  ,                        !- Temperature Difference Between Cutout And Setpoint",
        "  ThermostatSetpoint:SingleCooling,  !- Control 1 Object Type",
        "  Core_middle CoolSPSched; !- Control 1 Name",
        " ",
        "Schedule:Compact,",
        "  Single Cooling Control Type Sched,  !- Name",
        "  Control Type,            !- Schedule Type Limits Name",
        "  Through: 12/31,          !- Field 1",
        "  For: AllDays,            !- Field 2",
        "  Until: 24:00,2;          !- Field 3",
        " ",
        "ThermostatSetpoint:SingleCooling,",
        "  Core_middle CoolSPSched, !- Name",
        "  SNGL_CLGSETP_SCH;        !- Cooling Setpoint Temperature Schedule Name",
        " ",
        "Schedule:Compact,",
        "  SNGL_CLGSETP_SCH,        !- Name",
        "  Temperature,             !- Schedule Type Limits Name",
        "  Through: 12/31,          !- Field 1",
        "  For: AllDays,            !- Field 2",
        "  Until: 24:00,24.0;       !- Field 3",
        " ",
        "Zone,",
        "  Core_basement,             !- Name",
        "  0.0000,                  !- Direction of Relative North {deg}",
        "  0.0000,                  !- X Origin {m}",
        "  0.0000,                  !- Y Origin {m}",
        "  0.0000,                  !- Z Origin {m}",
        "  1,                       !- Type",
        "  1,                       !- Multiplier",
        "  ,                        !- Ceiling Height {m}",
        "  ,                        !- Volume {m3}",
        "  autocalculate,           !- Floor Area {m2}",
        "  ,                        !- Zone Inside Convection Algorithm",
        "  ,                        !- Zone Outside Convection Algorithm",
        "  Yes;                     !- Part of Total Floor Area",
        " ",
        "ZoneControl:Thermostat,",
        "  Core_basement Thermostat,  !- Name",
        "  Core_basement,             !- Zone or ZoneList Name",
        "  Single Cooling Heating Control Type Sched,  !- Control Type Schedule Name",
        "  ,                          !- Temperature Difference Between Cutout And Setpoint",
        "  ThermostatSetpoint:SingleHeatingOrCooling,  !- Control 1 Object Type",
        "  Core_basement CoolHeatSPSched; !- Control 1 Name",
        " ",
        "Schedule:Compact,",
        "  Single Cooling Heating Control Type Sched,  !- Name",
        "  Control Type,            !- Schedule Type Limits Name",
        "  Through: 12/31,          !- Field 1",
        "  For: AllDays,            !- Field 2",
        "  Until: 24:00,3;          !- Field 3",
        " ",
        "ThermostatSetpoint:SingleHeatingOrCooling,",
        "  Core_basement CoolHeatSPSched, !- Name",
        "  CLGHTGSETP_SCH;             !- Heating Setpoint Temperature Schedule Name",
        " ",
        "Zone,",
        "  Core_bottom,             !- Name",
        "  0.0000,                  !- Direction of Relative North {deg}",
        "  0.0000,                  !- X Origin {m}",
        "  0.0000,                  !- Y Origin {m}",
        "  0.0000,                  !- Z Origin {m}",
        "  1,                       !- Type",
        "  1,                       !- Multiplier",
        "  ,                        !- Ceiling Height {m}",
        "  ,                        !- Volume {m3}",
        "  autocalculate,           !- Floor Area {m2}",
        "  ,                        !- Zone Inside Convection Algorithm",
        "  ,                        !- Zone Outside Convection Algorithm",
        "  Yes;                     !- Part of Total Floor Area",
        " ",
        "ZoneControl:Thermostat,",
        "  Core_bottom Thermostat,  !- Name",
        "  Core_bottom,             !- Zone or ZoneList Name",
        "  Dual Zone Control Type Sched,  !- Control Type Schedule Name",
        "  ,                        !- Temperature Difference Between Cutout And Setpoint",
        "  ThermostatSetpoint:DualSetpoint,  !- Control 1 Object Type",
        "  Core_bottom DualSPSched; !- Control 1 Name",
        " ",
        "Schedule:Compact,",
        "  Dual Zone Control Type Sched,  !- Name",
        "  Control Type,            !- Schedule Type Limits Name",
        "  Through: 12/31,          !- Field 1",
        "  For: AllDays,            !- Field 2",
        "  Until: 24:00,4;          !- Field 3",
        " ",
        "ThermostatSetpoint:DualSetpoint,",
        "  Core_bottom DualSPSched, !- Name",
        "  HTGSETP_SCH,             !- Heating Setpoint Temperature Schedule Name",
        "  CLGSETP_SCH;             !- Cooling Setpoint Temperature Schedule Name",
        " ",
        "Schedule:Compact,",
        "  CLGSETP_SCH,             !- Name",
        "  Temperature,             !- Schedule Type Limits Name",
        "  Through: 12/31,          !- Field 1",
        "  For: AllDays,            !- Field 2",
        "  Until: 24:00,24.0;       !- Field 3",
        " ",
        "Schedule:Compact,",
        "  HTGSETP_SCH,             !- Name",
        "  Temperature,             !- Schedule Type Limits Name",
        "  Through: 12/31,          !- Field 1",
        "  For: AllDays,            !- Field 2",
        "  Until: 24:00,15.0;       !- Field 3",
        " ",
        "Schedule:Compact,",
        "  CLGHTGSETP_SCH,          !- Name",
        "  Temperature,             !- Schedule Type Limits Name",
        "  Through: 12/31,          !- Field 1",
        "  For: AllDays,            !- Field 2",
        "  Until: 24:00,24.0;       !- Field 3",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    state->dataGlobal->TimeStepsInHour = 1;    // must initialize this to get schedules initialized
    state->dataGlobal->MinutesInTimeStep = 60; // must initialize this to get schedules initialized
    state->dataEnvrn->OutBaroPress = 101325.0;
    state->dataHVACGlobal->TimeStepSysSec = 6;
    state->init_state(*state);

    bool ErrorsFound(false); // If errors detected in input

    GetZoneData(*state, ErrorsFound);
    ASSERT_FALSE(ErrorsFound);

    int HeatZoneNum(1);
    int CoolZoneNum(2);
    int CoolHeatZoneNum(3);
    int DualZoneNum(4);

    GetZoneAirSetPoints(*state);

    state->dataZoneEnergyDemand->DeadBandOrSetback.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataZoneEnergyDemand->CurDeadBandOrSetback.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataHeatBalFanSys->TempControlType.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataHeatBalFanSys->TempControlTypeRpt.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataZoneEnergyDemand->ZoneSysEnergyDemand.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataHeatBalFanSys->zoneTstatSetpts.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataZoneEnergyDemand->Setback.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(state->dataGlobal->NumOfZones);
    state->dataZoneTempPredictorCorrector->spaceHeatBalance.allocate(state->dataGlobal->NumOfZones);

    state->dataHeatBalFanSys->LoadCorrectionFactor.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataHeatBalFanSys->LoadCorrectionFactor(HeatZoneNum) = 1.0;
    state->dataHeatBalFanSys->LoadCorrectionFactor(CoolZoneNum) = 1.0;
    state->dataHeatBalFanSys->LoadCorrectionFactor(CoolHeatZoneNum) = 1.0;
    state->dataHeatBalFanSys->LoadCorrectionFactor(DualZoneNum) = 1.0;

    state->dataHeatBalFanSys->SumLatentHTRadSys.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataHeatBalFanSys->SumLatentHTRadSys(HeatZoneNum) = 0.0;
    state->dataHeatBalFanSys->SumLatentHTRadSys(CoolZoneNum) = 0.0;
    state->dataHeatBalFanSys->SumLatentHTRadSys(CoolHeatZoneNum) = 0.0;
    state->dataHeatBalFanSys->SumLatentHTRadSys(DualZoneNum) = 0.0;

    state->dataHeatBalFanSys->SumLatentPool.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataHeatBalFanSys->SumLatentPool(HeatZoneNum) = 0.0;
    state->dataHeatBalFanSys->SumLatentPool(CoolZoneNum) = 0.0;
    state->dataHeatBalFanSys->SumLatentPool(CoolHeatZoneNum) = 0.0;
    state->dataHeatBalFanSys->SumLatentPool(DualZoneNum) = 0.0;

    state->dataZoneEnergyDemand->ZoneSysMoistureDemand.allocate(state->dataZoneCtrls->NumTempControlledZones);

    state->dataRoomAir->AirModel.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataRoomAir->AirModel(HeatZoneNum).AirModel = RoomAirModel::Mixing;
    state->dataRoomAir->AirModel(CoolZoneNum).AirModel = RoomAirModel::Mixing;
    state->dataRoomAir->AirModel(CoolHeatZoneNum).AirModel = RoomAirModel::Mixing;
    state->dataRoomAir->AirModel(DualZoneNum).AirModel = RoomAirModel::Mixing;

    // The following parameters describe the setpoint types in TempControlType(ActualZoneNum)
    //	extern int const SingleHeatingSetPoint; = 1
    //	extern int const SingleCoolingSetPoint; = 2
    //	extern int const SingleHeatCoolSetPoint; = 3
    //	extern int const DualHeatCool; = 4
    state->dataZoneCtrls->TempControlledZone(HeatZoneNum).setptTypeSched->currentVal = (int)HVAC::SetptType::SingleHeat;
    state->dataZoneCtrls->TempControlledZone(CoolZoneNum).setptTypeSched->currentVal = (int)HVAC::SetptType::SingleCool;
    state->dataZoneCtrls->TempControlledZone(CoolHeatZoneNum).setptTypeSched->currentVal = (int)HVAC::SetptType::SingleHeatCool;
    state->dataZoneCtrls->TempControlledZone(DualZoneNum).setptTypeSched->currentVal = (int)HVAC::SetptType::Uncontrolled;

    state->dataZoneEnergyDemand->ZoneSysEnergyDemand(DualZoneNum).TotalOutputRequired =
        0.0; // no load and no thermostat since control type is set to 0 above
    CalcZoneAirTempSetPoints(*state);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(DualZoneNum).calcPredictedSystemLoad(*state, 1.0, DualZoneNum);

    EXPECT_EQ(
        0.0,
        state->dataHeatBalFanSys->zoneTstatSetpts(DualZoneNum).setpt); // Set point initialized to 0 and never set since thermostat control type = 0

    state->dataZoneCtrls->TempControlledZone(DualZoneNum).setptTypeSched->currentVal =
        (int)HVAC::SetptType::DualHeatCool; // reset Tstat control schedule to dual thermostat control

    // set up a back calculated load
    // for the first few, TempIndZnLd() = 0.0
    // LoadToHeatingSetPoint = ( TempDepZnLd( ZoneNum ) * ( TempZoneThermostatSetPoint( ZoneNum ) ) - TempIndZnLd( ZoneNum ) );
    // LoadToCoolingSetPoint = ( TempDepZnLd( ZoneNum ) * ( TempZoneThermostatSetPoint( ZoneNum ) ) - TempIndZnLd( ZoneNum ) );
    state->dataZoneCtrls->TempControlledZone(HeatZoneNum).setpts[(int)HVAC::SetptType::SingleHeat].heatSetptSched->currentVal = 20.0;
    state->dataZoneEnergyDemand->ZoneSysEnergyDemand(HeatZoneNum).TotalOutputRequired = -1000.0; // cooling load
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(HeatZoneNum).tempDepLoad =
        state->dataZoneEnergyDemand->ZoneSysEnergyDemand(HeatZoneNum).TotalOutputRequired /
        state->dataZoneCtrls->TempControlledZone(HeatZoneNum).setpts[(int)HVAC::SetptType::SingleHeat].heatSetptSched->currentVal;

    CalcZoneAirTempSetPoints(*state);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(HeatZoneNum).calcPredictedSystemLoad(*state, 1.0, HeatZoneNum);

    EXPECT_EQ(20.0, state->dataHeatBalFanSys->zoneTstatSetpts(HeatZoneNum).setpt);
    EXPECT_EQ(-1000.0,
              state->dataZoneEnergyDemand->ZoneSysEnergyDemand(HeatZoneNum)
                  .TotalOutputRequired); // TotalOutputRequired gets updated in CalcPredictedSystemLoad based on the load
    EXPECT_TRUE(state->dataZoneEnergyDemand->CurDeadBandOrSetback(HeatZoneNum)); // Tstat should show there is no load on a single heating SP

    state->dataZoneCtrls->TempControlledZone(HeatZoneNum).setpts[(int)HVAC::SetptType::SingleHeat].heatSetptSched->currentVal = 21.0;
    state->dataZoneEnergyDemand->ZoneSysEnergyDemand(HeatZoneNum).TotalOutputRequired = 1000.0; // heating load
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(HeatZoneNum).tempDepLoad =
        state->dataZoneEnergyDemand->ZoneSysEnergyDemand(HeatZoneNum).TotalOutputRequired /
        state->dataZoneCtrls->TempControlledZone(HeatZoneNum).setpts[(int)HVAC::SetptType::SingleHeat].heatSetptSched->currentVal;

    state->dataZoneCtrls->TempControlledZone(CoolZoneNum).setpts[(int)HVAC::SetptType::SingleCool].coolSetptSched->currentVal = 23.0;
    state->dataZoneEnergyDemand->ZoneSysEnergyDemand(CoolZoneNum).TotalOutputRequired = -3000.0; // cooling load
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(CoolZoneNum).tempDepLoad =
        state->dataZoneEnergyDemand->ZoneSysEnergyDemand(CoolZoneNum).TotalOutputRequired /
        state->dataZoneCtrls->TempControlledZone(CoolZoneNum).setpts[(int)HVAC::SetptType::SingleCool].coolSetptSched->currentVal;

    state->dataZoneCtrls->TempControlledZone(CoolHeatZoneNum).setpts[(int)HVAC::SetptType::SingleHeatCool].heatSetptSched->currentVal = 22.0;
    state->dataZoneEnergyDemand->ZoneSysEnergyDemand(CoolHeatZoneNum).TotalOutputRequired = -4000.0; // cooling load
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(CoolHeatZoneNum).tempDepLoad =
        state->dataZoneEnergyDemand->ZoneSysEnergyDemand(CoolHeatZoneNum).TotalOutputRequired /
        state->dataZoneCtrls->TempControlledZone(CoolHeatZoneNum).setpts[(int)HVAC::SetptType::SingleHeatCool].heatSetptSched->currentVal;

    state->dataZoneCtrls->TempControlledZone(DualZoneNum).setpts[(int)HVAC::SetptType::DualHeatCool].coolSetptSched->currentVal = 24.0;
    state->dataZoneCtrls->TempControlledZone(DualZoneNum).setpts[(int)HVAC::SetptType::DualHeatCool].heatSetptSched->currentVal = 20.0;
    state->dataZoneEnergyDemand->ZoneSysEnergyDemand(DualZoneNum).TotalOutputRequired = 2500.0; // heating load
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(DualZoneNum).tempDepLoad =
        state->dataZoneEnergyDemand->ZoneSysEnergyDemand(DualZoneNum).TotalOutputRequired /
        state->dataZoneCtrls->TempControlledZone(DualZoneNum).setpts[(int)HVAC::SetptType::DualHeatCool].heatSetptSched->currentVal;

    CalcZoneAirTempSetPoints(*state);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(HeatZoneNum).calcPredictedSystemLoad(*state, 1.0, HeatZoneNum);

    EXPECT_EQ(21.0, state->dataHeatBalFanSys->zoneTstatSetpts(HeatZoneNum).setpt);
    EXPECT_FALSE(state->dataZoneEnergyDemand->CurDeadBandOrSetback(HeatZoneNum)); // Tstat should show there is load on a single heating SP
    EXPECT_EQ(1000.0,
              state->dataZoneEnergyDemand->ZoneSysEnergyDemand(HeatZoneNum)
                  .TotalOutputRequired); // TotalOutputRequired gets updated in CalcPredictedSystemLoad based on the load

    state->dataZoneTempPredictorCorrector->zoneHeatBalance(CoolZoneNum).calcPredictedSystemLoad(*state, 1.0, CoolZoneNum);

    EXPECT_EQ(23.0, state->dataHeatBalFanSys->zoneTstatSetpts(CoolZoneNum).setpt);
    EXPECT_FALSE(state->dataZoneEnergyDemand->CurDeadBandOrSetback(CoolZoneNum)); // Tstat should show there is load on a single cooling SP
    EXPECT_EQ(-3000.0,
              state->dataZoneEnergyDemand->ZoneSysEnergyDemand(CoolZoneNum)
                  .TotalOutputRequired); // TotalOutputRequired gets updated in CalcPredictedSystemLoad based on the load

    state->dataZoneTempPredictorCorrector->zoneHeatBalance(CoolHeatZoneNum).calcPredictedSystemLoad(*state, 1.0, CoolHeatZoneNum);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(CoolHeatZoneNum).calcPredictedHumidityRatio(*state, 1.0, CoolHeatZoneNum);

    ASSERT_EQ(22.0, state->dataHeatBalFanSys->zoneTstatSetpts(CoolHeatZoneNum).setpt);
    ASSERT_EQ(10.0, state->dataZoneCtrls->HumidityControlZone(CoolHeatZoneNum).humidifyingSched->getCurrentVal());
    ASSERT_EQ(14.0, state->dataZoneCtrls->HumidityControlZone(CoolHeatZoneNum).dehumidifyingSched->getCurrentVal());
    EXPECT_NEAR(-357.443,
                state->dataZoneEnergyDemand->ZoneSysMoistureDemand(CoolHeatZoneNum).OutputRequiredToDehumidifyingSP,
                0.001); // calculated based on 14 deg. C dew-point temperature
    EXPECT_FALSE(
        state->dataZoneEnergyDemand->CurDeadBandOrSetback(CoolHeatZoneNum)); // Tstat should show there is load on a single heating or cooling SP
    EXPECT_EQ(-4000.0,
              state->dataZoneEnergyDemand->ZoneSysEnergyDemand(CoolHeatZoneNum)
                  .TotalOutputRequired); // TotalOutputRequired gets updated in CalcPredictedSystemLoad based on the load

    state->dataZoneTempPredictorCorrector->zoneHeatBalance(DualZoneNum).calcPredictedSystemLoad(*state, 1.0, DualZoneNum);

    EXPECT_EQ(20.0, state->dataHeatBalFanSys->zoneTstatSetpts(DualZoneNum).setpt);
    EXPECT_FALSE(state->dataZoneEnergyDemand->CurDeadBandOrSetback(DualZoneNum)); // Tstat should show there is load on a dual SP
    EXPECT_EQ(2500.0,
              state->dataZoneEnergyDemand->ZoneSysEnergyDemand(DualZoneNum)
                  .TotalOutputRequired); // TotalOutputRequired gets updated in CalcPredictedSystemLoad based on the load

    state->dataZoneCtrls->TempControlledZone(DualZoneNum).setpts[(int)HVAC::SetptType::DualHeatCool].coolSetptSched->currentVal = 25.0;
    state->dataZoneEnergyDemand->ZoneSysEnergyDemand(DualZoneNum).TotalOutputRequired = 1000.0;
    // LoadToCoolingSetPoint = ( TempDepZnLd( ZoneNum ) * ( TempZoneThermostatSetPoint( ZoneNum ) ) - TempIndZnLd( ZoneNum ) );
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(DualZoneNum).tempDepLoad =
        state->dataZoneEnergyDemand->ZoneSysEnergyDemand(DualZoneNum).TotalOutputRequired /
        state->dataZoneCtrls->TempControlledZone(DualZoneNum).setpts[(int)HVAC::SetptType::DualHeatCool].coolSetptSched->currentVal;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(DualZoneNum).tempIndLoad = 3500.0; // results in a cooling load

    CalcZoneAirTempSetPoints(*state);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(DualZoneNum).calcPredictedSystemLoad(*state, 1.0, DualZoneNum);

    EXPECT_EQ(25.0, state->dataHeatBalFanSys->zoneTstatSetpts(DualZoneNum).setpt);
    EXPECT_FALSE(state->dataZoneEnergyDemand->CurDeadBandOrSetback(DualZoneNum)); // Tstat should show there is load on a dual SP
    EXPECT_EQ(-2500.0, state->dataZoneEnergyDemand->ZoneSysEnergyDemand(DualZoneNum).TotalOutputRequired); // should show a cooling load
}

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_AdaptiveThermostat)
{
    // AUTHOR: Xuan Luo
    // DATE WRITTEN: Jan 2017

    std::string const idf_objects = delimited_string({
        "Zone,",
        "  Core_top,                !- Name",
        "  0.0000,                  !- Direction of Relative North {deg}",
        "  0.0000,                  !- X Origin {m}",
        "  0.0000,                  !- Y Origin {m}",
        "  0.0000,                  !- Z Origin {m}",
        "  1,                       !- Type",
        "  1,                       !- Multiplier",
        "  ,                        !- Ceiling Height {m}",
        "  ,                        !- Volume {m3}",
        "  autocalculate,           !- Floor Area {m2}",
        "  ,                        !- Zone Inside Convection Algorithm",
        "  ,                        !- Zone Outside Convection Algorithm",
        "  Yes;                     !- Part of Total Floor Area",
        " ",
        "Zone,",
        "  Core_middle,             !- Name",
        "  0.0000,                  !- Direction of Relative North {deg}",
        "  0.0000,                  !- X Origin {m}",
        "  0.0000,                  !- Y Origin {m}",
        "  0.0000,                  !- Z Origin {m}",
        "  1,                       !- Type",
        "  1,                       !- Multiplier",
        "  ,                        !- Ceiling Height {m}",
        "  ,                        !- Volume {m3}",
        "  autocalculate,           !- Floor Area {m2}",
        "  ,                        !- Zone Inside Convection Algorithm",
        "  ,                        !- Zone Outside Convection Algorithm",
        "  Yes;                     !- Part of Total Floor Area",
        " ",
        "Zone,",
        "  Core_basement,             !- Name",
        "  0.0000,                  !- Direction of Relative North {deg}",
        "  0.0000,                  !- X Origin {m}",
        "  0.0000,                  !- Y Origin {m}",
        "  0.0000,                  !- Z Origin {m}",
        "  1,                       !- Type",
        "  1,                       !- Multiplier",
        "  ,                        !- Ceiling Height {m}",
        "  ,                        !- Volume {m3}",
        "  autocalculate,           !- Floor Area {m2}",
        "  ,                        !- Zone Inside Convection Algorithm",
        "  ,                        !- Zone Outside Convection Algorithm",
        "  Yes;                     !- Part of Total Floor Area",
        " ",
        "Zone,",
        "  Core_bottom,             !- Name",
        "  0.0000,                  !- Direction of Relative North {deg}",
        "  0.0000,                  !- X Origin {m}",
        "  0.0000,                  !- Y Origin {m}",
        "  0.0000,                  !- Z Origin {m}",
        "  1,                       !- Type",
        "  1,                       !- Multiplier",
        "  ,                        !- Ceiling Height {m}",
        "  ,                        !- Volume {m3}",
        "  autocalculate,           !- Floor Area {m2}",
        "  ,                        !- Zone Inside Convection Algorithm",
        "  ,                        !- Zone Outside Convection Algorithm",
        "  Yes;                     !- Part of Total Floor Area",
        " ",
        "ZoneControl:Thermostat,",
        "  Core_top Thermostat,                   !- Name",
        "  Core_top,                              !- Zone or ZoneList Name",
        "  Single Cooling Control Type Sched,     !- Control Type Schedule Name",
        "  ,                                      !- Temperature Difference Between Cutout And Setpoint",
        "  ThermostatSetpoint:SingleCooling,      !- Control 1 Object Type",
        "  Core_top CoolSPSched;                  !- Control 1 Name",
        " ",
        "ZoneControl:Thermostat:OperativeTemperature,",
        "  Core_top Thermostat,                   !- Thermostat Name",
        "  CONSTANT,                              !- Radiative Fraction Input Mode",
        "  0.0,                                   !- Fixed Radiative Fraction",
        "  ,                                      !- Radiative Fraction Schedule Name",
        "  AdaptiveASH55CentralLine;              !- Adaptive Comfort Model Type",
        " ",
        "ZoneControl:Thermostat,",
        "  Core_middle Thermostat,                !- Name",
        "  Core_middle,                           !- Zone or ZoneList Name",
        "  Single Cooling Control Type Sched,     !- Control Type Schedule Name",
        "  ,                                      !- Temperature Difference Between Cutout And Setpoint",
        "  ThermostatSetpoint:SingleCooling,      !- Control 1 Object Type",
        "  Core_middle CoolSPSched;               !- Control 1 Name",
        " ",
        "ZoneControl:Thermostat:OperativeTemperature,",
        "  Core_middle Thermostat,                !- Thermostat Name",
        "  CONSTANT,                              !- Radiative Fraction Input Mode",
        "  0.0,                                   !- Fixed Radiative Fraction",
        "  ,                                      !- Radiative Fraction Schedule Name",
        "  AdaptiveCEN15251CentralLine;           !- Adaptive Comfort Model Type",
        " ",
        "ZoneControl:Thermostat,",
        "  Core_basement Thermostat,                   !- Name",
        "  Core_basement,                              !- Zone or ZoneList Name",
        "  Single Cooling Heating Control Type Sched,  !- Control Type Schedule Name",
        "  ,                                           !- Temperature Difference Between Cutout And Setpoint",
        "  ThermostatSetpoint:SingleHeatingOrCooling,  !- Control 1 Object Type",
        "  Core_basement CoolHeatSPSched;              !- Control 1 Name",
        " ",
        "ZoneControl:Thermostat:OperativeTemperature,",
        "  Core_basement Thermostat,              !- Thermostat Name",
        "  CONSTANT,                              !- Radiative Fraction Input Mode",
        "  0.0,                                   !- Fixed Radiative Fraction",
        "  ,                                      !- Radiative Fraction Schedule Name",
        "  None;                                  !- Adaptive Comfort Model Type",
        " ",
        "ZoneControl:Thermostat,",
        "  Core_bottom Thermostat,                !- Name",
        "  Core_bottom,                           !- Zone or ZoneList Name",
        "  Dual Zone Control Type Sched,          !- Control Type Schedule Name",
        "  ,                                      !- Temperature Difference Between Cutout And Setpoint",
        "  ThermostatSetpoint:DualSetpoint,       !- Control 1 Object Type",
        "  Core_bottom DualSPSched;               !- Control 1 Name",
        " ",
        "ZoneControl:Thermostat:OperativeTemperature,",
        "  Core_bottom Thermostat,                !- Thermostat Name",
        "  CONSTANT,                              !- Radiative Fraction Input Mode",
        "  0.0,                                   !- Fixed Radiative Fraction",
        "  ,                                      !- Radiative Fraction Schedule Name",
        "  AdaptiveASH55CentralLine;              !- Adaptive Comfort Model Type",
        " ",
        "ThermostatSetpoint:SingleCooling,",
        "  Core_middle CoolSPSched,               !- Name",
        "  SNGL_CLGSETP_SCH;                      !- Cooling Setpoint Temperature Schedule Name",
        " ",
        "ThermostatSetpoint:SingleHeatingOrCooling,",
        "  Core_basement CoolHeatSPSched,         !- Name",
        "  CLGHTGSETP_SCH;                        !- Heating Setpoint Temperature Schedule Name",
        " ",
        "ThermostatSetpoint:DualSetpoint,",
        "  Core_bottom DualSPSched,               !- Name",
        "  HTGSETP_SCH,                           !- Heating Setpoint Temperature Schedule Name",
        "  CLGSETP_SCH;                           !- Cooling Setpoint Temperature Schedule Name",
        " ",
        "Schedule:Compact,",
        "  Single Cooling Control Type Sched,  !- Name",
        "  Control Type,                          !- Schedule Type Limits Name",
        "  Through: 12/31,                        !- Field 1",
        "  For: AllDays,                          !- Field 2",
        "  Until: 24:00,2;                        !- Field 3",
        " ",
        "Schedule:Compact,",
        "  SNGL_CLGSETP_SCH,                      !- Name",
        "  Temperature,                           !- Schedule Type Limits Name",
        "  Through: 12/31,                        !- Field 1",
        "  For: AllDays,                          !- Field 2",
        "  Until: 24:00,24.0;                     !- Field 3",
        " ",
        "Schedule:Compact,",
        "  Single Cooling Heating Control Type Sched,  !- Name",
        "  Control Type,                          !- Schedule Type Limits Name",
        "  Through: 12/31,                        !- Field 1",
        "  For: AllDays,                          !- Field 2",
        "  Until: 24:00,3;                        !- Field 3",
        " ",
        "Schedule:Compact,",
        "  Dual Zone Control Type Sched,          !- Name",
        "  Control Type,                          !- Schedule Type Limits Name",
        "  Through: 12/31,                        !- Field 1",
        "  For: AllDays,                          !- Field 2",
        "  Until: 24:00,4;                        !- Field 3",
        " ",
        "Schedule:Compact,",
        "  CLGSETP_SCH,                           !- Name",
        "  Temperature,                           !- Schedule Type Limits Name",
        "  Through: 12/31,                        !- Field 1",
        "  For: AllDays,                          !- Field 2",
        "  Until: 24:00,24.0;                     !- Field 3",
        " ",
        "Schedule:Compact,",
        "  HTGSETP_SCH,                           !- Name",
        "  Temperature,                           !- Schedule Type Limits Name",
        "  Through: 12/31,                        !- Field 1",
        "  For: AllDays,                          !- Field 2",
        "  Until: 24:00,15.0;                     !- Field 3",
        " ",
        "Schedule:Compact,",
        "  CLGHTGSETP_SCH,                        !- Name",
        "  Temperature,                           !- Schedule Type Limits Name",
        "  Through: 12/31,                        !- Field 1",
        "  For: AllDays,                          !- Field 2",
        "  Until: 24:00,24.0;                     !- Field 3",
    });

    ASSERT_TRUE(process_idf(idf_objects)); // Tstat should show if the idf is legal

    state->init_state(*state);

    int ZoneNum(4);
    int CoolZoneASHNum(1);
    int CoolZoneCENNum(2);
    int NoneAdapZoneNum(3);
    int DualZoneNum(4);
    int summerDesignDayTypeIndex(9);
    int constexpr ASH55_CENTRAL(2);
    int constexpr CEN15251_CENTRAL(5);

    state->dataEnvrn->DayOfYear = 1;
    state->dataWeather->Envrn = 1;
    state->dataWeather->Environment.allocate(1);
    state->dataWeather->DesDayInput.allocate(1);
    state->dataWeather->Environment(state->dataWeather->Envrn).KindOfEnvrn = Constant::KindOfSim::RunPeriodWeather;
    state->dataWeather->DesDayInput(state->dataWeather->Envrn).DayType = summerDesignDayTypeIndex;
    state->dataWeather->DesDayInput(state->dataWeather->Envrn).MaxDryBulb = 30.0;
    state->dataWeather->DesDayInput(state->dataWeather->Envrn).DailyDBRange = 10.0;
    Real64 ZoneAirSetPoint = 0.0;

    bool ErrorsFound(false); // If errors detected in input
    GetZoneData(*state, ErrorsFound);
    ASSERT_FALSE(ErrorsFound); // Tstat should show if there is error in zone processing
    ASSERT_FALSE(state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule
                     .initialized); // Tstat should show there adaptive model is not initialized

    Array1D<Real64> runningAverageASH_1(365, 0.0);
    Array1D<Real64> runningAverageCEN_1(365, 0.0);
    CalculateAdaptiveComfortSetPointSchl(*state, runningAverageASH_1, runningAverageCEN_1);
    // Tstat should show flage that adaptive comfort is not applicable (-1)
    ASSERT_EQ(
        -1, state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveASH55_Central(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(
        -1,
        state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveASH55_Upper_90(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(
        -1,
        state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveASH55_Upper_80(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(
        -1,
        state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Central(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(
        -1,
        state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Upper_I(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(
        -1,
        state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Upper_II(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(-1,
              state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Upper_III(
                  state->dataEnvrn->DayOfYear));

    Array1D<Real64> runningAverageASH_2(365, 40.0);
    Array1D<Real64> runningAverageCEN_2(365, 40.0);
    CalculateAdaptiveComfortSetPointSchl(*state, runningAverageASH_2, runningAverageCEN_2);
    // Tstat should show flage that adaptive comfort is not applicable (-1)
    ASSERT_EQ(
        -1, state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveASH55_Central(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(
        -1,
        state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveASH55_Upper_90(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(
        -1,
        state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveASH55_Upper_80(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(
        -1,
        state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Central(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(
        -1,
        state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Upper_I(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(
        -1,
        state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Upper_II(state->dataEnvrn->DayOfYear));
    ASSERT_EQ(-1,
              state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Upper_III(
                  state->dataEnvrn->DayOfYear));

    Array1D<Real64> runningAverageASH(365, 25.0);
    Array1D<Real64> runningAverageCEN(365, 25.0);
    CalculateAdaptiveComfortSetPointSchl(*state, runningAverageASH, runningAverageCEN);
    ASSERT_TRUE(
        state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.initialized); // Tstat should show there adaptive model is initialized
    ASSERT_EQ(25.55,
              state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveASH55_Central(
                  state->dataEnvrn->DayOfYear)); // Tstat should show ASH 55 CENTRAL LINE model set point
    ASSERT_EQ(28.05,
              state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveASH55_Upper_90(
                  state->dataEnvrn->DayOfYear)); // Tstat should show ASH 55 Upper 90 LINE model set point
    ASSERT_EQ(29.05,
              state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveASH55_Upper_80(
                  state->dataEnvrn->DayOfYear)); // Tstat should show ASH 55 Upper 80 LINE model set point
    ASSERT_EQ(27.05,
              state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Central(
                  state->dataEnvrn->DayOfYear)); // Tstat should show CEN 15251 CENTRAL LINE model set point
    ASSERT_EQ(29.05,
              state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Upper_I(
                  state->dataEnvrn->DayOfYear)); // Tstat should show CEN 15251 Upper I LINE model set point
    ASSERT_EQ(30.05,
              state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Upper_II(
                  state->dataEnvrn->DayOfYear)); // Tstat should show CEN 15251 Upper II LINE model set point
    ASSERT_EQ(31.05,
              state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveCEN15251_Upper_III(
                  state->dataEnvrn->DayOfYear)); // Tstat should show CEN 15251 Upper III LINE model set point
    ASSERT_EQ(25.55,
              state->dataZoneTempPredictorCorrector->AdapComfortSetPointSummerDesDay[0]); // Tstat should show ASH 55 CENTRAL LINE model set point
    ASSERT_EQ(27.05,
              state->dataZoneTempPredictorCorrector->AdapComfortSetPointSummerDesDay[3]); // Tstat should show CEN 15251 CENTRAL LINE model set point

    state->dataZoneCtrls->TempControlledZone.allocate(ZoneNum);
    state->dataZoneCtrls->TempControlledZone(CoolZoneASHNum).AdaptiveComfortTempControl = true;
    state->dataZoneCtrls->TempControlledZone(CoolZoneASHNum).AdaptiveComfortModelTypeIndex = ASH55_CENTRAL;
    state->dataZoneCtrls->TempControlledZone(CoolZoneCENNum).AdaptiveComfortTempControl = true;
    state->dataZoneCtrls->TempControlledZone(CoolZoneCENNum).AdaptiveComfortModelTypeIndex = CEN15251_CENTRAL;
    state->dataZoneCtrls->TempControlledZone(NoneAdapZoneNum).AdaptiveComfortTempControl = true;
    state->dataZoneCtrls->TempControlledZone(NoneAdapZoneNum).AdaptiveComfortModelTypeIndex = ASH55_CENTRAL;
    state->dataZoneCtrls->TempControlledZone(DualZoneNum).AdaptiveComfortTempControl = true;
    state->dataZoneCtrls->TempControlledZone(DualZoneNum).AdaptiveComfortModelTypeIndex = ASH55_CENTRAL;

    ZoneAirSetPoint = 0.0;
    AdjustOperativeSetPointsforAdapComfort(*state, CoolZoneASHNum, ZoneAirSetPoint);
    ASSERT_EQ(25.55, ZoneAirSetPoint); // Tstat should show set point overwritten by ASH 55 CENTRAL LINE model

    ZoneAirSetPoint = 0.0;
    AdjustOperativeSetPointsforAdapComfort(*state, CoolZoneCENNum, ZoneAirSetPoint);
    ASSERT_EQ(27.05, ZoneAirSetPoint); // Tstat should show set point overwritten by CEN 15251 CENTRAL LINE model

    ZoneAirSetPoint = 0.0;
    state->dataZoneTempPredictorCorrector->AdapComfortDailySetPointSchedule.ThermalComfortAdaptiveASH55_Central(state->dataEnvrn->DayOfYear) = -1;
    AdjustOperativeSetPointsforAdapComfort(*state, NoneAdapZoneNum, ZoneAirSetPoint);
    ASSERT_EQ(0, ZoneAirSetPoint); // Tstat should show set point is not overwritten

    ZoneAirSetPoint = 26.0;
    AdjustOperativeSetPointsforAdapComfort(*state, DualZoneNum, ZoneAirSetPoint);
    ASSERT_EQ(26.0, ZoneAirSetPoint); // Tstat should show set point is not overwritten
}

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_calcZoneOrSpaceSums_SurfConvectionTest)
{
    // AUTHOR: L. Gu, FSEC
    // DATE WRITTEN: Jan 2017
    // #5906 Adaptive convection resulting in extremely low zone temperature which causes fatal error

    state->init_state(*state);

    int ZoneNum = 1; // Zone number

    state->dataHeatBal->ZoneIntGain.allocate(ZoneNum);
    state->dataHeatBalFanSys->SumConvHTRadSys.allocate(ZoneNum);
    state->dataHeatBalFanSys->SumConvPool.allocate(ZoneNum);

    state->dataHeatBalFanSys->SumConvHTRadSys(1) = 0.0;
    state->dataHeatBalFanSys->SumConvPool(1) = 0.0;

    state->dataZoneEquip->ZoneEquipConfig.allocate(1);
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneName = "Zone 1";

    state->dataZoneEquip->ZoneEquipConfig(1).NumInletNodes = 2;
    state->dataZoneEquip->ZoneEquipConfig(1).InletNode.allocate(2);
    state->dataZoneEquip->ZoneEquipConfig(1).InletNode(1) = 1;
    state->dataZoneEquip->ZoneEquipConfig(1).InletNode(2) = 2;
    state->dataZoneEquip->ZoneEquipConfig(1).NumExhaustNodes = 1;
    state->dataZoneEquip->ZoneEquipConfig(1).ExhaustNode.allocate(1);
    state->dataZoneEquip->ZoneEquipConfig(1).ExhaustNode(1) = 3;
    state->dataZoneEquip->ZoneEquipConfig(1).NumReturnNodes = 1;
    state->dataZoneEquip->ZoneEquipConfig(1).ReturnNode.allocate(1);
    state->dataZoneEquip->ZoneEquipConfig(1).ReturnNode(1) = 4;
    state->dataZoneEquip->ZoneEquipConfig(1).FixedReturnFlow.allocate(1);

    state->dataHeatBal->Zone.allocate(1);
    state->dataHeatBal->Zone(1).Name = state->dataZoneEquip->ZoneEquipConfig(1).ZoneName;
    state->dataHeatBal->Zone(1).IsControlled = true;
    state->dataSize->ZoneEqSizing.allocate(1);
    state->dataSize->CurZoneEqNum = 1;
    state->dataHeatBal->Zone(1).Multiplier = 1.0;
    state->dataHeatBal->Zone(1).Volume = 1000.0;
    state->dataHeatBal->Zone(1).SystemZoneNodeNumber = 5;
    state->dataHeatBal->Zone(1).ZoneVolCapMultpMoist = 1.0;
    state->dataHeatBalFanSys->SumLatentHTRadSys.allocate(1);
    state->dataHeatBalFanSys->SumLatentHTRadSys(1) = 0.0;
    state->dataHeatBalFanSys->SumLatentPool.allocate(1);
    state->dataHeatBalFanSys->SumLatentPool(1) = 0.0;
    state->dataEnvrn->OutBaroPress = 101325.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->spaceHeatBalance.allocate(1);
    auto &thisZoneHB = state->dataZoneTempPredictorCorrector->zoneHeatBalance(ZoneNum);
    thisZoneHB.MAT = 24.0;
    thisZoneHB.airHumRat = 0.001;

    state->dataHeatBal->space.allocate(1);
    state->dataHeatBal->spaceIntGainDevices.allocate(1);
    state->dataHeatBal->Zone(1).spaceIndexes.emplace_back(1);
    state->dataHeatBal->space(1).HTSurfaceFirst = 1;
    state->dataHeatBal->space(1).HTSurfaceLast = 3;
    state->dataSurface->Surface.allocate(3);
    state->dataHeatBalSurf->SurfHConvInt.allocate(3);
    state->dataLoopNodes->Node.allocate(5);
    state->dataHeatBal->SurfTempEffBulkAir.allocate(3);
    state->dataHeatBalSurf->SurfTempInTmp.allocate(3);

    state->dataSurface->SurfTAirRef.allocate(3);
    state->dataSurface->SurfTAirRef(1) = DataSurfaces::RefAirTemp::ZoneMeanAirTemp;
    state->dataSurface->SurfTAirRef(2) = DataSurfaces::RefAirTemp::AdjacentAirTemp;
    state->dataSurface->SurfTAirRef(3) = DataSurfaces::RefAirTemp::ZoneSupplyAirTemp;

    state->dataSurface->Surface(1).HeatTransSurf = true;
    state->dataSurface->Surface(2).HeatTransSurf = true;
    state->dataSurface->Surface(3).HeatTransSurf = true;
    state->dataSurface->Surface(1).Area = 10.0;
    state->dataSurface->Surface(2).Area = 10.0;
    state->dataSurface->Surface(3).Area = 10.0;
    state->dataHeatBalSurf->SurfTempInTmp(1) = 15.0;
    state->dataHeatBalSurf->SurfTempInTmp(2) = 20.0;
    state->dataHeatBalSurf->SurfTempInTmp(3) = 25.0;
    state->dataHeatBal->SurfTempEffBulkAir(1) = 10.0;
    state->dataHeatBal->SurfTempEffBulkAir(2) = 10.0;
    state->dataHeatBal->SurfTempEffBulkAir(3) = 10.0;

    state->dataLoopNodes->Node(1).Temp = 20.0;
    state->dataLoopNodes->Node(2).Temp = 20.0;
    state->dataLoopNodes->Node(3).Temp = 20.0;
    state->dataLoopNodes->Node(4).Temp = 20.0;
    state->dataLoopNodes->Node(1).MassFlowRate = 0.1;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.1;
    state->dataLoopNodes->Node(3).MassFlowRate = 0.1;
    state->dataLoopNodes->Node(4).MassFlowRate = 0.1;

    state->dataHeatBalSurf->SurfHConvInt(1) = 0.5;
    state->dataHeatBalSurf->SurfHConvInt(2) = 0.5;
    state->dataHeatBalSurf->SurfHConvInt(3) = 0.5;

    state->dataZonePlenum->NumZoneReturnPlenums = 0;
    state->dataZonePlenum->NumZoneSupplyPlenums = 0;

    thisZoneHB.calcZoneOrSpaceSums(*state, true, ZoneNum);

    EXPECT_EQ(5.0, thisZoneHB.SumHA);
    EXPECT_EQ(300.0, thisZoneHB.SumHATsurf);
    EXPECT_EQ(150.0, thisZoneHB.SumHATref);

    state->dataLoopNodes->Node(1).MassFlowRate = 0.0;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.0;
    thisZoneHB.calcZoneOrSpaceSums(*state, true, ZoneNum);
    EXPECT_EQ(10.0, thisZoneHB.SumHA);
    EXPECT_EQ(300.0, thisZoneHB.SumHATsurf);
    EXPECT_EQ(50.0, thisZoneHB.SumHATref);

    state->dataLoopNodes->Node(1).MassFlowRate = 0.1;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.2;
    thisZoneHB.calcZoneOrSpaceSums(*state, true, ZoneNum);
    EXPECT_NEAR(302.00968500, thisZoneHB.SumSysMCp, 0.0001);
    EXPECT_NEAR(6040.1937, thisZoneHB.SumSysMCpT, 0.0001);

    thisZoneHB.calcZoneOrSpaceSums(*state, false, ZoneNum);
    EXPECT_EQ(0.0, thisZoneHB.SumSysMCp);
    EXPECT_EQ(0.0, thisZoneHB.SumSysMCpT);

    // Check that parallel PIU leakage is accounted for
    state->dataHeatBal->Zone(1).leakageParallelPIUNums.push_back(1);
    state->dataPowerInductionUnits->GetPIUInputFlag = false;
    state->dataPowerInductionUnits->NumPIUs = 1;
    state->dataPowerInductionUnits->PIU.allocate(1);
    state->dataPowerInductionUnits->PIU(1).SecAirInNode = 3; // exhaust node
    state->dataPowerInductionUnits->PIU(1).PriAirInNode = 5; // primary air node
    state->dataPowerInductionUnits->PIU(1).leakFlow = 0.1;
    state->dataLoopNodes->Node(5).HumRat = 0.008;
    state->dataLoopNodes->Node(5).Temp = 12.8;
    thisZoneHB.calcZoneOrSpaceSums(*state, true, ZoneNum);
    EXPECT_NEAR(402.67958, thisZoneHB.SumSysMCp, 0.0001);
    EXPECT_NEAR(7328.768356, thisZoneHB.SumSysMCpT, 0.0001);
}

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_SpaceConvectiveGainReports)
{
    state->init_state(*state);
    state->dataHeatBal->Zone.allocate(1);
    auto &zone = state->dataHeatBal->Zone(1);
    state->dataHeatBal->space.allocate(2);
    state->dataHeatBal->spaceIntGainDevices.allocate(2);
    state->dataHeatBalFanSys->SumConvHTRadSys.dimension(1, 0.0);
    state->dataHeatBalFanSys->SumConvPool.dimension(1, 0.0);

    for (int spaceNum : {1, 2}) {
        zone.spaceIndexes.push_back(spaceNum);
        auto &gains = state->dataHeatBal->spaceIntGainDevices(spaceNum);
        gains.numberOfDevices = 1;
        gains.device.allocate(1);
    }
    auto &eastDevice = state->dataHeatBal->spaceIntGainDevices(1).device(1);
    auto &westDevice = state->dataHeatBal->spaceIntGainDevices(2).device(1);
    eastDevice.ConvectGainRate = 150.0;
    westDevice.ConvectGainRate = 450.0;
    westDevice.ReturnAirConvGainRate = 40.0;

    ZoneHeatBalanceData zoneHB;
    SpaceHeatBalanceData eastHB, westHB;
    AirReportVars zoneReport, eastReport, westReport;
    for (bool redirectReturnAir : {false, true}) {
        zone.NoHeatToReturnAir = redirectReturnAir;
        CalcZoneComponentLoadSums(*state, 1, &zoneHB, zoneReport);
        CalcZoneComponentLoadSums(*state, 1, &eastHB, eastReport, 1);
        CalcZoneComponentLoadSums(*state, 1, &westHB, westReport, 2);
        EXPECT_DOUBLE_EQ(150.0, eastReport.SumIntGains);
        EXPECT_DOUBLE_EQ(redirectReturnAir ? 490.0 : 450.0, westReport.SumIntGains);
        EXPECT_DOUBLE_EQ(eastReport.SumIntGains + westReport.SumIntGains, zoneReport.SumIntGains);
    }
}

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_SpaceSystemAirTransferReport)
{
    state->init_state(*state);
    state->dataHeatBal->Zone.allocate(1);
    auto &zone = state->dataHeatBal->Zone(1);
    zone.IsControlled = true;
    zone.Multiplier = 2;
    state->dataHeatBalFanSys->SumConvHTRadSys.dimension(1, 0.0);
    state->dataHeatBalFanSys->SumConvPool.dimension(1, 0.0);
    state->dataHeatBal->space.allocate(2);
    state->dataHeatBal->spaceIntGainDevices.allocate(2);
    zone.spaceIndexes.push_back(1);
    zone.spaceIndexes.push_back(2);
    state->dataHeatBal->space(1).fracZoneVolume = 0.25;
    state->dataHeatBal->space(2).fracZoneVolume = 0.75;

    state->dataZoneEquip->ZoneEquipConfig.allocate(1);
    auto &zoneConfig = state->dataZoneEquip->ZoneEquipConfig(1);
    zoneConfig.NumInletNodes = 1;
    zoneConfig.InletNode.dimension(1, 1);
    zoneConfig.InletNodeADUNum.dimension(1, 1);
    state->dataZoneEquip->spaceEquipConfig.allocate(2);
    auto &spaceConfig = state->dataZoneEquip->spaceEquipConfig(1);
    spaceConfig.NumInletNodes = 1;
    spaceConfig.InletNode.dimension(1, 2);
    state->dataLoopNodes->Node.allocate(2);
    auto &zoneInlet = state->dataLoopNodes->Node(1);
    zoneInlet.MassFlowRate = 2.0;
    zoneInlet.Temp = 30.0;
    auto &spaceInlet = state->dataLoopNodes->Node(2);
    spaceInlet.MassFlowRate = 0.4;
    spaceInlet.Temp = 15.0;
    state->dataDefineEquipment->AirDistUnit.allocate(1);
    auto &adu = state->dataDefineEquipment->AirDistUnit(1);
    adu.OutletNodeNum = 1;

    ZoneHeatBalanceData zoneHB;
    SpaceHeatBalanceData spaceHB;
    zoneHB.MAT = 20.0;
    spaceHB.MAT = 22.0;
    spaceHB.airHumRat = zoneHB.airHumRat;
    Real64 const cp = Psychrometrics::PsyCpAirFnW(zoneHB.airHumRat);
    AirReportVars zoneReport, spaceReport;
    CalcZoneComponentLoadSums(*state, 1, &zoneHB, zoneReport);
    EXPECT_NEAR(2.0 * cp * 10.0, zoneReport.SumMCpDTsystem, 1.0e-8);
    EXPECT_NEAR(2.0 * cp * 10.0, adu.HeatRate, 1.0e-8);

    // A space without its own supply receives its volume fraction of the zone flow at the zone inlet temperature.
    CalcZoneComponentLoadSums(*state, 1, &spaceHB, spaceReport, 1);
    EXPECT_NEAR(0.25 * cp * 8.0, spaceReport.SumMCpDTsystem, 1.0e-8);
    EXPECT_NEAR(2.0 * cp * 10.0, adu.HeatRate, 1.0e-8);

    // A dedicated inlet supplies this space directly, even when its air is cooler than the space.
    spaceConfig.IsControlled = true;
    CalcZoneComponentLoadSums(*state, 1, &spaceHB, spaceReport, 1);
    EXPECT_NEAR(0.2 * cp * (-7.0), spaceReport.SumMCpDTsystem, 1.0e-8);
    spaceInlet.MassFlowRate = 0.0;
    CalcZoneComponentLoadSums(*state, 1, &spaceHB, spaceReport, 1);
    EXPECT_DOUBLE_EQ(0.0, spaceReport.SumMCpDTsystem);
}

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_ThirdOrderComponentLoadStorageTest)
{
    state->init_state(*state);

    state->dataHeatBal->Zone.allocate(1);
    state->dataHeatBalFanSys->SumConvHTRadSys.dimension(1, 0.0);
    state->dataHeatBalFanSys->SumConvPool.dimension(1, 0.0);

    ZoneTempPredictorCorrector::ZoneHeatBalanceData zoneHB;
    zoneHB.AirPowerCap = 100.0;
    zoneHB.MAT = 23.0;
    zoneHB.ZTM = {20.0, 19.0, 18.0, 0.0};

    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::ThirdOrder;
    DataHeatBalance::AirReportVars airReport;
    CalcZoneComponentLoadSums(*state, 1, &zoneHB, airReport);

    EXPECT_NEAR(1400.0 / 3.0, airReport.CzdTdt, 1.0e-10);
}

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_EMSOverrideSetpointTest)
{
    // AUTHOR: L. Gu, FSEC
    // DATE WRITTEN: Jun. 2017
    // #5870 EMS actuators for Zone Temperature Control not working
    state->init_state(*state);

    state->dataZoneCtrls->NumTempControlledZones = 1;
    state->dataZoneCtrls->NumComfortControlledZones = 0;
    state->dataZoneCtrls->TempControlledZone.allocate(1);
    state->dataZoneCtrls->TempControlledZone(1).EMSOverrideHeatingSetPointOn = true;
    state->dataZoneCtrls->TempControlledZone(1).EMSOverrideCoolingSetPointOn = true;
    state->dataZoneCtrls->TempControlledZone(1).ActualZoneNum = 1;
    state->dataZoneCtrls->TempControlledZone(1).EMSOverrideHeatingSetPointValue = 23;
    state->dataZoneCtrls->TempControlledZone(1).EMSOverrideCoolingSetPointValue = 26;

    state->dataHeatBalFanSys->TempControlType.allocate(1);
    state->dataHeatBalFanSys->TempControlTypeRpt.allocate(1);
    state->dataHeatBalFanSys->zoneTstatSetpts.allocate(1);
    state->dataHeatBalFanSys->TempControlType(1) = HVAC::SetptType::DualHeatCool;

    OverrideAirSetPointsforEMSCntrl(*state);
    EXPECT_EQ(23.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);
    EXPECT_EQ(26.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);

    state->dataZoneCtrls->NumTempControlledZones = 0;
    state->dataZoneCtrls->NumComfortControlledZones = 1;
    state->dataZoneCtrls->ComfortControlledZone.allocate(1);
    state->dataHeatBalFanSys->ComfortControlType.allocate(1);
    state->dataZoneCtrls->ComfortControlledZone(1).ActualZoneNum = 1;
    state->dataZoneCtrls->ComfortControlledZone(1).EMSOverrideHeatingSetPointOn = true;
    state->dataZoneCtrls->ComfortControlledZone(1).EMSOverrideCoolingSetPointOn = true;
    state->dataHeatBalFanSys->ComfortControlType(1) = HVAC::SetptType::DualHeatCool;
    state->dataZoneCtrls->ComfortControlledZone(1).EMSOverrideHeatingSetPointValue = 22;
    state->dataZoneCtrls->ComfortControlledZone(1).EMSOverrideCoolingSetPointValue = 25;

    OverrideAirSetPointsforEMSCntrl(*state);
    EXPECT_EQ(22.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);
    EXPECT_EQ(25.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);
}

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_WrongControlTypeSchedule)
{
    // Test for #11026

    std::string const idf_objects = delimited_string({
        "Zone,",
        "  Zone1,                                  !- Name",
        "  0,                                      !- Direction of Relative North {deg}",
        "  0,                                      !- X Origin {m}",
        "  0,                                      !- Y Origin {m}",
        "  0,                                      !- Z Origin {m}",
        "  ,                                       !- Type",
        "  1,                                      !- Multiplier",
        "  ,                                       !- Ceiling Height {m}",
        "  ,                                       !- Volume {m3}",
        "  ,                                       !- Floor Area {m2}",
        "  ,                                       !- Zone Inside Convection Algorithm",
        "  ,                                       !- Zone Outside Convection Algorithm",
        "  Yes;                                    !- Part of Total Floor Area",

        "ZoneControl:Thermostat,",
        "  Zone1 Thermostat,                       !- Name",
        "  Zone1,                                  !- Zone or ZoneList Name",
        "  Single HEATING Control Type Sched,      !- Control Type Schedule Name",
        "  ,                                       !- Temperature Difference Between Cutout And Setpoint",
        "  ThermostatSetpoint:SingleCooling,       !- Control 1 Object Type",
        "  Thermostat Setpoint Single Cooling;     !- Control 1 Name",

        "Schedule:Constant,",
        "  Single HEATING Control Type Sched,      !- Name",
        "  Control Type,                           !- Schedule Type Limits Name",
        "  1;                                      !- Hourly Value", // <-------- 1 = Single Heating, which is WRONG

        "ThermostatSetpoint:SingleCooling,",
        "  Thermostat Setpoint Single Cooling,    !- Name",
        "  Always 26C;                             !- Setpoint Temperature Schedule Name",

        "Schedule:Constant,",
        "  Always 26C,                             !- Name",
        "  Temperature,                            !- Schedule Type Limits Name",
        "  26;                                     !- Hourly Value",

        "ScheduleTypeLimits,",
        "  Control Type,                           !- Name",
        "  0,                                      !- Lower Limit Value {BasedOnField A3}",
        "  4,                                      !- Upper Limit Value {BasedOnField A3}",
        "  Discrete;                               !- Numeric Type",

        "ScheduleTypeLimits,",
        "  Temperature,                            !- Name",
        "  ,                                       !- Lower Limit Value {BasedOnField A3}",
        "  ,                                       !- Upper Limit Value {BasedOnField A3}",
        "  Continuous,                             !- Numeric Type",
        "  Temperature;                            !- Unit Type",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    state->dataGlobal->TimeStepsInHour = 1;    // must initialize this to get schedules initialized
    state->dataGlobal->MinutesInTimeStep = 60; // must initialize this to get schedules initialized
    state->init_state(*state);

    bool ErrorsFound(false); // If errors detected in input

    GetZoneData(*state, ErrorsFound);
    ASSERT_FALSE(ErrorsFound);

    EXPECT_THROW(GetZoneAirSetPoints(*state), EnergyPlus::FatalError);
    std::string const error_string = delimited_string({
        "   ** Severe  ** Control Type Schedule=SINGLE HEATING CONTROL TYPE SCHED",
        "   **   ~~~   ** ..specifies 1 (ThermostatSetpoint:SingleHeating) as the control type. Not valid for this zone.",
        "   **   ~~~   ** ..reference ZoneControl:Thermostat=ZONE1 THERMOSTAT",
        "   **   ~~~   ** ..reference ZONE=ZONE1",
        "   ** Severe  ** GetStagedDualSetpoint: Errors with invalid names in ZoneControl:Thermostat:StagedDualSetpoint objects.",
        "   **   ~~~   ** ...These will not be read in.  Other errors may occur.",
        "   **  Fatal  ** Errors getting Zone Control input data.  Preceding condition(s) cause termination.",
        "   ...Summary of Errors that led to program termination:",
        "   ..... Reference severe error count=2",
        "   ..... Last severe error=GetStagedDualSetpoint: Errors with invalid names in ZoneControl:Thermostat:StagedDualSetpoint objects.",
    });
    EXPECT_TRUE(compare_err_stream(error_string, true));
}

TEST_F(EnergyPlusFixture, temperatureAndCountInSch_test)
{
    // J.Glazer - August 2017

    std::string const idf_objects = delimited_string({
        "ScheduleTypeLimits,",
        "  Any Number;              !- Name",
        " ",
        "Schedule:Compact,",
        " Sched1,                  !- Name",
        " Any Number,               !- Schedule Type Limits Name",
        " Through: 12/31,           !- Field 1",
        " For: AllDays,             !- Field 2",
        " Until: 24:00, 20.0;        !- Field 26",
        " ",
        "Schedule:Compact,",
        " Sched2,                  !- Name",
        " Any Number,               !- Schedule Type Limits Name",
        " Through: 1/31,            !- Field 1",
        " For: AllDays,             !- Field 2",
        " Until: 24:00, 24.0,        !- Field 26",
        " Through: 12/31,           !- Field 1",
        " For: AllDays,             !- Field 2",
        " Until: 24:00, 26.0;        !- Field 26",
        " ",
        "Schedule:Compact,",
        " Sched3,                  !- Name",
        " Any Number,               !- Schedule Type Limits Name",
        " Through: 1/31,            !- Field 1",
        " For: AllDays,             !- Field 2",
        " Until: 09:00, 24.0,        !- Field 26",
        " Until: 17:00, 26.0,        !- Field 26",
        " Until: 24:00, 24.0,        !- Field 26",
        " Through: 12/31,           !- Field 1",
        " For: AllDays,             !- Field 2",
        " Until: 24:00, 26.0;        !- Field 26",

    });

    ASSERT_TRUE(process_idf(idf_objects));

    state->dataGlobal->TimeStepsInHour = 4;
    state->dataGlobal->MinutesInTimeStep = 15;
    state->dataEnvrn->CurrentYearIsLeapYear = false;
    state->init_state(*state);

    Real64 valueAtTime;
    int numDays;
    std::string monthAssumed;

    state->dataEnvrn->Latitude = 30.; // northern hemisphere
    auto *sched1 = Sched::GetSchedule(*state, "SCHED1");
    std::tie(valueAtTime, numDays, monthAssumed) = sched1->getValAndCountOnDay(*state, false, Sched::DayType::Wednesday, 11);

    EXPECT_EQ(20, valueAtTime);
    EXPECT_EQ(365, numDays);
    EXPECT_EQ("January", monthAssumed);

    // test month selected based on hemisphere and isSummer flag.
    std::tie(valueAtTime, numDays, monthAssumed) = sched1->getValAndCountOnDay(*state, true, Sched::DayType::Wednesday, 11);
    EXPECT_EQ("July", monthAssumed);

    state->dataEnvrn->Latitude = -30.; // southern hemisphere
    std::tie(valueAtTime, numDays, monthAssumed) = sched1->getValAndCountOnDay(*state, false, Sched::DayType::Wednesday, 11);
    EXPECT_EQ("July", monthAssumed);

    std::tie(valueAtTime, numDays, monthAssumed) = sched1->getValAndCountOnDay(*state, true, Sched::DayType::Wednesday, 11);
    EXPECT_EQ("January", monthAssumed);

    state->dataEnvrn->Latitude = 30.; // northern hemisphere
    auto *sched2 = Sched::GetSchedule(*state, "SCHED2");
    std::tie(valueAtTime, numDays, monthAssumed) = sched2->getValAndCountOnDay(*state, false, Sched::DayType::Wednesday, 11);

    EXPECT_EQ(24, valueAtTime);
    EXPECT_EQ(31, numDays);
    EXPECT_EQ("January", monthAssumed);

    std::tie(valueAtTime, numDays, monthAssumed) = sched2->getValAndCountOnDay(*state, true, Sched::DayType::Wednesday, 11);

    EXPECT_EQ(26, valueAtTime);
    EXPECT_EQ(334, numDays);
    EXPECT_EQ("July", monthAssumed);

    auto *sched3 = Sched::GetSchedule(*state, "SCHED3");
    std::tie(valueAtTime, numDays, monthAssumed) = sched3->getValAndCountOnDay(*state, false, Sched::DayType::Wednesday, 11);

    EXPECT_EQ(26, valueAtTime);
    EXPECT_EQ(365, numDays);
    EXPECT_EQ("January", monthAssumed);

    std::tie(valueAtTime, numDays, monthAssumed) = sched3->getValAndCountOnDay(*state, true, Sched::DayType::Wednesday, 11);

    EXPECT_EQ(26, valueAtTime);
    EXPECT_EQ(365, numDays);
    EXPECT_EQ("July", monthAssumed);

    std::tie(valueAtTime, numDays, monthAssumed) = sched3->getValAndCountOnDay(*state, false, Sched::DayType::Wednesday, 19);

    EXPECT_EQ(24, valueAtTime);
    EXPECT_EQ(31, numDays);
    EXPECT_EQ("January", monthAssumed);
}

TEST_F(EnergyPlusFixture, SetPointWithCutoutDeltaT_test)
{
    // On/Off thermostat
    state->dataZoneCtrls->NumTempControlledZones = 1;

    // SingleHeatingSetPoint
    state->dataZoneCtrls->TempControlledZone.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataHeatBalFanSys->zoneTstatSetpts.allocate(1);
    state->dataZoneEnergyDemand->ZoneSysEnergyDemand.allocate(1);
    state->dataZoneEnergyDemand->DeadBandOrSetback.allocate(1);
    state->dataHeatBal->Zone.allocate(1);
    state->dataZoneEnergyDemand->Setback.allocate(1);

    state->dataZoneEnergyDemand->CurDeadBandOrSetback.allocate(1);
    state->dataHeatBalFanSys->LoadCorrectionFactor.allocate(1);
    state->dataZoneEnergyDemand->DeadBandOrSetback.allocate(1);

    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::EulerMethod;

    state->dataZoneCtrls->TempControlledZone(1).DeltaTCutSet = 2.0;
    state->dataZoneCtrls->TempControlledZone(1).ActualZoneNum = 1;
    auto *setptTypeSched = state->dataZoneCtrls->TempControlledZone(1).setptTypeSched = Sched::AddScheduleConstant(*state, "SETPT TYPE-1");
    state->dataZoneCtrls->TempControlledZone(1).setptTypeSched->currentVal = (int)HVAC::SetptType::SingleHeat;
    state->dataHeatBalFanSys->TempControlType.allocate(1);
    state->dataHeatBalFanSys->TempControlTypeRpt.allocate(1);
    auto *heatSetptSched = Sched::AddScheduleConstant(*state, "HEAT SETPT-1");
    auto *coolSetptSched = Sched::AddScheduleConstant(*state, "COOL SETPT-1");

    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleHeat].heatSetptSched = heatSetptSched;
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleHeat].isUsed = true;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleHeat].allocate(1);
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleHeat](1).heatSched = heatSetptSched;
    heatSetptSched->currentVal = 22.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->spaceHeatBalance.allocate(1);
    auto &thisZoneHB = state->dataZoneTempPredictorCorrector->zoneHeatBalance(1);
    thisZoneHB.AirPowerCap = 2000;
    thisZoneHB.tempDepLoad = 1.0;
    thisZoneHB.tempIndLoad = 1.0;

    thisZoneHB.MAT = 20.0;
    thisZoneHB.T1 = thisZoneHB.MAT;
    state->dataZoneTempPredictorCorrector->NumOnOffCtrZone = 1;

    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);

    thisZoneHB.MAT = 23.0;
    thisZoneHB.T1 = thisZoneHB.MAT;
    state->dataZoneCtrls->TempControlledZone(1).HeatModeLast = true;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(22.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);
    state->dataZoneCtrls->TempControlledZone(1).HeatModeLast = false;

    // SingleCoolingSetPoint
    setptTypeSched->currentVal = (int)HVAC::SetptType::SingleCool;
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleCool].coolSetptSched = coolSetptSched;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleCool].allocate(1);
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleCool](1).coolSched = coolSetptSched;
    coolSetptSched->currentVal = 26.0;
    thisZoneHB.MAT = 25.0;
    thisZoneHB.T1 = thisZoneHB.MAT;

    state->dataZoneCtrls->TempControlledZone(1).CoolModeLast = true;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(26.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);
    state->dataZoneCtrls->TempControlledZone(1).CoolModeLast = false;

    thisZoneHB.MAT = 27.0;
    thisZoneHB.T1 = thisZoneHB.MAT;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);

    // SingleHeatCoolSetPoint
    setptTypeSched->currentVal = (int)HVAC::SetptType::SingleHeatCool;
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleHeatCool].heatSetptSched = heatSetptSched;
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleHeatCool].coolSetptSched = heatSetptSched;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleHeatCool].allocate(1);
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleHeatCool](1).heatSched = heatSetptSched;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleHeatCool](1).coolSched = heatSetptSched;
    heatSetptSched->currentVal = 24.0;
    thisZoneHB.MAT = 25.0;
    thisZoneHB.T1 = thisZoneHB.MAT;

    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);

    // DualHeatCool : Adjust cooling setpoint
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::DualHeatCool].allocate(1);
    setptTypeSched->currentVal = (int)HVAC::SetptType::DualHeatCool;
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::DualHeatCool].heatSetptSched = heatSetptSched;
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::DualHeatCool].coolSetptSched = coolSetptSched;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::DualHeatCool](1).heatSched = heatSetptSched;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::DualHeatCool](1).coolSched = coolSetptSched;
    heatSetptSched->currentVal = 22.0;
    coolSetptSched->currentVal = 26.0;
    thisZoneHB.MAT = 25.0;
    thisZoneHB.T1 = thisZoneHB.MAT;

    state->dataZoneCtrls->TempControlledZone(1).CoolModeLast = true;
    state->dataZoneCtrls->TempControlledZone(1).HeatModeLast = true;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(22.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);
    EXPECT_EQ(26.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);
    state->dataZoneCtrls->TempControlledZone(1).HeatModeLast = false;

    // DualHeatCool : Adjust heating setpoint
    thisZoneHB.MAT = 21.0;
    thisZoneHB.T1 = thisZoneHB.MAT;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);
    EXPECT_EQ(26.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);

    // DualHeatCool : Adjust cooling setpoint
    state->dataZoneCtrls->TempControlledZone(1).CoolModeLast = true;
    thisZoneHB.MAT = 27.0;
    thisZoneHB.T1 = thisZoneHB.MAT;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(22.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);
}

TEST_F(EnergyPlusFixture, TempAtPrevTimeStepWithCutoutDeltaT_test)
{
    state->init_state(*state);
    state->dataZoneCtrls->NumTempControlledZones = 1;

    // SingleHeatingSetPoint
    state->dataZoneCtrls->TempControlledZone.allocate(state->dataZoneCtrls->NumTempControlledZones);
    state->dataHeatBalFanSys->zoneTstatSetpts.allocate(1);
    state->dataZoneEnergyDemand->ZoneSysEnergyDemand.allocate(1);
    state->dataZoneEnergyDemand->DeadBandOrSetback.allocate(1);
    state->dataHeatBal->Zone.allocate(1);
    state->dataZoneEnergyDemand->Setback.allocate(1);

    state->dataZoneEnergyDemand->CurDeadBandOrSetback.allocate(1);
    state->dataHeatBalFanSys->LoadCorrectionFactor.allocate(1);
    state->dataZoneEnergyDemand->DeadBandOrSetback.allocate(1);

    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::ThirdOrder;

    state->dataZoneCtrls->TempControlledZone(1).DeltaTCutSet = 2.0;
    state->dataZoneCtrls->TempControlledZone(1).ActualZoneNum = 1;

    auto *setptTypeSched = Sched::AddScheduleConstant(*state, "SETPT TYPE-1");
    state->dataZoneCtrls->TempControlledZone(1).setptTypeSched = setptTypeSched;
    setptTypeSched->currentVal = (int)HVAC::SetptType::SingleHeat;

    auto *heatSetptSched = Sched::AddScheduleConstant(*state, "HEAT SETPT-1");
    auto *coolSetptSched = Sched::AddScheduleConstant(*state, "COOL SETPT-1");

    state->dataHeatBalFanSys->TempControlType.allocate(1);
    state->dataHeatBalFanSys->TempControlTypeRpt.allocate(1);
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleHeat].heatSetptSched = heatSetptSched;
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleHeat].isUsed = true;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleHeat].allocate(1);
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleHeat](1).heatSched = heatSetptSched;
    heatSetptSched->currentVal = 22.0;
    state->dataZoneTempPredictorCorrector->spaceHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    auto &thisZoneHB = state->dataZoneTempPredictorCorrector->zoneHeatBalance(1);
    thisZoneHB.AirPowerCap = 2000;
    thisZoneHB.tempDepLoad = 1.0;
    thisZoneHB.tempIndLoad = 1.0;

    thisZoneHB.MAT = 20.0;
    thisZoneHB.XMPT = 23.0;
    state->dataZoneTempPredictorCorrector->NumOnOffCtrZone = 1;

    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);

    state->dataZoneCtrls->TempControlledZone(1).HeatModeLastSave = true;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, true, false, 0.01);
    EXPECT_EQ(22.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);

    // SingleCoolingSetPoint
    setptTypeSched->currentVal = (int)HVAC::SetptType::SingleCool;
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleCool].coolSetptSched = coolSetptSched;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleCool].allocate(1);
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleCool](1).coolSched = coolSetptSched;
    coolSetptSched->currentVal = 26.0;
    thisZoneHB.MAT = 25.0;
    thisZoneHB.XMPT = 27;

    state->dataZoneCtrls->TempControlledZone(1).CoolModeLast = true;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(26.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);
    state->dataZoneCtrls->TempControlledZone(1).CoolModeLast = false;

    state->dataZoneCtrls->TempControlledZone(1).CoolModeLastSave = true;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, true, false, 0.01);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);

    // SingleHeatCoolSetPoint
    setptTypeSched->currentVal = (int)HVAC::SetptType::SingleHeatCool;
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleHeatCool].heatSetptSched = heatSetptSched;
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleHeatCool].coolSetptSched = heatSetptSched;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleHeatCool].allocate(1);
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleHeatCool](1).heatSched = heatSetptSched;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::SingleHeatCool](1).coolSched = heatSetptSched;
    heatSetptSched->currentVal = 24.0;
    thisZoneHB.MAT = 25.0;
    thisZoneHB.XMPT = thisZoneHB.MAT;

    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);

    // DualHeatCool : Adjust cooling setpoint
    setptTypeSched->currentVal = (int)HVAC::SetptType::DualHeatCool;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::DualHeatCool].allocate(1);
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::DualHeatCool].heatSetptSched = heatSetptSched;
    state->dataZoneCtrls->TempControlledZone(1).setpts[(int)HVAC::SetptType::DualHeatCool].coolSetptSched = coolSetptSched;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::DualHeatCool](1).heatSched = heatSetptSched;
    state->dataZoneTempPredictorCorrector->tempSetptScheds[(int)HVAC::SetptType::DualHeatCool](1).coolSched = coolSetptSched;
    heatSetptSched->currentVal = 22.0;
    coolSetptSched->currentVal = 26.0;
    thisZoneHB.MAT = 25.0;
    thisZoneHB.XMPT = 21.0;

    state->dataZoneCtrls->TempControlledZone(1).CoolModeLast = true;
    state->dataZoneCtrls->TempControlledZone(1).HeatModeLast = true;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, false, false, 0.01);
    EXPECT_EQ(22.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);
    EXPECT_EQ(26.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);
    state->dataZoneCtrls->TempControlledZone(1).HeatModeLast = false;

    // DualHeatCool : Adjust heating setpoint
    state->dataZoneCtrls->TempControlledZone(1).HeatModeLastSave = true;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, true, false, 0.01);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);
    EXPECT_EQ(26.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);

    // DualHeatCool : Adjust cooling setpoint
    state->dataZoneCtrls->TempControlledZone(1).CoolModeLastSave = true;
    thisZoneHB.XMPT = 27.0;
    CalcZoneAirTempSetPoints(*state);
    PredictSystemLoads(*state, true, false, 0.01);
    EXPECT_EQ(22.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptLo);
    EXPECT_EQ(24.0, state->dataHeatBalFanSys->zoneTstatSetpts(1).setptHi);
}

TEST_F(EnergyPlusFixture, ReportMoistLoadsZoneMultiplier_Test)
{
    state->init_state(*state);

    int zoneNum = 1;
    state->dataZoneEnergyDemand->ZoneSysMoistureDemand.allocate(zoneNum);
    auto &thisZoneSysMoistureDemand = state->dataZoneEnergyDemand->ZoneSysMoistureDemand(zoneNum);
    state->dataHeatBal->Zone.allocate(zoneNum);
    auto &thisZone = state->dataHeatBal->Zone(zoneNum);
    Real64 ExpectedResult;
    Real64 AcceptableTolerance = 0.00001;

    // Test 1: Zone Multipliers are all unity (1.0).  So, single zone loads should be the same as total loads
    Real64 totalOutputRequired = 1000.0;
    Real64 outputRequiredToHumidifyingSP = 2000.0;
    Real64 outputRequiredToDehumidifyingSP = 3000.0;
    thisZone.Multiplier = 1.0;
    thisZone.ListMultiplier = 1.0;
    thisZoneSysMoistureDemand.reportMoistLoadsZoneMultiplier(
        *state, zoneNum, totalOutputRequired, outputRequiredToHumidifyingSP, outputRequiredToDehumidifyingSP);
    EXPECT_NEAR(thisZoneSysMoistureDemand.TotalOutputRequired, thisZoneSysMoistureDemand.predictedRate, AcceptableTolerance);
    EXPECT_NEAR(thisZoneSysMoistureDemand.OutputRequiredToHumidifyingSP, thisZoneSysMoistureDemand.predictedHumSPRate, AcceptableTolerance);
    EXPECT_NEAR(thisZoneSysMoistureDemand.OutputRequiredToDehumidifyingSP, thisZoneSysMoistureDemand.predictedDehumSPRate, AcceptableTolerance);

    // Test 2a: Zone Multiplier (non-list) is greater than 1, list Zone Multiplier is still one
    thisZone.Multiplier = 7.0;
    thisZone.ListMultiplier = 1.0;
    thisZoneSysMoistureDemand.reportMoistLoadsZoneMultiplier(
        *state, zoneNum, totalOutputRequired, outputRequiredToHumidifyingSP, outputRequiredToDehumidifyingSP);
    ExpectedResult = 1000.0;
    EXPECT_NEAR(ExpectedResult, thisZoneSysMoistureDemand.predictedRate, AcceptableTolerance);
    ExpectedResult = 2000.0;
    EXPECT_NEAR(ExpectedResult, thisZoneSysMoistureDemand.predictedHumSPRate, AcceptableTolerance);
    ExpectedResult = 3000.0;
    EXPECT_NEAR(ExpectedResult, thisZoneSysMoistureDemand.predictedDehumSPRate, AcceptableTolerance);
    ExpectedResult = 7000.0;
    EXPECT_NEAR(thisZoneSysMoistureDemand.TotalOutputRequired, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 14000.0;
    EXPECT_NEAR(thisZoneSysMoistureDemand.OutputRequiredToHumidifyingSP, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 21000.0;
    EXPECT_NEAR(thisZoneSysMoistureDemand.OutputRequiredToDehumidifyingSP, ExpectedResult, AcceptableTolerance);

    // Test 2b: list Zone Multiplier is greater than 1, non-list Zone Multiplier is one
    thisZone.Multiplier = 1.0;
    thisZone.ListMultiplier = 7.0;
    thisZoneSysMoistureDemand.reportMoistLoadsZoneMultiplier(
        *state, zoneNum, totalOutputRequired, outputRequiredToHumidifyingSP, outputRequiredToDehumidifyingSP);
    ExpectedResult = 1000.0;
    EXPECT_NEAR(ExpectedResult, thisZoneSysMoistureDemand.predictedRate, AcceptableTolerance);
    ExpectedResult = 2000.0;
    EXPECT_NEAR(ExpectedResult, thisZoneSysMoistureDemand.predictedHumSPRate, AcceptableTolerance);
    ExpectedResult = 3000.0;
    EXPECT_NEAR(ExpectedResult, thisZoneSysMoistureDemand.predictedDehumSPRate, AcceptableTolerance);
    ExpectedResult = 7000.0;
    EXPECT_NEAR(thisZoneSysMoistureDemand.TotalOutputRequired, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 14000.0;
    EXPECT_NEAR(thisZoneSysMoistureDemand.OutputRequiredToHumidifyingSP, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 21000.0;
    EXPECT_NEAR(thisZoneSysMoistureDemand.OutputRequiredToDehumidifyingSP, ExpectedResult, AcceptableTolerance);

    // Test 3: both zone multipliers are greater than 1.0
    totalOutputRequired = 300.0;
    outputRequiredToHumidifyingSP = 150.0;
    outputRequiredToDehumidifyingSP = 100.0;
    thisZone.Multiplier = 2.0;
    thisZone.ListMultiplier = 3.0;
    thisZoneSysMoistureDemand.reportMoistLoadsZoneMultiplier(
        *state, zoneNum, totalOutputRequired, outputRequiredToHumidifyingSP, outputRequiredToDehumidifyingSP);
    ExpectedResult = 300.0;
    EXPECT_NEAR(ExpectedResult, thisZoneSysMoistureDemand.predictedRate, AcceptableTolerance);
    ExpectedResult = 150.0;
    EXPECT_NEAR(ExpectedResult, thisZoneSysMoistureDemand.predictedHumSPRate, AcceptableTolerance);
    ExpectedResult = 100.0;
    EXPECT_NEAR(ExpectedResult, thisZoneSysMoistureDemand.predictedDehumSPRate, AcceptableTolerance);
    ExpectedResult = 1800.0;
    EXPECT_NEAR(thisZoneSysMoistureDemand.TotalOutputRequired, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 900.0;
    EXPECT_NEAR(thisZoneSysMoistureDemand.OutputRequiredToHumidifyingSP, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 600.0;
    EXPECT_NEAR(thisZoneSysMoistureDemand.OutputRequiredToDehumidifyingSP, ExpectedResult, AcceptableTolerance);
}

TEST_F(EnergyPlusFixture, ReportSensibleLoadsZoneMultiplier_Test)
{
    state->init_state(*state);

    int zoneNum = 1;
    state->dataZoneEnergyDemand->ZoneSysEnergyDemand.allocate(zoneNum);
    auto &thisZoneSysEnergyDemand = state->dataZoneEnergyDemand->ZoneSysEnergyDemand(zoneNum);
    Real64 &SingleZoneTotRate = thisZoneSysEnergyDemand.predictedRate;
    Real64 &SingleZoneHeatRate = thisZoneSysEnergyDemand.predictedHSPRate;
    Real64 &SingleZoneCoolRate = thisZoneSysEnergyDemand.predictedCSPRate;
    state->dataHeatBalFanSys->LoadCorrectionFactor.allocate(zoneNum);
    Real64 &CorrectionFactor = state->dataHeatBalFanSys->LoadCorrectionFactor(zoneNum);
    state->dataHeatBal->Zone.allocate(zoneNum);
    auto &thisZone = state->dataHeatBal->Zone(zoneNum);
    Real64 ExpectedResult;
    Real64 AcceptableTolerance = 0.00001;

    // Test 1: Zone Multipliers and Load Correction Factor are all unity (1.0).  So, single zone loads should be the same as total loads
    thisZoneSysEnergyDemand.TotalOutputRequired = 0.0;
    thisZoneSysEnergyDemand.OutputRequiredToHeatingSP = 0.0;
    thisZoneSysEnergyDemand.OutputRequiredToCoolingSP = 0.0;
    Real64 totalOutputRequired = 1000.0;
    Real64 HeatToSP = 2000.0;
    Real64 CoolToSP = 3000.0;
    CorrectionFactor = 1.0;
    thisZone.Multiplier = 1.0;
    thisZone.ListMultiplier = 1.0;
    thisZoneSysEnergyDemand.reportSensibleLoadsZoneMultiplier(*state, zoneNum, totalOutputRequired, HeatToSP, CoolToSP);
    EXPECT_NEAR(thisZoneSysEnergyDemand.TotalOutputRequired, SingleZoneTotRate, AcceptableTolerance);
    EXPECT_NEAR(thisZoneSysEnergyDemand.OutputRequiredToHeatingSP, SingleZoneHeatRate, AcceptableTolerance);
    EXPECT_NEAR(thisZoneSysEnergyDemand.OutputRequiredToCoolingSP, SingleZoneCoolRate, AcceptableTolerance);

    // Test 2a: Zone Multiplier (non-list) is greater than 1, list Zone Multiplier and Load Correction are still one
    thisZoneSysEnergyDemand.TotalOutputRequired = 0.0;
    thisZoneSysEnergyDemand.OutputRequiredToHeatingSP = 0.0;
    thisZoneSysEnergyDemand.OutputRequiredToCoolingSP = 0.0;
    totalOutputRequired = 1000.0;
    HeatToSP = 2000.0;
    CoolToSP = 3000.0;
    CorrectionFactor = 1.0;
    thisZone.Multiplier = 4.0;
    thisZone.ListMultiplier = 1.0;
    thisZoneSysEnergyDemand.reportSensibleLoadsZoneMultiplier(*state, zoneNum, totalOutputRequired, HeatToSP, CoolToSP);
    ExpectedResult = 1000.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneTotRate, AcceptableTolerance);
    ExpectedResult = 2000.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneHeatRate, AcceptableTolerance);
    ExpectedResult = 3000.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneCoolRate, AcceptableTolerance);
    ExpectedResult = 4000.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.TotalOutputRequired, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 8000.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.OutputRequiredToHeatingSP, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 12000.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.OutputRequiredToCoolingSP, ExpectedResult, AcceptableTolerance);

    // Test 2b: list Zone Multiplier is greater than 1, non-list Zone Multiplier and Load Correction are still one
    thisZoneSysEnergyDemand.TotalOutputRequired = 0.0;
    thisZoneSysEnergyDemand.OutputRequiredToHeatingSP = 0.0;
    thisZoneSysEnergyDemand.OutputRequiredToCoolingSP = 0.0;
    totalOutputRequired = 1000.0;
    HeatToSP = 2000.0;
    CoolToSP = 3000.0;
    CorrectionFactor = 1.0;
    thisZone.Multiplier = 1.0;
    thisZone.ListMultiplier = 5.0;
    thisZoneSysEnergyDemand.reportSensibleLoadsZoneMultiplier(*state, zoneNum, totalOutputRequired, HeatToSP, CoolToSP);
    ExpectedResult = 1000.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneTotRate, AcceptableTolerance);
    ExpectedResult = 2000.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneHeatRate, AcceptableTolerance);
    ExpectedResult = 3000.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneCoolRate, AcceptableTolerance);
    ExpectedResult = 5000.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.TotalOutputRequired, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 10000.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.OutputRequiredToHeatingSP, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 15000.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.OutputRequiredToCoolingSP, ExpectedResult, AcceptableTolerance);

    // Test 2c: list Zone Multiplier and Zone Multiplier are unity, Load Correction is not equal to 1.0
    thisZoneSysEnergyDemand.TotalOutputRequired = 0.0;
    thisZoneSysEnergyDemand.OutputRequiredToHeatingSP = 0.0;
    thisZoneSysEnergyDemand.OutputRequiredToCoolingSP = 0.0;
    totalOutputRequired = 1000.0;
    HeatToSP = 2000.0;
    CoolToSP = 3000.0;
    CorrectionFactor = 1.1;
    thisZone.Multiplier = 1.0;
    thisZone.ListMultiplier = 1.0;
    thisZoneSysEnergyDemand.reportSensibleLoadsZoneMultiplier(*state, zoneNum, totalOutputRequired, HeatToSP, CoolToSP);
    ExpectedResult = 1100.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneTotRate, AcceptableTolerance);
    ExpectedResult = 2200.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneHeatRate, AcceptableTolerance);
    ExpectedResult = 3300.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneCoolRate, AcceptableTolerance);
    ExpectedResult = 1100.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.TotalOutputRequired, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 2200.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.OutputRequiredToHeatingSP, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 3300.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.OutputRequiredToCoolingSP, ExpectedResult, AcceptableTolerance);

    // Test 3: none of the multipliers are unity
    thisZoneSysEnergyDemand.TotalOutputRequired = 0.0;
    thisZoneSysEnergyDemand.OutputRequiredToHeatingSP = 0.0;
    thisZoneSysEnergyDemand.OutputRequiredToCoolingSP = 0.0;
    totalOutputRequired = 1000.0;
    HeatToSP = 2000.0;
    CoolToSP = 3000.0;
    CorrectionFactor = 1.2;
    thisZone.Multiplier = 1.0;
    thisZone.ListMultiplier = 3.0;
    thisZoneSysEnergyDemand.reportSensibleLoadsZoneMultiplier(*state, zoneNum, totalOutputRequired, HeatToSP, CoolToSP);
    ExpectedResult = 1200.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneTotRate, AcceptableTolerance);
    ExpectedResult = 2400.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneHeatRate, AcceptableTolerance);
    ExpectedResult = 3600.0;
    EXPECT_NEAR(ExpectedResult, SingleZoneCoolRate, AcceptableTolerance);
    ExpectedResult = 3600.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.TotalOutputRequired, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 7200.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.OutputRequiredToHeatingSP, ExpectedResult, AcceptableTolerance);
    ExpectedResult = 10800.0;
    EXPECT_NEAR(thisZoneSysEnergyDemand.OutputRequiredToCoolingSP, ExpectedResult, AcceptableTolerance);
}

TEST_F(EnergyPlusFixture, DownInterpolate4HistoryValues_Test)
{
    state->dataHVACGlobal->TimeStepSys = 0.125;
    state->dataHVACGlobal->TimeStepSysSec = state->dataHVACGlobal->TimeStepSys * Constant::rSecsInHour;
    state->init_state(*state);

    Real64 PriorTimeStep = 0.25;
    Real64 myVarValue = 5.0;
    Real64 HistoryValue1 = 1.0;
    Real64 HistoryValue2 = 2.0;
    Real64 HistoryValue3 = 3.0;
    Real64 DSHistoryValue1 = 0.0;
    Real64 DSHistoryValue2 = 0.0;
    Real64 DSHistoryValue3 = 0.0;
    Real64 DSHistoryValue4 = 0.0;

    EXPECT_NEAR(myVarValue, 5.0, 0.000001); // value after corrector and before simulation down-shifts
    DownInterpolate4HistoryValues(PriorTimeStep,
                                  state->dataHVACGlobal->TimeStepSys,
                                  HistoryValue1,
                                  HistoryValue2,
                                  HistoryValue3,
                                  myVarValue,
                                  DSHistoryValue1,
                                  DSHistoryValue2,
                                  DSHistoryValue3,
                                  DSHistoryValue4);
    EXPECT_NEAR(myVarValue, HistoryValue1, 0.000001); // setting up history terms for shortened time step simulation
    EXPECT_NEAR(DSHistoryValue1, 1.5, 0.000001);      // values are interpolated to provide history terms at the new time step
    EXPECT_NEAR(DSHistoryValue2, 2.0, 0.000001);
    EXPECT_NEAR(DSHistoryValue3, 2.5, 0.000001);
    EXPECT_NEAR(DSHistoryValue4, 3.0, 0.000001);

    std::array<Real64, 4> newValue = {0.0, 0.0, 0.0, 0.0};
    std::array<Real64, 4> oldValue = {DSHistoryValue1, DSHistoryValue2, DSHistoryValue3, DSHistoryValue4};
    Real64 returnValue = DownInterpolate4HistoryValues(PriorTimeStep, state->dataHVACGlobal->TimeStepSys, oldValue, newValue);
    EXPECT_NEAR(returnValue, oldValue[0], 0.000001); // setting up history terms for shortened time step simulation
    EXPECT_NEAR(newValue[0], 1.5, 0.000001);         // values are interpolated to provide history terms at the new time step
    EXPECT_NEAR(newValue[1], 1.75, 0.000001);
    EXPECT_NEAR(newValue[2], 2.0, 0.000001);
    EXPECT_NEAR(newValue[3], 2.25, 0.000001);
    EXPECT_NEAR(oldValue[0], DSHistoryValue1, 0.000001); // values are same as before
    EXPECT_NEAR(oldValue[1], DSHistoryValue2, 0.000001);
    EXPECT_NEAR(oldValue[2], DSHistoryValue3, 0.000001);
    EXPECT_NEAR(oldValue[3], DSHistoryValue4, 0.000001);
}

TEST_F(EnergyPlusFixture, HybridModel_processInverseModelMultpHMTest)
{
    state->init_state(*state);
    // Test added for fix to GitHub Issue #10508
    Real64 calcHMmult;
    Real64 calcHMsum = 0.0;
    Real64 calcHMcount = 0.0;
    Real64 calcHMavg = 0.0;
    Real64 expectedHMmult;
    Real64 expectedHMsum;
    Real64 expectedHMcount;
    Real64 expectedHMavg;
    int numZones = 1;
    Real64 constexpr allowableTolerance = 0.001;

    state->dataHeatBal->Zone.allocate(numZones);
    state->dataHeatBal->Zone(numZones).Name = "Hybrid Zone";
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(numZones);

    // Test 1: Multiplier is less than the minimum.  Reset to the minimum. Nothing added to averages.
    calcHMmult = 0.5;
    expectedHMmult = 1.0;
    expectedHMsum = 0.0;
    expectedHMcount = 0;
    expectedHMavg = 0.0;
    processInverseModelMultpHM(*state, calcHMmult, calcHMsum, calcHMcount, calcHMavg, numZones);
    EXPECT_NEAR(calcHMmult, expectedHMmult, allowableTolerance);
    EXPECT_NEAR(calcHMsum, expectedHMsum, allowableTolerance);
    EXPECT_NEAR(calcHMcount, expectedHMcount, allowableTolerance);
    EXPECT_NEAR(calcHMavg, expectedHMavg, allowableTolerance);
    EXPECT_EQ(state->dataZoneTempPredictorCorrector->zoneHeatBalance(numZones).hmThermalMassMultErrIndex, 0);

    // Test 2: Multiplier is equal to minimum.  Reset to the minimum. Nothing added to averages.
    calcHMmult = 1.0;
    expectedHMmult = 1.0;
    expectedHMsum = 0.0;
    expectedHMcount = 0;
    expectedHMavg = 0.0;
    processInverseModelMultpHM(*state, calcHMmult, calcHMsum, calcHMcount, calcHMavg, numZones);
    EXPECT_NEAR(calcHMmult, expectedHMmult, allowableTolerance);
    EXPECT_NEAR(calcHMsum, expectedHMsum, allowableTolerance);
    EXPECT_NEAR(calcHMcount, expectedHMcount, allowableTolerance);
    EXPECT_NEAR(calcHMavg, expectedHMavg, allowableTolerance);
    EXPECT_EQ(state->dataZoneTempPredictorCorrector->zoneHeatBalance(numZones).hmThermalMassMultErrIndex, 0);

    // Test 3: Multiplier is greater than minimum but less than maximum.  Set the statistical variables accordingly.
    calcHMmult = 10.0;
    expectedHMmult = 10.0;
    expectedHMsum = 10.0;
    expectedHMcount = 1;
    expectedHMavg = 10.0;
    processInverseModelMultpHM(*state, calcHMmult, calcHMsum, calcHMcount, calcHMavg, numZones);
    EXPECT_NEAR(calcHMmult, expectedHMmult, allowableTolerance);
    EXPECT_NEAR(calcHMsum, expectedHMsum, allowableTolerance);
    EXPECT_NEAR(calcHMcount, expectedHMcount, allowableTolerance);
    EXPECT_NEAR(calcHMavg, expectedHMavg, allowableTolerance);
    EXPECT_EQ(state->dataZoneTempPredictorCorrector->zoneHeatBalance(numZones).hmThermalMassMultErrIndex, 0);

    // Test 4: Multiplier is greater than maximum.  Produce an error message but still set the statistical variables accordingly.
    calcHMmult = 50.0;
    expectedHMmult = 50.0;
    expectedHMsum = 60.0;
    expectedHMcount = 2;
    expectedHMavg = 30.0;
    processInverseModelMultpHM(*state, calcHMmult, calcHMsum, calcHMcount, calcHMavg, numZones);
    EXPECT_NEAR(calcHMmult, expectedHMmult, allowableTolerance);
    EXPECT_NEAR(calcHMsum, expectedHMsum, allowableTolerance);
    EXPECT_NEAR(calcHMcount, expectedHMcount, allowableTolerance);
    EXPECT_NEAR(calcHMavg, expectedHMavg, allowableTolerance);
    EXPECT_NE(state->dataZoneTempPredictorCorrector->zoneHeatBalance(numZones).hmThermalMassMultErrIndex,
              0); // This is now set, won't be zero anymore
    std::string const error_string = delimited_string(
        {std::format("   ** Warning ** Version: missing in IDF, processing for EnergyPlus version=\"{}\"", DataStringGlobals::MatchVersion),
         "   ** Warning ** Hybrid model thermal mass multiplier higher than the limit for Hybrid Zone",
         "   **   ~~~   ** This means that the ratio of the zone air heat capacity for the current time step to the",
         "   **   ~~~   ** zone air heat storage is higher than the maximum limit of 30.0."});
    EXPECT_TRUE(compare_err_stream(error_string, true));

    // Test 5: Repeat of Test 1--verifying that it won't impact the statistical variables.  No error message.
    calcHMmult = 0.5;
    expectedHMmult = 1.0;
    expectedHMsum = 60.0;
    expectedHMcount = 2;
    expectedHMavg = 30.0;
    processInverseModelMultpHM(*state, calcHMmult, calcHMsum, calcHMcount, calcHMavg, numZones);
    EXPECT_NEAR(calcHMmult, expectedHMmult, allowableTolerance);
    EXPECT_NEAR(calcHMsum, expectedHMsum, allowableTolerance);
    EXPECT_NEAR(calcHMcount, expectedHMcount, allowableTolerance);
    EXPECT_NEAR(calcHMavg, expectedHMavg, allowableTolerance);
    EXPECT_NE(state->dataZoneTempPredictorCorrector->zoneHeatBalance(numZones).hmThermalMassMultErrIndex, 0);
}

TEST_F(EnergyPlusFixture, FillPredefinedTableOnThermostatSchedules_Test)
{
    state->init_state(*state);
    using namespace EnergyPlus::OutputReportPredefined;

    auto &orp = *state->dataOutRptPredefined;
    auto &dzc = *state->dataZoneCtrls;

    dzc.NumTempControlledZones = 4;
    dzc.TempControlledZone.allocate(dzc.NumTempControlledZones);

    dzc.TempControlledZone(1).ZoneName = "zoneA";
    dzc.TempControlledZone(1).Name = "stat A";

    dzc.TempControlledZone(1).setptTypeSched = Sched::AddScheduleConstant(*state, "control schedule A");
    dzc.TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleHeat].Name = "control A";
    dzc.TempControlledZone(1).setpts[(int)HVAC::SetptType::SingleHeat].heatSetptSched = Sched::AddScheduleConstant(*state, "SINGLEHEATSCH");

    dzc.TempControlledZone(2).ZoneName = "zoneB";
    dzc.TempControlledZone(2).Name = "stat B";
    dzc.TempControlledZone(2).setptTypeSched = Sched::AddScheduleConstant(*state, "control schedule B");
    dzc.TempControlledZone(2).setpts[(int)HVAC::SetptType::SingleCool].Name = "control B";
    dzc.TempControlledZone(2).setpts[(int)HVAC::SetptType::SingleCool].coolSetptSched = Sched::AddScheduleConstant(*state, "SINGLECOOLSCH");

    dzc.TempControlledZone(3).ZoneName = "zoneC";
    dzc.TempControlledZone(3).Name = "stat C";
    dzc.TempControlledZone(3).setptTypeSched = Sched::AddScheduleConstant(*state, "control schedule C");
    dzc.TempControlledZone(3).setpts[(int)HVAC::SetptType::SingleHeatCool].Name = "control C";
    dzc.TempControlledZone(3).setpts[(int)HVAC::SetptType::SingleHeatCool].heatSetptSched = Sched::AddScheduleConstant(*state, "SINGLEHEATCOOLSCH");
    dzc.TempControlledZone(3).setpts[(int)HVAC::SetptType::SingleHeatCool].coolSetptSched = Sched::GetSchedule(*state, "SINGLEHEATCOOLSCH");

    dzc.TempControlledZone(4).ZoneName = "zoneD";
    dzc.TempControlledZone(4).Name = "stat D";
    dzc.TempControlledZone(4).setptTypeSched = Sched::AddScheduleConstant(*state, "control schedule D");
    dzc.TempControlledZone(4).setpts[(int)HVAC::SetptType::DualHeatCool].Name = "control D";
    dzc.TempControlledZone(4).setpts[(int)HVAC::SetptType::DualHeatCool].heatSetptSched = Sched::AddScheduleConstant(*state, "DUALHEATCOOLHEATSCH");
    dzc.TempControlledZone(4).setpts[(int)HVAC::SetptType::DualHeatCool].coolSetptSched = Sched::AddScheduleConstant(*state, "DUALHEATCOOLCOOLSCH");

    FillPredefinedTableOnThermostatSchedules(*state);

    EXPECT_EQ("stat A", RetrievePreDefTableEntry(*state, orp.pdchStatName, "zoneA"));
    EXPECT_EQ("control schedule A", RetrievePreDefTableEntry(*state, orp.pdchStatCtrlTypeSchd, "zoneA"));
    EXPECT_EQ("SingleHeating", RetrievePreDefTableEntry(*state, orp.pdchStatSchdType1, "zoneA"));
    EXPECT_EQ("control A", RetrievePreDefTableEntry(*state, orp.pdchStatSchdTypeName1, "zoneA"));
    EXPECT_EQ("SINGLEHEATSCH", RetrievePreDefTableEntry(*state, orp.pdchStatSchdHeatName, "zoneA"));
    EXPECT_EQ("NOT FOUND", RetrievePreDefTableEntry(*state, orp.pdchStatSchdCoolName, "zoneA"));

    EXPECT_EQ("stat B", RetrievePreDefTableEntry(*state, orp.pdchStatName, "zoneB"));
    EXPECT_EQ("control schedule B", RetrievePreDefTableEntry(*state, orp.pdchStatCtrlTypeSchd, "zoneB"));
    EXPECT_EQ("SingleCooling", RetrievePreDefTableEntry(*state, orp.pdchStatSchdType1, "zoneB"));
    EXPECT_EQ("control B", RetrievePreDefTableEntry(*state, orp.pdchStatSchdTypeName1, "zoneB"));
    EXPECT_EQ("NOT FOUND", RetrievePreDefTableEntry(*state, orp.pdchStatSchdHeatName, "zoneB"));
    EXPECT_EQ("SINGLECOOLSCH", RetrievePreDefTableEntry(*state, orp.pdchStatSchdCoolName, "zoneB"));

    EXPECT_EQ("stat C", RetrievePreDefTableEntry(*state, orp.pdchStatName, "zoneC"));
    EXPECT_EQ("control schedule C", RetrievePreDefTableEntry(*state, orp.pdchStatCtrlTypeSchd, "zoneC"));
    EXPECT_EQ("SingleHeatCool", RetrievePreDefTableEntry(*state, orp.pdchStatSchdType1, "zoneC"));
    EXPECT_EQ("control C", RetrievePreDefTableEntry(*state, orp.pdchStatSchdTypeName1, "zoneC"));
    EXPECT_EQ("SINGLEHEATCOOLSCH", RetrievePreDefTableEntry(*state, orp.pdchStatSchdHeatName, "zoneC"));
    EXPECT_EQ("SINGLEHEATCOOLSCH", RetrievePreDefTableEntry(*state, orp.pdchStatSchdCoolName, "zoneC"));

    EXPECT_EQ("stat D", RetrievePreDefTableEntry(*state, orp.pdchStatName, "zoneD"));
    EXPECT_EQ("control schedule D", RetrievePreDefTableEntry(*state, orp.pdchStatCtrlTypeSchd, "zoneD"));
    EXPECT_EQ("DualSetPointWithDeadBand", RetrievePreDefTableEntry(*state, orp.pdchStatSchdType1, "zoneD"));
    EXPECT_EQ("control D", RetrievePreDefTableEntry(*state, orp.pdchStatSchdTypeName1, "zoneD"));
    EXPECT_EQ("DUALHEATCOOLHEATSCH", RetrievePreDefTableEntry(*state, orp.pdchStatSchdHeatName, "zoneD"));
    EXPECT_EQ("DUALHEATCOOLCOOLSCH", RetrievePreDefTableEntry(*state, orp.pdchStatSchdCoolName, "zoneD"));
}

TEST_F(EnergyPlusFixture, GetZoneAirSetPoints_Test)
{
    // Test for Fix of Defect #11122: User file crashes with ZoneControl:Thermostat but no ThermostatSetpoint:* objects
    std::string const idf_objects = delimited_string({
        "ScheduleTypeLimits,",
        "  Any Number;              !- Name",
        " ",
        "ScheduleTypeLimits,",
        " Control Type,            !- Name",
        " 0,                       !- Lower Limit Value",
        " 4,                       !- Upper Limit Value",
        " DISCRETE;                !- Numeric Type",
        " ",
        "Schedule:Compact,",
        " ZONE CONTROL TYPE SCHED, !- Name",
        " Control Type,            !- Schedule Type Limits Name",
        " Through: 12/31,          !- Field 1",
        " For: AllDays,            !- Field 2",
        " Until: 10:00, 0.0,",
        " Until: 12:00, 2.0,"
        " Until: 14:00, 3.0,"
        " Until: 18:00, 1.0,"
        " Until: 24:00, 4.0;",
        " ",
        "Schedule:Compact,",
        " HeatingSetpoints,                  !- Name",
        " Any Number,               !- Schedule Type Limits Name",
        " Through: 12/31,           !- Field 1",
        " For: AllDays,             !- Field 2",
        " Until: 24:00, 20.0;       !- Field 26",
        " ",
        "Schedule:Compact,",
        " CoolingSetpoints,                  !- Name",
        " Any Number,               !- Schedule Type Limits Name",
        " Through: 12/31,           !- Field 1",
        " For: AllDays,             !- Field 2",
        " Until: 24:00, 24.0;       !- Field 26",
        " ",
        "Schedule:Compact,",
        " HeatCoolSetpoints,                  !- Name",
        " Any Number,               !- Schedule Type Limits Name",
        " Through: 12/31,           !- Field 1",
        " For: AllDays,             !- Field 2",
        " Until: 24:00, 22.0;       !- Field 26",
        " ",
        "ThermostatSetpoint:SingleHeating,",
        " SingleHeatingSetpoints,",
        " HeatingSetpoints;",
        " ",
        "ThermostatSetpoint:SingleCooling,",
        " SingleCoolingSetpoints,",
        " CoolingSetpoints;",
        " ",
        "ThermostatSetpoint:SingleHeatingOrCooling,",
        " HeatCoolSetpoints,",
        " HeatCoolSetpoints;",
        " ",
        "ThermostatSetpoint:DualSetpoint,",
        " DualSetpoints,",
        " HeatingSetpoints,",
        " CoolingSetpoints;",
        " ",
        "ZoneControl:Thermostat,",
        " TheZone Thermostat,",
        " TheZone,",
        " ZONE CONTROL TYPE SCHED,"
        " ,",
        " ThermostatSetpoint:SingleHeating,",
        " SingleHeatingSetpoints,",
        " ThermostatSetpoint:SingleCooling,",
        " SingleCoolingSetpoints,",
        " ThermostatSetpoint:SingleHeatingOrCooling,",
        " HeatCoolSetpoints,",
        " ThermostatSetpoint:DualSetpoint,",
        " DualSetpoints;",
        " ",
        "ZoneControl:Thermostat,",
        " AnotherZone Thermostat,",
        " AnotherZone,",
        " ZONE CONTROL TYPE SCHED,",
        " ,",
        " ThermostatSetpoint:SingleHeating,",
        " ThisIsInvalid;" // This is an error because this ThermostatSetpoint:SingleHeating object does NOT exist (cause of defect)
        " ",
        "Zone,",
        "  TheZone,  !- Name",
        "  0,        !- Direction of Relative North {deg}",
        "  0,        !- X Origin {m}",
        "  0,        !- Y Origin {m}",
        "  0,        !- Z Origin {m}",
        "  1,        !- Type",
        "  1;        !- Multiplier",
        " ",
        "Zone,",
        "  AnotherZone,  !- Name",
        "  0,        !- Direction of Relative North {deg}",
        "  0,        !- X Origin {m}",
        "  0,        !- Y Origin {m}",
        "  0,        !- Z Origin {m}",
        "  1,        !- Type",
        "  1;        !- Multiplier",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    state->init_state(*state); // read schedules (this calls ProcessScheduleInput via ScheduleManagerData::init_state)

    bool errFlag;
    GetZoneData(*state, errFlag);

    ASSERT_THROW(GetZoneAirSetPoints(*state), std::runtime_error);

    EXPECT_TRUE(compare_err_stream_substring("ZoneControl:Thermostat = ANOTHERZONE THERMOSTAT, control name = THISISINVALID was not found in "
                                             "ThermostatSetpoint object type = ThermostatSetpoint:SingleHeating.",
                                             true));
}

TEST_F(EnergyPlusFixture, GetZoneAirSetPoints_CutoutDifferentialIgnoredForSingleHeatingOrCooling)
{
    std::string const idf_objects = delimited_string({
        "ScheduleTypeLimits,",
        "  Control Type,",
        "  0,",
        "  4,",
        "  Discrete;",
        "",
        "Schedule:Constant,",
        "  Zone Control Type Schedule,",
        "  Control Type,",
        "  3;",
        "",
        "Schedule:Constant,",
        "  Setpoint Schedule,",
        "  ,",
        "  22.0;",
        "",
        "ThermostatSetpoint:SingleHeatingOrCooling,",
        "  Combined Setpoint,",
        "  Setpoint Schedule;",
        "",
        "ZoneControl:Thermostat,",
        "  Zone Thermostat,",
        "  Zone,",
        "  Zone Control Type Schedule,",
        "  1.0,",
        "  ThermostatSetpoint:SingleHeatingOrCooling,",
        "  Combined Setpoint;",
        "",
        "Zone,",
        "  Zone,",
        "  0, 0, 0, 0,",
        "  1,",
        "  1;",
    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    bool errorsFound = false;
    GetZoneData(*state, errorsFound);
    ASSERT_FALSE(errorsFound);

    GetZoneAirSetPoints(*state);

    EXPECT_TRUE(compare_err_stream_substring(
        "Temperature Difference Between Cutout And Setpoint will not be applied to ThermostatSetpoint:SingleHeatingOrCooling.", true));
}

TEST_F(EnergyPlusFixture, GetZoneAirSetPoints_ITEApproachTempWarning)
{
    // issue 10594: Zone cooling setpoint is bypassed when an ITE object uses FlowControlWithApproachTemperatures. Verify the user is warned.
    std::string const idf_objects = delimited_string({
        "ScheduleTypeLimits,",
        "  Any Number;              !- Name",
        " ",
        "ScheduleTypeLimits,",
        " Control Type,            !- Name",
        " 0,                       !- Lower Limit Value",
        " 4,                       !- Upper Limit Value",
        " DISCRETE;                !- Numeric Type",
        " ",
        "Schedule:Compact,",
        " ZONE CONTROL TYPE SCHED, !- Name",
        " Control Type,            !- Schedule Type Limits Name",
        " Through: 12/31,          !- Field 1",
        " For: AllDays,            !- Field 2",
        " Until: 24:00, 4.0;       !- Field 3",
        " ",
        "Schedule:Compact,",
        " HeatingSetpoints,        !- Name",
        " Any Number,              !- Schedule Type Limits Name",
        " Through: 12/31,          !- Field 1",
        " For: AllDays,            !- Field 2",
        " Until: 24:00, 20.0;      !- Field 3",
        " ",
        "Schedule:Compact,",
        " CoolingSetpoints,        !- Name",
        " Any Number,              !- Schedule Type Limits Name",
        " Through: 12/31,          !- Field 1",
        " For: AllDays,            !- Field 2",
        " Until: 24:00, 23.0;      !- Field 3",
        " ",
        "ThermostatSetpoint:DualSetpoint,",
        " DualSetpoints,",
        " HeatingSetpoints,",
        " CoolingSetpoints;",
        " ",
        "ZoneControl:Thermostat,",
        " East Zone Thermostat,",
        " East Zone,",
        " ZONE CONTROL TYPE SCHED,",
        " ,",
        " ThermostatSetpoint:DualSetpoint,",
        " DualSetpoints;",
        " ",
        "Zone,",
        "  East Zone,  !- Name",
        "  0, 0, 0, 0, !- Origin",
        "  1,          !- Type",
        "  1;          !- Multiplier",
    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    bool errFlag;
    GetZoneData(*state, errFlag);

    // Emulate what GetInternalHeatGainsInput does for an ITE object with Air Flow Calculation Method = FlowControlWithApproachTemperatures
    state->dataHeatBal->TotITEquip = 1;
    state->dataHeatBal->ZoneITEq.allocate(1);
    state->dataHeatBal->ZoneITEq(1).Name = "EASTDATACENTER_EQUIP";
    state->dataHeatBal->ZoneITEq(1).ZonePtr = 1;
    state->dataHeatBal->ZoneITEq(1).FlowControlWithApproachTemps = true;
    state->dataHeatBal->Zone(1).HasAdjustedReturnTempByITE = true;

    GetZoneAirSetPoints(*state);

    EXPECT_TRUE(compare_err_stream_substring("EASTDATACENTER_EQUIP", false));
    EXPECT_TRUE(compare_err_stream_substring("EAST ZONE THERMOSTAT", false));
    EXPECT_TRUE(compare_err_stream_substring("The zone cooling setpoint is ignored for this zone", false));
    EXPECT_TRUE(compare_err_stream_substring("FlowFromSystem", true));
}

TEST_F(EnergyPlusFixture, GetZoneAirSetPoints_ITEApproachTempNoWarningForInactiveCoolingControl)
{
    // A cooling-capable setpoint may be declared but never selected by the control type schedule. Do not warn unless cooling
    // control is active.
    std::string const idf_objects = delimited_string({
        "ScheduleTypeLimits,",
        "  Control Type,           !- Name",
        "  0,                      !- Lower Limit Value",
        "  4,                      !- Upper Limit Value",
        "  DISCRETE;               !- Numeric Type",
        " ",
        "Schedule:Constant,",
        "  Zone Control Type Sched,!- Name",
        "  Control Type,           !- Schedule Type Limits Name",
        "  1;                      !- Hourly Value",
        " ",
        "Schedule:Constant,",
        "  Heating Setpoints,      !- Name",
        "  ,                       !- Schedule Type Limits Name",
        "  20.0;                   !- Hourly Value",
        " ",
        "Schedule:Constant,",
        "  Cooling Setpoints,      !- Name",
        "  ,                       !- Schedule Type Limits Name",
        "  23.0;                   !- Hourly Value",
        " ",
        "ThermostatSetpoint:SingleHeating,",
        "  Heating Only Setpoint,  !- Name",
        "  Heating Setpoints;      !- Setpoint Temperature Schedule Name",
        " ",
        "ThermostatSetpoint:DualSetpoint,",
        "  Inactive Dual Setpoints,!- Name",
        "  Heating Setpoints,      !- Heating Setpoint Temperature Schedule Name",
        "  Cooling Setpoints;      !- Cooling Setpoint Temperature Schedule Name",
        " ",
        "ZoneControl:Thermostat,",
        "  East Zone Thermostat,   !- Name",
        "  East Zone,              !- Zone or ZoneList or Space or SpaceList Name",
        "  Zone Control Type Sched,!- Control Type Schedule Name",
        "  ,                       !- Temperature Difference Between Cutout And Setpoint",
        "  ThermostatSetpoint:SingleHeating, !- Control 1 Object Type",
        "  Heating Only Setpoint,  !- Control 1 Name",
        "  ThermostatSetpoint:DualSetpoint, !- Control 2 Object Type",
        "  Inactive Dual Setpoints;!- Control 2 Name",
        " ",
        "Zone,",
        "  East Zone,  !- Name",
        "  0, 0, 0, 0, !- Origin",
        "  1,          !- Type",
        "  1;          !- Multiplier",
    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    bool errFlag;
    GetZoneData(*state, errFlag);

    state->dataHeatBal->TotITEquip = 1;
    state->dataHeatBal->ZoneITEq.allocate(1);
    state->dataHeatBal->ZoneITEq(1).Name = "EASTDATACENTER_EQUIP";
    state->dataHeatBal->ZoneITEq(1).ZonePtr = 1;
    state->dataHeatBal->ZoneITEq(1).FlowControlWithApproachTemps = true;
    state->dataHeatBal->Zone(1).HasAdjustedReturnTempByITE = true;

    GetZoneAirSetPoints(*state);

    EXPECT_FALSE(compare_err_stream_substring("The zone cooling setpoint is ignored for this zone", true, false));
}

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_solveAirTemp)
{
    // The zone air temperature solution should satisfy the zone air heat balance for each zone air solution algorithm
    ZoneTempPredictorCorrector::ZoneHeatBalanceData zoneHB;
    zoneHB.AirPowerCap = 500.0;
    zoneHB.ZTM = {24.0, 23.5, 23.0, 0.0};
    zoneHB.T1 = 24.0;
    zoneHB.ZT = 22.0;
    constexpr Real64 tempDepCoef = 300.0;
    constexpr Real64 tempIndCoef = 7000.0;

    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::ThirdOrder;
    Real64 T = zoneHB.solveAirTemp(*state, tempDepCoef, tempIndCoef);
    EXPECT_NEAR(zoneHB.AirPowerCap * ((11.0 / 6.0) * T - 3.0 * zoneHB.ZTM[0] + 1.5 * zoneHB.ZTM[1] - zoneHB.ZTM[2] / 3.0),
                tempIndCoef - tempDepCoef * T,
                1.0e-8);

    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::AnalyticalSolution;
    T = zoneHB.solveAirTemp(*state, tempDepCoef, tempIndCoef);
    Real64 const steadyStateTemp = tempIndCoef / tempDepCoef;
    EXPECT_NEAR(steadyStateTemp + (zoneHB.T1 - steadyStateTemp) * std::exp(-tempDepCoef / zoneHB.AirPowerCap), T, 1.0e-10);
    EXPECT_NEAR(zoneHB.T1 + tempIndCoef / zoneHB.AirPowerCap, zoneHB.solveAirTemp(*state, 0.0, tempIndCoef), 1.0e-10);

    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::EulerMethod;
    T = zoneHB.solveAirTemp(*state, tempDepCoef, tempIndCoef);
    EXPECT_NEAR(zoneHB.AirPowerCap * (T - zoneHB.T1), tempIndCoef - tempDepCoef * T, 1.0e-8);
}

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_calcMoistLoadToSetPoint)
{
    // Adding the moisture load to the moisture balance should result in the setpoint humidity ratio at the end of the time step (the
    // corrector's solution) for each zone air solution algorithm
    ZoneTempPredictorCorrector::ZoneHeatBalanceData zoneHB;
    zoneHB.MoistDepCoef = 0.03;
    zoneHB.MoistIndCoef = 0.0006;
    zoneHB.AirMoistCap = 0.15;
    zoneHB.WPrevZoneTSTemp = {0.0100, 0.0098, 0.0097, 0.0};
    zoneHB.W1 = 0.0100;
    constexpr Real64 humRatSetPoint = 0.0093;
    Real64 const A = zoneHB.MoistDepCoef;
    Real64 const C = zoneHB.AirMoistCap;

    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::ThirdOrder;
    Real64 load = zoneHB.calcMoistLoadToSetPoint(*state, humRatSetPoint);
    EXPECT_LT(load, 0.0); // dehumidification
    Real64 B = zoneHB.MoistIndCoef + load;
    EXPECT_NEAR(humRatSetPoint,
                (B + C * (3.0 * zoneHB.WPrevZoneTSTemp[0] - 1.5 * zoneHB.WPrevZoneTSTemp[1] + zoneHB.WPrevZoneTSTemp[2] / 3.0)) /
                    ((11.0 / 6.0) * C + A),
                1.0e-12);

    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::AnalyticalSolution;
    load = zoneHB.calcMoistLoadToSetPoint(*state, humRatSetPoint);
    EXPECT_LT(load, 0.0);
    B = zoneHB.MoistIndCoef + load;
    EXPECT_NEAR(humRatSetPoint, (zoneHB.W1 - B / A) * std::exp(-A / C) + B / A, 1.0e-12);

    zoneHB.MoistDepCoef = 0.0;
    load = zoneHB.calcMoistLoadToSetPoint(*state, humRatSetPoint);
    EXPECT_LT(load, 0.0);
    B = zoneHB.MoistIndCoef + load;
    EXPECT_NEAR(humRatSetPoint, zoneHB.W1 + B / C, 1.0e-12);
    zoneHB.MoistDepCoef = A;

    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::EulerMethod;
    load = zoneHB.calcMoistLoadToSetPoint(*state, humRatSetPoint);
    EXPECT_LT(load, 0.0);
    B = zoneHB.MoistIndCoef + load;
    EXPECT_NEAR(humRatSetPoint, (C * zoneHB.W1 + B) / (C + A), 1.0e-12);
}

TEST_F(EnergyPlusFixture, ZoneTempPredictorCorrector_calcPredictedHumidityRatio_SavesRHSetPoint)
{
    // The predictor saves the dehumidifying relative humidity setpoint and moisture balance coefficients so that ZoneHVAC:Dehumidifier:DX can
    // re-evaluate the relative humidity setpoint at the end-of-time-step air temperature
    state->init_state(*state);

    int constexpr zoneNum = 1;
    state->dataGlobal->NumOfZones = 1;
    state->dataHeatBal->Zone.allocate(1);
    auto &zone = state->dataHeatBal->Zone(zoneNum);
    zone.Name = "ZONE 1";
    zone.Volume = 400.0;
    zone.humidityControlZoneIndex = 1;

    state->dataZoneCtrls->NumHumidityControlZones = 1;
    state->dataZoneCtrls->HumidityControlZone.allocate(1);
    auto &humidistat = state->dataZoneCtrls->HumidityControlZone(1);
    humidistat.ControlName = "HUMIDISTAT 1";
    humidistat.ActualZoneNum = zoneNum;
    humidistat.humidityControlVariableType = HumidityCtrlVarType::RelativeHumidity;
    humidistat.humidifyingSched = Sched::AddScheduleConstant(*state, "HUMIDIFYING SETPOINT", 30.0);
    humidistat.dehumidifyingSched = Sched::AddScheduleConstant(*state, "DEHUMIDIFYING SETPOINT", 55.0);

    state->dataZoneEnergyDemand->ZoneSysMoistureDemand.allocate(1);
    state->dataHeatBalFanSys->SumLatentHTRadSys.allocate(1);
    state->dataHeatBalFanSys->SumLatentHTRadSys(zoneNum) = 0.0;
    state->dataHeatBalFanSys->SumLatentPool.allocate(1);
    state->dataHeatBalFanSys->SumLatentPool(zoneNum) = 0.0;
    state->dataRoomAir->AirModel.allocate(1);
    state->dataRoomAir->AirModel(zoneNum).AirModel = RoomAirModel::Mixing;
    state->dataEnvrn->OutBaroPress = 101325.0;
    state->dataEnvrn->OutHumRat = 0.015;
    state->dataHVACGlobal->TimeStepSysSec = Constant::rSecsInHour;
    state->dataHeatBal->ZoneAirSolutionAlgo = DataHeatBalance::SolutionAlgo::ThirdOrder;

    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    auto &zoneHB = state->dataZoneTempPredictorCorrector->zoneHeatBalance(zoneNum);
    zoneHB.ZT = 24.0;
    zoneHB.airHumRat = 0.0105;
    zoneHB.WPrevZoneTSTemp = {0.0105, 0.0105, 0.0105, 0.0105};
    zoneHB.latentGain = 100.0;
    zoneHB.OAMFL = 0.02;

    auto &moistDemand = state->dataZoneEnergyDemand->ZoneSysMoistureDemand(zoneNum);

    zoneHB.calcPredictedHumidityRatio(*state, 0.0, zoneNum);
    Real64 const setPointW = Psychrometrics::PsyWFnTdbRhPb(*state, 24.0, 0.55, 101325.0);
    EXPECT_DOUBLE_EQ(55.0, zoneHB.dehumidSetPointRH);
    EXPECT_NEAR(setPointW, zoneHB.dehumidSetPointW, 1.0e-12);
    EXPECT_DOUBLE_EQ(1.0, zoneHB.dehumidSupplyFrac);
    EXPECT_DOUBLE_EQ(0.02, zoneHB.MoistDepCoef);
    Real64 const rhoAir = Psychrometrics::PsyRhoAirFnPbTdbW(*state, 101325.0, 24.0, 0.0105);
    EXPECT_NEAR(rhoAir * zone.Volume / Constant::rSecsInHour, zoneHB.AirMoistCap, 1.0e-12);
    Real64 const loadToDehumidSP = zoneHB.calcMoistLoadToSetPoint(*state, zoneHB.dehumidSetPointW);
    EXPECT_LT(loadToDehumidSP, 0.0);
    EXPECT_NEAR(loadToDehumidSP, moistDemand.OutputRequiredToDehumidifyingSP, 1.0e-12);

    // Only a fraction of the system output reaches the control node with the RoomAirflowNetwork model
    zoneHB.calcPredictedHumidityRatio(*state, 0.6, zoneNum);
    EXPECT_DOUBLE_EQ(55.0, zoneHB.dehumidSetPointRH);
    EXPECT_DOUBLE_EQ(0.6, zoneHB.dehumidSupplyFrac);
    EXPECT_NEAR(loadToDehumidSP / 0.6, moistDemand.OutputRequiredToDehumidifyingSP, 1.0e-12);

    // Dew-point setpoints don't depend on air temperature, so there is no relative humidity setpoint to re-evaluate
    humidistat.humidityControlVariableType = HumidityCtrlVarType::DewPoint;
    humidistat.humidifyingSched->currentVal = 5.0;
    humidistat.dehumidifyingSched->currentVal = 14.0;
    zoneHB.calcPredictedHumidityRatio(*state, 0.0, zoneNum);
    EXPECT_DOUBLE_EQ(0.0, zoneHB.dehumidSetPointRH);
    EXPECT_LT(moistDemand.OutputRequiredToDehumidifyingSP, 0.0);
}

#ifdef GET_OUT
TEST_F(EnergyPlusFixture, FillPredefinedTableOnThermostatSchedules_MultipleControls)
{
    using namespace EnergyPlus::OutputReportPredefined;

    auto &orp = *state->dataOutRptPredefined;
    auto &dzc = *state->dataZoneCtrls;

    constexpr int NumControlTypes = 4;
    dzc.NumTempControlledZones = NumControlTypes;
    dzc.TempControlledZone.allocate(dzc.NumTempControlledZones);

    // [1, 2, 3, 4]
    std::vector<int> order(NumControlTypes);
    std::iota(order.begin(), order.end(), 1);
    for (size_t i = 0; i < order.size(); ++i) {
        char zoneLetter = char(int('A') + i);
        // Simple left rotate: [2, 3, 4, 1], etc
        std::rotate(order.begin(), std::next(order.begin()), order.end());
        auto &tcz = dzc.TempControlledZone(i + 1);

        const std::string ZoneName = std::format("ZONE {}", zoneLetter);
        tcz.ZoneName = ZoneName;
        tcz.Name = std::format("TSTAT {}", zoneLetter);
        tcz.ControlTypeSchedName = state->dataScheduleMgr->Schedule(CTSchedIndex).Name;
        tcz.CTSchedIndex = CTSchedIndex;
        tcz.NumControlTypes = NumControlTypes;
        tcz.ControlTypeEnum.allocate(NumControlTypes);
        tcz.ControlTypeName.allocate(NumControlTypes);

        tcz.ControlTypeEnum(order.at(0)) = HVAC::ThermostatType::SingleHeating;
        tcz.ControlTypeName(order.at(0)) = "SINGLEHEATING CTRL";
        tcz.SchIndx_SingleHeatSetPoint = SingleHeatingSchIndex;

        tcz.ControlTypeEnum(order.at(1)) = HVAC::ThermostatType::SingleCooling;
        tcz.ControlTypeName(order.at(1)) = "SINGLECOOLING CTRL";
        tcz.SchIndx_SingleCoolSetPoint = SingleCoolingSchIndex;

        tcz.ControlTypeEnum(order.at(2)) = HVAC::ThermostatType::SingleHeatCool;
        tcz.ControlTypeName(order.at(2)) = "SINGLEHEATCOOL CTRL";
        tcz.SchIndx_SingleHeatCoolSetPoint = SingleHeatCoolSchIndex;

        tcz.ControlTypeEnum(order.at(3)) = HVAC::ThermostatType::DualSetPointWithDeadBand;
        tcz.ControlTypeName(order.at(3)) = "DUALSETPOINTWITHDEADBAND CTRL";
        tcz.SchIndx_DualSetPointWDeadBandHeat = DualSetPointWDeadBandHeatSchIndex;
        tcz.SchIndx_DualSetPointWDeadBandCool = DualSetPointWDeadBandCoolSchIndex;
    }

    FillPredefinedTableOnThermostatSchedules(*state);

    for (size_t i = 0; i < order.size(); ++i) {
        char zoneLetter = char(int('A') + i);
        const std::string ZoneName = std::format("ZONE {}", zoneLetter);
        EXPECT_EQ(std::format("TSTAT {}", zoneLetter), RetrievePreDefTableEntry(*state, orp.pdchStatName, ZoneName)) << "Failed for " << ZoneName;
        EXPECT_EQ("CONTROL SCHEDULE", RetrievePreDefTableEntry(*state, orp.pdchStatCtrlTypeSchd, ZoneName)) << "Failed for " << ZoneName;
        EXPECT_EQ("DualSetPointWithDeadBand, SingleCooling, SingleHeatCool, SingleHeating",
                  RetrievePreDefTableEntry(*state, orp.pdchStatSchdType1, ZoneName))
            << "Failed for " << ZoneName;
        EXPECT_EQ("DUALSETPOINTWITHDEADBAND CTRL, SINGLECOOLING CTRL, SINGLEHEATCOOL CTRL, SINGLEHEATING CTRL",
                  RetrievePreDefTableEntry(*state, orp.pdchStatSchdTypeName1, ZoneName))
            << "Failed for " << ZoneName;
        EXPECT_EQ("DUALSETPOINTWDEADBANDHEATSCH, SINGLEHEATCOOLSCH, SINGLEHEATINGSCH",
                  RetrievePreDefTableEntry(*state, orp.pdchStatSchdHeatName, ZoneName))
            << "Failed for " << ZoneName;
        EXPECT_EQ("DUALSETPOINTWDEADBANDCOOLSCH, SINGLECOOLINGSCH, SINGLEHEATCOOLSCH",
                  RetrievePreDefTableEntry(*state, orp.pdchStatSchdCoolName, ZoneName))
            << "Failed for " << ZoneName;
    }
}
#endif // GET_OUT
