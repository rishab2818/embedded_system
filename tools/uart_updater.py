#!/usr/bin/env python3
"""Send a word-aligned application binary to the STM32 UART bootloader."""

from __future__ import annotations

import argparse
import struct
import time

import serial  # type: ignore[import-untyped]

SYNC = b"\xA5\x5A"
VERSION = 1
CMD_BEGIN = 0x40
CMD_DATA = 0x41
CMD_FINALIZE = 0x42
MAX_DATA = 60


def stm32_crc(data: bytes) -> int:
    crc = 0xFFFFFFFF
    padded = data + b"\0" * ((-len(data)) & 3)
    for start in range(0, len(padded), 4):
        word = int.from_bytes(padded[start : start + 4], "big")
        crc ^= word
        for _ in range(32):
            crc = ((crc << 1) ^ 0x04C11DB7) & 0xFFFFFFFF if crc & 0x80000000 else (crc << 1) & 0xFFFFFFFF
    return crc


def frame(command: int, payload: bytes = b"") -> bytes:
    body = struct.pack("<BBH", VERSION, command, len(payload)) + payload
    return SYNC + body + struct.pack("<I", stm32_crc(body))


def read_exact(port: serial.Serial, length: int, deadline: float) -> bytes:
    result = bytearray()
    while len(result) < length and time.monotonic() < deadline:
        result.extend(port.read(length - len(result)))
    return bytes(result)


def read_response(port: serial.Serial, command: int) -> bytes:
    deadline = time.monotonic() + 3.0
    sync = bytearray()
    while time.monotonic() < deadline:
        byte = port.read(1)
        if not byte:
            continue
        sync = (sync + byte)[-2:]
        if bytes(sync) == SYNC:
            header = read_exact(port, 4, deadline)
            if len(header) != 4:
                break
            version, response_command, length = struct.unpack("<BBH", header)
            if length > 64:
                sync.clear()
                continue
            tail = read_exact(port, length + 4, deadline)
            if len(tail) != length + 4:
                break
            payload, received_crc = tail[:-4], struct.unpack("<I", tail[-4:])[0]
            if version != VERSION or response_command != (command | 0x80):
                continue
            if received_crc != stm32_crc(header + payload):
                raise RuntimeError("response CRC mismatch")
            if not payload or payload[0] != 0:
                status = payload[0] if payload else -1
                raise RuntimeError(f"bootloader rejected command 0x{command:02X}: status {status}")
            return payload[1:]
    raise TimeoutError(f"no response to command 0x{command:02X}")


def transact(port: serial.Serial, command: int, payload: bytes = b"") -> bytes:
    port.write(frame(command, payload))
    port.flush()
    return read_response(port, command)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("port", help="serial port, for example COM7")
    parser.add_argument("image", help="application.bin linked at 0x08020000")
    parser.add_argument("version", type=int, help="monotonically increasing version")
    parser.add_argument("--baud", type=int, default=115200)
    args = parser.parse_args()

    with open(args.image, "rb") as image_file:
        image = image_file.read()
    image += b"\xFF" * ((-len(image)) & 3)
    if not image or len(image) > 128 * 1024:
        raise ValueError("image must be between 1 byte and 128 KiB")
    image_crc = stm32_crc(image)

    with serial.Serial(args.port, args.baud, timeout=0.25) as port:
        transact(port, CMD_BEGIN, struct.pack("<III", args.version, len(image), image_crc))
        for offset in range(0, len(image), MAX_DATA):
            chunk = image[offset : offset + MAX_DATA]
            transact(port, CMD_DATA, struct.pack("<I", offset) + chunk)
            print(f"\r{offset + len(chunk)}/{len(image)} bytes", end="", flush=True)
        transact(port, CMD_FINALIZE)
        print("\nUpdate committed; target is restarting into the trial image.")


if __name__ == "__main__":
    main()
