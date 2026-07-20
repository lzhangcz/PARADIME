"""Checks the shell's own tick-based timer against the host wall clock.

`timer_wait(100)` asks the shell to busy-wait for one hundred milliseconds
and report how many ticks its own elapsed-timer measured; the one-tick
quantization allowance covers ordinary rounding between the countdown and
the elapsed timer. The host wall-clock bound is a much looser sanity check
on the whole round trip (the shell's wait plus serial and scheduling
latency on both ends), not a precision timing assertion.
"""

import time

REQUESTED_MILLISECONDS = 100
EXPECTED_TICKS = (100, 101)
MINIMUM_SECONDS = 0.095
MAXIMUM_SECONDS = 0.4


def test_timer_wait_matches_host_wall_clock_within_tolerance(shell):
    started = time.monotonic()
    elapsed_ticks = shell.timer_wait(REQUESTED_MILLISECONDS)
    seconds = time.monotonic() - started

    assert elapsed_ticks in EXPECTED_TICKS
    assert MINIMUM_SECONDS <= seconds <= MAXIMUM_SECONDS
