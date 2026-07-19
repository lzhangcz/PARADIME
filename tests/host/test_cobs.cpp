extern "C" {
#include "paradime/communication/cobs.h"
}

#include <gtest/gtest.h>

#include <vector>

namespace
{

std::vector<paradime_octet_t> encode(const std::vector<paradime_octet_t> &input)
{
    std::vector<paradime_octet_t> output(PARADIME_COBS_ENCODED_BOUND(input.size()));
    size_t output_length = 0U;
    EXPECT_EQ(paradime_cobs_encode(input.data(), input.size(), output.data(), output.size(),
                                   &output_length),
              PARADIME_OK);
    output.resize(output_length);
    return output;
}

std::vector<paradime_octet_t> decode(const std::vector<paradime_octet_t> &input)
{
    std::vector<paradime_octet_t> output(input.size() + 1U);
    size_t output_length = 0U;
    EXPECT_EQ(paradime_cobs_decode(input.data(), input.size(), output.data(), output.size(),
                                   &output_length),
              PARADIME_OK);
    output.resize(output_length);
    return output;
}

} // namespace

/* The five short vectors below are the published examples from the COBS
 * paper / Wikipedia article. */
TEST(CobsEncodeTest, EncodesThePublishedShortVectors)
{
    EXPECT_EQ(encode({}), (std::vector<paradime_octet_t>{0x01}));
    EXPECT_EQ(encode({0x00}), (std::vector<paradime_octet_t>{0x01, 0x01}));
    EXPECT_EQ(encode({0x00, 0x00}), (std::vector<paradime_octet_t>{0x01, 0x01, 0x01}));
    EXPECT_EQ(encode({0x11, 0x22, 0x00, 0x33}),
              (std::vector<paradime_octet_t>{0x03, 0x11, 0x22, 0x02, 0x33}));
    EXPECT_EQ(encode({0x11, 0x22, 0x33, 0x44}),
              (std::vector<paradime_octet_t>{0x05, 0x11, 0x22, 0x33, 0x44}));
    EXPECT_EQ(encode({0x11, 0x00, 0x00, 0x00}),
              (std::vector<paradime_octet_t>{0x02, 0x11, 0x01, 0x01, 0x01}));
}

TEST(CobsEncodeTest, AFullBlockOf254NonZeroOctetsEncodesCanonically)
{
    std::vector<paradime_octet_t> input;
    for (unsigned int value = 1U; value <= 254U; ++value) {
        input.push_back(static_cast<paradime_octet_t>(value));
    }
    std::vector<paradime_octet_t> expected = input;
    expected.insert(expected.begin(), 0xFF);
    EXPECT_EQ(encode(input), expected); /* 255 octets, no trailing empty block */
}

TEST(CobsEncodeTest, EncodedOutputNeverContainsZero)
{
    std::vector<paradime_octet_t> input;
    for (unsigned int index = 0U; index < 600U; ++index) {
        input.push_back(static_cast<paradime_octet_t>(index % 7U)); /* many zeros */
    }
    for (paradime_octet_t value : encode(input)) {
        EXPECT_NE(value, 0x00);
    }
}

TEST(CobsRoundTripTest, RoundTripsArbitraryContentIncludingLongRuns)
{
    std::vector<paradime_octet_t> input;
    for (unsigned int index = 0U; index < 1000U; ++index) {
        input.push_back(static_cast<paradime_octet_t>((index * 31U) & 0xFFU));
    }
    EXPECT_EQ(decode(encode(input)), input);
}

TEST(CobsDecodeTest, DecodesInPlace)
{
    std::vector<paradime_octet_t> buffer = {0x03, 0x11, 0x22, 0x02, 0x33};
    size_t output_length = 0U;
    ASSERT_EQ(paradime_cobs_decode(buffer.data(), buffer.size(), buffer.data(), buffer.size(),
                                   &output_length),
              PARADIME_OK);
    buffer.resize(output_length);
    EXPECT_EQ(buffer, (std::vector<paradime_octet_t>{0x11, 0x22, 0x00, 0x33}));
}

TEST(CobsDecodeTest, RejectsAZeroOctetInsideTheEncodedData)
{
    std::vector<paradime_octet_t> bad = {0x03, 0x11, 0x00, 0x02, 0x33};
    paradime_octet_t output[8] = {};
    size_t output_length = 0U;
    EXPECT_EQ(paradime_cobs_decode(bad.data(), bad.size(), output, 8U, &output_length),
              PARADIME_ERROR_INVALID_ARGUMENT);
}

TEST(CobsDecodeTest, RejectsACodeThatRunsPastTheEnd)
{
    std::vector<paradime_octet_t> truncated = {0x05, 0x11, 0x22};
    paradime_octet_t output[8] = {};
    size_t output_length = 0U;
    EXPECT_EQ(paradime_cobs_decode(truncated.data(), truncated.size(), output, 8U, &output_length),
              PARADIME_ERROR_INVALID_ARGUMENT);
}

TEST(CobsEncodeTest, ReportsFullWhenTheOutputIsTooSmall)
{
    std::vector<paradime_octet_t> input = {0x11, 0x22, 0x33};
    paradime_octet_t output[3] = {}; /* needs 4 */
    size_t output_length = 0U;
    EXPECT_EQ(paradime_cobs_encode(input.data(), input.size(), output, 3U, &output_length),
              PARADIME_ERROR_FULL);
}

TEST(CobsDecodeTest, ReportsFullWhenTheOutputIsTooSmall)
{
    std::vector<paradime_octet_t> encoded = {0x05, 0x11, 0x22, 0x33, 0x44};
    paradime_octet_t output[3] = {}; /* needs 4 */
    size_t output_length = 0U;
    EXPECT_EQ(paradime_cobs_decode(encoded.data(), encoded.size(), output, 3U, &output_length),
              PARADIME_ERROR_FULL);
}
