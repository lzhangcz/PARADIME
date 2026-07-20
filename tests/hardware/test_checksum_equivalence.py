"""The shell's CRC-32 must agree with Python's `zlib` implementation.

Covers the empty payload, the same nine-octet check-value string the C unit
tests pin ("123456789"), and a longer pseudorandom payload (seeded for
reproducibility). Together these cross-check the firmware's CRC-32, the
wire format, and the host's reference implementation against each other.
"""

import random
import zlib

RANDOM_SEED = 20260719
RANDOM_PAYLOAD_LENGTH = 200


def test_crc32_matches_zlib_for_several_payloads(shell):
    generator = random.Random(RANDOM_SEED)
    random_payload = bytes(generator.randrange(256) for _ in range(RANDOM_PAYLOAD_LENGTH))
    payloads = [b"", b"123456789", random_payload]

    for payload in payloads:
        assert shell.crc32_compute(payload) == zlib.crc32(payload) & 0xFFFFFFFF
