// EnergyPlus, Copyright (c) 1996-2026, The Board of Trustees of the
// University of Illinois, The Regents of the University of California,
// through Ernest Orlando Lawrence Berkeley National Laboratory, and
// other contributors. All rights reserved.
//
// EnergyPlus is free software: you can redistribute it and/or modify it
// under the terms of the GNU General Public License as published by the
// Free Software Foundation, either version 3 of the License, or (at your
// option) any later version.

#include <gtest/gtest.h>
#include <EnergyPlus/Data/EnergyPlusData.hh>
#include <EnergyPlus/DataGlobals.hh>
#include <EnergyPlus/GroundTemperatureModeling/GradientsGTM.hh>
#include <EnergyPlus/GroundTemperatureModeling/GroundTemperatureModelManager.hh>
#include <EnergyPlus/InputProcessing/InputProcessor.hh>
#include "Fixtures/EnergyPlusFixture.hh"
#include <nlohmann/json.hpp>
#include <array>
#include <cmath>
#include <limits>

using namespace EnergyPlus;
using namespace EnergyPlus::GroundTemp;

class GradientsGTMTest : public EnergyPlusFixture
{
protected:
    void SetUp() override
    {
        EnergyPlusFixture::SetUp();
        gtm = std::make_unique<GradientsGTM>();
        state->dataGlobal->HourOfDay = 0;
    }
    nlohmann::json pairProfile()
    {
        return {{"number_of_segments", 2}, {"transition_depth", 15.0}, {"blend_width", 5.0},
                {"reference_temperature", 12.0}, {"upper_depth_1", 15.0},
                {"segments", nlohmann::json::array({{{"lower_depth", 50.0}, {"gradient", 0.030}},
                                                   {{"lower_depth", 100.0}, {"gradient", 0.050}}})}};
    }
    std::unique_ptr<GradientsGTM> gtm;
};

TEST_F(GradientsGTMTest, PairedSingleSegment)
{
    auto j = pairProfile();
    j["number_of_segments"] = 1;
    j["reference_temperature"] = 15.0;
    j["segments"] = nlohmann::json::array({{{"lower_depth", 100.0}, {"gradient", 0.057}}});
    gtm->parseGradientSegments(*state, j);
    gtm->setBoreholeDepth(*state, 100.0);
    EXPECT_NEAR(gtm->testSegmentTemp(15.0), 15.0, 1e-9);
    EXPECT_NEAR(gtm->testSegmentTemp(50.0), 16.995, 1e-9);
}

TEST_F(GradientsGTMTest, PairedNativeIDFFourSegments)
{
    ASSERT_TRUE(process_idf("Site:GroundTemperature:Undisturbed:GradientSegments, Paired IDF Profile,"
                            "4,15,5,12,15,35,0.030,50,0.040,75,0.050,100,0.060;"));
    auto const &objects = state->dataInputProcessing->inputProcessor->epJSON.at(
        "Site:GroundTemperature:Undisturbed:GradientSegments");
    ASSERT_EQ(objects.size(), 1u);
    auto const &input = objects.begin().value();
    ASSERT_TRUE(input.contains("upper_depth_1"));
    ASSERT_EQ(input.at("segments").size(), 4u);
    EXPECT_FALSE(input.at("segments")[0].contains("upper_depth"));
    gtm->parseGradientSegments(*state, input);
    gtm->setBoreholeDepth(*state, 100.0);
    EXPECT_NEAR(gtm->testSegmentTemp(100.0), 15.95, 1e-9);
}

TEST_F(GradientsGTMTest, PairedTwoSegmentsAreCumulative)
{
    auto j = pairProfile();
    j["number_of_segments"] = 2.0; // A mathematically integral JSON number is valid.
    gtm->parseGradientSegments(*state, j);
    gtm->setBoreholeDepth(*state, 100.0);
    EXPECT_NEAR(gtm->testSegmentTemp(50.0), 13.05, 1e-9);
    EXPECT_NEAR(gtm->testSegmentTemp(76.0), 14.35, 1e-9);
    EXPECT_NEAR(gtm->testSegmentTemp(100.0), 15.55, 1e-9);
    EXPECT_NEAR(gtm->testSegmentTemp(101.0), 15.60, 1e-9);
}

TEST_F(GradientsGTMTest, PairedFourSegments)
{
    auto j = pairProfile();
    j["number_of_segments"] = 4;
    j["segments"] = nlohmann::json::array({{{"lower_depth", 35.0}, {"gradient", 0.030}},
                                           {{"lower_depth", 50.0}, {"gradient", 0.040}},
                                           {{"lower_depth", 75.0}, {"gradient", 0.050}},
                                           {{"lower_depth", 100.0}, {"gradient", 0.060}}});
    gtm->parseGradientSegments(*state, j);
    gtm->setBoreholeDepth(*state, 100.0);
    EXPECT_NEAR(gtm->testSegmentTemp(100.0), 15.95, 1e-9);
}

TEST_F(GradientsGTMTest, PairedBlendWeightProfile)
{
    gtm->parseGradientSegments(*state, pairProfile());
    gtm->setBoreholeDepth(*state, 100.0);
    EXPECT_NEAR(gtm->testBlendWeight(12.5), 0.0, 1e-12);
    EXPECT_NEAR(gtm->testBlendWeight(15.0), 0.5, 1e-12);
    EXPECT_NEAR(gtm->testBlendWeight(17.5), 1.0, 1e-12);
}

TEST_F(GradientsGTMTest, PairedReferenceTemperature)
{
    auto j = pairProfile();
    j["reference_temperature"] = 18.5;
    gtm->parseGradientSegments(*state, j);
    gtm->setBoreholeDepth(*state, 100.0);
    EXPECT_NEAR(gtm->testSegmentTemp(50.0), 19.55, 1e-9);
}

TEST_F(GradientsGTMTest, PairedRejectsMissingFirstUpperDepth)
{
    auto j = pairProfile(); j.erase("upper_depth_1");
    EXPECT_ANY_THROW(gtm->parseGradientSegments(*state, j));
}

TEST_F(GradientsGTMTest, PairedRejectsCountMismatch)
{
    auto j = pairProfile(); j["number_of_segments"] = 3;
    EXPECT_ANY_THROW(gtm->parseGradientSegments(*state, j));
}

TEST_F(GradientsGTMTest, PairedRejectsNonIncreasingBoundary)
{
    auto j = pairProfile(); j["segments"][1]["lower_depth"] = 50.0;
    EXPECT_ANY_THROW(gtm->parseGradientSegments(*state, j));
}

TEST_F(GradientsGTMTest, PairedRejectsMissingGradient)
{
    auto j = pairProfile(); j["segments"][1].erase("gradient");
    EXPECT_ANY_THROW(gtm->parseGradientSegments(*state, j));
}

TEST_F(GradientsGTMTest, PairedRejectsNonFiniteGradient)
{
    auto j = pairProfile(); j["segments"][0]["gradient"] = std::numeric_limits<Real64>::quiet_NaN();
    EXPECT_ANY_THROW(gtm->parseGradientSegments(*state, j));
}

TEST_F(GradientsGTMTest, PairedRejectsLegacyExplicitUpperDepths)
{
    auto j = pairProfile(); j["segments"][1]["upper_depth"] = 50.0;
    EXPECT_ANY_THROW(gtm->parseGradientSegments(*state, j));
}

TEST_F(GradientsGTMTest, PairedBoreholeDepthMismatchWarning)
{
    auto j = pairProfile(); j["number_of_segments"] = 1;
    j["segments"] = nlohmann::json::array({{{"lower_depth", 80.0}, {"gradient", 0.030}}});
    gtm->parseGradientSegments(*state, j);
    gtm->setBoreholeDepth(*state, 100.0);
    EXPECT_TRUE(compare_err_stream_substring("deepest gradient segment ends above the borehole bottom", true));
}

TEST_F(GradientsGTMTest, PairedNestedFlatHybridEquivalence42)
{
    ASSERT_TRUE(process_idf("Site:GroundTemperature:Undisturbed:KusudaAchenbach, Paired Kusuda Reference,"
                            "2.403,920,2551.09,12.57,15.1,35;"));
    auto *kusuda = GroundTemp::GetGroundTempModelAndInit(*state, GroundTemp::ModelType::Kusuda,
                                                       "PAIRED KUSUDA REFERENCE");
    ASSERT_NE(kusuda, nullptr);
    auto nested = pairProfile();
    nlohmann::json flat = {{"number_of_segments", 2}, {"transition_depth", 15.0}, {"blend_width", 5.0},
                           {"reference_temperature", 12.0}, {"upper_depth_1", 15.0},
                           {"lower_depth_1", 50.0}, {"gradient_1", 0.030},
                           {"lower_depth_2", 100.0}, {"gradient_2", 0.050}};
    GradientsGTM a, b;
    a.parseGradientSegments(*state, nested); b.parseGradientSegments(*state, flat);
    a.setBoreholeDepth(*state, 100.0); b.setBoreholeDepth(*state, 100.0);
    const std::array<Real64, 14> depths = {1.0,12.5,13.75,15.0,16.25,17.5,26.0,49.999,50.0,50.001,51.0,76.0,100.0,101.0};
    for (Real64 t : {0.0,1814400.0,15768000.0}) {
        for (Real64 z : depths) {
            SCOPED_TRACE(::testing::Message() << "time=" << t << ", depth=" << z);
            Real64 const expectedG = z <= 50.0 ? 12.0 + 0.030*(z-15.0) : 13.05 + 0.050*(z-50.0);
            Real64 const expectedW = z <= 12.5 ? 0.0 : (z >= 17.5 ? 1.0 : (z-12.5)/5.0);
            Real64 const k = kusuda->getGroundTempAtTimeInSeconds(*state,z,t);
            Real64 const expectedH = (1.0-expectedW)*k + expectedW*expectedG;
            EXPECT_TRUE(std::isfinite(k));
            EXPECT_NEAR(a.testSegmentTemp(z),expectedG,1e-9);
            EXPECT_NEAR(b.testSegmentTemp(z),expectedG,1e-9);
            EXPECT_NEAR(a.testBlendWeight(z),expectedW,1e-12);
            EXPECT_NEAR(b.testBlendWeight(z),expectedW,1e-12);
            auto const ah=a.getGroundTempAtTimeInSeconds(*state,z,t);
            auto const bh=b.getGroundTempAtTimeInSeconds(*state,z,t);
            EXPECT_NEAR(ah,expectedH,1e-9); EXPECT_NEAR(bh,expectedH,1e-9);
            EXPECT_NEAR(ah,bh,1e-12);
        }
    }
}
