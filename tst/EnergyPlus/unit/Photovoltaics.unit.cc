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

// EnergyPlus::ElectricPowerServiceManager Unit Tests

// Google Test Headers
#include <gtest/gtest.h>

// EnergyPlus Headers
#include "Fixtures/EnergyPlusFixture.hh"
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataHVACGlobals.hh>
#include <EnergyPlus/DataHeatBalFanSys.hh>
#include <EnergyPlus/DataHeatBalSurface.hh>
#include <EnergyPlus/DataHeatBalance.hh>
#include <EnergyPlus/DataPhotovoltaics.hh>
#include <EnergyPlus/DataSurfaces.hh>
#include <EnergyPlus/PhotovoltaicThermalCollectors.hh>
#include <EnergyPlus/Photovoltaics.hh>
#include <EnergyPlus/TranspiredCollector.hh>

using namespace EnergyPlus;

TEST_F(EnergyPlusFixture, PV_Sandia_AirMassAtHighZenith)
{
    // unit test for issue #5528, test behavior of function AbsoluteAirMass at zenith angle above 89.9 degrees.

    // first check above the degree threshold, compare to side calc
    Real64 zenithAngleDeg = 90.0;
    Real64 altitude = 1;
    Real64 airMass = Photovoltaics::AbsoluteAirMass(zenithAngleDeg, altitude);
    EXPECT_NE(airMass, 999); // would have been true before fix
    EXPECT_NEAR(airMass, 36.31531, 0.1);

    // now check below the threshold, compare to side calc spreadhsheet result
    zenithAngleDeg = 89.0;
    airMass = Photovoltaics::AbsoluteAirMass(zenithAngleDeg, altitude);
    EXPECT_NEAR(airMass, 26.24135, 0.1);
}

TEST_F(EnergyPlusFixture, PV_ReportPV_ZoneIndexNonZero)
{
    // unit test for issue #6222, test to make sure zone index in surface on which PV is placed is not zero so zone multiplier is applied properly

    state->dataPhotovoltaic->PVarray.deallocate();
    state->dataHeatBal->Zone.deallocate();
    state->dataSurface->Surface.deallocate();

    state->dataPhotovoltaic->PVarray.allocate(3);
    state->dataHeatBal->Zone.allocate(2);
    state->dataSurface->Surface.allocate(3);

    state->dataGlobal->NumOfZones = 2;
    state->dataHeatBal->Zone(1).Name = "Zone1";
    state->dataHeatBal->Zone(1).ListMultiplier = 1.0;
    state->dataHeatBal->Zone(1).Multiplier = 5.0;
    state->dataHeatBal->Zone(2).Name = "Zone2";
    state->dataHeatBal->Zone(2).ListMultiplier = 10.0;
    state->dataHeatBal->Zone(2).Multiplier = 1.0;

    state->dataPhotovoltaic->NumPVs = 3;
    state->dataPhotovoltaic->PVarray(1).SurfacePtr = 1;
    state->dataPhotovoltaic->PVarray(1).CellIntegrationMode = EnergyPlus::DataPhotovoltaics::CellIntegration::Invalid;
    state->dataPhotovoltaic->PVarray(2).SurfacePtr = 2;
    state->dataPhotovoltaic->PVarray(2).CellIntegrationMode = EnergyPlus::DataPhotovoltaics::CellIntegration::Invalid;
    state->dataPhotovoltaic->PVarray(3).SurfacePtr = 3;
    state->dataPhotovoltaic->PVarray(3).CellIntegrationMode = EnergyPlus::DataPhotovoltaics::CellIntegration::Invalid;

    state->dataSurface->Surface(1).Zone = 1;
    state->dataSurface->Surface(1).ZoneName = "Zone1";
    state->dataSurface->Surface(2).Zone = 0;
    state->dataSurface->Surface(2).ZoneName = "Zone2";
    state->dataSurface->Surface(3).Zone = 0;
    state->dataSurface->Surface(3).ZoneName = "None";

    // Test 1: Zone 1--PV has multiplier, Zone index already set
    state->dataPhotovoltaic->PVarray(1).Report.DCPower = 1000.0;
    state->dataPhotovoltaic->PVarray(1).Zone = Photovoltaics::GetPVZone(*state, state->dataPhotovoltaic->PVarray(1).SurfacePtr);
    Photovoltaics::ReportPV(*state, 1);
    EXPECT_EQ(state->dataPhotovoltaic->PVarray(1).Zone, 1);
    EXPECT_NEAR(state->dataPhotovoltaic->PVarray(1).Report.DCPower, 5000.0, 0.1);

    // Test 2: Zone 2--PV has multiplier, Zone index not set yet
    state->dataPhotovoltaic->PVarray(2).Report.DCPower = 1000.0;
    state->dataPhotovoltaic->PVarray(2).Zone = Photovoltaics::GetPVZone(*state, state->dataPhotovoltaic->PVarray(2).SurfacePtr);
    Photovoltaics::ReportPV(*state, 2);
    EXPECT_EQ(state->dataPhotovoltaic->PVarray(2).Zone, 2);
    EXPECT_NEAR(state->dataPhotovoltaic->PVarray(2).Report.DCPower, 10000.0, 0.1);

    // Test 3: Zone 3--PV not attached to any zone, Zone Index does not get set
    state->dataPhotovoltaic->PVarray(3).Report.DCPower = 1000.0;
    state->dataPhotovoltaic->PVarray(3).Zone = Photovoltaics::GetPVZone(*state, state->dataPhotovoltaic->PVarray(3).SurfacePtr);
    Photovoltaics::ReportPV(*state, 3);
    EXPECT_EQ(state->dataPhotovoltaic->PVarray(3).Zone, 0);
    EXPECT_NEAR(state->dataPhotovoltaic->PVarray(3).Report.DCPower, 1000.0, 0.1);
}

TEST_F(EnergyPlusFixture, PV_TRNSYSDynamicTimeStepIndependentOfPVOrder)
{
    state->dataPhotovoltaic->PVarray.allocate(2);
    state->dataSurface->SurfOutDryBulbTemp.allocate(2);
    state->dataHeatBalSurf->SurfTempOut.allocate(2);
    state->dataGlobal->MinutesInTimeStep = 15;

    // Reproduce the ordering introduced by the surface-coupled PV pass: an integrated TRNSYS array
    // is evaluated before a decoupled dynamic TRNSYS array.
    auto &integratedPV = state->dataPhotovoltaic->PVarray(1);
    integratedPV.CellIntegrationMode = DataPhotovoltaics::CellIntegration::SurfaceOutsideFace;
    integratedPV.SurfacePtr = 1;
    state->dataSurface->SurfOutDryBulbTemp(1) = 20.0;
    state->dataHeatBalSurf->SurfTempOut(1) = 25.0;
    Photovoltaics::CalcTRNSYSPV(*state, 1, false);

    auto &dynamicPV = state->dataPhotovoltaic->PVarray(2);
    dynamicPV.CellIntegrationMode = DataPhotovoltaics::CellIntegration::DecoupledUllebergDynamic;
    dynamicPV.SurfacePtr = 2;
    dynamicPV.TRNSYSPVModule.HeatLossCoef = 30.0;
    dynamicPV.TRNSYSPVModule.HeatCapacity = 50000.0;
    dynamicPV.TRNSYSPVcalc.LastCellTempK = Constant::Kelvin + 40.0;
    state->dataSurface->SurfOutDryBulbTemp(2) = 20.0;
    Photovoltaics::CalcTRNSYSPV(*state, 2, false);

    EXPECT_DOUBLE_EQ(900.0, state->dataPhotovoltaicState->PVTimeStep);
    EXPECT_LT(dynamicPV.Report.CellTemp, 40.0);
    EXPECT_GT(dynamicPV.Report.CellTemp, 20.0);
}

// Demonstrates that a material change in an integrated PV heat sink is published
// to the coupled thermal model and requests the appropriate resimulation passes.
TEST_F(EnergyPlusFixture, PV_SurfaceCouplingPreservesReportedProduction)
{
    state->dataPhotovoltaic->PVarray.allocate(1);
    state->dataPhotovoltaic->NumPVs = 1;
    state->dataHeatBal->SurfQRadSWOutIncident.allocate(1);
    state->dataHeatBal->SurfQRadSWOutIncident(1) = 500.0;
    state->dataHeatBalFanSys->QPVSysSource.allocate(1);
    state->dataHVACGlobal->TimeStepSysSec = 900.0;

    auto &pv = state->dataPhotovoltaic->PVarray(1);
    pv.PVModelType = DataPhotovoltaics::PVModel::Simple;
    pv.CellIntegrationMode = DataPhotovoltaics::CellIntegration::SurfaceOutsideFace;
    pv.SurfacePtr = 1;
    pv.SimplePVModule.AreaCol = 1.0;
    pv.SimplePVModule.EfficencyInputMode = DataPhotovoltaics::Efficiency::Fixed;
    pv.SimplePVModule.PVEfficiency = 0.2;
    Photovoltaics::CalcSimplePV(*state, 1);
    EXPECT_DOUBLE_EQ(pv.Report.DCPower, 100.0);
    EXPECT_DOUBLE_EQ(pv.Report.DCEnergy, 90000.0);

    // The thermal pass needs a new sink without replacing the last electrical report.
    state->dataHeatBal->SurfQRadSWOutIncident(1) = 600.0;
    Photovoltaics::SimSurfaceCoupledPV(*state, 1);
    EXPECT_DOUBLE_EQ(pv.SurfaceSink, 120.0);
    EXPECT_DOUBLE_EQ(state->dataHeatBalFanSys->QPVSysSource(1), -120.0);
    EXPECT_TRUE(state->dataHVACGlobal->PVSurfaceHeatBalanceResimFlag);
    EXPECT_DOUBLE_EQ(pv.Report.DCPower, 100.0);
    EXPECT_DOUBLE_EQ(pv.Report.DCEnergy, 90000.0);

    Photovoltaics::CalcSimplePV(*state, 1);
    EXPECT_DOUBLE_EQ(pv.Report.DCPower, 120.0);
    EXPECT_DOUBLE_EQ(pv.Report.DCEnergy, 108000.0);
}

TEST_F(EnergyPlusFixture, PV_IntegrationSourceRequestsResimulation)
{
    // Start with a PV array coupled directly to a surface outside face. The PV
    // sink is represented as a negative source in the surface heat balance.
    state->dataPhotovoltaic->PVarray.allocate(1);
    state->dataPhotovoltaic->NumPVs = 1;
    state->dataPhotovoltaic->PVarray(1).CellIntegrationMode = DataPhotovoltaics::CellIntegration::SurfaceOutsideFace;
    state->dataPhotovoltaic->PVarray(1).SurfacePtr = 1;
    state->dataPhotovoltaic->PVarray(1).SurfaceSink = 100.0;
    state->dataHeatBalFanSys->QPVSysSource.allocate(1);

    Photovoltaics::UpdatePVIntegrationSource(*state, 1);

    // A changed surface sink must request both a surface heat-balance pass and
    // another electric-circuit simulation.
    EXPECT_DOUBLE_EQ(state->dataHeatBalFanSys->QPVSysSource(1), -100.0);
    EXPECT_TRUE(state->dataHVACGlobal->PVSurfaceHeatBalanceResimFlag);
    EXPECT_TRUE(state->dataHVACGlobal->SimElecCircuitsFlag);
    EXPECT_TRUE(state->dataPhotovoltaic->PVarray(1).SurfaceCouplingNeedsResim);

    // Re-publishing the same sink is below the change threshold and should not
    // schedule another round of coupled calculations.
    state->dataHVACGlobal->PVSurfaceHeatBalanceResimFlag = false;
    state->dataHVACGlobal->SimElecCircuitsFlag = false;
    state->dataPhotovoltaic->PVarray(1).SurfaceSink = 100.0;
    Photovoltaics::UpdatePVIntegrationSource(*state, 1);

    EXPECT_FALSE(state->dataHVACGlobal->PVSurfaceHeatBalanceResimFlag);
    EXPECT_FALSE(state->dataHVACGlobal->SimElecCircuitsFlag);
    EXPECT_FALSE(state->dataPhotovoltaic->PVarray(1).SurfaceCouplingNeedsResim);

    // Exterior vented-cavity integration also requests a surface pass, but it
    // does not require the air or plant loops to be repeated.
    state->dataHeatBal->ExtVentedCavity.allocate(1);
    state->dataHeatBal->ExtVentedCavity(1).ProjArea = 1.0;
    state->dataPhotovoltaic->PVarray(1).CellIntegrationMode = DataPhotovoltaics::CellIntegration::ExteriorVentedCavity;
    state->dataPhotovoltaic->PVarray(1).ExtVentCavPtr = 1;
    state->dataPhotovoltaic->PVarray(1).SurfaceSink = 50.0;
    Photovoltaics::UpdatePVIntegrationSource(*state, 1);

    EXPECT_TRUE(state->dataHVACGlobal->PVSurfaceHeatBalanceResimFlag);
    EXPECT_TRUE(state->dataHVACGlobal->SimElecCircuitsFlag);
    EXPECT_FALSE(state->dataHVACGlobal->SimAirLoopsFlag);
    EXPECT_FALSE(state->dataHVACGlobal->SimPlantLoopsFlag);

    // A transpired collector couples PV output to air and plant-side results,
    // so all three relevant solver flags must be raised for a changed sink.
    state->dataHVACGlobal->PVSurfaceHeatBalanceResimFlag = false;
    state->dataHVACGlobal->SimElecCircuitsFlag = false;
    state->dataHeatBal->ExtVentedCavity(1).QdotSource = 0.0;
    state->dataPhotovoltaic->PVarray(1).CellIntegrationMode = DataPhotovoltaics::CellIntegration::TranspiredCollector;
    state->dataPhotovoltaic->PVarray(1).UTSCPtr = 1;
    state->dataPhotovoltaic->PVarray(1).SurfaceSink = 25.0;
    state->dataTranspiredCollector->UTSC.allocate(1);
    state->dataTranspiredCollector->UTSC(1).ProjArea = 1.0;
    Photovoltaics::UpdatePVIntegrationSource(*state, 1);

    EXPECT_TRUE(state->dataHVACGlobal->PVSurfaceHeatBalanceResimFlag);
    EXPECT_TRUE(state->dataHVACGlobal->SimElecCircuitsFlag);
    EXPECT_TRUE(state->dataHVACGlobal->SimAirLoopsFlag);
    EXPECT_TRUE(state->dataHVACGlobal->SimPlantLoopsFlag);

    // PVT collectors receive the sink through the collector source term. They
    // need air, plant, and electric resimulation, but no separate surface pass.
    state->dataHVACGlobal->PVSurfaceHeatBalanceResimFlag = false;
    state->dataHVACGlobal->SimElecCircuitsFlag = false;
    state->dataHVACGlobal->SimAirLoopsFlag = false;
    state->dataHVACGlobal->SimPlantLoopsFlag = false;
    state->dataPhotovoltaicThermalCollector->PVT.allocate(1);
    state->dataPhotovoltaicThermalCollector->PVT(1).AreaCol = 2.0;
    state->dataPhotovoltaic->PVarray(1).CellIntegrationMode = DataPhotovoltaics::CellIntegration::PVTSolarCollector;
    state->dataPhotovoltaic->PVarray(1).PVTPtr = 1;
    state->dataPhotovoltaic->PVarray(1).SurfaceSink = 40.0;
    Photovoltaics::UpdatePVIntegrationSource(*state, 1);

    EXPECT_DOUBLE_EQ(state->dataPhotovoltaicThermalCollector->PVT(1).QdotSource, -20.0);
    EXPECT_FALSE(state->dataHVACGlobal->PVSurfaceHeatBalanceResimFlag);
    EXPECT_TRUE(state->dataHVACGlobal->SimElecCircuitsFlag);
    EXPECT_TRUE(state->dataHVACGlobal->SimAirLoopsFlag);
    EXPECT_TRUE(state->dataHVACGlobal->SimPlantLoopsFlag);
}
