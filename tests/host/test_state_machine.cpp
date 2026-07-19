extern "C" {
#include "paradime/state_machine/state_machine.h"
}

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace
{

struct Trace {
    std::vector<std::string> events;
};

void record(void *context, const char *event)
{
    static_cast<Trace *>(context)->events.push_back(event);
}

void idleEntry(void *context)
{
    record(context, "idle.entry");
}
void idleRun(void *context)
{
    record(context, "idle.run");
}
void idleExit(void *context)
{
    record(context, "idle.exit");
}
void activeEntry(void *context)
{
    record(context, "active.entry");
}
void activeRun(void *context)
{
    record(context, "active.run");
}
void activeExit(void *context)
{
    record(context, "active.exit");
}

const paradime_state_t kIdle = {&idleEntry, &idleRun, &idleExit, "idle"};
const paradime_state_t kActive = {&activeEntry, &activeRun, &activeExit, "active"};
const paradime_state_t kBare = {nullptr, nullptr, nullptr, nullptr};

} // namespace

class StateMachineTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        ASSERT_EQ(paradime_state_machine_init(&machine, &trace), PARADIME_OK);
    }

    Trace trace;
    paradime_state_machine_t machine = {};
};

TEST_F(StateMachineTest, StartRunsTheInitialStatesEntry)
{
    paradime_state_machine_start(&machine, &kIdle);
    EXPECT_EQ(trace.events, (std::vector<std::string>{"idle.entry"}));
    EXPECT_EQ(paradime_state_machine_current_state(&machine), &kIdle);
}

TEST_F(StateMachineTest, RunRunsTheCurrentStatesRunHook)
{
    paradime_state_machine_start(&machine, &kIdle);
    paradime_state_machine_run(&machine);
    paradime_state_machine_run(&machine);
    EXPECT_EQ(trace.events, (std::vector<std::string>{"idle.entry", "idle.run", "idle.run"}));
}

TEST_F(StateMachineTest, TransitionRunsExitThenEntryInOrder)
{
    paradime_state_machine_start(&machine, &kIdle);
    paradime_state_machine_transition(&machine, &kActive);
    EXPECT_EQ(trace.events, (std::vector<std::string>{"idle.entry", "idle.exit", "active.entry"}));
    EXPECT_TRUE(paradime_state_machine_is_in(&machine, &kActive));
    EXPECT_FALSE(paradime_state_machine_is_in(&machine, &kIdle));
}

TEST_F(StateMachineTest, SelfTransitionRerunsExitAndEntry)
{
    paradime_state_machine_start(&machine, &kActive);
    paradime_state_machine_transition(&machine, &kActive);
    EXPECT_EQ(trace.events,
              (std::vector<std::string>{"active.entry", "active.exit", "active.entry"}));
}

TEST_F(StateMachineTest, NullHooksAreSkipped)
{
    paradime_state_machine_start(&machine, &kBare);
    paradime_state_machine_run(&machine);
    paradime_state_machine_transition(&machine, &kIdle);
    EXPECT_EQ(trace.events, (std::vector<std::string>{"idle.entry"}));
}

TEST(StateMachineContractDeathTest, RunBeforeStartAsserts)
{
    Trace trace;
    paradime_state_machine_t machine = {};
    ASSERT_EQ(paradime_state_machine_init(&machine, &trace), PARADIME_OK);
    EXPECT_DEATH(paradime_state_machine_run(&machine), "");
}

TEST(StateMachineContractDeathTest, StartingTwiceAsserts)
{
    Trace trace;
    paradime_state_machine_t machine = {};
    ASSERT_EQ(paradime_state_machine_init(&machine, &trace), PARADIME_OK);
    paradime_state_machine_start(&machine, &kIdle);
    EXPECT_DEATH(paradime_state_machine_start(&machine, &kActive), "");
}

TEST(StateMachineContractDeathTest, TransitionToNullAsserts)
{
    Trace trace;
    paradime_state_machine_t machine = {};
    ASSERT_EQ(paradime_state_machine_init(&machine, &trace), PARADIME_OK);
    paradime_state_machine_start(&machine, &kIdle);
    EXPECT_DEATH(paradime_state_machine_transition(&machine, nullptr), "");
}
