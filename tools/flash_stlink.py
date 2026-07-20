#!/usr/bin/env python3
import argparse
import os
from pathlib import Path
import subprocess
import sys


def locate_openocd():
    core = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio"))
    package = core / "packages" / "tool-openocd"
    candidates = [package / "bin/openocd.exe", package / "bin/openocd"]
    for candidate in candidates:
        if candidate.is_file():
            return candidate, package / "openocd/scripts"
    raise FileNotFoundError("PlatformIO OpenOCD not found. Install PlatformIO Nordic nRF51 platform first.")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--hex", required=True)
    args = parser.parse_args()
    hex_path = Path(args.hex).resolve()
    if not hex_path.is_file():
        print("Merged HEX not found:", hex_path)
        return 2
    openocd, scripts = locate_openocd()
    tcl_path = str(hex_path).replace("\\", "/")
    command = [str(openocd), "-s", str(scripts),
               "-f", "interface/stlink.cfg",
               "-c", "transport select hla_swd",
               "-c", "adapter speed 1000",
               "-f", "target/nrf51.cfg",
               "-c", f"init; reset halt; nrf51 mass_erase; program {{{tcl_path}}} verify reset exit"]
    print("WARNING: mass erase removes all application settings and future OTA staging data.")
    return subprocess.call(command)

if __name__ == "__main__":
    sys.exit(main())
