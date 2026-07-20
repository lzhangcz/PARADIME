"""A mass-storage flasher for boards that enumerate as a USB drive.

The Nucleo boards' on-board debugger presents a virtual USB drive; copying a
``.bin`` file onto it triggers the debugger to program the target, so no
additional flashing tool is required.
"""

import glob
import pathlib
import shutil
import time


class FlashError(Exception):
    """Raised when the mass-storage flasher cannot locate or program a board."""


class MassStorageFlasher:
    """Copies firmware onto a board's mass-storage volume and waits for it to settle."""

    def __init__(self, unmount_timeout_seconds: float = 10.0, settle_seconds: float = 3.0) -> None:
        self._unmount_timeout_seconds = unmount_timeout_seconds
        self._settle_seconds = settle_seconds

    def flash(self, firmware_path: str, volume_glob: str) -> None:
        """Copy the firmware at ``firmware_path`` onto the volume matching ``volume_glob``.

        Raises ``FlashError`` if the firmware file does not exist or if no
        mounted volume matches the glob. After the copy, this method waits
        for the volume to disappear and reappear (the debugger's usual
        program-and-remount cycle); if no disappearance is observed within
        the timeout, it falls back to a fixed settle delay instead.
        """
        firmware = pathlib.Path(firmware_path)
        if not firmware.is_file():
            raise FlashError(f"the firmware file {firmware} does not exist")

        matches = glob.glob(volume_glob)
        if not matches:
            raise FlashError(
                f"no mounted volume matches {volume_glob!r}; is the board plugged in and "
                "enumerated as a mass-storage device?"
            )
        volume = pathlib.Path(matches[0])

        shutil.copy(firmware, volume / firmware.name)
        self._wait_for_settle(volume_glob)

    def _wait_for_settle(self, volume_glob: str) -> None:
        """Wait for the volume to unmount and remount, or for a settle delay."""
        unmount_deadline = time.monotonic() + self._unmount_timeout_seconds
        observed_unmount = False
        while time.monotonic() < unmount_deadline:
            if not glob.glob(volume_glob):
                observed_unmount = True
                break
            time.sleep(0.2)

        if observed_unmount:
            remount_deadline = time.monotonic() + self._unmount_timeout_seconds
            while time.monotonic() < remount_deadline:
                if glob.glob(volume_glob):
                    return
                time.sleep(0.2)
            # The volume never came back; fall through to the settle delay
            # rather than raising, since some setups are simply slow.

        time.sleep(self._settle_seconds)
