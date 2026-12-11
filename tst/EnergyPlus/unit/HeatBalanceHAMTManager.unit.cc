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

// EnergyPlus::HeatBalanceHAMTManager Unit Tests

#include <cfenv>
#include <cmath>
#include <format>
#include <limits>

// Google Test Headers
#include <gtest/gtest.h>

// EnergyPlus Headers
#include "Fixtures/EnergyPlusFixture.hh"
#include <EnergyPlus/Construction.hh>
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataEnvironment.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/DataHeatBalSurface.hh>
#include <EnergyPlus/DataHeatBalance.hh>
#include <EnergyPlus/DataMoistureBalance.hh>
#include <EnergyPlus/DataSurfaces.hh>
#include <EnergyPlus/HeatBalanceHAMTManager.hh>
#include <EnergyPlus/Material.hh>
#include <EnergyPlus/Psychrometrics.hh>
#include <EnergyPlus/ZoneTempPredictorCorrector.hh>

using namespace EnergyPlus;

namespace {

// Exterior walls of one 0.1 m concrete layer, using the HAMT material data from 1ZoneUncontrolledFourAlgorithms.idf. Heat reaches
// each face by convection only: there is no solar, sky, ground or interior radiation.
class HAMTWallFixture : public EnergyPlusFixture
{
protected:
    static constexpr Real64 hConvOut = 20.0; // outside convection coefficient {W/m2-K}
    static constexpr Real64 hConvIn = 3.0;   // inside convection coefficient {W/m2-K}

    Real64 insideFaceTemp = 0.0;  // inside face temperature from the last solved timestep {C}
    Real64 outsideFaceTemp = 0.0; // outside face temperature from the last solved timestep {C}

    void setUpWalls(int const numWalls, Real64 const vaporResistanceFactor = 180.0)
    {
        std::string const idf_objects = delimited_string({
            "Material,",
            "  Concrete,                !- Name",
            "  Rough,                   !- Roughness",
            "  0.1,                     !- Thickness {m}",
            "  1.6,                     !- Conductivity {W/m-K}",
            "  2300,                    !- Density {kg/m3}",
            "  850,                     !- Specific Heat {J/kg-K}",
            "  0.9,                     !- Thermal Absorptance",
            "  0.7,                     !- Solar Absorptance",
            "  0.7;                     !- Visible Absorptance",
            "MaterialProperty:HeatAndMoistureTransfer:Settings,",
            "  Concrete,                !- Material Name",
            "  0.76,                    !- Porosity {m3/m3}",
            "  0.01;                    !- Initial Water Content Ratio {kg/kg}",
            "MaterialProperty:HeatAndMoistureTransfer:SorptionIsotherm,",
            "  Concrete,                !- Material Name",
            "  10,                      !- Number of Isotherm Coordinates",
            "  0.202,                   !- Relative Humidity Fraction 1 {dimensionless}",
            "  19.665,                  !- Moisture Content 1 {kg/m3}",
            "  0.2205,                  !- Relative Humidity Fraction 2 {dimensionless}",
            "  22.31,                   !- Moisture Content 2 {kg/m3}",
            "  0.449,                   !- Relative Humidity Fraction 3 {dimensionless}",
            "  38.4675,                 !- Moisture Content 3 {kg/m3}",
            "  0.454,                   !- Relative Humidity Fraction 4 {dimensionless}",
            "  38.4675,                 !- Moisture Content 4 {kg/m3}",
            "  0.6506,                  !- Relative Humidity Fraction 5 {dimensionless}",
            "  54.165,                  !- Moisture Content 5 {kg/m3}",
            "  0.655,                   !- Relative Humidity Fraction 6 {dimensionless}",
            "  54.165,                  !- Moisture Content 6 {kg/m3}",
            "  0.824,                   !- Relative Humidity Fraction 7 {dimensionless}",
            "  72.565,                  !- Moisture Content 7 {kg/m3}",
            "  0.8725,                  !- Relative Humidity Fraction 8 {dimensionless}",
            "  85.1,                    !- Moisture Content 8 {kg/m3}",
            "  0.924,                   !- Relative Humidity Fraction 9 {dimensionless}",
            "  91.08,                   !- Moisture Content 9 {kg/m3}",
            "  0.964,                   !- Relative Humidity Fraction 10 {dimensionless}",
            "  100.28;                  !- Moisture Content 10 {kg/m3}",
            "MaterialProperty:HeatAndMoistureTransfer:Suction,",
            "  Concrete,                !- Material Name",
            "  5,                       !- Number of Suction points",
            "  0,                       !- Moisture Content 1 {kg/m3}",
            "  0,                       !- Liquid Transport Coefficient 1 {m2/s}",
            "  72,                      !- Moisture Content 2 {kg/m3}",
            "  0.0000000000741,         !- Liquid Transport Coefficient 2 {m2/s}",
            "  85,                      !- Moisture Content 3 {kg/m3}",
            "  0.000000000253,          !- Liquid Transport Coefficient 3 {m2/s}",
            "  100,                     !- Moisture Content 4 {kg/m3}",
            "  0.00000000101,           !- Liquid Transport Coefficient 4 {m2/s}",
            "  118,                     !- Moisture Content 5 {kg/m3}",
            "  0.00000000128;           !- Liquid Transport Coefficient 5 {m2/s}",
            "MaterialProperty:HeatAndMoistureTransfer:Redistribution,",
            "  Concrete,                !- Material Name",
            "  5,                       !- Number of Redistribution points",
            "  0,                       !- Moisture Content 1 {kg/m3}",
            "  0,                       !- Liquid Transport Coefficient 1 {m2/s}",
            "  72,                      !- Moisture Content 2 {kg/m3}",
            "  0.00000000000741,        !- Liquid Transport Coefficient 2 {m2/s}",
            "  85,                      !- Moisture Content 3 {kg/m3}",
            "  0.0000000000253,         !- Liquid Transport Coefficient 3 {m2/s}",
            "  100,                     !- Moisture Content 4 {kg/m3}",
            "  0.000000000101,          !- Liquid Transport Coefficient 4 {m2/s}",
            "  118,                     !- Moisture Content 5 {kg/m3}",
            "  0.000000000128;          !- Liquid Transport Coefficient 5 {m2/s}",
            "MaterialProperty:HeatAndMoistureTransfer:Diffusion,",
            "  Concrete,                !- Material Name",
            "  1,                       !- Number of Data Pairs",
            "  0,                       !- Relative Humidity Fraction 1 {dimensionless}",
            std::format("  {};  !- Water Vapor Diffusion Resistance Factor 1", vaporResistanceFactor),
            "MaterialProperty:HeatAndMoistureTransfer:ThermalConductivity,",
            "  Concrete,                !- Material Name",
            "  2,                       !- Number of Thermal Coordinates",
            "  0,                       !- Moisture Content 1 {kg/m3}",
            "  1.6,                     !- Thermal Conductivity 1 {W/m-K}",
            "  180,                     !- Moisture Content 2 {kg/m3}",
            "  2.602;                   !- Thermal Conductivity 2 {W/m-K}",
        });
        ASSERT_TRUE(process_idf(idf_objects));

        bool errorsFound = false;
        Material::GetMaterialData(*state, errorsFound);
        ASSERT_FALSE(errorsFound);

        state->dataConstruction->Construct.allocate(1);
        auto &constr = state->dataConstruction->Construct(1);
        constr.Name = "HAMT CONCRETE WALL";
        constr.TotLayers = 1;
        constr.LayerPoint(1) = Material::GetMaterialNum(*state, "CONCRETE");

        auto &s_surf = state->dataSurface;
        s_surf->TotSurfaces = numWalls;
        s_surf->Surface.allocate(numWalls);
        s_surf->SurfHighTempErrCount.dimension(numWalls, 0);
        s_surf->SurfLowTempErrCount.dimension(numWalls, 0);
        for (int sid = 1; sid <= numWalls; ++sid) {
            auto &surf = s_surf->Surface(sid);
            surf.Name = std::format("WALL {}", sid);
            surf.Class = DataSurfaces::SurfaceClass::Wall;
            surf.HeatTransSurf = true;
            surf.HeatTransferAlgorithm = DataSurfaces::HeatTransferModel::HAMT;
            surf.Construction = 1;
            surf.Area = 10.0;
            surf.ExtBoundCond = DataSurfaces::ExternalEnvironment;
            surf.Zone = 1;
            surf.spaceNum = 1;
        }

        state->dataGlobal->TimeStepZone = 0.25;
        state->dataEnvrn->OutBaroPress = 101325.0;
        HeatBalanceHAMTManager::GetHeatBalHAMTInput(*state);
        HeatBalanceHAMTManager::InitHeatBalHAMT(*state);

        auto &s_mst = state->dataMstBal;
        auto &s_hbs = state->dataHeatBalSurf;
        for (Array1D<Real64> *values : {&s_mst->TempOutsideAirFD,
                                        &s_mst->RhoVaporAirOut,
                                        &s_mst->RhoVaporAirIn,
                                        &s_mst->RhoVaporSurfIn,
                                        &s_mst->HConvExtFD,
                                        &s_mst->HMassConvExtFD,
                                        &s_mst->HConvInFD,
                                        &s_mst->HMassConvInFD,
                                        &s_mst->HSkyFD,
                                        &s_mst->HGrndFD,
                                        &s_mst->HAirFD,
                                        &s_hbs->SurfOpaqQRadSWOutAbs,
                                        &s_hbs->SurfOpaqQRadSWInAbs,
                                        &s_hbs->SurfQdotRadNetLWInPerArea,
                                        &s_hbs->SurfQdotRadHVACInPerArea,
                                        &s_hbs->SurfQAdditionalHeatSourceInside,
                                        &state->dataHeatBal->SurfQdotRadIntGainsInPerArea}) {
            values->dimension(numWalls, 0.0);
        }
        // Mass transfer coefficients from the Lewis analogy, h / (rho * cp) for air
        s_mst->HConvExtFD = hConvOut;
        s_mst->HMassConvExtFD = hConvOut / (1.2 * 1006.0);
        s_mst->HConvInFD = hConvIn;
        s_mst->HMassConvInFD = hConvIn / (1.2 * 1006.0);

        state->dataZoneTempPredictorCorrector->spaceHeatBalance.allocate(1);
        state->dataGlobal->WarmupFlag = false;
        state->dataGlobal->BeginEnvrnFlag = true;
    }

    void setOutdoorAir(int const sid, Real64 const temp, Real64 const rh)
    {
        state->dataMstBal->TempOutsideAirFD(sid) = temp;
        state->dataMstBal->RhoVaporAirOut(sid) = Psychrometrics::PsyRhovFnTdbRh(*state, temp, rh);
        state->dataEnvrn->SkyTemp = temp;
    }

    void setIndoorAir(Real64 const temp, Real64 const rh)
    {
        state->dataZoneTempPredictorCorrector->spaceHeatBalance(1).MAT = temp;
        state->dataMstBal->RhoVaporAirIn = Psychrometrics::PsyRhovFnTdbRh(*state, temp, rh);
    }

    // Solve one zone timestep for a wall and accept it, as the surface heat balance does once the zone has converged
    void solveTimestep(int const sid)
    {
        HeatBalanceHAMTManager::CalcHeatBalHAMT(*state, sid, insideFaceTemp, outsideFaceTemp);
        HeatBalanceHAMTManager::UpdateHeatBalHAMT(*state, sid);
    }
};

} // namespace

TEST_F(HAMTWallFixture, HeatBalanceHAMTManager_WallApproachesSteadyConduction)
{
    ASSERT_NO_FATAL_FAILURE(setUpWalls(1));
    Real64 constexpr tOut = 10.0;
    Real64 constexpr tIn = 20.0;
    Real64 constexpr rh = 0.4;
    setOutdoorAir(1, tOut, rh);
    setIndoorAir(tIn, rh);
    auto const &s_hbh = state->dataHeatBalHAMTMgr;

    // The first timestep of the environment starts every cell at the material's initial temperature and water content
    solveTimestep(1);
    Real64 const initialWaterContent = s_hbh->watertot(1);
    state->dataGlobal->BeginEnvrnFlag = false;
    for (int step = 2; step <= 8 * 96; ++step) { // eight days of 15-minute timesteps
        solveTimestep(1);
    }

    // Both faces lie between the outdoor and indoor air temperatures, and temperature rises steadily through the wall
    EXPECT_GT(outsideFaceTemp, tOut);
    EXPECT_LT(outsideFaceTemp, insideFaceTemp);
    EXPECT_LT(insideFaceTemp, tIn);
    for (int cid = s_hbh->Extcell(1); cid < s_hbh->Intcell(1); ++cid) {
        EXPECT_LT(s_hbh->cells(cid).temp, s_hbh->cells(cid + 1).temp);
    }

    // After eight days the face temperatures match steady conduction through the two convection films and the cells, using the
    // moisture-dependent conductivity of each cell. They differ by about 0.01 C because the solver stops iterating once cell
    // temperatures change by less than 0.002 C, and because latent heat is released as the wall takes up moisture.
    Real64 cellResistance = 0.0;
    for (int cid = s_hbh->Extcell(1) + 1; cid < s_hbh->Intcell(1); ++cid) {
        auto const &cell = s_hbh->cells(cid);
        cellResistance += cell.length(1) / cell.wthermalc;
    }
    Real64 const heatFlux = (tIn - tOut) / (1.0 / hConvOut + cellResistance + 1.0 / hConvIn);
    EXPECT_NEAR(insideFaceTemp, tIn - heatFlux / hConvIn, 0.05);
    EXPECT_NEAR(outsideFaceTemp, tOut + heatFlux / hConvOut, 0.05);

    // The wall starts drier (0.01 kg/kg, about 23% RH) than the 40% RH air on both sides, so it takes up moisture
    EXPECT_GT(s_hbh->watertot(1), initialWaterContent);

    // Each material cell's cached vapor diffusivity matches its final temperature
    for (int cid = s_hbh->firstcell(1); cid <= s_hbh->lastcell(1); ++cid) {
        auto const &cell = s_hbh->cells(cid);
        if (cell.matid > 0) {
            EXPECT_DOUBLE_EQ(cell.wvdcp1, HeatBalanceHAMTManager::WVDC(cell.tempp1, state->dataEnvrn->OutBaroPress));
        }
    }
}

TEST_F(HAMTWallFixture, HeatBalanceHAMTManager_RefreshesVaporDiffusivityDuringHeatSweep)
{
    // Use a low vapor resistance to make the transient heat balance sensitive to vapor transport.
    ASSERT_NO_FATAL_FAILURE(setUpWalls(1, 2.0));
    setOutdoorAir(1, 45.0, 0.95);
    setIndoorAir(22.0, 0.35);
    for (int step = 0; step < 4; ++step) { // one hour at 15 minutes per timestep
        solveTimestep(1);
        state->dataGlobal->BeginEnvrnFlag = false;
    }

    setOutdoorAir(1, 5.0, 0.15);
    solveTimestep(1);

    // Face temperatures on the first cooler timestep from the solver that recomputed WVDC for every neighbor.
    EXPECT_NEAR(20.34909324, outsideFaceTemp, 1e-6);
    EXPECT_NEAR(17.49387022, insideFaceTemp, 1e-6);
}

TEST_F(HAMTWallFixture, HeatBalanceHAMTManager_TemperatureLimitCheckUsesOwnCells)
{
    ASSERT_NO_FATAL_FAILURE(setUpWalls(2));
    setOutdoorAir(1, 10.0, 0.4);
    setOutdoorAir(2, 10.0, 0.4);
    setIndoorAir(20.0, 0.4);
    state->dataHeatBalSurf->MaxSurfaceTempLimit = 30.0; // a high-temperature warning limit that is easy to cross
    EXPECT_FALSE(has_err_output(true));

    solveTimestep(1);
    solveTimestep(2);
    state->dataGlobal->BeginEnvrnFlag = false;
    EXPECT_FALSE(has_err_output(true));

    // A cell of wall 2 above the limit does not belong to wall 1, so solving wall 1 reports nothing
    auto &s_hbh = state->dataHeatBalHAMTMgr;
    s_hbh->cells(s_hbh->Intcell(2) - 1).tempp1 = 40.0;
    solveTimestep(1);
    EXPECT_FALSE(has_err_output(true));

    // Outdoor air above the limit at wall 1 is reported for wall 1
    setOutdoorAir(1, 35.0, 0.4);
    solveTimestep(1);
    EXPECT_TRUE(compare_err_stream_substring("HAMT: Temperature (high) out of bounds (35.00) for surface=WALL 1"));
}

TEST_F(HAMTWallFixture, HeatBalanceHAMTManager_NaNPreservesFatalMinimumTemperature)
{
    ASSERT_NO_FATAL_FAILURE(setUpWalls(1));
    setOutdoorAir(1, 10.0, 0.4);
    setIndoorAir(10.0, 0.4);

    // The scan encounters the cold sky cell, then a NaN inside face, then the finite indoor air temperature.
    state->dataEnvrn->SkyTemp = -260.0;
    state->dataHeatBalSurf->SurfQAdditionalHeatSourceInside(1) = std::numeric_limits<Real64>::quiet_NaN();

    // Allow the intentional NaN to reach the temperature check in builds that trap floating-point exceptions.
    std::fenv_t savedEnv;
    ASSERT_EQ(0, std::feholdexcept(&savedEnv));
    EXPECT_THROW(HeatBalanceHAMTManager::CalcHeatBalHAMT(*state, 1, insideFaceTemp, outsideFaceTemp), FatalError);
    ASSERT_EQ(0, std::fesetenv(&savedEnv));
    auto const &hamt = *state->dataHeatBalHAMTMgr;
    EXPECT_TRUE(std::isnan(hamt.cells(hamt.Intcell(1)).tempp1));
    EXPECT_TRUE(compare_err_stream_substring("Temperature (low) out of bounds ( -260.00) for surface=WALL 1"));
}
