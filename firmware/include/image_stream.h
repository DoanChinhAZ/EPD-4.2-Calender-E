#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    IMAGE_STREAM_ENCODING_RAW = 0,
    IMAGE_STREAM_ENCODING_PACKBITS = 1
} image_stream_encoding_t;

typedef enum {
    IMAGE_STREAM_IDLE = 0,
    IMAGE_STREAM_RECEIVING,
    IMAGE_STREAM_REFRESHING,
    IMAGE_STREAM_ERROR
} image_stream_state_t;

typedef enum {
    IMAGE_STREAM_EVENT_NONE = 0,
    IMAGE_STREAM_EVENT_READY,
    IMAGE_STREAM_EVENT_ACK,
    IMAGE_STREAM_EVENT_DONE,
    IMAGE_STREAM_EVENT_ABORTED,
    IMAGE_STREAM_EVENT_ERROR
} image_stream_event_kind_t;

typedef enum {
    IMAGE_STREAM_ERROR_NONE = 0,
    IMAGE_STREAM_ERROR_LENGTH,
    IMAGE_STREAM_ERROR_SEQUENCE,
    IMAGE_STREAM_ERROR_CRC,
    IMAGE_STREAM_ERROR_EPD
} image_stream_error_t;

typedef struct {
    image_stream_event_kind_t kind;
    uint16_t next_sequence;
    uint32_t value;
} image_stream_event_t;

void image_stream_init(void);
bool image_stream_begin(uint32_t expected_length, uint32_t expected_crc,
                        image_stream_encoding_t encoding,
                        uint32_t expected_wire_length);
bool image_stream_write_chunk(uint16_t sequence, const uint8_t *data, uint8_t length);
bool image_stream_finish(void);
bool image_stream_abort(void);
image_stream_state_t image_stream_state(void);
uint32_t image_stream_received(void);
uint16_t image_stream_next_sequence(void);
uint16_t image_stream_committed_sequence(void);
bool image_stream_take_event(image_stream_event_t *event);
