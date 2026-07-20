Import("env")

import subprocess
import sys
from pathlib import Path

project = Path(env.subst("$PROJECT_DIR"))
build = Path(env.subst("$BUILD_DIR"))
program = env.subst("$PROGNAME")
sdk = Path(env.get("NRF5_SDK_PATH"))
app_hex = build / f"{program}.hex"
merged_hex = build / f"{program}_merged.hex"
softdevice = sdk / "components/softdevice/s130/hex/s130_nrf51_2.0.1_softdevice.hex"

def merge(target, source, env):
    subprocess.check_call([sys.executable, str(project / "tools/check_hex_layout.py"),
                           str(app_hex)])
    subprocess.check_call([sys.executable, str(project / "tools/merge_hex.py"),
                           str(softdevice), str(app_hex), str(merged_hex)])
    print(f"Merged HEX: {merged_hex}")

env.AddPostAction(str(app_hex), merge)

flash_cmd = [sys.executable, str(project / "tools/flash_stlink.py"),
             "--hex", str(merged_hex)]
env.AddCustomTarget(
    name="upload_merged",
    dependencies=[str(app_hex)],
    actions=[" ".join(f'\"{item}\"' if " " in item else item for item in flash_cmd)],
    title="Upload merged S130 + application",
    description="Mass erase and program the merged HEX through ST-Link V2"
)
