#pragma once
#include <stdint.h>

#define APP_FW_VERSION_MAJOR 2u
#define APP_FW_VERSION_MINOR 4u
#define APP_FW_VERSION_PATCH 0u
#define APP_PROTOCOL_VERSION 4u
#define APP_DEVICE_NAME "EPD42-CALENDAR"

/* One source tree, explicit build profiles. nRF51822 is implemented first;
 * the future nRF51802 build will reuse the same protocol and drivers with a
 * 16 KiB linker script and smaller queue sizes. */
#define APP_TARGET_UNIVERSAL 0u
#define APP_TARGET_NRF51802  1u
#define APP_TARGET_NRF51822  2u
#ifndef APP_TARGET_PROFILE
#define APP_TARGET_PROFILE APP_TARGET_NRF51822
#endif

#if APP_TARGET_PROFILE == APP_TARGET_NRF51822
#define APP_TARGET_RAM_KB        32u
#define APP_RX_QUEUE_DEPTH       24u
#define APP_NOTIFY_QUEUE_DEPTH   12u
#define APP_TRANSFER_WINDOW_CHUNKS 16u
#elif APP_TARGET_PROFILE == APP_TARGET_NRF51802
#define APP_TARGET_RAM_KB        16u
#define APP_RX_QUEUE_DEPTH       10u
#define APP_NOTIFY_QUEUE_DEPTH    6u
#define APP_TRANSFER_WINDOW_CHUNKS 8u
#else
#define APP_TARGET_RAM_KB        16u
#define APP_RX_QUEUE_DEPTH       10u
#define APP_NOTIFY_QUEUE_DEPTH    6u
#define APP_TRANSFER_WINDOW_CHUNKS 8u
#endif

#define APP_TARGET_FLASH_KB     256u
#define APP_TARGET_CAP_DIRECT_STREAM 0x01u
#define APP_TARGET_CAP_PARTIAL_CLOCK 0x02u
#define APP_TARGET_CAP_SYSTEM_OFF    0x04u
#define APP_TARGET_CAP_OTA_READY     0x08u /* Set only after bootloader lands. */
#define APP_TARGET_CAP_PACKBITS      0x10u
#define APP_TARGET_CAPABILITIES \
    (APP_TARGET_CAP_DIRECT_STREAM | APP_TARGET_CAP_PARTIAL_CLOCK | \
     APP_TARGET_CAP_SYSTEM_OFF | APP_TARGET_CAP_PACKBITS)

#define APP_IMAGE_WIDTH        400u
#define APP_IMAGE_HEIGHT       300u
#define APP_ROW_BYTES           50u
#define APP_PLANE_BYTES      15000u
#define APP_IMAGE_BYTES      30000u

/* ATT payload is 20 bytes. Three bytes are sequence/length, leaving 17 bytes
 * of image payload per Write Without Response packet. */
#define APP_TRANSFER_CHUNK      17u
#define APP_STREAM_ACK_BYTES \
    (APP_TRANSFER_CHUNK * APP_TRANSFER_WINDOW_CHUNKS)

#define APP_BUSY_TIMEOUT_MS 60000u
#define APP_EPD_BUSY_ACTIVE_HIGH 0u
#define APP_EPD_AUTO_REFRESH_AT_BOOT 0u
#define APP_CLOCK_PARTIAL_REFRESH 1u
#define APP_CLOCK_PARTIAL_FULL_AFTER 12u
#define APP_STARTUP_ANIMATION_STEP_MS 100u
#define APP_STARTUP_ANIMATION_STEPS 9u
#define APP_ADVERTISING_TIMEOUT_SECONDS 60u
#define APP_WAKEUP_ACTIVE_HIGH 1u
