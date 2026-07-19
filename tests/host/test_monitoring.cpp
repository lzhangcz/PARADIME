extern "C" {
#include "paradime/monitoring/band_check.h"
#include "paradime/monitoring/check.h"
#include "paradime/monitoring/check_group.h"
#include "paradime/monitoring/max_check.h"
#include "paradime/monitoring/min_check.h"
}

#include <gtest/gtest.h>

#include "support/fake_tick.h"

class MaxCheckTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        paradime_max_check_config_t configuration = config();
        ASSERT_EQ(paradime_max_check_init(&max_check, &configuration), PARADIME_OK);
        check = paradime_max_check_as_check(&max_check);
    }

    paradime_max_check_config_t config()
    {
        paradime_max_check_config_t configuration = {};
        configuration.trip_level = 4200;
        configuration.trip_time_ticks = 50U;
        configuration.target = &bus_millivolts;
        configuration.tick_source = tick.interface();
        return configuration;
    }

    FakeTick tick;
    int32_t bus_millivolts = 3000;
    paradime_max_check_t max_check = {};
    paradime_check_t check = {};
};

TEST_F(MaxCheckTest, DoesNotTripWhileValueIsAtOrBelowTheLevel)
{
    bus_millivolts = 4200; /* boundary: not strictly above */
    paradime_check_run(&check);
    tick.advance(1000U);
    paradime_check_run(&check);
    EXPECT_FALSE(paradime_check_is_tripped(&check));
}

TEST_F(MaxCheckTest, DoesNotTripBeforeTheTripTimeElapses)
{
    bus_millivolts = 5000;
    paradime_check_run(&check);
    tick.advance(49U);
    paradime_check_run(&check);
    EXPECT_FALSE(paradime_check_is_tripped(&check));
}

TEST_F(MaxCheckTest, TripsWhenTheConditionPersistsForTheTripTime)
{
    bus_millivolts = 5000;
    paradime_check_run(&check);
    tick.advance(50U);
    paradime_check_run(&check);
    EXPECT_TRUE(paradime_check_is_tripped(&check));
}

TEST_F(MaxCheckTest, RestartsTheTripTimeWhenTheConditionClears)
{
    bus_millivolts = 5000;
    paradime_check_run(&check);
    tick.advance(40U);
    bus_millivolts = 3000; /* condition clears before the trip time */
    paradime_check_run(&check);
    tick.advance(5U);
    bus_millivolts = 5000; /* condition returns; timing restarts */
    paradime_check_run(&check);
    tick.advance(49U);
    paradime_check_run(&check);
    EXPECT_FALSE(paradime_check_is_tripped(&check));
}

TEST_F(MaxCheckTest, StaysTrippedAfterTheValueRecovers)
{
    bus_millivolts = 5000;
    paradime_check_run(&check);
    tick.advance(50U);
    paradime_check_run(&check);
    bus_millivolts = 3000;
    paradime_check_run(&check);
    EXPECT_TRUE(paradime_check_is_tripped(&check));
}

TEST_F(MaxCheckTest, ResetRearmsTheCheck)
{
    bus_millivolts = 5000;
    paradime_check_run(&check);
    tick.advance(50U);
    paradime_check_run(&check);
    paradime_check_reset(&check);
    EXPECT_FALSE(paradime_check_is_tripped(&check));
}

TEST_F(MaxCheckTest, ZeroTripTimeTripsOnTheFirstRunWithTheCondition)
{
    paradime_max_check_t immediate = {};
    paradime_max_check_config_t configuration = config();
    configuration.trip_time_ticks = 0U;
    ASSERT_EQ(paradime_max_check_init(&immediate, &configuration), PARADIME_OK);
    paradime_check_t immediate_check = paradime_max_check_as_check(&immediate);

    bus_millivolts = 4201;
    paradime_check_run(&immediate_check);
    EXPECT_TRUE(paradime_check_is_tripped(&immediate_check));
}

TEST(MaxCheckContractDeathTest, InitWithNullConfigurationAsserts)
{
    paradime_max_check_t max_check = {};
    EXPECT_DEATH(paradime_max_check_init(&max_check, nullptr), "");
}

class MinCheckTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        paradime_min_check_config_t configuration = {};
        configuration.trip_level = 1000;
        configuration.trip_time_ticks = 0U;
        configuration.target = &bus_millivolts;
        configuration.tick_source = tick.interface();
        ASSERT_EQ(paradime_min_check_init(&min_check, &configuration), PARADIME_OK);
        check = paradime_min_check_as_check(&min_check);
    }

    FakeTick tick;
    int32_t bus_millivolts = 3000;
    paradime_min_check_t min_check = {};
    paradime_check_t check = {};
};

TEST_F(MinCheckTest, DoesNotTripAtTheLevel)
{
    bus_millivolts = 1000; /* boundary: not strictly below */
    paradime_check_run(&check);
    EXPECT_FALSE(paradime_check_is_tripped(&check));
}

TEST_F(MinCheckTest, TripsBelowTheLevel)
{
    bus_millivolts = 999;
    paradime_check_run(&check);
    EXPECT_TRUE(paradime_check_is_tripped(&check));
}

TEST_F(MinCheckTest, ResetRearms)
{
    bus_millivolts = 0;
    paradime_check_run(&check);
    paradime_check_reset(&check);
    EXPECT_FALSE(paradime_check_is_tripped(&check));
}

class BandCheckTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        paradime_band_check_config_t configuration = {};
        configuration.low_level = 1000;
        configuration.high_level = 4800;
        configuration.trip_time_ticks = 0U;
        configuration.target = &bus_millivolts;
        configuration.tick_source = tick.interface();
        ASSERT_EQ(paradime_band_check_init(&band_check, &configuration), PARADIME_OK);
        check = paradime_band_check_as_check(&band_check);
    }

    FakeTick tick;
    int32_t bus_millivolts = 3000;
    paradime_band_check_t band_check = {};
    paradime_check_t check = {};
};

TEST_F(BandCheckTest, DoesNotTripInsideTheBandIncludingBoundaries)
{
    for (int32_t value : {1000, 3000, 4800}) {
        bus_millivolts = value;
        paradime_check_run(&check);
    }
    EXPECT_FALSE(paradime_check_is_tripped(&check));
}

TEST_F(BandCheckTest, TripsBelowTheBand)
{
    bus_millivolts = 999;
    paradime_check_run(&check);
    EXPECT_TRUE(paradime_check_is_tripped(&check));
}

TEST_F(BandCheckTest, TripsAboveTheBand)
{
    bus_millivolts = 4801;
    paradime_check_run(&check);
    EXPECT_TRUE(paradime_check_is_tripped(&check));
}

TEST(BandCheckConfigTest, RejectsAnInvertedBand)
{
    FakeTick tick;
    int32_t value = 0;
    paradime_band_check_t band_check = {};
    paradime_band_check_config_t configuration = {};
    configuration.low_level = 100;
    configuration.high_level = 99;
    configuration.trip_time_ticks = 0U;
    configuration.target = &value;
    configuration.tick_source = tick.interface();
    EXPECT_EQ(paradime_band_check_init(&band_check, &configuration),
              PARADIME_ERROR_INVALID_ARGUMENT);
}

class CheckGroupTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        paradime_max_check_config_t max_configuration = {};
        max_configuration.trip_level = 4200;
        max_configuration.trip_time_ticks = 0U;
        max_configuration.target = &bus_millivolts;
        max_configuration.tick_source = tick.interface();
        ASSERT_EQ(paradime_max_check_init(&max_check, &max_configuration), PARADIME_OK);

        paradime_min_check_config_t min_configuration = {};
        min_configuration.trip_level = 1000;
        min_configuration.trip_time_ticks = 0U;
        min_configuration.target = &bus_millivolts;
        min_configuration.tick_source = tick.interface();
        ASSERT_EQ(paradime_min_check_init(&min_check, &min_configuration), PARADIME_OK);

        members[0] = paradime_max_check_as_check(&max_check);
        members[1] = paradime_min_check_as_check(&min_check);
        ASSERT_EQ(paradime_check_group_init(&group, members, 2U), PARADIME_OK);
        group_check = paradime_check_group_as_check(&group);
    }

    FakeTick tick;
    int32_t bus_millivolts = 3000;
    paradime_max_check_t max_check = {};
    paradime_min_check_t min_check = {};
    paradime_check_t members[2] = {};
    paradime_check_group_t group = {};
    paradime_check_t group_check = {};
};

TEST_F(CheckGroupTest, IsNotTrippedWhenNoMemberTrips)
{
    paradime_check_run(&group_check);
    EXPECT_FALSE(paradime_check_is_tripped(&group_check));
}

TEST_F(CheckGroupTest, TripsWhenAnyMemberTrips)
{
    bus_millivolts = 5000; /* trips the max check only */
    paradime_check_run(&group_check);
    EXPECT_TRUE(paradime_check_is_tripped(&group_check));
}

TEST_F(CheckGroupTest, ResetResetsEveryMember)
{
    bus_millivolts = 5000;
    paradime_check_run(&group_check);
    bus_millivolts = 3000;
    paradime_check_reset(&group_check);
    EXPECT_FALSE(paradime_check_is_tripped(&group_check));
}

TEST(CheckGroupConfigTest, RejectsAnEmptyGroup)
{
    paradime_check_group_t group = {};
    paradime_check_t member = {};
    EXPECT_EQ(paradime_check_group_init(&group, &member, 0U), PARADIME_ERROR_INVALID_ARGUMENT);
}
