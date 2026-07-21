#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "localization.h"

#define PROTO_CMD_PING          0x01u
#define PROTO_CMD_SET_TIME      0x02u
#define PROTO_CMD_SHOW_CLOCK    0x03u
#define PROTO_CMD_SHOW_CALENDAR 0x04u
#define PROTO_CMD_SHOW_IMAGE    0x05u /* Retained for compatibility; no Flash image. */
#define PROTO_CMD_SET_CONFIG    0x06u
#define PROTO_CMD_DEVICE_INFO   0x07u
#define PROTO_CMD_SYSTEM_OFF    0x08u
#define PROTO_CMD_ENTER_DFU     0x09u
#define PROTO_CMD_SHOW_STANDBY  0x0Au
#define PROTO_CMD_SET_LANGUAGE  0x0Bu
#define PROTO_CMD_IMAGE_BEGIN   0x10u
#define PROTO_CMD_IMAGE_END     0x11u
#define PROTO_CMD_IMAGE_ABORT   0x12u

#define PROTO_STATUS_INFO       0x80u
#define PROTO_STATUS_READY      0x81u
#define PROTO_STATUS_ACK        0x82u
#define PROTO_STATUS_DONE       0x83u
#define PROTO_STATUS_DEVICE     0x84u
#define PROTO_STATUS_ERROR      0xE0u
#define PROTO_STATUS_BAD_CMD    0xE1u
#define PROTO_STATUS_BAD_ARG    0xE2u
#define PROTO_STATUS_BAD_SEQ    0xE3u
#define PROTO_STATUS_BAD_CRC    0xE4u
#define PROTO_STATUS_BUSY       0xE5u
#define PROTO_STATUS_NO_IMAGE   0xE6u
#define PROTO_STATUS_EPD        0xE7u
#define PROTO_STATUS_RX_OVERFLOW 0xE8u
#define PROTO_STATUS_UNSUPPORTED 0xE9u

#define PROTO_RX_COMMAND 0u
#define PROTO_RX_DATA    1u

typedef struct {
    uint8_t source;
    uint8_t length;
    uint8_t bytes[20];
} protocol_rx_packet_t;

void protocol_init(void);
void protocol_process_packet(const protocol_rx_packet_t *packet);
void protocol_process_async(void);
void protocol_report_display_result(bool success);
uint8_t protocol_auto_refresh_minutes(void);
app_language_t protocol_language(void);
