"""Pytest configuration for the PARADIME hardware-in-the-loop test rig.

Host-only tests such as ``test_wire_format.py`` never touch these fixtures
and run with no command-line options and no board attached. Board tests
request the ``board`` or ``shell`` fixture, which skip the whole board test
session cleanly when no board name is given or no matching serial port is
found, so the suite is safe to run with real hardware absent.
"""

import glob
import pathlib

import pytest
import yaml

from paradime_testing.client import FrameClient, ShellError
from paradime_testing.flasher import FlashError, MassStorageFlasher

BOARDS_FILE_PATH = pathlib.Path(__file__).parent / "boards.yaml"
REPOSITORY_ROOT = pathlib.Path(__file__).resolve().parent.parent.parent

SYNCHRONIZING_PING_ATTEMPTS = 3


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


@pytest.fixture(scope="session")
def board(request: pytest.FixtureRequest) -> dict:
    """Resolve the board under test and flash it unless told not to.

    Skips the whole session's board tests, with a clear message, when no
    board name was given on the command line, the board is not listed in
    boards.yaml, or no serial port matches its configured glob (the board is
    assumed to be physically absent in that case).
    """
    board_name = request.config.getoption("--board")
    if not board_name:
        pytest.skip("no --board given; skipping tests that require hardware")

    all_boards = _load_boards()
    if board_name not in all_boards:
        pytest.skip(f"board {board_name!r} is not defined in boards.yaml")

    configuration = dict(all_boards[board_name])
    serial_port_glob = configuration["serial_port_glob"]
    matching_ports = sorted(glob.glob(serial_port_glob))
    if not matching_ports:
        pytest.skip(f"no serial port matches {serial_port_glob!r}; is the board plugged in?")

    configuration["name"] = board_name
    configuration["serial_port"] = matching_ports[0]

    if not request.config.getoption("--no-flash"):
        firmware_path = REPOSITORY_ROOT / configuration["firmware"]
        try:
            MassStorageFlasher().flash(str(firmware_path), configuration["volume_glob"])
        except FlashError as flash_error:
            pytest.skip(f"could not flash board {board_name!r}: {flash_error}")

    return configuration


@pytest.fixture
def shell(board: dict):
    """Open a `FrameClient` to the resolved board, synchronized and ready.

    The board may have queued garbage octets left over from the flashing
    reboot or a previous test, so the first ping is retried a couple of
    times before the connection is handed to the test. The connection is
    always closed on teardown.
    """
    client = FrameClient(board["serial_port"], board["baud"])

    last_error: Exception | None = None
    for _ in range(SYNCHRONIZING_PING_ATTEMPTS):
        try:
            client.ping(b"\x00")
            last_error = None
            break
        except (TimeoutError, ShellError) as ping_error:
            last_error = ping_error

    if last_error is not None:
        client.close()
        raise RuntimeError(
            f"could not synchronize with board {board['name']!r} after "
            f"{SYNCHRONIZING_PING_ATTEMPTS} pings: {last_error}"
        )

    yield client
    client.close()
