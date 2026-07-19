extern "C" {
#include "paradime/utility/crc.h"
}

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace
{

std::vector<paradime_octet_t> toOctets(const std::string &text)
{
    return std::vector<paradime_octet_t>(text.begin(), text.end());
}

const std::string kCheckInput = "123456789";

} // namespace

TEST(Crc16Test, MatchesThePublishedCheckValue)
{
    auto octets = toOctets(kCheckInput);
    EXPECT_EQ(paradime_crc16_ccitt_compute(octets.data(), octets.size()), 0x29B1U);
}

TEST(Crc16Test, EmptyInputYieldsTheInitialValue)
{
    EXPECT_EQ(paradime_crc16_ccitt_compute(nullptr, 0U), PARADIME_CRC16_CCITT_INITIAL);
}

TEST(Crc16Test, StreamingInChunksMatchesOneShot)
{
    auto first = toOctets("1234");
    auto second = toOctets("56789");

    uint16_t crc = PARADIME_CRC16_CCITT_INITIAL;
    crc = paradime_crc16_ccitt_update(crc, first.data(), first.size());
    crc = paradime_crc16_ccitt_update(crc, second.data(), second.size());

    EXPECT_EQ(crc, 0x29B1U);
}

TEST(Crc32Test, MatchesThePublishedCheckValue)
{
    auto octets = toOctets(kCheckInput);
    EXPECT_EQ(paradime_crc32_compute(octets.data(), octets.size()), 0xCBF43926UL);
}

TEST(Crc32Test, EmptyInputYieldsZero)
{
    EXPECT_EQ(paradime_crc32_compute(nullptr, 0U), 0x00000000UL);
}

TEST(Crc32Test, StreamingInChunksMatchesOneShot)
{
    auto first = toOctets("12");
    auto second = toOctets("3456789");

    uint32_t crc = PARADIME_CRC32_INITIAL;
    crc = paradime_crc32_update(crc, first.data(), first.size());
    crc = paradime_crc32_update(crc, second.data(), second.size());

    EXPECT_EQ(paradime_crc32_finish(crc), 0xCBF43926UL);
}
