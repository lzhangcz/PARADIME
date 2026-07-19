#ifndef PARADIME_TESTS_SUPPORT_FAKE_TICK_H
#define PARADIME_TESTS_SUPPORT_FAKE_TICK_H

extern "C" {
#include "paradime/hardware/tick.h"
}

/*
 * Manually advanced tick source. Tests control time explicitly, which makes
 * every timer and scheduler expectation deterministic.
 */
class FakeTick
{
  public:
    FakeTick() : count_(0U), tick_{this, &operations_}
    {
    }

    const paradime_tick_t *interface() const
    {
        return &tick_;
    }
    void set(uint32_t count)
    {
        count_ = count;
    }
    void advance(uint32_t ticks)
    {
        count_ += ticks;
    }

  private:
    static uint32_t getCount(void *context)
    {
        return static_cast<FakeTick *>(context)->count_;
    }

    static inline const paradime_tick_operations_t operations_ = {&FakeTick::getCount};
    uint32_t count_;
    paradime_tick_t tick_;
};

#endif // PARADIME_TESTS_SUPPORT_FAKE_TICK_H
