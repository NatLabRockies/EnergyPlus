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
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/DataHVACGlobals.hh>
#include <EnergyPlus/DataLoopNode.hh>
#include <EnergyPlus/FluidProperties.hh>
#include <EnergyPlus/PCMThermalStorage.hh>
#include <EnergyPlus/Plant/DataPlant.hh>
#include <EnergyPlus/ScheduleManager.hh>

using namespace EnergyPlus;

TEST_F(EnergyPlusFixture, PCMThermalStorage_EnergyIsRecomputedForSystemTimestep)
{
    state->dataLoopNodes->Node.allocate(4);
    state->dataPlnt->PlantLoop.allocate(2);
    for (auto &loop : state->dataPlnt->PlantLoop) {
        loop.glycol = Fluid::GetWater(*state);
        auto &side = loop.LoopSide(DataPlant::LoopSideLocation::Demand);
        side.TotalBranches = 1;
        side.Branch.allocate(1);
        auto &branch = side.Branch(1);
        branch.TotalComponents = 1;
        branch.Comp.allocate(1);
        side.FlowLock = DataPlant::FlowLock::Locked;
    }

    PCMStorage::PCMStorageData tank;
    tank.UseSideInletNode = 1;
    tank.UseSideOutletNode = 2;
    tank.PlantSideInletNode = 3;
    tank.PlantSideOutletNode = 4;
    auto setLocation = [&](PlantLocation &location, int loopNum) {
        location.loopNum = loopNum;
        location.loopSideNum = DataPlant::LoopSideLocation::Demand;
        location.branchNum = 1;
        location.compNum = 1;
        location.loop = &state->dataPlnt->PlantLoop(loopNum);
        location.side = &location.loop->LoopSide(location.loopSideNum);
        location.branch = &location.side->Branch(1);
        location.comp = &location.branch->Comp(1);
    };
    setLocation(tank.usePlantLoc, 1);
    setLocation(tank.sourcePlantLoc, 2);
    for (auto &node : state->dataLoopNodes->Node) {
        node.Temp = 30.0;
        node.MassFlowRateMax = 1.0;
    }
    Sched::ScheduleConstant available;
    available.currentVal = 1.0;
    tank.AvailabilitySchedule = &available;
    tank.TankCapacity = 4.0;
    tank.LatentHeat = 250000.0;
    tank.EnergyStored = 1000000.0;
    tank.HeatLossRate = 25.0;
    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->TimeStepZone = 0.25;
    auto setDuration = [&](Real64 hours) {
        state->dataHVACGlobal->TimeStepSys = hours;
        state->dataHVACGlobal->TimeStepSysSec = hours * 3600.0;
    };

    setDuration(0.25);
    tank.Calculate(*state, tank.usePlantLoc);
    EXPECT_DOUBLE_EQ(977500.0, tank.EnergyStored);
    tank.Calculate(*state, tank.sourcePlantLoc);
    EXPECT_DOUBLE_EQ(977500.0, tank.EnergyStored);

    // Replace the trial zone step with two shorter system steps.
    setDuration(0.125);
    tank.Calculate(*state, tank.sourcePlantLoc);
    EXPECT_DOUBLE_EQ(988750.0, tank.EnergyStored);
    state->dataHVACGlobal->SysTimeElapsed = 0.125;
    tank.Calculate(*state, tank.usePlantLoc);
    EXPECT_DOUBLE_EQ(977500.0, tank.EnergyStored);
    tank.Calculate(*state, tank.sourcePlantLoc);
    EXPECT_DOUBLE_EQ(977500.0, tank.EnergyStored);
    EXPECT_DOUBLE_EQ(97.75, tank.PercentCapacity);

    ++state->dataGlobal->TimeStep;
    state->dataHVACGlobal->SysTimeElapsed = 0.0;
    setDuration(0.25);
    tank.Calculate(*state, tank.usePlantLoc);
    EXPECT_DOUBLE_EQ(955000.0, tank.EnergyStored);
}
