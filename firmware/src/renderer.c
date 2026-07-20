#include "renderer.h"
#include "app_config.h"
#include "epd42.h"
#include <string.h>

typedef enum {
    RENDER_CLOCK = 0,
    RENDER_CALENDAR
} render_mode_t;

typedef struct {
    render_mode_t mode;
    epd42_plane_t plane;
    datetime_t date_time;
} render_context_t;

static void clear_row(epd42_plane_t plane, uint8_t output[APP_ROW_BYTES])
{
    (void)plane;
    /* UC8176/UC8276C uses active-low bits on both B/W and red planes. */
    memset(output, 0xFF, APP_ROW_BYTES);
}

static void set_pixel(epd42_plane_t plane, uint8_t output[APP_ROW_BYTES], uint16_t x)
{
    if (x >= APP_IMAGE_WIDTH) {
        return;
    }
    const uint8_t mask = (uint8_t)(0x80u >> (x & 7u));
    (void)plane;
    output[x >> 3u] &= (uint8_t)~mask;
}

static void fill_rect(epd42_plane_t plane, uint8_t output[APP_ROW_BYTES], uint16_t row,
                      uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    if ((row < y) || (row >= y + height)) {
        return;
    }
    for (uint16_t px = x; (px < x + width) && (px < APP_IMAGE_WIDTH); ++px) {
        set_pixel(plane, output, px);
    }
}

static uint8_t glyph_row(char character, uint8_t row)
{
    /* Compact 5x7 subset: digits and uppercase letters used by the UI. */
    static const uint8_t digits[10][7] = {
        {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14}
    };
    if ((character >= '0') && (character <= '9')) {
        return digits[(uint8_t)(character - '0')][row];
    }
    switch (character) {
    case 'A': { static const uint8_t g[7]={14,17,17,31,17,17,17}; return g[row]; }
    case 'C': { static const uint8_t g[7]={14,17,16,16,16,17,14}; return g[row]; }
    case 'G': { static const uint8_t g[7]={14,17,16,23,17,17,15}; return g[row]; }
    case 'H': { static const uint8_t g[7]={17,17,17,31,17,17,17}; return g[row]; }
    case 'N': { static const uint8_t g[7]={17,25,21,19,17,17,17}; return g[row]; }
    case 'T': { static const uint8_t g[7]={31,4,4,4,4,4,4}; return g[row]; }
    case 'M': { static const uint8_t g[7]={17,27,21,21,17,17,17}; return g[row]; }
    case '-': return (row == 3u) ? 31u : 0u;
    case '/': return (uint8_t)(1u << (4u - (row * 5u / 7u)));
    default: return 0u;
    }
}

static void draw_text_row(epd42_plane_t plane, uint8_t output[APP_ROW_BYTES], uint16_t screen_row,
                          uint16_t x, uint16_t y, uint8_t scale, const char *text)
{
    if ((screen_row < y) || (screen_row >= y + (uint16_t)(7u * scale))) {
        return;
    }
    const uint8_t font_row = (uint8_t)((screen_row - y) / scale);
    uint16_t cursor = x;
    while (*text != '\0') {
        const uint8_t bits = glyph_row(*text, font_row);
        for (uint8_t column = 0u; column < 5u; ++column) {
            if ((bits & (uint8_t)(1u << (4u - column))) != 0u) {
                fill_rect(plane, output, screen_row,
                          (uint16_t)(cursor + (uint16_t)column * scale), screen_row,
                          scale, 1u);
            }
        }
        cursor = (uint16_t)(cursor + 6u * scale);
        ++text;
    }
}

static void draw_digit_segments(epd42_plane_t plane, uint8_t output[APP_ROW_BYTES], uint16_t row,
                                uint16_t x, uint16_t y, uint8_t digit, uint8_t scale)
{
    static const uint8_t masks[10] = {0x3Fu,0x06u,0x5Bu,0x4Fu,0x66u,
                                      0x6Du,0x7Du,0x07u,0x7Fu,0x6Fu};
    const uint8_t mask = masks[digit];
    const uint16_t length = (uint16_t)(5u * scale);
    const uint16_t thickness = scale;
    const uint16_t x_inner = (uint16_t)(x + thickness);
    const uint16_t x_right = (uint16_t)(x + length + thickness);
    const uint16_t y_upper = (uint16_t)(y + thickness);
    const uint16_t y_middle = (uint16_t)(y + length + thickness);
    const uint16_t y_lower = (uint16_t)(y + length + 2u * thickness);
    const uint16_t y_bottom = (uint16_t)(y + 2u * length + 2u * thickness);
    if ((mask & 0x01u) != 0u) fill_rect(plane, output, row, x_inner, y, length, thickness);
    if ((mask & 0x02u) != 0u) fill_rect(plane, output, row, x_right, y_upper, thickness, length);
    if ((mask & 0x04u) != 0u) fill_rect(plane, output, row, x_right, y_lower, thickness, length);
    if ((mask & 0x08u) != 0u) fill_rect(plane, output, row, x_inner, y_bottom, length, thickness);
    if ((mask & 0x10u) != 0u) fill_rect(plane, output, row, x, y_lower, thickness, length);
    if ((mask & 0x20u) != 0u) fill_rect(plane, output, row, x, y_upper, thickness, length);
    if ((mask & 0x40u) != 0u) fill_rect(plane, output, row, x_inner, y_middle, length, thickness);
}

static bool render_clock_row(void *opaque, uint16_t row, uint8_t output[APP_ROW_BYTES])
{
    render_context_t *context = (render_context_t *)opaque;
    clear_row(context->plane, output);
    const uint8_t scale = 7u;
    const uint16_t top = 62u;
    const uint16_t x0 = 35u;
    const uint16_t step = 58u;
    const uint16_t right_x = 230u;
    if (context->plane == EPD42_PLANE_BLACK) {
        draw_digit_segments(context->plane, output, row, x0, top, context->date_time.hour / 10u, scale);
        draw_digit_segments(context->plane, output, row, x0 + step, top, context->date_time.hour % 10u, scale);
        draw_digit_segments(context->plane, output, row, right_x, top, context->date_time.minute / 10u, scale);
        draw_digit_segments(context->plane, output, row, right_x + step, top, context->date_time.minute % 10u, scale);
        char date[11] = "00-00-0000";
        date[0]=(char)('0'+context->date_time.day/10u); date[1]=(char)('0'+context->date_time.day%10u);
        date[3]=(char)('0'+context->date_time.month/10u); date[4]=(char)('0'+context->date_time.month%10u);
        date[6]=(char)('0'+(context->date_time.year/1000u)%10u); date[7]=(char)('0'+(context->date_time.year/100u)%10u);
        date[8]=(char)('0'+(context->date_time.year/10u)%10u); date[9]=(char)('0'+context->date_time.year%10u);
        draw_text_row(context->plane, output, row, 112u, 238u, 3u, date);
    } else {
        fill_rect(context->plane, output, row, 195u, 102u, 10u, 10u);
        fill_rect(context->plane, output, row, 195u, 151u, 10u, 10u);
        fill_rect(context->plane, output, row, 40u, 24u, 320u, 4u);
    }
    return true;
}

static bool render_calendar_row(void *opaque, uint16_t row, uint8_t output[APP_ROW_BYTES])
{
    render_context_t *context = (render_context_t *)opaque;
    clear_row(context->plane, output);
    char title[14] = "THANG 00 0000";
    title[6]=(char)('0'+context->date_time.month/10u); title[7]=(char)('0'+context->date_time.month%10u);
    title[9]=(char)('0'+(context->date_time.year/1000u)%10u); title[10]=(char)('0'+(context->date_time.year/100u)%10u);
    title[11]=(char)('0'+(context->date_time.year/10u)%10u); title[12]=(char)('0'+context->date_time.year%10u);
    title[13]='\0';
    if (context->plane == EPD42_PLANE_RED) {
        draw_text_row(context->plane, output, row, 85u, 14u, 3u, title);
    } else {
        static const char *labels[7] = {"CN","T2","T3","T4","T5","T6","T7"};
        for (uint8_t column=0u; column<7u; ++column) {
            draw_text_row(context->plane, output, row, (uint16_t)(12u+column*56u), 48u, 2u, labels[column]);
        }
    }

    const uint8_t first = calendar_weekday(context->date_time.year, context->date_time.month, 1u);
    const uint8_t days = calendar_days_in_month(context->date_time.year, context->date_time.month);
    for (uint8_t day=1u; day<=days; ++day) {
        const uint8_t cell = (uint8_t)(first + day - 1u);
        const uint8_t column = (uint8_t)(cell % 7u);
        const uint8_t week = (uint8_t)(cell / 7u);
        const uint16_t x = (uint16_t)(13u + column * 56u);
        const uint16_t y = (uint16_t)(82u + week * 36u);
        char number[3] = {' ', '0', '\0'};
        if (day >= 10u) number[0] = (char)('0' + day / 10u);
        number[1] = (char)('0' + day % 10u);
        const bool today = (day == context->date_time.day);
        const bool sunday = (column == 0u);
        if ((context->plane == EPD42_PLANE_RED) && (today || sunday)) {
            draw_text_row(context->plane, output, row, x, y, 2u, number);
            if (today) fill_rect(context->plane, output, row,
                                 (uint16_t)(x - 3u), (uint16_t)(y + 17u), 29u, 3u);
        } else if ((context->plane == EPD42_PLANE_BLACK) && !today && !sunday) {
            draw_text_row(context->plane, output, row, x, y, 2u, number);
        }
    }
    return true;
}

static bool render_screen(render_mode_t mode, const datetime_t *date_time)
{
    if ((date_time == 0) || !timekeeper_is_valid(date_time)) {
        return false;
    }
    if (epd42_init() != EPD42_OK) {
        return false;
    }
    render_context_t context;
    context.mode = mode;
    context.date_time = *date_time;
    if (epd42_begin_frame() != EPD42_OK) {
        (void)epd42_sleep();
        return false;
    }
    context.plane = EPD42_PLANE_BLACK;
    epd42_row_source_t source = (mode == RENDER_CLOCK) ? render_clock_row : render_calendar_row;
    if (epd42_write_full(EPD42_PLANE_BLACK, source, &context) != EPD42_OK) {
        (void)epd42_end_frame();
        (void)epd42_sleep();
        return false;
    }
    context.plane = EPD42_PLANE_RED;
    if (epd42_write_full(EPD42_PLANE_RED, source, &context) != EPD42_OK) {
        (void)epd42_end_frame();
        (void)epd42_sleep();
        return false;
    }
    if (epd42_end_frame() != EPD42_OK) {
        (void)epd42_sleep();
        return false;
    }
    const bool success = epd42_refresh_full() == EPD42_OK;
    (void)epd42_sleep();
    return success;
}

bool renderer_show_clock(const datetime_t *date_time)
{
    return render_screen(RENDER_CLOCK, date_time);
}

bool renderer_show_calendar(const datetime_t *date_time)
{
    return render_screen(RENDER_CALENDAR, date_time);
}



static bool render_clock_partial_window(const datetime_t *date_time,
                                        uint16_t x, uint16_t width)
{
    if ((date_time == 0) || !timekeeper_is_valid(date_time)) {
        return false;
    }
    if (epd42_init() != EPD42_OK) {
        return false;
    }
    const uint16_t y = 62u;
    const uint16_t height = 91u;
    if (epd42_begin_window(x, y, width, height) != EPD42_OK) {
        (void)epd42_sleep();
        return false;
    }

    render_context_t context;
    context.mode = RENDER_CLOCK;
    context.date_time = *date_time;
    context.plane = EPD42_PLANE_BLACK;
    if (epd42_write_window(EPD42_PLANE_BLACK, render_clock_row, &context) != EPD42_OK) {
        (void)epd42_end_frame();
        (void)epd42_sleep();
        return false;
    }
    context.plane = EPD42_PLANE_RED;
    if (epd42_write_window(EPD42_PLANE_RED, render_clock_row, &context) != EPD42_OK) {
        (void)epd42_end_frame();
        (void)epd42_sleep();
        return false;
    }
    if (epd42_end_frame() != EPD42_OK) {
        (void)epd42_sleep();
        return false;
    }
    const bool success = epd42_refresh_window() == EPD42_OK;
    (void)epd42_sleep();
    return success;
}

bool renderer_update_clock_partial(const datetime_t *date_time,
                                   renderer_clock_partial_t mode)
{
    if (mode == RENDER_CLOCK_PARTIAL_UNIT) {
        /* Unit digit starts at x=288. The driver aligns this to a 56-pixel
         * byte window while leaving the tens digit untouched. */
        return render_clock_partial_window(date_time, 288u, 49u);
    }
    /* Both minute digits, x=230..336. Driver alignment becomes 224..343. */
    return render_clock_partial_window(date_time, 230u, 107u);
}
