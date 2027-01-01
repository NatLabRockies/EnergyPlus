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

#include "Fixtures/EnergyPlusFixture.hh"

#include <EnergyPlus/CurveManager.hh>
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataEnvironment.hh>
#include <EnergyPlus/DataHVACGlobals.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/Plant/DataPlant.hh>
#include <EnergyPlus/Psychrometrics.hh>

#include <EnergyPlus/PackagedThermalStorageCoil.hh>

using namespace EnergyPlus;
using namespace EnergyPlus::PackagedThermalStorageCoil;

class PackagedThermalStorageEvaporativeModesFixture : public EnergyPlusFixture
{
protected:
    void SetUp() override
    {
        EnergyPlusFixture::SetUp();
        state->dataHVACGlobal->TimeStepSysSec = 600.0;
        state->dataEnvrn->OutBaroPress = 101325.0;
        state->dataLoopNodes->Node.allocate(5);
        state->dataPackagedThermalStorageCoil->TESCoil.allocate(1);
        auto &coil = state->dataPackagedThermalStorageCoil->TESCoil(1);
        coil.CondAirInletNodeNum = 1;
        coil.CondAirOutletNodeNum = 2;
        coil.EvapAirInletNodeNum = 3;
        coil.EvapAirOutletNodeNum = 4;
        coil.StorageAmbientNodeNum = 5;
        coil.CondenserType = TESCondenserType::Evap;
        coil.CondenserAirMassFlow = 1.5;
        coil.EvapCondEffect = 0.7;
        coil.EvapCondPumpElecNomPower = 75.0;
        coil.RatedEvapAirMassFlowRate = 1.0;
        coil.StorageMedia = MediaType::Ice;
        coil.IceStorageCapacity = 1200000.0;
        coil.IceFracRemain = 0.75;
        coil.IceFracRemainLastTimestep = 0.75;

        auto &condIn = state->dataLoopNodes->Node(1);
        condIn.Temp = 35.0;
        condIn.HumRat = 0.008;
        condIn.Press = 100000.0;
        condIn.Enthalpy = Psychrometrics::PsyHFnTdbW(condIn.Temp, condIn.HumRat);
        auto &evapIn = state->dataLoopNodes->Node(3);
        evapIn.Temp = 26.0;
        evapIn.HumRat = 0.012;
        evapIn.Enthalpy = Psychrometrics::PsyHFnTdbW(evapIn.Temp, evapIn.HumRat);
        evapIn.MassFlowRate = 1.0;
        state->dataLoopNodes->Node(5).Temp = 25.0;
    }

    int addConstantCurve(std::string const &name, Curve::CurveType type, int dimensions, Real64 value)
    {
        auto *curve = Curve::AddCurve(*state, name);
        curve->curveType = type;
        curve->numDims = dimensions;
        for (int dim = 0; dim < dimensions; ++dim) {
            curve->inputLimits[dim].min = -100.0;
            curve->inputLimits[dim].max = 100.0;
        }
        curve->coeff[0] = value;
        return curve->Num;
    }

    void expectRunningCondenser(Real64 runtime)
    {
        auto const &coil = state->dataPackagedThermalStorageCoil->TESCoil(1);
        auto const &condIn = state->dataLoopNodes->Node(1);
        auto const &condOut = state->dataLoopNodes->Node(2);
        Real64 const humidityGain = condOut.HumRat - condIn.HumRat;
        ASSERT_GT(humidityGain, 0.0);
        EXPECT_GT(condOut.MassFlowRate, 0.0);
        EXPECT_GT(condOut.Enthalpy, condIn.Enthalpy);
        EXPECT_DOUBLE_EQ(runtime, coil.CondenserRuntimeFraction);
        Real64 const seconds = state->dataHVACGlobal->TimeStepSysSec;
        Real64 const waterVolume = humidityGain * condIn.MassFlowRate / Psychrometrics::RhoH2O(condIn.Temp) * runtime * seconds;
        EXPECT_NEAR(waterVolume, coil.EvapWaterConsump, 1.0e-12);
        EXPECT_DOUBLE_EQ(75.0 * runtime, coil.EvapCondPumpElecPower);
        EXPECT_DOUBLE_EQ(75.0 * runtime * seconds, coil.EvapCondPumpElecConsumption);
    }

    void expectIdleCondenser()
    {
        auto const &coil = state->dataPackagedThermalStorageCoil->TESCoil(1);
        EXPECT_DOUBLE_EQ(0.0, coil.CondenserRuntimeFraction);
        EXPECT_DOUBLE_EQ(0.0, coil.EvapWaterConsump);
        EXPECT_DOUBLE_EQ(0.0, coil.EvapCondPumpElecPower);
        EXPECT_DOUBLE_EQ(0.0, coil.EvapCondPumpElecConsumption);
    }
};

TEST_F(PackagedThermalStorageEvaporativeModesFixture, CoolingAndDischargeEvaporativeCondenserUsesCompressorRuntime)
{
    auto &coil = state->dataPackagedThermalStorageCoil->TESCoil(1);
    int const unityOne = addConstantCurve("Unity1D", Curve::CurveType::Linear, 1, 1.0);
    int const unityThree = addConstantCurve("Unity3D", Curve::CurveType::TriQuadratic, 3, 1.0);
    int const dischargePartLoad = addConstantCurve("DischargePLF", Curve::CurveType::Linear, 1, 0.8);
    coil.CoolingAndDischargeRatedTotCap = 6000.0;
    coil.CoolingAndDischargeRatedDischargeCap = 1000.0;
    coil.CoolingAndDischargeRatedSHR = 0.75;
    coil.CoolingAndDischargeCoolingRatedCOP = 3.0;
    coil.CoolingAndDischargeDischargingRatedCOP = 10.0;
    coil.CoolingAndDischargeCoolingCapFTempCurve = unityThree;
    coil.CoolingAndDischargeCoolingCapFFlowCurve = unityOne;
    coil.CoolingAndDischargeCoolingEIRFTempCurve = unityThree;
    coil.CoolingAndDischargeCoolingEIRFFlowCurve = unityOne;
    coil.CoolingAndDischargeCoolingPLFFPLRCurve = unityOne;
    coil.CoolingAndDischargeDischargingCapFTempCurve = unityThree;
    coil.CoolingAndDischargeDischargingCapFFlowCurve = unityOne;
    coil.CoolingAndDischargeDischargingCapFEvapPLRCurve = dischargePartLoad;
    coil.CoolingAndDischargeDischargingEIRFTempCurve = unityThree;
    coil.CoolingAndDischargeDischargingEIRFFLowCurve = unityOne;
    coil.CoolingAndDischargeSHRFTempCurve = unityThree;
    coil.CoolingAndDischargeSHRFFlowCurve = unityOne;

    CalcTESCoilCoolingAndDischargeMode(*state, 1, HVAC::FanOp::Cycling, 0.5);
    ASSERT_GT(coil.QdotTES, 0.0);
    EXPECT_GT(coil.RuntimeFraction, 0.5);
    expectRunningCondenser(0.5);

    CalcTESCoilCoolingAndDischargeMode(*state, 1, HVAC::FanOp::Cycling, 0.0);
    expectIdleCondenser();
}

TEST_F(PackagedThermalStorageEvaporativeModesFixture, ChargeOnlyEvaporativeCondenserUsesStorageLimitedRuntime)
{
    auto &coil = state->dataPackagedThermalStorageCoil->TESCoil(1);
    int const unityTwo = addConstantCurve("Unity2D", Curve::CurveType::BiQuadratic, 2, 1.0);
    coil.ChargeOnlyChargingCapFTempCurve = unityTwo;
    coil.ChargeOnlyChargingEIRFTempCurve = unityTwo;
    coil.ChargeOnlyRatedCapacity = 1000.0;
    coil.ChargeOnlyRatedCOP = 3.0;

    CalcTESCoilChargeOnlyMode(*state, 1);
    ASSERT_LT(coil.QdotTES, 0.0);
    EXPECT_DOUBLE_EQ(0.5, coil.RuntimeFraction);
    expectRunningCondenser(0.5);

    coil.IceFracRemainLastTimestep = 1.0;
    CalcTESCoilChargeOnlyMode(*state, 1);
    expectIdleCondenser();
}
