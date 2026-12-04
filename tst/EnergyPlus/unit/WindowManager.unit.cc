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

// EnergyPlus::WindowManager unit tests

// C++ Headers
#include <iostream>
#include <tuple>

// Google Test Headers
#include <gtest/gtest.h>

// ObjexxFCL Headers
#include <ObjexxFCL/Array1D.hh>

// EnergyPlus Headers
#include <EnergyPlus/Construction.hh>
#include <EnergyPlus/ConvectionCoefficients.hh>
#include <EnergyPlus/CurveManager.hh>
#include <EnergyPlus/DataEnvironment.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/DataHeatBalSurface.hh>
#include <EnergyPlus/DataHeatBalance.hh>
#include <EnergyPlus/DataIPShortCuts.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/DataSurfaces.hh>
#include <EnergyPlus/DataViewFactorInformation.hh>
#include <EnergyPlus/DataZoneEquipment.hh>
#include <EnergyPlus/ElectricPowerServiceManager.hh>
#include <EnergyPlus/HeatBalanceIntRadExchange.hh>
#include <EnergyPlus/HeatBalanceManager.hh>
#include <EnergyPlus/HeatBalanceSurfaceManager.hh>
#include <EnergyPlus/HighTempRadiantSystem.hh>
#include <EnergyPlus/IOFiles.hh>
#include <EnergyPlus/Material.hh>
#include <EnergyPlus/Psychrometrics.hh>
#include <EnergyPlus/ScheduleManager.hh>
#include <EnergyPlus/SimulationManager.hh>
#include <EnergyPlus/SolarShading.hh>
#include <EnergyPlus/SurfaceGeometry.hh>
#include <EnergyPlus/WindowComplexManager.hh>
#include <EnergyPlus/WindowManager.hh>
#include <EnergyPlus/WindowManagerExteriorOptical.hh>
#include <EnergyPlus/ZoneTempPredictorCorrector.hh>

#include "Fixtures/EnergyPlusFixture.hh"

using namespace EnergyPlus;
using namespace EnergyPlus::Window;

TEST_F(EnergyPlusFixture, W5InitGlassParameters_ClearsCoefficients)
{
    state->dataHeatBal->MaxSolidWinLayers = 1;
    state->dataHeatBal->TotConstructs = 1;
    state->dataConstruction->Construct.allocate(state->dataHeatBal->TotConstructs);

    auto &construct = state->dataConstruction->Construct(1);
    construct.setArraysBasedOnMaxSolidWinLayers(*state);
    construct.TypeIsWindow = true;
    construct.TotLayers = 1;
    construct.TotSolidLayers = 1;
    construct.TotGlassLayers = 1;
    construct.LayerPoint.allocate(1);
    construct.LayerPoint(1) = 1;
    construct.AbsBeamShadeCoef = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    construct.TransSolBeamCoef = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    construct.ReflSolBeamFrontCoef = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    construct.ReflSolBeamBackCoef = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    construct.TransVisBeamCoef = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};

    state->dataSurface->TotSurfaces = 0;

    W5InitGlassParameters(*state);

    for (auto const &coeff : construct.AbsBeamShadeCoef) {
        EXPECT_EQ(0.0, coeff);
    }

    for (auto const &coeff : construct.TransSolBeamCoef) {
        EXPECT_EQ(0.0, coeff);
    }

    for (auto const &coeff : construct.ReflSolBeamFrontCoef) {
        EXPECT_EQ(0.0, coeff);
    }

    for (auto const &coeff : construct.ReflSolBeamBackCoef) {
        EXPECT_EQ(0.0, coeff);
    }

    for (auto const &coeff : construct.TransVisBeamCoef) {
        EXPECT_EQ(0.0, coeff);
    }
}

TEST_F(EnergyPlusFixture, WindowManagerExteriorOptical_InteriorShadeUsesInsideThermalAbsorptance)
{
    // Skip the optical-layer setup so this test isolates the effective emissivity calculation below it.
    state->dataHeatBal->TotConstructs = 0;
    state->dataConstruction->Construct.allocate(2);

    constexpr Real64 glassEmissivity = 0.84;
    auto *glassMaterial = new Material::MaterialBase;
    glassMaterial->Name = "GLASS MATERIAL";
    glassMaterial->group = Material::Group::Glass;
    glassMaterial->AbsorpThermalBack = glassEmissivity;
    state->dataMaterial->materials.push_back(glassMaterial);

    constexpr Real64 shadeTransmittance = 0.10;
    constexpr Real64 outsideShadeEmissivity = 0.20;
    constexpr Real64 insideShadeEmissivity = 0.60;
    auto *shadeMaterial = new Material::MaterialShade;
    shadeMaterial->Name = "INTERIOR SHADE MATERIAL";
    shadeMaterial->TransThermal = shadeTransmittance;
    shadeMaterial->AbsorpThermalOut = outsideShadeEmissivity;
    shadeMaterial->AbsorpThermalIn = insideShadeEmissivity;
    state->dataMaterial->materials.push_back(shadeMaterial);

    auto &baseConstruction = state->dataConstruction->Construct(1);
    baseConstruction.TypeIsWindow = true;
    baseConstruction.TotLayers = 1;
    baseConstruction.LayerPoint.allocate(1);
    baseConstruction.LayerPoint(1) = 1;

    auto &shadedConstruction = state->dataConstruction->Construct(2);
    shadedConstruction.TotLayers = 2;
    shadedConstruction.LayerPoint.allocate(2);
    shadedConstruction.LayerPoint(1) = 1;
    shadedConstruction.LayerPoint(2) = 2;

    state->dataSurface->TotSurfaces = 1;
    state->dataSurface->Surface.allocate(1);
    state->dataSurface->surfShades.allocate(1);
    state->dataSurface->SurfWinWindowModelType.allocate(1);
    auto &surface = state->dataSurface->Surface(1);
    surface.HeatTransSurf = true;
    surface.Construction = 1;
    surface.activeShadedConstruction = 2;
    state->dataSurface->SurfWinWindowModelType(1) = DataSurfaces::WindowModel::Detailed;

    InitWCE_SimplifiedOpticalData(*state);

    Real64 const glassReflectance = 1.0 - glassEmissivity;
    Real64 const shadeReflectance = 1.0 - shadeTransmittance - insideShadeEmissivity;
    Real64 const denominator = 1.0 - glassReflectance * shadeReflectance;
    EXPECT_NEAR(
        state->dataSurface->surfShades(1).effShadeEmi, insideShadeEmissivity * (1.0 + glassReflectance * shadeTransmittance / denominator), 1.0e-12);
    EXPECT_NEAR(state->dataSurface->surfShades(1).effGlassEmi, glassEmissivity * shadeTransmittance / denominator, 1.0e-12);
}

TEST_F(EnergyPlusFixture, WindowFrameTest)
{

    state->dataIPShortCut->lAlphaFieldBlanks = true;

    std::string const idf_objects =
        delimited_string({"Material,",
                          "  Concrete Block,          !- Name",
                          "  MediumRough,             !- Roughness",
                          "  0.1014984,               !- Thickness {m}",
                          "  0.3805070,               !- Conductivity {W/m-K}",
                          "  608.7016,                !- Density {kg/m3}",
                          "  836.8000;                !- Specific Heat {J/kg-K}",
                          "Construction,",
                          "  WallConstruction,        !- Name",
                          "  Concrete Block;          !- Outside Layer",
                          "WindowMaterial:SimpleGlazingSystem,",
                          "  WindowMaterial,          !- Name",
                          "  5.778,                   !- U-Factor {W/m2-K}",
                          "  0.819,                   !- Solar Heat Gain Coefficient",
                          "  0.881;                   !- Visible Transmittance",
                          "Construction,",
                          "  WindowConstruction,      !- Name",
                          "  WindowMaterial;          !- Outside Layer",
                          "WindowProperty:FrameAndDivider,",
                          "  WindowFrame,             !- Name",
                          "  0.05,                    !- Frame Width {m}",
                          "  0.00,                    !- Frame Outside Projection {m}",
                          "  0.00,                    !- Frame Inside Projection {m}",
                          "  5.0,                     !- Frame Conductance {W/m2-K}",
                          "  1.2,                     !- Ratio of Frame-Edge Glass Conductance to Center-Of-Glass Conductance",
                          "  0.8,                     !- Frame Solar Absorptance",
                          "  0.8,                     !- Frame Visible Absorptance",
                          "  0.9,                     !- Frame Thermal Hemispherical Emissivity",
                          "  DividedLite,             !- Divider Type",
                          "  0.02,                    !- Divider Width {m}",
                          "  2,                       !- Number of Horizontal Dividers",
                          "  2,                       !- Number of Vertical Dividers",
                          "  0.00,                    !- Divider Outside Projection {m}",
                          "  0.00,                    !- Divider Inside Projection {m}",
                          "  5.0,                     !- Divider Conductance {W/m2-K}",
                          "  1.2,                     !- Ratio of Divider-Edge Glass Conductance to Center-Of-Glass Conductance",
                          "  0.8,                     !- Divider Solar Absorptance",
                          "  0.8,                     !- Divider Visible Absorptance",
                          "  0.9;                     !- Divider Thermal Hemispherical Emissivity",
                          "FenestrationSurface:Detailed,",
                          "  FenestrationSurface,     !- Name",
                          "  Window,                  !- Surface Type",
                          "  WindowConstruction,      !- Construction Name",
                          "  Wall,                    !- Building Surface Name",
                          "  ,                        !- Outside Boundary Condition Object",
                          "  0.5000000,               !- View Factor to Ground",
                          "  WindowFrame,             !- Frame and Divider Name",
                          "  1.0,                     !- Multiplier",
                          "  4,                       !- Number of Vertices",
                          "  0.200000,0.000000,9.900000,  !- X,Y,Z ==> Vertex 1 {m}",
                          "  0.200000,0.000000,0.1000000,  !- X,Y,Z ==> Vertex 2 {m}",
                          "  9.900000,0.000000,0.1000000,  !- X,Y,Z ==> Vertex 3 {m}",
                          "  9.900000,0.000000,9.900000;  !- X,Y,Z ==> Vertex 4 {m}",
                          "BuildingSurface:Detailed,",
                          "  Wall,                    !- Name",
                          "  Wall,                    !- Surface Type",
                          "  WallConstruction,        !- Construction Name",
                          "  Zone,                    !- Zone Name",
                          "    ,                        !- Space Name",
                          "  Outdoors,                !- Outside Boundary Condition",
                          "  ,                        !- Outside Boundary Condition Object",
                          "  SunExposed,              !- Sun Exposure",
                          "  WindExposed,             !- Wind Exposure",
                          "  0.5000000,               !- View Factor to Ground",
                          "  4,                       !- Number of Vertices",
                          "  0.000000,0.000000,10.00000,  !- X,Y,Z ==> Vertex 1 {m}",
                          "  0.000000,0.000000,0,  !- X,Y,Z ==> Vertex 2 {m}",
                          "  10.00000,0.000000,0,  !- X,Y,Z ==> Vertex 3 {m}",
                          "  10.00000,0.000000,10.00000;  !- X,Y,Z ==> Vertex 4 {m}",
                          "BuildingSurface:Detailed,",
                          "  Floor,                   !- Name",
                          "  Floor,                   !- Surface Type",
                          "  WallConstruction,        !- Construction Name",
                          "  Zone,                    !- Zone Name",
                          "    ,                        !- Space Name",
                          "  Outdoors,                !- Outside Boundary Condition",
                          "  ,                        !- Outside Boundary Condition Object",
                          "  NoSun,                   !- Sun Exposure",
                          "  NoWind,                  !- Wind Exposure",
                          "  1.0,                     !- View Factor to Ground",
                          "  4,                       !- Number of Vertices",
                          "  0.000000,0.000000,0,  !- X,Y,Z ==> Vertex 1 {m}",
                          "  0.000000,10.000000,0,  !- X,Y,Z ==> Vertex 2 {m}",
                          "  10.00000,10.000000,0,  !- X,Y,Z ==> Vertex 3 {m}",
                          "  10.00000,0.000000,0;  !- X,Y,Z ==> Vertex 4 {m}",
                          "Zone,",
                          "  Zone,                    !- Name",
                          "  0,                       !- Direction of Relative North {deg}",
                          "  6.000000,                !- X Origin {m}",
                          "  6.000000,                !- Y Origin {m}",
                          "  0,                       !- Z Origin {m}",
                          "  1,                       !- Type",
                          "  1,                       !- Multiplier",
                          "  autocalculate,           !- Ceiling Height {m}",
                          "  autocalculate;           !- Volume {m3}"});

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    createFacilityElectricPowerServiceObject(*state);
    HeatBalanceManager::SetPreConstructionInputParameters(*state);

    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->TimeStepZone = 1;
    state->dataGlobal->TimeStepZoneSec = 60.0;
    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->BeginSimFlag = true;
    state->dataGlobal->BeginEnvrnFlag = true;
    state->dataEnvrn->OutBaroPress = 100000;

    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZTAV = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MRT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.0;

    HeatBalanceManager::ManageHeatBalance(*state);

    // This test will emulate NFRC 100 U-factor test
    int winNum = 0;

    for (size_t i = 1; i <= state->dataSurface->Surface.size(); ++i) {
        if (state->dataSurface->Surface(i).Class == DataSurfaces::SurfaceClass::Window) {
            winNum = i;
        }
    }

    int cNum = 0;

    for (size_t i = 1; i <= state->dataConstruction->Construct.size(); ++i) {
        if (state->dataConstruction->Construct(i).TypeIsWindow) {
            cNum = i;
        }
    }

    Real64 T_in = 21.0;
    Real64 T_out = -18.0;
    Real64 I_s = 0.0;
    Real64 v_ws = 5.5;

    // Overrides for testing
    state->dataHeatBal->SurfCosIncAng.dimension(1, 1, 3, 1.0);
    state->dataHeatBal->SurfSunlitFrac.dimension(1, 1, 3, 1.0);
    state->dataHeatBal->SurfSunlitFracWithoutReveal.dimension(1, 1, 3, 1.0);

    state->dataSurface->SurfOutDryBulbTemp(winNum) = T_out;
    state->dataHeatBal->SurfTempEffBulkAir(winNum) = T_in;
    state->dataSurface->SurfWinIRfromParentZone(winNum) = Constant::StefanBoltzmann * std::pow(T_in + Constant::Kelvin, 4);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MAT = T_in;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.01;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRat = 0.01;

    // initial guess temperatures
    int numTemps = 2 + 2 * state->dataConstruction->Construct(cNum).TotGlassLayers;
    Real64 inSurfTemp = T_in - (1.0 / (numTemps - 1)) * (T_in - T_out);
    Real64 outSurfTemp = T_out + (1.0 / (numTemps - 1)) * (T_in - T_out);

    Real64 h_exterior_f = 4 + v_ws * 4;
    Real64 h_exterior;

    state->dataEnvrn->BeamSolarRad = I_s;

    if (I_s > 0.0) {
        state->dataEnvrn->SunIsUp = true;
    }

    HeatBalanceSurfaceManager::InitSolarHeatGains(*state);
    SolarShading::CalcInteriorSolarDistribution(*state);

    // Calculate heat balance (iteratively solve for surface temperatures)
    Real64 outSurfTempPrev = outSurfTemp;
    Real64 inSurfTempPrev = inSurfTemp;

    Real64 outSurfTempDiff;
    Real64 inSurfTempDiff;

    int maxIterations = 20;
    Real64 testTolerance = 0.1; // deg C

    // Save tilt information for natural convection calculations
    Real64 tiltSave = state->dataSurface->Surface(winNum).Tilt;

    for (int i = 0; i < maxIterations; i++) {

        // Use complementary angle for exterior natural convection calculations
        state->dataSurface->Surface(1).Tilt = 180 - tiltSave;
        state->dataSurface->Surface(1).CosTilt = cos(state->dataSurface->Surface(winNum).Tilt * Constant::Pi / 180);
        state->dataSurface->Surface(1).SinTilt = sin(state->dataSurface->Surface(winNum).Tilt * Constant::Pi / 180);
        Convect::CalcISO15099WindowIntConvCoeff(
            *state,
            winNum,
            outSurfTemp,
            T_out); // This subroutine sets the global HConvIn( 1 ) variable. We will use it to set the exterior natural convection.
        h_exterior = h_exterior_f + state->dataHeatBalSurf->SurfHConvInt(winNum); // add natural convection

        // revert tilt for interior natural convection calculations
        state->dataSurface->Surface(1).Tilt = tiltSave;
        state->dataSurface->Surface(1).CosTilt = cos(tiltSave * Constant::Pi / 180);
        state->dataSurface->Surface(1).SinTilt = sin(tiltSave * Constant::Pi / 180);
        Convect::CalcISO15099WindowIntConvCoeff(
            *state,
            winNum,
            inSurfTemp,
            T_in); // This time it's actually being used as intended. HConvIn( 1 ) is referenced from the actual heat balance calculation.

        Window::CalcWindowHeatBalance(*state, winNum, h_exterior, inSurfTemp, outSurfTemp);

        outSurfTempDiff = std::fabs(outSurfTemp - outSurfTempPrev);
        inSurfTempDiff = std::fabs(inSurfTemp - inSurfTempPrev);

        if ((outSurfTempDiff < testTolerance) && (inSurfTempDiff < testTolerance)) {
            break;
        }

        outSurfTempPrev = outSurfTemp;
        inSurfTempPrev = inSurfTemp;
    }

    EXPECT_GT(state->dataSurface->SurfWinHeatLossRep(winNum), state->dataSurface->SurfWinHeatGain(winNum));
}

TEST_F(EnergyPlusFixture, WindowManager_FrameAndDividerAbsorbedRadiationIsUsed)
{
    // The solar absorbed by window frames and dividers and their share of the interior short-wave and radiant internal gains
    // (SurfWinFrameQRadOutAbs, SurfWinFrameQRadInAbs, SurfWinDividerQRadOutAbs, SurfWinDividerQRadInAbs) are set once
    // per time step in InitSolarHeatGains and InitIntSolarDistribution. The inside surface heat balance must pass them
    // to the frame and divider heat balance, and repeated calls in a time step must not change them.

    state->dataIPShortCut->lAlphaFieldBlanks = true;

    std::string const idf_objects = delimited_string({
        "  Material,",
        "    Concrete Block,          !- Name",
        "    MediumRough,             !- Roughness",
        "    0.1014984,               !- Thickness {m}",
        "    0.3805070,               !- Conductivity {W/m-K}",
        "    608.7016,                !- Density {kg/m3}",
        "    836.8000;                !- Specific Heat {J/kg-K}",

        "  Construction,",
        "    WallConstruction,        !- Name",
        "    Concrete Block;          !- Outside Layer",

        "  WindowMaterial:SimpleGlazingSystem,",
        "    WindowMaterial,          !- Name",
        "    2.0,                     !- U-Factor {W/m2-K}",
        "    0.6,                     !- Solar Heat Gain Coefficient",
        "    0.7;                     !- Visible Transmittance",

        "  Construction,",
        "    WindowConstruction,      !- Name",
        "    WindowMaterial;          !- Outside Layer",

        "  WindowProperty:FrameAndDivider,",
        "    WindowFrame,             !- Name",
        "    0.10,                    !- Frame Width {m}",
        "    0.05,                    !- Frame Outside Projection {m}",
        "    0.05,                    !- Frame Inside Projection {m}",
        "    5.0,                     !- Frame Conductance {W/m2-K}",
        "    1.2,                     !- Ratio of Frame-Edge Glass Conductance to Center-Of-Glass Conductance",
        "    0.8,                     !- Frame Solar Absorptance",
        "    0.8,                     !- Frame Visible Absorptance",
        "    0.9,                     !- Frame Thermal Hemispherical Emissivity",
        "    DividedLite,             !- Divider Type",
        "    0.05,                    !- Divider Width {m}",
        "    1,                       !- Number of Horizontal Dividers",
        "    1,                       !- Number of Vertical Dividers",
        "    0.02,                    !- Divider Outside Projection {m}",
        "    0.02,                    !- Divider Inside Projection {m}",
        "    5.0,                     !- Divider Conductance {W/m2-K}",
        "    1.2,                     !- Ratio of Divider-Edge Glass Conductance to Center-Of-Glass Conductance",
        "    0.8,                     !- Divider Solar Absorptance",
        "    0.8,                     !- Divider Visible Absorptance",
        "    0.9;                     !- Divider Thermal Hemispherical Emissivity",

        "  FenestrationSurface:Detailed,",
        "    FenestrationSurface,     !- Name",
        "    Window,                  !- Surface Type",
        "    WindowConstruction,      !- Construction Name",
        "    Wall,                    !- Building Surface Name",
        "    ,                        !- Outside Boundary Condition Object",
        "    0.5000000,               !- View Factor to Ground",
        "    WindowFrame,             !- Frame and Divider Name",
        "    1.0,                     !- Multiplier",
        "    4,                       !- Number of Vertices",
        "    2.000000,0.000000,6.000000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    2.000000,0.000000,2.000000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    8.000000,0.000000,2.000000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    8.000000,0.000000,6.000000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Wall,                    !- Name",
        "    Wall,                    !- Surface Type",
        "    WallConstruction,        !- Construction Name",
        "    Zone,                    !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0.000000,0.000000,10.00000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0.000000,0.000000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    10.00000,0.000000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    10.00000,0.000000,10.00000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Floor,                   !- Name",
        "    Floor,                   !- Surface Type",
        "    WallConstruction,        !- Construction Name",
        "    Zone,                    !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    1.0,                     !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0.000000,0.000000,0,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0.000000,10.000000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    10.00000,10.000000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    10.00000,0.000000,0;  !- X,Y,Z ==> Vertex 4 {m}",

        "  Zone,",
        "    Zone,                    !- Name",
        "    0,                       !- Direction of Relative North {deg}",
        "    6.000000,                !- X Origin {m}",
        "    6.000000,                !- Y Origin {m}",
        "    0,                       !- Z Origin {m}",
        "    1,                       !- Type",
        "    1,                       !- Multiplier",
        "    autocalculate,           !- Ceiling Height {m}",
        "    autocalculate;           !- Volume {m3}",
    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    createFacilityElectricPowerServiceObject(*state);
    HeatBalanceManager::SetPreConstructionInputParameters(*state);

    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->TimeStepZone = 1;
    state->dataGlobal->TimeStepZoneSec = 60.0;
    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->BeginSimFlag = true;
    state->dataGlobal->BeginEnvrnFlag = true;
    state->dataEnvrn->OutBaroPress = 100000;

    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZTAV = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MRT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.0;

    HeatBalanceManager::ManageHeatBalance(*state);

    int winNum = 0;
    for (int i = 1; i <= state->dataSurface->TotSurfaces; ++i) {
        if (state->dataSurface->Surface(i).Class == DataSurfaces::SurfaceClass::Window) {
            winNum = i;
        }
    }
    ASSERT_GT(winNum, 0);

    auto &s_surf = state->dataSurface;
    ASSERT_GT(s_surf->SurfWinFrameArea(winNum), 0.0);
    ASSERT_GT(s_surf->SurfWinDividerArea(winNum), 0.0);

    Real64 constexpr T_in = 24.0;
    Real64 constexpr T_out = 30.0;
    state->dataSurface->SurfOutDryBulbTemp(winNum) = T_out;
    state->dataEnvrn->SkyTemp = T_out - 10.0;
    state->dataEnvrn->SkyTempKelvin = state->dataEnvrn->SkyTemp + Constant::Kelvin;
    state->dataSurface->SurfWinIRfromParentZone(winNum) = Constant::StefanBoltzmann * std::pow(T_in + Constant::Kelvin, 4);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MAT = T_in;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.01;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRat = 0.01;
    for (auto &thisSpaceHB : state->dataZoneTempPredictorCorrector->spaceHeatBalance) {
        thisSpaceHB.MAT = T_in;
        thisSpaceHB.airHumRat = 0.01;
    }
    for (int i = 1; i <= state->dataSurface->TotSurfaces; ++i) {
        state->dataHeatBalSurf->SurfOutsideTempHist(1)(i) = T_out;
        state->dataHeatBalSurf->SurfTempIn(i) = T_in;
        state->dataHeatBalSurf->SurfTempInTmp(i) = T_in;
    }

    auto setAbsorbed = [&](Real64 const frameOut, Real64 const frameIn, Real64 const divOut, Real64 const divIn) {
        s_surf->SurfWinFrameQRadOutAbs(winNum) = frameOut;
        s_surf->SurfWinFrameQRadInAbs(winNum) = frameIn;
        s_surf->SurfWinDividerQRadOutAbs(winNum) = divOut;
        s_surf->SurfWinDividerQRadInAbs(winNum) = divIn;
    };

    Real64 constexpr frameOutAbs = 400.0; // W/m2, e.g. 500 W/m2 incident with a solar absorptance of 0.8
    Real64 constexpr frameInAbs = 40.0;   // W/m2, interior short-wave and radiant internal gains
    Real64 constexpr divOutAbs = 300.0;
    Real64 constexpr divInAbs = 30.0;

    // Exercise both inside surface heat balance routines (CTF only, and mixed heat transfer algorithms)
    for (bool const allCTF : {true, false}) {
        state->dataHeatBal->AllCTF = allCTF;

        setAbsorbed(0.0, 0.0, 0.0, 0.0);
        HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(*state);
        HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(*state);
        Real64 const frameTempOutNoAbs = s_surf->SurfWinFrameTempSurfOut(winNum);
        Real64 const frameTempInNoAbs = s_surf->SurfWinFrameTempIn(winNum);
        Real64 const divTempOutNoAbs = s_surf->SurfWinDividerTempSurfOut(winNum);
        Real64 const divTempInNoAbs = s_surf->SurfWinDividerTempIn(winNum);
        Real64 const frameGainNoAbs = s_surf->SurfWinFrameHeatGain(winNum) - s_surf->SurfWinFrameHeatLoss(winNum);

        setAbsorbed(frameOutAbs, frameInAbs, divOutAbs, divInAbs);
        // Call twice, as happens within a time step (predictor and corrector, radiant system resimulation)
        HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(*state);
        HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(*state);

        // The absorbed radiation is neither reset nor incremented by the projection long-wave terms
        EXPECT_DOUBLE_EQ(frameOutAbs, s_surf->SurfWinFrameQRadOutAbs(winNum));
        EXPECT_DOUBLE_EQ(frameInAbs, s_surf->SurfWinFrameQRadInAbs(winNum));
        EXPECT_DOUBLE_EQ(divOutAbs, s_surf->SurfWinDividerQRadOutAbs(winNum));
        EXPECT_DOUBLE_EQ(divInAbs, s_surf->SurfWinDividerQRadInAbs(winNum));

        // Frame and divider are heated by the absorbed radiation (on develop before this fix the temperatures did not change),
        // and the frame passes part of it to the zone air
        EXPECT_GT(s_surf->SurfWinFrameTempSurfOut(winNum), frameTempOutNoAbs + 10.0);
        EXPECT_GT(s_surf->SurfWinFrameTempIn(winNum), frameTempInNoAbs + 3.0);
        EXPECT_GT(s_surf->SurfWinDividerTempSurfOut(winNum), divTempOutNoAbs + 10.0);
        EXPECT_GT(s_surf->SurfWinDividerTempIn(winNum), divTempInNoAbs + 3.0);
        Real64 const frameAbsorbed = s_surf->SurfWinFrameArea(winNum) * (frameOutAbs + frameInAbs);
        EXPECT_GT(s_surf->SurfWinFrameHeatGain(winNum) - s_surf->SurfWinFrameHeatLoss(winNum), frameGainNoAbs + 0.05 * frameAbsorbed);
    }

    // System radiant gains can change between inside heat balance calls as radiant equipment is simulated. They must be
    // applied using the current value without changing the timestep-static absorbed-radiation arrays.
    state->dataSurface->allGetsRadiantHeatSurfaceList.emplace_back(winNum);
    auto &surfQRadFromHVAC = state->dataHeatBalFanSys->surfQRadFromHVAC(winNum);
    setAbsorbed(0.0, 0.0, 0.0, 0.0);
    surfQRadFromHVAC.HTRadSys = 0.0;
    HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(*state);
    HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(*state);
    Real64 const frameTempInNoHVAC = s_surf->SurfWinFrameTempIn(winNum);
    Real64 const divTempInNoHVAC = s_surf->SurfWinDividerTempIn(winNum);
    Real64 const frameGainNoHVAC = s_surf->SurfWinFrameHeatGain(winNum) - s_surf->SurfWinFrameHeatLoss(winNum);

    Real64 const glassArea = s_surf->Surface(winNum).Area;
    Real64 const frameArea = s_surf->SurfWinFrameArea(winNum) * (1.0 + 0.5 * s_surf->SurfWinProjCorrFrIn(winNum));
    Real64 const dividerArea = s_surf->SurfWinDividerArea(winNum);
    Real64 const dividerProj = s_surf->SurfWinProjCorrDivIn(winNum);
    Real64 const receivingArea = glassArea + frameArea + dividerArea * (1.0 + dividerProj);
    state->dataHighTempRadSys->HighTempRadSys.allocate(1);
    auto &heater = state->dataHighTempRadSys->HighTempRadSys(1);
    heater.ZonePtr = 1;
    heater.FracRadiant = 1.0;
    heater.TotSurfToDistrib = 1;
    heater.SurfacePtr.dimension(1, winNum);
    heater.FracDistribToSurf.dimension(1, 1.0);
    heater.QHTRRadSource = 200.0 * glassArea;
    HighTempRadiantSystem::DistributeHTRadGains(*state);
    HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(*state);
    HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(*state);

    EXPECT_NEAR(heater.QHTRRadSource / receivingArea, state->dataHeatBalSurf->SurfQdotRadHVACInPerArea(winNum), 1.0e-12);
    HeatBalanceSurfaceManager::ReportSurfaceHeatBalance(*state);
    EXPECT_NEAR(heater.QHTRRadSource, state->dataHeatBalSurf->SurfQdotRadHVACInRep(winNum), 1.0e-12);
    EXPECT_DOUBLE_EQ(0.0, s_surf->SurfWinFrameQRadInAbs(winNum));
    EXPECT_DOUBLE_EQ(0.0, s_surf->SurfWinDividerQRadInAbs(winNum));
    EXPECT_GT(s_surf->SurfWinFrameTempIn(winNum), frameTempInNoHVAC + 1.0);
    EXPECT_GT(s_surf->SurfWinDividerTempIn(winNum), divTempInNoHVAC + 1.0);
    EXPECT_GT(s_surf->SurfWinFrameHeatGain(winNum) - s_surf->SurfWinFrameHeatLoss(winNum), frameGainNoHVAC);

    // EnergyPlus uses the full receiving area to check the radiant flux limit.
    heater.QHTRRadSource = 0.5 * (glassArea + receivingArea) * DataHeatBalFanSys::MaxRadHeatFlux;
    HighTempRadiantSystem::DistributeHTRadGains(*state);
    EXPECT_DOUBLE_EQ(heater.QHTRRadSource / receivingArea, surfQRadFromHVAC.HTRadSys);

    s_surf->SurfWinShadingFlag(winNum) = DataSurfaces::WinShadingType::IntBlind;
    for (Real64 transmittance : {0.0, 0.4, 1.0}) {
        s_surf->surfShades(winNum).blind.TAR.IR.Bk.Tra = transmittance;
        EXPECT_DOUBLE_EQ(glassArea + frameArea + dividerArea * (1.0 + transmittance * dividerProj),
                         HeatBalanceSurfaceManager::surfQRadHVACReceivingArea(*state, winNum));
    }

    state->dataWindowManager->inExtWindowModel->setExternalLibraryModel(Window::WindowsModel::External);
    EXPECT_DOUBLE_EQ(glassArea + dividerArea, HeatBalanceSurfaceManager::surfQRadHVACReceivingArea(*state, winNum));
    s_surf->SurfWinShadingFlag(winNum) = DataSurfaces::WinShadingType::NoShade;
    EXPECT_DOUBLE_EQ(glassArea, HeatBalanceSurfaceManager::surfQRadHVACReceivingArea(*state, winNum));
    EXPECT_THROW(HighTempRadiantSystem::DistributeHTRadGains(*state), FatalError);
}

TEST_F(EnergyPlusFixture, WindowManager_WindowMultiplierPreservesFrameAndDividerSolarFlux)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "  Zone,",
        "    Zone;                    !- Name",

        "  Material,",
        "    Concrete,                !- Name",
        "    MediumRough,             !- Roughness",
        "    0.1,                     !- Thickness {m}",
        "    0.38,                    !- Conductivity {W/m-K}",
        "    608,                     !- Density {kg/m3}",
        "    836;                     !- Specific Heat {J/kg-K}",

        "  Construction,",
        "    WallConstruction,        !- Name",
        "    Concrete;                !- Outside Layer",

        "  WindowMaterial:SimpleGlazingSystem,",
        "    Glass,                   !- Name",
        "    2.0,                     !- U-Factor {W/m2-K}",
        "    0.6,                     !- Solar Heat Gain Coefficient",
        "    0.7;                     !- Visible Transmittance",

        "  Construction,",
        "    Glazing,                 !- Name",
        "    Glass;                   !- Outside Layer",

        "  WindowProperty:FrameAndDivider,",
        "    Frame,                   !- Name",
        "    0.1,                     !- Frame Width {m}",
        "    0.05,                    !- Frame Outside Projection {m}",
        "    0.05,                    !- Frame Inside Projection {m}",
        "    5,                       !- Frame Conductance {W/m2-K}",
        "    1.2,                     !- Ratio of Frame-Edge Glass Conductance to Center-Of-Glass Conductance",
        "    0.8,                     !- Frame Solar Absorptance",
        "    0.8,                     !- Frame Visible Absorptance",
        "    0.9,                     !- Frame Thermal Hemispherical Emissivity",
        "    DividedLite,             !- Divider Type",
        "    0.05,                    !- Divider Width {m}",
        "    1,                       !- Number of Horizontal Dividers",
        "    1,                       !- Number of Vertical Dividers",
        "    0.02,                    !- Divider Outside Projection {m}",
        "    0.02,                    !- Divider Inside Projection {m}",
        "    5,                       !- Divider Conductance {W/m2-K}",
        "    1.2,                     !- Ratio of Divider-Edge Glass Conductance to Center-Of-Glass Conductance",
        "    0.8,                     !- Divider Solar Absorptance",
        "    0.8,                     !- Divider Visible Absorptance",
        "    0.9;                     !- Divider Thermal Hemispherical Emissivity",

        "  BuildingSurface:Detailed,",
        "    Wall,                    !- Name",
        "    Wall,                    !- Surface Type",
        "    WallConstruction,        !- Construction Name",
        "    Zone,                    !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5,                     !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,0,10,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,0,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    10,0,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    10,0,10;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Floor,                   !- Name",
        "    Floor,                   !- Surface Type",
        "    WallConstruction,        !- Construction Name",
        "    Zone,                    !- Zone Name",
        "    ,                        !- Space Name",
        "    Ground,                  !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    1,                       !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,0,0,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,10,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    10,10,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    10,0,0;  !- X,Y,Z ==> Vertex 4 {m}",

        "  FenestrationSurface:Detailed,",
        "    Single,                  !- Name",
        "    Window,                  !- Surface Type",
        "    Glazing,                 !- Construction Name",
        "    Wall,                    !- Building Surface Name",
        "    ,                        !- Outside Boundary Condition Object",
        "    0.5,                     !- View Factor to Ground",
        "    Frame,                   !- Frame and Divider Name",
        "    1,                       !- Multiplier",
        "    4,                       !- Number of Vertices",
        "    1,0,4,  !- X,Y,Z ==> Vertex 1 {m}",
        "    1,0,2,  !- X,Y,Z ==> Vertex 2 {m}",
        "    3,0,2,  !- X,Y,Z ==> Vertex 3 {m}",
        "    3,0,4;  !- X,Y,Z ==> Vertex 4 {m}",

        "  FenestrationSurface:Detailed,",
        "    Double,                  !- Name",
        "    Window,                  !- Surface Type",
        "    Glazing,                 !- Construction Name",
        "    Wall,                    !- Building Surface Name",
        "    ,                        !- Outside Boundary Condition Object",
        "    0.5,                     !- View Factor to Ground",
        "    Frame,                   !- Frame and Divider Name",
        "    2,                       !- Multiplier",
        "    4,                       !- Number of Vertices",
        "    4,0,4,  !- X,Y,Z ==> Vertex 1 {m}",
        "    4,0,2,  !- X,Y,Z ==> Vertex 2 {m}",
        "    6,0,2,  !- X,Y,Z ==> Vertex 3 {m}",
        "    6,0,4;  !- X,Y,Z ==> Vertex 4 {m}",
    })));
    state->init_state(*state);
    createFacilityElectricPowerServiceObject(*state);
    HeatBalanceManager::SetPreConstructionInputParameters(*state);
    state->dataGlobal->TimeStep = state->dataGlobal->HourOfDay = state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->TimeStepZone = 1.0;
    state->dataGlobal->TimeStepZoneSec = 3600.0;
    state->dataGlobal->BeginSimFlag = state->dataGlobal->BeginEnvrnFlag = true;
    state->dataEnvrn->OutBaroPress = 101325.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    HeatBalanceManager::ManageHeatBalance(*state);

    auto &surfaces = *state->dataSurface;
    int const single = Util::FindItemInList("SINGLE", surfaces.Surface);
    int const doubled = Util::FindItemInList("DOUBLE", surfaces.Surface);
    ASSERT_GT(single, 0);
    ASSERT_GT(doubled, 0);
    ASSERT_DOUBLE_EQ(2.0 * surfaces.SurfWinFrameArea(single), surfaces.SurfWinFrameArea(doubled));
    ASSERT_DOUBLE_EQ(2.0 * surfaces.SurfWinDividerArea(single), surfaces.SurfWinDividerArea(doubled));

    state->dataEnvrn->SunIsUp = true;
    state->dataEnvrn->SOLCOS = {0.0, -0.6, 0.8};
    state->dataSolarShading->SUNCOS = state->dataEnvrn->SOLCOS;
    state->dataEnvrn->BeamSolarRad = 500.0;
    for (int surfNum : {single, doubled}) {
        state->dataHeatBal->SurfCosIncAng(1, 1, surfNum) = 0.6;
        state->dataHeatBal->SurfSunlitFrac(1, 1, surfNum) = 1.0;
        SolarShading::CalcFrameDividerShadow(*state, surfNum, surfaces.Surface(surfNum).FrameDivider, 1);
    }
    HeatBalanceSurfaceManager::InitSolarHeatGains(*state);

    EXPECT_LT(surfaces.SurfaceWindow(single).OutProjSLFracMult[1], 1.0);
    EXPECT_DOUBLE_EQ(surfaces.SurfaceWindow(single).OutProjSLFracMult[1], surfaces.SurfaceWindow(doubled).OutProjSLFracMult[1]);
    EXPECT_GT(surfaces.SurfWinFrameQRadInAbs(single), 0.0);
    EXPECT_GT(surfaces.SurfWinDividerQRadInAbs(single), 0.0);
    EXPECT_DOUBLE_EQ(surfaces.SurfWinFrameQRadInAbs(single), surfaces.SurfWinFrameQRadInAbs(doubled));
    EXPECT_DOUBLE_EQ(surfaces.SurfWinFrameQRadOutAbs(single), surfaces.SurfWinFrameQRadOutAbs(doubled));
    EXPECT_DOUBLE_EQ(surfaces.SurfWinDividerQRadInAbs(single), surfaces.SurfWinDividerQRadInAbs(doubled));
    EXPECT_DOUBLE_EQ(surfaces.SurfWinDividerQRadOutAbs(single), surfaces.SurfWinDividerQRadOutAbs(doubled));
}

TEST_F(EnergyPlusFixture, WindowManager_TransAndReflAtPhi)
{

    Real64 cs = 0.86603; // Cosine of incidence angle
    Real64 tf0 = 0.8980; // Transmittance at zero incidence angle
    Real64 rf0 = 0.0810; // Front reflectance at zero incidence angle
    Real64 rb0 = 0.0810; // Back reflectance at zero incidence angle

    Real64 tfp = 0.; // Transmittance at cs
    Real64 rfp = 0.; // Front reflectance at cs
    Real64 rbp = 0.; // Back reflectance at cs

    bool SimpleGlazingSystem = false; // .TRUE. if simple block model being used
    Real64 SimpleGlazingSHGC = 0.;    // SHGC value to use in alternate model for simple glazing system
    Real64 SimpleGlazingU = 0.;       // U-factor value to use in alternate model for simple glazing system

    TransAndReflAtPhi(cs, tf0, rf0, rb0, tfp, rfp, rbp, SimpleGlazingSystem, SimpleGlazingSHGC, SimpleGlazingU);

    EXPECT_NEAR(tfp, 0.89455, 0.0001);
    EXPECT_NEAR(rfp, 0.08323, 0.0001);
    EXPECT_NEAR(rbp, 0.08323, 0.0001);

    tf0 = 0.25; // Transmittance at zero incidence angle
    rf0 = 0.55; // Front reflectance at zero incidence angle
    rb0 = 0.55; // Back reflectance at zero incidence angle

    tfp = 0.; // Transmittance at cs
    rfp = 0.; // Front reflectance at cs
    rbp = 0.; // Back reflectance at cs

    SimpleGlazingSystem = true; // .TRUE. if simple block model being used
    SimpleGlazingSHGC = 0.335;  // SHGC value to use in alternate model for simple glazing system
    SimpleGlazingU = 1.704;     // U-factor value to use in alternate model for simple glazing system

    for (Real64 theta = 0.0; theta <= Constant::PiOvr2; theta += Constant::PiOvr2 / 10.0) {
        cs = std::cos(theta); // Cosine of incidence angle
        TransAndReflAtPhi(cs, tf0, rf0, rb0, tfp, rfp, rbp, SimpleGlazingSystem, SimpleGlazingSHGC, SimpleGlazingU);
        Real64 afp = 1. - tfp - rfp;

        EXPECT_GE(afp, 0.00);
    }
}

TEST_F(EnergyPlusFixture, WindowManager_RefAirTempTest)
{
    // GitHub issue 6037
    bool ErrorsFound(false);

    std::string const idf_objects =
        delimited_string({"Material,",
                          "  Concrete Block,          !- Name",
                          "  MediumRough,             !- Roughness",
                          "  0.1014984,               !- Thickness {m}",
                          "  0.3805070,               !- Conductivity {W/m-K}",
                          "  608.7016,                !- Density {kg/m3}",
                          "  836.8000;                !- Specific Heat {J/kg-K}",
                          "Construction,",
                          "  WallConstruction,        !- Name",
                          "  Concrete Block;          !- Outside Layer",
                          "WindowMaterial:SimpleGlazingSystem,",
                          "  WindowMaterial,          !- Name",
                          "  5.778,                   !- U-Factor {W/m2-K}",
                          "  0.819,                   !- Solar Heat Gain Coefficient",
                          "  0.881;                   !- Visible Transmittance",
                          "Construction,",
                          "  WindowConstruction,      !- Name",
                          "  WindowMaterial;          !- Outside Layer",
                          "WindowProperty:FrameAndDivider,",
                          "  WindowFrame,             !- Name",
                          "  0.05,                    !- Frame Width {m}",
                          "  0.00,                    !- Frame Outside Projection {m}",
                          "  0.00,                    !- Frame Inside Projection {m}",
                          "  5.0,                     !- Frame Conductance {W/m2-K}",
                          "  1.2,                     !- Ratio of Frame-Edge Glass Conductance to Center-Of-Glass Conductance",
                          "  0.8,                     !- Frame Solar Absorptance",
                          "  0.8,                     !- Frame Visible Absorptance",
                          "  0.9,                     !- Frame Thermal Hemispherical Emissivity",
                          "  DividedLite,             !- Divider Type",
                          "  0.02,                    !- Divider Width {m}",
                          "  2,                       !- Number of Horizontal Dividers",
                          "  2,                       !- Number of Vertical Dividers",
                          "  0.00,                    !- Divider Outside Projection {m}",
                          "  0.00,                    !- Divider Inside Projection {m}",
                          "  5.0,                     !- Divider Conductance {W/m2-K}",
                          "  1.2,                     !- Ratio of Divider-Edge Glass Conductance to Center-Of-Glass Conductance",
                          "  0.8,                     !- Divider Solar Absorptance",
                          "  0.8,                     !- Divider Visible Absorptance",
                          "  0.9;                     !- Divider Thermal Hemispherical Emissivity",
                          "FenestrationSurface:Detailed,",
                          "  FenestrationSurface,     !- Name",
                          "  Window,                  !- Surface Type",
                          "  WindowConstruction,      !- Construction Name",
                          "  Wall,                    !- Building Surface Name",
                          "  ,                        !- Outside Boundary Condition Object",
                          "  0.5000000,               !- View Factor to Ground",
                          "  WindowFrame,             !- Frame and Divider Name",
                          "  1.0,                     !- Multiplier",
                          "  4,                       !- Number of Vertices",
                          "  0.200000,0.000000,9.900000,  !- X,Y,Z ==> Vertex 1 {m}",
                          "  0.200000,0.000000,0.1000000,  !- X,Y,Z ==> Vertex 2 {m}",
                          "  9.900000,0.000000,0.1000000,  !- X,Y,Z ==> Vertex 3 {m}",
                          "  9.900000,0.000000,9.900000;  !- X,Y,Z ==> Vertex 4 {m}",
                          "BuildingSurface:Detailed,",
                          "  Wall,                    !- Name",
                          "  Wall,                    !- Surface Type",
                          "  WallConstruction,        !- Construction Name",
                          "  Zone,                    !- Zone Name",
                          "    ,                        !- Space Name",
                          "  Outdoors,                !- Outside Boundary Condition",
                          "  ,                        !- Outside Boundary Condition Object",
                          "  SunExposed,              !- Sun Exposure",
                          "  WindExposed,             !- Wind Exposure",
                          "  0.5000000,               !- View Factor to Ground",
                          "  4,                       !- Number of Vertices",
                          "  0.000000,0.000000,10.00000,  !- X,Y,Z ==> Vertex 1 {m}",
                          "  0.000000,0.000000,0,  !- X,Y,Z ==> Vertex 2 {m}",
                          "  10.00000,0.000000,0,  !- X,Y,Z ==> Vertex 3 {m}",
                          "  10.00000,0.000000,10.00000;  !- X,Y,Z ==> Vertex 4 {m}",
                          "BuildingSurface:Detailed,",
                          "  Floor,                   !- Name",
                          "  Floor,                   !- Surface Type",
                          "  WallConstruction,        !- Construction Name",
                          "  Zone,                    !- Zone Name",
                          "    ,                        !- Space Name",
                          "  Outdoors,                !- Outside Boundary Condition",
                          "  ,                        !- Outside Boundary Condition Object",
                          "  NoSun,                   !- Sun Exposure",
                          "  NoWind,                  !- Wind Exposure",
                          "  1.0,                     !- View Factor to Ground",
                          "  4,                       !- Number of Vertices",
                          "  0.000000,0.000000,0,  !- X,Y,Z ==> Vertex 1 {m}",
                          "  0.000000,10.000000,0,  !- X,Y,Z ==> Vertex 2 {m}",
                          "  10.00000,10.000000,0,  !- X,Y,Z ==> Vertex 3 {m}",
                          "  10.00000,0.000000,0;  !- X,Y,Z ==> Vertex 4 {m}",
                          "Zone,",
                          "  Zone,                    !- Name",
                          "  0,                       !- Direction of Relative North {deg}",
                          "  6.000000,                !- X Origin {m}",
                          "  6.000000,                !- Y Origin {m}",
                          "  0,                       !- Z Origin {m}",
                          "  1,                       !- Type",
                          "  1,                       !- Multiplier",
                          "  autocalculate,           !- Ceiling Height {m}",
                          "  autocalculate;           !- Volume {m3}"});

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    state->dataHeatBal->ZoneIntGain.allocate(1);

    createFacilityElectricPowerServiceObject(*state);
    HeatBalanceManager::SetPreConstructionInputParameters(*state);
    HeatBalanceManager::GetProjectControlData(*state, ErrorsFound);
    HeatBalanceManager::GetFrameAndDividerData(*state);
    Material::GetMaterialData(*state, ErrorsFound);
    HeatBalanceManager::GetConstructData(*state, ErrorsFound);
    HeatBalanceManager::GetBuildingData(*state, ErrorsFound);

    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->TimeStepZone = 1;
    state->dataGlobal->TimeStepZoneSec = 3600.0;
    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->BeginSimFlag = true;
    state->dataGlobal->BeginEnvrnFlag = true;
    state->dataEnvrn->OutBaroPress = 100000;

    HeatBalanceManager::AllocateHeatBalArrays(*state);
    SolarShading::AllocateModuleArrays(*state);
    HeatBalanceSurfaceManager::AllocateSurfaceHeatBalArrays(*state);

    state->dataZoneEquip->ZoneEquipConfig.allocate(1);
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneName = "Zone";
    state->dataHeatBal->Zone(1).IsControlled = true;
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

    state->dataLoopNodes->Node.allocate(4);
    state->dataHeatBal->SurfTempEffBulkAir.allocate(3);
    state->dataHeatBalSurf->SurfTempInTmp.allocate(3);
    state->dataHeatBalSurf->SurfHAirExt.allocate(3);

    int surfNum1 = Util::FindItemInList("WALL", state->dataSurface->Surface);
    int surfNum2 = Util::FindItemInList("FENESTRATIONSURFACE", state->dataSurface->Surface);
    int surfNum3 = Util::FindItemInList("FLOOR", state->dataSurface->Surface);

    state->dataSurface->Surface(surfNum1).HeatTransSurf = true;
    state->dataSurface->Surface(surfNum2).HeatTransSurf = true;
    state->dataSurface->Surface(surfNum3).HeatTransSurf = true;
    state->dataSurface->Surface(surfNum1).Area = 10.0;
    state->dataSurface->Surface(surfNum2).Area = 10.0;
    state->dataSurface->Surface(surfNum3).Area = 10.0;
    state->dataSurface->Surface(surfNum1).SolarEnclIndex = 1;
    state->dataSurface->Surface(surfNum2).SolarEnclIndex = 1;
    state->dataSurface->Surface(surfNum3).SolarEnclIndex = 1;
    state->dataHeatBalSurf->SurfTempInTmp(surfNum1) = 15.0;
    state->dataHeatBalSurf->SurfTempInTmp(surfNum2) = 20.0;
    state->dataHeatBalSurf->SurfTempInTmp(surfNum3) = 25.0;
    state->dataHeatBal->SurfTempEffBulkAir(surfNum1) = 10.0;
    state->dataHeatBal->SurfTempEffBulkAir(surfNum2) = 10.0;
    state->dataHeatBal->SurfTempEffBulkAir(surfNum3) = 10.0;

    state->dataLoopNodes->Node(1).Temp = 20.0;
    state->dataLoopNodes->Node(2).Temp = 20.0;
    state->dataLoopNodes->Node(3).Temp = 20.0;
    state->dataLoopNodes->Node(4).Temp = 20.0;
    state->dataLoopNodes->Node(1).MassFlowRate = 0.1;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.1;
    state->dataLoopNodes->Node(3).MassFlowRate = 0.1;
    state->dataLoopNodes->Node(4).MassFlowRate = 0.1;

    state->dataHeatBalSurf->SurfHConvInt(surfNum1) = 0.5;
    state->dataHeatBalSurf->SurfHConvInt(surfNum2) = 0.5;
    state->dataHeatBalSurf->SurfHConvInt(surfNum3) = 0.5;
    state->dataHeatBal->Zone(1).IsControlled = true;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MAT = 25.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.011;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRat = 0.011;
    state->dataZoneTempPredictorCorrector->spaceHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->spaceHeatBalance(1).MAT = 25.0;
    state->dataZoneTempPredictorCorrector->spaceHeatBalance(1).airHumRatAvg = 0.011;
    state->dataZoneTempPredictorCorrector->spaceHeatBalance(1).airHumRat = 0.011;

    state->dataSurface->SurfTAirRef(surfNum1) = DataSurfaces::RefAirTemp::ZoneMeanAirTemp;
    state->dataSurface->SurfTAirRef(surfNum2) = DataSurfaces::RefAirTemp::ZoneSupplyAirTemp;
    state->dataSurface->SurfTAirRef(surfNum3) = DataSurfaces::RefAirTemp::AdjacentAirTemp;

    state->dataHeatBalSurf->SurfWinCoeffAdjRatio.allocate(3);
    state->dataHeatBalSurf->SurfWinCoeffAdjRatio(surfNum2) = 1.0;

    state->dataHeatBal->SurfQRadSWOutIncident = 0.0;
    state->dataHeatBal->SurfWinQRadSWwinAbs = 0.0;
    state->dataHeatBal->SurfQdotRadIntGainsInPerArea = 0.0;

    state->dataHeatBalSurf->SurfQdotRadHVACInPerArea = 0.0;
    state->dataSurface->SurfWinTransSolar = 0.0;
    state->dataHeatBal->EnclSolQSWRad = 0.0;

    Real64 inSurfTemp;
    Real64 outSurfTemp;

    // Calculate temperature based on supply flow rate
    Window::CalcWindowHeatBalance(*state, surfNum2, state->dataHeatBalSurf->SurfHConvInt(surfNum2), inSurfTemp, outSurfTemp);
    EXPECT_NEAR(20.0, state->dataHeatBal->SurfTempEffBulkAir(surfNum2), 0.0001);
    // Calculate temperature based on zone temperature with supply flow rate = 0
    state->dataLoopNodes->Node(1).MassFlowRate = 0.0;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.0;
    Window::CalcWindowHeatBalance(*state, surfNum2, state->dataHeatBalSurf->SurfHConvInt(surfNum2), inSurfTemp, outSurfTemp);
    EXPECT_NEAR(25.0, state->dataHeatBal->SurfTempEffBulkAir(surfNum2), 0.0001);

    // Adjacent surface
    state->dataLoopNodes->Node(1).MassFlowRate = 0.1;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.1;
    state->dataSurface->Surface(1).ExtBoundCond = 2;
    Window::CalcWindowHeatBalance(*state, surfNum2, state->dataHeatBalSurf->SurfHConvInt(surfNum2), inSurfTemp, outSurfTemp);
    EXPECT_NEAR(20.0, state->dataHeatBal->SurfTempEffBulkAir(surfNum2), 0.0001);

    state->dataLoopNodes->Node(1).MassFlowRate = 0.0;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.0;
    state->dataSurface->Surface(1).ExtBoundCond = 2;
    state->dataSurface->Surface(2).ExtBoundCond = 1;
    state->dataSurface->SurfTAirRef(1) = DataSurfaces::RefAirTemp::ZoneSupplyAirTemp;
    Window::CalcWindowHeatBalance(*state, surfNum2, state->dataHeatBalSurf->SurfHConvInt(surfNum2), inSurfTemp, outSurfTemp);
    EXPECT_NEAR(25.0, state->dataHeatBal->SurfTempEffBulkAir(surfNum2), 0.0001);
}

TEST_F(EnergyPlusFixture, SpectralAngularPropertyTest)
{
    state->dataIPShortCut->lAlphaFieldBlanks = true;

    std::string const idf_objects = delimited_string({

        "  Building,",
        "    Small Office with AirflowNetwork model,  !- Name",
        "    0,                       !- North Axis {deg}",
        "    Suburbs,                 !- Terrain",
        "    0.001,                   !- Loads Convergence Tolerance Value",
        "    0.0050000,               !- Temperature Convergence Tolerance Value {deltaC}",
        "    FullInteriorAndExterior, !- Solar Distribution",
        "    25,                      !- Maximum Number of Warmup Days",
        "    6;                       !- Minimum Number of Warmup Days",

        "  Timestep,6;",

        "  SurfaceConvectionAlgorithm:Inside,TARP;",

        "  SurfaceConvectionAlgorithm:Outside,DOE-2;",

        "  HeatBalanceAlgorithm,ConductionTransferFunction;",

        "  ZoneCapacitanceMultiplier:ResearchSpecial,",
        "    Multiplier,              !- Name",
        "    ,                        !- Zone or ZoneList Name",
        "    1.0,                     !- Temperature Capacity Multiplier",
        "    1.0,                     !- Humidity Capacity Multiplier",
        "    1.0,                     !- Carbon Dioxide Capacity Multiplier",
        "    ;                        !- Generic Contaminant Capacity Multiplier",

        "  SimulationControl,",
        "    No,                      !- Do Zone Sizing Calculation",
        "    No,                      !- Do System Sizing Calculation",
        "    No,                      !- Do Plant Sizing Calculation",
        "    Yes,                     !- Run Simulation for Sizing Periods",
        "    No;                      !- Run Simulation for Weather File Run Periods",

        "  RunPeriod,",
        "    WinterDay,               !- Name",
        "    1,                       !- Begin Month",
        "    14,                      !- Begin Day of Month",
        "    ,                        !- Begin Year",
        "    1,                       !- End Month",
        "    14,                      !- End Day of Month",
        "    ,                        !- End Year",
        "    Tuesday,                 !- Day of Week for Start Day",
        "    Yes,                     !- Use Weather File Holidays and Special Days",
        "    Yes,                     !- Use Weather File Daylight Saving Period",
        "    No,                      !- Apply Weekend Holiday Rule",
        "    Yes,                     !- Use Weather File Rain Indicators",
        "    Yes;                     !- Use Weather File Snow Indicators",

        "  RunPeriod,",
        "    SummerDay,               !- Name",
        "    7,                       !- Begin Month",
        "    7,                       !- Begin Day of Month",
        "    ,                        !- Begin Year",
        "    7,                       !- End Month",
        "    7,                       !- End Day of Month",
        "    ,                        !- End Year",
        "    Tuesday,                 !- Day of Week for Start Day",
        "    Yes,                     !- Use Weather File Holidays and Special Days",
        "    Yes,                     !- Use Weather File Daylight Saving Period",
        "    No,                      !- Apply Weekend Holiday Rule",
        "    Yes,                     !- Use Weather File Rain Indicators",
        "    No;                      !- Use Weather File Snow Indicators",

        "  Site:Location,",
        "    CHICAGO_IL_USA TMY2-94846,  !- Name",
        "    41.78,                   !- Latitude {deg}",
        "    -87.75,                  !- Longitude {deg}",
        "    -6.00,                   !- Time Zone {hr}",
        "    190.00;                  !- Elevation {m}",

        "  SizingPeriod:DesignDay,",
        "    CHICAGO_IL_USA Annual Heating 99% Design Conditions DB,  !- Name",
        "    1,                       !- Month",
        "    21,                      !- Day of Month",
        "    WinterDesignDay,         !- Day Type",
        "    -17.3,                   !- Maximum Dry-Bulb Temperature {C}",
        "    0.0,                     !- Daily Dry-Bulb Temperature Range {deltaC}",
        "    ,                        !- Dry-Bulb Temperature Range Modifier Type",
        "    ,                        !- Dry-Bulb Temperature Range Modifier Day Schedule Name",
        "    Wetbulb,                 !- Humidity Condition Type",
        "    -17.3,                   !- Wetbulb or DewPoint at Maximum Dry-Bulb {C}",
        "    ,                        !- Humidity Condition Day Schedule Name",
        "    ,                        !- Humidity Ratio at Maximum Dry-Bulb {kgWater/kgDryAir}",
        "    ,                        !- Enthalpy at Maximum Dry-Bulb {J/kg}",
        "    ,                        !- Daily Wet-Bulb Temperature Range {deltaC}",
        "    99063.,                  !- Barometric Pressure {Pa}",
        "    4.9,                     !- Wind Speed {m/s}",
        "    270,                     !- Wind Direction {deg}",
        "    No,                      !- Rain Indicator",
        "    No,                      !- Snow Indicator",
        "    No,                      !- Daylight Saving Time Indicator",
        "    ASHRAEClearSky,          !- Solar Model Indicator",
        "    ,                        !- Beam Solar Day Schedule Name",
        "    ,                        !- Diffuse Solar Day Schedule Name",
        "    ,                        !- ASHRAE Clear Sky Optical Depth for Beam Irradiance (taub) {dimensionless}",
        "    ,                        !- ASHRAE Clear Sky Optical Depth for Diffuse Irradiance (taud) {dimensionless}",
        "    0.0;                     !- Sky Clearness",

        "  SizingPeriod:DesignDay,",
        "    CHICAGO_IL_USA Annual Cooling 1% Design Conditions DB/MCWB,  !- Name",
        "    7,                       !- Month",
        "    21,                      !- Day of Month",
        "    SummerDesignDay,         !- Day Type",
        "    31.5,                    !- Maximum Dry-Bulb Temperature {C}",
        "    10.7,                    !- Daily Dry-Bulb Temperature Range {deltaC}",
        "    ,                        !- Dry-Bulb Temperature Range Modifier Type",
        "    ,                        !- Dry-Bulb Temperature Range Modifier Day Schedule Name",
        "    Wetbulb,                 !- Humidity Condition Type",
        "    23.0,                    !- Wetbulb or DewPoint at Maximum Dry-Bulb {C}",
        "    ,                        !- Humidity Condition Day Schedule Name",
        "    ,                        !- Humidity Ratio at Maximum Dry-Bulb {kgWater/kgDryAir}",
        "    ,                        !- Enthalpy at Maximum Dry-Bulb {J/kg}",
        "    ,                        !- Daily Wet-Bulb Temperature Range {deltaC}",
        "    99063.,                  !- Barometric Pressure {Pa}",
        "    5.3,                     !- Wind Speed {m/s}",
        "    230,                     !- Wind Direction {deg}",
        "    No,                      !- Rain Indicator",
        "    No,                      !- Snow Indicator",
        "    No,                      !- Daylight Saving Time Indicator",
        "    ASHRAEClearSky,          !- Solar Model Indicator",
        "    ,                        !- Beam Solar Day Schedule Name",
        "    ,                        !- Diffuse Solar Day Schedule Name",
        "    ,                        !- ASHRAE Clear Sky Optical Depth for Beam Irradiance (taub) {dimensionless}",
        "    ,                        !- ASHRAE Clear Sky Optical Depth for Diffuse Irradiance (taud) {dimensionless}",
        "    1.0;                     !- Sky Clearness",

        "  Site:GroundTemperature:BuildingSurface,20.03,20.03,20.13,20.30,20.43,20.52,20.62,20.77,20.78,20.55,20.44,20.20;",

        "  Material,",
        "    A1 - 1 IN STUCCO,        !- Name",
        "    Smooth,                  !- Roughness",
        "    2.5389841E-02,           !- Thickness {m}",
        "    0.6918309,               !- Conductivity {W/m-K}",
        "    1858.142,                !- Density {kg/m3}",
        "    836.8000,                !- Specific Heat {J/kg-K}",
        "    0.9000000,               !- Thermal Absorptance",
        "    0.9200000,               !- Solar Absorptance",
        "    0.9200000;               !- Visible Absorptance",

        "  Material,",
        "    C4 - 4 IN COMMON BRICK,  !- Name",
        "    Rough,                   !- Roughness",
        "    0.1014984,               !- Thickness {m}",
        "    0.7264224,               !- Conductivity {W/m-K}",
        "    1922.216,                !- Density {kg/m3}",
        "    836.8000,                !- Specific Heat {J/kg-K}",
        "    0.9000000,               !- Thermal Absorptance",
        "    0.7600000,               !- Solar Absorptance",
        "    0.7600000;               !- Visible Absorptance",

        "  Material,",
        "    E1 - 3 / 4 IN PLASTER OR GYP BOARD,  !- Name",
        "    Smooth,                  !- Roughness",
        "    1.9050000E-02,           !- Thickness {m}",
        "    0.7264224,               !- Conductivity {W/m-K}",
        "    1601.846,                !- Density {kg/m3}",
        "    836.8000,                !- Specific Heat {J/kg-K}",
        "    0.9000000,               !- Thermal Absorptance",
        "    0.9200000,               !- Solar Absorptance",
        "    0.9200000;               !- Visible Absorptance",

        "  Material,",
        "    C6 - 8 IN CLAY TILE,     !- Name",
        "    Smooth,                  !- Roughness",
        "    0.2033016,               !- Thickness {m}",
        "    0.5707605,               !- Conductivity {W/m-K}",
        "    1121.292,                !- Density {kg/m3}",
        "    836.8000,                !- Specific Heat {J/kg-K}",
        "    0.9000000,               !- Thermal Absorptance",
        "    0.8200000,               !- Solar Absorptance",
        "    0.8200000;               !- Visible Absorptance",

        "  Material,",
        "    C10 - 8 IN HW CONCRETE,  !- Name",
        "    MediumRough,             !- Roughness",
        "    0.2033016,               !- Thickness {m}",
        "    1.729577,                !- Conductivity {W/m-K}",
        "    2242.585,                !- Density {kg/m3}",
        "    836.8000,                !- Specific Heat {J/kg-K}",
        "    0.9000000,               !- Thermal Absorptance",
        "    0.6500000,               !- Solar Absorptance",
        "    0.6500000;               !- Visible Absorptance",

        "  Material,",
        "    E2 - 1 / 2 IN SLAG OR STONE,  !- Name",
        "    Rough,                   !- Roughness",
        "    1.2710161E-02,           !- Thickness {m}",
        "    1.435549,                !- Conductivity {W/m-K}",
        "    881.0155,                !- Density {kg/m3}",
        "    1673.600,                !- Specific Heat {J/kg-K}",
        "    0.9000000,               !- Thermal Absorptance",
        "    0.5500000,               !- Solar Absorptance",
        "    0.5500000;               !- Visible Absorptance",

        "  Material,",
        "    E3 - 3 / 8 IN FELT AND MEMBRANE,  !- Name",
        "    Rough,                   !- Roughness",
        "    9.5402403E-03,           !- Thickness {m}",
        "    0.1902535,               !- Conductivity {W/m-K}",
        "    1121.292,                !- Density {kg/m3}",
        "    1673.600,                !- Specific Heat {J/kg-K}",
        "    0.9000000,               !- Thermal Absorptance",
        "    0.7500000,               !- Solar Absorptance",
        "    0.7500000;               !- Visible Absorptance",

        "  Material,",
        "    B5 - 1 IN DENSE INSULATION,  !- Name",
        "    VeryRough,               !- Roughness",
        "    2.5389841E-02,           !- Thickness {m}",
        "    4.3239430E-02,           !- Conductivity {W/m-K}",
        "    91.30524,                !- Density {kg/m3}",
        "    836.8000,                !- Specific Heat {J/kg-K}",
        "    0.9000000,               !- Thermal Absorptance",
        "    0.5000000,               !- Solar Absorptance",
        "    0.5000000;               !- Visible Absorptance",

        "  Material,",
        "    C12 - 2 IN HW CONCRETE,  !- Name",
        "    MediumRough,             !- Roughness",
        "    5.0901599E-02,           !- Thickness {m}",
        "    1.729577,                !- Conductivity {W/m-K}",
        "    2242.585,                !- Density {kg/m3}",
        "    836.8000,                !- Specific Heat {J/kg-K}",
        "    0.9000000,               !- Thermal Absorptance",
        "    0.6500000,               !- Solar Absorptance",
        "    0.6500000;               !- Visible Absorptance",

        "  Material,",
        "    1.375in-Solid-Core,      !- Name",
        "    Smooth,                  !- Roughness",
        "    3.4925E-02,              !- Thickness {m}",
        "    0.1525000,               !- Conductivity {W/m-K}",
        "    614.5000,                !- Density {kg/m3}",
        "    1630.0000,               !- Specific Heat {J/kg-K}",
        "    0.9000000,               !- Thermal Absorptance",
        "    0.9200000,               !- Solar Absorptance",
        "    0.9200000;               !- Visible Absorptance",

        "  WindowMaterial:Glazing,",
        "    SPECTRAL GLASS INNER PANE,  !- Name",
        "    Spectral,                !- Optical Data Type",
        "    TestSpectralDataSet,     !- Window Glass Spectral Data Set Name",
        "    0.0099,                  !- Thickness {m}",
        "    0.0,                     !- Solar Transmittance at Normal Incidence",
        "    0.0,                     !- Front Side Solar Reflectance at Normal Incidence",
        "    0.0,                     !- Back Side Solar Reflectance at Normal Incidence",
        "    0.0,                     !- Visible Transmittance at Normal Incidence",
        "    0.0,                     !- Front Side Visible Reflectance at Normal Incidence",
        "    0.0,                     !- Back Side Visible Reflectance at Normal Incidence",
        "    0.0,                     !- Infrared Transmittance at Normal Incidence",
        "    0.84,                    !- Front Side Infrared Hemispherical Emissivity",
        "    0.84,                    !- Back Side Infrared Hemispherical Emissivity",
        "    0.798;                   !- Conductivity {W/m-K}",

        "  WindowMaterial:Glazing,",
        "    ELECTRO GLASS DARK STATE,!- Name",
        "    SpectralAverage,         !- Optical Data Type",
        "    ,                        !- Window Glass Spectral Data Set Name",
        "    0.006,                   !- Thickness {m}",
        "    0.111,                   !- Solar Transmittance at Normal Incidence",
        "    0.179,                   !- Front Side Solar Reflectance at Normal Incidence",
        "    0.179,                   !- Back Side Solar Reflectance at Normal Incidence",
        "    0.128,                   !- Visible Transmittance at Normal Incidence",
        "    0.081,                   !- Front Side Visible Reflectance at Normal Incidence",
        "    0.081,                   !- Back Side Visible Reflectance at Normal Incidence",
        "    0.0,                     !- Infrared Transmittance at Normal Incidence",
        "    0.84,                    !- Front Side Infrared Hemispherical Emissivity",
        "    0.84,                    !- Back Side Infrared Hemispherical Emissivity",
        "    0.9;                     !- Conductivity {W/m-K}",

        "  WindowMaterial:Glazing,",
        "    ELECTRO GLASS LIGHT STATE,  !- Name",
        "    SpectralAndAngle,         !- Optical Data Type",
        "    ,                        !- Window Glass Spectral Data Set Name",
        "    0.0099,                  !- Thickness {m}",
        "    0.0,                     !- Solar Transmittance at Normal Incidence",
        "    0.0,                     !- Front Side Solar Reflectance at Normal Incidence",
        "    0.0,                     !- Back Side Solar Reflectance at Normal Incidence",
        "    0.0,                     !- Visible Transmittance at Normal Incidence",
        "    0.0,                     !- Front Side Visible Reflectance at Normal Incidence",
        "    0.0,                     !- Back Side Visible Reflectance at Normal Incidence",
        "    0.0,                     !- Infrared Transmittance at Normal Incidence",
        "    0.84,                    !- Front Side Infrared Hemispherical Emissivity",
        "    0.84,                    !- Back Side Infrared Hemispherical Emissivity",
        "    0.798,                   !- Conductivity {W/m-K}",
        "    ,      !- Dirt Correction Factor for Solar and Visible Transmittance",
        "    ,      !- Solar Diffusing",
        "    ,      !- Young's modulus",
        "    ,      !- Poisson's ratio",
        "    TransmittanceData,       !- Window Glass Spectral and Incident Angle Transmittance Data Set Table Name",
        "    FrontReflectanceData,    !- Window Glass Spectral and Incident Angle Front Reflectance Data Set Table Name",
        "    BackRefelectanceData;    !- Window Glass Spectral and Incident Angle Back Reflectance Data Set Table Name",

        "Table:IndependentVariable,",
        "  Incidence Angles,          !- Name",
        "  Linear,                    !- Interpolation Method",
        "  Constant,                  !- Extrapolation Method",
        "  0,                         !- Minimum Value",
        "  90,                        !- Maximum Value",
        "  ,                          !- Normalization Reference Value",
        "  ,                          !- Unit Type",
        "  ,                          !- External File Name",
        "  ,                          !- External File Column Number",
        "  ,                          !- External File Starting Row Number",
        "  0,                         !- Value 1",
        "  90;",

        "Table:IndependentVariable,",
        "  Wavelengths,               !- Name",
        "  Linear,                    !- Interpolation Method",
        "  Constant,                  !- Extrapolation Method",
        "  0.30,                      !- Minimum Value",
        "  2.50,                      !- Maximum Value",
        "  ,                          !- Normalization Reference Value",
        "  ,                          !- Unit Type",
        "  ,                          !- External File Name",
        "  ,                          !- External File Column Number",
        "  ,                          !- External File Starting Row Number",
        "  0.300,                     !- Value 1",
        "  0.310,",
        "  0.320,",
        "  0.330,",
        "  0.340,",
        "  0.350,",
        "  0.360,",
        "  0.370,",
        "  0.380,",
        "  0.390,",
        "  0.400,",
        "  0.410,",
        "  0.420,",
        "  0.430,",
        "  0.440,",
        "  0.450,",
        "  0.460,",
        "  0.470,",
        "  0.480,",
        "  0.490,",
        "  0.500,",
        "  0.510,",
        "  0.520,",
        "  0.530,",
        "  0.540,",
        "  0.550,",
        "  0.560,",
        "  0.570,",
        "  0.580,",
        "  0.590,",
        "  0.600,",
        "  0.610,",
        "  0.620,",
        "  0.630,",
        "  0.640,",
        "  0.650,",
        "  0.660,",
        "  0.670,",
        "  0.680,",
        "  0.690,",
        "  0.700,",
        "  0.710,",
        "  0.720,",
        "  0.730,",
        "  0.740,",
        "  0.750,",
        "  0.760,",
        "  0.770,",
        "  0.780,",
        "  0.790,",
        "  0.800,",
        "  0.810,",
        "  0.820,",
        "  0.830,",
        "  0.840,",
        "  0.850,",
        "  0.860,",
        "  0.870,",
        "  0.880,",
        "  0.890,",
        "  0.900,",
        "  0.950,",
        "  1.000,",
        "  1.050,",
        "  1.100,",
        "  1.150,",
        "  1.200,",
        "  1.250,",
        "  1.300,",
        "  1.350,",
        "  1.400,",
        "  1.450,",
        "  1.500,",
        "  1.550,",
        "  1.600,",
        "  1.650,",
        "  1.700,",
        "  1.750,",
        "  1.800,",
        "  1.850,",
        "  1.900,",
        "  1.950,",
        "  2.000,",
        "  2.050,",
        "  2.100,",
        "  2.150,",
        "  2.200,",
        "  2.250,",
        "  2.300,",
        "  2.350,",
        "  2.400,",
        "  2.450,",
        "  2.500;",

        "Table:IndependentVariableList,",
        "  Spectral and Incident Angle Data Set,  !- Name",
        "  Incidence Angles,     !- Independent Variable 1 Name",
        "  Wavelengths;          !- Independent Variable 2 Name",

        "Table:Lookup,",
        "  TransmittanceData,         !- Name",
        "  Spectral and Incident Angle Data Set,  !- Independent Variable List Name",
        "  ,                          !- Normalization Method",
        "  ,                          !- Normalization Divisor",
        "  0.0,                       !- Minimum Output",
        "  1.0,                       !- Maximum Output",
        "  Dimensionless,             !- Output Unit Type",
        "  ,                          !- External File Name",
        "  ,                          !- External File Column Number",
        "  ,                          !- External File Starting Row Number",
        "  0.00100,                   !- Output Value 1",
        "  0.00100,",
        "  0.00100,",
        "  0.00100,",
        "  0.00100,",
        "  0.00100,",
        "  0.00900,",
        "  0.12000,",
        "  0.49200,",
        "  0.78200,",
        "  0.85600,",
        "  0.85800,",
        "  0.85800,",
        "  0.86000,",
        "  0.86100,",
        "  0.87100,",
        "  0.88000,",
        "  0.88300,",
        "  0.88700,",
        "  0.89000,",
        "  0.89000,",
        "  0.89100,",
        "  0.88700,",
        "  0.89000,",
        "  0.88300,",
        "  0.88800,",
        "  0.88200,",
        "  0.88100,",
        "  0.86500,",
        "  0.85800,",
        "  0.86500,",
        "  0.85600,",
        "  0.84500,",
        "  0.83700,",
        "  0.82700,",
        "  0.82000,",
        "  0.80700,",
        "  0.79800,",
        "  0.79100,",
        "  0.78100,",
        "  0.76800,",
        "  0.76100,",
        "  0.74400,",
        "  0.71300,",
        "  0.70300,",
        "  0.69400,",
        "  0.68500,",
        "  0.67500,",
        "  0.66700,",
        "  0.65500,",
        "  0.64600,",
        "  0.63800,",
        "  0.62900,",
        "  0.62300,",
        "  0.61400,",
        "  0.60800,",
        "  0.60100,",
        "  0.59700,",
        "  0.59200,",
        "  0.58700,",
        "  0.58200,",
        "  0.56800,",
        "  0.56200,",
        "  0.55600,",
        "  0.56300,",
        "  0.55600,",
        "  0.54700,",
        "  0.57700,",
        "  0.59800,",
        "  0.60800,",
        "  0.60300,",
        "  0.61400,",
        "  0.64800,",
        "  0.68000,",
        "  0.69900,",
        "  0.70600,",
        "  0.57000,",
        "  0.58500,",
        "  0.63700,",
        "  0.65500,",
        "  0.63700,",
        "  0.63400,",
        "  0.63400,",
        "  0.58600,",
        "  0.58800,",
        "  0.59700,",
        "  0.57600,",
        "  0.40400,",
        "  0.17900,",
        "  0.21900,",
        "  0.24000,",
        "  0.20000,",
        "  0.21400,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000,",
        "  0.00000;",

        "Table:Lookup,",
        "  FrontReflectanceData,      !- Name",
        "  Spectral and Incident Angle Data Set,  !- Independent Variable List Name",
        "  ,                          !- Normalization Method",
        "  ,                          !- Normalization Divisor",
        "  0.0,                       !- Minimum Output",
        "  1.0,                       !- Maximum Output",
        "  Dimensionless,             !- Output Unit Type",
        "  ,                          !- External File Name",
        "  ,                          !- External File Column Number",
        "  ,                          !- External File Starting Row Number",
        "  0.04500,                   !- Output Value 1",
        "  0.04400,",
        "  0.04400,",
        "  0.04200,",
        "  0.04100,",
        "  0.04000,",
        "  0.04000,",
        "  0.04000,",
        "  0.05100,",
        "  0.07000,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07600,",
        "  0.07500,",
        "  0.07600,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07400,",
        "  0.07400,",
        "  0.07400,",
        "  0.07400,",
        "  0.07100,",
        "  0.07000,",
        "  0.07000,",
        "  0.07000,",
        "  0.07000,",
        "  0.07000,",
        "  0.06900,",
        "  0.06700,",
        "  0.06700,",
        "  0.06500,",
        "  0.06500,",
        "  0.06500,",
        "  0.06400,",
        "  0.06400,",
        "  0.06200,",
        "  0.06400,",
        "  0.06200,",
        "  0.06100,",
        "  0.06100,",
        "  0.06000,",
        "  0.06000,",
        "  0.06000,",
        "  0.05900,",
        "  0.05900,",
        "  0.05700,",
        "  0.05700,",
        "  0.05600,",
        "  0.05600,",
        "  0.05500,",
        "  0.05400,",
        "  0.05400,",
        "  0.05400,",
        "  0.05500,",
        "  0.05100,",
        "  0.05100,",
        "  0.05000,",
        "  0.05100,",
        "  0.05000,",
        "  0.05000,",
        "  0.05100,",
        "  0.05400,",
        "  0.05500,",
        "  0.05200,",
        "  0.05500,",
        "  0.05700,",
        "  0.05900,",
        "  0.06000,",
        "  0.06000,",
        "  0.05100,",
        "  0.05100,",
        "  0.05500,",
        "  0.05700,",
        "  0.05700,",
        "  0.05700,",
        "  0.05700,",
        "  0.05200,",
        "  0.05400,",
        "  0.05400,",
        "  0.05100,",
        "  0.04500,",
        "  0.03700,",
        "  0.03700,",
        "  0.03900,",
        "  0.04000,",
        "  0.03900,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000;",

        "Table:Lookup,",
        "  BackRefelectanceData,      !- Name",
        "  Spectral and Incident Angle Data Set,  !- Independent Variable List Name",
        "  ,                          !- Normalization Method",
        "  ,                          !- Normalization Divisor",
        "  0.0,                       !- Minimum Output",
        "  1.0,                       !- Maximum Output",
        "  Dimensionless,             !- Output Unit Type",
        "  ,                          !- External File Name",
        "  ,                          !- External File Column Number",
        "  ,                          !- External File Starting Row Number",
        "  0.04500,                   !- Output Value 1",
        "  0.04400,",
        "  0.04400,",
        "  0.04200,",
        "  0.04100,",
        "  0.04000,",
        "  0.04000,",
        "  0.04000,",
        "  0.05100,",
        "  0.07000,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07600,",
        "  0.07500,",
        "  0.07600,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07500,",
        "  0.07400,",
        "  0.07400,",
        "  0.07400,",
        "  0.07400,",
        "  0.07100,",
        "  0.07000,",
        "  0.07000,",
        "  0.07000,",
        "  0.07000,",
        "  0.07000,",
        "  0.06900,",
        "  0.06700,",
        "  0.06700,",
        "  0.06500,",
        "  0.06500,",
        "  0.06500,",
        "  0.06400,",
        "  0.06400,",
        "  0.06200,",
        "  0.06400,",
        "  0.06200,",
        "  0.06100,",
        "  0.06100,",
        "  0.06000,",
        "  0.06000,",
        "  0.06000,",
        "  0.05900,",
        "  0.05900,",
        "  0.05700,",
        "  0.05700,",
        "  0.05600,",
        "  0.05600,",
        "  0.05500,",
        "  0.05400,",
        "  0.05400,",
        "  0.05400,",
        "  0.05500,",
        "  0.05100,",
        "  0.05100,",
        "  0.05000,",
        "  0.05100,",
        "  0.05000,",
        "  0.05000,",
        "  0.05100,",
        "  0.05400,",
        "  0.05500,",
        "  0.05200,",
        "  0.05500,",
        "  0.05700,",
        "  0.05900,",
        "  0.06000,",
        "  0.06000,",
        "  0.05100,",
        "  0.05100,",
        "  0.05500,",
        "  0.05700,",
        "  0.05700,",
        "  0.05700,",
        "  0.05700,",
        "  0.05200,",
        "  0.05400,",
        "  0.05400,",
        "  0.05100,",
        "  0.04500,",
        "  0.03700,",
        "  0.03700,",
        "  0.03900,",
        "  0.04000,",
        "  0.03900,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000,",
        "  1.00000;",

        "  WindowMaterial:Gas,",
        "    WinAirGap,               !- Name",
        "    AIR,                     !- Gas Type",
        "    0.013;                   !- Thickness {m}",

        "  MaterialProperty:GlazingSpectralData,",
        "    TestSpectralDataSet,     !- Name",
        "    0.300,0.000,0.045,0.045,",
        "    0.310,0.000,0.044,0.044,",
        "    0.320,0.000,0.044,0.044,",
        "    0.330,0.000,0.042,0.042,",
        "    0.340,0.000,0.041,0.041,",
        "    0.350,0.000,0.040,0.040,",
        "    0.360,0.009,0.040,0.040,",
        "    0.370,0.120,0.040,0.040,",
        "    0.380,0.492,0.051,0.051,",
        "    0.390,0.782,0.070,0.070,",
        "    0.400,0.856,0.075,0.075,",
        "    0.410,0.858,0.075,0.075,",
        "    0.420,0.858,0.075,0.075,",
        "    0.430,0.860,0.075,0.075,",
        "    0.440,0.861,0.075,0.075,",
        "    0.450,0.871,0.075,0.075,",
        "    0.460,0.880,0.076,0.076,",
        "    0.470,0.883,0.075,0.075,",
        "    0.480,0.887,0.076,0.076,",
        "    0.490,0.890,0.075,0.075,",
        "    0.500,0.890,0.075,0.075,",
        "    0.510,0.891,0.075,0.075,",
        "    0.520,0.887,0.075,0.075,",
        "    0.530,0.890,0.075,0.075,",
        "    0.540,0.883,0.074,0.074,",
        "    0.550,0.888,0.074,0.074,",
        "    0.560,0.882,0.074,0.074,",
        "    0.570,0.881,0.074,0.074,",
        "    0.580,0.865,0.071,0.071,",
        "    0.590,0.858,0.070,0.070,",
        "    0.600,0.865,0.070,0.070,",
        "    0.610,0.856,0.070,0.070,",
        "    0.620,0.845,0.070,0.070,",
        "    0.630,0.837,0.070,0.070,",
        "    0.640,0.827,0.069,0.069,",
        "    0.650,0.820,0.067,0.067,",
        "    0.660,0.807,0.067,0.067,",
        "    0.670,0.798,0.065,0.065,",
        "    0.680,0.791,0.065,0.065,",
        "    0.690,0.781,0.065,0.065,",
        "    0.700,0.768,0.064,0.064,",
        "    0.710,0.761,0.064,0.064,",
        "    0.720,0.744,0.062,0.062,",
        "    0.730,0.713,0.064,0.064,",
        "    0.740,0.703,0.062,0.062,",
        "    0.750,0.694,0.061,0.061,",
        "    0.760,0.685,0.061,0.061,",
        "    0.770,0.675,0.060,0.060,",
        "    0.780,0.667,0.060,0.060,",
        "    0.790,0.655,0.060,0.060,",
        "    0.800,0.646,0.059,0.059,",
        "    0.810,0.638,0.059,0.059,",
        "    0.820,0.629,0.057,0.057,",
        "    0.830,0.623,0.057,0.057,",
        "    0.840,0.614,0.056,0.056,",
        "    0.850,0.608,0.056,0.056,",
        "    0.860,0.601,0.055,0.055,",
        "    0.870,0.597,0.054,0.054,",
        "    0.880,0.592,0.054,0.054,",
        "    0.890,0.587,0.054,0.054,",
        "    0.900,0.582,0.055,0.055,",
        "    0.950,0.568,0.051,0.051,",
        "    1.000,0.562,0.051,0.051,",
        "    1.050,0.556,0.050,0.050,",
        "    1.100,0.563,0.051,0.051,",
        "    1.150,0.556,0.050,0.050,",
        "    1.200,0.547,0.050,0.050,",
        "    1.250,0.577,0.051,0.051,",
        "    1.300,0.598,0.054,0.054,",
        "    1.350,0.608,0.055,0.055,",
        "    1.400,0.603,0.052,0.052,",
        "    1.450,0.614,0.055,0.055,",
        "    1.500,0.648,0.057,0.057,",
        "    1.550,0.680,0.059,0.059,",
        "    1.600,0.699,0.060,0.060,",
        "    1.650,0.706,0.060,0.060,",
        "    1.700,0.570,0.051,0.051,",
        "    1.750,0.585,0.051,0.051,",
        "    1.800,0.637,0.055,0.055,",
        "    1.850,0.655,0.057,0.057,",
        "    1.900,0.637,0.057,0.057,",
        "    1.950,0.634,0.057,0.057,",
        "    2.000,0.634,0.057,0.057,",
        "    2.050,0.586,0.052,0.052,",
        "    2.100,0.588,0.054,0.054,",
        "    2.150,0.597,0.054,0.054,",
        "    2.200,0.576,0.051,0.051,",
        "    2.250,0.404,0.045,0.045,",
        "    2.300,0.179,0.037,0.037,",
        "    2.350,0.219,0.037,0.037,",
        "    2.400,0.240,0.039,0.039,",
        "    2.450,0.200,0.040,0.040,",
        "    2.500,0.214,0.039,0.039;",
        "  Construction,",
        "    EXTWALL80,               !- Name",
        "    A1 - 1 IN STUCCO,        !- Outside Layer",
        "    C4 - 4 IN COMMON BRICK,  !- Layer 2",
        "    E1 - 3 / 4 IN PLASTER OR GYP BOARD;  !- Layer 3",

        "  Construction,",
        "    PARTITION06,             !- Name",
        "    E1 - 3 / 4 IN PLASTER OR GYP BOARD,  !- Outside Layer",
        "    C6 - 8 IN CLAY TILE,     !- Layer 2",
        "    E1 - 3 / 4 IN PLASTER OR GYP BOARD;  !- Layer 3",

        "  Construction,",
        "    FLOOR SLAB 8 IN,         !- Name",
        "    C10 - 8 IN HW CONCRETE;  !- Outside Layer",

        "  Construction,",
        "    ROOF34,                  !- Name",
        "    E2 - 1 / 2 IN SLAG OR STONE,  !- Outside Layer",
        "    E3 - 3 / 8 IN FELT AND MEMBRANE,  !- Layer 2",
        "    C12 - 2 IN HW CONCRETE;  !- Layer 3",

        "  Construction,",
        "    CEILING:ZONE,            !- Name",
        "    B5 - 1 IN DENSE INSULATION,  !- Outside Layer",
        "    E1 - 3 / 4 IN PLASTER OR GYP BOARD;  !- Layer 2",

        "  Construction,",
        "    CEILING:ATTIC,           !- Name",
        "    E1 - 3 / 4 IN PLASTER OR GYP BOARD,  !- Outside Layer",
        "    B5 - 1 IN DENSE INSULATION;  !- Layer 2",

        "  Construction,",
        "    ELECTRO-CON-LIGHT,       !- Name",
        "    ELECTRO GLASS LIGHT STATE,  !- Outside Layer",
        "    WinAirGap,               !- Layer 2",
        "    SPECTRAL GLASS INNER PANE;  !- Layer 3",

        "  Construction,",
        "    ELECTRO-CON-DARK,        !- Name",
        "    ELECTRO GLASS LIGHT STATE,  !- Outside Layer",
        "    WinAirGap,               !- Layer 2",
        "    SPECTRAL GLASS INNER PANE;  !- Layer 3",

        "  Construction,",
        "    DOOR-CON,                !- Name",
        "    1.375in-Solid-Core;      !- Outside Layer",

        "  Zone,",
        "    West Zone,               !- Name",
        "    0,                       !- Direction of Relative North {deg}",
        "    0,                       !- X Origin {m}",
        "    0,                       !- Y Origin {m}",
        "    0,                       !- Z Origin {m}",
        "    1,                       !- Type",
        "    1,                       !- Multiplier",
        "    autocalculate,           !- Ceiling Height {m}",
        "    autocalculate;           !- Volume {m3}",

        "  Zone,",
        "    EAST ZONE,               !- Name",
        "    0,                       !- Direction of Relative North {deg}",
        "    0,                       !- X Origin {m}",
        "    0,                       !- Y Origin {m}",
        "    0,                       !- Z Origin {m}",
        "    1,                       !- Type",
        "    1,                       !- Multiplier",
        "    autocalculate,           !- Ceiling Height {m}",
        "    autocalculate;           !- Volume {m3}",

        "  Zone,",
        "    NORTH ZONE,              !- Name",
        "    0,                       !- Direction of Relative North {deg}",
        "    0,                       !- X Origin {m}",
        "    0,                       !- Y Origin {m}",
        "    0,                       !- Z Origin {m}",
        "    1,                       !- Type",
        "    1,                       !- Multiplier",
        "    autocalculate,           !- Ceiling Height {m}",
        "    autocalculate;           !- Volume {m3}",

        "  Zone,",
        "    ATTIC ZONE,              !- Name",
        "    0,                       !- Direction of Relative North {deg}",
        "    0,                       !- X Origin {m}",
        "    0,                       !- Y Origin {m}",
        "    0,                       !- Z Origin {m}",
        "    1,                       !- Type",
        "    1,                       !- Multiplier",
        "    autocalculate,           !- Ceiling Height {m}",
        "    autocalculate;           !- Volume {m3}",

        "  GlobalGeometryRules,",
        "    UpperLeftCorner,         !- Starting Vertex Position",
        "    CounterClockWise,        !- Vertex Entry Direction",
        "    World;                   !- Coordinate System",

        "  BuildingSurface:Detailed,",
        "    Zn001:Wall001,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    West Zone,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,0,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,0,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    6.096000,0,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    6.096000,0,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn001:Wall002,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    West Zone,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,6.096000,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,6.096000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    0,0,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    0,0,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn001:Wall003,           !- Name",
        "    Wall,                    !- Surface Type",
        "    PARTITION06,             !- Construction Name",
        "    West Zone,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn003:Wall004,           !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    6.096000,6.096000,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    6.096000,6.096000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    0,6.096000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    0,6.096000,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn001:Wall004,           !- Name",
        "    Wall,                    !- Surface Type",
        "    PARTITION06,             !- Construction Name",
        "    West Zone,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn002:Wall004,           !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    6.096000,0,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    6.096000,0,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    6.096000,6.096000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    6.096000,6.096000,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn001:Flr001,            !- Name",
        "    Floor,                   !- Surface Type",
        "    FLOOR SLAB 8 IN,         !- Construction Name",
        "    West Zone,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn001:Flr001,            !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    1.000000,                !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,0,0,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,6.096000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    6.096000,6.096000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    6.096000,0,0;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn001:Ceil001,           !- Name",
        "    CEILING,                 !- Surface Type",
        "    CEILING:ZONE,            !- Construction Name",
        "    West Zone,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn004:Flr001,            !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    0,                       !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,6.096000,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,0,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    6.096000,0,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    6.096000,6.096000,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn002:Wall001,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    EAST ZONE,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    12.19200,6.096000,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    12.19200,6.096000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    9.144000,6.096000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    9.144000,6.096000,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn002:Wall002,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    EAST ZONE,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    6.096000,0,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    6.096000,0,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    12.19200,0,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    12.19200,0,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn002:Wall003,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    EAST ZONE,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    12.19200,0,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    12.19200,0,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    12.19200,6.096000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    12.19200,6.096000,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn002:Wall004,           !- Name",
        "    Wall,                    !- Surface Type",
        "    PARTITION06,             !- Construction Name",
        "    EAST ZONE,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn001:Wall004,           !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    6.096000,6.096000,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    6.096000,6.096000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    6.096000,0,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    6.096000,0,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn002:Wall005,           !- Name",
        "    Wall,                    !- Surface Type",
        "    PARTITION06,             !- Construction Name",
        "    EAST ZONE,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn003:Wall005,           !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    9.144000,6.096000,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    9.144000,6.096000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    6.096000,6.096000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    6.096000,6.096000,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn002:Flr001,            !- Name",
        "    Floor,                   !- Surface Type",
        "    FLOOR SLAB 8 IN,         !- Construction Name",
        "    EAST ZONE,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn002:Flr001,            !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    1.000000,                !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    6.096000,0,0,  !- X,Y,Z ==> Vertex 1 {m}",
        "    6.096000,6.096000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    12.19200,6.096000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    12.19200,0,0;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn002:Ceil001,           !- Name",
        "    CEILING,                 !- Surface Type",
        "    CEILING:ZONE,            !- Construction Name",
        "    EAST ZONE,               !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn004:Flr002,            !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    0,                       !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    6.096000,6.096000,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    6.096000,0,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    12.19200,0,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    12.19200,6.096000,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn003:Wall001,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    NORTH ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,12.19200,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,12.19200,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    0,6.096000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    0,6.096000,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn003:Wall002,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    NORTH ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    9.144000,12.19200,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    9.144000,12.19200,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    0,12.19200,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    0,12.19200,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn003:Wall003,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    NORTH ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    9.144000,6.096000,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    9.144000,6.096000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    9.144000,12.19200,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    9.144000,12.19200,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn003:Wall004,           !- Name",
        "    Wall,                    !- Surface Type",
        "    PARTITION06,             !- Construction Name",
        "    NORTH ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn001:Wall003,           !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,6.096000,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,6.096000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    6.096000,6.096000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    6.096000,6.096000,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn003:Wall005,           !- Name",
        "    Wall,                    !- Surface Type",
        "    PARTITION06,             !- Construction Name",
        "    NORTH ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn002:Wall005,           !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    6.096000,6.096000,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    6.096000,6.096000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    9.144000,6.096000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    9.144000,6.096000,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn003:Flr001,            !- Name",
        "    Floor,                   !- Surface Type",
        "    FLOOR SLAB 8 IN,         !- Construction Name",
        "    NORTH ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn003:Flr001,            !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    1.000000,                !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,6.096000,0,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,12.19200,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    9.144000,12.19200,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    9.144000,6.096000,0;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn003:Ceil001,           !- Name",
        "    CEILING,                 !- Surface Type",
        "    CEILING:ZONE,            !- Construction Name",
        "    NORTH ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn004:Flr003,            !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    0,                       !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,12.19200,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,6.096000,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    9.144000,6.096000,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    9.144000,12.19200,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Wall001,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,0,3.962400,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,0,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    6.096000,0,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    6.096000,0,3.962400;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Wall002,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    6.096000,0,3.962400,  !- X,Y,Z ==> Vertex 1 {m}",
        "    6.096000,0,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    12.19200,0,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    12.19200,0,3.962400;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Wall003,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    12.19200,0,3.962400,  !- X,Y,Z ==> Vertex 1 {m}",
        "    12.19200,0,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    12.19200,6.096000,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    12.19200,6.096000,3.962400;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Wall004,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    12.19200,6.096000,3.962400,  !- X,Y,Z ==> Vertex 1 {m}",
        "    12.19200,6.096000,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    9.144000,6.096000,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    9.144000,6.096000,3.962400;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Wall005,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    9.144000,6.096000,3.962400,  !- X,Y,Z ==> Vertex 1 {m}",
        "    9.144000,6.096000,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    9.144000,12.19200,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    9.144000,12.19200,3.962400;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Wall006,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    9.144000,12.19200,3.962400,  !- X,Y,Z ==> Vertex 1 {m}",
        "    9.144000,12.19200,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    0,12.19200,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    0,12.19200,3.962400;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Wall007,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,12.19200,3.962400,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,12.19200,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    0,6.096000,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    0,6.096000,3.962400;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Wall008,           !- Name",
        "    Wall,                    !- Surface Type",
        "    EXTWALL80,               !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0.5000000,               !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,6.096000,3.962400,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,6.096000,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    0,0,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    0,0,3.962400;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Roof001,           !- Name",
        "    Roof,                    !- Surface Type",
        "    ROOF34,                  !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0,                       !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,6.096000,3.962400,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,0,3.962400,  !- X,Y,Z ==> Vertex 2 {m}",
        "    6.096000,0,3.962400,  !- X,Y,Z ==> Vertex 3 {m}",
        "    6.096000,6.096000,3.962400;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Roof002,           !- Name",
        "    Roof,                    !- Surface Type",
        "    ROOF34,                  !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0,                       !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    6.096000,6.096000,3.962400,  !- X,Y,Z ==> Vertex 1 {m}",
        "    6.096000,0,3.962400,  !- X,Y,Z ==> Vertex 2 {m}",
        "    12.19200,0,3.962400,  !- X,Y,Z ==> Vertex 3 {m}",
        "    12.19200,6.096000,3.962400;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Roof003,           !- Name",
        "    Roof,                    !- Surface Type",
        "    ROOF34,                  !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Outdoors,                !- Outside Boundary Condition",
        "    ,                        !- Outside Boundary Condition Object",
        "    SunExposed,              !- Sun Exposure",
        "    WindExposed,             !- Wind Exposure",
        "    0,                       !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,12.19200,3.962400,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,6.096000,3.962400,  !- X,Y,Z ==> Vertex 2 {m}",
        "    9.144000,6.096000,3.962400,  !- X,Y,Z ==> Vertex 3 {m}",
        "    9.144000,12.19200,3.962400;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Flr001,            !- Name",
        "    Floor,                   !- Surface Type",
        "    CEILING:ATTIC,           !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn001:Ceil001,           !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    1.000000,                !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,0,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,6.096000,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    6.096000,6.096000,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    6.096000,0,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Flr002,            !- Name",
        "    Floor,                   !- Surface Type",
        "    CEILING:ATTIC,           !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn002:Ceil001,           !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    1.000000,                !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    6.096000,0,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    6.096000,6.096000,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    12.19200,6.096000,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    12.19200,0,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  BuildingSurface:Detailed,",
        "    Zn004:Flr003,            !- Name",
        "    Floor,                   !- Surface Type",
        "    CEILING:ATTIC,           !- Construction Name",
        "    ATTIC ZONE,              !- Zone Name",
        "    ,                        !- Space Name",
        "    Surface,                 !- Outside Boundary Condition",
        "    Zn003:Ceil001,           !- Outside Boundary Condition Object",
        "    NoSun,                   !- Sun Exposure",
        "    NoWind,                  !- Wind Exposure",
        "    1.000000,                !- View Factor to Ground",
        "    4,                       !- Number of Vertices",
        "    0,6.096000,3.048000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0,12.19200,3.048000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    9.144000,12.19200,3.048000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    9.144000,6.096000,3.048000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  FenestrationSurface:Detailed,",
        "    Zn001:Wall001:Win001,    !- Name",
        "    Window,                  !- Surface Type",
        "    ELECTRO-CON-LIGHT,       !- Construction Name",
        "    Zn001:Wall001,           !- Building Surface Name",
        "    ,                        !- Outside Boundary Condition Object",
        "    0.5000000,               !- View Factor to Ground",
        "    TestFrameAndDivider,     !- Frame and Divider Name",
        "    1.0,                     !- Multiplier",
        "    4,                       !- Number of Vertices",
        "    0.548000,0,2.5000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    0.548000,0,0.5000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    5.548000,0,0.5000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    5.548000,0,2.5000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  FenestrationSurface:Detailed,",
        "    Zn001:Wall003:Door001,   !- Name",
        "    DOOR,                    !- Surface Type",
        "    DOOR-CON,                !- Construction Name",
        "    Zn001:Wall003,           !- Building Surface Name",
        "    Zn003:Wall004:Door001,   !- Outside Boundary Condition Object",
        "    0.5000000,               !- View Factor to Ground",
        "    ,                        !- Frame and Divider Name",
        "    1.0,                     !- Multiplier",
        "    4,                       !- Number of Vertices",
        "    3.500,6.096000,2.0,  !- X,Y,Z ==> Vertex 1 {m}",
        "    3.500,6.096000,0.0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    2.500,6.096000,0.0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    2.500,6.096000,2.0;  !- X,Y,Z ==> Vertex 4 {m}",

        "  FenestrationSurface:Detailed,",
        "    Zn003:Wall002:Win001,    !- Name",
        "    Window,                  !- Surface Type",
        "    ELECTRO-CON-LIGHT,       !- Construction Name",
        "    Zn003:Wall002,           !- Building Surface Name",
        "    ,                        !- Outside Boundary Condition Object",
        "    0.5000000,               !- View Factor to Ground",
        "    TestFrameAndDivider,     !- Frame and Divider Name",
        "    1.0,                     !- Multiplier",
        "    4,                       !- Number of Vertices",
        "    5.548000,12.19200,2.5000,  !- X,Y,Z ==> Vertex 1 {m}",
        "    5.548000,12.19200,0.5000,  !- X,Y,Z ==> Vertex 2 {m}",
        "    0.548000,12.19200,0.5000,  !- X,Y,Z ==> Vertex 3 {m}",
        "    0.548000,12.19200,2.5000;  !- X,Y,Z ==> Vertex 4 {m}",

        "  FenestrationSurface:Detailed,",
        "    Zn003:Wall004:Door001,   !- Name",
        "    DOOR,                    !- Surface Type",
        "    DOOR-CON,                !- Construction Name",
        "    Zn003:Wall004,           !- Building Surface Name",
        "    Zn001:Wall003:Door001,   !- Outside Boundary Condition Object",
        "    0.5000000,               !- View Factor to Ground",
        "    ,                        !- Frame and Divider Name",
        "    1.0,                     !- Multiplier",
        "    4,                       !- Number of Vertices",
        "    2.500,6.096000,2.0,  !- X,Y,Z ==> Vertex 1 {m}",
        "    2.500,6.096000,0.0,  !- X,Y,Z ==> Vertex 2 {m}",
        "    3.500,6.096000,0.0,  !- X,Y,Z ==> Vertex 3 {m}",
        "    3.500,6.096000,2.0;  !- X,Y,Z ==> Vertex 4 {m}",

        "  WindowShadingControl,",
        "    WIN-CONTROL-GLARE,       !- Name",
        "    West Zone,               !- Zone Name",
        "    1,                       !- Shading Control Sequence Number ",
        "    SwitchableGlazing,       !- Shading Type",
        "    ELECTRO-CON-DARK,        !- Construction with Shading Name",
        "    OnIfHighGlare,           !- Shading Control Type",
        "    ,                        !- Schedule Name",
        "    0.0,                     !- Setpoint {W/m2, W or deg C}",
        "    No,                      !- Shading Control Is Scheduled",
        "    YES,                     !- Glare Control Is Active",
        "    ,                        !- Shading Device Material Name",
        "    FixedSlatAngle,          !- Type of Slat Angle Control for Blinds",
        "    ,                        !- Slat Angle Schedule Name",
        "    ,                        !- Setpoint 2",
        "    ,                        !- Daylighting Control Object Name",
        "    ,                        !- Multiple Surface Control Type",
        "    Zn001:Wall001:Win001;    !- Fenestration Surface 1 Name",

        "  WindowProperty:FrameAndDivider,",
        "    TestFrameAndDivider,     !- Name",
        "    0.05,                    !- Frame Width {m}",
        "    0.05,                    !- Frame Outside Projection {m}",
        "    0.05,                    !- Frame Inside Projection {m}",
        "    5.0,                     !- Frame Conductance {W/m2-K}",
        "    1.2,                     !- Ratio of Frame-Edge Glass Conductance to Center-Of-Glass Conductance",
        "    0.8,                     !- Frame Solar Absorptance",
        "    0.8,                     !- Frame Visible Absorptance",
        "    0.9,                     !- Frame Thermal Hemispherical Emissivity",
        "    DividedLite,             !- Divider Type",
        "    0.02,                    !- Divider Width {m}",
        "    2,                       !- Number of Horizontal Dividers",
        "    2,                       !- Number of Vertical Dividers",
        "    0.02,                    !- Divider Outside Projection {m}",
        "    0.02,                    !- Divider Inside Projection {m}",
        "    5.0,                     !- Divider Conductance {W/m2-K}",
        "    1.2,                     !- Ratio of Divider-Edge Glass Conductance to Center-Of-Glass Conductance",
        "    0.8,                     !- Divider Solar Absorptance",
        "    0.8,                     !- Divider Visible Absorptance",
        "    0.9;                     !- Divider Thermal Hemispherical Emissivity",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    SimulationManager::GetProjectData(*state);
    bool FoundError = false;

    HeatBalanceManager::GetProjectControlData(*state, FoundError); // read project control data
    EXPECT_FALSE(FoundError);                                      // expect no errors

    HeatBalanceManager::SetPreConstructionInputParameters(*state);
    Curve::GetCurveInput(*state);

    Material::GetWindowGlassSpectralData(*state, FoundError);
    EXPECT_FALSE(FoundError);
    Material::GetMaterialData(*state, FoundError);
    EXPECT_FALSE(FoundError);

    HeatBalanceManager::GetFrameAndDividerData(*state);

    HeatBalanceManager::GetConstructData(*state, FoundError);
    EXPECT_FALSE(FoundError);

    HeatBalanceManager::GetZoneData(*state, FoundError); // Read Zone data from input file
    EXPECT_FALSE(FoundError);

    SurfaceGeometry::GetGeometryParameters(*state, FoundError);
    EXPECT_FALSE(FoundError);

    state->dataSurfaceGeometry->CosZoneRelNorth.allocate(4);
    state->dataSurfaceGeometry->SinZoneRelNorth.allocate(4);

    state->dataSurfaceGeometry->CosZoneRelNorth(1) = std::cos(-state->dataHeatBal->Zone(1).RelNorth * Constant::DegToRad);
    state->dataSurfaceGeometry->CosZoneRelNorth(2) = std::cos(-state->dataHeatBal->Zone(2).RelNorth * Constant::DegToRad);
    state->dataSurfaceGeometry->CosZoneRelNorth(3) = std::cos(-state->dataHeatBal->Zone(3).RelNorth * Constant::DegToRad);
    state->dataSurfaceGeometry->CosZoneRelNorth(4) = std::cos(-state->dataHeatBal->Zone(4).RelNorth * Constant::DegToRad);
    state->dataSurfaceGeometry->SinZoneRelNorth(1) = std::sin(-state->dataHeatBal->Zone(1).RelNorth * Constant::DegToRad);
    state->dataSurfaceGeometry->SinZoneRelNorth(2) = std::sin(-state->dataHeatBal->Zone(2).RelNorth * Constant::DegToRad);
    state->dataSurfaceGeometry->SinZoneRelNorth(3) = std::sin(-state->dataHeatBal->Zone(3).RelNorth * Constant::DegToRad);
    state->dataSurfaceGeometry->SinZoneRelNorth(4) = std::sin(-state->dataHeatBal->Zone(4).RelNorth * Constant::DegToRad);

    state->dataSurfaceGeometry->CosBldgRelNorth = 1.0;
    state->dataSurfaceGeometry->SinBldgRelNorth = 0.0;

    state->dataSurfaceGeometry->CosBldgRotAppGonly = 1.0;
    state->dataSurfaceGeometry->SinBldgRotAppGonly = 0.0;

    SurfaceGeometry::GetSurfaceData(*state, FoundError); // setup zone geometry and get zone data
    EXPECT_FALSE(FoundError);                            // expect no errors

    // allocate surface level adj ratio data member
    state->dataHeatBalSurf->SurfWinCoeffAdjRatio.dimension(34, 1.0);
    Window::InitGlassOpticalCalculations(*state);

    int NumAngles = 10; // Number of incident angles
    // total transmittance
    Array1D<Real64> correctT(
        NumAngles, {0.529017128, 0.472866571, 0.414862350, 0.355230972, 0.294204731, 0.232087506, 0.169331950, 0.10672958, 0.04626078, 0.0});
    // total reflectance
    Array1D<Real64> correctR(
        NumAngles, {0.097222311, 0.194253146, 0.29213968, 0.39110239, 0.491349618, 0.59297952, 0.695822715, 0.79917258, 0.90138662, 1.00000000});
    // Layer 1 absortance
    Array1D<Real64> correctabs1(
        NumAngles, {0.242079608, 0.214464137, 0.187033583, 0.159840540, 0.132932950, 0.10633161, 0.079994699, 0.053758780, 0.027261664, 0.0});
    // Layer 2 absortance
    Array1D<Real64> correctabs2(
        NumAngles, {0.131680954, 0.118416146, 0.105964377, 0.093826087, 0.08151269, 0.068601358, 0.054850634, 0.040339052, 0.025090929, 0.0});

#ifdef GET_OUT
    // These are not state variables anymore, they are locals.  Do we still need to test them?  How?
    for (int i = 1; i <= NumAngles; i++) {
        EXPECT_NEAR(correctT(i), state->dataWindowManager->tsolPhi(i), 0.0001);
        EXPECT_NEAR(correctR(i), state->dataWindowManager->rfsolPhi(i), 0.0001);
        EXPECT_NEAR(correctabs1(i), state->dataWindowManager->solabsPhi(1, i), 0.0001);
        EXPECT_NEAR(correctabs2(i), state->dataWindowManager->solabsPhi(2, i), 0.0001);
        sum = state->dataWindowManager->tsolPhi(i) + state->dataWindowManager->rfsolPhi(i) + state->dataWindowManager->solabsPhi(1, i) +
              state->dataWindowManager->solabsPhi(2, i);
        EXPECT_NEAR(sum, 1.0, 0.0001);
    }
#endif // GET_OUT

    state->dataSurfaceGeometry->CosZoneRelNorth.deallocate();
    state->dataSurfaceGeometry->SinZoneRelNorth.deallocate();
}

TEST_F(EnergyPlusFixture, WindowManager_SrdLWRTest)
{
    // GitHub issue 6037
    bool ErrorsFound(false);

    std::string const idf_objects =
        delimited_string({"Material,",
                          "  Concrete Block,          !- Name",
                          "  MediumRough,             !- Roughness",
                          "  0.1014984,               !- Thickness {m}",
                          "  0.3805070,               !- Conductivity {W/m-K}",
                          "  608.7016,                !- Density {kg/m3}",
                          "  836.8000;                !- Specific Heat {J/kg-K}",
                          "Construction,",
                          "  WallConstruction,        !- Name",
                          "  Concrete Block;          !- Outside Layer",
                          "WindowMaterial:SimpleGlazingSystem,",
                          "  WindowMaterial,          !- Name",
                          "  5.778,                   !- U-Factor {W/m2-K}",
                          "  0.819,                   !- Solar Heat Gain Coefficient",
                          "  0.881;                   !- Visible Transmittance",
                          "Construction,",
                          "  WindowConstruction,      !- Name",
                          "  WindowMaterial;          !- Outside Layer",
                          "WindowProperty:FrameAndDivider,",
                          "  WindowFrame,             !- Name",
                          "  0.05,                    !- Frame Width {m}",
                          "  0.00,                    !- Frame Outside Projection {m}",
                          "  0.00,                    !- Frame Inside Projection {m}",
                          "  5.0,                     !- Frame Conductance {W/m2-K}",
                          "  1.2,                     !- Ratio of Frame-Edge Glass Conductance to Center-Of-Glass Conductance",
                          "  0.8,                     !- Frame Solar Absorptance",
                          "  0.8,                     !- Frame Visible Absorptance",
                          "  0.9,                     !- Frame Thermal Hemispherical Emissivity",
                          "  DividedLite,             !- Divider Type",
                          "  0.02,                    !- Divider Width {m}",
                          "  2,                       !- Number of Horizontal Dividers",
                          "  2,                       !- Number of Vertical Dividers",
                          "  0.00,                    !- Divider Outside Projection {m}",
                          "  0.00,                    !- Divider Inside Projection {m}",
                          "  5.0,                     !- Divider Conductance {W/m2-K}",
                          "  1.2,                     !- Ratio of Divider-Edge Glass Conductance to Center-Of-Glass Conductance",
                          "  0.8,                     !- Divider Solar Absorptance",
                          "  0.8,                     !- Divider Visible Absorptance",
                          "  0.9;                     !- Divider Thermal Hemispherical Emissivity",
                          "FenestrationSurface:Detailed,",
                          "  FenestrationSurface,     !- Name",
                          "  Window,                  !- Surface Type",
                          "  WindowConstruction,      !- Construction Name",
                          "  Wall,                    !- Building Surface Name",
                          "  ,                        !- Outside Boundary Condition Object",
                          "  0.5000000,               !- View Factor to Ground",
                          "  WindowFrame,             !- Frame and Divider Name",
                          "  1.0,                     !- Multiplier",
                          "  4,                       !- Number of Vertices",
                          "  0.200000,0.000000,9.900000,  !- X,Y,Z ==> Vertex 1 {m}",
                          "  0.200000,0.000000,0.1000000,  !- X,Y,Z ==> Vertex 2 {m}",
                          "  9.900000,0.000000,0.1000000,  !- X,Y,Z ==> Vertex 3 {m}",
                          "  9.900000,0.000000,9.900000;  !- X,Y,Z ==> Vertex 4 {m}",
                          "SurfaceProperty:LocalEnvironment,",
                          "  LocEnv:FenestrationSurface,          !- Name",
                          "  FenestrationSurface,                 !- Exterior Surface Name",
                          "  ,                             !- External Shading Fraction Schedule Name",
                          "  SrdSurfs:FenestrationSurface,        !- Surrounding Surfaces Object Name",
                          "  ;                             !- Outdoor Air Node Name",
                          "SurfaceProperty:SurroundingSurfaces,",
                          "  SrdSurfs:FenestrationSurface, !- Name",
                          "  0.3,",
                          "  Sky Temp Sch,",
                          "  0.1,",
                          "  Ground Temp Sch,",
                          "  SurroundingSurface1,",
                          "  0.6,",
                          "  Surrounding Temp Sch 1;",
                          "Schedule:Compact,",
                          "  Surrounding Temp Sch 1,       !- Name",
                          "  Any Number,                   !- Schedule Type Limits Name",
                          "  Through: 12/31,               !- Field 1",
                          "  For: AllDays,                 !- Field 2",
                          "  Until: 24:00, 15.0;           !- Field 3",
                          "BuildingSurface:Detailed,",
                          "  Wall,                    !- Name",
                          "  Wall,                    !- Surface Type",
                          "  WallConstruction,        !- Construction Name",
                          "  Zone,                    !- Zone Name",
                          "    ,                        !- Space Name",
                          "  Outdoors,                !- Outside Boundary Condition",
                          "  ,                        !- Outside Boundary Condition Object",
                          "  SunExposed,              !- Sun Exposure",
                          "  WindExposed,             !- Wind Exposure",
                          "  0.5000000,               !- View Factor to Ground",
                          "  4,                       !- Number of Vertices",
                          "  0.000000,0.000000,10.00000,  !- X,Y,Z ==> Vertex 1 {m}",
                          "  0.000000,0.000000,0,  !- X,Y,Z ==> Vertex 2 {m}",
                          "  10.00000,0.000000,0,  !- X,Y,Z ==> Vertex 3 {m}",
                          "  10.00000,0.000000,10.00000;  !- X,Y,Z ==> Vertex 4 {m}",
                          "BuildingSurface:Detailed,"
                          "  Floor,                   !- Name",
                          "  Floor,                   !- Surface Type",
                          "  WallConstruction,        !- Construction Name",
                          "  Zone,                    !- Zone Name",
                          "    ,                        !- Space Name",
                          "  Outdoors,                !- Outside Boundary Condition",
                          "  ,                        !- Outside Boundary Condition Object",
                          "  NoSun,                   !- Sun Exposure",
                          "  NoWind,                  !- Wind Exposure",
                          "  1.0,                     !- View Factor to Ground",
                          "  4,                       !- Number of Vertices",
                          "  0.000000,0.000000,0,  !- X,Y,Z ==> Vertex 1 {m}",
                          "  0.000000,10.000000,0,  !- X,Y,Z ==> Vertex 2 {m}",
                          "  10.00000,10.000000,0,  !- X,Y,Z ==> Vertex 3 {m}",
                          "  10.00000,0.000000,0;  !- X,Y,Z ==> Vertex 4 {m}",
                          "Zone,"
                          "  Zone,                    !- Name",
                          "  0,                       !- Direction of Relative North {deg}",
                          "  6.000000,                !- X Origin {m}",
                          "  6.000000,                !- Y Origin {m}",
                          "  0,                       !- Z Origin {m}",
                          "  1,                       !- Type",
                          "  1,                       !- Multiplier",
                          "  autocalculate,           !- Ceiling Height {m}",
                          "  autocalculate;           !- Volume {m3}"});

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    state->dataHeatBal->ZoneIntGain.allocate(1);

    createFacilityElectricPowerServiceObject(*state);
    HeatBalanceManager::SetPreConstructionInputParameters(*state);
    HeatBalanceManager::GetProjectControlData(*state, ErrorsFound);
    HeatBalanceManager::GetFrameAndDividerData(*state);
    Material::GetMaterialData(*state, ErrorsFound);
    HeatBalanceManager::GetConstructData(*state, ErrorsFound);
    HeatBalanceManager::GetBuildingData(*state, ErrorsFound);

    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->TimeStepZone = 1;
    state->dataGlobal->TimeStepZoneSec = 3600.0;
    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->BeginSimFlag = true;
    state->dataGlobal->BeginEnvrnFlag = true;
    state->dataEnvrn->OutBaroPress = 100000;

    HeatBalanceManager::AllocateHeatBalArrays(*state);
    SolarShading::AllocateModuleArrays(*state);
    HeatBalanceSurfaceManager::AllocateSurfaceHeatBalArrays(*state);

    EXPECT_TRUE(state->dataGlobal->AnyLocalEnvironmentsInModel);

    state->dataZoneEquip->ZoneEquipConfig.allocate(1);
    state->dataZoneEquip->ZoneEquipConfig(1).ZoneName = "Zone";
    std::vector<int> controlledZoneEquipConfigNums;
    controlledZoneEquipConfigNums.push_back(1);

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

    state->dataLoopNodes->Node.allocate(4);

    int surfNum1 = Util::FindItemInList("WALL", state->dataSurface->Surface);
    int surfNum2 = Util::FindItemInList("FENESTRATIONSURFACE", state->dataSurface->Surface);
    int surfNum3 = Util::FindItemInList("FLOOR", state->dataSurface->Surface);

    state->dataSurface->Surface(surfNum1).HeatTransSurf = true;
    state->dataSurface->Surface(surfNum2).HeatTransSurf = true;
    state->dataSurface->Surface(surfNum3).HeatTransSurf = true;
    state->dataSurface->SurfActiveConstruction(surfNum1) = state->dataSurface->Surface(surfNum1).Construction;
    state->dataSurface->SurfActiveConstruction(surfNum2) = state->dataSurface->Surface(surfNum2).Construction;
    state->dataSurface->SurfActiveConstruction(surfNum3) = state->dataSurface->Surface(surfNum3).Construction;
    state->dataSurface->Surface(surfNum1).Area = 10.0;
    state->dataSurface->Surface(surfNum2).Area = 10.0;
    state->dataSurface->Surface(surfNum3).Area = 10.0;
    state->dataSurface->Surface(surfNum1).SolarEnclIndex = 1;
    state->dataSurface->Surface(surfNum2).SolarEnclIndex = 1;
    state->dataSurface->Surface(surfNum3).SolarEnclIndex = 1;
    state->dataHeatBalSurf->SurfTempInTmp(surfNum1) = 15.0;
    state->dataHeatBalSurf->SurfTempInTmp(surfNum2) = 20.0;
    state->dataHeatBalSurf->SurfTempInTmp(surfNum3) = 25.0;
    state->dataHeatBal->SurfTempEffBulkAir(surfNum1) = 10.0;
    state->dataHeatBal->SurfTempEffBulkAir(surfNum2) = 10.0;
    state->dataHeatBal->SurfTempEffBulkAir(surfNum3) = 10.0;

    state->dataLoopNodes->Node(1).Temp = 20.0;
    state->dataLoopNodes->Node(2).Temp = 20.0;
    state->dataLoopNodes->Node(3).Temp = 20.0;
    state->dataLoopNodes->Node(4).Temp = 20.0;
    state->dataLoopNodes->Node(1).MassFlowRate = 0.1;
    state->dataLoopNodes->Node(2).MassFlowRate = 0.1;
    state->dataLoopNodes->Node(3).MassFlowRate = 0.1;
    state->dataLoopNodes->Node(4).MassFlowRate = 0.1;

    state->dataHeatBalSurf->SurfHConvInt(surfNum1) = 0.5;
    state->dataHeatBalSurf->SurfHConvInt(surfNum2) = 0.5;
    state->dataHeatBalSurf->SurfHConvInt(surfNum3) = 0.5;
    state->dataHeatBal->Zone(1).IsControlled = true;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MAT = 25.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.011;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRat = 0.011;

    // initialize simple glazing adjustment ratio
    state->dataHeatBalSurf->SurfWinCoeffAdjRatio.allocate(3);
    state->dataHeatBalSurf->SurfWinCoeffAdjRatio(surfNum2) = 1.0024;

    state->dataSurface->SurfTAirRef(surfNum1) = DataSurfaces::RefAirTemp::ZoneMeanAirTemp;
    state->dataSurface->SurfTAirRef(surfNum2) = DataSurfaces::RefAirTemp::ZoneSupplyAirTemp;
    state->dataSurface->SurfTAirRef(surfNum3) = DataSurfaces::RefAirTemp::AdjacentAirTemp;

    state->dataHeatBal->SurfQRadSWOutIncident = 0.0;
    state->dataHeatBal->SurfWinQRadSWwinAbs = 0.0;
    state->dataHeatBal->SurfQdotRadIntGainsInPerArea = 0.0;

    state->dataHeatBalSurf->SurfQdotRadHVACInPerArea = 0.0;
    state->dataSurface->SurfWinTransSolar = 0.0;
    state->dataHeatBal->EnclSolQSWRad = 0.0;

    Real64 inSurfTemp;
    Real64 outSurfTemp;
    Sched::GetSchedule(*state, "SURROUNDING TEMP SCH 1")->currentVal = 25.0; // Srd Srfs Temp
    // Calculate temperature based on supply flow rate

    HeatBalanceSurfaceManager::InitSurfacePropertyViewFactors(*state);

    HeatBalanceSurfaceManager::GetSurroundingSurfacesTemperatureAverage(*state);

    Window::CalcWindowHeatBalance(*state, surfNum2, state->dataHeatBalSurf->SurfHConvInt(surfNum2), inSurfTemp, outSurfTemp);

    state->dataHeatBalSurf->SurfTempOut(surfNum2) = outSurfTemp;

    HeatBalanceSurfaceManager::ReportSurfaceHeatBalance(*state);

    // Test if LWR from surrounding surfaces correctly calculated
    EXPECT_DOUBLE_EQ(Constant::StefanBoltzmann * 0.84 * 0.6 * (pow_4(25.0 + Constant::Kelvin) - pow_4(state->dataWindowManager->thetas[0])),
                     state->dataHeatBalSurf->SurfQRadLWOutSrdSurfs(surfNum2));
    EXPECT_NEAR(-24.9342, state->dataHeatBalSurf->SurfQHeatEmiReport(surfNum2), 3);
}

TEST_F(EnergyPlusFixture, WindowManager_FrameAndDividerHeatGainWithInsideProjectionsMatchesZoneAirBalance)
{
    // Inside projections enlarge the convective area of a window frame and divider. The zone air heat balance counts this once:
    // SurfHConvInt * FrameArea * (1 + ProjCorrFrIn) for the frame and SurfHConvInt * DividerArea * (1 + 2 ProjCorrDivIn) for the
    // divider. The frame and divider heat gain reports must give the heat that the zone air receives from them.

    std::string const idf_objects = delimited_string({
        "Material,Concrete Block,MediumRough,0.1014984,0.3805070,608.7016,836.8000;",
        "Construction,WallConstruction,Concrete Block;",
        "WindowMaterial:SimpleGlazingSystem,WindowMaterial,2.0,0.6,0.7;",
        "Construction,WindowConstruction,WindowMaterial;",
        "WindowProperty:FrameAndDivider,WindowFrame,0.10,0.0,0.10,20.0,1.0,0.5,0.5,0.9,",
        "  DividedLite,0.05,1,1,0.0,0.05,20.0,1.0,0.5,0.5,0.9;",
        "FenestrationSurface:Detailed,Window,Window,WindowConstruction,Wall,,0.5,WindowFrame,1.0,4,",
        "  2,0,6, 2,0,2, 8,0,2, 8,0,6;",
        "BuildingSurface:Detailed,Wall,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  0,0,10, 0,0,0, 10,0,0, 10,0,10;",
        "BuildingSurface:Detailed,WallEast,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  10,0,10, 10,0,0, 10,10,0, 10,10,10;",
        "BuildingSurface:Detailed,WallNorth,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  10,10,10, 10,10,0, 0,10,0, 0,10,10;",
        "BuildingSurface:Detailed,WallWest,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  0,10,10, 0,10,0, 0,0,0, 0,0,10;",
        "BuildingSurface:Detailed,Floor,Floor,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,1.0,4,",
        "  0,0,0, 0,10,0, 10,10,0, 10,0,0;",
        "BuildingSurface:Detailed,Roof,Roof,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.0,4,",
        "  0,10,10, 0,0,10, 10,0,10, 10,10,10;",
        "Zone,Zone,0,6.0,6.0,0,1,1,autocalculate,autocalculate;",
    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    createFacilityElectricPowerServiceObject(*state);
    HeatBalanceManager::SetPreConstructionInputParameters(*state);

    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->TimeStepZone = 1;
    state->dataGlobal->TimeStepZoneSec = 60.0;
    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->BeginSimFlag = true;
    state->dataGlobal->BeginEnvrnFlag = true;
    state->dataEnvrn->OutBaroPress = 100000;

    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZTAV = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MRT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.0;

    HeatBalanceManager::ManageHeatBalance(*state);
    state->dataGlobal->BeginSimFlag = false;
    state->dataGlobal->BeginEnvrnFlag = false;

    auto &s_surf = state->dataSurface;
    int winNum = 0;
    for (int i = 1; i <= s_surf->TotSurfaces; ++i) {
        if (s_surf->Surface(i).Class == DataSurfaces::SurfaceClass::Window) {
            winNum = i;
        }
    }
    ASSERT_GT(winNum, 0);
    ASSERT_GT(s_surf->SurfWinFrameArea(winNum), 0.0);
    ASSERT_GT(s_surf->SurfWinDividerArea(winNum), 0.0);
    EXPECT_GT(s_surf->SurfWinProjCorrFrIn(winNum), 0.9);
    EXPECT_GT(s_surf->SurfWinProjCorrDivIn(winNum), 0.9);

    // Cold outside: frame and divider are colder than the zone air
    Real64 constexpr T_in = 22.0;
    Real64 constexpr T_out = -10.0;
    s_surf->SurfOutDryBulbTemp(winNum) = T_out;
    state->dataEnvrn->SkyTemp = T_out - 10.0;
    state->dataEnvrn->SkyTempKelvin = state->dataEnvrn->SkyTemp + Constant::Kelvin;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MAT = T_in;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.002;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRat = 0.002;
    for (auto &thisSpaceHB : state->dataZoneTempPredictorCorrector->spaceHeatBalance) {
        thisSpaceHB.MAT = T_in;
        thisSpaceHB.airHumRat = 0.002;
    }
    for (int i = 1; i <= s_surf->TotSurfaces; ++i) {
        state->dataHeatBalSurf->SurfOutsideTempHist(1)(i) = T_out;
        state->dataHeatBalSurf->SurfTempIn(i) = T_in;
        state->dataHeatBalSurf->SurfTempInTmp(i) = T_in;
    }
    for (int iter = 0; iter < 10; ++iter) {
        HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(*state);
    }

    // Heat that the zone air receives by convection from its surfaces, as the zone air heat balance sums it
    int const zoneNum = s_surf->Surface(winNum).Zone;
    int const spaceNum = s_surf->Surface(winNum).spaceNum;
    auto &thisSpaceHB = state->dataZoneTempPredictorCorrector->spaceHeatBalance(spaceNum);
    auto convectionToZoneAir = [&]() {
        auto const sums = thisSpaceHB.calcSumHAT(*state, zoneNum, spaceNum);
        return sums.sumHATsurf - sums.sumHATref - sums.sumHA * thisSpaceHB.MAT + sums.sumIntGain;
    };
    Real64 const frameArea = s_surf->SurfWinFrameArea(winNum);
    Real64 const dividerArea = s_surf->SurfWinDividerArea(winNum);
    Real64 const withFrameAndDivider = convectionToZoneAir();
    s_surf->SurfWinFrameArea(winNum) = 0.0;
    Real64 const withDivider = convectionToZoneAir();
    s_surf->SurfWinDividerArea(winNum) = 0.0;
    Real64 const withoutFrameAndDivider = convectionToZoneAir();
    s_surf->SurfWinFrameArea(winNum) = frameArea;
    s_surf->SurfWinDividerArea(winNum) = dividerArea;
    Real64 const frameToZoneAir = withFrameAndDivider - withDivider;
    Real64 const dividerToZoneAir = withDivider - withoutFrameAndDivider;
    EXPECT_LT(frameToZoneAir, -10.0);
    EXPECT_LT(dividerToZoneAir, -5.0);

    Real64 const frameHeatGain = s_surf->SurfWinFrameHeatGain(winNum) - s_surf->SurfWinFrameHeatLoss(winNum);
    Real64 const dividerHeatGain = s_surf->SurfWinDividerHeatGain(winNum) - s_surf->SurfWinDividerHeatLoss(winNum);
    EXPECT_NEAR(frameHeatGain, frameToZoneAir, 1.0e-6 * std::abs(frameToZoneAir));
    EXPECT_NEAR(dividerHeatGain, dividerToZoneAir, 1.0e-6 * std::abs(dividerToZoneAir));
    EXPECT_NEAR(
        s_surf->SurfWinGainFrameDividerToZoneRep(winNum), frameToZoneAir + dividerToZoneAir, 1.0e-6 * std::abs(frameToZoneAir + dividerToZoneAir));
}

TEST_F(EnergyPlusFixture, WindowManager_InteriorShadeAndBlindDividerProjectionHeatReachesZoneAir)
{
    // Isolate conduction and convection so a three-resistance series circuit gives an independent heat-flow reference.
    // For an interior shade/blind, calcSumHAT takes the signed divider report as an internal gain, rather than using h*A*T.
    std::string const idf_objects = delimited_string({
        "Material,Concrete Block,MediumRough,0.1014984,0.3805070,608.7016,836.8000;",
        "Construction,WallConstruction,Concrete Block;",
        "WindowMaterial:SimpleGlazingSystem,WindowMaterial,2.0,0.6,0.7;",
        "Construction,WindowConstruction,WindowMaterial;",
        "WindowProperty:FrameAndDivider,WindowFrame,0.10,0.0,0.10,20.0,1.0,0.5,0.5,0.9,",
        "  DividedLite,0.05,1,1,0.0,0.05,20.0,1.0,0.5,0.5,0.9;",
        "FenestrationSurface:Detailed,Window,Window,WindowConstruction,Wall,,0.5,WindowFrame,1.0,4,",
        "  2,0,6, 2,0,2, 8,0,2, 8,0,6;",
        "BuildingSurface:Detailed,Wall,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  0,0,10, 0,0,0, 10,0,0, 10,0,10;",
        "BuildingSurface:Detailed,WallEast,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  10,0,10, 10,0,0, 10,10,0, 10,10,10;",
        "BuildingSurface:Detailed,WallNorth,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  10,10,10, 10,10,0, 0,10,0, 0,10,10;",
        "BuildingSurface:Detailed,WallWest,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  0,10,10, 0,10,0, 0,0,0, 0,0,10;",
        "BuildingSurface:Detailed,Floor,Floor,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,1.0,4,",
        "  0,0,0, 0,10,0, 10,10,0, 10,0,0;",
        "BuildingSurface:Detailed,Roof,Roof,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.0,4,",
        "  0,10,10, 0,0,10, 10,0,10, 10,10,10;",
        "Zone,Zone,0,6.0,6.0,0,1,1,autocalculate,autocalculate;",
    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    createFacilityElectricPowerServiceObject(*state);
    HeatBalanceManager::SetPreConstructionInputParameters(*state);

    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->TimeStepZone = 1;
    state->dataGlobal->TimeStepZoneSec = 60.0;
    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->BeginSimFlag = true;
    state->dataGlobal->BeginEnvrnFlag = true;
    state->dataEnvrn->OutBaroPress = 100000;

    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZTAV = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MRT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.0;

    HeatBalanceManager::ManageHeatBalance(*state);
    state->dataGlobal->BeginSimFlag = false;
    state->dataGlobal->BeginEnvrnFlag = false;

    auto &s_surf = state->dataSurface;
    int winNum = 0;
    for (int i = 1; i <= s_surf->TotSurfaces; ++i) {
        if (s_surf->Surface(i).Class == DataSurfaces::SurfaceClass::Window) {
            winNum = i;
        }
    }
    ASSERT_GT(winNum, 0);

    auto &surface = s_surf->Surface(winNum);
    auto &frameDivider = s_surf->FrameDivider(surface.FrameDivider);
    auto &space = state->dataHeatBal->space(surface.spaceNum);
    auto &spaceHB = state->dataZoneTempPredictorCorrector->spaceHeatBalance(surface.spaceNum);
    space.HTSurfaceFirst = space.HTSurfaceLast = winNum;
    constexpr Real64 insideC = 22.0;
    constexpr Real64 area = 0.5;
    constexpr Real64 conductance = 5.0;
    constexpr Real64 outsideH = 20.0;
    constexpr Real64 insideH = 3.0;
    constexpr Real64 shadeGapH = 7.0;
    spaceHB.MAT = insideC;
    s_surf->SurfWinFrameArea(winNum) = 0.0;
    s_surf->SurfWinDividerArea(winNum) = area;
    s_surf->SurfWinDividerConductance(winNum) = conductance;
    s_surf->SurfWinDividerEmis(winNum) = 0.0;
    frameDivider.DividerEmis = 0.0; // Suppress radiation only in this analytic unit fixture.
    s_surf->SurfWinConvCoeffWithShade(winNum) = shadeGapH;
    s_surf->SurfWinConvHeatFlowNatural(winNum) = 0.0;
    state->dataHeatBalSurf->SurfHConvInt(winNum) = insideH;
    state->dataHeatBalSurf->SurfTempInTmp(winNum) = insideC; // No glass/shade-to-air convection in the reference balance.

    for (auto shade : {DataSurfaces::WinShadingType::ShadeOff, DataSurfaces::WinShadingType::IntShade, DataSurfaces::WinShadingType::IntBlind}) {
        for (Real64 projection : {0.0, 0.5}) {
            for (Real64 outsideC : {-10.0, 40.0}) {
                SCOPED_TRACE(std::format("shade={}, projection={}, outside={}", static_cast<int>(shade), projection, outsideC));
                s_surf->SurfWinShadingFlag(winNum) = shade;
                s_surf->SurfWinProjCorrDivIn(winNum) = projection;
                frameDivider.DividerProjectionIn = projection > 0.0 ? 0.05 : 0.0;
                s_surf->SurfWinDividerQRadInAbs(winNum) = 0.0;
                s_surf->SurfWinDividerQRadOutAbs(winNum) = 0.0;
                s_surf->SurfWinHeatGain(winNum) = 0.0;
                s_surf->SurfWinGainFrameDividerToZoneRep(winNum) = 0.0;
                s_surf->SurfWinDividerTempIn(winNum) = insideC;
                s_surf->SurfWinDividerTempSurfOut(winNum) = outsideC;
                Real64 const insideK = insideC + Constant::Kelvin;
                Real64 const outsideK = outsideC + Constant::Kelvin;
                s_surf->SurfWinIRfromParentZone(winNum) = Constant::StefanBoltzmann * std::pow(insideK, 4);
                Real64 const outsideIR = Constant::StefanBoltzmann * std::pow(outsideK, 4);
                CalcWinFrameAndDividerTemps(*state, winNum, outsideK, insideK, outsideH, insideH, outsideIR, surface.Construction);

                // The two sides of an inside projection enlarge the divider's inside convective area.
                // A projected divider behind an interior shade uses the gap coefficient; the blind uses insideH.
                Real64 const h = (shade == DataSurfaces::WinShadingType::IntShade && projection > 0.0) ? shadeGapH : insideH;
                Real64 const expected = area * (outsideC - insideC) / (1.0 / outsideH + 1.0 / conductance + 1.0 / (h * (1.0 + 2.0 * projection)));
                Real64 const conducted = area * conductance * (s_surf->SurfWinDividerTempSurfOut(winNum) - s_surf->SurfWinDividerTempIn(winNum));
                EXPECT_NEAR(expected, conducted, 1.0e-9);
                EXPECT_NEAR(expected, s_surf->SurfWinHeatGain(winNum), 1.0e-9);
                EXPECT_NEAR(expected, s_surf->SurfWinGainFrameDividerToZoneRep(winNum), 1.0e-9);
                EXPECT_NEAR(std::max(-expected, 0.0), s_surf->SurfWinDividerHeatLoss(winNum), 1.0e-9);
                auto const sums = spaceHB.calcSumHAT(*state, surface.Zone, surface.spaceNum);
                if (shade == DataSurfaces::WinShadingType::ShadeOff) {
                    EXPECT_NEAR(std::max(expected, 0.0), s_surf->SurfWinDividerHeatGain(winNum), 1.0e-9);
                    EXPECT_NEAR(0.0, sums.sumIntGain, 1.0e-9);
                } else {
                    // This signed value, including a cold divider's negative gain, is what the zone air solver consumes.
                    EXPECT_NEAR(expected, s_surf->SurfWinDividerHeatGain(winNum), 1.0e-9);
                    EXPECT_NEAR(expected, sums.sumIntGain, 1.0e-9);
                }
                EXPECT_NEAR(expected, sums.sumHATsurf - sums.sumHATref - sums.sumHA * insideC + sums.sumIntGain, 1.0e-9);
            }
        }
    }
}

TEST_F(EnergyPlusFixture, WindowManager_CalcNominalWindowCondAdjRatioTest)
{

    std::string const idf_objects = delimited_string({
        "WindowMaterial:SimpleGlazingSystem,",
        "NonRes Fixed Assembly Window,  !- Name",
        "6.9000,                  !- U-Factor {W/m2-K}",
        "0.39;                    !- Solar Heat Gain Coefficient",
        "Material:NoMass,",
        "R13LAYER,                !- Name",
        "Rough,                   !- Roughness",
        "2.290965,                !- Thermal Resistance {m2-K/W}",
        "0.9000000,               !- Thermal Absorptance",
        "0.7500000,               !- Solar Absorptance",
        "0.7500000;               !- Visible Absorptance",
        "Material:NoMass,",
        "R31LAYER,                !- Name",
        "Rough,                   !- Roughness",
        "5.456,                   !- Thermal Resistance {m2-K/W}",
        "0.9000000,               !- Thermal Absorptance",
        "0.7500000,               !- Solar Absorptance",
        "0.7500000;               !- Visible Absorptance",
        "Material,",
        "C5 - 4 IN HW CONCRETE,   !- Name",
        "MediumRough,             !- Roughness",
        "0.1014984,               !- Thickness {m}",
        "1.729577,                !- Conductivity {W/m-K}",
        "2242.585,                !- Density {kg/m3}",
        "836.8000,                !- Specific Heat {J/kg-K}",
        "0.9000000,               !- Thermal Absorptance",
        "0.6500000,               !- Solar Absorptance",
        "0.6500000;               !- Visible Absorptance",
        "Construction,",
        "R13WALL,                 !- Name",
        "R13LAYER;                !- Outside Layer",
        "Construction,",
        "FLOOR,                   !- Name",
        "C5 - 4 IN HW CONCRETE;   !- Outside Layer",
        "Construction,",
        "ROOF31,                  !- Name",
        "R31LAYER;                !- Outside Layer",
        "Construction,",
        "Window Non-res Fixed,    !- Name",
        "NonRes Fixed Assembly Window;  !- Outside Layer",
        "Zone,",
        "ZONE ONE,                !- Name",
        "0,                       !- Direction of Relative North {deg}",
        "0,                       !- X Origin {m}",
        "0,                       !- Y Origin {m}",
        "0,                       !- Z Origin {m}",
        "1,                       !- Type",
        "1,                       !- Multiplier",
        "autocalculate,           !- Ceiling Height {m}",
        "autocalculate;           !- Volume {m3}",
        "ScheduleTypeLimits,",
        "Fraction,                !- Name",
        "0.0,                     !- Lower Limit Value",
        "1.0,                     !- Upper Limit Value",
        "CONTINUOUS;              !- Numeric Type",
        "GlobalGeometryRules,",
        "UpperLeftCorner,         !- Starting Vertex Position",
        "CounterClockWise,        !- Vertex Entry Direction",
        "World;                   !- Coordinate System",
        "FenestrationSurface:Detailed,",
        "Zn001:Wall001:Win001,    !- Name",
        "Window,                  !- Surface Type",
        "Window Non-res Fixed,    !- Construction Name",
        "Zn001:Wall001,           !- Building Surface Name",
        ",                        !- Outside Boundary Condition Object",
        "0.5000000,               !- View Factor to Ground",
        ",                        !- Frame and Divider Name",
        "1.0,                     !- Multiplier",
        "4,                       !- Number of Vertices",
        "0.548000,0,2.5000,  !- X,Y,Z ==> Vertex 1 {m}",
        "0.548000,0,0.5000,  !- X,Y,Z ==> Vertex 2 {m}",
        "5.548000,0,0.5000,  !- X,Y,Z ==> Vertex 3 {m}",
        "5.548000,0,2.5000;  !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "Zn001:Wall001,           !- Name",
        "Wall,                    !- Surface Type",
        "R13WALL,                 !- Construction Name",
        "ZONE ONE,                !- Zone Name",
        ",                        !- Space Name",
        "Outdoors,                !- Outside Boundary Condition",
        ",                        !- Outside Boundary Condition Object",
        "SunExposed,              !- Sun Exposure",
        "WindExposed,             !- Wind Exposure",
        "0.5000000,               !- View Factor to Ground",
        "4,                       !- Number of Vertices",
        "0,0,4.572000,  !- X,Y,Z ==> Vertex 1 {m}",
        "0,0,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "15.24000,0,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "15.24000,0,4.572000;  !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "Zn001:Wall002,           !- Name",
        "Wall,                    !- Surface Type",
        "R13WALL,                 !- Construction Name",
        "ZONE ONE,                !- Zone Name",
        ",                        !- Space Name",
        "Outdoors,                !- Outside Boundary Condition",
        ",                        !- Outside Boundary Condition Object",
        "SunExposed,              !- Sun Exposure",
        "WindExposed,             !- Wind Exposure",
        "0.5000000,               !- View Factor to Ground",
        "4,                       !- Number of Vertices",
        "15.24000,0,4.572000,  !- X,Y,Z ==> Vertex 1 {m}",
        "15.24000,0,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "15.24000,15.24000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "15.24000,15.24000,4.572000;  !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "Zn001:Wall003,           !- Name",
        "Wall,                    !- Surface Type",
        "R13WALL,                 !- Construction Name",
        "ZONE ONE,                !- Zone Name",
        ",                        !- Space Name",
        "Outdoors,                !- Outside Boundary Condition",
        ",                        !- Outside Boundary Condition Object",
        "SunExposed,              !- Sun Exposure",
        "WindExposed,             !- Wind Exposure",
        "0.5000000,               !- View Factor to Ground",
        "4,                       !- Number of Vertices",
        "15.24000,15.24000,4.572000,  !- X,Y,Z ==> Vertex 1 {m}",
        "15.24000,15.24000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "0,15.24000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "0,15.24000,4.572000;  !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "Zn001:Wall004,           !- Name",
        "Wall,                    !- Surface Type",
        "R13WALL,                 !- Construction Name",
        "ZONE ONE,                !- Zone Name",
        ",                        !- Space Name",
        "Outdoors,                !- Outside Boundary Condition",
        ",                        !- Outside Boundary Condition Object",
        "SunExposed,              !- Sun Exposure",
        "WindExposed,             !- Wind Exposure",
        "0.5000000,               !- View Factor to Ground",
        "4,                       !- Number of Vertices",
        "0,15.24000,4.572000,  !- X,Y,Z ==> Vertex 1 {m}",
        "0,15.24000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "0,0,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "0,0,4.572000;  !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "Zn001:Flr001,            !- Name",
        "Floor,                   !- Surface Type",
        "FLOOR,                   !- Construction Name",
        "ZONE ONE,                !- Zone Name",
        ",                        !- Space Name",
        "Adiabatic,               !- Outside Boundary Condition",
        ",                        !- Outside Boundary Condition Object",
        "NoSun,                   !- Sun Exposure",
        "NoWind,                  !- Wind Exposure",
        "1.000000,                !- View Factor to Ground",
        "4,                       !- Number of Vertices",
        "15.24000,0.000000,0.0,  !- X,Y,Z ==> Vertex 1 {m}",
        "0.000000,0.000000,0.0,  !- X,Y,Z ==> Vertex 2 {m}",
        "0.000000,15.24000,0.0,  !- X,Y,Z ==> Vertex 3 {m}",
        "15.24000,15.24000,0.0;  !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "Zn001:Roof001,           !- Name",
        "Roof,                    !- Surface Type",
        "ROOF31,                  !- Construction Name",
        "ZONE ONE,                !- Zone Name",
        ",                        !- Space Name",
        "Outdoors,                !- Outside Boundary Condition",
        ",                        !- Outside Boundary Condition Object",
        "SunExposed,              !- Sun Exposure",
        "WindExposed,             !- Wind Exposure",
        "0,                       !- View Factor to Ground",
        "4,                       !- Number of Vertices",
        "0.000000,15.24000,4.572,  !- X,Y,Z ==> Vertex 1 {m}",
        "0.000000,0.000000,4.572,  !- X,Y,Z ==> Vertex 2 {m}",
        "15.24000,0.000000,4.572,  !- X,Y,Z ==> Vertex 3 {m}",
        "15.24000,15.24000,4.572;  !- X,Y,Z ==> Vertex 4 {m}",
    });

    ASSERT_TRUE(process_idf(idf_objects));

    bool ErrorsFound(false);
    HeatBalanceManager::SetPreConstructionInputParameters(*state);
    HeatBalanceManager::GetProjectControlData(*state, ErrorsFound);
    Material::GetMaterialData(*state, ErrorsFound);
    HeatBalanceManager::GetConstructData(*state, ErrorsFound);
    HeatBalanceManager::GetBuildingData(*state, ErrorsFound);
    state->dataHeatBalSurf->SurfWinCoeffAdjRatio.dimension(34, 1.0);
    Window::InitGlassOpticalCalculations(*state);

    Real64 SHGC;         // Center-of-glass solar heat gain coefficient for ASHRAE
    Real64 TransSolNorm; // Window construction solar transmittance at normal incidence
    Real64 TransVisNorm; // Window construction visible transmittance at normal incidence
    int errFlag = 0;     // Error flag
    int ConstrNum = 4;
    int MaterNum;
    Real64 NominalConductanceWinter;
    Real64 NominalConductanceSummer;

    MaterNum = state->dataConstruction->Construct(ConstrNum).LayerPoint(1);
    auto *thisMaterial = dynamic_cast<Material::MaterialGlass *>(state->dataMaterial->materials(MaterNum));
    // summer, adj ratio should stay the same, only change for winter
    state->dataHeatBal->CoeffAdjRatio(ConstrNum) = 1.5;
    CalcNominalWindowCond(*state, ConstrNum, 2, NominalConductanceSummer, SHGC, TransSolNorm, TransVisNorm, errFlag);
    EXPECT_EQ(state->dataHeatBal->CoeffAdjRatio(ConstrNum), 1.5);

    // winter
    // for legal input U values, the adjusted NominalConductance should be close to input U
    std::array<Real64, 3> legalInputUs = {3.0, 5.0, 7.0};
    for (auto varyInputU : legalInputUs) {
        thisMaterial->SimpleWindowUfactor = varyInputU;
        thisMaterial->SetupSimpleWindowGlazingSystem(*state);
        state->dataWindowManager->scon[0] = thisMaterial->Conductivity / thisMaterial->Thickness;
        CalcNominalWindowCond(*state, ConstrNum, 1, NominalConductanceWinter, SHGC, TransSolNorm, TransVisNorm, errFlag);
        EXPECT_NEAR(NominalConductanceWinter, varyInputU, 0.01);
    }

    // winter
    // illegal inputs, the adjustment ratio should stay as default 1.0
    std::array<Real64, 2> illegalInputUs = {0.0, -2.0};
    for (auto varyInputU : illegalInputUs) {
        state->dataHeatBal->CoeffAdjRatio(ConstrNum) = 1.0;
        thisMaterial->SimpleWindowUfactor = varyInputU;
        CalcNominalWindowCond(*state, ConstrNum, 1, NominalConductanceWinter, SHGC, TransSolNorm, TransVisNorm, errFlag);
        // expect adjustment ratio equal to 1
        EXPECT_EQ(state->dataHeatBal->CoeffAdjRatio(ConstrNum), 1.0);
    }
}

TEST_F(EnergyPlusFixture, WindowMaterialComplexShadeTest)
{

    std::string const idf_objects = delimited_string({"WindowMaterial:ComplexShade,",
                                                      "Shade_14_Layer,          !- Name",
                                                      "VenetianHorizontal,      !- Layer Type",
                                                      "1.016000e-003,           !- Thickness {m}",
                                                      "1.592276e+002,           !- Conductivity {W / m - K}",
                                                      "0.000000e+000,           !- IR Transmittance",
                                                      "0.9,                     !- Front Emissivity",
                                                      "0.9,                       !- Back Emissivity",
                                                      "0.000000e+000,           !- Top Opening Multiplier",
                                                      "0.000000e+000,           !- Bottom Opening Multiplier",
                                                      "0.000000e+000,           !- Left Side Opening Multiplier",
                                                      "0.000000e+000,           !- Right Side Opening Multiplier",
                                                      "5.000000e-002,           !- Front Opening Multiplier",
                                                      "0.0254,                  !- Slat Width {m}",
                                                      "0.0201,                  !- Slat Spacing {m}",
                                                      "0.0010,                  !- Slat Thickness {m}",
                                                      "45.0000,                 !- Slat Angle {deg}",
                                                      "159.2276,                !- Slat Conductivity {W / m - K}",
                                                      "0.0000;                  !- Slat Curve {m}"});

    ASSERT_TRUE(process_idf(idf_objects));
    bool errors_found = false;
    Material::GetMaterialData(*state, errors_found);
    EXPECT_FALSE(errors_found);

    auto &s_mat = state->dataMaterial;
    auto const *matComplexShade = dynamic_cast<Material::MaterialComplexShade const *>(s_mat->materials(1));
    assert(matComplexShade != nullptr);

    EXPECT_EQ(matComplexShade->Name, "SHADE_14_LAYER");
    EXPECT_ENUM_EQ(matComplexShade->LayerType, TARCOGParams::TARCOGLayerType::VENETBLIND_HORIZ);
    EXPECT_NEAR(matComplexShade->Thickness, 1.016000e-003, 1e-5);
    EXPECT_NEAR(matComplexShade->Conductivity, 1.592276e+002, 1e-5);
    EXPECT_NEAR(matComplexShade->TransThermal, 0, 1e-5);
    EXPECT_NEAR(matComplexShade->FrontEmissivity, 0.9, 1e-5);
    EXPECT_NEAR(matComplexShade->BackEmissivity, 0.9, 1e-5);
    EXPECT_NEAR(matComplexShade->topOpeningMult, 0, 1e-5);
    EXPECT_NEAR(matComplexShade->bottomOpeningMult, 0, 1e-5);
    EXPECT_NEAR(matComplexShade->leftOpeningMult, 0, 1e-5);
    EXPECT_NEAR(matComplexShade->rightOpeningMult, 0, 1e-5);
    EXPECT_NEAR(matComplexShade->frontOpeningMult, 5.000000e-002, 1e-5);
    EXPECT_NEAR(matComplexShade->SlatWidth, 0.0254, 1e-5);
    EXPECT_NEAR(matComplexShade->SlatSpacing, 0.0201, 1e-5);
    EXPECT_NEAR(matComplexShade->SlatThickness, 0.0010, 1e-5);
    EXPECT_NEAR(matComplexShade->SlatAngle, 45.0, 1e-5);
    EXPECT_NEAR(matComplexShade->SlatConductivity, 159.2276, 1e-5);
    EXPECT_NEAR(matComplexShade->SlatCurve, 0, 1e-5);
}

TEST_F(EnergyPlusFixture, SetupComplexWindowStateGeometry_Test)
{
    std::string const idf_objects = delimited_string({"WindowMaterial:ComplexShade,",
                                                      "Shade_14_Layer,          !- Name",
                                                      "VenetianHorizontal,      !- Layer Type",
                                                      "1.016000e-003,           !- Thickness {m}",
                                                      "1.592276e+002,           !- Conductivity {W / m - K}",
                                                      "0.000000e+000,           !- IR Transmittance",
                                                      "0.9,                     !- Front Emissivity",
                                                      "0.9,                       !- Back Emissivity",
                                                      "0.000000e+000,           !- Top Opening Multiplier",
                                                      "0.000000e+000,           !- Bottom Opening Multiplier",
                                                      "0.000000e+000,           !- Left Side Opening Multiplier",
                                                      "0.000000e+000,           !- Right Side Opening Multiplier",
                                                      "5.000000e-002,           !- Front Opening Multiplier",
                                                      "0.0254,                  !- Slat Width {m}",
                                                      "0.0201,                  !- Slat Spacing {m}",
                                                      "0.0010,                  !- Slat Thickness {m}",
                                                      "45.0000,                 !- Slat Angle {deg}",
                                                      "159.2276,                !- Slat Conductivity {W / m - K}",
                                                      "0.0000;                  !- Slat Curve {m}"});

    ASSERT_TRUE(process_idf(idf_objects));
    bool errors_found = false;
    Material::GetMaterialData(*state, errors_found);
    EXPECT_FALSE(errors_found);

    state->dataWindowComplexManager->NumComplexWind = 1;

    int ISurf = 1;
    state->dataSurface->TotSurfaces = 1;

    state->dataSurface->Surface.allocate(ISurf);

    state->dataSurface->SurfaceWindow.allocate(ISurf);

    int NumStates = 1;
    state->dataSurface->SurfaceWindow(ISurf).ComplexFen.State.allocate(NumStates);
    state->dataBSDFWindow->ComplexWind.allocate(ISurf);
    state->dataBSDFWindow->ComplexWind(ISurf).NumStates = NumStates;
    state->dataBSDFWindow->ComplexWind(ISurf).Geom.allocate(NumStates);

    int IState = 1;
    int IConst = 1;
    state->dataConstruction->Construct.allocate(IConst);
    state->dataConstruction->Construct(IConst).BSDFInput.NumLayers = 3;

    state->dataSurface->Surface(ISurf).Azimuth = 180.0;
    state->dataSurface->Surface(ISurf).Tilt = 0.0;

    state->dataBSDFWindow->ComplexWind(ISurf).Geom(1).Inc.NBasis = 145;
    state->dataBSDFWindow->ComplexWind(ISurf).Geom(1).Inc.Grid.allocate(145);

    state->dataBSDFWindow->ComplexWind(ISurf).Geom(1).Trn.NBasis = 145;
    state->dataBSDFWindow->ComplexWind(ISurf).Geom(1).Trn.Grid.allocate(145);

    WindowComplexManager::SetupComplexWindowStateGeometry(*state,
                                                          ISurf,
                                                          IState,
                                                          IConst,
                                                          state->dataBSDFWindow->ComplexWind(ISurf),
                                                          state->dataBSDFWindow->ComplexWind(ISurf).Geom(IState),
                                                          state->dataSurface->SurfaceWindow(ISurf).ComplexFen.State(IState));

    EXPECT_EQ(state->dataBSDFWindow->ComplexWind(ISurf).Geom(1).NSky, 145);
    EXPECT_EQ(state->dataBSDFWindow->ComplexWind(ISurf).Geom(1).NGnd, 0);

    EXPECT_EQ(state->dataBSDFWindow->ComplexWind(ISurf).Geom(1).SolSkyWt(1), 0.0068965517241379309);
    EXPECT_EQ(state->dataBSDFWindow->ComplexWind(ISurf).Geom(1).SolSkyWt(73), 0.0068965517241379309);
    EXPECT_EQ(state->dataBSDFWindow->ComplexWind(ISurf).Geom(1).SolSkyWt(145), 0.0068965517241379309);
    EXPECT_EQ(state->dataBSDFWindow->ComplexWind(ISurf).Geom(1).SolSkyGndWt.size(), 0);
}

TEST_F(EnergyPlusFixture, CFS_InteriorSolarDistribution_Test)
{
    state->dataIPShortCut->lAlphaFieldBlanks = true;

    std::string const idf_objects =
        delimited_string({"WindowMaterial:Glazing,",
                          "    SGGDiamant_Layer,        !- Name",
                          "    Spectral,                !- Optical Data Type",
                          "    SGGDiamant_SpecDat,      !- Window Glass Spectral Data Set Name",
                          "    0.006000,                !- Thickness {m}",
                          "    ,                        !- Solar Transmittance at Normal Incidence",
                          "    ,                        !- Front Side Solar Reflectance at Normal Incidence",
                          "    ,                        !- Back Side Solar Reflectance at Normal Incidence",
                          "    ,                        !- Visible Transmittance at Normal Incidence",
                          "    ,                        !- Front Side Visible Reflectance at Normal Incidence",
                          "    ,                        !- Back Side Visible Reflectance at Normal Incidence",
                          "    0.000000,                !- Infrared Transmittance at Normal Incidence",
                          "    0.840000,                !- Front Side Infrared Hemispherical Emissivity",
                          "    0.840000,                !- Back Side Infrared Hemispherical Emissivity",
                          "    1.000000;                !- Conductivity {W/m-K}",

                          "Material,",
                          "    Wall-Roof equivalent,    !- Name",
                          "    Smooth,                  !- Roughness",
                          "    0.024,                   !- Thickness {m}",
                          "    0.065,                   !- Conductivity {W/m-K}",
                          "    100,                     !- Density {kg/m3}",
                          "    1000,                    !- Specific Heat {J/kg-K}",
                          "    0.900000,                !- Thermal Absorptance",
                          "    0.2,                     !- Solar Absorptance",
                          "    0.2;                     !- Visible Absorptance",

                          "Material,",
                          "    Concrete Slab,           !- Name",
                          "    Rough,                   !- Roughness",
                          "    0.22,                    !- Thickness {m}",
                          "    2.3,                     !- Conductivity {W/m-K}",
                          "    2300,                    !- Density {kg/m3}",
                          "    1000,                    !- Specific Heat {J/kg-K}",
                          "    0.900000,                !- Thermal Absorptance",
                          "    1,                       !- Solar Absorptance",
                          "    1;                       !- Visible Absorptance",

                          "Material,",
                          "    XPS,                     !- Name",
                          "    Rough,                   !- Roughness",
                          "    0.1,                     !- Thickness {m}",
                          "    0.03,                    !- Conductivity {W/m-K}",
                          "    40,                      !- Density {kg/m3}",
                          "    1450,                    !- Specific Heat {J/kg-K}",
                          "    0.900000,                !- Thermal Absorptance",
                          "    1,                       !- Solar Absorptance",
                          "    1;                       !- Visible Absorptance",

                          "Material,",
                          "    Natural Stone Tile,      !- Name",
                          "    Rough,                   !- Roughness",
                          "    0.03,                    !- Thickness {m}",
                          "    2.3,                     !- Conductivity {W/m-K}",
                          "    2300,                    !- Density {kg/m3}",
                          "    1000,                    !- Specific Heat {J/kg-K}",
                          "    0.900000,                !- Thermal Absorptance",
                          "    0.7,                     !- Solar Absorptance",
                          "    0.7;                     !- Visible Absorptance",

                          "WindowMaterial:Glazing,",
                          "    Glass_5012_Layer,        !- Name",
                          "    BSDF,                    !- Optical Data Type",
                          "    ,                        !- Window Glass Spectral Data Set Name",
                          "    0.005664,                !- Thickness {m}",
                          "    ,                        !- Solar Transmittance at Normal Incidence",
                          "    ,                        !- Front Side Solar Reflectance at Normal Incidence",
                          "    ,                        !- Back Side Solar Reflectance at Normal Incidence",
                          "    ,                        !- Visible Transmittance at Normal Incidence",
                          "    ,                        !- Front Side Visible Reflectance at Normal Incidence",
                          "    ,                        !- Back Side Visible Reflectance at Normal Incidence",
                          "    0.000000,                !- Infrared Transmittance at Normal Incidence",
                          "    0.840000,                !- Front Side Infrared Hemispherical Emissivity",
                          "    0.840000,                !- Back Side Infrared Hemispherical Emissivity",
                          "    1.000000,                !- Conductivity {W/m-K}",
                          "    ,                        !- Dirt Correction Factor for Solar and Visible Transmittance",
                          "    ,                        !- Solar Diffusing",
                          "    7.2e10,                  !- Young's modulus {Pa}",
                          "    0.22;                    !- Poisson's ratio",

                          " WindowMaterial:Gas,",
                          "    Gap_1_W_0_0120,          !- Name",
                          "    Air,                     !-Gas Type",
                          "    0.0120;                  !- Thickness {m}",

                          "WindowMaterial:Gas,",
                          "    Gas_1_W_0_0100,          !- Name",
                          "    Air,                     !- Gas Type",
                          "    0.0100;                  !- Thickness {m}",

                          "WindowMaterial:Gap,",
                          "    Gap_1_Layer,             !- Name",
                          "    0.0100,                  !- Thickness {m}",
                          "    Gas_1_W_0_0100,          !- Gas (or Gas Mixture)",
                          "    101325.0000;             !- Pressure {Pa}",

                          "WindowMaterial:ComplexShade,",
                          "    Shade_45_Layer,          !- Name",
                          "    BSDF,              !- Layer Type",
                          "    5.000000e-003,           !- Thickness {m}",
                          "    1.700000e+001,           !- Conductivity {W/m-K}",
                          "    0.000000e+000,           !- IR Transmittance",
                          "    9.000000e-001,           !- Front Emissivity",
                          "    9.000000e-001,           !- Back Emissivity",
                          "    0.000000e+000,           !- Top Opening Multiplier",
                          "    0.000000e+000,           !- Bottom Opening Multiplier",
                          "    0.000000e+000,           !- Left Side Opening Multiplier",
                          "    0.000000e+000,           !- Right Side Opening Multiplier",
                          "    5.000000e-002;           !- Front Opening Multiplier",

                          "Construction:ComplexFenestrationState,",
                          "    CFS_Glz_2035,            !- Name",
                          "    LBNLWindow,              !- Basis Type",
                          "    None,                    !- Basis Symmetry Type",
                          "    ThermParam_2035,         !- Window Thermal Model",
                          "    CFS_Glz_2035_Basis,      !- Basis Matrix Name",
                          "    CFS_Glz_2035_TfSol,      !- Solar Optical Complex Front Transmittance Matrix Name",
                          "    CFS_Glz_2035_RbSol,      !- Solar Optical Complex Back Reflectance Matrix Name",
                          "    CFS_Glz_2035_TfSol, ! CFS_Glz_2035_Tfvis,      !- Visible Optical Complex Front Transmittance Matrix Name",
                          "    CFS_Glz_2035_RbSol, ! CFS_Glz_2035_Tbvis,      !- Visible Optical Complex Back Transmittance Matrix Name",
                          "    Shade_45_Layer,          !- Outside Layer Name",
                          "    CFS_Glz_2035_Layer_1_fAbs,  !- Outside Layer Directional Front Absoptance Matrix Name",
                          "    CFS_Glz_2035_Layer_1_bAbs,  !- Outside Layer Directional Back Absoptance Matrix Name",
                          "    Gap_1_Layer,             !- Gap 1 Name",
                          "    ,                        !- CFS Gap 1 Directional Front Absoptance Matrix Name",
                          "    ,                        !- CFS Gap 1 Directional Back Absoptance Matrix Name",
                          "    Glass_5012_Layer,        !- Layer 2 Name",
                          "    CFS_Glz_2035_Layer_2_fAbs,  !- Layer 2 Directional Front Absoptance Matrix Name",
                          "    CFS_Glz_2035_Layer_2_bAbs,  !- Layer 2 Directional Back Absoptance Matrix Name",
                          "    Gap_1_Layer,             !- Gap 2 Name",
                          "    ,                        !- Gap 2 Directional Front Absoptance Matrix Name",
                          "    ,                        !- Gap 2 Directional Back Absoptance Matrix Name",
                          "    Glass_5012_Layer,        !- Layer 3 Name",
                          "    CFS_Glz_2035_Layer_3_fAbs,  !- Layer 3 Directional Front Absoptance Matrix Name",
                          "    CFS_Glz_2035_Layer_3_bAbs;  !- Layer 3 Directional Back Absoptance Matrix Name",

                          "WindowThermalModel:Params,",
                          "    ThermParam_2035,       !- Name",
                          "    ISO15099,                !- standard",
                          "    ISO15099,                !- Thermal Model",
                          "    1,                       !- SDScalar",
                          "    NoDeflection;            !- Deflection Model",

                          "Construction,",
                          "    Windows,                 !- Name",
                          "    SGGDiamant_Layer,        !- Outside Layer",
                          "    Gap_1_W_0_0120,          !- Layer 2",
                          "    SGGDiamant_Layer;        !- Layer 3",

                          "Construction,",
                          "    Wall,                    !- Name",
                          "    Wall-Roof equivalent;    !- Outside Layer",

                          "Construction,",
                          "    Slab,                    !- Name",
                          "    Natural Stone Tile,      !- Outside Layer",
                          "    Concrete Slab,           !- Layer 2",
                          "    XPS;                     !- Layer 3",

                          "Construction,",
                          "    Roof,                    !- Name",
                          "    Wall-Roof equivalent;    !- Outside Layer",

                          "FenestrationSurface:Detailed,",
                          "    GlazingSouth,            !- Name",
                          "    Window,                  !- Surface Type",
                          "    Windows,                 !- Construction Name",
                          "    WallSouthSurf,           !- Building Surface Name",
                          "    ,                        !- Outside Boundary Condition Object",
                          "    0.5,                     !- View Factor to Ground",
                          "    ,                        !- Frame and Divider Name",
                          "    1,                       !- Multiplier",
                          "    4,                       !- Number of Vertices",
                          "    -7.8, -12.65, 5.2,                  !- X,Y,Z  1 {m}",
                          "    -7.8, -12.65, 0.1,                  !- X,Y,Z  2 {m}",
                          "    7.8, -12.65, 0.1,                   !- X,Y,Z  3 {m}",
                          "    7.8, -12.65, 5.2;                   !- X,Y,Z  4 {m}",

                          "FenestrationSurface:Detailed,",
                          "    GlazingWest,             !- Name",
                          "    Window,                  !- Surface Type",
                          "    Windows,                 !- Construction Name",
                          "    WallWestSurf,            !- Building Surface Name",
                          "    ,                        !- Outside Boundary Condition Object",
                          "    0.5,                     !- View Factor to Ground",
                          "    ,                        !- Frame and Divider Name",
                          "    1,                       !- Multiplier",
                          "    4,                       !- Number of Vertices",
                          "    -8, 12.3, 5.2,                      !- X,Y,Z  1 {m}",
                          "    -8, 12.3, 0.1,                      !- X,Y,Z  2 {m}",
                          "    -8, -12.3, 0.1,                     !- X,Y,Z  3 {m}",
                          "    -8, -12.3, 5.2;                     !- X,Y,Z  4 {m}",

                          "FenestrationSurface:Detailed,",
                          "    GlazingRoof,             !- Name",
                          "    Window,                  !- Surface Type",
                          "    Windows,                 !- Construction Name",
                          "    RoofSurf,                !- Building Surface Name",
                          "    ,                        !- Outside Boundary Condition Object",
                          "    0,                       !- View Factor to Ground",
                          "    ,                        !- Frame and Divider Name",
                          "    1,                       !- Multiplier",
                          "    4,                       !- Number of Vertices",
                          "    -7.6, 12, 5.25,                     !- X,Y,Z  1 {m}",
                          "    -7.6, -12, 5.25,                    !- X,Y,Z  2 {m}",
                          "    7.6, -12, 5.25,                     !- X,Y,Z  3 {m}",
                          "    7.6, 12, 5.25;                      !- X,Y,Z  4 {m}",

                          "FenestrationSurface:Detailed,",
                          "    GlazingNorth,            !- Name",
                          "    Window,                  !- Surface Type",
                          "    Windows,                 !- Construction Name",
                          "    WallNorthSurf,           !- Building Surface Name",
                          "    ,                        !- Outside Boundary Condition Object",
                          "    0.5,                     !- View Factor to Ground",
                          "    ,                        !- Frame and Divider Name",
                          "    1,                       !- Multiplier",
                          "    4,                       !- Number of Vertices",
                          "    7.8, 12.65, 5.2,                    !- X,Y,Z  1 {m}",
                          "    7.8, 12.65, 0.1,                    !- X,Y,Z  2 {m}",
                          "    -7.8, 12.65, 0.1,                   !- X,Y,Z  3 {m}",
                          "    -7.8, 12.65, 5.2;                   !- X,Y,Z  4 {m}",

                          "FenestrationSurface:Detailed,",
                          "    GlazingEast,             !- Name",
                          "    Window,                  !- Surface Type",
                          "    CFS_Glz_2035, ! CFS_Glz_65,              !- Construction Name",
                          "    WallEastSurf,            !- Building Surface Name",
                          "    ,                        !- Outside Boundary Condition Object",
                          "    0.5,                     !- View Factor to Ground",
                          "    ,                        !- Frame and Divider Name",
                          "    1,                       !- Multiplier",
                          "    4,                       !- Number of Vertices",
                          "    8, -12.3, 5.2,                      !- X,Y,Z  1 {m}",
                          "    8, -12.3, 0.1,                      !- X,Y,Z  2 {m}",
                          "    8, 12.3, 0.1,                       !- X,Y,Z  3 {m}",
                          "    8, 12.3, 5.2;                       !- X,Y,Z  4 {m}",

                          "BuildingSurface:Detailed,",
                          "    WallNorthSurf,           !- Name",
                          "    Wall,                    !- Surface Type",
                          "    Wall,                    !- Construction Name",
                          "    OFFICE,                  !- Zone Name",
                          "    ,                        !- Space Name",
                          "    Outdoors,                !- Outside Boundary Condition",
                          "    ,                        !- Outside Boundary Condition Object",
                          "    SunExposed,              !- Sun Exposure",
                          "    WindExposed,             !- Wind Exposure",
                          "    0.50,                    !- View Factor to Ground",
                          "    4,                       !- Number of Vertices",
                          "    8.00, 12.65, 5.25,                  !- X,Y,Z  1 {m}",
                          "    8.00, 12.65, 0,                     !- X,Y,Z  2 {m}",
                          "    -8, 12.65, 0,                       !- X,Y,Z  3 {m}",
                          "    -8, 12.65, 5.25;                    !- X,Y,Z  4 {m}",

                          "BuildingSurface:Detailed,",
                          "    WallEastSurf,            !- Name",
                          "    Wall,                    !- Surface Type",
                          "    Wall,                    !- Construction Name",
                          "    OFFICE,                  !- Zone Name",
                          "    ,                        !- Space Name",
                          "    Outdoors,                !- Outside Boundary Condition",
                          "    ,                        !- Outside Boundary Condition Object",
                          "    SunExposed,              !- Sun Exposure",
                          "    WindExposed,             !- Wind Exposure",
                          "    0.50,                    !- View Factor to Ground",
                          "    4,                       !- Number of Vertices",
                          "    8.00, -12.65, 5.25,                 !- X,Y,Z  1 {m}",
                          "    8.00, -12.65, 0,                    !- X,Y,Z  2 {m}",
                          "    8.00, 12.65, 0,                     !- X,Y,Z  3 {m}",
                          "    8.00, 12.65, 5.25;                  !- X,Y,Z  4 {m}",

                          "BuildingSurface:Detailed,",
                          "    WallSouthSurf,           !- Name",
                          "    Wall,                    !- Surface Type",
                          "    Wall,                    !- Construction Name",
                          "    OFFICE,                  !- Zone Name",
                          "    ,                        !- Space Name",
                          "    Outdoors,                !- Outside Boundary Condition",
                          "    ,                        !- Outside Boundary Condition Object",
                          "    SunExposed,              !- Sun Exposure",
                          "    WindExposed,             !- Wind Exposure",
                          "    0.50,                    !- View Factor to Ground",
                          "    4,                       !- Number of Vertices",
                          "    -8, -12.65, 5.25,                   !- X,Y,Z  1 {m}",
                          "    -8, -12.65, 0,                      !- X,Y,Z  2 {m}",
                          "    8.00, -12.65, 0,                    !- X,Y,Z  3 {m}",
                          "    8.00, -12.65, 5.25;                 !- X,Y,Z  4 {m}",

                          "BuildingSurface:Detailed,",
                          "    WallWestSurf,            !- Name",
                          "    Wall,                    !- Surface Type",
                          "    Wall,                    !- Construction Name",
                          "    OFFICE,                  !- Zone Name",
                          "    ,                        !- Space Name",
                          "    Outdoors,                !- Outside Boundary Condition",
                          "    ,                        !- Outside Boundary Condition Object",
                          "    SunExposed,              !- Sun Exposure",
                          "    WindExposed,             !- Wind Exposure",
                          "    0.50,                    !- View Factor to Ground",
                          "    4,                       !- Number of Vertices",
                          "    -8, 12.65, 5.25,                    !- X,Y,Z  1 {m}",
                          "    -8, 12.65, 0,                       !- X,Y,Z  2 {m}",
                          "    -8, -12.65, 0,                      !- X,Y,Z  3 {m}",
                          "    -8, -12.65, 5.25;                   !- X,Y,Z  4 {m}",

                          "BuildingSurface:Detailed,",
                          "    FloorSurf,               !- Name",
                          "    Floor,                   !- Surface Type",
                          "    Slab,                    !- Construction Name",
                          "    OFFICE,                  !- Zone Name",
                          "    ,                        !- Space Name",
                          "    Ground,                  !- Outside Boundary Condition",
                          "    ,                        !- Outside Boundary Condition Object",
                          "    NoSun,                   !- Sun Exposure",
                          "    NoWind,                  !- Wind Exposure",
                          "    0,                       !- View Factor to Ground",
                          "    4,                       !- Number of Vertices",
                          "    -8, -12.65, 0,                      !- X,Y,Z  1 {m}",
                          "    -8, 12.65, 0,                       !- X,Y,Z  2 {m}",
                          "    8.00, 12.65, 0,                     !- X,Y,Z  3 {m}",
                          "    8.00, -12.65, 0;                    !- X,Y,Z  4 {m}",

                          "BuildingSurface:Detailed,",
                          "    RoofSurf,                !- Name",
                          "    Roof,                    !- Surface Type",
                          "    Roof,                    !- Construction Name",
                          "    OFFICE,                  !- Zone Name",
                          "    ,                        !- Space Name",
                          "    Outdoors,                !- Outside Boundary Condition",
                          "    ,                        !- Outside Boundary Condition Object",
                          "    SunExposed,              !- Sun Exposure",
                          "    WindExposed,             !- Wind Exposure",
                          "    0,                       !- View Factor to Ground",
                          "    4,                       !- Number of Vertices",
                          "    -8, 12.65, 5.25,                    !- X,Y,Z  1 {m}",
                          "    -8, -12.65, 5.25,                   !- X,Y,Z  2 {m}",
                          "    8.00, -12.65, 5.25,                 !- X,Y,Z  3 {m}",
                          "    8.00, 12.65, 5.25;                  !- X,Y,Z  4 {m}",

                          "Zone,",
                          "    Office, !-Name",
                          "    0,                       !- Direction of Relative North {deg}",
                          "    0,                       !- X Origin {m}",
                          "    0,                       !- Y Origin {m}",
                          "    0,                       !- Z Origin {m}",
                          "    1,                       !- Type",
                          "    1,                       !- Multiplier",
                          "    5.25,                    !- Ceiling Height {m}",
                          "    autocalculate, !-Volume{m3}",
                          "    autocalculate; !-Floor Area{m2}",
                          //"    , !-Zone Inside Convection Algorithm"
                          //"    ,                        !- Zone Outside Convection Algorithm",
                          //"    Yes;                     !- Part of Total Floor Area",

                          "Matrix:TwoDimension,",
                          "    CFS_Glz_2035_Basis,      !- Name",
                          "    5,                       !- Number of Rows",
                          "    2,                       !- Number of Columns",
                          "    0.00000,                 !- Value 1",
                          "    1.00000,                 !- Value 2",
                          "    18.00000,                !- Value 3",
                          "    8.00000,                 !- Value 4",
                          "    36.00000,                !- <none>",
                          "    12.00000,                !- <none>",
                          "    54.00000,                !- <none>",
                          "    12.00000,                !- <none>",
                          "    76.50000,                !- <none>",
                          "    8.00000;                 !- <none>",

                          "Matrix:TwoDimension,",
                          "    CFS_Glz_2035_Layer_1_fAbs,  !- Name",
                          "    1,                       !- Number of Rows",
                          "    41,                      !- Number of Columns",
                          "    0.02195,                 !- Value 1",
                          "    0.19134,                 !- Value 2",
                          "    0.23199,                 !- Value 3",
                          "    0.19134,                 !- Value 4",
                          "    0.23199,                 !- <none>",
                          "    0.19134,                 !- <none>",
                          "    0.23199,                 !- <none>",
                          "    0.19134,                 !- <none>",
                          "    0.23199,                 !- <none>",
                          "    0.38380,                 !- <none>",
                          "    0.40061,                 !- <none>",
                          "    0.40061,                 !- <none>",
                          "    0.38380,                 !- <none>",
                          "    0.40061,                 !- <none>",
                          "    0.40061,                 !- <none>",
                          "    0.38380,                 !- <none>",
                          "    0.40061,                 !- <none>",
                          "    0.40061,                 !- <none>",
                          "    0.38380,                 !- <none>",
                          "    0.40061,                 !- <none>",
                          "    0.40061,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280,                 !- <none>",
                          "    0.50280;                 !- <none>",

                          "Matrix:TwoDimension,",
                          "    CFS_Glz_2035_Layer_1_bAbs,  !- Name",
                          "    1,                       !- Number of Rows",
                          "    41,                      !- Number of Columns",
                          "    0.01301,                 !- Value 1",
                          "    0.11683,                 !- Value 2",
                          "    0.14300,                 !- Value 3",
                          "    0.11683,                 !- Value 4",
                          "    0.14300,                 !- <none>",
                          "    0.11683,                 !- <none>",
                          "    0.14300,                 !- <none>",
                          "    0.11683,                 !- <none>",
                          "    0.14300,                 !- <none>",
                          "    0.23818,                 !- <none>",
                          "    0.24978,                 !- <none>",
                          "    0.24978,                 !- <none>",
                          "    0.23818,                 !- <none>",
                          "    0.24978,                 !- <none>",
                          "    0.24978,                 !- <none>",
                          "    0.23818,                 !- <none>",
                          "    0.24978,                 !- <none>",
                          "    0.24978,                 !- <none>",
                          "    0.23818,                 !- <none>",
                          "    0.24978,                 !- <none>",
                          "    0.24978,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.29103,                 !- <none>",
                          "    0.13400,                 !- <none>",
                          "    0.13400,                 !- <none>",
                          "    0.13400,                 !- <none>",
                          "    0.13400,                 !- <none>",
                          "    0.13400,                 !- <none>",
                          "    0.13400,                 !- <none>",
                          "    0.13400,                 !- <none>",
                          "    0.13400;                 !- <none>",

                          "Matrix:TwoDimension,",
                          "    CFS_Glz_2035_Layer_2_fAbs,  !- Name",
                          "    1,                       !- Number of Rows",
                          "    41,                      !- Number of Columns",
                          "    0.16030,                 !- Value 1",
                          "    0.11213,                 !- Value 2",
                          "    0.09899,                 !- Value 3",
                          "    0.11213,                 !- Value 4",
                          "    0.09899,                 !- <none>",
                          "    0.11213,                 !- <none>",
                          "    0.09899,                 !- <none>",
                          "    0.11213,                 !- <none>",
                          "    0.09899,                 !- <none>",
                          "    0.04884,                 !- <none>",
                          "    0.04225,                 !- <none>",
                          "    0.04225,                 !- <none>",
                          "    0.04884,                 !- <none>",
                          "    0.04225,                 !- <none>",
                          "    0.04225,                 !- <none>",
                          "    0.04884,                 !- <none>",
                          "    0.04225,                 !- <none>",
                          "    0.04225,                 !- <none>",
                          "    0.04884,                 !- <none>",
                          "    0.04225,                 !- <none>",
                          "    0.04225,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000;                 !- <none>",

                          "Matrix:TwoDimension,",
                          "    CFS_Glz_2035_Layer_2_bAbs,  !- Name",
                          "    1,                       !- Number of Rows",
                          "    41,                      !- Number of Columns",
                          "    0.11216,                 !- Value 1",
                          "    0.12942,                 !- Value 2",
                          "    0.13342,                 !- Value 3",
                          "    0.12942,                 !- Value 4",
                          "    0.13342,                 !- <none>",
                          "    0.12942,                 !- <none>",
                          "    0.13342,                 !- <none>",
                          "    0.12942,                 !- <none>",
                          "    0.13342,                 !- <none>",
                          "    0.15094,                 !- <none>",
                          "    0.15270,                 !- <none>",
                          "    0.15270,                 !- <none>",
                          "    0.15094,                 !- <none>",
                          "    0.15270,                 !- <none>",
                          "    0.15270,                 !- <none>",
                          "    0.15094,                 !- <none>",
                          "    0.15270,                 !- <none>",
                          "    0.15270,                 !- <none>",
                          "    0.15094,                 !- <none>",
                          "    0.15270,                 !- <none>",
                          "    0.15270,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.15865,                 !- <none>",
                          "    0.09846,                 !- <none>",
                          "    0.09846,                 !- <none>",
                          "    0.09846,                 !- <none>",
                          "    0.09846,                 !- <none>",
                          "    0.09846,                 !- <none>",
                          "    0.09846,                 !- <none>",
                          "    0.09846,                 !- <none>",
                          "    0.09846;                 !- <none>",

                          "Matrix:TwoDimension,",
                          "    CFS_Glz_2035_Layer_3_fAbs,  !- Name",
                          "    1,                       !- Number of Rows",
                          "    41,                      !- Number of Columns",
                          "    0.10611,                 !- Value 1",
                          "    0.07376,                 !- Value 2",
                          "    0.06509,                 !- Value 3",
                          "    0.07376,                 !- Value 4",
                          "    0.06509,                 !- <none>",
                          "    0.07376,                 !- <none>",
                          "    0.06509,                 !- <none>",
                          "    0.07376,                 !- <none>",
                          "    0.06509,                 !- <none>",
                          "    0.03143,                 !- <none>",
                          "    0.02719,                 !- <none>",
                          "    0.02719,                 !- <none>",
                          "    0.03143,                 !- <none>",
                          "    0.02719,                 !- <none>",
                          "    0.02719,                 !- <none>",
                          "    0.03143,                 !- <none>",
                          "    0.02719,                 !- <none>",
                          "    0.02719,                 !- <none>",
                          "    0.03143,                 !- <none>",
                          "    0.02719,                 !- <none>",
                          "    0.02719,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000;                 !- <none>",

                          "Matrix:TwoDimension,",
                          "    CFS_Glz_2035_Layer_3_bAbs,  !- Name",
                          "    1,                       !- Number of Rows",
                          "    41,                      !- Number of Columns",
                          "    0.16759,                 !- Value 1",
                          "    0.18012,                 !- Value 2",
                          "    0.18254,                 !- Value 3",
                          "    0.18012,                 !- Value 4",
                          "    0.18254,                 !- <none>",
                          "    0.18012,                 !- <none>",
                          "    0.18254,                 !- <none>",
                          "    0.18012,                 !- <none>",
                          "    0.18254,                 !- <none>",
                          "    0.19996,                 !- <none>",
                          "    0.20102,                 !- <none>",
                          "    0.20102,                 !- <none>",
                          "    0.19996,                 !- <none>",
                          "    0.20102,                 !- <none>",
                          "    0.20102,                 !- <none>",
                          "    0.19996,                 !- <none>",
                          "    0.20102,                 !- <none>",
                          "    0.20102,                 !- <none>",
                          "    0.19996,                 !- <none>",
                          "    0.20102,                 !- <none>",
                          "    0.20102,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21891,                 !- <none>",
                          "    0.21799,                 !- <none>",
                          "    0.21799,                 !- <none>",
                          "    0.21799,                 !- <none>",
                          "    0.21799,                 !- <none>",
                          "    0.21799,                 !- <none>",
                          "    0.21799,                 !- <none>",
                          "    0.21799,                 !- <none>",
                          "    0.21799;                 !- <none>",

                          "Matrix:TwoDimension,",
                          "    CFS_Glz_2035_TfSol,      !- Name",
                          "    41,                      !- Number of Rows",
                          "    41,                      !- Number of Columns",
                          "    7.57782,                 !- Value 1",
                          "    0.00303,                 !- Value 2",
                          "    0.00326,                 !- Value 3",
                          "    0.00303,                 !- Value 4",
                          "    0.00326,                 !- <none>",
                          "    0.00303,                 !- <none>",
                          "    0.00326,                 !- <none>",
                          "    0.00303,                 !- <none>",
                          "    0.00326,                 !- <none>",
                          "    0.00269,                 !- <none>",
                          "    0.00244,                 !- <none>",
                          "    0.00244,                 !- <none>",
                          "    0.00269,                 !- <none>",
                          "    0.00244,                 !- <none>",
                          "    0.00244,                 !- <none>",
                          "    0.00269,                 !- <none>",
                          "    0.00244,                 !- <none>",
                          "    0.00244,                 !- <none>",
                          "    0.00269,                 !- <none>",
                          "    0.00244,                 !- <none>",
                          "    0.00244,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00049,                 !- <none>",
                          "    5.47818,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00049,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    4.81498,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00049,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    5.47818,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00049,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    4.81498,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00049,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    5.47818,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00049,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    4.81498,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00049,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    5.47818,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00049,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    0.00324,                 !- <none>",
                          "    0.00301,                 !- <none>",
                          "    4.81498,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00268,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00242,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    1.99853,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    1.72559,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    1.72559,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    1.99853,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    1.72559,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    1.72559,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    1.99853,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    1.72559,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    1.72559,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    1.99853,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    1.72559,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00048,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00293,                 !- <none>",
                          "    0.00315,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00261,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    1.72559,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00044,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.00286,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00236,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00214,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00020,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00020,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00020,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00020,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00020,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00020,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00020,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00020,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00125,                 !- <none>",
                          "    0.00134,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00111,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00100,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000,                 !- <none>",
                          "    0.00000;                 !- <none>",

                          "Matrix:TwoDimension,",
                          "    CFS_Glz_2035_RbSol,      !- Name",
                          "    41,                      !- Number of Rows",
                          "    41,                      !- Number of Columns",
                          "    1.52930,                 !- Value 1",
                          "    0.02403,                 !- Value 2",
                          "    0.02941,                 !- Value 3",
                          "    0.02403,                 !- Value 4",
                          "    0.02941,                 !- <none>",
                          "    0.02403,                 !- <none>",
                          "    0.02941,                 !- <none>",
                          "    0.02403,                 !- <none>",
                          "    0.02941,                 !- <none>",
                          "    0.04915,                 !- <none>",
                          "    0.05155,                 !- <none>",
                          "    0.05155,                 !- <none>",
                          "    0.04915,                 !- <none>",
                          "    0.05155,                 !- <none>",
                          "    0.05155,                 !- <none>",
                          "    0.04915,                 !- <none>",
                          "    0.05155,                 !- <none>",
                          "    0.05155,                 !- <none>",
                          "    0.04915,                 !- <none>",
                          "    0.05155,                 !- <none>",
                          "    0.05155,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.06040,                 !- <none>",
                          "    0.02830,                 !- <none>",
                          "    0.02830,                 !- <none>",
                          "    0.02830,                 !- <none>",
                          "    0.02830,                 !- <none>",
                          "    0.02830,                 !- <none>",
                          "    0.02830,                 !- <none>",
                          "    0.02830,                 !- <none>",
                          "    0.02830,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    1.66708,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    1.67243,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    1.66708,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    1.67243,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    1.66708,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    1.67243,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    1.66708,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.00266,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    0.02924,                 !- <none>",
                          "    0.02389,                 !- <none>",
                          "    1.67243,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.04887,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.05125,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.06006,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.02816,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    1.64028,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    1.64260,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    1.64260,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    1.64028,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    1.64260,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    1.64260,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    1.64028,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    1.64260,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    1.64260,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    1.64028,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    1.64260,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00259,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.02328,                 !- <none>",
                          "    0.02849,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    0.04763,                 !- <none>",
                          "    0.04995,                 !- <none>",
                          "    1.64260,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.05856,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.02748,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00235,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.02109,                 !- <none>",
                          "    0.02581,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04317,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.04527,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    0.05310,                 !- <none>",
                          "    2.20579,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.00110,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    5.83934,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.00110,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    5.83934,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.00110,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    5.83934,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.00110,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    5.83934,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.00110,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    5.83934,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.00110,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    5.83934,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.00110,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    5.83934,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.00110,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.00989,                 !- <none>",
                          "    0.01210,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02026,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02125,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.02497,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    0.01181,                 !- <none>",
                          "    5.83934;                 !- <none>",

                          "MaterialProperty:GlazingSpectralData,",
                          "    SGGDiamant_SpecDat,                                              !- Name",
                          "    0.300000, 0.173000, 0.048000, 0.046000,                          !- Back Reflectance 1",
                          "    0.305000, 0.274000, 0.053000, 0.049000,                          !- Back Reflectance 2",
                          "    0.310000, 0.393000, 0.054000, 0.054000,                          !- Back Reflectance 3",
                          "    0.315000, 0.508000, 0.061000, 0.060000,                          !- Back Reflectance 4",
                          "    0.320000, 0.611000, 0.065000, 0.066000,                          !- Back Reflectance 5",
                          "    0.325000, 0.694000, 0.071000, 0.073000,                          !- N24  ",
                          "    0.330000, 0.766000, 0.075000, 0.076000,                          !- N28  ",
                          "    0.335000, 0.817000, 0.078000, 0.080000,                          !- N32  ",
                          "    0.340000, 0.852000, 0.087000, 0.084000,                          !- N36  ",
                          "    0.345000, 0.870000, 0.082000, 0.086000,                          !- N40  ",
                          "    0.350000, 0.888000, 0.086000, 0.086000,                          !- N44  ",
                          "    0.355000, 0.896000, 0.086000, 0.086000,                          !- N48  ",
                          "    0.360000, 0.899000, 0.088000, 0.086000,                          !- N52  ",
                          "    0.365000, 0.900000, 0.086000, 0.086000,                          !- N56  ",
                          "    0.370000, 0.903000, 0.090000, 0.086000,                          !- N60  ",
                          "    0.375000, 0.897000, 0.085000, 0.085000,                          !- N64  ",
                          "    0.380000, 0.906000, 0.086000, 0.086000,                          !- N68  ",
                          "    0.385000, 0.906000, 0.086000, 0.085000,                          !- N72  ",
                          "    0.390000, 0.905000, 0.084000, 0.085000,                          !- N76  ",
                          "    0.395000, 0.908000, 0.085000, 0.086000,                          !- N80  ",
                          "    0.400000, 0.910000, 0.085000, 0.086000,                          !- N84  ",
                          "    0.405000, 0.911000, 0.085000, 0.087000,                          !- N88  ",
                          "    0.410000, 0.910000, 0.085000, 0.086000,                          !- N92  ",
                          "    0.415000, 0.910000, 0.084000, 0.084000,                          !- N96  ",
                          "    0.420000, 0.911000, 0.086000, 0.084000,                          !- N100 ",
                          "    0.425000, 0.910000, 0.084000, 0.084000,                          !- N104 ",
                          "    0.430000, 0.911000, 0.085000, 0.085000,                          !- N108 ",
                          "    0.435000, 0.911000, 0.085000, 0.084000,                          !- N112 ",
                          "    0.440000, 0.912000, 0.085000, 0.084000,                          !- N116 ",
                          "    0.445000, 0.910000, 0.084000, 0.083000,                          !- N120 ",
                          "    0.450000, 0.910000, 0.085000, 0.083000,                          !- N124 ",
                          "    0.455000, 0.910000, 0.084000, 0.084000,                          !- N128 ",
                          "    0.460000, 0.911000, 0.084000, 0.084000,                          !- N132 ",
                          "    0.465000, 0.911000, 0.084000, 0.084000,                          !- N136 ",
                          "    0.470000, 0.911000, 0.084000, 0.084000,                          !- N140 ",
                          "    0.475000, 0.912000, 0.084000, 0.083000,                          !- N144 ",
                          "    0.480000, 0.913000, 0.084000, 0.084000,                          !- N148 ",
                          "    0.485000, 0.912000, 0.084000, 0.083000,                          !- N152 ",
                          "    0.490000, 0.911000, 0.083000, 0.083000,                          !- N156 ",
                          "    0.495000, 0.911000, 0.083000, 0.082000,                          !- N160 ",
                          "    0.500000, 0.912000, 0.084000, 0.083000,                          !- N164 ",
                          "    0.505000, 0.912000, 0.083000, 0.082000,                          !- N168 ",
                          "    0.510000, 0.912000, 0.084000, 0.083000,                          !- N172 ",
                          "    0.515000, 0.912000, 0.082000, 0.082000,                          !- N176 ",
                          "    0.520000, 0.912000, 0.083000, 0.082000,                          !- N180 ",
                          "    0.525000, 0.912000, 0.082000, 0.082000,                          !- N184 ",
                          "    0.530000, 0.911000, 0.082000, 0.082000,                          !- N188 ",
                          "    0.535000, 0.911000, 0.083000, 0.082000,                          !- N192 ",
                          "    0.540000, 0.911000, 0.082000, 0.082000,                          !- N196 ",
                          "    0.545000, 0.910000, 0.082000, 0.082000,                          !- N200 ",
                          "    0.550000, 0.910000, 0.082000, 0.082000,                          !- N204 ",
                          "    0.555000, 0.910000, 0.082000, 0.081000,                          !- N208 ",
                          "    0.560000, 0.909000, 0.082000, 0.081000,                          !- N212 ",
                          "    0.565000, 0.910000, 0.082000, 0.081000,                          !- N216 ",
                          "    0.570000, 0.909000, 0.082000, 0.081000,                          !- N220 ",
                          "    0.575000, 0.908000, 0.082000, 0.081000,                          !- N224 ",
                          "    0.580000, 0.909000, 0.082000, 0.082000,                          !- N228 ",
                          "    0.585000, 0.908000, 0.083000, 0.080000,                          !- N232 ",
                          "    0.590000, 0.907000, 0.082000, 0.080000,                          !- N236 ",
                          "    0.595000, 0.906000, 0.081000, 0.081000,                          !- N240 ",
                          "    0.600000, 0.906000, 0.081000, 0.080000,                          !- N244 ",
                          "    0.605000, 0.906000, 0.082000, 0.080000,                          !- N248 ",
                          "    0.610000, 0.905000, 0.080000, 0.080000,                          !- N252 ",
                          "    0.615000, 0.904000, 0.082000, 0.080000,                          !- N256 ",
                          "    0.620000, 0.901000, 0.080000, 0.080000,                          !- N260 ",
                          "    0.625000, 0.902000, 0.081000, 0.080000,                          !- N264 ",
                          "    0.630000, 0.902000, 0.080000, 0.079000,                          !- N268 ",
                          "    0.635000, 0.901000, 0.080000, 0.080000,                          !- N272 ",
                          "    0.640000, 0.901000, 0.080000, 0.080000,                          !- N276 ",
                          "    0.645000, 0.900000, 0.080000, 0.079000,                          !- N280 ",
                          "    0.650000, 0.899000, 0.080000, 0.080000,                          !- N284 ",
                          "    0.655000, 0.900000, 0.081000, 0.080000,                          !- N288 ",
                          "    0.660000, 0.898000, 0.080000, 0.079000,                          !- N292 ",
                          "    0.665000, 0.899000, 0.080000, 0.079000,                          !- N296 ",
                          "    0.670000, 0.900000, 0.080000, 0.079000,                          !- N300 ",
                          "    0.675000, 0.898000, 0.079000, 0.080000,                          !- N304 ",
                          "    0.680000, 0.898000, 0.079000, 0.078000,                          !- N308 ",
                          "    0.685000, 0.897000, 0.079000, 0.080000,                          !- N312 ",
                          "    0.690000, 0.897000, 0.078000, 0.080000,                          !- N316 ",
                          "    0.695000, 0.898000, 0.079000, 0.079000,                          !- N320 ",
                          "    0.700000, 0.897000, 0.080000, 0.078000,                          !- N324 ",
                          "    0.705000, 0.896000, 0.080000, 0.078000,                          !- N328 ",
                          "    0.710000, 0.896000, 0.080000, 0.079000,                          !- N332 ",
                          "    0.715000, 0.895000, 0.079000, 0.079000,                          !- N336 ",
                          "    0.720000, 0.894000, 0.079000, 0.080000,                          !- N340 ",
                          "    0.725000, 0.894000, 0.080000, 0.079000,                          !- N344 ",
                          "    0.730000, 0.893000, 0.079000, 0.078000,                          !- N348 ",
                          "    0.735000, 0.890000, 0.078000, 0.078000,                          !- N352 ",
                          "    0.740000, 0.889000, 0.078000, 0.077000,                          !- N356 ",
                          "    0.745000, 0.887000, 0.078000, 0.078000,                          !- N360 ",
                          "    0.750000, 0.887000, 0.080000, 0.078000,                          !- N364 ",
                          "    0.755000, 0.884000, 0.079000, 0.077000,                          !- N368 ",
                          "    0.760000, 0.885000, 0.080000, 0.078000,                          !- N372 ",
                          "    0.765000, 0.885000, 0.079000, 0.078000,                          !- N376 ",
                          "    0.770000, 0.882000, 0.077000, 0.079000,                          !- N380 ",
                          "    0.775000, 0.882000, 0.079000, 0.076000,                          !- N384 ",
                          "    0.780000, 0.878000, 0.079000, 0.077000,                          !- N388 ",
                          "    0.785000, 0.881000, 0.078000, 0.076000,                          !- N392 ",
                          "    0.790000, 0.881000, 0.078000, 0.076000,                          !- N396 ",
                          "    0.795000, 0.886000, 0.079000, 0.077000,                          !- N400 ",
                          "    0.800000, 0.888000, 0.077000, 0.079000,                          !- N404 ",
                          "    0.805000, 0.888000, 0.075000, 0.077000,                          !- N408 ",
                          "    0.810000, 0.885000, 0.078000, 0.077000,                          !- N412 ",
                          "    0.815000, 0.884000, 0.077000, 0.079000,                          !- N416 ",
                          "    0.820000, 0.886000, 0.081000, 0.078000,                          !- N420 ",
                          "    0.825000, 0.884000, 0.076000, 0.076000,                          !- N424 ",
                          "    0.830000, 0.883000, 0.078000, 0.077000,                          !- N428 ",
                          "    0.835000, 0.883000, 0.079000, 0.076000,                          !- N432 ",
                          "    0.840000, 0.882000, 0.078000, 0.073000,                          !- N436 ",
                          "    0.845000, 0.881000, 0.074000, 0.076000,                          !- N440 ",
                          "    0.850000, 0.880000, 0.075000, 0.074000,                          !- N444 ",
                          "    0.855000, 0.876000, 0.080000, 0.068000,                          !- N448 ",
                          "    0.860000, 0.882000, 0.086000, 0.076000,                          !- N452 ",
                          "    0.865000, 0.878000, 0.078000, 0.082000,                          !- N456 ",
                          "    0.870000, 0.870000, 0.068000, 0.075000,                          !- N460 ",
                          "    0.875000, 0.872000, 0.066000, 0.079000,                          !- N464 ",
                          "    0.880000, 0.870000, 0.075000, 0.077000,                          !- N468 ",
                          "    0.885000, 0.876000, 0.082000, 0.075000,                          !- N472 ",
                          "    0.890000, 0.871000, 0.072000, 0.072000,                          !- N476 ",
                          "    0.895000, 0.875000, 0.080000, 0.078000,                          !- N480 ",
                          "    0.900000, 0.871000, 0.079000, 0.078000,                          !- N484 ",
                          "    0.905000, 0.872000, 0.073000, 0.076000,                          !- N488 ",
                          "    0.910000, 0.867000, 0.073000, 0.076000,                          !- N492 ",
                          "    0.915000, 0.866000, 0.077000, 0.077000,                          !- N496 ",
                          "    0.920000, 0.866000, 0.073000, 0.075000,                          !- N500 ",
                          "    0.925000, 0.868000, 0.074000, 0.076000,                          !- N504 ",
                          "    0.930000, 0.868000, 0.077000, 0.076000,                          !- N508 ",
                          "    0.935000, 0.869000, 0.076000, 0.076000,                          !- N512 ",
                          "    0.940000, 0.868000, 0.077000, 0.075000,                          !- N516 ",
                          "    0.945000, 0.868000, 0.077000, 0.074000,                          !- N520 ",
                          "    0.950000, 0.867000, 0.076000, 0.075000,                          !- N524 ",
                          "    0.955000, 0.868000, 0.076000, 0.076000,                          !- N528 ",
                          "    0.960000, 0.867000, 0.077000, 0.077000,                          !- N532 ",
                          "    0.965000, 0.867000, 0.077000, 0.076000,                          !- N536 ",
                          "    0.970000, 0.867000, 0.077000, 0.076000,                          !- N540 ",
                          "    0.975000, 0.865000, 0.075000, 0.075000,                          !- N544 ",
                          "    0.980000, 0.867000, 0.076000, 0.075000,                          !- N548 ",
                          "    0.985000, 0.866000, 0.077000, 0.076000,                          !- N552 ",
                          "    0.990000, 0.865000, 0.076000, 0.075000,                          !- N556 ",
                          "    0.995000, 0.865000, 0.076000, 0.075000,                          !- N560 ",
                          "    1.000000, 0.866000, 0.076000, 0.075000,                          !- N564 ",
                          "    1.005000, 0.866000, 0.076000, 0.075000,                          !- N568 ",
                          "    1.010000, 0.865000, 0.076000, 0.075000,                          !- N572 ",
                          "    1.015000, 0.865000, 0.075000, 0.076000,                          !- N576 ",
                          "    1.020000, 0.866000, 0.077000, 0.076000,                          !- N580 ",
                          "    1.025000, 0.866000, 0.076000, 0.076000,                          !- N584 ",
                          "    1.030000, 0.866000, 0.076000, 0.075000,                          !- N588 ",
                          "    1.035000, 0.866000, 0.076000, 0.075000,                          !- N592 ",
                          "    1.040000, 0.866000, 0.076000, 0.075000,                          !- N596 ",
                          "    1.045000, 0.866000, 0.076000, 0.076000,                          !- N600 ",
                          "    1.050000, 0.866000, 0.075000, 0.076000,                          !- N604 ",
                          "    1.055000, 0.866000, 0.076000, 0.076000,                          !- N608 ",
                          "    1.060000, 0.867000, 0.077000, 0.076000,                          !- N612 ",
                          "    1.065000, 0.867000, 0.076000, 0.076000,                          !- N616 ",
                          "    1.070000, 0.867000, 0.077000, 0.076000,                          !- N620 ",
                          "    1.075000, 0.867000, 0.075000, 0.076000,                          !- N624 ",
                          "    1.080000, 0.865000, 0.075000, 0.076000,                          !- N628 ",
                          "    1.085000, 0.866000, 0.076000, 0.075000,                          !- N632 ",
                          "    1.090000, 0.866000, 0.076000, 0.076000,                          !- N636 ",
                          "    1.095000, 0.867000, 0.076000, 0.075000,                          !- N640 ",
                          "    1.100000, 0.867000, 0.076000, 0.075000,                          !- N644 ",
                          "    1.105000, 0.867000, 0.076000, 0.076000,                          !- N648 ",
                          "    1.110000, 0.866000, 0.075000, 0.076000,                          !- N652 ",
                          "    1.115000, 0.865000, 0.075000, 0.075000,                          !- N656 ",
                          "    1.120000, 0.866000, 0.076000, 0.076000,                          !- N660 ",
                          "    1.125000, 0.867000, 0.076000, 0.076000,                          !- N664 ",
                          "    1.130000, 0.866000, 0.077000, 0.076000,                          !- N668 ",
                          "    1.135000, 0.867000, 0.076000, 0.076000,                          !- N672 ",
                          "    1.140000, 0.866000, 0.076000, 0.075000,                          !- N676 ",
                          "    1.145000, 0.867000, 0.076000, 0.075000,                          !- N680 ",
                          "    1.150000, 0.867000, 0.076000, 0.074000,                          !- N684 ",
                          "    1.155000, 0.867000, 0.075000, 0.075000,                          !- N688 ",
                          "    1.160000, 0.867000, 0.076000, 0.075000,                          !- N692 ",
                          "    1.165000, 0.866000, 0.075000, 0.075000,                          !- N696 ",
                          "    1.170000, 0.867000, 0.075000, 0.075000,                          !- N700 ",
                          "    1.175000, 0.867000, 0.075000, 0.075000,                          !- N704 ",
                          "    1.180000, 0.866000, 0.075000, 0.075000,                          !- N708 ",
                          "    1.185000, 0.867000, 0.076000, 0.075000,                          !- N712 ",
                          "    1.190000, 0.868000, 0.076000, 0.075000,                          !- N716 ",
                          "    1.195000, 0.868000, 0.075000, 0.076000,                          !- N720 ",
                          "    1.200000, 0.868000, 0.076000, 0.076000,                          !- N724 ",
                          "    1.205000, 0.869000, 0.076000, 0.075000,                          !- N728 ",
                          "    1.210000, 0.868000, 0.075000, 0.076000,                          !- N732 ",
                          "    1.215000, 0.868000, 0.076000, 0.077000,                          !- N736 ",
                          "    1.220000, 0.868000, 0.076000, 0.076000,                          !- N740 ",
                          "    1.225000, 0.868000, 0.076000, 0.075000,                          !- N744 ",
                          "    1.230000, 0.868000, 0.076000, 0.076000,                          !- N748 ",
                          "    1.235000, 0.867000, 0.075000, 0.076000,                          !- N752 ",
                          "    1.240000, 0.868000, 0.075000, 0.075000,                          !- N756 ",
                          "    1.245000, 0.868000, 0.076000, 0.075000,                          !- N760 ",
                          "    1.250000, 0.868000, 0.075000, 0.075000,                          !- N764 ",
                          "    1.255000, 0.868000, 0.075000, 0.075000,                          !- N768 ",
                          "    1.260000, 0.869000, 0.075000, 0.075000,                          !- N772 ",
                          "    1.265000, 0.870000, 0.076000, 0.075000,                          !- N776 ",
                          "    1.270000, 0.871000, 0.076000, 0.075000,                          !- N780 ",
                          "    1.275000, 0.870000, 0.075000, 0.075000,                          !- N784 ",
                          "    1.280000, 0.871000, 0.076000, 0.076000,                          !- N788 ",
                          "    1.285000, 0.872000, 0.075000, 0.076000,                          !- N792 ",
                          "    1.290000, 0.873000, 0.076000, 0.076000,                          !- N796 ",
                          "    1.295000, 0.874000, 0.076000, 0.075000,                          !- N800 ",
                          "    1.300000, 0.874000, 0.076000, 0.076000,                          !- N804 ",
                          "    1.305000, 0.875000, 0.076000, 0.076000,                          !- N808 ",
                          "    1.310000, 0.875000, 0.076000, 0.075000,                          !- N812 ",
                          "    1.315000, 0.875000, 0.076000, 0.076000,                          !- N816 ",
                          "    1.320000, 0.875000, 0.076000, 0.076000,                          !- N820 ",
                          "    1.325000, 0.875000, 0.076000, 0.075000,                          !- N824 ",
                          "    1.330000, 0.876000, 0.076000, 0.075000,                          !- N828 ",
                          "    1.335000, 0.876000, 0.075000, 0.075000,                          !- N832 ",
                          "    1.340000, 0.877000, 0.075000, 0.075000,                          !- N836 ",
                          "    1.345000, 0.878000, 0.076000, 0.075000,                          !- N840 ",
                          "    1.350000, 0.878000, 0.077000, 0.076000,                          !- N844 ",
                          "    1.355000, 0.878000, 0.076000, 0.075000,                          !- N848 ",
                          "    1.360000, 0.878000, 0.076000, 0.075000,                          !- N852 ",
                          "    1.365000, 0.878000, 0.075000, 0.076000,                          !- N856 ",
                          "    1.370000, 0.877000, 0.076000, 0.076000,                          !- N860 ",
                          "    1.375000, 0.877000, 0.076000, 0.076000,                          !- N864 ",
                          "    1.380000, 0.878000, 0.075000, 0.076000,                          !- N868 ",
                          "    1.385000, 0.878000, 0.075000, 0.076000,                          !- N872 ",
                          "    1.390000, 0.878000, 0.075000, 0.076000,                          !- N876 ",
                          "    1.395000, 0.878000, 0.076000, 0.075000,                          !- N880 ",
                          "    1.400000, 0.879000, 0.076000, 0.076000,                          !- N884 ",
                          "    1.405000, 0.879000, 0.076000, 0.076000,                          !- N888 ",
                          "    1.410000, 0.879000, 0.075000, 0.076000,                          !- N892 ",
                          "    1.415000, 0.880000, 0.075000, 0.076000,                          !- N896 ",
                          "    1.420000, 0.881000, 0.076000, 0.076000,                          !- N900 ",
                          "    1.425000, 0.882000, 0.076000, 0.075000,                          !- N904 ",
                          "    1.430000, 0.883000, 0.077000, 0.075000,                          !- N908 ",
                          "    1.435000, 0.883000, 0.076000, 0.075000,                          !- N912 ",
                          "    1.440000, 0.884000, 0.076000, 0.075000,                          !- N916 ",
                          "    1.445000, 0.885000, 0.076000, 0.076000,                          !- N920 ",
                          "    1.450000, 0.886000, 0.076000, 0.076000,                          !- N924 ",
                          "    1.455000, 0.886000, 0.076000, 0.076000,                          !- N928 ",
                          "    1.460000, 0.886000, 0.076000, 0.077000,                          !- N932 ",
                          "    1.465000, 0.887000, 0.076000, 0.076000,                          !- N936 ",
                          "    1.470000, 0.886000, 0.076000, 0.076000,                          !- N940 ",
                          "    1.475000, 0.887000, 0.077000, 0.076000,                          !- N944 ",
                          "    1.480000, 0.888000, 0.077000, 0.076000,                          !- N948 ",
                          "    1.485000, 0.888000, 0.076000, 0.075000,                          !- N952 ",
                          "    1.490000, 0.888000, 0.076000, 0.075000,                          !- N956 ",
                          "    1.495000, 0.888000, 0.077000, 0.076000,                          !- N960 ",
                          "    1.500000, 0.888000, 0.076000, 0.076000,                          !- N964 ",
                          "    1.505000, 0.888000, 0.076000, 0.076000,                          !- N968 ",
                          "    1.510000, 0.888000, 0.076000, 0.076000,                          !- N972 ",
                          "    1.515000, 0.889000, 0.076000, 0.075000,                          !- N976 ",
                          "    1.520000, 0.889000, 0.076000, 0.075000,                          !- N980 ",
                          "    1.525000, 0.889000, 0.076000, 0.075000,                          !- N984 ",
                          "    1.530000, 0.889000, 0.076000, 0.075000,                          !- N988 ",
                          "    1.535000, 0.890000, 0.076000, 0.075000,                          !- N992 ",
                          "    1.540000, 0.890000, 0.076000, 0.076000,                          !- N996 ",
                          "    1.545000, 0.890000, 0.076000, 0.076000,                          !- N1000",
                          "    1.550000, 0.890000, 0.076000, 0.076000,                          !- N1004",
                          "    1.555000, 0.890000, 0.077000, 0.076000,                          !- N1008",
                          "    1.560000, 0.891000, 0.077000, 0.075000,                          !- N1012",
                          "    1.565000, 0.891000, 0.076000, 0.076000,                          !- N1016",
                          "    1.570000, 0.892000, 0.077000, 0.076000,                          !- N1020",
                          "    1.575000, 0.892000, 0.077000, 0.076000,                          !- N1024",
                          "    1.580000, 0.892000, 0.076000, 0.077000,                          !- N1028",
                          "    1.585000, 0.893000, 0.076000, 0.077000,                          !- N1032",
                          "    1.590000, 0.894000, 0.077000, 0.076000,                          !- N1036",
                          "    1.595000, 0.894000, 0.077000, 0.076000,                          !- N1040",
                          "    1.600000, 0.894000, 0.077000, 0.077000,                          !- N1044",
                          "    1.605000, 0.894000, 0.076000, 0.076000,                          !- N1048",
                          "    1.610000, 0.894000, 0.076000, 0.076000,                          !- N1052",
                          "    1.615000, 0.894000, 0.076000, 0.076000,                          !- N1056",
                          "    1.620000, 0.894000, 0.076000, 0.076000,                          !- N1060",
                          "    1.625000, 0.894000, 0.077000, 0.075000,                          !- N1064",
                          "    1.630000, 0.893000, 0.076000, 0.075000,                          !- N1068",
                          "    1.635000, 0.893000, 0.076000, 0.076000,                          !- N1072",
                          "    1.640000, 0.893000, 0.077000, 0.075000,                          !- N1076",
                          "    1.645000, 0.893000, 0.076000, 0.074000,                          !- N1080",
                          "    1.650000, 0.893000, 0.075000, 0.075000,                          !- N1084",
                          "    1.655000, 0.893000, 0.077000, 0.076000,                          !- N1088",
                          "    1.660000, 0.893000, 0.077000, 0.075000,                          !- N1092",
                          "    1.665000, 0.893000, 0.076000, 0.076000,                          !- N1096",
                          "    1.670000, 0.893000, 0.076000, 0.075000,                          !- N1100",
                          "    1.675000, 0.893000, 0.076000, 0.075000,                          !- N1104",
                          "    1.680000, 0.893000, 0.076000, 0.076000,                          !- N1108",
                          "    1.685000, 0.893000, 0.077000, 0.076000,                          !- N1112",
                          "    1.690000, 0.892000, 0.077000, 0.075000,                          !- N1116",
                          "    1.695000, 0.893000, 0.076000, 0.076000,                          !- N1120",
                          "    1.700000, 0.892000, 0.075000, 0.075000,                          !- N1124",
                          "    1.705000, 0.891000, 0.075000, 0.076000,                          !- N1128",
                          "    1.710000, 0.891000, 0.075000, 0.076000,                          !- N1132",
                          "    1.715000, 0.891000, 0.075000, 0.075000,                          !- N1136",
                          "    1.720000, 0.891000, 0.075000, 0.075000,                          !- N1140",
                          "    1.725000, 0.891000, 0.076000, 0.075000,                          !- N1144",
                          "    1.730000, 0.891000, 0.076000, 0.075000,                          !- N1148",
                          "    1.735000, 0.890000, 0.075000, 0.075000,                          !- N1152",
                          "    1.740000, 0.890000, 0.076000, 0.076000,                          !- N1156",
                          "    1.745000, 0.890000, 0.076000, 0.075000,                          !- N1160",
                          "    1.750000, 0.890000, 0.075000, 0.075000,                          !- N1164",
                          "    1.755000, 0.889000, 0.075000, 0.075000,                          !- N1168",
                          "    1.760000, 0.889000, 0.075000, 0.075000,                          !- N1172",
                          "    1.765000, 0.888000, 0.076000, 0.075000,                          !- N1176",
                          "    1.770000, 0.889000, 0.075000, 0.076000,                          !- N1180",
                          "    1.775000, 0.888000, 0.076000, 0.075000,                          !- N1184",
                          "    1.780000, 0.889000, 0.076000, 0.075000,                          !- N1188",
                          "    1.785000, 0.887000, 0.076000, 0.075000,                          !- N1192",
                          "    1.790000, 0.887000, 0.075000, 0.075000,                          !- N1196",
                          "    1.795000, 0.887000, 0.076000, 0.075000,                          !- N1200",
                          "    1.800000, 0.888000, 0.076000, 0.075000,                          !- N1204",
                          "    1.805000, 0.887000, 0.075000, 0.075000,                          !- N1208",
                          "    1.810000, 0.887000, 0.075000, 0.075000,                          !- N1212",
                          "    1.815000, 0.888000, 0.076000, 0.075000,                          !- N1216",
                          "    1.820000, 0.888000, 0.075000, 0.075000,                          !- N1220",
                          "    1.825000, 0.886000, 0.075000, 0.074000,                          !- N1224",
                          "    1.830000, 0.886000, 0.074000, 0.074000,                          !- N1228",
                          "    1.835000, 0.884000, 0.073000, 0.075000,                          !- N1232",
                          "    1.840000, 0.883000, 0.075000, 0.075000,                          !- N1236",
                          "    1.845000, 0.883000, 0.074000, 0.076000,                          !- N1240",
                          "    1.850000, 0.884000, 0.073000, 0.075000,                          !- N1244",
                          "    1.855000, 0.885000, 0.076000, 0.075000,                          !- N1248",
                          "    1.860000, 0.885000, 0.076000, 0.075000,                          !- N1252",
                          "    1.865000, 0.884000, 0.073000, 0.076000,                          !- N1256",
                          "    1.870000, 0.882000, 0.074000, 0.076000,                          !- N1260",
                          "    1.875000, 0.881000, 0.075000, 0.076000,                          !- N1264",
                          "    1.880000, 0.884000, 0.075000, 0.075000,                          !- N1268",
                          "    1.885000, 0.882000, 0.075000, 0.074000,                          !- N1272",
                          "    1.890000, 0.881000, 0.074000, 0.075000,                          !- N1276",
                          "    1.895000, 0.881000, 0.074000, 0.073000,                          !- N1280",
                          "    1.900000, 0.884000, 0.074000, 0.074000,                          !- N1284",
                          "    1.905000, 0.883000, 0.075000, 0.074000,                          !- N1288",
                          "    1.910000, 0.882000, 0.077000, 0.073000,                          !- N1292",
                          "    1.915000, 0.880000, 0.074000, 0.073000,                          !- N1296",
                          "    1.920000, 0.882000, 0.076000, 0.073000,                          !- N1300",
                          "    1.925000, 0.883000, 0.075000, 0.074000,                          !- N1304",
                          "    1.930000, 0.881000, 0.072000, 0.074000,                          !- N1308",
                          "    1.935000, 0.879000, 0.072000, 0.073000,                          !- N1312",
                          "    1.940000, 0.880000, 0.072000, 0.074000,                          !- N1316",
                          "    1.945000, 0.880000, 0.072000, 0.074000,                          !- N1320",
                          "    1.950000, 0.879000, 0.073000, 0.075000,                          !- N1324",
                          "    1.955000, 0.879000, 0.074000, 0.074000,                          !- N1328",
                          "    1.960000, 0.881000, 0.074000, 0.073000,                          !- N1332",
                          "    1.965000, 0.881000, 0.074000, 0.073000,                          !- N1336",
                          "    1.970000, 0.880000, 0.074000, 0.074000,                          !- N1340",
                          "    1.975000, 0.878000, 0.074000, 0.073000,                          !- N1344",
                          "    1.980000, 0.877000, 0.073000, 0.073000,                          !- N1348",
                          "    1.985000, 0.879000, 0.073000, 0.072000,                          !- N1352",
                          "    1.990000, 0.878000, 0.073000, 0.073000,                          !- N1356",
                          "    1.995000, 0.880000, 0.075000, 0.074000,                          !- N1360",
                          "    2.000000, 0.878000, 0.076000, 0.075000,                          !- N1364",
                          "    2.005000, 0.877000, 0.073000, 0.073000,                          !- N1368",
                          "    2.010000, 0.879000, 0.074000, 0.074000,                          !- N1372",
                          "    2.015000, 0.879000, 0.073000, 0.072000,                          !- N1376",
                          "    2.020000, 0.876000, 0.072000, 0.073000,                          !- N1380",
                          "    2.025000, 0.876000, 0.071000, 0.074000,                          !- N1384",
                          "    2.030000, 0.876000, 0.071000, 0.073000,                          !- N1388",
                          "    2.035000, 0.878000, 0.073000, 0.074000,                          !- N1392",
                          "    2.040000, 0.877000, 0.076000, 0.074000,                          !- N1396",
                          "    2.045000, 0.876000, 0.073000, 0.072000,                          !- N1400",
                          "    2.050000, 0.877000, 0.073000, 0.072000,                          !- N1404",
                          "    2.055000, 0.874000, 0.074000, 0.074000,                          !- N1408",
                          "    2.060000, 0.876000, 0.073000, 0.072000,                          !- N1412",
                          "    2.065000, 0.880000, 0.079000, 0.071000,                          !- N1416",
                          "    2.070000, 0.878000, 0.072000, 0.071000,                          !- N1420",
                          "    2.075000, 0.881000, 0.078000, 0.071000,                          !- N1424",
                          "    2.080000, 0.875000, 0.072000, 0.071000,                          !- N1428",
                          "    2.085000, 0.877000, 0.072000, 0.072000,                          !- N1432",
                          "    2.090000, 0.875000, 0.068000, 0.072000,                          !- N1436",
                          "    2.095000, 0.882000, 0.075000, 0.073000,                          !- N1440",
                          "    2.100000, 0.877000, 0.070000, 0.071000,                          !- N1444",
                          "    2.105000, 0.867000, 0.072000, 0.072000,                          !- N1448",
                          "    2.110000, 0.872000, 0.077000, 0.074000,                          !- N1452",
                          "    2.115000, 0.876000, 0.074000, 0.075000,                          !- N1456",
                          "    2.120000, 0.873000, 0.077000, 0.069000,                          !- N1460",
                          "    2.125000, 0.866000, 0.074000, 0.071000,                          !- N1464",
                          "    2.130000, 0.868000, 0.070000, 0.076000,                          !- N1468",
                          "    2.135000, 0.859000, 0.070000, 0.074000,                          !- N1472",
                          "    2.140000, 0.861000, 0.076000, 0.069000,                          !- N1476",
                          "    2.145000, 0.870000, 0.075000, 0.070000,                          !- N1480",
                          "    2.150000, 0.856000, 0.071000, 0.069000,                          !- N1484",
                          "    2.155000, 0.853000, 0.070000, 0.069000,                          !- N1488",
                          "    2.160000, 0.856000, 0.072000, 0.072000,                          !- N1492",
                          "    2.165000, 0.848000, 0.061000, 0.066000,                          !- N1496",
                          "    2.170000, 0.855000, 0.073000, 0.073000,                          !- N1500",
                          "    2.175000, 0.849000, 0.072000, 0.072000,                          !- N1504",
                          "    2.180000, 0.851000, 0.072000, 0.071000,                          !- N1508",
                          "    2.185000, 0.846000, 0.078000, 0.075000,                          !- N1512",
                          "    2.190000, 0.840000, 0.072000, 0.071000,                          !- N1516",
                          "    2.195000, 0.838000, 0.067000, 0.072000,                          !- N1520",
                          "    2.200000, 0.848000, 0.074000, 0.073000,                          !- N1524",
                          "    2.205000, 0.844000, 0.072000, 0.071000,                          !- N1528",
                          "    2.210000, 0.848000, 0.071000, 0.073000,                          !- N1532",
                          "    2.215000, 0.845000, 0.070000, 0.069000,                          !- N1536",
                          "    2.220000, 0.841000, 0.073000, 0.068000,                          !- N1540",
                          "    2.225000, 0.851000, 0.074000, 0.069000,                          !- N1544",
                          "    2.230000, 0.837000, 0.062000, 0.074000,                          !- N1548",
                          "    2.235000, 0.842000, 0.066000, 0.074000,                          !- N1552",
                          "    2.240000, 0.845000, 0.067000, 0.068000,                          !- N1556",
                          "    2.245000, 0.852000, 0.071000, 0.069000,                          !- N1560",
                          "    2.250000, 0.848000, 0.073000, 0.077000,                          !- N1564",
                          "    2.255000, 0.854000, 0.069000, 0.074000,                          !- N1568",
                          "    2.260000, 0.845000, 0.073000, 0.069000,                          !- N1572",
                          "    2.265000, 0.850000, 0.065000, 0.067000,                          !- N1576",
                          "    2.270000, 0.843000, 0.070000, 0.064000,                          !- N1580",
                          "    2.275000, 0.853000, 0.071000, 0.066000,                          !- N1584",
                          "    2.280000, 0.845000, 0.067000, 0.068000,                          !- N1588",
                          "    2.285000, 0.839000, 0.061000, 0.062000,                          !- N1592",
                          "    2.290000, 0.851000, 0.072000, 0.073000,                          !- N1596",
                          "    2.295000, 0.844000, 0.065000, 0.064000,                          !- N1600",
                          "    2.300000, 0.841000, 0.067000, 0.065000,                          !- N1604",
                          "    2.305000, 0.850000, 0.067000, 0.076000,                          !- N1608",
                          "    2.310000, 0.863000, 0.074000, 0.073000,                          !- N1612",
                          "    2.315000, 0.859000, 0.070000, 0.065000,                          !- N1616",
                          "    2.320000, 0.848000, 0.071000, 0.069000,                          !- N1620",
                          "    2.325000, 0.839000, 0.070000, 0.075000,                          !- N1624",
                          "    2.330000, 0.835000, 0.054000, 0.069000,                          !- N1628",
                          "    2.335000, 0.846000, 0.074000, 0.069000,                          !- N1632",
                          "    2.340000, 0.851000, 0.075000, 0.080000,                          !- N1636",
                          "    2.345000, 0.862000, 0.069000, 0.070000,                          !- N1640",
                          "    2.350000, 0.837000, 0.080000, 0.070000,                          !- N1644",
                          "    2.355000, 0.853000, 0.065000, 0.069000,                          !- N1648",
                          "    2.360000, 0.856000, 0.082000, 0.068000,                          !- N1652",
                          "    2.365000, 0.842000, 0.068000, 0.072000,                          !- N1656",
                          "    2.370000, 0.849000, 0.080000, 0.065000,                          !- N1660",
                          "    2.375000, 0.845000, 0.065000, 0.060000,                          !- N1664",
                          "    2.380000, 0.852000, 0.082000, 0.084000,                          !- N1668",
                          "    2.385000, 0.861000, 0.094000, 0.081000,                          !- N1672",
                          "    2.390000, 0.850000, 0.066000, 0.060000,                          !- N1676",
                          "    2.395000, 0.843000, 0.070000, 0.078000,                          !- N1680",
                          "    2.400000, 0.833000, 0.063000, 0.075000,                          !- N1684",
                          "    2.405000, 0.834000, 0.059000, 0.074000,                          !- N1688",
                          "    2.410000, 0.828000, 0.065000, 0.071000,                          !- N1692",
                          "    2.415000, 0.830000, 0.067000, 0.068000,                          !- N1696",
                          "    2.420000, 0.869000, 0.083000, 0.080000,                          !- N1700",
                          "    2.425000, 0.847000, 0.096000, 0.077000,                          !- N1704",
                          "    2.430000, 0.831000, 0.072000, 0.081000,                          !- N1708",
                          "    2.435000, 0.839000, 0.087000, 0.085000,                          !- N1712",
                          "    2.440000, 0.818000, 0.035000, 0.052000,                          !- N1716",
                          "    2.445000, 0.844000, 0.060000, 0.076000,                          !- N1720",
                          "    2.450000, 0.820000, 0.073000, 0.064000,                          !- N1724",
                          "    2.455000, 0.840000, 0.068000, 0.052000,                          !- N1728",
                          "    2.460000, 0.816000, 0.066000, 0.061000,                          !- N1732",
                          "    2.465000, 0.831000, 0.067000, 0.069000,                          !- N1736",
                          "    2.470000, 0.824000, 0.092000, 0.072000,                          !- N1740",
                          "    2.475000, 0.847000, 0.093000, 0.088000,                          !- N1744",
                          "    2.480000, 0.812000, 0.060000, 0.072000,                          !- N1748",
                          "    2.485000, 0.837000, 0.076000, 0.060000,                          !- N1752",
                          "    2.490000, 0.825000, 0.082000, 0.075000,                          !- N1756",
                          "    2.495000, 0.805000, 0.064000, 0.069000,                          !- N1760",
                          "    2.500000, 0.790000, 0.053000, 0.063000;                          !- N1764"});

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    createFacilityElectricPowerServiceObject(*state);
    HeatBalanceManager::SetPreConstructionInputParameters(*state);

    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->TimeStepZone = 1;
    state->dataGlobal->TimeStepZoneSec = 60.0;
    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->BeginSimFlag = true;
    state->dataGlobal->BeginEnvrnFlag = true;
    state->dataEnvrn->OutBaroPress = 101325.0;

    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZTAV = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MRT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.0;

    HeatBalanceManager::ManageHeatBalance(*state);

    Real64 T_in = 21.0;
    Real64 T_out = -18.0;
    Real64 I_s = 20.0;

    // Override values
    state->dataHeatBal->SurfCosIncAng.dimension(1, 1, 11, 1.0);
    state->dataHeatBal->SurfSunlitFrac.dimension(1, 1, 11, 1.0);
    state->dataHeatBal->SurfSunlitFracWithoutReveal.dimension(1, 1, 11, 1.0);

    for (size_t i = 1; i <= state->dataSurface->Surface.size(); ++i) {
        if (state->dataSurface->Surface(i).Class == DataSurfaces::SurfaceClass::Window) {
            int winNum = i;
            state->dataSurface->SurfOutDryBulbTemp(winNum) = T_out;
            state->dataHeatBal->SurfTempEffBulkAir(winNum) = T_in;
            state->dataSurface->SurfWinIRfromParentZone(winNum) = Constant::StefanBoltzmann * std::pow(T_in + Constant::Kelvin, 4);
        }
    }
    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.01;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRat = 0.01;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MAT = T_in;

    state->dataEnvrn->SOLCOS.x = 0.84471127222777276;
    state->dataEnvrn->SOLCOS.y = -0.53484539135440257;
    state->dataEnvrn->SOLCOS.z = 0.020081681162033127;
    state->dataEnvrn->BeamSolarRad = I_s;
    if (I_s > 0.0) {
        state->dataEnvrn->SunIsUp = true;
    }

    state->dataHeatBal->SolarDistribution = DataHeatBalance::Shadowing::FullInteriorExterior;

    HeatBalanceSurfaceManager::InitSolarHeatGains(*state);

    state->dataHeatBal->SurfWinBackSurfOverlaps(1, 1, 1, 7).backSurfNum = 11;

    SolarShading::CalcInteriorSolarDistribution(*state);

    EXPECT_EQ(state->dataSolarShading->SurfWinAbsBeam(1), 0.000);
    EXPECT_EQ(state->dataSolarShading->SurfWinAbsBeam(2), 0.000);
}

TEST_F(EnergyPlusFixture, WindowManager_WindowGasPropertiesAtTemp_GasMixture)
{
    auto &wm = state->dataWindowManager;
    Real64 constexpr T = 273.15; // gap mean temperature [K]

    // Case 1: two-gas mixture, 10% Air + 90% Argon
    {
        int constexpr iGap = 0;
        auto &gap = wm->gaps[iGap];
        gap.numGases = 2;

        gap.gasFracts[0] = 0.10;
        gap.gases[0].wght = 28.97;                    // air weight
        gap.gases[0].vis = {3.723e-6, 4.940e-8, 0.0}; // air viscosity coefficients

        gap.gasFracts[1] = 0.90;
        gap.gases[1].wght = 39.948;                   // argon weight
        gap.gases[1].vis = {3.379e-6, 6.451e-8, 0.0}; // argon viscosity coefficients

        Real64 dens = 0.0;
        Real64 visc = 0.0;
        WindowGasPropertiesAtTemp(*state, T, iGap, dens, visc);

        // Expected values from the corrected Wilke mixing (j < NMix).
        EXPECT_NEAR(visc, 2.066268948946603e-05, 1.0e-11);
        EXPECT_NEAR(dens, 1.710627281762915, 1.0e-9);
    }

    // Case 2: full five-gas mixture (NMix == maxMixGases == 5)
    // The only case where old `j <= NMix` reads truly out of bounds (gases[5] in std::array<Material::Gas, Material::maxMixGases>, and
    // fvis[5]/frct[5] in std::array<Real64, Material::maxMixGases>, all one past the end).
    {
        int constexpr iGap = 1;
        auto &gap = wm->gaps[iGap];
        gap.numGases = Material::maxMixGases; // 5
        for (int k = 0; k < Material::maxMixGases; ++k) {
            gap.gasFracts[k] = 1.0 / Material::maxMixGases;
            gap.gases[k].wght = 28.97;
            gap.gases[k].vis = {3.723e-6, 4.940e-8, 0.0};
        }

        Real64 dens = 0.0;
        Real64 visc = 0.0;
        WindowGasPropertiesAtTemp(*state, T, iGap, dens, visc);

        Real64 const singleGasVisc = 3.723e-6 + 4.940e-8 * T; // = 1.721661e-05
        EXPECT_NEAR(visc, singleGasVisc, 1.0e-11);
    }
}

class InteriorShadeDiffuseFixture : public EnergyPlusFixture
{
protected:
    void initializeOptics()
    {
        std::string const idf = R"idf(
WindowMaterial:Glazing, ASYMMETRIC, SpectralAverage, , 0.003,
  0.5, 0.12, 0.32, 0.5, 0.12, 0.32, 0, 0.84, 0.84, 1.0;
WindowMaterial:Glazing, SECOND, SpectralAverage, , 0.003,
  0.65, 0.07, 0.18, 0.65, 0.07, 0.18, 0, 0.84, 0.84, 1.0;
WindowMaterial:Glazing, CLEAR, SpectralAverage, , 0.003,
  0.7, 0.1, 0.1, 0.7, 0.1, 0.1, 0, 0.84, 0.84, 1.0;
WindowMaterial:Gas, AIRGAP, Air, 0.012;
WindowMaterial:Shade, REFLECTIVE, 0.1, 0.6, 0.1, 0.6, 0.9, 0, 0.001, 0.1;
WindowMaterial:Shade, BLACK, 0.1, 0, 0.1, 0, 0.9, 0, 0.001, 0.1;
Construction, SINGLE BARE, ASYMMETRIC;
Construction, SINGLE SHADED, ASYMMETRIC, REFLECTIVE;
Construction, DOUBLE BARE, ASYMMETRIC, AIRGAP, SECOND;
Construction, DOUBLE SHADED, ASYMMETRIC, AIRGAP, SECOND, REFLECTIVE;
Construction, CLEAR BARE, CLEAR, AIRGAP, CLEAR;
Construction, CLEAR SHADED, CLEAR, AIRGAP, CLEAR, REFLECTIVE;
Construction, BLACK SHADED, ASYMMETRIC, AIRGAP, SECOND, BLACK;
)idf";
        ASSERT_TRUE(process_idf(idf));
        bool errors = false;
        HeatBalanceManager::SetPreConstructionInputParameters(*state);
        HeatBalanceManager::GetProjectControlData(*state, errors);
        Material::GetMaterialData(*state, errors);
        HeatBalanceManager::GetConstructData(*state, errors);
        ASSERT_FALSE(errors);
        Window::InitGlassOpticalCalculations(*state);
    }

    void checkSystem(int bareIndex, int shadedIndex, Real64 shadeReflectance)
    {
        auto const &bare = state->dataConstruction->Construct(bareIndex);
        auto const &shaded = state->dataConstruction->Construct(shadedIndex);
        Real64 constexpr shadeTransmittance = 0.1;
        Real64 const denominator = 1.0 - shadeReflectance * bare.ReflectSolDiffBack;
        Real64 const reflectedFlux = bare.TransDiff * shadeReflectance / denominator;
        Real64 bareFrontClosure = bare.TransDiff + bare.ReflectSolDiffFront;
        Real64 bareBackClosure = bare.TransDiff + bare.ReflectSolDiffBack;
        Real64 frontClosure = shaded.TransDiff + shaded.ReflectSolDiffFront + shaded.AbsDiffShade;
        Real64 backClosure = shaded.TransDiff + shaded.ReflectSolDiffBack + shaded.AbsDiffBackShade;
        for (int pane = 1; pane <= bare.TotGlassLayers; ++pane) {
            // The shade-reflected flux reaches the glazing from the room side.
            EXPECT_NEAR(bare.AbsDiff(pane) + reflectedFlux * bare.AbsDiffBack(pane), shaded.AbsDiff(pane), 1e-10);
            EXPECT_NEAR(shadeTransmittance * bare.AbsDiffBack(pane) / denominator, shaded.AbsDiffBack(pane), 1e-10);
            bareFrontClosure += bare.AbsDiff(pane);
            bareBackClosure += bare.AbsDiffBack(pane);
            frontClosure += shaded.AbsDiff(pane);
            backClosure += shaded.AbsDiffBack(pane);
        }
        // Existing diffuse quadrature does not normalize an energy-conserving
        // bare glazing exactly to unity. Propagate its unrepresented remainder
        // through each incidence rather than silently loosening closure tolerance.
        Real64 const frontRemainder = (1.0 - bareFrontClosure) + reflectedFlux * (1.0 - bareBackClosure);
        Real64 const backRemainder = shadeTransmittance * (1.0 - bareBackClosure) / denominator;
        EXPECT_NEAR(1.0, frontClosure + frontRemainder, 1e-10);
        EXPECT_NEAR(1.0, backClosure + backRemainder, 1e-10);
        EXPECT_NEAR(bare.TransDiff * shadeTransmittance / denominator, shaded.TransDiff, 1e-10);
        EXPECT_NEAR(bare.ReflectSolDiffFront + bare.TransDiff * reflectedFlux, shaded.ReflectSolDiffFront, 1e-10);
    }
};

TEST_F(InteriorShadeDiffuseFixture, InteriorShadeDiffuse_AsymmetricSinglePane)
{
    ASSERT_NO_FATAL_FAILURE(initializeOptics());
    ASSERT_GT(std::abs(state->dataConstruction->Construct(1).AbsDiff(1) - state->dataConstruction->Construct(1).AbsDiffBack(1)), 0.05);
    checkSystem(1, 2, 0.6);
}

TEST_F(InteriorShadeDiffuseFixture, InteriorShadeDiffuse_AsymmetricDoublePane)
{
    ASSERT_NO_FATAL_FAILURE(initializeOptics());
    checkSystem(3, 4, 0.6);
}

TEST_F(InteriorShadeDiffuseFixture, InteriorShadeDiffuse_SymmetricGlazingPaneSplit)
{
    ASSERT_NO_FATAL_FAILURE(initializeOptics());
    auto const &bare = state->dataConstruction->Construct(5);
    EXPECT_NEAR(bare.AbsDiff(1) + bare.AbsDiff(2), bare.AbsDiffBack(1) + bare.AbsDiffBack(2), 1e-10);
    ASSERT_GT(std::abs(bare.AbsDiff(1) - bare.AbsDiffBack(1)), 0.01);
    checkSystem(5, 6, 0.6);
}

TEST_F(InteriorShadeDiffuseFixture, InteriorShadeDiffuse_NonreflectingShadeControl)
{
    ASSERT_NO_FATAL_FAILURE(initializeOptics());
    checkSystem(3, 7, 0.0);
}

TEST_F(EnergyPlusFixture, WindowManager_FrameAndDividerLongWaveExchangeWithZoneIsConserved)
{
    // Window frames and dividers are not surfaces of the radiant enclosure, but their inside faces exchange long-wave
    // radiation with the zone at the IR incident on the window (SurfWinIRfromParentZone). The zone's surfaces must give up
    // what the frame and divider gain this way, so that the net long-wave exchange of the enclosure (opaque surfaces,
    // glazing, frame and divider) sums to zero.

    state->dataIPShortCut->lAlphaFieldBlanks = true;

    std::string const idf_objects = delimited_string({
        "Material,",
        "  Concrete Block,          !- Name",
        "  MediumRough,             !- Roughness",
        "  0.1014984,               !- Thickness {m}",
        "  0.3805070,               !- Conductivity {W/m-K}",
        "  608.7016,                !- Density {kg/m3}",
        "  836.8000;                !- Specific Heat {J/kg-K}",
        "Construction,",
        "  WallConstruction,        !- Name",
        "  Concrete Block;          !- Outside Layer",
        "WindowMaterial:SimpleGlazingSystem,",
        "  WindowMaterial,          !- Name",
        "  2.0,                     !- U-Factor {W/m2-K}",
        "  0.6,                     !- Solar Heat Gain Coefficient",
        "  0.7;                     !- Visible Transmittance",
        "Construction,",
        "  WindowConstruction,      !- Name",
        "  WindowMaterial;          !- Outside Layer",
        "WindowProperty:FrameAndDivider,",
        "  WindowFrame,             !- Name",
        "  0.10,                    !- Frame Width {m}",
        "  0.0,                     !- Frame Outside Projection {m}",
        "  0.0,                     !- Frame Inside Projection {m}",
        "  20.0,                    !- Frame Conductance {W/m2-K}",
        "  1.0,                     !- Ratio of Frame-Edge Glass Conductance to Center-Of-Glass Conductance",
        "  0.5,                     !- Frame Solar Absorptance",
        "  0.5,                     !- Frame Visible Absorptance",
        "  0.9,                     !- Frame Thermal Hemispherical Emissivity",
        "  DividedLite,             !- Divider Type",
        "  0.05,                    !- Divider Width {m}",
        "  1,                       !- Number of Horizontal Dividers",
        "  1,                       !- Number of Vertical Dividers",
        "  0.0,                     !- Divider Outside Projection {m}",
        "  0.0,                     !- Divider Inside Projection {m}",
        "  20.0,                    !- Divider Conductance {W/m2-K}",
        "  1.0,                     !- Ratio of Divider-Edge Glass Conductance to Center-Of-Glass Conductance",
        "  0.5,                     !- Divider Solar Absorptance",
        "  0.5,                     !- Divider Visible Absorptance",
        "  0.9;                     !- Divider Thermal Hemispherical Emissivity",
        "FenestrationSurface:Detailed,",
        "  FenestrationSurface,     !- Name",
        "  Window,                  !- Surface Type",
        "  WindowConstruction,      !- Construction Name",
        "  Wall,                    !- Building Surface Name",
        "  ,                        !- Outside Boundary Condition Object",
        "  0.5000000,               !- View Factor to Ground",
        "  WindowFrame,             !- Frame and Divider Name",
        "  1.0,                     !- Multiplier",
        "  4,                       !- Number of Vertices",
        "  2.000000,0.000000,6.000000,  !- X,Y,Z ==> Vertex 1 {m}",
        "  2.000000,0.000000,2.000000,  !- X,Y,Z ==> Vertex 2 {m}",
        "  8.000000,0.000000,2.000000,  !- X,Y,Z ==> Vertex 3 {m}",
        "  8.000000,0.000000,6.000000;  !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "  Wall,                    !- Name",
        "  Wall,                    !- Surface Type",
        "  WallConstruction,        !- Construction Name",
        "  Zone,                    !- Zone Name",
        "  ,                        !- Space Name",
        "  Outdoors,                !- Outside Boundary Condition",
        "  ,                        !- Outside Boundary Condition Object",
        "  NoSun,                   !- Sun Exposure",
        "  NoWind,                  !- Wind Exposure",
        "  0.5000000,               !- View Factor to Ground",
        "  4,                       !- Number of Vertices",
        "  0.000000,0.000000,10.00000,  !- X,Y,Z ==> Vertex 1 {m}",
        "  0.000000,0.000000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "  10.00000,0.000000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "  10.00000,0.000000,10.00000;  !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "  WallEast,                !- Name",
        "  Wall,                    !- Surface Type",
        "  WallConstruction,        !- Construction Name",
        "  Zone,                    !- Zone Name",
        "  ,                        !- Space Name",
        "  Outdoors,                !- Outside Boundary Condition",
        "  ,                        !- Outside Boundary Condition Object",
        "  NoSun,                   !- Sun Exposure",
        "  NoWind,                  !- Wind Exposure",
        "  0.5000000,               !- View Factor to Ground",
        "  4,                       !- Number of Vertices",
        "  10,0,10,                    !- X,Y,Z ==> Vertex 1 {m}",
        "  10,0,0,                     !- X,Y,Z ==> Vertex 2 {m}",
        "  10,10,0,                    !- X,Y,Z ==> Vertex 3 {m}",
        "  10,10,10;                   !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "  WallNorth,               !- Name",
        "  Wall,                    !- Surface Type",
        "  WallConstruction,        !- Construction Name",
        "  Zone,                    !- Zone Name",
        "  ,                        !- Space Name",
        "  Outdoors,                !- Outside Boundary Condition",
        "  ,                        !- Outside Boundary Condition Object",
        "  NoSun,                   !- Sun Exposure",
        "  NoWind,                  !- Wind Exposure",
        "  0.5000000,               !- View Factor to Ground",
        "  4,                       !- Number of Vertices",
        "  10,10,10,                   !- X,Y,Z ==> Vertex 1 {m}",
        "  10,10,0,                    !- X,Y,Z ==> Vertex 2 {m}",
        "  0,10,0,                     !- X,Y,Z ==> Vertex 3 {m}",
        "  0,10,10;                    !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "  WallWest,                !- Name",
        "  Wall,                    !- Surface Type",
        "  WallConstruction,        !- Construction Name",
        "  Zone,                    !- Zone Name",
        "  ,                        !- Space Name",
        "  Outdoors,                !- Outside Boundary Condition",
        "  ,                        !- Outside Boundary Condition Object",
        "  NoSun,                   !- Sun Exposure",
        "  NoWind,                  !- Wind Exposure",
        "  0.5000000,               !- View Factor to Ground",
        "  4,                       !- Number of Vertices",
        "  0,10,10,                    !- X,Y,Z ==> Vertex 1 {m}",
        "  0,10,0,                     !- X,Y,Z ==> Vertex 2 {m}",
        "  0,0,0,                      !- X,Y,Z ==> Vertex 3 {m}",
        "  0,0,10;                     !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "  Floor,                   !- Name",
        "  Floor,                   !- Surface Type",
        "  WallConstruction,        !- Construction Name",
        "  Zone,                    !- Zone Name",
        "  ,                        !- Space Name",
        "  Outdoors,                !- Outside Boundary Condition",
        "  ,                        !- Outside Boundary Condition Object",
        "  NoSun,                   !- Sun Exposure",
        "  NoWind,                  !- Wind Exposure",
        "  1.0,                     !- View Factor to Ground",
        "  4,                       !- Number of Vertices",
        "  0.000000,0.000000,0,  !- X,Y,Z ==> Vertex 1 {m}",
        "  0.000000,10.000000,0,  !- X,Y,Z ==> Vertex 2 {m}",
        "  10.00000,10.000000,0,  !- X,Y,Z ==> Vertex 3 {m}",
        "  10.00000,0.000000,0;  !- X,Y,Z ==> Vertex 4 {m}",
        "BuildingSurface:Detailed,",
        "  Roof,                    !- Name",
        "  Roof,                    !- Surface Type",
        "  WallConstruction,        !- Construction Name",
        "  Zone,                    !- Zone Name",
        "  ,                        !- Space Name",
        "  Outdoors,                !- Outside Boundary Condition",
        "  ,                        !- Outside Boundary Condition Object",
        "  NoSun,                   !- Sun Exposure",
        "  NoWind,                  !- Wind Exposure",
        "  0.0,                     !- View Factor to Ground",
        "  4,                       !- Number of Vertices",
        "  0.000000,10.000000,10.00000,  !- X,Y,Z ==> Vertex 1 {m}",
        "  0.000000,0.000000,10.00000,  !- X,Y,Z ==> Vertex 2 {m}",
        "  10.00000,0.000000,10.00000,  !- X,Y,Z ==> Vertex 3 {m}",
        "  10.00000,10.000000,10.00000;  !- X,Y,Z ==> Vertex 4 {m}",
        "Zone,",
        "  Zone,                    !- Name",
        "  0,                       !- Direction of Relative North {deg}",
        "  6.000000,                !- X Origin {m}",
        "  6.000000,                !- Y Origin {m}",
        "  0,                       !- Z Origin {m}",
        "  1,                       !- Type",
        "  1,                       !- Multiplier",
        "  autocalculate,           !- Ceiling Height {m}",
        "  autocalculate;           !- Volume {m3}",
    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);

    createFacilityElectricPowerServiceObject(*state);
    HeatBalanceManager::SetPreConstructionInputParameters(*state);

    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->TimeStepZone = 1;
    state->dataGlobal->TimeStepZoneSec = 60.0;
    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->BeginSimFlag = true;
    state->dataGlobal->BeginEnvrnFlag = true;
    state->dataEnvrn->OutBaroPress = 100000;

    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZTAV = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MRT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.0;

    HeatBalanceManager::ManageHeatBalance(*state);
    state->dataGlobal->BeginSimFlag = false;
    state->dataGlobal->BeginEnvrnFlag = false;

    auto &s_surf = state->dataSurface;
    int winNum = 0;
    for (int i = 1; i <= s_surf->TotSurfaces; ++i) {
        if (s_surf->Surface(i).Class == DataSurfaces::SurfaceClass::Window) {
            winNum = i;
        }
    }
    ASSERT_GT(winNum, 0);
    ASSERT_GT(s_surf->SurfWinFrameArea(winNum), 0.0);
    ASSERT_GT(s_surf->SurfWinDividerArea(winNum), 0.0);

    // Cold outside: frame and divider are colder than the zone's surfaces and gain long-wave radiation from them
    Real64 constexpr T_in = 22.0;
    Real64 constexpr T_out = -10.0;
    s_surf->SurfOutDryBulbTemp(winNum) = T_out;
    state->dataEnvrn->SkyTemp = T_out - 10.0;
    state->dataEnvrn->SkyTempKelvin = state->dataEnvrn->SkyTemp + Constant::Kelvin;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MAT = T_in;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.002;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRat = 0.002;
    for (auto &thisSpaceHB : state->dataZoneTempPredictorCorrector->spaceHeatBalance) {
        thisSpaceHB.MAT = T_in;
        thisSpaceHB.airHumRat = 0.002;
    }

    Real64 constexpr sigma = Constant::StefanBoltzmann;
    Real64 constexpr Kelvin = Constant::Kelvin;

    // Exercise both inside surface heat balance routines (CTF only, and mixed heat transfer algorithms)
    for (bool const allCTF : {true, false}) {
        state->dataHeatBal->AllCTF = allCTF;
        for (int i = 1; i <= s_surf->TotSurfaces; ++i) {
            state->dataHeatBalSurf->SurfOutsideTempHist(1)(i) = T_out;
            state->dataHeatBalSurf->SurfTempIn(i) = T_in;
            state->dataHeatBalSurf->SurfTempInTmp(i) = T_in;
        }
        // The window heat balance (with the frame and divider) is solved once per call, with the zone's IR at the start of
        // the call; repeat the call for the same time step until the surface temperatures no longer change.
        for (int iter = 0; iter < 30; ++iter) {
            HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(*state);
        }

        Real64 const irFromZone = s_surf->SurfWinIRfromParentZone(winNum);
        Real64 const frameTempIn = s_surf->SurfWinFrameTempIn(winNum) + Kelvin;
        Real64 const dividerTempIn = s_surf->SurfWinDividerTempIn(winNum) + Kelvin;

        // Net long-wave gain of the frame and divider from the zone (no projections)
        Real64 const frameLW = s_surf->SurfWinFrameArea(winNum) * s_surf->SurfWinFrameEmis(winNum) * (irFromZone - sigma * pow_4(frameTempIn));
        Real64 const dividerLW =
            s_surf->SurfWinDividerArea(winNum) * s_surf->SurfWinDividerEmis(winNum) * (irFromZone - sigma * pow_4(dividerTempIn));
        EXPECT_GT(frameLW, 50.0);
        EXPECT_GT(dividerLW, 10.0);

        // The frame's inside face balance holds with this long-wave gain (no absorbed solar here):
        // conduction to the outside face = convection from the zone air + long-wave from the zone
        Real64 const frameArea = s_surf->SurfWinFrameArea(winNum);
        Real64 const frameCond =
            frameArea * s_surf->SurfWinFrameConductance(winNum) * (frameTempIn - Kelvin - s_surf->SurfWinFrameTempSurfOut(winNum));
        Real64 const frameConv = frameArea * state->dataHeatBalSurf->SurfHConvInt(winNum) * (T_in - (frameTempIn - Kelvin));
        EXPECT_NEAR(frameCond, frameConv + frameLW, 0.01 * frameLW);

        // The zone's opaque surfaces give up exactly what the frame and divider gain: compare their net long-wave gain at the
        // same temperatures with the frame and divider taken out of the window
        auto opaqueLW = [&]() {
            HeatBalanceIntRadExchange::CalcInteriorRadExchange(
                *state, state->dataHeatBalSurf->SurfTempIn, 1, state->dataHeatBalSurf->SurfQdotRadNetLWInPerArea, _, "Test");
            Real64 sum = 0.0;
            for (int i = 1; i <= s_surf->TotSurfaces; ++i) {
                if (s_surf->Surface(i).Class != DataSurfaces::SurfaceClass::Window) {
                    sum += state->dataHeatBalSurf->SurfQdotRadNetLWInPerArea(i) * s_surf->Surface(i).Area;
                }
            }
            return sum;
        };
        Real64 const opaqueLWWithFrame = opaqueLW();
        Real64 const dividerArea = s_surf->SurfWinDividerArea(winNum);
        s_surf->SurfWinFrameArea(winNum) = 0.0;
        s_surf->SurfWinDividerArea(winNum) = 0.0;
        Real64 const opaqueLWWithoutFrame = opaqueLW();
        s_surf->SurfWinFrameArea(winNum) = frameArea;
        s_surf->SurfWinDividerArea(winNum) = dividerArea;
        EXPECT_NEAR(opaqueLWWithoutFrame - opaqueLWWithFrame, frameLW + dividerLW, 1.0e-6 * (frameLW + dividerLW));
    }

    // A degenerate view-factor matrix must still conserve the stored frame/divider exchange by falling back to area weighting.
    auto &zoneInfo = state->dataViewFactor->EnclRadInfo(1);
    zoneInfo.ScriptF = 0.0;
    HeatBalanceIntRadExchange::CalcInteriorRadExchange(
        *state, state->dataHeatBalSurf->SurfTempIn, 1, state->dataHeatBalSurf->SurfQdotRadNetLWInPerArea, _, "Test");
    Real64 opaqueLW = 0.0;
    for (int i = 1; i <= s_surf->TotSurfaces; ++i) {
        if (s_surf->Surface(i).Class != DataSurfaces::SurfaceClass::Window) {
            opaqueLW += state->dataHeatBalSurf->SurfQdotRadNetLWInPerArea(i) * s_surf->Surface(i).Area;
        }
    }
    Real64 const frameDividerLWGain = s_surf->SurfWinFrameArea(winNum) * s_surf->SurfWinFrameNetLWInPerArea(winNum) +
                                      s_surf->SurfWinDividerArea(winNum) * s_surf->SurfWinDividerNetLWInPerArea(winNum);
    EXPECT_NEAR(opaqueLW, -frameDividerLWGain, 1.0e-6 * std::abs(frameDividerLWGain));
}

class FrameAndDividerLongWaveExchangeWithTwoWindows : public EnergyPlusFixture, public ::testing::WithParamInterface<std::tuple<bool, bool>>
{
};
TEST_P(FrameAndDividerLongWaveExchangeWithTwoWindows, IsConserved)
{
    // Two framed and divided windows of different widths in the same wall of a closed zone. They have the same construction,
    // frame and divider, orientation and height, so with representative surface calculations the enclosure holds only one of
    // them and the frames and dividers of both take its temperatures. The zone's surfaces must give up the long-wave radiation
    // gained by the frames and dividers of both windows, each with its own frame and divider area.
    auto const [useRepresentativeSurfaces, useCarrollMethod] = GetParam();

    std::string const idf_objects = delimited_string({
        "Material,Concrete Block,MediumRough,0.1014984,0.3805070,608.7016,836.8000;",
        "Construction,WallConstruction,Concrete Block;",
        "WindowMaterial:SimpleGlazingSystem,WindowMaterial,2.0,0.6,0.7;",
        "Construction,WindowConstruction,WindowMaterial;",
        "WindowProperty:FrameAndDivider,WindowFrame,0.10,0.0,0.0,20.0,1.0,0.5,0.5,0.9,",
        "  DividedLite,0.05,1,1,0.0,0.0,20.0,1.0,0.5,0.5,0.9;",
        "FenestrationSurface:Detailed,Window1,Window,WindowConstruction,Wall,,0.5,WindowFrame,1.0,4,",
        "  1,0,6, 1,0,2, 5,0,2, 5,0,6;",
        "FenestrationSurface:Detailed,Window2,Window,WindowConstruction,Wall,,0.5,WindowFrame,1.0,4,",
        "  6,0,6, 6,0,2, 8.5,0,2, 8.5,0,6;",
        "BuildingSurface:Detailed,Wall,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  0,0,10, 0,0,0, 10,0,0, 10,0,10;",
        "BuildingSurface:Detailed,WallEast,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  10,0,10, 10,0,0, 10,10,0, 10,10,10;",
        "BuildingSurface:Detailed,WallNorth,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  10,10,10, 10,10,0, 0,10,0, 0,10,10;",
        "BuildingSurface:Detailed,WallWest,Wall,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.5,4,",
        "  0,10,10, 0,10,0, 0,0,0, 0,0,10;",
        "BuildingSurface:Detailed,Floor,Floor,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,1.0,4,",
        "  0,0,0, 0,10,0, 10,10,0, 10,0,0;",
        "BuildingSurface:Detailed,Roof,Roof,WallConstruction,Zone,,Outdoors,,NoSun,NoWind,0.0,4,",
        "  0,10,10, 0,0,10, 10,0,10, 10,10,10;",
        "Zone,Zone,0,6.0,6.0,0,1,1,autocalculate,autocalculate;",
    });

    ASSERT_TRUE(process_idf(idf_objects));
    state->init_state(*state);
    state->dataSurface->UseRepresentativeSurfaceCalculations = useRepresentativeSurfaces;
    state->dataHeatBalIntRadExchg->CarrollMethod = useCarrollMethod;

    createFacilityElectricPowerServiceObject(*state);
    HeatBalanceManager::SetPreConstructionInputParameters(*state);

    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->TimeStepZone = 1;
    state->dataGlobal->TimeStepZoneSec = 60.0;
    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->BeginSimFlag = true;
    state->dataGlobal->BeginEnvrnFlag = true;
    state->dataEnvrn->OutBaroPress = 100000;

    state->dataZoneTempPredictorCorrector->zoneHeatBalance.allocate(1);
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).ZTAV = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MRT = 0.0;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.0;

    HeatBalanceManager::ManageHeatBalance(*state);
    state->dataGlobal->BeginSimFlag = false;
    state->dataGlobal->BeginEnvrnFlag = false;

    auto &s_surf = state->dataSurface;
    std::vector<int> winNums;
    for (int i = 1; i <= s_surf->TotSurfaces; ++i) {
        if (s_surf->Surface(i).Class == DataSurfaces::SurfaceClass::Window) {
            winNums.push_back(i);
        }
    }
    ASSERT_EQ(winNums.size(), 2u);
    EXPECT_EQ(s_surf->Surface(winNums[0]).RepresentativeCalcSurfNum, winNums[0]);
    EXPECT_EQ(s_surf->Surface(winNums[1]).RepresentativeCalcSurfNum, useRepresentativeSurfaces ? winNums[0] : winNums[1]);
    EXPECT_GT(std::abs(s_surf->SurfWinFrameArea(winNums[0]) - s_surf->SurfWinFrameArea(winNums[1])), 0.1);
    EXPECT_GT(std::abs(s_surf->SurfWinDividerArea(winNums[0]) - s_surf->SurfWinDividerArea(winNums[1])), 0.05);

    Real64 constexpr T_in = 22.0;
    Real64 constexpr T_out = -10.0;
    for (int const winNum : winNums) {
        s_surf->SurfOutDryBulbTemp(winNum) = T_out;
    }
    state->dataEnvrn->SkyTemp = T_out - 10.0;
    state->dataEnvrn->SkyTempKelvin = state->dataEnvrn->SkyTemp + Constant::Kelvin;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).MAT = T_in;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRatAvg = 0.002;
    state->dataZoneTempPredictorCorrector->zoneHeatBalance(1).airHumRat = 0.002;
    for (auto &thisSpaceHB : state->dataZoneTempPredictorCorrector->spaceHeatBalance) {
        thisSpaceHB.MAT = T_in;
        thisSpaceHB.airHumRat = 0.002;
    }

    Real64 constexpr sigma = Constant::StefanBoltzmann;
    Real64 constexpr Kelvin = Constant::Kelvin;

    for (bool const allCTF : {true, false}) {
        state->dataHeatBal->AllCTF = allCTF;
        for (int i = 1; i <= s_surf->TotSurfaces; ++i) {
            state->dataHeatBalSurf->SurfOutsideTempHist(1)(i) = T_out;
            state->dataHeatBalSurf->SurfTempIn(i) = T_in;
            state->dataHeatBalSurf->SurfTempInTmp(i) = T_in;
        }
        for (int iter = 0; iter < 30; ++iter) {
            HeatBalanceSurfaceManager::CalcHeatBalanceInsideSurf(*state);
        }

        // Net long-wave gain of the frames and dividers of both windows from the zone (no projections)
        Real64 frameDividerLW = 0.0;
        for (int const winNum : winNums) {
            Real64 const irFromZone = s_surf->SurfWinIRfromParentZone(winNum);
            Real64 const frameLW = s_surf->SurfWinFrameArea(winNum) * s_surf->SurfWinFrameEmis(winNum) *
                                   (irFromZone - sigma * pow_4(s_surf->SurfWinFrameTempIn(winNum) + Kelvin));
            Real64 const dividerLW = s_surf->SurfWinDividerArea(winNum) * s_surf->SurfWinDividerEmis(winNum) *
                                     (irFromZone - sigma * pow_4(s_surf->SurfWinDividerTempIn(winNum) + Kelvin));
            EXPECT_GT(frameLW, 30.0);
            EXPECT_GT(dividerLW, 5.0);
            frameDividerLW += frameLW + dividerLW;
        }

        // The zone's opaque surfaces give up exactly what the frames and dividers gain: compare their net long-wave gain at the
        // same temperatures with the frames and dividers taken out of both windows
        auto opaqueLW = [&]() {
            HeatBalanceIntRadExchange::CalcInteriorRadExchange(
                *state, state->dataHeatBalSurf->SurfTempIn, 1, state->dataHeatBalSurf->SurfQdotRadNetLWInPerArea, _, "Test");
            Real64 sum = 0.0;
            for (int i = 1; i <= s_surf->TotSurfaces; ++i) {
                if (s_surf->Surface(i).Class != DataSurfaces::SurfaceClass::Window) {
                    sum += state->dataHeatBalSurf->SurfQdotRadNetLWInPerArea(i) * s_surf->Surface(i).Area;
                }
            }
            return sum;
        };
        Real64 const opaqueLWWithFrames = opaqueLW();
        std::vector<Real64> frameAreas;
        std::vector<Real64> dividerAreas;
        for (int const winNum : winNums) {
            frameAreas.push_back(s_surf->SurfWinFrameArea(winNum));
            dividerAreas.push_back(s_surf->SurfWinDividerArea(winNum));
            s_surf->SurfWinFrameArea(winNum) = 0.0;
            s_surf->SurfWinDividerArea(winNum) = 0.0;
        }
        Real64 const opaqueLWWithoutFrames = opaqueLW();
        for (size_t i = 0; i < winNums.size(); ++i) {
            s_surf->SurfWinFrameArea(winNums[i]) = frameAreas[i];
            s_surf->SurfWinDividerArea(winNums[i]) = dividerAreas[i];
        }
        EXPECT_NEAR(opaqueLWWithoutFrames - opaqueLWWithFrames, frameDividerLW, 1.0e-6 * frameDividerLW);
    }
}

INSTANTIATE_TEST_SUITE_P(WindowManager,
                         FrameAndDividerLongWaveExchangeWithTwoWindows,
                         testing::Combine(testing::Bool(), testing::Bool()),
                         [](const testing::TestParamInfo<FrameAndDividerLongWaveExchangeWithTwoWindows::ParamType> &info) -> std::string {
                             return std::string(std::get<0>(info.param) ? "RepresentativeSurfaces" : "IndividualSurfaces") +
                                    (std::get<1>(info.param) ? "_Carroll" : "_ScriptF");
                         });
