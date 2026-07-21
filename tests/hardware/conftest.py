"""Pytest configuration for the PARADIME hardware-in-the-loop test rig.

Host-only tests such as ``test_wire_format.py`` never touch these fixtures
and run with no command-line options and no board attached. Board tests
request the ``board`` or ``shell`` fixture, which skip the whole board test
session cleanly when no board name is given or no matching serial port is
found, so the suite is safe to run with real hardware absent.
"""

import glob
import pathlib
import time

import pytest
import serial
import yaml

from paradime_testing.client import FrameClient, ShellError
from paradime_testing.flasher import FlashError, MassStorageFlasher

BOARDS_FILE_PATH = pathlib.Path(__file__).parent / "boards.yaml"
REPOSITORY_ROOT = pathlib.Path(__file__).resolve().parent.parent.parent

SERIAL_PORT_WAIT_TIMEOUT_SECONDS = 15.0
SERIAL_PORT_POLL_INTERVAL_SECONDS = 0.5

SHELL_CONNECTION_ATTEMPTS = 5
SHELL_CONNECTION_RETRY_SECONDS = 1.0


def pytest_addoption(parser: pytest.Parser) -> None:
    parser.addoption(
        "--board",
        action="store",
        default=None,
        help="Name of the board to test against, as listed in boards.yaml. "
        "Required for any test that requests the board or shell fixture.",
    )
    parser.addoption(
        "--no-flash",
        action="store_true",
        default=False,
        help="Skip flashing the board firmware before running board tests; "
        "use whatever firmware is already on the board.",
    )


def _load_boards() -> dict:
    with BOARDS_FILE_PATH.open("r", encoding="utf-8") as boards_file:
        return yaml.safe_load(boards_file)


def _wait_for_serial_port(serial_port_glob: str) -> str | None:
    """Poll for a serial port matching ``serial_port_glob``, returning the
    first match or ``None`` if none appears within
    ``SERIAL_PORT_WAIT_TIMEOUT_SECONDS``.

    Mass-storage flashing re-enumerates the ST-Link, and on macOS the
    /dev/tty.usbmodem* suffix it enumerates under can change across that
    re-enumeration, so a path captured before flashing may no longer exist
    afterward; this bounded wait gives the new port node time to appear.
    """
    deadline = time.monotonic() + SERIAL_PORT_WAIT_TIMEOUT_SECONDS
    while True:
        matching_ports = sorted(glob.glob(serial_port_glob))
        if matching_ports:
            return matching_ports[0]
        if time.monotonic() >= deadline:
            return None
        time.sleep(SERIAL_PORT_POLL_INTERVAL_SECONDS)


@pytest.fixture(scope="session")
def board(request: pytest.FixtureRequest) -> dict:
    """Resolve the board under test and flash it unless told not to.

    Skips the whole session's board tests, with a clear message, when no
    board name was given on the command line, the board is not listed in
    boards.yaml, or no serial port matches its configured glob after
    flashing is skipped (the board is assumed to be physically absent in
    that case). The serial port glob is resolved only after flashing
    completes, since mass-storage flashing re-enumerates the ST-Link and any
    path resolved beforehand can go stale; if flashing succeeded but no
    matching port ever reappears, that is treated as a failure rather than a
    skip, since the board is known to be present.
    """
    board_name = request.config.getoption("--board")
    if not board_name:
        pytest.skip("no --board given; skipping tests that require hardware")

    all_boards = _load_boards()
    if board_name not in all_boards:
        pytest.skip(f"board {board_name!r} is not defined in boards.yaml")

    configuration = dict(all_boards[board_name])
    configuration["name"] = board_name
    serial_port_glob = configuration["serial_port_glob"]

    if request.config.getoption("--no-flash"):
        serial_port = _wait_for_serial_port(serial_port_glob)
        if serial_port is None:
            pytest.skip(f"no serial port matches {serial_port_glob!r}; is the board plugged in?")
    else:
        firmware_path = REPOSITORY_ROOT / configuration["firmware"]
        try:
            MassStorageFlasher().flash(str(firmware_path), configuration["volume_glob"])
        except FlashError as flash_error:
            pytest.skip(f"could not flash board {board_name!r}: {flash_error}")

        serial_port = _wait_for_serial_port(serial_port_glob)
        if serial_port is None:
            pytest.fail(
                f"board {board_name!r} was flashed but no serial port matching "
                f"{serial_port_glob!r} appeared within "
                f"{SERIAL_PORT_WAIT_TIMEOUT_SECONDS} seconds"
            )

    configuration["serial_port"] = serial_port
    return configuration


@pytest.fixture
def shell(board: dict):
    """Open a `FrameClient` to the resolved board, synchronized and ready.

    The serial port node can exist before the ST-Link is actually ready to
    accept a connection, and the board may also have queued garbage octets
    left over from the flashing reboot or a previous test, so both opening
    the connection and the first synchronizing ping are retried together a
    few times before the connection is handed to the test. The connection is
    always closed on teardown.
    """
    client: FrameClient | None = None
    last_error: Exception | None = None

    for attempt in range(SHELL_CONNECTION_ATTEMPTS):
        try:
            client = FrameClient(board["serial_port"], board["baud"])
            client.ping(b"\x00")
            last_error = None
            break
        except (serial.SerialException, TimeoutError, ShellError) as connection_error:
            last_error = connection_error
            if client is not None:
                client.close()
                client = None
            if attempt < SHELL_CONNECTION_ATTEMPTS - 1:
                time.sleep(SHELL_CONNECTION_RETRY_SECONDS)

    if last_error is not None:
        raise RuntimeError(
            f"could not connect to and synchronize with board {board['name']!r} after "
            f"{SHELL_CONNECTION_ATTEMPTS} attempts: {last_error}"
        )

    yield client
    client.close()
