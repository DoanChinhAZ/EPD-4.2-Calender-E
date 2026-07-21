#!/usr/bin/env python3
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
build = root / "tests" / "build"
build.mkdir(exist_ok=True)
exe = build / ("test_core.exe" if sys.platform == "win32" else "test_core")
cmd = ["gcc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-DAPP_HOST_TEST=1",
       "-I", str(root / "firmware/include"),
       str(root / "firmware/src/crc32.c"),
       str(root / "firmware/src/timekeeper.c"),
       str(root / "firmware/src/lunar_calendar.c"),
       str(root / "tests/test_core.c"), "-lm", "-o", str(exe)]
subprocess.check_call(cmd)
subprocess.check_call([str(exe)])

epd_exe = build / ("test_epd.exe" if sys.platform == "win32" else "test_epd")
epd_cmd = ["gcc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-DAPP_HOST_TEST=1",
           "-I", str(root / "firmware/include"),
           str(root / "firmware/src/crc32.c"),
           str(root / "firmware/src/epd42.c"),
           str(root / "firmware/src/image_stream.c"),
           str(root / "tests/board_fake.c"),
           str(root / "tests/test_epd.c"), "-o", str(epd_exe)]
subprocess.check_call(epd_cmd)
subprocess.check_call([str(epd_exe)])

renderer_exe = build / ("test_renderer.exe" if sys.platform == "win32" else "test_renderer")
renderer_cmd = ["gcc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-DAPP_HOST_TEST=1",
                "-I", str(root / "firmware/include"),
                str(root / "firmware/src/epd42.c"),
                str(root / "firmware/src/renderer.c"),
                str(root / "firmware/src/lunar_calendar.c"),
                str(root / "firmware/src/timekeeper.c"),
                str(root / "tests/board_fake.c"),
                str(root / "tests/test_renderer.c"), "-lm", "-o", str(renderer_exe)]
subprocess.check_call(renderer_cmd)
subprocess.check_call([str(renderer_exe)])
subprocess.check_call([sys.executable, str(root / "tests/test_assets.py")])
print("test suite OK")
