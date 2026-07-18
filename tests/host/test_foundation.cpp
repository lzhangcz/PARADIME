extern "C" {
#include "paradime/assert.h"
#include "paradime/error.h"
#include "paradime/types.h"
#include "paradime/version.h"
}

#include <gtest/gtest.h>

TEST(TypesTest, ArrayLengthCountsElements)
{
    paradime_octet_t storage[17];
    EXPECT_EQ(PARADIME_ARRAY_LENGTH(storage), 17U);
}

TEST(TypesTest, OctetHoldsFullEightBitRange)
{
    paradime_octet_t octet = 0xFFU;
    EXPECT_EQ(octet, 0xFFU);
}

TEST(TypesTest, StaticAssertCompilesWhenConditionHolds)
{
    PARADIME_STATIC_ASSERT(sizeof(paradime_octet_t) >= 1, octet_is_at_least_one_char);
    SUCCEED();
}

TEST(ErrorTest, OkIsZero)
{
    EXPECT_EQ(PARADIME_OK, 0);
}

TEST(ErrorTest, ErrorValuesAreDistinct)
{
    EXPECT_NE(PARADIME_ERROR_FULL, PARADIME_ERROR_EMPTY);
    EXPECT_NE(PARADIME_ERROR_INVALID_ARGUMENT, PARADIME_ERROR_STATE);
}

TEST(VersionTest, VersionMacrosAreDefined)
{
    EXPECT_EQ(PARADIME_VERSION_MAJOR, 0);
    EXPECT_EQ(PARADIME_VERSION_MINOR, 1);
    EXPECT_EQ(PARADIME_VERSION_PATCH, 0);
}

TEST(AssertDeathTest, FailedAssertionAborts)
{
    EXPECT_DEATH(PARADIME_ASSERT(1 == 2), "");
}

TEST(AssertTest, PassingAssertionIsNoOp)
{
    PARADIME_ASSERT(1 == 1);
    SUCCEED();
}
