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

// EnergyPlus::IndoorIceRink Unit Tests

#include <gtest/gtest.h>

// C++ Headers
#include <cmath>
#include <format>
#include <string>
#include <string_view>

// EnergyPlus Headers
#include "Fixtures/EnergyPlusFixture.hh"
#include <EnergyPlus/BranchNodeConnections.hh>
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataEnvironment.hh>
#include <EnergyPlus/DataErrorTracking.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/DataHVACGlobals.hh>
#include <EnergyPlus/DataHeatBalSurface.hh>
#include <EnergyPlus/DataHeatBalance.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/DataSizing.hh>
#include <EnergyPlus/DataSurfaces.hh>
#include <EnergyPlus/FluidProperties.hh>
#include <EnergyPlus/IndoorIceRink.hh>
#include <EnergyPlus/Plant/DataPlant.hh>
#include <EnergyPlus/Psychrometrics.hh>
#include <EnergyPlus/SimulationManager.hh>
#include <EnergyPlus/ZoneTempPredictorCorrector.hh>

using namespace EnergyPlus;
using namespace EnergyPlus::IndoorIceRink;

// One zone of 20 m x 10 m x 5 m. Its floor is the rink. The outdoor conditions and the internal gains are constant, so the day ends in a steady
// state.
static std::string const practiceRink = R"IDF(
  Timestep, 6;
  Building, Practice Rink, 0, Suburbs, 0.04, 0.004, MinimalShadowing, 60, 6;
  Site:Location, San Francisco, 37.62, -122.40, -8, 2;
  SizingPeriod:DesignDay, Winter, 1, 21, WinterDesignDay, 3.8, 0, , , Wetbulb, 3.8, , , , , 101301, 2.2, 150, No, No, No, ASHRAEClearSky, , , , , 0;
  GlobalGeometryRules, UpperLeftCorner, Counterclockwise, World;

  ScheduleTypeLimits, Any Number;
  Schedule:Constant, Always On, Any Number, 1;
  Schedule:Constant, Never, Any Number, 0;
  Schedule:Constant, Negative, Any Number, -1;
  Schedule:Constant, Thermostat Type, Any Number, 4;
  Schedule:Constant, Heating Setpoint, Any Number, 8;
  Schedule:Constant, Cooling Setpoint, Any Number, 24;
  Schedule:Constant, Setpoint, Any Number, -5;
  Schedule:Compact, Resurfacings, Any Number, Through: 12/31, For: AllDays, Until: 23:50, 0, Until: 24:00, 6;

  Material, Panel, Rough, 0.1, 0.04, 40, 1400;
  Material, Insulation, Rough, 0.1, 0.035, 30, 1400;
  Material, Concrete, Rough, 0.05, 1.7, 2300, 900;
  Material, Ice, VerySmooth, 0.025, 2.2, 917, 2100, 0.95;
  Construction, Panels, Panel;
  Construction, Rink, Insulation, Concrete, Concrete, Ice;
  ConstructionProperty:InternalHeatSource, Rink Pipes, Rink, 2, 2, 1, 0.1;

  BuildingSurface:Detailed, South, Wall, Panels, Arena, , Outdoors, , NoSun, NoWind, 0.5, 4, 0,0,5, 0,0,0, 20,0,0, 20,0,5;
  BuildingSurface:Detailed, East, Wall, Panels, Arena, , Outdoors, , NoSun, NoWind, 0.5, 4, 20,0,5, 20,0,0, 20,10,0, 20,10,5;
  BuildingSurface:Detailed, North, Wall, Panels, Arena, , Outdoors, , NoSun, NoWind, 0.5, 4, 20,10,5, 20,10,0, 0,10,0, 0,10,5;
  BuildingSurface:Detailed, West, Wall, Panels, Arena, , Outdoors, , NoSun, NoWind, 0.5, 4, 0,10,5, 0,10,0, 0,0,0, 0,0,5;
  BuildingSurface:Detailed, Roof, Roof, Panels, Arena, , Outdoors, , NoSun, NoWind, 0, 4, 0,10,5, 0,0,5, 20,0,5, 20,10,5;
  SurfaceProperty:OtherSideCoefficients, Heated Ground, 0, 5, 1, 0, 0, 0, 0;

  OtherEquipment, Dry Gains, None, Arena, Always On, EquipmentLevel, 1000, , , 0, 0.5, 0;
  OtherEquipment, Moist Gains, None, Arena, Always On, EquipmentLevel, 500, , , 1, 0, 0;

  ZoneControl:Thermostat, Thermostat, Arena, Thermostat Type, , ThermostatSetpoint:DualSetpoint, Setpoints;
  ThermostatSetpoint:DualSetpoint, Setpoints, Heating Setpoint, Cooling Setpoint;
  ZoneHVAC:EquipmentConnections, Arena, Arena Equipment, Arena Inlet Node, , Arena Node, Arena Return Node;
  ZoneHVAC:EquipmentList, Arena Equipment, SequentialLoad, ZoneHVAC:IdealLoadsAirSystem, Arena Air System, 1, 1;
  ZoneHVAC:IdealLoadsAirSystem, Arena Air System, , Arena Inlet Node;

  FluidProperties:GlycolConcentration, Brine, EthyleneGlycol, , 0.40;
  Sizing:Plant, Brine Loop, Cooling, -9, 2;
  SetpointManager:Scheduled, Brine Setpoint Manager, Temperature, Brine Temperature, Supply Outlet Node;
  PlantEquipmentOperationSchemes, Brine Operation, PlantEquipmentOperation:CoolingLoad, Brine Cooling, Always On;
  PlantEquipmentOperation:CoolingLoad, Brine Cooling, 0, 1000000000, Brine Chillers;
  PlantEquipmentList, Brine Chillers, Chiller:ConstantCOP, Chiller;
  BranchList, Supply Branches, Supply Branch;
  Branch, Supply Branch, , Pump:VariableSpeed, Pump, Supply Inlet Node, Pump Outlet Node, Chiller:ConstantCOP, Chiller, Pump Outlet Node, Supply Outlet Node;
  BranchList, Demand Branches, Rink Branch;
  Branch, Rink Branch, , IceRink:Indoor, Main Rink, Rink Inlet Node, Rink Outlet Node;
  Pump:VariableSpeed, Pump, Supply Inlet Node, Pump Outlet Node, autosize, 200000, autosize, 0.9, 0, 0, 1, 0, 0, 0, Intermittent;
  Chiller:ConstantCOP, Chiller, autosize, 2.7, autosize, , Pump Outlet Node, Supply Outlet Node, Condenser Inlet Node, Condenser Outlet Node, AirCooled, NotModulated;
  OutdoorAir:Node, Condenser Inlet Node;

  Output:Variable, *, Ice Rink Heat Extraction Rate, Hourly;
)IDF";

struct RinkModel
{
    std::string zoneSizing = "No";
    std::string zoneMultiplier = "1";
    std::string floorBoundary = "OtherSideCoefficients, Heated Ground";
    std::string brineTemperature = "-9";
    std::string loopFluid = "UserDefinedFluidType, Brine";
    std::string availability = "";
    std::string surface = "Rink Floor";
    std::string flowRate = "autosize";
    std::string pipeDiameters = "0.0204, 0.025";
    std::string control = "IceSurfaceTemperature, Setpoint";
    std::string resurfacing = "";
    std::string more = "";

    std::string idf() const
    {
        return practiceRink + this->more + "SimulationControl, " + this->zoneSizing + ", No, Yes, Yes, No;\n" + "Zone, Arena, 0, 0, 0, 0, 1, " +
               this->zoneMultiplier + ";\n" + "Schedule:Constant, Brine Temperature, Any Number, " + this->brineTemperature + ";\n" +
               "BuildingSurface:Detailed, Rink Floor, Floor, Rink, Arena, , " + this->floorBoundary +
               ", NoSun, NoWind, 0, 4, 0,10,0, 20,10,0, 20,0,0, 0,0,0;\n" + "PlantLoop, Brine Loop, " + this->loopFluid +
               ", Brine Operation, Supply Outlet Node, 30, -20, autosize, 0, autocalculate, Supply Inlet Node, Supply Outlet Node, Supply Branches, "
               ", "
               "Rink Inlet Node, Rink Outlet Node, Demand Branches, , SequentialLoad;\n" +
               "IceRink:Indoor, Main Rink, " + this->availability + ", " + this->surface + ", Rink Inlet Node, Rink Outlet Node, " + this->flowRate +
               ", 190, 0, " + this->pipeDiameters + ", 0.33, 120, " + this->control + ", " + this->resurfacing + ", 0.00025, 30;\n";
    }
};

// Heat balance of the fluid, the floor and the zone air at the end of a day with constant conditions
static void checkSteadyRink(EnergyPlusData &state)
{
    auto const &rink = state.dataIndoorIceRink->rinks.at(0);
    auto const &surfaces = *state.dataHeatBalSurf;

    EXPECT_EQ(0, state.dataErrTracking->TotalWarningErrors);
    EXPECT_EQ(0, state.dataErrTracking->TotalSevereErrors);

    // Fluid
    Real64 const specificHeat = rink.plantLoc.loop->glycol->getSpecificHeat(state, rink.inletTemp, "test");
    EXPECT_NEAR(rink.heatExtractionRate, rink.massFlowRate * specificHeat * (rink.outletTemp - rink.inletTemp), 1.0e-6 * rink.heatExtractionRate);
    EXPECT_NEAR(rink.outletTemp, state.dataLoopNodes->Node(rink.outletNode).Temp, 1.0e-9);

    // Floor: the heat from both faces goes to the fluid [W/m2]
    Real64 const fromAbove = rink.solution.surfaceFlux;
    Real64 const fromBelow = surfaces.SurfOpaqOutFaceCondFlux(rink.surfaceNum);
    EXPECT_GT(fromAbove, 10.0);
    EXPECT_NEAR(-rink.solution.sourceFlux, fromAbove - fromBelow, 0.01 * fromAbove);
    EXPECT_NEAR(-surfaces.SurfOpaqInsFaceCondFlux(rink.surfaceNum), fromAbove, 0.001 * fromAbove);

    // The solution of the rink is the solution of the surface heat balance
    EXPECT_NEAR(surfaces.SurfTempIn(rink.surfaceNum), rink.iceSurfaceTemp, 0.01);

    // Steady conduction from the ice surface to the pipes
    EXPECT_NEAR(rink.iceSurfaceTemp - rink.slabTemp, fromAbove * (0.05 / 1.7 + 0.025 / 2.2), 0.05);

    // Zone air: all of the water vapor of the internal gains deposits on the ice
    auto const &zone = state.dataZoneTempPredictorCorrector->zoneHeatBalance(rink.zoneNum);
    EXPECT_NEAR(rink.vaporDepositionRate, 500.0 / Psychrometrics::PsyHgAirFnWTdb(zone.airHumRat, zone.MAT), 0.01 * rink.vaporDepositionRate);
    EXPECT_NEAR(zone.SumHmAW, -rink.vaporDepositionRate, 1.0e-9);
    EXPECT_NEAR(rink.vaporHeatRate / rink.vaporDepositionRate, 2.84e6, 0.02e6); // Heat of sublimation, plus the cooling of the vapor
}

TEST_F(EnergyPlusFixture, IndoorIceRink_PipeNusseltNumber)
{
    // Fully developed laminar flow
    EXPECT_NEAR(3.66, pipeNusseltNumber(1000.0, 20.0, 0.0), 1.0e-9);
    // Laminar flow with a developing temperature profile: Graetz number = 1000 * 20 * 0.0005 = 10
    EXPECT_NEAR(3.66 + 0.668 / (1.0 + 0.04 * std::pow(10.0, 2.0 / 3.0)), pipeNusseltNumber(1000.0, 20.0, 0.0005), 1.0e-9);
    // Turbulent flow at Re = 10000 and Pr = 25: friction factor = 0.03148, Nu = 126.2
    EXPECT_NEAR(126.2, pipeNusseltNumber(10000.0, 25.0, 0.0002), 0.1);
    // Continuous at both ends of the transition region, and linear in it
    Real64 const laminar = pipeNusseltNumber(2300.0, 25.0, 0.0002);
    Real64 const turbulent = pipeNusseltNumber(4000.0, 25.0, 0.0002);
    EXPECT_NEAR(laminar, pipeNusseltNumber(2300.001, 25.0, 0.0002), 1.0e-3);
    EXPECT_NEAR(turbulent, pipeNusseltNumber(3999.999, 25.0, 0.0002), 1.0e-3);
    EXPECT_NEAR(0.5 * (laminar + turbulent), pipeNusseltNumber(3150.0, 25.0, 0.0002), 1.0e-9);
}

TEST_F(EnergyPlusFixture, IndoorIceRink_PipeRowResistance)
{
    // Heat flow to one pipe from a two-dimensional finite element solution [W/m]. Pipes at 100 mm centers in concrete (1.9 W/m-K), 80 mm above
    // its bottom, with 30 mm of ice (2.2 W/m-K) on top. The fluid is at -9 C. Below the concrete: 0.3 W/m2-K to 5 C.
    struct Case
    {
        Real64 pipeDiameter; // [m]
        Real64 cover;        // Concrete above the center of the pipes [m]
        Real64 topFilm;      // [W/m2-K]
        Real64 topTemp;      // [C]
        Real64 pipeFilm;     // Between the fluid and the outside of the pipe [W/m2-K]
        Real64 heatFlow;     // [W/m]
    };
    for (Case const &c : {Case{0.010, 0.030, 10.0, 8.0, 1500.0, 12.3867},
                          Case{0.025, 0.030, 10.0, 8.0, 1500.0, 13.3391},
                          Case{0.025, 0.045, 10.0, 8.0, 100.0, 11.4891},
                          Case{0.040, 0.045, 10.0, 8.0, 100.0, 12.2387},
                          Case{0.040, 0.045, 400.0, 0.0, 1500.0, 25.5581}}) {
        Real64 constexpr spacing = 0.1;
        Real64 const pipeResistance = 1.0 / (Constant::Pi * c.pipeDiameter * c.pipeFilm);
        Real64 const toFluid = 1.0 / (spacing * (pipeResistance + pipeRowResistance(spacing, c.pipeDiameter, 1.9, pipeResistance)));
        Real64 const toTop = 1.0 / (c.cover / 1.9 + 0.03 / 2.2 + 1.0 / c.topFilm);
        Real64 const toBottom = 1.0 / (0.08 / 1.9 + 1.0 / 0.3);
        Real64 const pipeLevelTemp = (toFluid * -9.0 + toTop * c.topTemp + toBottom * 5.0) / (toFluid + toTop + toBottom);
        EXPECT_NEAR(c.heatFlow, spacing * toFluid * (pipeLevelTemp + 9.0), 0.003 * c.heatFlow);
    }
}

TEST_F(EnergyPlusFixture, IndoorIceRink_PipeExchangeConductance)
{
    Real64 constexpr exchangeResistance = 0.02;
    Real64 constexpr coverResistance = 0.03;
    EXPECT_EQ(0.0, pipeExchangeConductance(0.0, exchangeResistance, coverResistance));

    // With a constant ice surface temperature, the fluid is a heat exchanger between its inlet and the ice surface
    Real64 constexpr capacityFlux = 60.0;
    Real64 const conductance = pipeExchangeConductance(capacityFlux, exchangeResistance, coverResistance);
    Real64 const effectiveness = 1.0 - std::exp(-1.0 / (capacityFlux * (exchangeResistance + coverResistance)));
    EXPECT_NEAR(capacityFlux * effectiveness, 1.0 / (1.0 / conductance + coverResistance), 1.0e-9);

    // At a very high flow rate the fluid has the same temperature everywhere
    EXPECT_NEAR(1.0 / exchangeResistance, pipeExchangeConductance(1.0e7, exchangeResistance, coverResistance), 0.01);

    // A steel pipe in a thin floor can have a small negative resistance to the depth of the pipes. The conductance stays finite and positive.
    Real64 const highConductance = pipeExchangeConductance(1.0e5, -0.001, coverResistance);
    EXPECT_GT(highConductance, 0.0);
    EXPECT_LE(highConductance, 1.0e4 + 1.0e-6);
}

TEST_F(EnergyPlusFixture, IndoorIceRink_SolveFloor)
{
    state->dataEnvrn->OutBaroPress = 101325.0;
    state->init_state(*state);

    FloorResponse floor;
    floor.pipeLevel = {-3.0, 0.020, 0.005};
    floor.iceSurface = {-2.0, 0.012, 0.030};
    floor.surfaceFlux = {60.0, -0.20, 0.60};
    PipeExchange pipes;
    pipes.conductance = 60.0;
    pipes.fluidTemp = -9.0;
    SurfaceWater water;
    water.icePresent = true;
    water.timeStep = 600.0;
    water.liquidMax = 22.925;
    water.floodTemp = 30.0;
    water.vaporConductance = 0.004;
    water.airTemp = 10.0;
    water.airHumRat = 0.0045;
    Real64 const vaporEnthalpy = Psychrometrics::PsyHgAirFnWTdb(water.airHumRat, water.airTemp);

    auto checkFloor = [&](FloorSolution const &s) {
        EXPECT_NEAR(pipes.conductance * (pipes.fluidTemp - s.pipeLevelTemp), s.sourceFlux, 1.0e-4);
        EXPECT_NEAR(floor.pipeLevel.at(s.sourceFlux, s.filmFlux), s.pipeLevelTemp, 1.0e-6);
        EXPECT_NEAR(floor.iceSurface.at(s.sourceFlux, s.filmFlux), s.iceSurfaceTemp, 1.0e-5);
        EXPECT_NEAR(floor.surfaceFlux.at(s.sourceFlux, s.filmFlux), s.surfaceFlux, 1.0e-6);
    };
    // Water on the ice: its mass, and its heat relative to liquid water at 0 C
    auto checkWater = [&](FloorSolution const &s, Real64 const iceEnthalpy, Real64 const depositEnthalpy, Real64 const runoff) {
        EXPECT_NEAR(
            water.vaporConductance * (water.airHumRat - Psychrometrics::PsyWFnTdbRhPb(*state, s.iceSurfaceTemp, 1.0, 101325.0)), s.vaporRate, 1.0e-9);
        Real64 const deposit = (depositEnthalpy == 0.0) ? 0.0 : s.vaporRate; // Vapor that freezes, or that runs off
        EXPECT_NEAR(water.liquidStart + water.timeStep * (water.floodRate + s.vaporRate - deposit - s.freezingRate - runoff), s.liquidMass, 1.0e-9);
        Real64 const heatIn = water.floodRate * waterSpecificHeat * water.floodTemp + s.vaporRate * vaporEnthalpy;
        EXPECT_NEAR(heatIn - s.freezingRate * iceEnthalpy - deposit * depositEnthalpy, s.filmFlux, 1.0e-3);
    };

    // Dry ice: only vapor deposition
    FloorSolution const dry = solveFloor(*state, floor, pipes, water);
    checkFloor(dry);
    Real64 iceEnthalpy = -heatOfFusion + iceSpecificHeat * dry.iceSurfaceTemp;
    checkWater(dry, iceEnthalpy, iceEnthalpy, 0.0);
    EXPECT_LT(dry.iceSurfaceTemp, 0.0);
    EXPECT_GT(dry.vaporRate, 0.0);
    EXPECT_EQ(0.0, dry.freezingRate);
    EXPECT_EQ(0.0, dry.liquidMass);

    // A little water freezes within the time step
    water.floodRate = 0.02 / water.timeStep;
    FloorSolution const frozen = solveFloor(*state, floor, pipes, water);
    checkFloor(frozen);
    iceEnthalpy = -heatOfFusion + iceSpecificHeat * frozen.iceSurfaceTemp;
    checkWater(frozen, iceEnthalpy, iceEnthalpy, 0.0);
    EXPECT_LT(frozen.iceSurfaceTemp, 0.0);
    EXPECT_GT(frozen.iceSurfaceTemp, dry.iceSurfaceTemp);
    EXPECT_NEAR(water.floodRate, frozen.freezingRate, 1.0e-12);

    // A resurfacing leaves liquid water at 0 C
    water.floodRate = 0.25 / water.timeStep;
    FloorSolution const wet = solveFloor(*state, floor, pipes, water);
    checkFloor(wet);
    checkWater(wet, -heatOfFusion, 0.0, 0.0);
    EXPECT_NEAR(0.0, wet.iceSurfaceTemp, 1.0e-9);
    EXPECT_GT(wet.freezingRate, 0.0);
    EXPECT_GT(wet.liquidMass, 0.0);
    EXPECT_LT(wet.liquidMass, 0.25);

    // That water freezes in the next time step
    water.floodRate = 0.0;
    water.liquidStart = 0.05;
    FloorSolution const refrozen = solveFloor(*state, floor, pipes, water);
    checkFloor(refrozen);
    EXPECT_EQ(0.0, refrozen.liquidMass);
    EXPECT_NEAR(water.liquidStart / water.timeStep, refrozen.freezingRate, 1.0e-12);

    // Without cooling, a warm floor melts part of the ice
    pipes.conductance = 0.0;
    floor.iceSurface.constant = 6.0;
    FloorSolution const melting = solveFloor(*state, floor, pipes, water);
    checkFloor(melting);
    checkWater(melting, -heatOfFusion, 0.0, 0.0);
    EXPECT_NEAR(0.0, melting.iceSurfaceTemp, 1.0e-9);
    EXPECT_LT(melting.freezingRate, 0.0);
    EXPECT_GT(melting.liquidMass, water.liquidStart);

    // The last ice melts, and the surface gets warmer than 0 C
    water.liquidStart = 22.9;
    FloorSolution const melted = solveFloor(*state, floor, pipes, water);
    checkFloor(melted);
    EXPECT_GT(melted.iceSurfaceTemp, 0.0);
    EXPECT_EQ(water.liquidMax, melted.liquidMass);
    EXPECT_NEAR((22.9 - 22.925) / water.timeStep, melted.freezingRate, 1.0e-12);
    checkWater(melted, -heatOfFusion, waterSpecificHeat * melted.iceSurfaceTemp, 0.0);

    // Out of season the surface is a floor, and the next season starts with freezing the ice
    water.icePresent = false;
    FloorSolution const noIce = solveFloor(*state, floor, pipes, water);
    checkFloor(noIce);
    EXPECT_EQ(0.0, noIce.filmFlux);
    EXPECT_EQ(0.0, noIce.vaporRate);
    EXPECT_NEAR(6.0, noIce.iceSurfaceTemp, 1.0e-9);
    EXPECT_EQ(water.liquidMax, noIce.liquidMass);
}

TEST_F(EnergyPlusFixture, IndoorIceRink_ZoneTimeStepAverage)
{
    state->dataGlobal->TimeStepZone = 1.0 / 6.0;
    state->dataHVACGlobal->TimeStepSys = 1.0 / 24.0;
    ZoneTimeStepAverage average;

    // The last iteration of each system time step counts, in proportion to the length of the time step
    state->dataHVACGlobal->SysTimeElapsed = 0.0;
    average.add(*state, 900.0);
    average.add(*state, 100.0);
    EXPECT_NEAR(25.0, average.average, 1.0e-9);

    state->dataHVACGlobal->SysTimeElapsed = 1.0 / 24.0;
    state->dataHVACGlobal->TimeStepSys = 3.0 / 24.0;
    average.add(*state, -400.0);
    average.add(*state, 500.0);
    average.add(*state, 20.0);
    EXPECT_NEAR(40.0, average.average, 1.0e-9);
}

TEST_F(EnergyPlusFixture, IndoorIceRink_NodeConnectionNames)
{
    // The two lists of names must be in the order of the enumeration of the node connection object types. A type near the end is only right when all
    // of the types before it are.
    struct NamedType
    {
        Node::ConnectionObjectType type;
        std::string_view name;
    };
    for (auto const &[type, name] : {NamedType{Node::ConnectionObjectType::IceRinkIndoor, "IceRink:Indoor"},
                                     NamedType{Node::ConnectionObjectType::PipeAdiabatic, "Pipe:Adiabatic"},
                                     NamedType{Node::ConnectionObjectType::SpaceHVACZoneEquipmentMixer, "SpaceHVAC:ZoneEquipmentMixer"}}) {
        EXPECT_EQ(static_cast<int>(type), getEnumValue(Node::ConnectionObjectTypeNamesUC, Util::makeUPPER(name)));

        // An error message shows the name in the other list
        bool errorsFound = false;
        for (bool const isParent : {false, true}) {
            Node::RegisterNodeConnection(
                *state, 1, "Some Node", type, "Some Object", Node::ConnectionType::Inlet, Node::CompFluidStream::Primary, isParent, errorsFound);
        }
        EXPECT_TRUE(errorsFound);
        EXPECT_TRUE(compare_err_stream_substring(std::format("ObjectType={}, ObjectName=Some Object", name), true));
    }
}

TEST_F(EnergyPlusFixture, IndoorIceRink_IceSurfaceTemperatureControl)
{
    ASSERT_TRUE(process_idf(RinkModel{}.idf()));
    SimulationManager::ManageSimulation(*state);
    checkSteadyRink(*state);

    auto const &rink = state->dataIndoorIceRink->rinks.at(0);
    EXPECT_NEAR(-5.0, rink.iceSurfaceTemp, 0.02);
    EXPECT_GT(rink.massFlowRate, 0.0);
    EXPECT_LT(rink.massFlowRate, rink.designMassFlowRate);
    EXPECT_NEAR(-9.0, rink.inletTemp, 0.05);

    // 190 W/m2 on 200 m2 with a temperature difference of 2 K
    auto *glycol = rink.plantLoc.loop->glycol;
    EXPECT_TRUE(rink.designVolFlowRateWasAutoSized);
    EXPECT_NEAR(190.0 * 200.0 / (glycol->getDensity(*state, Constant::CWInitConvTemp, "test") * glycol->getSpecificHeat(*state, -9.0, "test") * 2.0),
                rink.designVolFlowRate,
                1.0e-8);
}

TEST_F(EnergyPlusFixture, IndoorIceRink_SlabTemperatureControl)
{
    RinkModel model;
    model.control = "SlabTemperature, Setpoint";
    model.flowRate = "0.010";
    ASSERT_TRUE(process_idf(model.idf()));
    SimulationManager::ManageSimulation(*state);
    checkSteadyRink(*state);

    auto const &rink = state->dataIndoorIceRink->rinks.at(0);
    EXPECT_NEAR(-5.0, rink.slabTemp, 0.01);
    EXPECT_FALSE(rink.designVolFlowRateWasAutoSized);
    EXPECT_EQ(0.010, rink.designVolFlowRate);
}

TEST_F(EnergyPlusFixture, IndoorIceRink_FluidOutletTemperatureControl)
{
    RinkModel model;
    model.control = "FluidOutletTemperature, Setpoint";
    ASSERT_TRUE(process_idf(model.idf()));
    SimulationManager::ManageSimulation(*state);
    checkSteadyRink(*state);
    EXPECT_NEAR(-5.0, state->dataIndoorIceRink->rinks.at(0).outletTemp, 0.01);
}

TEST_F(EnergyPlusFixture, IndoorIceRink_ConstantFlowWithZoneMultiplier)
{
    RinkModel model;
    model.control = "ConstantFlow, ";
    model.zoneMultiplier = "3";
    ASSERT_TRUE(process_idf(model.idf()));
    SimulationManager::ManageSimulation(*state);
    checkSteadyRink(*state);

    // The plant serves three rinks. The report variables of the ice are for one of them.
    auto const &rink = state->dataIndoorIceRink->rinks.at(0);
    EXPECT_NEAR(rink.designMassFlowRate, rink.massFlowRate, 1.0e-6);
    EXPECT_NEAR(-3.0 * rink.solution.sourceFlux * 200.0, rink.heatExtractionRate, 0.001 * rink.heatExtractionRate);
}

TEST_F(EnergyPlusFixture, IndoorIceRink_FloorAboveAnotherZoneWithZoneSizing)
{
    RinkModel model;
    model.zoneSizing = "Yes";
    model.floorBoundary = "Surface, Garage Ceiling";
    model.resurfacing = "Resurfacings";
    model.more = R"IDF(
  Zone, Garage;
  Construction, Slab, Insulation, Concrete;
  Construction, Reversed Rink, Ice, Concrete, Concrete, Insulation;
  ConstructionProperty:InternalHeatSource, Reversed Rink Pipes, Reversed Rink, 2, 2, 1, 0.1;
  BuildingSurface:Detailed, Garage Ceiling, Ceiling, Reversed Rink, Garage, , Surface, Rink Floor, NoSun, NoWind, 0, 4, 0,10,0, 0,0,0, 20,0,0, 20,10,0;
  BuildingSurface:Detailed, Garage Floor, Floor, Slab, Garage, , Adiabatic, , NoSun, NoWind, 0, 4, 0,0,-3, 0,10,-3, 20,10,-3, 20,0,-3;
  BuildingSurface:Detailed, Garage South, Wall, Panels, Garage, , Outdoors, , NoSun, NoWind, 0.5, 4, 0,0,0, 0,0,-3, 20,0,-3, 20,0,0;
  BuildingSurface:Detailed, Garage East, Wall, Panels, Garage, , Outdoors, , NoSun, NoWind, 0.5, 4, 20,0,0, 20,0,-3, 20,10,-3, 20,10,0;
  BuildingSurface:Detailed, Garage North, Wall, Panels, Garage, , Outdoors, , NoSun, NoWind, 0.5, 4, 20,10,0, 20,10,-3, 0,10,-3, 0,10,0;
  BuildingSurface:Detailed, Garage West, Wall, Panels, Garage, , Outdoors, , NoSun, NoWind, 0.5, 4, 0,10,0, 0,10,-3, 0,0,-3, 0,0,0;
  Sizing:Zone, Arena, SupplyAirTemperature, 8, , SupplyAirTemperature, 30, , 0.004, 0.008;
)IDF";
    ASSERT_TRUE(process_idf(model.idf()));
    SimulationManager::ManageSimulation(*state);
    auto const &rink = state->dataIndoorIceRink->rinks.at(0);

    // The heating load in zone sizing includes the heat that the ice takes from the zone
    EXPECT_GT(state->dataSize->FinalZoneSizing(rink.zoneNum).DesHeatLoad, 5000.0);

    // The other face of the floor gets the same heat source, and the garage loses heat to the rink
    int const ceiling = state->dataSurface->Surface(rink.surfaceNum).ExtBoundCond;
    EXPECT_EQ("GARAGE CEILING", state->dataSurface->Surface(ceiling).Name);
    EXPECT_EQ(state->dataHeatBalFanSys->QRadSysSource(rink.surfaceNum), state->dataHeatBalFanSys->QRadSysSource(ceiling));
    EXPECT_NEAR(state->dataHeatBalSurf->SurfTempIn(ceiling), state->dataHeatBalSurf->SurfTempOut(rink.surfaceNum), 0.01);
    EXPECT_LT(state->dataHeatBalSurf->SurfOpaqInsFaceCondFlux(ceiling), 0.0);

    // One resurfacing in the last time step of the day
    EXPECT_NEAR(0.00025 * 200.0, rink.resurfacingWaterVolume, 1.0e-6);
    EXPECT_GT(rink.surfaceWaterHeatRate, 20000.0);
    EXPECT_GT(rink.iceSurfaceTemp, -4.0);
}

TEST_F(EnergyPlusFixture, IndoorIceRink_WarmFluidMeltsTheIce)
{
    RinkModel model;
    model.brineTemperature = "3";
    ASSERT_TRUE(process_idf(model.idf()));
    SimulationManager::ManageSimulation(*state);

    auto const &rink = state->dataIndoorIceRink->rinks.at(0);
    EXPECT_NEAR(rink.designMassFlowRate, rink.massFlowRate, 1.0e-6);
    EXPECT_GT(rink.iceSurfaceTemp, 0.0);
    EXPECT_NEAR(0.025 * 917.0 * 200.0, rink.surfaceWaterMass, 1.0e-6);
    EXPECT_NEAR(1.0 / 6.0, rink.unfrozenTime, 1.0e-9);
}

TEST_F(EnergyPlusFixture, IndoorIceRink_OutOfSeason)
{
    RinkModel model;
    model.availability = "Never";
    model.resurfacing = "Always On";
    ASSERT_TRUE(process_idf(model.idf()));
    SimulationManager::ManageSimulation(*state);

    auto const &rink = state->dataIndoorIceRink->rinks.at(0);
    EXPECT_EQ(0.0, rink.massFlowRate);
    EXPECT_EQ(0.0, rink.heatExtractionRate);
    EXPECT_EQ(0.0, rink.vaporDepositionRate);
    EXPECT_EQ(0.0, rink.resurfacingWaterVolume);
    EXPECT_EQ(0.0, rink.unfrozenTime);
    EXPECT_GT(rink.iceSurfaceTemp, 0.0);
}

TEST_F(EnergyPlusFixture, IndoorIceRink_InputErrors)
{
    RinkModel model;
    model.availability = "No Such Schedule";
    model.pipeDiameters = "0.030, 0.025";
    model.control = "SlabTemperature, ";
    model.resurfacing = "Negative";
    ASSERT_TRUE(process_idf(model.idf()));
    EXPECT_THROW(SimulationManager::ManageSimulation(*state), EnergyPlus::FatalError);
    EXPECT_TRUE(compare_err_stream_substring("Availability Schedule Name = NO SUCH SCHEDULE, item not found.", false));
    EXPECT_TRUE(compare_err_stream_substring("Pipe Inside Diameter = 0.0300 m must be less than Pipe Outside Diameter = 0.0250 m.", false));
    EXPECT_TRUE(
        compare_err_stream_substring("Temperature Setpoint Schedule Name cannot be empty when Temperature Control Type = SLABTEMPERATURE.", false));
    EXPECT_TRUE(compare_err_stream_substring("Resurfacing Schedule Name = NEGATIVE", false));
    EXPECT_TRUE(compare_err_stream_substring("Errors found in IceRink:Indoor input.", true));
}

TEST_F(EnergyPlusFixture, IndoorIceRink_SurfaceNotFound)
{
    RinkModel model;
    model.surface = "No Such Floor";
    ASSERT_TRUE(process_idf(model.idf()));
    EXPECT_THROW(SimulationManager::ManageSimulation(*state), EnergyPlus::FatalError);
    EXPECT_TRUE(compare_err_stream_substring("Rink Surface Name = NO SUCH FLOOR, item not found.", true));
}

TEST_F(EnergyPlusFixture, IndoorIceRink_SurfaceIsNotAFloor)
{
    RinkModel model;
    model.surface = "South";
    ASSERT_TRUE(process_idf(model.idf()));
    EXPECT_THROW(SimulationManager::ManageSimulation(*state), EnergyPlus::FatalError);
    EXPECT_TRUE(compare_err_stream_substring("Rink Surface Name = SOUTH, The surface must be a floor.", true));
}

TEST_F(EnergyPlusFixture, IndoorIceRink_PipesDoNotFitInTheFloor)
{
    RinkModel model;
    model.pipeDiameters = "0.100, 0.110";
    ASSERT_TRUE(process_idf(model.idf()));
    EXPECT_THROW(SimulationManager::ManageSimulation(*state), EnergyPlus::FatalError);
    EXPECT_TRUE(compare_err_stream_substring("Pipe Outside Diameter = 0.1100 m does not fit in the floor.", true));
}

TEST_F(EnergyPlusFixture, IndoorIceRink_WaterFreezesInTheLoop)
{
    RinkModel model;
    model.loopFluid = "Water, ";
    ASSERT_TRUE(process_idf(model.idf()));
    EXPECT_THROW(SimulationManager::ManageSimulation(*state), EnergyPlus::FatalError);
    EXPECT_TRUE(compare_err_stream_substring("with Fluid Type = WATER, which freezes at 0 C.", true));
}
