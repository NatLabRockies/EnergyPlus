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

#include <gtest/gtest.h>

#include "Fixtures/EnergyPlusFixture.hh"
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataHVACGlobals.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/DataWater.hh>
#include <EnergyPlus/Plant/DataPlant.hh>

#include <EnergyPlus/PackagedThermalStorageCoil.hh>
#include <EnergyPlus/Psychrometrics.hh>

using namespace EnergyPlus;
using namespace EnergyPlus::PackagedThermalStorageCoil;

TEST_F(EnergyPlusFixture, PackagedThermalStorageCoil_EvaporativeCondenserWaterUseIsNonnegative)
{
    state->dataPackagedThermalStorageCoil->TESCoil.allocate(1);
    auto &coil = state->dataPackagedThermalStorageCoil->TESCoil(1);
    coil.CondenserRuntimeFraction = 0.5;

    state->dataLoopNodes->Node.allocate(1);
    auto &inlet = state->dataLoopNodes->Node(1);
    inlet.Temp = 23.424666666666667;
    inlet.HumRat = 0.018647226741762196;
    inlet.MassFlowRate = 1.414505006784099;
    state->dataHVACGlobal->TimeStepSysSec = 600.0;

    Real64 constexpr nearSaturationHumidityRatio = 0.018647208013915225;
    UpdateEvaporativeCondenserWaterUse(*state, 1, nearSaturationHumidityRatio, 1);
    EXPECT_DOUBLE_EQ(0.0, coil.EvapWaterConsumpRate);
    EXPECT_DOUBLE_EQ(0.0, coil.EvapWaterConsump);

    Real64 constexpr humidifiedAirHumidityRatio = 0.021;
    Real64 const expectedRate =
        (humidifiedAirHumidityRatio - inlet.HumRat) * inlet.MassFlowRate / Psychrometrics::RhoH2O(inlet.Temp) * coil.CondenserRuntimeFraction;
    UpdateEvaporativeCondenserWaterUse(*state, 1, humidifiedAirHumidityRatio, 1);
    EXPECT_DOUBLE_EQ(expectedRate, coil.EvapWaterConsumpRate);
    EXPECT_DOUBLE_EQ(expectedRate * state->dataHVACGlobal->TimeStepSysSec, coil.EvapWaterConsump);

    state->dataWaterData->WaterStorage.allocate(1);
    auto &tank = state->dataWaterData->WaterStorage(1);
    tank.VdotRequestDemand.allocate(1);
    tank.VdotAvailDemand.allocate(1);
    tank.VdotAvailDemand(1) = expectedRate / 2.0;
    coil.EvapWaterSupplyMode = EvapWaterSupply::WaterSupplyFromTank;
    coil.EvapWaterSupTankID = 1;
    coil.EvapWaterTankDemandARRID = 1;

    UpdateEvaporativeCondenserWaterUse(*state, 1, nearSaturationHumidityRatio, 1);
    EXPECT_DOUBLE_EQ(0.0, tank.VdotRequestDemand(1));
    EXPECT_DOUBLE_EQ(0.0, coil.EvapWaterConsump);
    EXPECT_DOUBLE_EQ(0.0, coil.EvapWaterStarvMakup);

    UpdateEvaporativeCondenserWaterUse(*state, 1, humidifiedAirHumidityRatio, 1);
    EXPECT_DOUBLE_EQ(expectedRate, tank.VdotRequestDemand(1));
    EXPECT_DOUBLE_EQ(expectedRate / 2.0, coil.EvapWaterConsumpRate);
    EXPECT_DOUBLE_EQ(expectedRate / 2.0, coil.EvapWaterStarvMakupRate);
}
