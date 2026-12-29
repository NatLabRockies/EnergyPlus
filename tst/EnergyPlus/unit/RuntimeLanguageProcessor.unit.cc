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

// EnergyPlus::Fans Unit Tests

#include <utility>

// Google Test Headers
#include <gtest/gtest.h>

// EnergyPlus Headers
#include "Fixtures/EnergyPlusFixture.hh"
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/DataHVACGlobals.hh>
#include <EnergyPlus/DataRuntimeLanguage.hh>
#include <EnergyPlus/EMSManager.hh>
#include <EnergyPlus/RuntimeLanguageProcessor.hh>

using namespace EnergyPlus;

TEST_F(EnergyPlusFixture, ERLExpression_TestExponentials)
{
    // set the program state so that errors can be thrown
    state->dataGlobal->DoingSizing = false;
    state->dataGlobal->KickOffSimulation = false;
    state->dataEMSMgr->FinishProcessingUserInput = false;

    bool errorsFound = false;

    state->dataRuntimeLang->ErlExpression.allocate(1);
    auto &erlExpression = state->dataRuntimeLang->ErlExpression(1);
    erlExpression.Operator = DataRuntimeLanguage::ErlFunc::Exp;
    erlExpression.NumOperands = 1;
    erlExpression.Operand.allocate(1);

    erlExpression.Operand(1).Number = -25;
    auto response1 = RuntimeLanguageProcessor::EvaluateExpression(*state, 1, errorsFound);
    EXPECT_FALSE(errorsFound);
    EXPECT_EQ(0, response1.Number);

    erlExpression.Operand(1).Number = -20;
    auto response2 = RuntimeLanguageProcessor::EvaluateExpression(*state, 1, errorsFound);
    EXPECT_FALSE(errorsFound);
    EXPECT_EQ(0, response2.Number);

    erlExpression.Operand(1).Number = -3;
    auto response3 = RuntimeLanguageProcessor::EvaluateExpression(*state, 1, errorsFound);
    EXPECT_FALSE(errorsFound);
    EXPECT_NEAR(0.05, response3.Number, 0.001);

    erlExpression.Operand(1).Number = 0;
    auto response4 = RuntimeLanguageProcessor::EvaluateExpression(*state, 1, errorsFound);
    EXPECT_FALSE(errorsFound);
    EXPECT_NEAR(1, response4.Number, 0.001);

    erlExpression.Operand(1).Number = 3;
    auto response5 = RuntimeLanguageProcessor::EvaluateExpression(*state, 1, errorsFound);
    EXPECT_FALSE(errorsFound);
    EXPECT_NEAR(20.08, response5.Number, 0.01);

    erlExpression.Operand(1).Number = 700;
    auto response6 = RuntimeLanguageProcessor::EvaluateExpression(*state, 1, errorsFound);
    EXPECT_TRUE(errorsFound);
    EXPECT_EQ(0, response6.Number);

    erlExpression.Operand(1).Number = 710;
    auto response7 = RuntimeLanguageProcessor::EvaluateExpression(*state, 1, errorsFound);
    EXPECT_TRUE(errorsFound);
    EXPECT_EQ(0, response7.Number);
}

namespace {

// Builds expression 1 as (1 / 0) + (2 * 3): expression 2 is the quotient and expression 3 is the product.
void setupNestedDivideByZeroSum(EnergyPlusData &state)
{
    using DataRuntimeLanguage::ErlFunc;
    using DataRuntimeLanguage::Value;

    auto &expressions = state.dataRuntimeLang->ErlExpression;
    expressions.allocate(3);

    auto &sum = expressions(1);
    sum.Operator = ErlFunc::Add;
    sum.NumOperands = 2;
    sum.Operand.allocate(2);
    sum.Operand(1).Type = Value::Expression;
    sum.Operand(1).Expression = 2;
    sum.Operand(2).Type = Value::Expression;
    sum.Operand(2).Expression = 3;

    auto &quotient = expressions(2);
    quotient.Operator = ErlFunc::Divide;
    quotient.NumOperands = 2;
    quotient.Operand.allocate(2);
    quotient.Operand(1).Type = Value::Number;
    quotient.Operand(1).Number = 1.0;
    quotient.Operand(2).Type = Value::Number;
    quotient.Operand(2).Number = 0.0;

    auto &product = expressions(3);
    product.Operator = ErlFunc::Multiply;
    product.NumOperands = 2;
    product.Operand.allocate(2);
    product.Operand(1).Type = Value::Number;
    product.Operand(1).Number = 2.0;
    product.Operand(2).Type = Value::Number;
    product.Operand(2).Number = 3.0;
}

} // namespace

TEST_F(EnergyPlusFixture, ERLExpression_SeriousErrorSurvivesLaterNestedOperand)
{
    using DataRuntimeLanguage::Value;

    // set the program state so that errors are serious
    state->dataGlobal->DoingSizing = false;
    state->dataGlobal->KickOffSimulation = false;
    state->dataEMSMgr->FinishProcessingUserInput = false;

    setupNestedDivideByZeroSum(*state);

    // (1 / 0) + (2 * 3): the product evaluates cleanly and must not clear the divide-by-zero message
    bool errorsFound = false;
    auto result = RuntimeLanguageProcessor::EvaluateExpression(*state, 1, errorsFound);
    EXPECT_TRUE(errorsFound);
    EXPECT_ENUM_EQ(Value::Error, result.Type);
    EXPECT_EQ("EvaluateExpression: Divide By Zero in EMS Program!", result.Error);

    // Y + (2 * 3) with Y never set: the uninitialized-variable message must survive the same way
    state->dataRuntimeLang->ErlVariable.allocate(1);
    state->dataRuntimeLang->ErlVariable(1).Name = "Y";
    auto &firstOperand = state->dataRuntimeLang->ErlExpression(1).Operand(1);
    firstOperand.Type = Value::Variable;
    firstOperand.Variable = 1;

    errorsFound = false;
    result = RuntimeLanguageProcessor::EvaluateExpression(*state, 1, errorsFound);
    EXPECT_TRUE(errorsFound);
    EXPECT_ENUM_EQ(Value::Error, result.Type);
    EXPECT_EQ("EvaluateExpression: Variable = 'Y' used in expression has not been initialized!", result.Error);
}

TEST_F(EnergyPlusFixture, ERLExpression_NestedErrorDuringSizingIsPassedUp)
{
    using DataRuntimeLanguage::Value;

    // during sizing, math errors are not serious, so they are only reported to the EDD file
    state->dataGlobal->DoingSizing = true;
    state->dataGlobal->KickOffSimulation = false;
    state->dataEMSMgr->FinishProcessingUserInput = false;

    setupNestedDivideByZeroSum(*state);

    // (1 / 0) + (2 * 3): the sum must return the nested error instead of a silent 0
    bool errorsFound = false;
    auto result = RuntimeLanguageProcessor::EvaluateExpression(*state, 1, errorsFound);
    EXPECT_FALSE(errorsFound);
    EXPECT_ENUM_EQ(Value::Error, result.Type);
    EXPECT_EQ("EvaluateExpression: Divide By Zero in EMS Program!", result.Error);
}

TEST_F(EnergyPlusFixture, ERLExpression_FatalHaltWithFailedErrorCode)
{
    ASSERT_TRUE(process_idf("EnergyManagementSystem:Program, HaltWithError, SET x = 1, SET x = @FatalHaltEp (1 / 0);"));
    EMSManager::CheckIfAnyEMS(*state);
    RuntimeLanguageProcessor::GetRuntimeLanguageUserInput(*state);
    state->dataGlobal->KickOffSimulation = false;
    state->dataEMSMgr->FinishProcessingUserInput = false;

    int const halt = state->dataRuntimeLang->ErlStack(1).Instruction(2).Argument2;
    auto const &argument = state->dataRuntimeLang->ErlExpression(halt).Operand(1);
    ASSERT_EQ(DataRuntimeLanguage::Value::Expression, argument.Type);
    for (bool sizing : {true, false}) {
        SCOPED_TRACE(sizing);
        state->dataGlobal->DoingSizing = sizing;
        bool seriousError = false;
        auto const result = RuntimeLanguageProcessor::EvaluateExpression(*state, argument.Expression, seriousError);
        EXPECT_ENUM_EQ(DataRuntimeLanguage::Value::Error, result.Type);
        EXPECT_EQ(!sizing, seriousError);

        EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, 1), FatalError);
        EXPECT_TRUE(compare_err_stream_substring("Erl program name: HALTWITHERROR", false));
        EXPECT_TRUE(compare_err_stream_substring("Erl program line number: 2", false));
        EXPECT_TRUE(compare_err_stream_substring("Erl program line text: SET X = @FATALHALTEP (1 / 0)", false));
        EXPECT_TRUE(
            compare_err_stream_substring("@FatalHaltEp could not evaluate its error code. EvaluateExpression: Divide By Zero in EMS Program!"));
    }
}

TEST_F(EnergyPlusFixture, ERLExpression_StoredErrorReadIsFatalAfterSizing)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "EnergyManagementSystem:Program, ReadStoredError,",
        "  SET y = @EXP (@TodayIsRain 24 1),",
        "  SET z = y + 1,",
        "  SET y = 3,",
        "  SET recovered = y + 1;",
    })));
    EMSManager::CheckIfAnyEMS(*state);
    RuntimeLanguageProcessor::GetRuntimeLanguageUserInput(*state);
    state->dataGlobal->DoingSizing = true;
    state->dataGlobal->KickOffSimulation = false;
    state->dataEMSMgr->FinishProcessingUserInput = false;

    auto result = RuntimeLanguageProcessor::EvaluateStack(*state, 1);
    EXPECT_ENUM_EQ(DataRuntimeLanguage::Value::Number, result.Type);
    EXPECT_EQ(4.0, result.Number);
    EXPECT_TRUE(result.Error.empty());

    int const z = RuntimeLanguageProcessor::FindEMSVariable(*state, "Z", 1);
    ASSERT_GT(z, 0);
    auto const &stored = state->dataRuntimeLang->ErlVariable(z).Value;
    EXPECT_ENUM_EQ(DataRuntimeLanguage::Value::Error, stored.Type);
    EXPECT_EQ("@TODAYISRAIN function called with invalid arguments: Hour=24.0, Timestep=1.0", stored.Error);

    RuntimeLanguageProcessor::BeginEnvrnInitializeRuntimeLanguage(*state);
    EXPECT_FALSE(stored.initialized);
    EXPECT_ENUM_EQ(DataRuntimeLanguage::Value::Number, stored.Type);
    EXPECT_TRUE(stored.Error.empty());

    state->dataGlobal->DoingSizing = false;
    EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, 1), FatalError);
    EXPECT_TRUE(compare_err_stream_substring("Erl program line text: SET Z = Y + 1", false));
    EXPECT_TRUE(compare_err_stream_substring("@TODAYISRAIN function called with invalid arguments: Hour=24.0, Timestep=1.0"));
}

TEST_F(EnergyPlusFixture, ERLExpression_TraceIdentifiesOriginOfStoredError)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "EnergyManagementSystem:GlobalVariable, DeltaT;",
        "EnergyManagementSystem:Program, Preheat,",
        "  SET flow = 0,",
        "  SET DeltaT = 1 / flow;",
        "EnergyManagementSystem:Program, Setpoint,",
        "  SET intermediate = 20 + DeltaT,",
        "  SET DeltaT = 3,",
        "  SET result = 2 * (intermediate + 1);",
        "EnergyManagementSystem:Program, ReportSetpoint,",
        "  SET result = DeltaT + 1;",
    })));
    EMSManager::CheckIfAnyEMS(*state);
    RuntimeLanguageProcessor::GetRuntimeLanguageUserInput(*state);
    state->dataEMSMgr->FinishProcessingUserInput = false;
    state->dataGlobal->DoingSizing = true;
    state->dataRuntimeLang->OutputEMSErrors = true;

    RuntimeLanguageProcessor::EvaluateStack(*state, 1);
    RuntimeLanguageProcessor::EvaluateStack(*state, 2);
    auto const edd = state->files.edd.get_output();
    EXPECT_NE(std::string::npos, edd.find("PREHEAT,Line 2,SET DELTAT = 1 / FLOW, *** Error: EvaluateExpression: Divide By Zero in EMS Program! ***"));
    EXPECT_NE(std::string::npos,
              edd.find("SETPOINT,Line 1,SET INTERMEDIATE = 20 + DELTAT, *** Error: Variable 'DELTAT' carries an error from PREHEAT line 2: "
                       "EvaluateExpression: Divide By Zero in EMS Program! ***"));
    EXPECT_NE(
        std::string::npos,
        edd.find("SETPOINT,Line 3,SET RESULT = 2 * (INTERMEDIATE + 1), *** Error: Variable 'INTERMEDIATE' carries an error from PREHEAT line 2: "
                 "EvaluateExpression: Divide By Zero in EMS Program! ***"));
    EXPECT_EQ(4.0, RuntimeLanguageProcessor::EvaluateStack(*state, 3).Number);

    RuntimeLanguageProcessor::EvaluateStack(*state, 1);
    state->dataGlobal->DoingSizing = false;
    EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, 3), FatalError);
    EXPECT_TRUE(compare_err_stream_substring("Erl program line text: SET RESULT = DELTAT + 1", false));
    EXPECT_TRUE(
        compare_err_stream_substring("Variable 'DELTAT' carries an error from PREHEAT line 2: EvaluateExpression: Divide By Zero in EMS Program!"));
}

TEST_F(EnergyPlusFixture, ERLExpression_FirstSeriousOperandSetsDiagnostic)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "EnergyManagementSystem:Program, MultipleErrors,",
        "  SET x = (1 / 0) + (@TodayIsRain 24 1),",
        "  SET x = (@TodayIsRain 24 1) + (1 / 0),",
        "  SET x = (1 / 0) + unsetVariable,",
        "  SET x = (1 / 0) + (@FatalHaltEp missing);",
    })));
    EMSManager::CheckIfAnyEMS(*state);
    RuntimeLanguageProcessor::GetRuntimeLanguageUserInput(*state);
    state->dataEMSMgr->FinishProcessingUserInput = false;

    auto const &stack = state->dataRuntimeLang->ErlStack(1);
    for (int line = 1; line <= 4; ++line) {
        SCOPED_TRACE(line);
        bool seriousError = false;
        auto const result = RuntimeLanguageProcessor::EvaluateExpression(*state, stack.Instruction(line).Argument2, seriousError);
        EXPECT_TRUE(seriousError);
        EXPECT_ENUM_EQ(DataRuntimeLanguage::Value::Error, result.Type);
        EXPECT_EQ("EvaluateExpression: Divide By Zero in EMS Program!", result.Error);
    }
}

TEST_F(EnergyPlusFixture, ERLExpression_CurveValueUsesOnlyRequiredInputs)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "Curve:Linear, Line, 0, 4, 0, 10;",
        "Curve:QuintLinear, FiveInputs, 0, 1, 1, 1, 1, 1, 0, 10, 0, 10, 0, 10, 0, 10, 0, 10;",
        "EnergyManagementSystem:CurveOrTableIndexVariable, LineIndex, Line;",
        "EnergyManagementSystem:CurveOrTableIndexVariable, FiveIndex, FiveInputs;",
        "EnergyManagementSystem:Program, PaddedCurve,",
        "  SET x = @Max (@CurveValue LineIndex 2 dummy dummy dummy dummy) 5,",
        "  SET result = x + 1;",
        "EnergyManagementSystem:Program, AllInputs,",
        "  SET result = @CurveValue FiveIndex 1 2 3 4 5;",
        "EnergyManagementSystem:Program, FailedInput,",
        "  SET y = @TodayIsRain 24 1,",
        "  SET result = @CurveValue FiveIndex 1 2 3 4 y;",
        "EnergyManagementSystem:Program, NestedFailedInput,",
        "  SET result = @CurveValue LineIndex (@TodayIsRain 24 1);",
        "EnergyManagementSystem:Program, MissingInput, SET result = @CurveValue FiveIndex 1 2 3 4;",
        "EnergyManagementSystem:Program, MissingCurve, SET result = @CurveValue 0 2;",
    })));
    state->init_state(*state);
    EMSManager::CheckIfAnyEMS(*state);
    RuntimeLanguageProcessor::GetRuntimeLanguageUserInput(*state);
    state->dataEMSMgr->FinishProcessingUserInput = false;
    state->dataRuntimeLang->OutputEMSErrors = true;

    EXPECT_EQ(9.0, RuntimeLanguageProcessor::EvaluateStack(*state, 1).Number);
    EXPECT_NE(std::string::npos, state->files.edd.get_output().find("Variable = 'DUMMY'"));
    EXPECT_EQ(15.0, RuntimeLanguageProcessor::EvaluateStack(*state, 2).Number);

    for (int stack : {3, 4}) {
        SCOPED_TRACE(stack);
        state->dataGlobal->DoingSizing = true;
        auto const result = RuntimeLanguageProcessor::EvaluateStack(*state, stack);
        EXPECT_ENUM_EQ(DataRuntimeLanguage::Value::Error, result.Type);
        EXPECT_EQ("@TODAYISRAIN function called with invalid arguments: Hour=24.0, Timestep=1.0", result.Error);
        state->dataGlobal->DoingSizing = false;
        EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, stack), FatalError);
        EXPECT_TRUE(compare_err_stream_substring("@TODAYISRAIN function called with invalid arguments: Hour=24.0, Timestep=1.0"));
    }

    EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, 5), FatalError);
    EXPECT_TRUE(compare_err_stream_substring("@CURVEVALUE is missing required argument 6"));
    EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, 6), FatalError);
    EXPECT_TRUE(compare_err_stream_substring("@CURVEVALUE requires a valid curve or table index"));
}

TEST_F(EnergyPlusFixture, ERLExpression_TrendVariablePreservesStoredError)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "EnergyManagementSystem:GlobalVariable, Sample;",
        "EnergyManagementSystem:TrendVariable, SampleTrend, Sample, 4;",
        "EnergyManagementSystem:Program, WriteError, SET Sample = @TodayIsRain 24 1;",
        "EnergyManagementSystem:Program, ReadSample, SET result = Sample + 1;",
        "EnergyManagementSystem:Program, ReadHistory, SET result = @TrendValue SampleTrend 1;",
        "EnergyManagementSystem:Program, Recover, SET Sample = 3, SET result = Sample + 1;",
        "EnergyManagementSystem:Program, ClearSample, SET Sample = NULL;",
    })));
    EMSManager::CheckIfAnyEMS(*state);
    RuntimeLanguageProcessor::InitializeRuntimeLanguage(*state, EMSManager::EMSCallFrom::SetupSimulation);
    state->dataEMSMgr->FinishProcessingUserInput = false;
    state->dataRuntimeLang->TrendVariable(1).TrendValARR(1) = 7.0;

    RuntimeLanguageProcessor::EvaluateStack(*state, 1);
    EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, 2), FatalError);
    EXPECT_TRUE(compare_err_stream_substring("@TODAYISRAIN function called with invalid arguments: Hour=24.0, Timestep=1.0"));
    EXPECT_EQ(7.0, RuntimeLanguageProcessor::EvaluateStack(*state, 3).Number);
    EXPECT_EQ(4.0, RuntimeLanguageProcessor::EvaluateStack(*state, 4).Number);
    EXPECT_EQ(7.0, RuntimeLanguageProcessor::EvaluateStack(*state, 3).Number);
    RuntimeLanguageProcessor::EvaluateStack(*state, 5);
    auto const history = RuntimeLanguageProcessor::EvaluateStack(*state, 3);
    EXPECT_ENUM_EQ(DataRuntimeLanguage::Value::Number, history.Type);
    EXPECT_EQ(7.0, history.Number);
}

TEST_F(EnergyPlusFixture, ErlReturnExitsOnlyTheCurrentStack)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "EnergyManagementSystem:GlobalVariable, CountValue;",
        "EnergyManagementSystem:Program, MainProgram,",
        "  SET CountValue = 0,",
        "  RUN CountToTwo,",
        "  RETURN CountValue + 1,",
        "  SET CountValue = 99;",
        "EnergyManagementSystem:Subroutine, CountToTwo,",
        "  WHILE CountValue < 3,",
        "    SET CountValue = CountValue + 1,",
        "    IF CountValue == 2,",
        "      RETURN,",
        "    ENDIF,",
        "  ENDWHILE;",
    })));
    EMSManager::CheckIfAnyEMS(*state);
    RuntimeLanguageProcessor::InitializeRuntimeLanguage(*state, EMSManager::EMSCallFrom::SetupSimulation);
    state->dataEMSMgr->FinishProcessingUserInput = false;

    auto const result = RuntimeLanguageProcessor::EvaluateStack(*state, 1);
    EXPECT_ENUM_EQ(DataRuntimeLanguage::Value::Number, result.Type);
    EXPECT_DOUBLE_EQ(3.0, result.Number);
    int const count = RuntimeLanguageProcessor::FindEMSVariable(*state, "COUNTVALUE", 0);
    ASSERT_GT(count, 0);
    EXPECT_DOUBLE_EQ(2.0, state->dataRuntimeLang->ErlVariable(count).Value.Number);
}

TEST_F(EnergyPlusFixture, ERLExpression_EndWhilePreservesConditionError)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "EnergyManagementSystem:Program, LoopError,",
        "  SET denom = 1,",
        "  WHILE (1 / denom) + 1,",
        "    SET denom = 0,",
        "  ENDWHILE;",
    })));
    EMSManager::CheckIfAnyEMS(*state);
    RuntimeLanguageProcessor::GetRuntimeLanguageUserInput(*state);
    state->dataEMSMgr->FinishProcessingUserInput = false;
    state->dataRuntimeLang->OutputEMSErrors = true;
    state->dataGlobal->DoingSizing = true;

    auto const result = RuntimeLanguageProcessor::EvaluateStack(*state, 1);
    EXPECT_ENUM_EQ(DataRuntimeLanguage::Value::Error, result.Type);
    EXPECT_EQ("EvaluateExpression: Divide By Zero in EMS Program!", result.Error);
    EXPECT_NE(std::string::npos, state->files.edd.get_output().find("LOOPERROR,Line 2,WHILE (1 / DENOM) + 1, *** Error:"));

    state->dataGlobal->DoingSizing = false;
    EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, 1), FatalError);
    EXPECT_TRUE(compare_err_stream_substring("Erl program line text: WHILE (1 / DENOM) + 1", false));
    EXPECT_TRUE(compare_err_stream_substring("Error message:  *** Error: EvaluateExpression: Divide By Zero"));
}

TEST_F(EnergyPlusFixture, ERLExpression_WarningsWithFailedNestedArguments)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "EnergyManagementSystem:Program, Warnings,",
        "  SET w = @WarnEp (1 / 0),",
        "  SET s = @SevereWarnEp (1 / 0);",
    })));
    EMSManager::CheckIfAnyEMS(*state);
    RuntimeLanguageProcessor::GetRuntimeLanguageUserInput(*state);
    state->dataEMSMgr->FinishProcessingUserInput = false;
    state->dataGlobal->DoingSizing = true;

    auto const result = RuntimeLanguageProcessor::EvaluateStack(*state, 1);
    EXPECT_ENUM_EQ(DataRuntimeLanguage::Value::Error, result.Type);
    EXPECT_EQ("EvaluateExpression: Divide By Zero in EMS Program!", result.Error);
    EXPECT_TRUE(compare_err_stream_substring("** Warning ** @WARNEP could not evaluate its error code. EvaluateExpression: Divide By Zero", false));
    EXPECT_TRUE(compare_err_stream_substring("** Severe  ** @SEVEREWARNEP could not evaluate its error code. EvaluateExpression: Divide By Zero"));

    state->dataGlobal->DoingSizing = false;
    EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, 1), FatalError);
    EXPECT_TRUE(compare_err_stream_substring("Erl program line text: SET W = @WARNEP (1 / 0)", false));
    EXPECT_TRUE(compare_err_stream_substring("Error message:  *** Error: EvaluateExpression: Divide By Zero"));
}

TEST_F(EnergyPlusFixture, ERLExpression_WarnAndHaltWithInvalidVariableArguments)
{
    ASSERT_TRUE(process_idf(delimited_string({
        "EnergyManagementSystem:Program, ReportErrors,",
        "  SET stored = @TodayIsRain 24 1,",
        "  SET w = @WarnEp unsetCode,",
        "  SET s = @SevereWarnEp stored,",
        "  SET h = @FatalHaltEp stored;",
        "EnergyManagementSystem:Program, HaltOnUnset,",
        "  SET h = @FatalHaltEp unsetCode;",
    })));
    EMSManager::CheckIfAnyEMS(*state);
    RuntimeLanguageProcessor::GetRuntimeLanguageUserInput(*state);
    state->dataEMSMgr->FinishProcessingUserInput = false;

    for (auto [name, flag] : {std::pair{"sizing", &state->dataGlobal->DoingSizing},
                              std::pair{"kickoff", &state->dataGlobal->KickOffSimulation},
                              std::pair{"input processing", &state->dataEMSMgr->FinishProcessingUserInput}}) {
        SCOPED_TRACE(name);
        *flag = true;
        EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, 1), FatalError);
        EXPECT_TRUE(compare_err_stream_substring(
            "** Warning ** @WARNEP could not evaluate its error code. EvaluateExpression: Variable = 'UNSETCODE'", false));
        EXPECT_TRUE(compare_err_stream_substring("** Severe  ** @SEVEREWARNEP could not evaluate its error code. Variable 'STORED' carries an error "
                                                 "from REPORTERRORS line 1: @TODAYISRAIN function called with invalid arguments",
                                                 false));
        EXPECT_TRUE(compare_err_stream_substring("@FatalHaltEp could not evaluate its error code. Variable 'STORED' carries an error from "
                                                 "REPORTERRORS line 1: @TODAYISRAIN function called with invalid arguments"));

        EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, 2), FatalError);
        EXPECT_TRUE(compare_err_stream_substring("@FatalHaltEp could not evaluate its error code. EvaluateExpression: Variable = 'UNSETCODE'"));
        *flag = false;
    }

    EXPECT_THROW(RuntimeLanguageProcessor::EvaluateStack(*state, 1), FatalError);
    EXPECT_TRUE(compare_err_stream_substring("Erl program line text: SET W = @WARNEP UNSETCODE", false));
    EXPECT_TRUE(compare_err_stream_substring("Error message:  *** Error: EvaluateExpression: Variable = 'UNSETCODE'"));
}

TEST_F(EnergyPlusFixture, TestOutOfRangeAlphaFields)
{
    std::string const idf_objects = delimited_string({"EnergyManagementSystem:Sensor,",
                                                      "  EMSSensor,",
                                                      "  *,",
                                                      "  Electricity:Facility;",
                                                      "EnergyManagementSystem:Program,",
                                                      "  DummyProgram,",
                                                      "  SET N = EMSSensor;",
                                                      "EnergyManagementSystem:ProgramCallingManager,",
                                                      "  DummyManager,",
                                                      "  BeginTimestepBeforePredictor,",
                                                      "  DummyProgram;",
                                                      "EnergyManagementSystem:MeteredOutputVariable,",
                                                      "  MyLongMeteredOutputVariable,",
                                                      "  EMSSensor,",
                                                      "  ZoneTimeStep,",
                                                      "  ,",
                                                      "  Electricity,",
                                                      "  Building,",
                                                      "  ExteriorEquipment,",
                                                      "  Transformer,",
                                                      "  J;"});
    ASSERT_TRUE(process_idf(idf_objects));
    RuntimeLanguageProcessor::GetRuntimeLanguageUserInput(*state);
}

TEST_F(EnergyPlusFixture, isSystemTimestepCallingPointTest)
{
    EMSManager::EMSCallFrom comingFromHere;

    // Test 1: ZoneSizing-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::ZoneSizing;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 2: SystemSizing-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::SystemSizing;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 3: BeginNewEnvironment-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::BeginNewEnvironment;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 4: BeginNewEnvironmentAfterWarmUp-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::BeginNewEnvironmentAfterWarmUp;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 5: BeginTimestepBeforePredictor-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::BeginTimestepBeforePredictor;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 6: BeforeHVACManagers-->result should be true
    comingFromHere = EMSManager::EMSCallFrom::BeforeHVACManagers;
    EXPECT_TRUE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 7: AfterHVACManagers-->result should be true
    comingFromHere = EMSManager::EMSCallFrom::AfterHVACManagers;
    EXPECT_TRUE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 8: HVACIterationLoop-->result should be true
    comingFromHere = EMSManager::EMSCallFrom::HVACIterationLoop;
    EXPECT_TRUE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 9: EndSystemTimestepBeforeHVACReporting-->result should be true
    comingFromHere = EMSManager::EMSCallFrom::EndSystemTimestepBeforeHVACReporting;
    EXPECT_TRUE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 10: EndSystemTimestepAfterHVACReporting-->result should be true
    comingFromHere = EMSManager::EMSCallFrom::EndSystemTimestepAfterHVACReporting;
    EXPECT_TRUE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 11: EndZoneTimestepBeforeZoneReporting-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::EndZoneTimestepBeforeZoneReporting;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 12: EndZoneTimestepAfterZoneReporting-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::EndZoneTimestepAfterZoneReporting;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 13: SetupSimulation-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::SetupSimulation;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 14: ExternalInterface-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::ExternalInterface;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 15: ComponentGetInput-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::ComponentGetInput;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 16: UserDefinedComponentModel-->result should be true
    comingFromHere = EMSManager::EMSCallFrom::UserDefinedComponentModel;
    EXPECT_TRUE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 17: UnitarySystemSizing-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::UnitarySystemSizing;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 18: BeginZoneTimestepBeforeInitHeatBalance-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::BeginZoneTimestepBeforeInitHeatBalance;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 19: BeginZoneTimestepAfterInitHeatBalance-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::BeginZoneTimestepAfterInitHeatBalance;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));

    // Test 20: BeginZoneTimestepBeforeSetCurrentWeather-->result should be false
    comingFromHere = EMSManager::EMSCallFrom::BeginZoneTimestepBeforeSetCurrentWeather;
    EXPECT_FALSE(RuntimeLanguageProcessor::isSystemTimestepCallingPoint(comingFromHere));
}

TEST_F(EnergyPlusFixture, EMSClockDuringHVACSubstepsAndAtZoneBoundaries)
{
    using EMSManager::EMSCallFrom;
    using RuntimeLanguageProcessor::InitializeRuntimeLanguage;

    ASSERT_TRUE(process_idf("Timestep, 4;"));
    state->dataGlobal->TimeStepsInHour = 4;
    state->dataGlobal->TimeStepZone = 0.25;
    state->init_state(*state);

    state->dataGlobal->HourOfDay = 7;
    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->CurrentTime = 6.25;
    state->dataHVACGlobal->TimeStepSys = 1.0 / 60.0;
    state->dataHVACGlobal->SysTimeElapsed = 2.0 / 60.0;
    InitializeRuntimeLanguage(*state, EMSCallFrom::UserDefinedComponentModel);

    auto const &builtins = *state->dataRuntimeLangProcessor;
    auto const &variables = state->dataRuntimeLang->ErlVariable;
    EXPECT_DOUBLE_EQ(6.05, variables(builtins.CurrentTimeVariableNum).Value.Number);
    EXPECT_NEAR(3.0, variables(builtins.MinuteVariableNum).Value.Number, 1e-10);

    // A component called after the system clock has finished the zone step sees its end time.
    state->dataHVACGlobal->SysTimeElapsed = 0.25;
    InitializeRuntimeLanguage(*state, EMSCallFrom::UserDefinedComponentModel);
    EXPECT_DOUBLE_EQ(6.25, variables(builtins.CurrentTimeVariableNum).Value.Number);
    EXPECT_DOUBLE_EQ(15.0, variables(builtins.MinuteVariableNum).Value.Number);

    // The next zone timestep starts with the previous system timestep still on the HVAC clock.
    state->dataGlobal->TimeStep = 2;
    state->dataGlobal->CurrentTime = 6.5;
    InitializeRuntimeLanguage(*state, EMSCallFrom::BeginZoneTimestepAfterInitHeatBalance);
    EXPECT_DOUBLE_EQ(6.5, variables(builtins.CurrentTimeVariableNum).Value.Number);
    EXPECT_DOUBLE_EQ(30.0, variables(builtins.MinuteVariableNum).Value.Number);

    RuntimeLanguageProcessor::BeginEnvrnInitializeRuntimeLanguage(*state);
    EXPECT_DOUBLE_EQ(4.0, variables(builtins.TimeStepsPerHourVariableNum).Value.Number);

    // Before weather is set on the first step of a day, CurrentTime still holds midnight of the previous day.
    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->CurrentTime = 24.0;
    InitializeRuntimeLanguage(*state, EMSCallFrom::BeginZoneTimestepBeforeSetCurrentWeather);
    EXPECT_DOUBLE_EQ(0.25, variables(builtins.CurrentTimeVariableNum).Value.Number);
    EXPECT_DOUBLE_EQ(15.0, variables(builtins.MinuteVariableNum).Value.Number);
}

TEST_F(EnergyPlusFixture, EMSMinuteAtTenMinuteZoneBoundary)
{
    using EMSManager::EMSCallFrom;
    using RuntimeLanguageProcessor::InitializeRuntimeLanguage;

    ASSERT_TRUE(process_idf("Timestep, 6;"));
    state->dataGlobal->TimeStepsInHour = 6;
    state->dataGlobal->TimeStepZone = 1.0 / 6.0;
    state->dataGlobal->MinutesInTimeStep = 10;
    state->init_state(*state);

    state->dataGlobal->HourOfDay = 2;
    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->CurrentTime = 1.0;
    InitializeRuntimeLanguage(*state, EMSCallFrom::BeginZoneTimestepBeforeSetCurrentWeather);

    auto const &minute = state->dataRuntimeLang->ErlVariable(state->dataRuntimeLangProcessor->MinuteVariableNum).Value;
    EXPECT_EQ(10.0, minute.Number); // Erl uses exact equality for Minute == 10.

    state->dataGlobal->CurrentTime += state->dataGlobal->TimeStepZone;
    InitializeRuntimeLanguage(*state, EMSCallFrom::BeginZoneTimestepAfterInitHeatBalance);
    EXPECT_EQ(10.0, minute.Number);
}

TEST_F(EnergyPlusFixture, EMSClockAtLastOfSevenHVACSubsteps)
{
    using EMSManager::EMSCallFrom;
    using RuntimeLanguageProcessor::InitializeRuntimeLanguage;

    ASSERT_TRUE(process_idf("Timestep, 1;"));
    state->dataGlobal->TimeStepsInHour = 1;
    state->dataGlobal->TimeStepZone = 1.0;
    state->dataGlobal->MinutesInTimeStep = 60;
    state->init_state(*state);

    state->dataGlobal->HourOfDay = 1;
    state->dataGlobal->TimeStep = 1;
    state->dataGlobal->CurrentTime = 1.0;
    state->dataHVACGlobal->TimeStepSys = 1.0 / 7.0;
    InitializeRuntimeLanguage(*state, EMSCallFrom::EndSystemTimestepBeforeHVACReporting);

    auto const &builtins = *state->dataRuntimeLangProcessor;
    auto const &variables = state->dataRuntimeLang->ErlVariable;
    EXPECT_DOUBLE_EQ(60.0 / 7.0, variables(builtins.MinuteVariableNum).Value.Number);

    // HVACManager accumulates elapsed time after each completed substep.
    for (int step = 0; step < 6; ++step) {
        state->dataHVACGlobal->SysTimeElapsed += state->dataHVACGlobal->TimeStepSys;
    }
    InitializeRuntimeLanguage(*state, EMSCallFrom::EndSystemTimestepBeforeHVACReporting);
    EXPECT_EQ(1.0, variables(builtins.CurrentTimeVariableNum).Value.Number);
    EXPECT_EQ(60.0, variables(builtins.MinuteVariableNum).Value.Number);
}
