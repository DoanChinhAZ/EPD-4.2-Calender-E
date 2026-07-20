#!/usr/bin/env python3
"""Merge Intel HEX files without third-party Python packages.
Conflicting overlapping bytes are rejected. Identical overlaps are accepted.
"""
import argparse
from pathlib import Path


def checksum(record):
    return ((-sum(record)) & 0xFF)


def parse_hex(path):
    memory = {}
    base = 0
    with Path(path).open("r", encoding="ascii") as stream:
        for line_number, raw in enumerate(stream, 1):
            line = raw.strip()
            if not line:
                continue
            if not line.startswith(":"):
                raise ValueError(f"{path}:{line_number}: invalid Intel HEX line")
            data = bytes.fromhex(line[1:])
            if len(data) < 5 or checksum(data[:-1]) != data[-1]:
                raise ValueError(f"{path}:{line_number}: checksum error")
            count = data[0]
            address = (data[1] << 8) | data[2]
            record_type = data[3]
            payload = data[4:4 + count]
            if len(payload) != count:
                raise ValueError(f"{path}:{line_number}: truncated record")
            if record_type == 0x00:
                for offset, value in enumerate(payload):
                    memory[base + address + offset] = value
            elif record_type == 0x01:
                break
            elif record_type == 0x02:
                base = int.from_bytes(payload, "big") << 4
            elif record_type == 0x04:
                base = int.from_bytes(payload, "big") << 16
            elif record_type in (0x03, 0x05):
                pass
            else:
                raise ValueError(f"{path}:{line_number}: unsupported record type {record_type}")
    return memory


def make_record(address, record_type, payload=b""):
    body = bytearray([len(payload), (address >> 8) & 0xFF, address & 0xFF, record_type])
    body.extend(payload)
    body.append(checksum(body))
    return ":" + body.hex().upper()


def write_hex(path, memory):
    addresses = sorted(memory)
    lines = []
    current_upper = None
    index = 0
    while index < len(addresses):
        start = addresses[index]
        upper = start >> 16
        if upper != current_upper:
            lines.append(make_record(0, 0x04, upper.to_bytes(2, "big")))
            current_upper = upper
        low = start & 0xFFFF
        payload = bytearray([memory[start]])
        index += 1
        while index < len(addresses) and len(payload) < 16:
            expected = start + len(payload)
            if addresses[index] != expected or (addresses[index] >> 16) != upper:
                break
            payload.append(memory[addresses[index]])
            index += 1
        lines.append(make_record(low, 0x00, payload))
    lines.append(make_record(0, 0x01))
    Path(path).write_text("\n".join(lines) + "\n", encoding="ascii")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("inputs", nargs="+")
    parser.add_argument("output")
    args = parser.parse_args()
    merged = {}
    for filename in args.inputs:
        for address, value in parse_hex(filename).items():
            if address in merged and merged[address] != value:
                raise SystemExit(f"HEX overlap conflict at 0x{address:08X} from {filename}")
            merged[address] = value
    write_hex(args.output, merged)
    used = len(merged)
    low = min(merged) if merged else 0
    high = max(merged) if merged else 0
    print(f"Merged {len(args.inputs)} files: {used} bytes, 0x{low:08X}..0x{high:08X}")

if __name__ == "__main__":
    main()
