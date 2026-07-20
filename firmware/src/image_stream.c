#include "image_stream.h"
#include "app_config.h"
#include "board.h"
#include "crc32.h"
#include "epd42.h"
#include <string.h>

#define EVENT_QUEUE_SIZE 4u
#define PACKBITS_REPEAT_BUFFER_SIZE 32u

typedef enum {
    PACKBITS_CONTROL = 0,
    PACKBITS_LITERAL,
    PACKBITS_REPEAT_VALUE
} packbits_state_t;

static image_stream_state_t state_value;
static image_stream_encoding_t encoding_value;
static packbits_state_t packbits_state;
static uint16_t packbits_pending;
static uint32_t expected_crc_value;
static uint32_t expected_wire_length_value;
static uint32_t running_crc;
static uint32_t bytes_received;
static uint32_t wire_bytes_received;
static uint16_t expected_sequence;
static uint16_t committed_sequence;
static image_stream_event_t events[EVENT_QUEUE_SIZE];
static uint8_t event_head;
static uint8_t event_tail;
static uint8_t event_count;

static void queue_event(image_stream_event_kind_t kind, uint32_t value)
{
    if (event_count >= EVENT_QUEUE_SIZE) {
        return;
    }
    events[event_head].kind = kind;
    events[event_head].next_sequence = committed_sequence;
    events[event_head].value = value;
    event_head = (uint8_t)((event_head + 1u) % EVENT_QUEUE_SIZE);
    ++event_count;
}

static bool write_decoded(const uint8_t *data, uint16_t length)
{
    if ((data == 0) || (length == 0u) ||
        ((uint32_t)length > APP_IMAGE_BYTES - bytes_received)) {
        return false;
    }
    uint16_t offset = 0u;
    while (offset < length) {
        const uint16_t remaining = (uint16_t)(length - offset);
        const uint8_t amount = (remaining > 255u) ? 255u : (uint8_t)remaining;
        if (epd42_stream_write(&data[offset], amount) != EPD42_OK) {
            return false;
        }
        running_crc = crc32_update(running_crc, &data[offset], amount);
        bytes_received += amount;
        offset = (uint16_t)(offset + amount);
    }
    return true;
}

static bool write_repeat(uint8_t value, uint16_t count)
{
    uint8_t repeat[PACKBITS_REPEAT_BUFFER_SIZE];
    memset(repeat, value, sizeof(repeat));
    while (count != 0u) {
        const uint8_t amount = (count > sizeof(repeat)) ?
            (uint8_t)sizeof(repeat) : (uint8_t)count;
        if (!write_decoded(repeat, amount)) {
            return false;
        }
        count = (uint16_t)(count - amount);
    }
    return true;
}

static bool decode_packbits(const uint8_t *data, uint8_t length)
{
    uint8_t offset = 0u;
    while (offset < length) {
        if (bytes_received == APP_IMAGE_BYTES) {
            return false;
        }
        if (packbits_state == PACKBITS_CONTROL) {
            const uint8_t control = data[offset++];
            if (control <= 127u) {
                packbits_pending = (uint16_t)control + 1u;
                packbits_state = PACKBITS_LITERAL;
            } else if (control >= 129u) {
                packbits_pending = (uint16_t)(257u - control);
                packbits_state = PACKBITS_REPEAT_VALUE;
            } else {
                /* 0x80 is the standard PackBits no-op. */
            }
        } else if (packbits_state == PACKBITS_LITERAL) {
            const uint8_t available = (uint8_t)(length - offset);
            const uint8_t amount = (packbits_pending < available) ?
                (uint8_t)packbits_pending : available;
            if ((amount == 0u) || !write_decoded(&data[offset], amount)) {
                return false;
            }
            offset = (uint8_t)(offset + amount);
            packbits_pending = (uint16_t)(packbits_pending - amount);
            if (packbits_pending == 0u) {
                packbits_state = PACKBITS_CONTROL;
            }
        } else {
            const uint8_t value = data[offset++];
            const uint16_t count = packbits_pending;
            packbits_pending = 0u;
            packbits_state = PACKBITS_CONTROL;
            if (!write_repeat(value, count)) {
                return false;
            }
        }
    }
    return true;
}

void image_stream_init(void)
{
    state_value = IMAGE_STREAM_IDLE;
    encoding_value = IMAGE_STREAM_ENCODING_RAW;
    packbits_state = PACKBITS_CONTROL;
    packbits_pending = 0u;
    expected_crc_value = 0u;
    expected_wire_length_value = 0u;
    running_crc = crc32_begin();
    bytes_received = 0u;
    wire_bytes_received = 0u;
    expected_sequence = 0u;
    committed_sequence = 0u;
    event_head = 0u;
    event_tail = 0u;
    event_count = 0u;
}

bool image_stream_begin(uint32_t expected_length, uint32_t expected_crc,
                        image_stream_encoding_t encoding,
                        uint32_t expected_wire_length)
{
    if ((state_value != IMAGE_STREAM_IDLE) ||
        (expected_length != APP_IMAGE_BYTES) ||
        ((encoding != IMAGE_STREAM_ENCODING_RAW) &&
         (encoding != IMAGE_STREAM_ENCODING_PACKBITS)) ||
        (expected_wire_length == 0u) ||
        (expected_wire_length > APP_IMAGE_BYTES) ||
        ((encoding == IMAGE_STREAM_ENCODING_RAW) &&
         (expected_wire_length != APP_IMAGE_BYTES))) {
        return false;
    }
    board_led_set(BOARD_LED_EPD, true);
    if ((epd42_init() != EPD42_OK) || (epd42_stream_begin() != EPD42_OK)) {
        (void)epd42_sleep();
        board_led_set(BOARD_LED_EPD, false);
        state_value = IMAGE_STREAM_ERROR;
        queue_event(IMAGE_STREAM_EVENT_ERROR, IMAGE_STREAM_ERROR_EPD);
        return false;
    }
    expected_crc_value = expected_crc;
    expected_wire_length_value = expected_wire_length;
    encoding_value = encoding;
    packbits_state = PACKBITS_CONTROL;
    packbits_pending = 0u;
    running_crc = crc32_begin();
    bytes_received = 0u;
    wire_bytes_received = 0u;
    expected_sequence = 0u;
    committed_sequence = 0u;
    state_value = IMAGE_STREAM_RECEIVING;
    queue_event(IMAGE_STREAM_EVENT_READY, expected_wire_length_value);
    return true;
}

bool image_stream_write_chunk(uint16_t sequence, const uint8_t *data, uint8_t length)
{
    if ((state_value != IMAGE_STREAM_RECEIVING) || (data == 0) ||
        (sequence != expected_sequence) || (length == 0u) ||
        (length > APP_TRANSFER_CHUNK) ||
        ((uint32_t)length > expected_wire_length_value - wire_bytes_received)) {
        return false;
    }

    const bool decoded = (encoding_value == IMAGE_STREAM_ENCODING_RAW) ?
        write_decoded(data, length) : decode_packbits(data, length);
    if (!decoded) {
        epd42_stream_abort();
        (void)epd42_sleep();
        board_led_set(BOARD_LED_EPD, false);
        state_value = IMAGE_STREAM_ERROR;
        queue_event(IMAGE_STREAM_EVENT_ERROR, IMAGE_STREAM_ERROR_LENGTH);
        return false;
    }

    wire_bytes_received += length;
    ++expected_sequence;
    committed_sequence = expected_sequence;

    if (((expected_sequence % APP_TRANSFER_WINDOW_CHUNKS) == 0u) ||
        (wire_bytes_received == expected_wire_length_value)) {
        queue_event(IMAGE_STREAM_EVENT_ACK, bytes_received);
    }
    return true;
}

bool image_stream_finish(void)
{
    if ((state_value != IMAGE_STREAM_RECEIVING) ||
        (wire_bytes_received != expected_wire_length_value) ||
        (bytes_received != APP_IMAGE_BYTES) ||
        ((encoding_value == IMAGE_STREAM_ENCODING_PACKBITS) &&
         ((packbits_state != PACKBITS_CONTROL) || (packbits_pending != 0u)))) {
        return false;
    }
    if (crc32_finish(running_crc) != expected_crc_value) {
        epd42_stream_abort();
        (void)epd42_sleep();
        board_led_set(BOARD_LED_EPD, false);
        state_value = IMAGE_STREAM_ERROR;
        queue_event(IMAGE_STREAM_EVENT_ERROR, IMAGE_STREAM_ERROR_CRC);
        return false;
    }
    if (epd42_stream_end() != EPD42_OK) {
        epd42_stream_abort();
        (void)epd42_sleep();
        board_led_set(BOARD_LED_EPD, false);
        state_value = IMAGE_STREAM_ERROR;
        queue_event(IMAGE_STREAM_EVENT_ERROR, IMAGE_STREAM_ERROR_EPD);
        return false;
    }
    state_value = IMAGE_STREAM_REFRESHING;
    const bool success = epd42_refresh_full() == EPD42_OK;
    (void)epd42_sleep();
    board_led_set(BOARD_LED_EPD, false);
    if (!success) {
        state_value = IMAGE_STREAM_ERROR;
        queue_event(IMAGE_STREAM_EVENT_ERROR, IMAGE_STREAM_ERROR_EPD);
        return false;
    }
    state_value = IMAGE_STREAM_IDLE;
    queue_event(IMAGE_STREAM_EVENT_DONE, bytes_received);
    return true;
}

bool image_stream_abort(void)
{
    if (state_value != IMAGE_STREAM_IDLE) {
        epd42_stream_abort();
        (void)epd42_sleep();
        board_led_set(BOARD_LED_EPD, false);
        state_value = IMAGE_STREAM_IDLE;
    }
    queue_event(IMAGE_STREAM_EVENT_ABORTED, bytes_received);
    return true;
}

image_stream_state_t image_stream_state(void)
{
    return state_value;
}

uint32_t image_stream_received(void)
{
    return bytes_received;
}

uint16_t image_stream_next_sequence(void)
{
    return expected_sequence;
}

uint16_t image_stream_committed_sequence(void)
{
    return committed_sequence;
}

bool image_stream_take_event(image_stream_event_t *event)
{
    if ((event == 0) || (event_count == 0u)) {
        return false;
    }
    *event = events[event_tail];
    event_tail = (uint8_t)((event_tail + 1u) % EVENT_QUEUE_SIZE);
    --event_count;
    return true;
}
