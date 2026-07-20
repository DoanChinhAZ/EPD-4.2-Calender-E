#include "epd42.h"
#include "board.h"
#include <stddef.h>

#define CMD_PANEL_SETTING       0x00u
#define CMD_POWER_OFF          0x02u
#define CMD_POWER_ON           0x04u
#define CMD_DEEP_SLEEP         0x07u
#define CMD_DTM1_BLACK         0x10u
#define CMD_DISPLAY_REFRESH    0x12u
#define CMD_DTM2_RED           0x13u
#define CMD_VCOM_INTERVAL      0x50u
#define CMD_PARTIAL_WINDOW     0x90u
#define CMD_PARTIAL_IN         0x91u
#define CMD_PARTIAL_OUT        0x92u

static bool initialized;
static bool frame_open;
static bool stream_open;
static bool partial_mode_active;
static bool partial_window_refresh;
static uint32_t stream_offset;
static uint8_t window_x_byte;
static uint8_t window_bytes;
static uint16_t window_y;
static uint16_t window_height;

static void send_command(uint8_t command)
{
    board_pin_write(PIN_EPD_DC, false);
    board_pin_write(PIN_EPD_CS, false);
    (void)board_spi_transfer(command);
    board_pin_write(PIN_EPD_CS, true);
}

static void data_begin(void)
{
    board_pin_write(PIN_EPD_DC, true);
    board_pin_write(PIN_EPD_CS, false);
}

static void data_byte(uint8_t byte)
{
    (void)board_spi_transfer(byte);
}

static void data_end(void)
{
    board_pin_write(PIN_EPD_CS, true);
}

static void send_data1(uint8_t command, uint8_t value)
{
    send_command(command);
    data_begin();
    data_byte(value);
    data_end();
}

static epd42_result_t wait_until_idle(uint32_t timeout_ms)
{
    while (timeout_ms-- != 0u) {
#if APP_EPD_BUSY_ACTIVE_HIGH
        const bool busy = board_pin_read(PIN_EPD_BUSY);
#else
        const bool busy = !board_pin_read(PIN_EPD_BUSY);
#endif
        if (!busy) {
            return EPD42_OK;
        }
        board_delay_ms(1u);
    }
    return EPD42_ERR_TIMEOUT;
}

static void hardware_reset(void)
{
    board_pin_write(PIN_EPD_RST, true);
    board_delay_ms(50u);
    board_pin_write(PIN_EPD_RST, false);
    board_delay_ms(50u);
    board_pin_write(PIN_EPD_RST, true);
    board_delay_ms(50u);
}

static bool valid_window(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    return (width != 0u) && (height != 0u) &&
           (x < APP_IMAGE_WIDTH) && (y < APP_IMAGE_HEIGHT) &&
           ((uint32_t)x + width <= APP_IMAGE_WIDTH) &&
           ((uint32_t)y + height <= APP_IMAGE_HEIGHT);
}

static epd42_result_t set_window(uint16_t x, uint16_t y,
                                 uint16_t width, uint16_t height)
{
    if (!valid_window(x, y, width, height)) {
        return EPD42_ERR_ARGUMENT;
    }

    const uint16_t x_start = (uint16_t)(x & 0xFFF8u);
    const uint16_t x_end = (uint16_t)(((uint32_t)x + width - 1u) | 0x0007u);
    const uint16_t y_end = (uint16_t)((uint32_t)y + height - 1u);
    window_x_byte = (uint8_t)(x_start >> 3u);
    window_bytes = (uint8_t)(((x_end - x_start) + 1u) >> 3u);
    window_y = y;
    window_height = height;

    send_command(CMD_PARTIAL_WINDOW);
    data_begin();
    data_byte((uint8_t)(x_start >> 8u));
    data_byte((uint8_t)x_start);
    data_byte((uint8_t)(x_end >> 8u));
    data_byte((uint8_t)x_end);
    data_byte((uint8_t)(y >> 8u));
    data_byte((uint8_t)y);
    data_byte((uint8_t)(y_end >> 8u));
    data_byte((uint8_t)y_end);
    data_byte(0x00u);
    data_end();
    return EPD42_OK;
}

epd42_result_t epd42_init(void)
{
    frame_open = false;
    stream_open = false;
    partial_mode_active = false;
    partial_window_refresh = false;
    stream_offset = 0u;
    initialized = false;
    board_epd_bus_enable();
    hardware_reset();

    send_data1(CMD_PANEL_SETTING, 0x0Fu);
    send_data1(CMD_VCOM_INTERVAL, 0x77u);
    send_command(CMD_POWER_ON);
    epd42_result_t result = wait_until_idle(5000u);
    if (result != EPD42_OK) {
        board_epd_bus_disable();
        return result;
    }
    result = set_window(0u, 0u, APP_IMAGE_WIDTH, APP_IMAGE_HEIGHT);
    if (result != EPD42_OK) {
        board_epd_bus_disable();
        return result;
    }
    initialized = true;
    return EPD42_OK;
}

epd42_result_t epd42_begin_window(uint16_t x, uint16_t y,
                                  uint16_t width, uint16_t height)
{
    if (!initialized || frame_open || stream_open) {
        return EPD42_ERR_STATE;
    }
    send_command(CMD_PARTIAL_IN);
    partial_mode_active = true;
    partial_window_refresh = true;
    epd42_result_t result = set_window(x, y, width, height);
    if (result != EPD42_OK) {
        send_command(CMD_PARTIAL_OUT);
        partial_mode_active = false;
        partial_window_refresh = false;
        return result;
    }
    frame_open = true;
    return EPD42_OK;
}

epd42_result_t epd42_begin_frame(void)
{
    if (!initialized || frame_open || stream_open) {
        return EPD42_ERR_STATE;
    }
    /* Preserve the known-good full-screen sequence used by v2.3:
     * PTIN + full PTL for RAM writes, then PTOUT before the full waveform. */
    send_command(CMD_PARTIAL_IN);
    partial_mode_active = true;
    partial_window_refresh = false;
    epd42_result_t result = set_window(0u, 0u, APP_IMAGE_WIDTH, APP_IMAGE_HEIGHT);
    if (result != EPD42_OK) {
        send_command(CMD_PARTIAL_OUT);
        partial_mode_active = false;
        return result;
    }
    frame_open = true;
    return EPD42_OK;
}

static uint8_t plane_command(epd42_plane_t plane)
{
    return (plane == EPD42_PLANE_BLACK) ? CMD_DTM1_BLACK : CMD_DTM2_RED;
}

static epd42_result_t write_rows(epd42_plane_t plane,
                                 epd42_row_source_t source,
                                 void *context,
                                 bool full)
{
    if (!initialized || !frame_open || stream_open) {
        return EPD42_ERR_STATE;
    }
    if ((source == NULL) ||
        ((plane != EPD42_PLANE_BLACK) && (plane != EPD42_PLANE_RED))) {
        return EPD42_ERR_ARGUMENT;
    }
    if (full && ((window_x_byte != 0u) || (window_bytes != APP_ROW_BYTES) ||
                 (window_y != 0u) || (window_height != APP_IMAGE_HEIGHT))) {
        return EPD42_ERR_STATE;
    }

    uint8_t row[APP_ROW_BYTES];
    send_command(plane_command(plane));
    data_begin();
    for (uint16_t y = window_y; y < (uint16_t)(window_y + window_height); ++y) {
        if (!source(context, y, row)) {
            data_end();
            return EPD42_ERR_ARGUMENT;
        }
        for (uint8_t i = 0u; i < window_bytes; ++i) {
            data_byte(row[(uint8_t)(window_x_byte + i)]);
        }
    }
    data_end();
    return EPD42_OK;
}

epd42_result_t epd42_write_full(epd42_plane_t plane,
                                epd42_row_source_t source,
                                void *context)
{
    return write_rows(plane, source, context, true);
}

epd42_result_t epd42_write_window(epd42_plane_t plane,
                                  epd42_row_source_t source,
                                  void *context)
{
    return write_rows(plane, source, context, false);
}

epd42_result_t epd42_end_frame(void)
{
    if (!initialized || !frame_open || stream_open) {
        return EPD42_ERR_STATE;
    }
    frame_open = false;
    if (partial_mode_active && !partial_window_refresh) {
        /* Full-screen refresh follows the sequence already proven on the
         * physical board: leave partial RAM-write mode before DRF. */
        send_command(CMD_PARTIAL_OUT);
        partial_mode_active = false;
    }
    return EPD42_OK;
}

static epd42_result_t refresh_current_window(void)
{
    if (!initialized || frame_open || stream_open) {
        return EPD42_ERR_STATE;
    }
    send_command(CMD_DISPLAY_REFRESH);
    board_delay_ms(100u);
    const epd42_result_t result = wait_until_idle(APP_BUSY_TIMEOUT_MS);
    if (partial_mode_active) {
        send_command(CMD_PARTIAL_OUT);
        partial_mode_active = false;
        partial_window_refresh = false;
    }
    return result;
}

epd42_result_t epd42_refresh_window(void)
{
    return refresh_current_window();
}

epd42_result_t epd42_refresh_full(void)
{
    if (!initialized || frame_open || stream_open) {
        return EPD42_ERR_STATE;
    }
    epd42_result_t result = set_window(0u, 0u, APP_IMAGE_WIDTH, APP_IMAGE_HEIGHT);
    if (result != EPD42_OK) {
        return result;
    }
    return refresh_current_window();
}

static bool solid_row(void *context, uint16_t row_number,
                      uint8_t output[APP_ROW_BYTES])
{
    (void)row_number;
    const uint8_t fill = *(const uint8_t *)context;
    for (uint8_t i = 0u; i < APP_ROW_BYTES; ++i) {
        output[i] = fill;
    }
    return true;
}

epd42_result_t epd42_clear(void)
{
    uint8_t white = 0xFFu;
    epd42_result_t result = epd42_begin_frame();
    if (result != EPD42_OK) return result;
    result = epd42_write_full(EPD42_PLANE_BLACK, solid_row, &white);
    if (result == EPD42_OK) result = epd42_write_full(EPD42_PLANE_RED, solid_row, &white);
    const epd42_result_t end_result = epd42_end_frame();
    if (result != EPD42_OK) return result;
    if (end_result != EPD42_OK) return end_result;
    return epd42_refresh_full();
}

epd42_result_t epd42_stream_begin(void)
{
    if (!initialized || frame_open || stream_open) {
        return EPD42_ERR_STATE;
    }
    epd42_result_t result = epd42_begin_frame();
    if (result != EPD42_OK) return result;
    send_command(CMD_DTM1_BLACK);
    data_begin();
    stream_offset = 0u;
    stream_open = true;
    return EPD42_OK;
}

epd42_result_t epd42_stream_write(const uint8_t *data, uint8_t length)
{
    if (!stream_open || (data == NULL) || (length == 0u) ||
        (stream_offset + length > APP_IMAGE_BYTES)) {
        return EPD42_ERR_ARGUMENT;
    }
    for (uint8_t i = 0u; i < length; ++i) {
        if (stream_offset == APP_PLANE_BYTES) {
            data_end();
            send_command(CMD_DTM2_RED);
            data_begin();
        }
        data_byte(data[i]);
        ++stream_offset;
    }
    return EPD42_OK;
}

epd42_result_t epd42_stream_end(void)
{
    if (!stream_open || (stream_offset != APP_IMAGE_BYTES)) {
        return EPD42_ERR_STATE;
    }
    data_end();
    stream_open = false;
    return epd42_end_frame();
}

void epd42_stream_abort(void)
{
    if (stream_open) {
        data_end();
        stream_open = false;
    }
    if (frame_open) {
        frame_open = false;
    }
    if (partial_mode_active) {
        send_command(CMD_PARTIAL_OUT);
        partial_mode_active = false;
        partial_window_refresh = false;
    }
}

uint32_t epd42_stream_received(void)
{
    return stream_offset;
}

epd42_result_t epd42_sleep(void)
{
    if (!initialized) {
        return EPD42_ERR_STATE;
    }
    epd42_stream_abort();
    send_command(CMD_POWER_OFF);
    epd42_result_t result = wait_until_idle(5000u);
    board_delay_ms(100u);
    send_data1(CMD_DEEP_SLEEP, 0xA5u);
    board_delay_ms(100u);
    initialized = false;
    board_epd_bus_disable();
    return result;
}
