#include "protocol.h"
#include "app_actions.h"
#include "app_config.h"
#include "ble_service.h"
#include "board.h"
#include "image_stream.h"
#include "timekeeper.h"

static uint8_t auto_refresh_minutes_value;
static app_language_t language_value;

static uint32_t read_u32_le(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8u) |
           ((uint32_t)bytes[2] << 16u) |
           ((uint32_t)bytes[3] << 24u);
}

static void write_u32_le(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8u);
    bytes[2] = (uint8_t)(value >> 16u);
    bytes[3] = (uint8_t)(value >> 24u);
}

static void send_status_ex(uint8_t code, uint8_t state, uint8_t flags,
                           uint16_t sequence, uint32_t value)
{
    uint8_t packet[10];
    packet[0] = code;
    packet[1] = APP_PROTOCOL_VERSION;
    packet[2] = state;
    packet[3] = flags;
    packet[4] = (uint8_t)sequence;
    packet[5] = (uint8_t)(sequence >> 8u);
    write_u32_le(&packet[6], value);
    (void)ble_service_notify(packet, sizeof(packet));
}

static void send_status(uint8_t code, uint32_t value)
{
    uint8_t flags = APP_TARGET_CAPABILITIES;
    if (ble_service_is_connected()) {
        flags |= 0x80u;
    }
    send_status_ex(code, (uint8_t)image_stream_state(), flags,
                   image_stream_committed_sequence(), value);
}

void protocol_init(void)
{
    auto_refresh_minutes_value = APP_CLOCK_UPDATE_MINUTES;
    language_value = (APP_DEFAULT_LANGUAGE == 1u) ? APP_LANGUAGE_EN : APP_LANGUAGE_VI;
}

static void process_command(const uint8_t *bytes, uint8_t length)
{
    if (length == 0u) {
        send_status(PROTO_STATUS_BAD_ARG, 0u);
        return;
    }
    board_command_pulse();
    switch (bytes[0]) {
    case PROTO_CMD_PING:
        if (length != 1u) {
            send_status(PROTO_STATUS_BAD_ARG, length);
        } else {
            const uint32_t version = ((uint32_t)APP_FW_VERSION_MAJOR << 24u) |
                                     ((uint32_t)APP_FW_VERSION_MINOR << 16u) |
                                     ((uint32_t)APP_FW_VERSION_PATCH << 8u) |
                                     (uint32_t)APP_PROTOCOL_VERSION;
            send_status(PROTO_STATUS_INFO, version);
        }
        break;

    case PROTO_CMD_DEVICE_INFO:
        if (length != 1u) {
            send_status(PROTO_STATUS_BAD_ARG, length);
        } else {
            const uint32_t transport = ((uint32_t)APP_TARGET_FLASH_KB << 16u) |
                                       ((uint32_t)APP_TRANSFER_CHUNK << 8u) |
                                       (uint32_t)APP_TRANSFER_WINDOW_CHUNKS;
            send_status_ex(PROTO_STATUS_DEVICE,
                           APP_TARGET_PROFILE,
                           APP_TARGET_CAPABILITIES,
                           APP_TARGET_RAM_KB,
                           transport);
        }
        break;

    case PROTO_CMD_SET_TIME:
        if (length != 9u) {
            send_status(PROTO_STATUS_BAD_ARG, 0u);
            break;
        } else {
            datetime_t date_time;
            date_time.year = (uint16_t)((uint16_t)bytes[1] | ((uint16_t)bytes[2] << 8u));
            date_time.month = bytes[3];
            date_time.day = bytes[4];
            date_time.hour = bytes[5];
            date_time.minute = bytes[6];
            date_time.second = bytes[7];
            date_time.weekday = 0u;
            date_time.timezone_quarters = (int8_t)bytes[8];
            send_status(timekeeper_set(&date_time) ? PROTO_STATUS_DONE : PROTO_STATUS_BAD_ARG, 0u);
        }
        break;

    case PROTO_CMD_SHOW_CLOCK:
        if (length != 1u) {
            send_status(PROTO_STATUS_BAD_ARG, length);
        } else if (image_stream_state() != IMAGE_STREAM_IDLE) {
            send_status(PROTO_STATUS_BUSY, image_stream_received());
        } else {
            send_status(app_actions_push(APP_ACTION_SHOW_CLOCK) ? PROTO_STATUS_INFO : PROTO_STATUS_BUSY,
                        APP_ACTION_SHOW_CLOCK);
        }
        break;

    case PROTO_CMD_SHOW_CALENDAR:
        if (length != 1u) {
            send_status(PROTO_STATUS_BAD_ARG, length);
        } else if (image_stream_state() != IMAGE_STREAM_IDLE) {
            send_status(PROTO_STATUS_BUSY, image_stream_received());
        } else {
            send_status(app_actions_push(APP_ACTION_SHOW_CALENDAR) ? PROTO_STATUS_INFO : PROTO_STATUS_BUSY,
                        APP_ACTION_SHOW_CALENDAR);
        }
        break;

    case PROTO_CMD_SHOW_STANDBY:
        if (length != 1u) {
            send_status(PROTO_STATUS_BAD_ARG, length);
        } else if (image_stream_state() != IMAGE_STREAM_IDLE) {
            send_status(PROTO_STATUS_BUSY, image_stream_received());
        } else {
            send_status(app_actions_push(APP_ACTION_SHOW_STANDBY) ? PROTO_STATUS_INFO : PROTO_STATUS_BUSY,
                        APP_ACTION_SHOW_STANDBY);
        }
        break;

    case PROTO_CMD_SHOW_IMAGE:
        /* v4 streams directly into UC8276C and intentionally keeps no copy. */
        send_status(PROTO_STATUS_NO_IMAGE, 0u);
        break;

    case PROTO_CMD_SET_CONFIG:
        /* A clock that updates every five minutes is visibly wrong. v2.5 only
         * allows accurate one-minute updates or an explicit manual/off mode. */
        if ((length != 2u) || (bytes[1] > 1u)) {
            send_status(PROTO_STATUS_BAD_ARG, 0u);
        } else {
            auto_refresh_minutes_value = bytes[1];
            send_status(PROTO_STATUS_DONE, auto_refresh_minutes_value);
        }
        break;

    case PROTO_CMD_SET_LANGUAGE:
        if ((length != 2u) || !app_language_is_valid(bytes[1])) {
            send_status(PROTO_STATUS_BAD_ARG, 0u);
        } else {
            language_value = (app_language_t)bytes[1];
            send_status(PROTO_STATUS_DONE, (uint32_t)language_value);
        }
        break;

    case PROTO_CMD_SYSTEM_OFF:
        if (length != 1u) {
            send_status(PROTO_STATUS_BAD_ARG, length);
        } else if (image_stream_state() != IMAGE_STREAM_IDLE) {
            send_status(PROTO_STATUS_BUSY, image_stream_received());
        } else {
            send_status(app_actions_push(APP_ACTION_SYSTEM_OFF) ? PROTO_STATUS_DONE : PROTO_STATUS_BUSY, 0u);
        }
        break;

    case PROTO_CMD_ENTER_DFU:
#if APP_OTA_ENABLED
        /* The application-side gate exists, but production builds must only
         * enable it together with the verified target-aware bootloader. */
        send_status(PROTO_STATUS_DONE, APP_TARGET_PROFILE);
#else
        send_status(PROTO_STATUS_UNSUPPORTED, APP_TARGET_PROFILE);
#endif
        break;

    case PROTO_CMD_IMAGE_BEGIN:
        /* decoded length, CRC32, encoding, encoded/wire length */
        if (length != 14u) {
            send_status(PROTO_STATUS_BAD_ARG, 0u);
        } else {
            const uint32_t decoded_length = read_u32_le(&bytes[1]);
            const image_stream_encoding_t encoding =
                (image_stream_encoding_t)bytes[9];
            const uint32_t wire_length = read_u32_le(&bytes[10]);
            const bool valid =
                (decoded_length == APP_IMAGE_BYTES) &&
                ((encoding == IMAGE_STREAM_ENCODING_RAW) ||
                 (encoding == IMAGE_STREAM_ENCODING_PACKBITS)) &&
                (wire_length != 0u) && (wire_length <= APP_IMAGE_BYTES) &&
                ((encoding != IMAGE_STREAM_ENCODING_RAW) ||
                 (wire_length == APP_IMAGE_BYTES));
            if (!valid) {
                send_status(PROTO_STATUS_BAD_ARG, wire_length);
            } else if (!image_stream_begin(decoded_length,
                                           read_u32_le(&bytes[5]),
                                           encoding, wire_length)) {
                if (image_stream_state() != IMAGE_STREAM_ERROR) {
                    send_status(PROTO_STATUS_BUSY, image_stream_received());
                }
            }
        }
        break;

    case PROTO_CMD_IMAGE_END:
        if (length != 1u) {
            send_status(PROTO_STATUS_BAD_ARG, 0u);
        } else if (!image_stream_finish()) {
            if (image_stream_state() != IMAGE_STREAM_ERROR) {
                send_status(PROTO_STATUS_BUSY, image_stream_received());
            }
        }
        break;

    case PROTO_CMD_IMAGE_ABORT:
        if (length != 1u) {
            send_status(PROTO_STATUS_BAD_ARG, length);
        } else {
            (void)image_stream_abort();
        }
        break;

    default:
        send_status(PROTO_STATUS_BAD_CMD, bytes[0]);
        break;
    }
}

static void process_data(const uint8_t *bytes, uint8_t length)
{
    if (length < 4u) {
        send_status(PROTO_STATUS_BAD_ARG, 0u);
        return;
    }
    const uint16_t sequence = (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
    const uint8_t payload_length = bytes[2];
    if ((payload_length == 0u) || (payload_length > APP_TRANSFER_CHUNK) ||
        (length != (uint8_t)(payload_length + 3u))) {
        send_status(PROTO_STATUS_BAD_ARG, payload_length);
        return;
    }
    if (sequence != image_stream_next_sequence()) {
        send_status(PROTO_STATUS_BAD_SEQ, image_stream_received());
        return;
    }
    if (!image_stream_write_chunk(sequence, &bytes[3], payload_length)) {
        if (image_stream_state() != IMAGE_STREAM_ERROR) {
            send_status(PROTO_STATUS_BUSY, image_stream_received());
        }
    }
}

void protocol_process_packet(const protocol_rx_packet_t *packet)
{
    if (packet == 0) return;
    if (packet->source == PROTO_RX_COMMAND) {
        process_command(packet->bytes, packet->length);
    } else if (packet->source == PROTO_RX_DATA) {
        process_data(packet->bytes, packet->length);
    } else {
        send_status(PROTO_STATUS_BAD_ARG, packet->source);
    }
}

void protocol_process_async(void)
{
    image_stream_event_t event;
    while (image_stream_take_event(&event)) {
        switch (event.kind) {
        case IMAGE_STREAM_EVENT_READY:
            send_status(PROTO_STATUS_READY, event.value);
            break;
        case IMAGE_STREAM_EVENT_ACK:
            send_status(PROTO_STATUS_ACK, event.value);
            break;
        case IMAGE_STREAM_EVENT_DONE:
        case IMAGE_STREAM_EVENT_ABORTED:
            send_status(PROTO_STATUS_DONE, event.value);
            break;
        case IMAGE_STREAM_EVENT_ERROR:
            if (event.value == IMAGE_STREAM_ERROR_CRC) {
                send_status(PROTO_STATUS_BAD_CRC, image_stream_received());
            } else if (event.value == IMAGE_STREAM_ERROR_LENGTH) {
                send_status(PROTO_STATUS_BAD_ARG, image_stream_received());
            } else {
                send_status(PROTO_STATUS_EPD, image_stream_received());
            }
            break;
        default:
            break;
        }
    }
    if (ble_service_take_overflow()) {
        send_status(PROTO_STATUS_RX_OVERFLOW, image_stream_received());
    }
}

void protocol_report_display_result(bool success)
{
    send_status(success ? PROTO_STATUS_DONE : PROTO_STATUS_EPD, 0u);
}

uint8_t protocol_auto_refresh_minutes(void)
{
    return auto_refresh_minutes_value;
}

app_language_t protocol_language(void)
{
    return language_value;
}
