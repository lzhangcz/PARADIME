"""The Python wire-format mirror must match the C implementation exactly.

The vectors here are the same published values the C unit tests pin, so a
pass on both sides means the two implementations agree by construction.
"""

from paradime_testing import wire_format


def test_cobs_matches_the_published_vectors():
    vectors = [
        (b"", b"\x01"),
        (b"\x00", b"\x01\x01"),
        (b"\x00\x00", b"\x01\x01\x01"),
        (b"\x11\x22\x00\x33", b"\x03\x11\x22\x02\x33"),
        (b"\x11\x22\x33\x44", b"\x05\x11\x22\x33\x44"),
        (b"\x11\x00\x00\x00", b"\x02\x11\x01\x01\x01"),
    ]
    for plain, encoded in vectors:
        assert wire_format.cobs_encode(plain) == encoded
        assert wire_format.cobs_decode(encoded) == plain


def test_cobs_full_block_is_canonical():
    plain = bytes(range(1, 255))
    encoded = wire_format.cobs_encode(plain)
    assert encoded == b"\xff" + plain
    assert wire_format.cobs_decode(encoded) == plain


def test_crc16_matches_the_published_check_value():
    assert wire_format.crc16_ccitt(b"123456789") == 0x29B1


def test_empty_payload_frame_is_deterministic():
    assert wire_format.frame_encode(b"") == b"\x03\xff\xff\x00"


def test_frame_round_trip_through_the_stream_decoder():
    stream = wire_format.frame_encode(b"\x01\x02\x00\xff") + wire_format.frame_encode(b"\x99")
    payloads, remainder, error_count = wire_format.frame_decode_stream(stream)
    assert payloads == [b"\x01\x02\x00\xff", b"\x99"]
    assert remainder == b""
    assert error_count == 0


def test_corrupted_frame_is_dropped_and_counted():
    good = wire_format.frame_encode(b"\x42\x43")
    corrupted = bytes([good[0], good[1] ^ 0x20]) + good[2:]
    payloads, _, error_count = wire_format.frame_decode_stream(corrupted)
    assert payloads == []
    assert error_count == 1
