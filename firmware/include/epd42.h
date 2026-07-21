#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "app_config.h"

typedef enum {
    EPD42_OK = 0,
    EPD42_ERR_TIMEOUT,
    EPD42_ERR_ARGUMENT,
    EPD42_ERR_STATE,
    EPD42_ERR_UNSUPPORTED
} epd42_result_t;

typedef enum {
    EPD42_PLANE_BLACK = 0,
    EPD42_PLANE_RED = 1
} epd42_plane_t;

typedef bool (*epd42_row_source_t)(void *context, uint16_t row,
                                   uint8_t output[APP_ROW_BYTES]);

/* UC8176/UC8276C-compatible 400x300 BWR command path. Both planes are
 * active-low: bit 1 = white/no color, bit 0 = black or red.
 */
epd42_result_t epd42_init(void);
epd42_result_t epd42_begin_frame(void);
epd42_result_t epd42_begin_window(uint16_t x, uint16_t y,
                                  uint16_t width, uint16_t height);
epd42_result_t epd42_write_full(epd42_plane_t plane,
                                epd42_row_source_t source,
                                void *context);
epd42_result_t epd42_write_window(epd42_plane_t plane,
                                  epd42_row_source_t source,
                                  void *context);
epd42_result_t epd42_end_frame(void);
epd42_result_t epd42_refresh_full(void);
epd42_result_t epd42_refresh_window(void);
epd42_result_t epd42_clear(void);
epd42_result_t epd42_sleep(void);

/* Direct BLE -> panel RAM stream. No image-sized MCU RAM or Flash slot. */
epd42_result_t epd42_stream_begin(void);
epd42_result_t epd42_stream_write(const uint8_t *data, uint8_t length);
epd42_result_t epd42_stream_end(void);
void epd42_stream_abort(void);
uint32_t epd42_stream_received(void);
