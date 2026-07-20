Import("env")
from SCons.Script import Exit

import os
import shutil
import sys
from pathlib import Path

project = Path(env.subst("$PROJECT_DIR"))
sdk_text = os.environ.get("NRF5_SDK_PATH", "").strip().strip('"')
if not sdk_text:
    print("\nERROR: NRF5_SDK_PATH is not set.")
    print("PowerShell example:")
    print("  $env:NRF5_SDK_PATH='C:\\Nordic\\nRF5_SDK_12.3.0_d7731ad'")
    print("  pio run\n")
    Exit(1)

sdk = Path(sdk_text).expanduser().resolve()
required_sources = [
    "components/toolchain/system_nrf51.c",
    "components/toolchain/gcc/gcc_startup_nrf51.S",
    "components/softdevice/common/softdevice_handler/softdevice_handler.c",
    "components/libraries/util/app_error.c",
    "components/libraries/util/app_error_weak.c",
    "components/libraries/util/app_util_platform.c",
    "components/libraries/util/nrf_assert.c",
    "components/libraries/util/sdk_errors.c",
]
required_files = required_sources + [
    "components/toolchain/gcc/nrf5x_common.ld",
    "components/softdevice/s130/hex/s130_nrf51_2.0.1_softdevice.hex",
]
missing = [name for name in required_files if not (sdk / name).is_file()]
if missing:
    print("\nERROR: NRF5_SDK_PATH does not point to nRF5 SDK 12.3.0.")
    for name in missing:
        print("  missing:", name)
    Exit(1)

include_paths = [
    "components/device",
    "components/toolchain",
    "components/toolchain/cmsis/include",
    "components/toolchain/gcc",
    "components/libraries/util",
    "components/libraries/scheduler",
    "components/libraries/log",
    "components/libraries/log/src",
    "components/ble/common",
    "components/softdevice/s130/headers",
    "components/softdevice/s130/headers/nrf51",
    "components/softdevice/common/softdevice_handler",
]
env.Append(CPPPATH=[str(sdk / path) for path in include_paths])
env.Append(LIBPATH=[str(sdk / "components/toolchain/gcc")])

copy_dir = project / ".pio" / "sdk12_sources"
copy_dir.mkdir(parents=True, exist_ok=True)
for source in required_sources:
    src = sdk / source
    dst = copy_dir / src.name
    if (not dst.exists()) or (src.stat().st_mtime_ns != dst.stat().st_mtime_ns) or (src.stat().st_size != dst.stat().st_size):
        shutil.copy2(src, dst)

env.BuildSources(env.subst("$BUILD_DIR/sdk12"), str(copy_dir))
env.Replace(NRF5_SDK_PATH=str(sdk))

# Make the normal PlatformIO upload target program the merged S130 + app image.
merged = env.subst("$BUILD_DIR/${PROGNAME}_merged.hex")
env.Replace(UPLOADCMD=f'"{sys.executable}" "{project / "tools/flash_stlink.py"}" --hex "{merged}"')
