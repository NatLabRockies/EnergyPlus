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

#ifndef HeatBalanceInternalHeatGains_hh_INCLUDED
#define HeatBalanceInternalHeatGains_hh_INCLUDED

// EnergyPlus Headers
#include <EnergyPlus/Data/BaseData.hh>
#include <EnergyPlus/EnergyPlus.hh>

namespace EnergyPlus {

Real64 zoneInternalGainSpaceFraction(EnergyPlusData const &state, int zoneNum, int spaceNum);

void SetupZoneInternalGain(EnergyPlusData &state,
                           int ZoneNum,
                           std::string_view const cComponentName, // user unique name for device
                           DataHeatBalance::IntGainType IntGainCompType,
                           Real64 *ConvectionGainRate = nullptr, // pointer target for remote convection gain value to be accessed
                           Real64 *ReturnAirConvectionGainRate = nullptr,
                           Real64 *ThermalRadiationGainRate = nullptr, // pointer target for remote IR radiation gain value to be accessed
                           Real64 *LatentGainRate = nullptr,
                           Real64 *ReturnAirLatentGainRate = nullptr,
                           Real64 *CarbonDioxideGainRate = nullptr,
                           Real64 *GenericContamGainRate = nullptr,
                           int RetNodeNum = 0 // for return air heat gains
);

// Returns the device index in this space, or zero if registration failed.
int SetupSpaceInternalGain(EnergyPlusData &state,
                           int SpaceNum,
                           Real64 SpaceGainFraction,              // Fraction of gain value assigned to this space
                           std::string_view const cComponentName, // user unique name for device
                           DataHeatBalance::IntGainType IntGainCompType,
                           Real64 *ConvectionGainRate = nullptr, // pointer target for remote convection gain value to be accessed
                           Real64 *ReturnAirConvectionGainRate = nullptr,
                           Real64 *ThermalRadiationGainRate = nullptr, // pointer target for remote IR radiation gain value to be accessed
                           Real64 *LatentGainRate = nullptr,
                           Real64 *ReturnAirLatentGainRate = nullptr,
                           Real64 *CarbonDioxideGainRate = nullptr,
                           Real64 *GenericContamGainRate = nullptr,
                           int RetNodeNum = 0 // for return air heat gains
);

// Gains from equipment that represents the total for all copies of a multiplied zone (e.g., one water heater or one
// refrigeration rack serving the whole building) should be distributed across the multiplied zones/spaces.
// The space gain fraction is divided by the zone multiplier so the gain is not counted again by the multiplier.
static constexpr std::array<DataHeatBalance::IntGainType, 13> AdjustTankLossMultipliers = {
    DataHeatBalance::IntGainType::WaterHeaterMixed,
    DataHeatBalance::IntGainType::WaterHeaterStratified,
    DataHeatBalance::IntGainType::ThermalStorageChilledWaterMixed,
    DataHeatBalance::IntGainType::ThermalStorageChilledWaterStratified,
    DataHeatBalance::IntGainType::RefrigerationCompressorRack,
    DataHeatBalance::IntGainType::RefrigerationSystemAirCooledCondenser,
    DataHeatBalance::IntGainType::RefrigerationTransSysAirCooledGasCooler,
    DataHeatBalance::IntGainType::RefrigerationSystemSuctionPipe,
    DataHeatBalance::IntGainType::RefrigerationTransSysSuctionPipeMT,
    DataHeatBalance::IntGainType::RefrigerationTransSysSuctionPipeLT,
    DataHeatBalance::IntGainType::RefrigerationSecondaryReceiver,
    DataHeatBalance::IntGainType::RefrigerationSecondaryPipe,
    DataHeatBalance::IntGainType::RefrigerationWalkIn};

struct HeatBalInternalHeatGainsData : BaseGlobalStruct
{

    void init_constant_state([[maybe_unused]] EnergyPlusData &state) override
    {
    }

    void init_state([[maybe_unused]] EnergyPlusData &state) override
    {
    }

    void clear_state() override
    {
    }
};

} // namespace EnergyPlus

#endif
