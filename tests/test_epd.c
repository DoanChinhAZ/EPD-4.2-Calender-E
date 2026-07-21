#include "app_config.h"
#include "crc32.h"
#include "epd42.h"
#include "image_stream.h"
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

void fake_board_reset_log(void);
size_t fake_board_log_count(void);
bool fake_board_log_data(size_t index);
uint8_t fake_board_log_byte(size_t index);
bool fake_board_bus_enabled(void);

static bool white_row(void *context, uint16_t row, uint8_t output[APP_ROW_BYTES])
{
    (void)context;
    (void)row;
    for (size_t i = 0u; i < APP_ROW_BYTES; ++i) output[i] = 0xFFu;
    return true;
}

static size_t find_command(uint8_t command, size_t start)
{
    for (size_t i = start; i < fake_board_log_count(); ++i) {
        if (!fake_board_log_data(i) && fake_board_log_byte(i) == command) return i;
    }
    return (size_t)-1;
}

static void test_full_and_partial(void)
{
    fake_board_reset_log();
    assert(epd42_init() == EPD42_OK);
    assert(fake_board_bus_enabled());
    assert(epd42_begin_frame() == EPD42_OK);
    assert(epd42_write_full(EPD42_PLANE_BLACK, white_row, NULL) == EPD42_OK);
    assert(epd42_write_full(EPD42_PLANE_RED, white_row, NULL) == EPD42_OK);
    assert(epd42_end_frame() == EPD42_OK);
    assert(epd42_refresh_full() == EPD42_OK);
    assert(epd42_sleep() == EPD42_OK);
    assert(!fake_board_bus_enabled());
    const size_t full_dtm2 = find_command(0x13u, 0u);
    const size_t full_out = find_command(0x92u, full_dtm2 + 1u);
    const size_t full_refresh = find_command(0x12u, full_out + 1u);
    assert(full_dtm2 != (size_t)-1);
    assert(full_out != (size_t)-1);
    assert(full_refresh != (size_t)-1);

    fake_board_reset_log();
    assert(epd42_init() == EPD42_OK);
    assert(epd42_begin_window(288u, 62u, 49u, 91u) == EPD42_OK);
    assert(epd42_write_window(EPD42_PLANE_BLACK, white_row, NULL) == EPD42_OK);
    assert(epd42_write_window(EPD42_PLANE_RED, white_row, NULL) == EPD42_OK);
    assert(epd42_end_frame() == EPD42_OK);
    assert(epd42_refresh_window() == EPD42_OK);
    assert(epd42_sleep() == EPD42_OK);
    const size_t partial_in = find_command(0x91u, 0u);
    const size_t partial_window = find_command(0x90u, partial_in + 1u);
    const size_t refresh = find_command(0x12u, partial_window + 1u);
    const size_t partial_out = find_command(0x92u, refresh + 1u);
    assert(partial_in != (size_t)-1);
    assert(partial_window != (size_t)-1);
    assert(refresh != (size_t)-1);
    assert(partial_out != (size_t)-1);
}

static void test_direct_stream(void)
{
    static uint8_t image[APP_IMAGE_BYTES];
    for (uint32_t i = 0u; i < APP_IMAGE_BYTES; ++i) image[i] = (uint8_t)(i * 13u + 7u);
    image_stream_init();
    fake_board_reset_log();
    assert(image_stream_begin(APP_IMAGE_BYTES, crc32_compute(image, APP_IMAGE_BYTES),
                              IMAGE_STREAM_ENCODING_RAW, APP_IMAGE_BYTES));
    image_stream_event_t event;
    assert(image_stream_take_event(&event));
    assert(event.kind == IMAGE_STREAM_EVENT_READY);

    uint32_t offset = 0u;
    uint16_t sequence = 0u;
    while (offset < APP_IMAGE_BYTES) {
        uint8_t amount = APP_TRANSFER_CHUNK;
        if (APP_IMAGE_BYTES - offset < amount) amount = (uint8_t)(APP_IMAGE_BYTES - offset);
        assert(image_stream_write_chunk(sequence, &image[offset], amount));
        offset += amount;
        ++sequence;
        while (image_stream_take_event(&event)) {
            assert(event.kind == IMAGE_STREAM_EVENT_ACK);
        }
    }
    assert(image_stream_finish());
    bool saw_done = false;
    while (image_stream_take_event(&event)) {
        if (event.kind == IMAGE_STREAM_EVENT_DONE) saw_done = true;
    }
    assert(saw_done);
    assert(image_stream_state() == IMAGE_STREAM_IDLE);
    size_t dtm1 = find_command(0x10u, 0u);
    size_t dtm2 = find_command(0x13u, dtm1 + 1u);
    size_t refresh = find_command(0x12u, dtm2 + 1u);
    assert(dtm1 != (size_t)-1 && dtm2 != (size_t)-1 && refresh != (size_t)-1);
}


static void send_wire(const uint8_t *wire, uint32_t wire_length)
{
    image_stream_event_t event;
    uint32_t offset = 0u;
    uint16_t sequence = 0u;
    while (offset < wire_length) {
        uint8_t amount = APP_TRANSFER_CHUNK;
        if (wire_length - offset < amount) amount = (uint8_t)(wire_length - offset);
        assert(image_stream_write_chunk(sequence, &wire[offset], amount));
        offset += amount;
        ++sequence;
        while (image_stream_take_event(&event)) {
            assert(event.kind == IMAGE_STREAM_EVENT_ACK);
        }
    }
}

static void test_packbits_stream(void)
{
    static uint8_t image[APP_IMAGE_BYTES];
    static uint8_t wire[512u];
    for (uint32_t i = 0u; i < APP_IMAGE_BYTES; ++i) image[i] = 0xFFu;

    uint32_t wire_length = 0u;
    uint32_t remaining = APP_IMAGE_BYTES;
    while (remaining != 0u) {
        const uint8_t run = (remaining > 128u) ? 128u : (uint8_t)remaining;
        wire[wire_length++] = (uint8_t)(257u - run);
        wire[wire_length++] = 0xFFu;
        remaining -= run;
    }
    assert(wire_length < APP_IMAGE_BYTES);

    image_stream_init();
    fake_board_reset_log();
    assert(image_stream_begin(APP_IMAGE_BYTES, crc32_compute(image, APP_IMAGE_BYTES),
                              IMAGE_STREAM_ENCODING_PACKBITS, wire_length));
    image_stream_event_t event;
    assert(image_stream_take_event(&event));
    assert(event.kind == IMAGE_STREAM_EVENT_READY);
    assert(event.value == wire_length);
    send_wire(wire, wire_length);
    assert(image_stream_received() == APP_IMAGE_BYTES);
    assert(image_stream_finish());
    bool saw_done = false;
    while (image_stream_take_event(&event)) {
        if (event.kind == IMAGE_STREAM_EVENT_DONE) saw_done = true;
    }
    assert(saw_done);
}

int main(void)
{
    test_full_and_partial();
    test_direct_stream();
    test_packbits_stream();
    puts("epd/direct-stream tests passed");
    return 0;
}
