extern "C" {
#include "paradime/utility/runnable.h"
#include "paradime/utility/scheduler.h"
}

#include <gtest/gtest.h>

#include "support/fake_tick.h"

namespace
{

struct RunCounter {
    uint32_t runs = 0U;
};

void countRun(void *context)
{
    static_cast<RunCounter *>(context)->runs += 1U;
}

paradime_runnable_t counterRunnable(RunCounter *counter)
{
    return paradime_runnable_t{counter, &countRun};
}

} // namespace

TEST(RunnableTest, RunInvokesTheFunctionWithItsContext)
{
    RunCounter counter;
    paradime_runnable_t runnable = counterRunnable(&counter);
    paradime_runnable_run(&runnable);
    EXPECT_EQ(counter.runs, 1U);
}

class SchedulerTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        ASSERT_EQ(paradime_scheduler_init(&scheduler, tick.interface(), slots,
                                          PARADIME_ARRAY_LENGTH(slots)),
                  PARADIME_OK);
    }

    FakeTick tick;
    paradime_scheduler_slot_t slots[2] = {};
    paradime_scheduler_t scheduler = {};
    RunCounter counter;
};

TEST_F(SchedulerTest, RejectsZeroPeriod)
{
    EXPECT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&counter), 0U),
              PARADIME_ERROR_INVALID_ARGUMENT);
}

TEST_F(SchedulerTest, RejectsPeriodBeyondHalfTheCounterRange)
{
    EXPECT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&counter), 0x80000000U),
              PARADIME_ERROR_INVALID_ARGUMENT);
    EXPECT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&counter), 0x7FFFFFFFU),
              PARADIME_OK);
}

TEST(SchedulerInitTest, RejectsZeroSlotCount)
{
    FakeTick tick;
    paradime_scheduler_slot_t slots[1] = {};
    paradime_scheduler_t scheduler = {};
    EXPECT_EQ(paradime_scheduler_init(&scheduler, tick.interface(), slots, 0U),
              PARADIME_ERROR_INVALID_ARGUMENT);
}

TEST_F(SchedulerTest, ReturnsFullWhenEverySlotIsTaken)
{
    ASSERT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&counter), 10U), PARADIME_OK);
    ASSERT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&counter), 10U), PARADIME_OK);
    EXPECT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&counter), 10U),
              PARADIME_ERROR_FULL);
}

TEST_F(SchedulerTest, DoesNotRunBeforeThePeriodElapses)
{
    ASSERT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&counter), 10U), PARADIME_OK);
    tick.advance(9U);
    paradime_scheduler_run_pending(&scheduler);
    EXPECT_EQ(counter.runs, 0U);
}

TEST_F(SchedulerTest, RunsWhenThePeriodElapses)
{
    ASSERT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&counter), 10U), PARADIME_OK);
    tick.advance(10U);
    paradime_scheduler_run_pending(&scheduler);
    EXPECT_EQ(counter.runs, 1U);
}

TEST_F(SchedulerTest, RunsOncePerPeriodNotOncePerCall)
{
    ASSERT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&counter), 10U), PARADIME_OK);
    tick.advance(10U);
    paradime_scheduler_run_pending(&scheduler);
    paradime_scheduler_run_pending(&scheduler); /* same tick: nothing new due */
    EXPECT_EQ(counter.runs, 1U);
    tick.advance(10U);
    paradime_scheduler_run_pending(&scheduler);
    EXPECT_EQ(counter.runs, 2U);
}

TEST_F(SchedulerTest, RunsTwoTasksAtTheirOwnRates)
{
    RunCounter fast;
    RunCounter slow;
    ASSERT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&fast), 10U), PARADIME_OK);
    ASSERT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&slow), 25U), PARADIME_OK);

    for (int step = 0; step < 5; ++step) {
        tick.advance(10U);
        paradime_scheduler_run_pending(&scheduler);
    }

    EXPECT_EQ(fast.runs, 5U);
    EXPECT_EQ(slow.runs, 2U); /* due at ticks 25 and 50 */
}

TEST_F(SchedulerTest, KeepsSchedulingAcrossTickRollover)
{
    tick.set(0xFFFFFFF6U);
    ASSERT_EQ(paradime_scheduler_add(&scheduler, counterRunnable(&counter), 10U), PARADIME_OK);
    tick.advance(10U); /* wraps to 0x0 */
    paradime_scheduler_run_pending(&scheduler);
    tick.advance(10U);
    paradime_scheduler_run_pending(&scheduler);
    EXPECT_EQ(counter.runs, 2U);
}
