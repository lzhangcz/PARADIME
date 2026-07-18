extern "C" {
#include "paradime/utility/ring_buffer.h"
}

#include <gtest/gtest.h>

class RingBufferTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        ASSERT_EQ(paradime_ring_buffer_init(&buffer, storage, PARADIME_ARRAY_LENGTH(storage)),
                  PARADIME_OK);
    }

    paradime_octet_t storage[8] = {};
    paradime_ring_buffer_t buffer = {};
};

TEST_F(RingBufferTest, StartsEmpty)
{
    EXPECT_TRUE(paradime_ring_buffer_is_empty(&buffer));
    EXPECT_FALSE(paradime_ring_buffer_is_full(&buffer));
    EXPECT_EQ(paradime_ring_buffer_count(&buffer), 0U);
}

TEST_F(RingBufferTest, CapacityIsStorageLengthMinusOne)
{
    EXPECT_EQ(paradime_ring_buffer_capacity(&buffer), 7U);
}

TEST(RingBufferInitTest, RejectsStorageSmallerThanTwo)
{
    paradime_octet_t tiny[1] = {};
    paradime_ring_buffer_t buffer = {};
    EXPECT_EQ(paradime_ring_buffer_init(&buffer, tiny, 1U), PARADIME_ERROR_INVALID_ARGUMENT);
}
