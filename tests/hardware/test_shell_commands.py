"""Exercises the shell's simple fixed commands: ping, version, and gpio.

These are the cheapest possible board tests: each one issues a single
request and checks a single response. The gpio test leaves the status LED
off when it finishes, so the board's visible state is the same after the
test suite runs as it was before.
"""

PING_PAYLOAD = bytes([0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77])
EXPECTED_VERSION = (0, 1, 0)


def test_ping_round_trips_arbitrary_octets(shell):
    assert shell.ping(PING_PAYLOAD) == PING_PAYLOAD


def test_version_reports_the_expected_release(shell):
    assert shell.version() == EXPECTED_VERSION


def test_gpio_set_and_get_round_trip_both_levels(shell):
    shell.gpio_set(True)
    assert shell.gpio_get() is True

    shell.gpio_set(False)
    assert shell.gpio_get() is False
