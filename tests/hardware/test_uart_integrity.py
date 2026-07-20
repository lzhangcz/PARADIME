"""Round-trips a thousand varying-length frames through the shell's echo.

The content is deterministic pseudorandom data (seeded for reproducibility,
not true randomness) so a failure is reproducible run to run; the lengths
cycle from 7 to 200 octets to exercise short frames, long frames, and
everything between. Requests are issued strictly sequentially — one echo
call at a time — because the client is a synchronous request/response
design with no pipelining. Every response must match its own request
exactly, and the client's cumulative checksum-error count must stay at
zero for the whole burst: any nonzero count means a frame was corrupted in
transit.
"""

import random

FRAME_COUNT = 1000
MINIMUM_LENGTH = 7
MAXIMUM_LENGTH = 200
RANDOM_SEED = 20260719


def test_thousand_frame_echo_burst_has_no_checksum_errors(shell):
    generator = random.Random(RANDOM_SEED)
    length_span = MAXIMUM_LENGTH - MINIMUM_LENGTH + 1

    for frame_index in range(FRAME_COUNT):
        length = MINIMUM_LENGTH + (frame_index % length_span)
        request = bytes(generator.randrange(256) for _ in range(length))
        response = shell.echo(request)
        assert response == request

    assert shell.checksum_error_count == 0
