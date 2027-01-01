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
// Google Test Headers
#include <gtest/gtest.h>

// EnergyPlus Headers
#include "Fixtures/EnergyPlusFixture.hh"
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataEnvironment.hh>
#include <EnergyPlus/FluidProperties.hh>
#include <EnergyPlus/Plant/DataPlant.hh>
#include <EnergyPlus/PondGroundHeatExchanger.hh>
#include <EnergyPlus/Psychrometrics.hh>

using namespace EnergyPlus;

TEST_F(EnergyPlusFixture, PondGroundHeatExchanger_EvaporationFlux)
{
    state->init_state(*state);

    // pond, air, sky and ground at one temperature, no sun, no wind, no flow: only evaporation is left
    state->dataEnvrn->OutDryBulbTemp = 25.0;
    state->dataEnvrn->OutWetBulbTemp = 18.0;
    state->dataEnvrn->OutBaroPress = 101325.0;
    state->dataEnvrn->SkyTemp = 25.0;
    state->dataEnvrn->GroundTemp[(int)DataEnvironment::GroundTempType::Deep] = 25.0;
    state->dataEnvrn->SunIsUp = false;

    state->dataPlnt->PlantLoop.allocate(1);
    state->dataPlnt->PlantLoop(1).glycol = Fluid::GetWater(*state);

    PondGroundHeatExchanger::PondGroundHeatExchangerData pond;
    pond.plantLoc.loop = &state->dataPlnt->PlantLoop(1);
    pond.water = Fluid::GetWater(*state);
    pond.Area = 1000.0;
    pond.Depth = 2.0;
    pond.GrndConductivity = 1.0;
    pond.TubeInDiameter = 0.02;
    pond.TubeOutDiameter = 0.025;
    pond.TubeConductivity = 0.4;
    pond.NumCircuits = 10;
    pond.CircuitLength = 50.0;
    pond.InletTemp = 25.0;
    pond.MassFlowRate = 0.0;

    Real64 const HumRatioAir = Psychrometrics::PsyWFnTdbTwbPb(*state, 25.0, 18.0, 101325.0);
    Real64 const HumRatioFilm = Psychrometrics::PsyWFnTdbTwbPb(*state, 25.0, 25.0, 101325.0);
    // 11.58 W/m2-K: ASHRAE simple coefficient for a very rough surface in still air
    Real64 const FluxEvap = std::pow(0.71 / 0.6, 2.0 / 3.0) * 11.58 / Psychrometrics::PsyCpAirFnW(HumRatioAir) * (HumRatioFilm - HumRatioAir) *
                            Psychrometrics::PsyHfgAirFnWTdb(HumRatioAir, 25.0);

    EXPECT_NEAR(pond.CalcTotalFLux(*state, 25.0), -pond.Area * FluxEvap, 1.0);

    // saturated air at 25 C over a pond at 20 C, sky and ground at pond temperature: water condenses, convection warms the pond
    state->dataEnvrn->OutWetBulbTemp = 25.0;
    state->dataEnvrn->SkyTemp = 20.0;
    state->dataEnvrn->GroundTemp[(int)DataEnvironment::GroundTempType::Deep] = 20.0;
    Real64 const HumRatioSat = Psychrometrics::PsyWFnTdbTwbPb(*state, 25.0, 25.0, 101325.0);
    Real64 const HumRatioPond = Psychrometrics::PsyWFnTdbTwbPb(*state, 20.0, 20.0, 101325.0);
    Real64 const FluxCond = std::pow(0.71 / 0.6, 2.0 / 3.0) * 11.58 / Psychrometrics::PsyCpAirFnW(HumRatioSat) * (HumRatioPond - HumRatioSat) *
                            Psychrometrics::PsyHfgAirFnWTdb(HumRatioSat, 25.0);

    EXPECT_NEAR(pond.CalcTotalFLux(*state, 20.0), -pond.Area * (11.58 * (20.0 - 25.0) + FluxCond), 1.0);
}
