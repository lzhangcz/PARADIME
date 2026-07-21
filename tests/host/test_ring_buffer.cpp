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

TEST_F(RingBufferTest, WriteThenReadRoundTrips)
{
    ASSERT_EQ(paradime_ring_buffer_write(&buffer, 0xA5U), PARADIME_OK);
    EXPECT_EQ(paradime_ring_buffer_count(&buffer), 1U);

    paradime_octet_t value = 0U;
    ASSERT_EQ(paradime_ring_buffer_read(&buffer, &value), PARADIME_OK);
    EXPECT_EQ(value, 0xA5U);
    EXPECT_TRUE(paradime_ring_buffer_is_empty(&buffer));
}

TEST_F(RingBufferTest, PreservesFirstInFirstOutOrder)
{
    for (paradime_octet_t octet = 1U; octet <= 5U; ++octet) {
        ASSERT_EQ(paradime_ring_buffer_write(&buffer, octet), PARADIME_OK);
    }
    for (paradime_octet_t expected = 1U; expected <= 5U; ++expected) {
        paradime_octet_t value = 0U;
        ASSERT_EQ(paradime_ring_buffer_read(&buffer, &value), PARADIME_OK);
        EXPECT_EQ(value, expected);
    }
}

TEST_F(RingBufferTest, ReadFromEmptyReturnsEmptyError)
{
    paradime_octet_t value = 0U;
    EXPECT_EQ(paradime_ring_buffer_read(&buffer, &value), PARADIME_ERROR_EMPTY);
}

TEST_F(RingBufferTest, WriteToFullReturnsFullError)
{
    for (size_t index = 0U; index < paradime_ring_buffer_capacity(&buffer); ++index) {
        ASSERT_EQ(paradime_ring_buffer_write(&buffer, 0x11U), PARADIME_OK);
    }
    EXPECT_TRUE(paradime_ring_buffer_is_full(&buffer));
    EXPECT_EQ(paradime_ring_buffer_write(&buffer, 0x22U), PARADIME_ERROR_FULL);
}

TEST_F(RingBufferTest, WrapsAroundTheStorageBoundary)
{
    /* 20 interleaved write/read pairs on an 8-element storage forces the
     * indices to wrap several times. */
    for (unsigned int step = 0U; step < 20U; ++step) {
        paradime_octet_t written = (paradime_octet_t)(step & 0xFFU);
        ASSERT_EQ(paradime_ring_buffer_write(&buffer, written), PARADIME_OK);

        paradime_octet_t value = 0U;
        ASSERT_EQ(paradime_ring_buffer_read(&buffer, &value), PARADIME_OK);
        EXPECT_EQ(value, written);
    }
    EXPECT_TRUE(paradime_ring_buffer_is_empty(&buffer));
}

TEST_F(RingBufferTest, ClearEmptiesAFilledBuffer)
{
    ASSERT_EQ(paradime_ring_buffer_write(&buffer, 0x33U), PARADIME_OK);
    ASSERT_EQ(paradime_ring_buffer_write(&buffer, 0x44U), PARADIME_OK);

    paradime_ring_buffer_clear(&buffer);

    EXPECT_TRUE(paradime_ring_buffer_is_empty(&buffer));
    paradime_octet_t value = 0U;
    EXPECT_EQ(paradime_ring_buffer_read(&buffer, &value), PARADIME_ERROR_EMPTY);
}

TEST(RingBufferContractDeathTest, InitWithNullPointersAsserts)
{
    paradime_octet_t storage[4] = {};
    paradime_ring_buffer_t buffer = {};
    EXPECT_DEATH(paradime_ring_buffer_init(nullptr, storage, 4U), "");
    EXPECT_DEATH(paradime_ring_buffer_init(&buffer, nullptr, 4U), "");
}

TEST(RingBufferContractDeathTest, ReadIntoNullValueAsserts)
{
    paradime_octet_t storage[4] = {};
    paradime_ring_buffer_t buffer = {};
    ASSERT_EQ(paradime_ring_buffer_init(&buffer, storage, 4U), PARADIME_OK);
    /* The null-value check precedes the empty-buffer check, so no prior write
     * is needed to reach the asserted contract. */
    EXPECT_DEATH(paradime_ring_buffer_read(&buffer, nullptr), "");
}
