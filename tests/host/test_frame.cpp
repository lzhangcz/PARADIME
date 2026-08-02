extern "C" {
#include "paradime/communication/frame.h"
}

#include <gtest/gtest.h>

#include <vector>

namespace
{

/* Encode a payload into a fresh wire-format frame. */
std::vector<paradime_octet_t> encodeFrame(std::vector<paradime_octet_t> payload)
{
    size_t payload_length = payload.size();
    payload.resize(payload_length + 2U); /* room for the appended CRC */
    std::vector<paradime_octet_t> output(PARADIME_FRAME_ENCODED_BOUND(payload_length));
    size_t output_length = 0U;
    EXPECT_EQ(paradime_frame_encode(payload.data(), payload_length, payload.size(), output.data(),
                                    output.size(), &output_length),
              PARADIME_OK);
    output.resize(output_length);
    return output;
}

} // namespace

class FrameDecoderTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        ASSERT_EQ(
            paradime_frame_decoder_init(&decoder, storage, sizeof(storage) / sizeof(storage[0])),
            PARADIME_OK);
    }

    paradime_frame_event_t feedAll(const std::vector<paradime_octet_t> &stream,
                                   size_t *ready_count = nullptr)
    {
        paradime_frame_event_t last = PARADIME_FRAME_MORE;
        for (paradime_octet_t octet : stream) {
            last = paradime_frame_decoder_feed(&decoder, octet);
            if ((ready_count != nullptr) && (last == PARADIME_FRAME_READY)) {
                *ready_count += 1U;
            }
        }
        return last;
    }

    paradime_octet_t storage[64] = {};
    paradime_frame_decoder_t decoder = {};
};

TEST_F(FrameDecoderTest, EmptyPayloadHasADeterministicWireForm)
{
    /* CRC-16/CCITT-FALSE of nothing is the initial value 0xFFFF, so the
     * frame body is [0xFF, 0xFF]; COBS gives [0x03, 0xFF, 0xFF]; then the
     * delimiter. */
    EXPECT_EQ(encodeFrame({}), (std::vector<paradime_octet_t>{0x03, 0xFF, 0xFF, 0x00}));
}

TEST_F(FrameDecoderTest, RoundTripsAPayload)
{
    std::vector<paradime_octet_t> payload = {0x10, 0x00, 0x20, 0xFF};
    EXPECT_EQ(feedAll(encodeFrame(payload)), PARADIME_FRAME_READY);
    ASSERT_EQ(paradime_frame_decoder_payload_length(&decoder), payload.size());
    EXPECT_EQ(
        std::vector<paradime_octet_t>(paradime_frame_decoder_payload(&decoder),
                                      paradime_frame_decoder_payload(&decoder) + payload.size()),
        payload);
}

TEST_F(FrameDecoderTest, IgnoresIdleDelimitersBetweenFrames)
{
    EXPECT_EQ(paradime_frame_decoder_feed(&decoder, 0x00), PARADIME_FRAME_MORE);
    EXPECT_EQ(paradime_frame_decoder_feed(&decoder, 0x00), PARADIME_FRAME_MORE);
    EXPECT_EQ(feedAll(encodeFrame({0x42})), PARADIME_FRAME_READY);
}

TEST_F(FrameDecoderTest, DecodesBackToBackFrames)
{
    std::vector<paradime_octet_t> stream = encodeFrame({0x01});
    std::vector<paradime_octet_t> second = encodeFrame({0x02});
    stream.insert(stream.end(), second.begin(), second.end());
    size_t ready_count = 0U;
    feedAll(stream, &ready_count);
    EXPECT_EQ(ready_count, 2U);
    EXPECT_EQ(paradime_frame_decoder_payload(&decoder)[0], 0x02);
}

TEST_F(FrameDecoderTest, ReportsCrcErrorWhenAPayloadOctetIsCorrupted)
{
    std::vector<paradime_octet_t> stream = encodeFrame({0x11, 0x22, 0x33});
    stream[1] = (paradime_octet_t)(stream[1] ^ 0x40U); /* corrupt inside, keep non-zero */
    EXPECT_EQ(feedAll(stream), PARADIME_FRAME_ERROR_CRC);
}

TEST_F(FrameDecoderTest, ReportsMalformedWhenTheFrameIsTruncated)
{
    /* Hand-built truncated frame: the block code 0x05 promises four data
     * octets but only two arrive before the delimiter, so the COBS code
     * runs past the end — deterministic, independent of CRC content. */
    std::vector<paradime_octet_t> stream = {0x05, 0x11, 0x22, 0x00};
    EXPECT_EQ(feedAll(stream), PARADIME_FRAME_ERROR_MALFORMED);
}

TEST_F(FrameDecoderTest, ReportsMalformedWhenTheBodyIsShorterThanTheCrc)
{
    /* [0x01] COBS-decodes to an empty body — shorter than the two CRC
     * octets. */
    EXPECT_EQ(paradime_frame_decoder_feed(&decoder, 0x01), PARADIME_FRAME_MORE);
    EXPECT_EQ(paradime_frame_decoder_feed(&decoder, 0x00), PARADIME_FRAME_ERROR_MALFORMED);
}

TEST_F(FrameDecoderTest, ReportsOverflowAndRecoversOnTheNextFrame)
{
    paradime_octet_t small_storage[8] = {};
    paradime_frame_decoder_t small_decoder = {};
    ASSERT_EQ(paradime_frame_decoder_init(&small_decoder, small_storage, 8U), PARADIME_OK);

    for (unsigned int index = 0U; index < 20U; ++index) {
        EXPECT_EQ(paradime_frame_decoder_feed(&small_decoder, 0x55), PARADIME_FRAME_MORE);
    }
    EXPECT_EQ(paradime_frame_decoder_feed(&small_decoder, 0x00), PARADIME_FRAME_ERROR_OVERFLOW);

    /* A small valid frame still fits and decodes after the overflow. */
    std::vector<paradime_octet_t> frame = encodeFrame({0x07});
    paradime_frame_event_t last = PARADIME_FRAME_MORE;
    for (paradime_octet_t octet : frame) {
        last = paradime_frame_decoder_feed(&small_decoder, octet);
    }
    EXPECT_EQ(last, PARADIME_FRAME_READY);
}

TEST(FrameEncodeTest, ReportsFullWhenThePayloadBufferLacksCrcRoom)
{
    paradime_octet_t payload[3] = {0x01, 0x02, 0x03}; /* no room for the CRC */
    paradime_octet_t output[16] = {};
    size_t output_length = 0U;
    EXPECT_EQ(paradime_frame_encode(payload, 3U, 3U, output, 16U, &output_length),
              PARADIME_ERROR_FULL);
}

TEST(FrameEncodeTest, ReportsFullWhenTheOutputLacksDelimiterRoom)
{
    /* One data octet plus its two CRC octets COBS-encode to exactly four
     * octets. An output buffer of exactly four octets lets the COBS encoding
     * fit but leaves no room for the trailing zero delimiter; the encoder
     * must report that rather than emit a frame missing its delimiter. */
    paradime_octet_t payload[3] = {0x01}; /* holds one data octet plus the CRC */
    paradime_octet_t output[4] = {};
    size_t output_length = 0U;
    EXPECT_EQ(paradime_frame_encode(payload, 1U, 3U, output, 4U, &output_length),
              PARADIME_ERROR_FULL);
}
