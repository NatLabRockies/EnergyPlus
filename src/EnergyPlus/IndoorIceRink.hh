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

#ifndef EnergyPlus_IndoorIceRink_hh_INCLUDED
#define EnergyPlus_IndoorIceRink_hh_INCLUDED

#include <EnergyPlus/Data/BaseData.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/Plant/PlantLocation.hh>
#include <EnergyPlus/PlantComponent.hh>
#include <EnergyPlus/ScheduleManager.hh>

#include <ObjexxFCL/Array1D.hh>

#include <optional>

namespace EnergyPlus::IndoorIceRink {

struct IceRinkData : PlantComponent
{
    std::string Name;
    std::string SurfaceName;
    std::string InletNodeName;
    std::string OutletNodeName;
    int SurfaceNum = 0;
    int InletNodeNum = 0;
    int OutletNodeNum = 0;
    PlantLocation plantLoc;
    Sched::Schedule *availabilitySched = nullptr;
    Sched::Schedule *iceSurfaceTempSched = nullptr;
    Sched::Schedule *resurfacingSched = nullptr;
    Real64 DesignVolFlowRate = 0.0;
    Real64 IceThickness = 0.0;
    Real64 IceConductivity = 0.0;
    Real64 HeatExchangerEffectiveness = 0.0;
    Real64 ResurfacingWaterMass = 0.0;
    Real64 ResurfacingWaterTemperature = 0.0;
    Real64 ResurfacingDuration = 0.0;
    Real64 CoolingRate = 0.0;
    Real64 CoolingEnergy = 0.0;
    Real64 MassFlowRate = 0.0;
    Real64 IceSurfaceTemperature = 0.0;
    Real64 PlantInletTemperature = 0.0;
    Real64 PlantOutletTemperature = 0.0;
    Real64 ResurfacingHeatRate = 0.0;
    bool PlantScanFlag = true;
    bool OutputVariablesSet = false;

    static PlantComponent *factory(EnergyPlusData &state, std::string const &objectName);

    void simulate(EnergyPlusData &state,
                  const PlantLocation &calledFromLocation,
                  bool FirstHVACIteration,
                  Real64 &CurLoad,
                  bool RunFlag) override;
    void oneTimeInit(EnergyPlusData &state) override;
};

// Steady one-dimensional conduction through a homogeneous ice layer. The result is positive
// from ice to slab; this calculation does not represent slab heat storage or brine-side exchange.
std::optional<Real64> iceToSlabHeatTransferRate(Real64 iceConductivity,
                                                Real64 rinkArea,
                                                Real64 iceThickness,
                                                Real64 iceTemperature,
                                                Real64 slabTemperature);

// Time-average heat input required to cool resurfacing water to freezing, freeze it, then cool the ice.
std::optional<Real64> resurfacingHeatRate(Real64 waterMass,
                                          Real64 waterTemperature,
                                          Real64 iceSurfaceTemperature,
                                          Real64 durationSeconds,
                                          Real64 scheduleFraction);

void GetIndoorIceRink(EnergyPlusData &state);

} // namespace EnergyPlus::IndoorIceRink

namespace EnergyPlus {

struct IndoorIceRinkData : BaseGlobalStruct
{
    bool getInput = true;
    Array1D<IndoorIceRink::IceRinkData> Rinks;
    Array1D<Real64> SurfaceHeatFlux;

    void clear_state() override
    {
        this->getInput = true;
        this->Rinks.deallocate();
        this->SurfaceHeatFlux.deallocate();
    }

    void init_constant_state([[maybe_unused]] EnergyPlusData &state) override
    {
    }

    void init_state([[maybe_unused]] EnergyPlusData &state) override
    {
    }
};

} // namespace EnergyPlus

#endif
