from pathlib import Path
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
html = (root / 'web/index.html').read_text(encoding='utf-8')
protocol = (root / 'firmware/include/protocol.h').read_text(encoding='utf-8')
epd = (root / 'firmware/src/epd42.c').read_text(encoding='utf-8')
board = (root / 'firmware/src/board_nrf51.c').read_text(encoding='utf-8')
config = (root / 'firmware/include/app_config.h').read_text(encoding='utf-8')
main = (root / 'firmware/src/main.c').read_text(encoding='utf-8')
stream = (root / 'firmware/src/image_stream.c').read_text(encoding='utf-8')
renderer = (root / 'firmware/src/renderer.c').read_text(encoding='utf-8')

assert '7f510000-1b15-4fdb-8c6f-2f09b1d00001' in html
pairs = {
    'PING': 'PING', 'TIME': 'SET_TIME', 'CLOCK': 'SHOW_CLOCK',
    'CALENDAR': 'SHOW_CALENDAR', 'IMAGE': 'SHOW_IMAGE',
    'CONFIG': 'SET_CONFIG', 'DEVICE': 'DEVICE_INFO',
    'SYSTEM_OFF': 'SYSTEM_OFF', 'DFU': 'ENTER_DFU',
    'STANDBY': 'SHOW_STANDBY', 'LANGUAGE': 'SET_LANGUAGE',
    'BEGIN': 'IMAGE_BEGIN', 'END': 'IMAGE_END', 'ABORT': 'IMAGE_ABORT'
}
for name, c_name in pairs.items():
    js_match = re.search(rf'\b{name}:(0x)?([0-9A-Fa-f]+)', html)
    assert js_match, name
    js_value = int(js_match.group(2), 16 if js_match.group(1) else 10)
    c_match = re.search(rf'PROTO_CMD_{c_name}\s+0x([0-9A-Fa-f]+)u', protocol)
    assert c_match, name
    assert js_value == int(c_match.group(1), 16), (name, js_value, c_match.group(1))

firmware_text = ''.join(
    p.read_text(errors='ignore') for p in (root / 'firmware').rglob('*') if p.is_file()
)
assert 'image_store' not in firmware_text
assert 'flash_hal' not in firmware_text
assert 'APP_IMAGE_SLOT_A' not in firmware_text
assert 'epd42_stream_write' in epd
assert 'CMD_DTM1_BLACK         0x10u' in epd
assert 'CMD_DTM2_RED           0x13u' in epd
assert 'CMD_PARTIAL_WINDOW     0x90u' in epd
assert 'epd42_begin_window' in epd
assert '#define APP_EPD_BUSY_ACTIVE_HIGH 0u' in config
assert '#define APP_TRANSFER_CHUNK      17u' in config
assert '#define APP_PROTOCOL_VERSION 5u' in config
assert '#define APP_FW_VERSION_MINOR 2u' not in config
assert '#define APP_FW_VERSION_MINOR 5u' in config
assert '#define APP_DEVICE_NAME "EPD-4.2-Calender E"' in config
assert '#define APP_CLOCK_UPDATE_MINUTES 1u' in config
assert '#define APP_CLOCK_FULL_CLEAN_MINUTES 10u' in config
assert 'APP_TARGET_CAP_BILINGUAL' in config
assert 'APP_TARGET_CAP_STANDBY' in config
assert 'PIN_LED_OTA' in (root / 'firmware/include/board.h').read_text()
assert 'board_led_pulse' in board
assert 'sd_power_system_off()' in board
assert 'APP_ACTION_SHOW_STANDBY' in main
assert 'APP_ACTION_CLOCK_MINUTE_UNIT' in main
assert 'should_full_clean_clock' in main
assert 'crc32_update' in stream
assert 'IMAGE_STREAM_ENCODING_PACKBITS' in stream
assert 'decode_packbits' in stream
assert 'renderer_show_standby' in renderer
assert 'lunar_calendar_from_solar' in renderer
assert '296u, 56u' in renderer
assert 'OPEN SOURCE REFERENCE' in renderer
assert 'NO CODE EDIT REQUIRED' in renderer
assert 'writeValueWithoutResponse' in html
assert 'function packBits' in html
assert 'PackBits' in html
assert 'palette-distance' in html
assert 'const PROTOCOL_VERSION=5' in html
assert 'const W=400,H=300,ROW=50,PLANE=15000,TOTAL=30000,CHUNK=17' in html
assert "id=\"quickStart\"" in html
assert "id=\"deviceLanguage\"" in html
assert 'Ready to use' in html
assert 'verified bootloader' in html
ble = (root / 'firmware/src/ble_service_s130.c').read_text(encoding='utf-8')
assert 'parameters.min_conn_interval = 6u' in ble
assert 'APP_NOTIFY_QUEUE_DEPTH' in ble
assert 'image_stream_abort' in ble

js = html.split('<script>', 1)[1].split('</script>', 1)[0]
js_path = root / 'tests/build/web.js'
js_path.parent.mkdir(exist_ok=True)
js_path.write_text(js, encoding='utf-8')
node = 'node.exe' if sys.platform == 'win32' else 'node'
try:
    subprocess.check_call([node, '--check', str(js_path)])
except FileNotFoundError:
    print('node not installed: skipped JavaScript syntax check')

print('asset/protocol/controller checks passed')
