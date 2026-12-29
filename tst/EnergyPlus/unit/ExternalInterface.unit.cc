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

// EnergyPlus::ExternalInterface Unit Tests

// Google Test Headers
#include <gtest/gtest.h>

// EnergyPlus Headers
#include "Fixtures/EnergyPlusFixture.hh"
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/ExternalInterface.hh>
#include <EnergyPlus/ScheduleManager.hh>

#include <vector>

using namespace EnergyPlus;

TEST_F(EnergyPlusFixture, ExternalInterface_ScheduleInputsMapToOwnDaySchedules)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "ScheduleTypeLimits, Any Number;",
        "ExternalInterface:Schedule, A Target, Any Number, 0.1;",
        "ExternalInterface:Schedule, B Neighbor, Any Number, 0.2;",
    })));
    state->dataGlobal->TimeStepsInHour = 4;
    state->dataGlobal->MinutesInTimeStep = 15;
    state->init_state(*state);

    // Skip the socket setup and supply the inputs that variables.cfg would declare.
    auto &s_ext = state->dataExternalInterface;
    s_ext->InitExternalInterfacefirstCall = false;
    s_ext->nOutVal = 0;
    s_ext->nInpVar = 3;
    s_ext->inpVarTypes.dimension(s_ext->nInpVar, ExternalInterface::indexSchedule);
    s_ext->inpVarNames.allocate(s_ext->nInpVar);
    s_ext->inpVarNames(1) = "B NEIGHBOR";
    s_ext->inpVarNames(2) = "A TARGET";
    s_ext->inpVarNames(3) = "A TARGET_XI_DY_";

    ExternalInterface::InitExternalInterface(*state);

    // Stop here on a failed lookup so the write below never uses an invalid index.
    ASSERT_FALSE(s_ext->ErrorsFound);
    EXPECT_TRUE(s_ext->configuredControlPoints);

    auto *target = dynamic_cast<Sched::ScheduleDetailed *>(Sched::GetSchedule(*state, "A TARGET"));
    auto *neighbor = dynamic_cast<Sched::ScheduleDetailed *>(Sched::GetSchedule(*state, "B NEIGHBOR"));
    ASSERT_NE(nullptr, target);
    ASSERT_NE(nullptr, neighbor);
    int constexpr sunday = (int)Sched::DayType::Sunday;
    EXPECT_EQ(neighbor->weekScheds[1]->dayScheds[sunday]->Num, s_ext->varInd(1));
    ASSERT_EQ(target->weekScheds[1]->dayScheds[sunday]->Num, s_ext->varInd(2));
    ASSERT_EQ(s_ext->varInd(2), s_ext->varInd(3));

    Sched::ExternalInterfaceSetSchedule(*state, s_ext->varInd(3), 0.75);

    EXPECT_EQ(std::vector<Real64>(96, 0.75), target->getDayVals(*state, 1, 1));
    EXPECT_EQ(std::vector<Real64>(96, 0.2), neighbor->getDayVals(*state, 1, 1));
}

TEST_F(EnergyPlusFixture, ExternalInterface_ScheduleInputsRejectOrdinarySchedules)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "ScheduleTypeLimits, Any Number;",
        "ExternalInterface:Schedule, Signal, Any Number, 0.1;",
        "Schedule:Constant, Signal_xi_dy_, Any Number, 0.2;",
        "Schedule:Day:Interval, Ordinary Day, Any Number, No, Until: 24:00, 0.3;",
    })));
    state->dataGlobal->TimeStepsInHour = 4;
    state->dataGlobal->MinutesInTimeStep = 15;
    state->init_state(*state);

    auto &s_ext = state->dataExternalInterface;
    s_ext->InitExternalInterfacefirstCall = false;
    s_ext->NumExternalInterfacesBCVTB = 1;
    s_ext->nOutVal = 0;
    s_ext->nInpVar = 2;
    s_ext->inpVarTypes.dimension(s_ext->nInpVar, ExternalInterface::indexSchedule);
    s_ext->inpVarNames.allocate(s_ext->nInpVar);
    s_ext->inpVarNames = {"SIGNAL_XI_DY_", "ORDINARY DAY"};

    ASSERT_THROW(ExternalInterface::InitExternalInterface(*state), FatalError);
    EXPECT_EQ(Sched::SchedNum_Invalid, s_ext->varInd(1));
    EXPECT_EQ(Sched::SchedNum_Invalid, s_ext->varInd(2));
    auto const &s_sched = state->dataSched;
    EXPECT_FALSE(s_sched->schedules[s_sched->scheduleMap.at("SIGNAL_XI_DY_")]->isUsed);
    EXPECT_FALSE(s_sched->schedules[s_sched->scheduleMap.at("SIGNAL")]->isUsed);
    EXPECT_FALSE(s_sched->daySchedules[s_sched->dayScheduleMap.at("ORDINARY DAY")]->isUsed);
    compare_err_stream_substring("No writable external schedule matches \"SIGNAL_XI_DY_\" in \"variables.cfg\".", false);
    compare_err_stream_substring("No writable external schedule matches \"ORDINARY DAY\" in \"variables.cfg\".");
}
