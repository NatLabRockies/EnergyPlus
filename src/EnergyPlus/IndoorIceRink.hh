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

#ifndef IndoorIceRink_hh_INCLUDED
#define IndoorIceRink_hh_INCLUDED

// C++ Headers
#include <array>
#include <string>
#include <string_view>
#include <vector>

// EnergyPlus Headers
#include <EnergyPlus/Data/BaseData.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/EnergyPlus.hh>
#include <EnergyPlus/Plant/PlantLocation.hh>
#include <EnergyPlus/PlantComponent.hh>
#include <EnergyPlus/ScheduleManager.hh>

namespace EnergyPlus {

// Forward declarations
struct EnergyPlusData;
struct ErrorObjectHeader;

namespace IndoorIceRink {

    // What the flow rate of the fluid controls
    enum class ControlType
    {
        Invalid = -1,
        ConstantFlow,
        IceSurfaceTemperature,
        SlabTemperature,
        FluidOutletTemperature,
        Num
    };

    constexpr std::array<std::string_view, static_cast<int>(ControlType::Num)> controlTypeNamesUC = {
        "CONSTANTFLOW", "ICESURFACETEMPERATURE", "SLABTEMPERATURE", "FLUIDOUTLETTEMPERATURE"};

    // Enthalpies are relative to liquid water at 0 C, as in PsyHgAirFnWTdb
    constexpr Real64 heatOfFusion = 333430.0;         // Ice at 0 C [J/kg]
    constexpr Real64 iceSpecificHeat = 2080.0;        // Mean for ice between -5 C and 0 C [J/kg-K]
    constexpr Real64 waterSpecificHeat = 4190.0;      // Mean for water between 0 C and 60 C [J/kg-K]
    constexpr Real64 lewisNumberTwoThirds = 0.90;     // Lewis number to the power 2/3 for water vapor in air near 0 C [-]
    constexpr Real64 zoneSizingIceTemperature = -4.0; // Ice temperature in zone sizing when it has no setpoint [C]

    // Response of the floor to the heat flux added at the depth of the pipes (source) and the heat flux added by the water on the ice (film).
    // Both fluxes are positive when they heat the floor [W/m2].
    struct LinearResponse
    {
        Real64 constant = 0.0;
        Real64 perSource = 0.0;
        Real64 perFilm = 0.0;

        Real64 at(Real64 const source, Real64 const film) const
        {
            return this->constant + this->perSource * source + this->perFilm * film;
        }
    };

    // Response at the end of the zone time step, from the conduction transfer functions and the surface heat balance
    struct FloorResponse
    {
        LinearResponse pipeLevel;   // Mean temperature at the depth of the pipes [C]
        LinearResponse iceSurface;  // Ice surface temperature [C]
        LinearResponse surfaceFlux; // Heat flux conducted from the ice surface into the ice [W/m2]
    };

    // Heat exchange at the depth of the pipes: source = fixedFlux + conductance * (fluidTemp - pipe level temperature)
    struct PipeExchange
    {
        Real64 fixedFlux = 0.0;   // [W/m2]
        Real64 conductance = 0.0; // [W/m2-K]
        Real64 fluidTemp = 0.0;   // Fluid inlet temperature [C]
    };

    // Water on the ice and water vapor in the zone air during a zone time step, per unit of ice area
    struct SurfaceWater
    {
        bool icePresent = false;       // False out of season: no resurfacing, vapor transfer, freezing or melting
        Real64 timeStep = 0.0;         // [s]
        Real64 liquidStart = 0.0;      // Liquid water on the ice at the start of the time step [kg/m2]
        Real64 liquidMax = 0.0;        // Liquid water when all of the ice has melted [kg/m2]
        Real64 floodRate = 0.0;        // Resurfacing water [kg/m2-s]
        Real64 floodTemp = 0.0;        // [C]
        Real64 vaporConductance = 0.0; // Vapor transfer per unit of humidity ratio difference [kg/m2-s]
        Real64 airTemp = 0.0;          // [C]
        Real64 airHumRat = 0.0;        // [kgWater/kgDryAir]
    };

    // Rink floor at the end of a zone time step, per unit of ice area
    struct FloorSolution
    {
        Real64 sourceFlux = 0.0;     // Heat flux from the fluid to the floor, negative when the rink is cooled [W/m2]
        Real64 filmFlux = 0.0;       // Heat flux from resurfacing water, freezing, melting and vapor deposition [W/m2]
        Real64 vaporHeatFlux = 0.0;  // Part of the film heat flux from vapor deposition [W/m2]
        Real64 surfaceFlux = 0.0;    // Heat flux conducted from the ice surface into the ice [W/m2]
        Real64 pipeLevelTemp = 0.0;  // [C]
        Real64 iceSurfaceTemp = 0.0; // [C]
        Real64 surfaceHumRat = 0.0;  // Saturated air at the ice surface temperature [kgWater/kgDryAir]
        Real64 vaporRate = 0.0;      // Vapor deposition, negative for sublimation [kg/m2-s]
        Real64 freezingRate = 0.0;   // Freezing of liquid water, negative for melting [kg/m2-s]
        Real64 liquidMass = 0.0;     // Liquid water on the ice [kg/m2]
    };

    // Solve the heat balance of the pipes, the floor and the water on the ice for one zone time step
    FloorSolution solveFloor(EnergyPlusData &state, FloorResponse const &floor, PipeExchange const &pipes, SurfaceWater const &water);

    // Mean Nusselt number for flow in a pipe with a constant wall temperature
    Real64 pipeNusseltNumber(Real64 reynolds, Real64 prandtl, Real64 diameterOverLength);

    // Conduction resistance between the outside of a row of pipes and the mean temperature at the depth of the pipes, per unit of pipe length
    // [m-K/W]. It can be negative, because the top of a pipe is closer to the ice than its center.
    Real64 pipeRowResistance(Real64 pipeSpacing,
                             Real64 pipeOutsideDiameter,
                             Real64 conductivity,  // Of the floor around the pipes [W/m-K]
                             Real64 pipeResistance // Between the fluid and the outside of the pipe, per unit of pipe length [m-K/W]
    );

    // Heat flux per kelvin between the fluid at the inlet and the mean temperature at the depth of the pipes [W/m2-K]
    Real64 pipeExchangeConductance(Real64 capacityFlux,       // Mass flow rate * specific heat / ice area [W/m2-K]
                                   Real64 exchangeResistance, // Between the fluid and the depth of the pipes [m2-K/W]
                                   Real64 coverResistance     // Between the depth of the pipes and the ice surface [m2-K/W]
    );

    // Average over the zone time step of a value that changes with the system time step
    struct ZoneTimeStepAverage
    {
        Real64 average = 0.0;
        Real64 lastValue = 0.0;
        Real64 lastSysTimeElapsed = 0.0;
        Real64 lastTimeStepSys = 0.0;

        void add(EnergyPlusData const &state, Real64 value);
    };

    struct IceRinkData : public PlantComponent
    {
        // Input
        std::string name;
        Sched::Schedule *availSched = nullptr;
        int surfaceNum = 0;
        int inletNode = 0;
        int outletNode = 0;
        Real64 designVolFlowRate = 0.0; // For all of the rinks that the zone multipliers represent [m3/s]
        bool designVolFlowRateWasAutoSized = false;
        Real64 designHeatExtractionFlux = 0.0; // To size the design flow rate [W/m2]
        Real64 minFlowFraction = 0.0;
        Real64 pipeInsideDiameter = 0.0;  // [m]
        Real64 pipeOutsideDiameter = 0.0; // [m]
        Real64 pipeConductivity = 0.0;    // [W/m-K]
        Real64 circuitLength = 0.0;       // [m]
        ControlType controlType = ControlType::Invalid;
        Sched::Schedule *setpointSched = nullptr;    // [C]
        Sched::Schedule *resurfacingSched = nullptr; // Resurfacings per hour [1/hr]
        Real64 resurfacingDepth = 0.0;               // Water for one resurfacing, per unit of ice area [m]
        Real64 resurfacingTemp = 0.0;                // Water temperature at the ice [C]

        // From the surface and its construction
        int zoneNum = 0;
        int spaceNum = 0;
        Real64 area = 0.0;              // [m2]
        Real64 zoneMultiplier = 1.0;    // Product of the zone and zone list multipliers
        Real64 iceMass = 0.0;           // [kg/m2]
        Real64 coverResistance = 0.0;   // Between the depth of the pipes and the ice surface [m2-K/W]
        Real64 floorConductivity = 0.0; // Around the pipes [W/m-K]
        Real64 pipeSpacing = 0.0;       // [m]

        // Plant
        PlantLocation plantLoc;
        Real64 designMassFlowRate = 0.0; // For all of the rinks that the zone multipliers represent [kg/s]
        bool plantEnvrnFlag = true;
        bool floorEnvrnFlag = true;
        int meltingWarningIndex = 0;

        // Current solution
        FloorResponse floorResponse;
        PipeExchange pipeExchange;
        SurfaceWater surfaceWater;
        FloorSolution solution;
        ZoneTimeStepAverage sourceFluxAverage;

        // Report variables of the system time step, for all of the rinks that the zone multipliers represent
        Real64 inletTemp = 0.0;            // [C]
        Real64 outletTemp = 0.0;           // [C]
        Real64 massFlowRate = 0.0;         // [kg/s]
        Real64 heatExtractionRate = 0.0;   // [W]
        Real64 heatExtractionEnergy = 0.0; // [J]
        Real64 reynoldsNumber = 0.0;

        // Report variables of the zone time step, for one rink
        Real64 iceSurfaceTemp = 0.0;         // [C]
        Real64 slabTemp = 0.0;               // [C]
        Real64 vaporDepositionRate = 0.0;    // [kg/s]
        Real64 vaporDepositionMass = 0.0;    // [kg]
        Real64 vaporHeatRate = 0.0;          // [W]
        Real64 vaporHeatEnergy = 0.0;        // [J]
        Real64 resurfacingWaterVolume = 0.0; // [m3]
        Real64 surfaceWaterHeatRate = 0.0;   // [W]
        Real64 surfaceWaterHeatEnergy = 0.0; // [J]
        Real64 surfaceWaterMass = 0.0;       // [kg]
        Real64 unfrozenTime = 0.0;           // [hr]

        static PlantComponent *factory(EnergyPlusData &state, std::string const &objectName, const PlantLocation &location);

        void
        simulate(EnergyPlusData &state, const PlantLocation &calledFromLocation, bool FirstHVACIteration, Real64 &CurLoad, bool RunFlag) override;

        void onInitLoopEquip(EnergyPlusData &state, const PlantLocation &calledFromLocation) override;

        void oneTimeInit(EnergyPlusData &state) override;

        void oneTimeInit_new(EnergyPlusData &state) override;

        void setupFloor(EnergyPlusData &state, ErrorObjectHeader const &eoh, std::string const &surfaceName, bool &errorsFound);

        void setupOutputVariables(EnergyPlusData &state);

        void sizeDesignFlowRate(EnergyPlusData &state);

        FloorResponse calcFloorResponse(EnergyPlusData const &state) const;

        void updateSurfaceWater(EnergyPlusData const &state, Real64 airTemp, Real64 airHumRat);

        // Heat exchange for a mass flow rate through one rink; also sets the Reynolds number
        PipeExchange calcPipeExchange(EnergyPlusData &state, Real64 rinkMassFlowRate);

        // Heat exchange that keeps the ice at its design temperature in zone sizing, when there is no plant
        PipeExchange calcZoneSizingExchange() const;

        // Mass flow rate through one rink for the control type
        Real64 calcRequestedMassFlowRate(EnergyPlusData &state);

        // Ice surface temperature that the present heat fluxes lead to
        Real64 calcSteadyIceTemperature(FloorSolution const &floorSolution) const;

        // Pass the heat fluxes of the solution to the surface heat balance
        void setFloorHeatFluxes(EnergyPlusData &state) const;

        void startZoneTimeStep(EnergyPlusData &state);

        void endZoneTimeStep(EnergyPlusData &state);
    };

    void getIceRinkInput(EnergyPlusData &state);

    // Before the first surface heat balance of a zone time step: predict the heat fluxes of the rink floors
    void InitIceRinkHeatFluxes(EnergyPlusData &state);

    // After the last system time step of a zone time step: apply the average heat flux of the pipes and update the water on the ice
    bool UpdateIceRinkSourceValAvg(EnergyPlusData &state);

    // After each inside surface heat balance: add the vapor transfer to the ice to the moisture balance of the zone air
    void AddIceRinkVaporTransfer(EnergyPlusData &state);

} // namespace IndoorIceRink

struct IndoorIceRinkData : BaseGlobalStruct
{
    bool getInput = true;
    std::vector<IndoorIceRink::IceRinkData> rinks;

    void init_constant_state([[maybe_unused]] EnergyPlusData &state) override
    {
    }

    void init_state([[maybe_unused]] EnergyPlusData &state) override
    {
    }

    void clear_state() override
    {
        new (this) IndoorIceRinkData();
    }
};

} // namespace EnergyPlus

#endif
