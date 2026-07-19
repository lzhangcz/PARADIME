extern "C" {
#include "paradime/monitoring/check.h"
#include "paradime/monitoring/max_check.h"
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
