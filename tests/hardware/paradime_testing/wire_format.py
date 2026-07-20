"""A byte-exact Python mirror of the PARADIME wire format.

The framed transport is COBS(payload || crc16) || 0x00: the CRC-16/CCITT-FALSE
of the payload is appended big-endian (high octet first) before COBS
encoding, and a single zero octet delimits frames on the wire. This module
reproduces the C implementation in ``core/src/communication/cobs.c``,
``core/src/communication/frame.c``, and ``core/src/utility/crc.c`` octet for
octet, so that the same published test vectors pin both sides at once.
"""

CRC16_CCITT_POLYNOMIAL = 0x1021
CRC16_CCITT_INITIAL_VALUE = 0xFFFF


def cobs_encode(data: bytes) -> bytes:
    """Encode ``data`` with Consistent Overhead Byte Stuffing.

    The output never contains a zero octet. A block holds at most 254 data
    octets; a full block at the very end of the input is written without an
    additional trailing empty block, matching the canonical C encoder.
    """
    output = bytearray()
    output.append(0)  # placeholder for the first block's code octet
    code_index = 0
    code = 1

    last_index = len(data) - 1
    for index, value in enumerate(data):
        if value == 0:
            output[code_index] = code
            code_index = len(output)
            output.append(0)  # placeholder for the next block's code octet
            code = 1
        else:
            output.append(value)
            code += 1
            # A block holds at most 254 data octets. Open a new block only
            # when more input follows, so a full block at the end of the
            # input encodes canonically without a trailing empty block.
            if code == 0xFF and index < last_index:
                output[code_index] = code
                code_index = len(output)
                output.append(0)
                code = 1

    output[code_index] = code
    return bytes(output)


def cobs_decode(data: bytes) -> bytes:
    """Decode Consistent Overhead Byte Stuffing framed data.

    Raises ``ValueError`` when the encoding is malformed: a zero code octet,
    a zero octet where only data octets are expected, or a code octet whose
    block runs past the end of the buffer.
    """
    output = bytearray()
    read_index = 0
    length = len(data)

    while read_index < length:
        code = data[read_index]
        if code == 0:
            raise ValueError("a zero code octet is not valid inside COBS-encoded data")
        read_index += 1
        if (code - 1) > (length - read_index):
            raise ValueError("a COBS code octet describes a block that runs past the end of the buffer")

        for _ in range(1, code):
            value = data[read_index]
            read_index += 1
            if value == 0:
                raise ValueError("a zero octet is not valid inside a COBS data block")
            output.append(value)

        if code != 0xFF and read_index < length:
            output.append(0)

    return bytes(output)


def crc16_ccitt(data: bytes) -> int:
    """Compute the CRC-16/CCITT-FALSE checksum of ``data``.

    Polynomial 0x1021, initial value 0xFFFF, no input or output reflection,
    no final exclusive-or. The check value for the ASCII string
    "123456789" is 0x29B1.
    """
    crc = CRC16_CCITT_INITIAL_VALUE
    for byte in data:
        crc ^= (byte << 8) & 0xFFFF
        for _ in range(8):
            if crc & 0x8000:
                crc = ((crc << 1) ^ CRC16_CCITT_POLYNOMIAL) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF
    return crc


def frame_encode(payload: bytes) -> bytes:
    """Encode one complete frame: COBS(payload || big-endian crc16) || 0x00."""
    checksum = crc16_ccitt(payload)
    body = payload + bytes([(checksum >> 8) & 0xFF, checksum & 0xFF])
    return cobs_encode(body) + b"\x00"


def frame_decode_stream(buffer: bytes) -> tuple[list[bytes], bytes, int]:
    """Decode as many complete frames as ``buffer`` contains.

    Returns a tuple of the completed payloads with valid checksums (in the
    order they appeared), the unconsumed remainder after the last delimiter
    (a frame still in progress, or an empty byte string), and a count of
    frames that were dropped because they were malformed or failed their
    checksum. Consecutive delimiters with nothing between them are treated
    as idle framing, not an error, matching the streaming C decoder.
    """
    payloads: list[bytes] = []
    error_count = 0

    segments = buffer.split(b"\x00")
    remainder = segments.pop()

    for segment in segments:
        if len(segment) == 0:
            continue  # an idle delimiter between frames; not an error

        try:
            decoded = cobs_decode(segment)
        except ValueError:
            error_count += 1
            continue

        if len(decoded) < 2:
            error_count += 1
            continue

        payload, checksum_octets = decoded[:-2], decoded[-2:]
        received_checksum = (checksum_octets[0] << 8) | checksum_octets[1]
        if crc16_ccitt(payload) != received_checksum:
            error_count += 1
            continue

        payloads.append(payload)

    return payloads, remainder, error_count
