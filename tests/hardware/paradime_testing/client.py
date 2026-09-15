"""A pyserial-based client for the PARADIME test-shell framed command protocol.

Request payloads are ``[command_octet, arguments...]``; response payloads are
``[command_octet, status_octet, data...]``, where a status of zero means the
command succeeded. See ``tests/hardware/firmware/test_shell/main.c`` for the
firmware side of this protocol.
"""

import time

import serial

from paradime_testing import wire_format

COMMAND_PING = 0x01
COMMAND_VERSION = 0x02
COMMAND_GPIO_SET = 0x03
COMMAND_GPIO_GET = 0x04
COMMAND_ECHO = 0x05
COMMAND_TIMER_WAIT = 0x06
COMMAND_CRC32_COMPUTE = 0x07

STATUS_OK = 0x00
STATUS_UNKNOWN_COMMAND = 0x01
STATUS_BAD_ARGUMENTS = 0x02


class ShellError(Exception):
    """Raised when the test-shell firmware reports a nonzero status octet, or
    when a response does not answer the command that was sent."""


class FrameClient:
    """A synchronous client for one test-shell serial connection.

    Every public method other than ``request`` sends one typed command and
    parses its typed response, raising ``ShellError`` when the shell reports
    a failure and ``TimeoutError`` when no response frame arrives in time.
    """

    def __init__(self, port: str, baud: int, timeout_seconds: float = 2.0) -> None:
        self._timeout_seconds = timeout_seconds
        self._receive_buffer = b""
        self.checksum_error_count = 0
        self._serial_connection = serial.Serial(port=port, baudrate=baud, timeout=0.05)

    def close(self) -> None:
        """Close the underlying serial connection."""
        self._serial_connection.close()

    def __enter__(self) -> "FrameClient":
        return self

    def __exit__(self, exception_type, exception_value, traceback) -> None:
        self.close()

    def request(self, payload: bytes) -> bytes:
        """Send one command frame and return the first valid response payload.

        Bytes that accumulate but never complete a valid frame before the
        deadline are kept for the next call; corrupted frames are counted in
        ``checksum_error_count`` and otherwise ignored, matching the
        firmware's own silent-drop behavior.

        The input buffer is flushed before each request, and the protocol is
        strictly one response per command, so at most one complete payload is
        ever decoded here; returning the first is therefore returning the only
        one. If the firmware ever batched several frames into one response,
        this would need to hand back the extra payloads too.
        """
        self._serial_connection.reset_input_buffer()
        self._receive_buffer = b""
        self._serial_connection.write(wire_format.frame_encode(payload))

        deadline = time.monotonic() + self._timeout_seconds
        while time.monotonic() < deadline:
            chunk = self._serial_connection.read(256)
            if chunk:
                self._receive_buffer += chunk
                payloads, remainder, error_count = wire_format.frame_decode_stream(
                    self._receive_buffer
                )
                self.checksum_error_count += error_count
                self._receive_buffer = remainder
                if payloads:
                    return payloads[0]

        raise TimeoutError(
            f"no response frame arrived within {self._timeout_seconds} seconds"
        )

    def _check_response(self, response: bytes, expected_command: int) -> bytes:
        """Validate a response's command octet and status, returning its data."""
        if len(response) < 2:
            raise ShellError(
                f"the response to command {expected_command:#04x} is too short to contain "
                "a command octet and a status octet"
            )
        received_command = response[0]
        status = response[1]
        if received_command != expected_command:
            raise ShellError(
                f"expected a response to command {expected_command:#04x} but received "
                f"{received_command:#04x}"
            )
        if status != STATUS_OK:
            raise ShellError(
                f"the test shell reported status {status} for command {expected_command:#04x}"
            )
        return response[2:]

    def ping(self, data: bytes = b"") -> bytes:
        """Send a ping command and return the echoed arguments."""
        response = self.request(bytes([COMMAND_PING]) + data)
        return self._check_response(response, COMMAND_PING)

    def version(self) -> tuple[int, int, int]:
        """Return the firmware's version as a (major, minor, patch) tuple."""
        response = self.request(bytes([COMMAND_VERSION]))
        data = self._check_response(response, COMMAND_VERSION)
        return (data[0], data[1], data[2])

    def gpio_set(self, level: bool) -> None:
        """Drive the shell's status LED to the given logical level."""
        response = self.request(bytes([COMMAND_GPIO_SET, 1 if level else 0]))
        self._check_response(response, COMMAND_GPIO_SET)

    def gpio_get(self) -> bool:
        """Return the shell's status LED output latch state."""
        response = self.request(bytes([COMMAND_GPIO_GET]))
        data = self._check_response(response, COMMAND_GPIO_GET)
        return data[0] != 0

    def echo(self, data: bytes) -> bytes:
        """Send an echo command and return the arguments verbatim."""
        response = self.request(bytes([COMMAND_ECHO]) + data)
        return self._check_response(response, COMMAND_ECHO)

    def timer_wait(self, milliseconds: int) -> int:
        """Ask the shell to busy-wait for the given number of milliseconds.

        Returns the shell's own measured elapsed ticks for the wait.
        """
        arguments = bytes([(milliseconds >> 8) & 0xFF, milliseconds & 0xFF])
        response = self.request(bytes([COMMAND_TIMER_WAIT]) + arguments)
        data = self._check_response(response, COMMAND_TIMER_WAIT)
        return int.from_bytes(data, byteorder="big")

    def crc32_compute(self, data: bytes) -> int:
        """Ask the shell to compute the CRC-32 of the given octets."""
        response = self.request(bytes([COMMAND_CRC32_COMPUTE]) + data)
        result = self._check_response(response, COMMAND_CRC32_COMPUTE)
        return int.from_bytes(result, byteorder="big")
