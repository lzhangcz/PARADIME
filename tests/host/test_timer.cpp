extern "C" {
#include "paradime/utility/timer.h"
}

#include <gtest/gtest.h>

#include "support/fake_tick.h"

class ElapsedTimerTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        ASSERT_EQ(paradime_elapsed_timer_init(&timer, tick.interface()), PARADIME_OK);
    }

    FakeTick tick;
    paradime_elapsed_timer_t timer = {};
};

TEST_F(ElapsedTimerTest, StartsAtZero)
{
    EXPECT_EQ(paradime_elapsed_timer_elapsed_ticks(&timer), 0U);
}

TEST_F(ElapsedTimerTest, CountsAdvancedTicks)
{
    tick.advance(250U);
    EXPECT_EQ(paradime_elapsed_timer_elapsed_ticks(&timer), 250U);
}

TEST_F(ElapsedTimerTest, RestartZeroesTheMeasurement)
{
    tick.advance(100U);
    paradime_elapsed_timer_restart(&timer);
    tick.advance(30U);
    EXPECT_EQ(paradime_elapsed_timer_elapsed_ticks(&timer), 30U);
}

TEST_F(ElapsedTimerTest, MeasuresCorrectlyAcrossCounterRollover)
{
    tick.set(0xFFFFFFF0U);
    paradime_elapsed_timer_restart(&timer);
    tick.advance(0x20U); /* wraps past 0xFFFFFFFF to 0x10 */
    EXPECT_EQ(paradime_elapsed_timer_elapsed_ticks(&timer), 0x20U);
}

class CountdownTimerTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        ASSERT_EQ(paradime_countdown_timer_init(&timer, tick.interface()), PARADIME_OK);
    }

    FakeTick tick;
    paradime_countdown_timer_t timer = {};
};

TEST_F(CountdownTimerTest, NeverExpiresBeforeStart)
{
    tick.advance(1000U);
    EXPECT_FALSE(paradime_countdown_timer_is_expired(&timer));
    EXPECT_EQ(paradime_countdown_timer_remaining_ticks(&timer), 0U);
}

TEST_F(CountdownTimerTest, IsNotExpiredBeforeTheDurationElapses)
{
    paradime_countdown_timer_start(&timer, 100U);
    tick.advance(99U);
    EXPECT_FALSE(paradime_countdown_timer_is_expired(&timer));
    EXPECT_EQ(paradime_countdown_timer_remaining_ticks(&timer), 1U);
}

TEST_F(CountdownTimerTest, ExpiresExactlyAtTheDuration)
{
    paradime_countdown_timer_start(&timer, 100U);
    tick.advance(100U);
    EXPECT_TRUE(paradime_countdown_timer_is_expired(&timer));
    EXPECT_EQ(paradime_countdown_timer_remaining_ticks(&timer), 0U);
}

TEST_F(CountdownTimerTest, ZeroDurationExpiresImmediately)
{
    paradime_countdown_timer_start(&timer, 0U);
    EXPECT_TRUE(paradime_countdown_timer_is_expired(&timer));
}

TEST_F(CountdownTimerTest, StopPreventsExpiry)
{
    paradime_countdown_timer_start(&timer, 10U);
    paradime_countdown_timer_stop(&timer);
    tick.advance(1000U);
    EXPECT_FALSE(paradime_countdown_timer_is_expired(&timer));
}

TEST_F(CountdownTimerTest, ExpiresCorrectlyAcrossCounterRollover)
{
    tick.set(0xFFFFFFFAU);
    paradime_countdown_timer_start(&timer, 16U);
    tick.advance(15U); /* now = 0x9, elapsed 15 */
    EXPECT_FALSE(paradime_countdown_timer_is_expired(&timer));
    tick.advance(1U); /* elapsed 16 */
    EXPECT_TRUE(paradime_countdown_timer_is_expired(&timer));
}
