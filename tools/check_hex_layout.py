#!/usr/bin/env python3
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from merge_hex import parse_hex

APP_START = 0x0001B000
APP_END = 0x00030000


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("hex")
    args = parser.parse_args()
    memory = parse_hex(args.hex)
    if not memory:
        print("Application HEX is empty")
        return 2
    invalid = [address for address in memory if not (APP_START <= address < APP_END)]
    if invalid:
        first = min(invalid)
        print(f"Application HEX escapes reserved app region at 0x{first:08X}")
        print(f"Allowed: 0x{APP_START:08X}..0x{APP_END - 1:08X}")
        return 2
    low = min(memory)
    high = max(memory)
    if low != APP_START:
        print(f"Application vector table starts at 0x{low:08X}, expected 0x{APP_START:08X}")
        return 2
    span = high - APP_START + 1
    free = APP_END - high - 1
    print(f"Application HEX layout OK: {len(memory)} programmed bytes")
    print(f"Address span: 0x{APP_START:08X}..0x{high:08X}; free before reserved OTA area: {free} bytes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
