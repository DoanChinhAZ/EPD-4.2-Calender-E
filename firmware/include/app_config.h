#pragma once
#include <stdint.h>

#define APP_FW_VERSION_MAJOR 2u
#define APP_FW_VERSION_MINOR 5u
#define APP_FW_VERSION_PATCH 0u
#define APP_PROTOCOL_VERSION 5u
#define APP_DEVICE_NAME "EPD-4.2-Calender E"

/* One source tree, explicit build profiles. nRF51822 is implemented first;
 * future targets can reuse the protocol, renderer and EPD driver. */
#define APP_TARGET_UNIVERSAL 0u
#define APP_TARGET_NRF51802  1u
#define APP_TARGET_NRF51822  2u
#ifndef APP_TARGET_PROFILE
#define APP_TARGET_PROFILE APP_TARGET_NRF51822
#endif

#if APP_TARGET_PROFILE == APP_TARGET_NRF51822
#define APP_TARGET_RAM_KB          32u
#define APP_RX_QUEUE_DEPTH         24u
#define APP_NOTIFY_QUEUE_DEPTH     12u
#define APP_TRANSFER_WINDOW_CHUNKS 16u
#elif APP_TARGET_PROFILE == APP_TARGET_NRF51802
#define APP_TARGET_RAM_KB          16u
#define APP_RX_QUEUE_DEPTH         10u
#define APP_NOTIFY_QUEUE_DEPTH      6u
#define APP_TRANSFER_WINDOW_CHUNKS  8u
#else
#define APP_TARGET_RAM_KB          16u
#define APP_RX_QUEUE_DEPTH         10u
#define APP_NOTIFY_QUEUE_DEPTH      6u
#define APP_TRANSFER_WINDOW_CHUNKS  8u
#endif

#define APP_TARGET_FLASH_KB     256u
#define APP_TARGET_CAP_DIRECT_STREAM 0x01u
#define APP_TARGET_CAP_PARTIAL_CLOCK 0x02u
#define APP_TARGET_CAP_SYSTEM_OFF    0x04u
#define APP_TARGET_CAP_OTA_READY     0x08u /* Enabled only with a verified bootloader. */
#define APP_TARGET_CAP_PACKBITS      0x10u
#define APP_TARGET_CAP_BILINGUAL     0x20u
#define APP_TARGET_CAP_STANDBY       0x40u
#ifndef APP_OTA_ENABLED
#define APP_OTA_ENABLED 0u
#endif
#define APP_TARGET_CAPABILITIES_BASE \
    (APP_TARGET_CAP_DIRECT_STREAM | APP_TARGET_CAP_PARTIAL_CLOCK | \
     APP_TARGET_CAP_SYSTEM_OFF | APP_TARGET_CAP_PACKBITS | \
     APP_TARGET_CAP_BILINGUAL | APP_TARGET_CAP_STANDBY)
#if APP_OTA_ENABLED
#define APP_TARGET_CAPABILITIES \
    (APP_TARGET_CAPABILITIES_BASE | APP_TARGET_CAP_OTA_READY)
#else
#define APP_TARGET_CAPABILITIES APP_TARGET_CAPABILITIES_BASE
#endif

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
#define APP_SHOW_STANDBY_AT_BOOT 1u
#define APP_CLOCK_PARTIAL_REFRESH 1u
#define APP_CLOCK_UPDATE_MINUTES 1u
#define APP_CLOCK_FULL_CLEAN_MINUTES 10u
#define APP_DEFAULT_LANGUAGE 0u /* 0 = Vietnamese, 1 = English. */

/* The LEDs are directly driven active-low. v2.5 uses short low-duty pulses
 * rather than leaving an LED at full intensity during a long EPD refresh. */
#define APP_LED_BRIGHTNESS_MAX       250u
#define APP_LED_BRIGHTNESS_DEFAULT   110u
#define APP_LED_BRIGHTNESS_COMMAND    80u
#define APP_LED_PULSE_COMMAND_MS      20u
#define APP_LED_PULSE_REFRESH_MS      40u
#define APP_STARTUP_ANIMATION_STEP_MS 55u
#define APP_STARTUP_ANIMATION_STEPS    6u

#define APP_ADVERTISING_TIMEOUT_SECONDS 60u
#define APP_WAKEUP_ACTIVE_HIGH 1u
