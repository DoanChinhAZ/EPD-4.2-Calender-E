#!/usr/bin/env python3
import argparse
from pathlib import Path
import sys

REQUIRED = [
    "components/toolchain/system_nrf51.c",
    "components/toolchain/gcc/gcc_startup_nrf51.S",
    "components/toolchain/gcc/nrf5x_common.ld",
    "components/softdevice/common/softdevice_handler/softdevice_handler.c",
    "components/softdevice/s130/headers/ble.h",
    "components/softdevice/s130/hex/s130_nrf51_2.0.1_softdevice.hex",
]

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--sdk", required=True)
    args = parser.parse_args()
    sdk = Path(args.sdk.strip('"')).expanduser()
    missing = [item for item in REQUIRED if not (sdk / item).is_file()]
    if missing:
        print("SDK preflight failed:")
        for item in missing:
            print(" -", item)
        return 1
    print("SDK preflight OK:", sdk)
    return 0

if __name__ == "__main__":
    sys.exit(main())
