extern "C" {
#include "paradime/os/critical_section.h"
#include "paradime/os/mutex.h"
}

#include <gtest/gtest.h>

TEST(CriticalSectionTest, DefaultImplementationNestsWithoutSideEffects)
{
    paradime_critical_section_state_t outer = paradime_critical_section_enter();
    paradime_critical_section_state_t inner = paradime_critical_section_enter();
    paradime_critical_section_exit(inner);
    paradime_critical_section_exit(outer);
    SUCCEED(); /* the default seam must be callable and nestable */
}

TEST(VoidMutexTest, InitializesAndLocksWithoutError)
{
    paradime_mutex_t mutex = {};
    ASSERT_EQ(paradime_mutex_init_void(&mutex), PARADIME_OK);
    EXPECT_EQ(paradime_mutex_lock(&mutex), PARADIME_OK);
    EXPECT_EQ(paradime_mutex_unlock(&mutex), PARADIME_OK);
}

TEST(VoidMutexTest, SurvivesRepeatedLockUnlockCycles)
{
    paradime_mutex_t mutex = {};
    ASSERT_EQ(paradime_mutex_init_void(&mutex), PARADIME_OK);
    for (int cycle = 0; cycle < 3; ++cycle) {
        EXPECT_EQ(paradime_mutex_lock(&mutex), PARADIME_OK);
        EXPECT_EQ(paradime_mutex_unlock(&mutex), PARADIME_OK);
    }
}

TEST(VoidMutexContractDeathTest, LockingAnUninitializedMutexAsserts)
{
    paradime_mutex_t mutex = {};
    EXPECT_DEATH(paradime_mutex_lock(&mutex), "");
}
