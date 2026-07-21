#include "renderer.h"
#include "app_config.h"
#include "epd42.h"
#include "lunar_calendar.h"
#include <stddef.h>
#include <string.h>

typedef enum {
    RENDER_STANDBY = 0,
    RENDER_CLOCK,
    RENDER_CALENDAR
} render_mode_t;

typedef struct {
    render_mode_t mode;
    epd42_plane_t plane;
    datetime_t date_time;
    app_language_t language;
    bool ble_connected;
} render_context_t;

static app_language_t current_language =
    (APP_DEFAULT_LANGUAGE == 1u) ? APP_LANGUAGE_EN : APP_LANGUAGE_VI;
static bool current_ble_connected;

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
    if ((row < y) || (row >= (uint16_t)(y + height))) {
        return;
    }
    const uint16_t end = (uint16_t)(x + width);
    for (uint16_t px = x; (px < end) && (px < APP_IMAGE_WIDTH); ++px) {
        set_pixel(plane, output, px);
    }
}

static void outline_rect(epd42_plane_t plane, uint8_t output[APP_ROW_BYTES], uint16_t row,
                         uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                         uint8_t thickness)
{
    fill_rect(plane, output, row, x, y, width, thickness);
    fill_rect(plane, output, row, x,
              (uint16_t)(y + height - thickness), width, thickness);
    fill_rect(plane, output, row, x, y, thickness, height);
    fill_rect(plane, output, row,
              (uint16_t)(x + width - thickness), y, thickness, height);
}

static uint8_t glyph_row(char character, uint8_t row)
{
    static const uint8_t digits[10][7] = {
        {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14}
    };
    if ((character >= 'a') && (character <= 'z')) {
        character = (char)(character - ('a' - 'A'));
    }
    if ((character >= '0') && (character <= '9')) {
        return digits[(uint8_t)(character - '0')][row];
    }
    switch (character) {
    case 'A': { static const uint8_t g[7]={14,17,17,31,17,17,17}; return g[row]; }
    case 'B': { static const uint8_t g[7]={30,17,17,30,17,17,30}; return g[row]; }
    case 'C': { static const uint8_t g[7]={14,17,16,16,16,17,14}; return g[row]; }
    case 'D': { static const uint8_t g[7]={30,17,17,17,17,17,30}; return g[row]; }
    case 'E': { static const uint8_t g[7]={31,16,16,30,16,16,31}; return g[row]; }
    case 'F': { static const uint8_t g[7]={31,16,16,30,16,16,16}; return g[row]; }
    case 'G': { static const uint8_t g[7]={14,17,16,23,17,17,15}; return g[row]; }
    case 'H': { static const uint8_t g[7]={17,17,17,31,17,17,17}; return g[row]; }
    case 'I': { static const uint8_t g[7]={14,4,4,4,4,4,14}; return g[row]; }
    case 'J': { static const uint8_t g[7]={7,2,2,2,18,18,12}; return g[row]; }
    case 'K': { static const uint8_t g[7]={17,18,20,24,20,18,17}; return g[row]; }
    case 'L': { static const uint8_t g[7]={16,16,16,16,16,16,31}; return g[row]; }
    case 'M': { static const uint8_t g[7]={17,27,21,21,17,17,17}; return g[row]; }
    case 'N': { static const uint8_t g[7]={17,25,21,19,17,17,17}; return g[row]; }
    case 'O': { static const uint8_t g[7]={14,17,17,17,17,17,14}; return g[row]; }
    case 'P': { static const uint8_t g[7]={30,17,17,30,16,16,16}; return g[row]; }
    case 'Q': { static const uint8_t g[7]={14,17,17,17,21,18,13}; return g[row]; }
    case 'R': { static const uint8_t g[7]={30,17,17,30,20,18,17}; return g[row]; }
    case 'S': { static const uint8_t g[7]={15,16,16,14,1,1,30}; return g[row]; }
    case 'T': { static const uint8_t g[7]={31,4,4,4,4,4,4}; return g[row]; }
    case 'U': { static const uint8_t g[7]={17,17,17,17,17,17,14}; return g[row]; }
    case 'V': { static const uint8_t g[7]={17,17,17,17,17,10,4}; return g[row]; }
    case 'W': { static const uint8_t g[7]={17,17,17,21,21,21,10}; return g[row]; }
    case 'X': { static const uint8_t g[7]={17,17,10,4,10,17,17}; return g[row]; }
    case 'Y': { static const uint8_t g[7]={17,17,10,4,4,4,4}; return g[row]; }
    case 'Z': { static const uint8_t g[7]={31,1,2,4,8,16,31}; return g[row]; }
    case '-': return (row == 3u) ? 31u : 0u;
    case '_': return (row == 6u) ? 31u : 0u;
    case '/': return (uint8_t)(1u << (4u - (row * 5u / 7u)));
    case ':': return ((row == 2u) || (row == 5u)) ? 4u : 0u;
    case '.': return (row == 6u) ? 4u : 0u;
    case '+': return ((row == 3u) ? 31u : (((row == 2u) || (row == 4u)) ? 4u : 0u));
    default: return 0u;
    }
}

static uint16_t text_width(const char *text, uint8_t scale)
{
    uint16_t count = 0u;
    while ((text != NULL) && (*text != '\0')) {
        ++count;
        ++text;
    }
    return (count == 0u) ? 0u : (uint16_t)(count * 6u * scale - scale);
}

static void draw_text_row(epd42_plane_t plane, uint8_t output[APP_ROW_BYTES], uint16_t screen_row,
                          uint16_t x, uint16_t y, uint8_t scale, const char *text)
{
    if ((text == NULL) || (screen_row < y) ||
        (screen_row >= (uint16_t)(y + (uint16_t)(7u * scale)))) {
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

static void draw_text_centered(epd42_plane_t plane, uint8_t output[APP_ROW_BYTES],
                               uint16_t screen_row, uint16_t y, uint8_t scale,
                               const char *text)
{
    const uint16_t width = text_width(text, scale);
    const uint16_t x = (width < APP_IMAGE_WIDTH) ?
        (uint16_t)((APP_IMAGE_WIDTH - width) / 2u) : 0u;
    draw_text_row(plane, output, screen_row, x, y, scale, text);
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

static void put_two_digits(char *output, uint8_t value)
{
    output[0] = (char)('0' + value / 10u);
    output[1] = (char)('0' + value % 10u);
}

static void format_solar_date(const datetime_t *date_time, char output[15])
{
    memcpy(output, "00 / 00 / 0000", 15u);
    put_two_digits(&output[0], date_time->day);
    put_two_digits(&output[5], date_time->month);
    output[10] = (char)('0' + (date_time->year / 1000u) % 10u);
    output[11] = (char)('0' + (date_time->year / 100u) % 10u);
    output[12] = (char)('0' + (date_time->year / 10u) % 10u);
    output[13] = (char)('0' + date_time->year % 10u);
    output[14] = '\0';
}

static void format_lunar_date(const datetime_t *date_time, app_language_t language,
                              char output[16])
{
    lunar_date_t lunar;
    const bool valid = lunar_calendar_from_solar(date_time->year, date_time->month,
                                                  date_time->day,
                                                  date_time->timezone_quarters,
                                                  &lunar);
    if (language == APP_LANGUAGE_EN) {
        memcpy(output, valid ? "LUNAR 00/00" : "LUNAR --/--", 12u);
        output[12] = '\0';
        if (valid) {
            put_two_digits(&output[6], lunar.day);
            put_two_digits(&output[9], lunar.month);
        }
    } else {
        memcpy(output, valid ? "AM 00/00" : "AM --/--", 9u);
        output[9] = '\0';
        if (valid) {
            put_two_digits(&output[3], lunar.day);
            put_two_digits(&output[6], lunar.month);
        }
    }
}

static void draw_ribbon_row(epd42_plane_t plane, uint8_t output[APP_ROW_BYTES], uint16_t row,
                            uint16_t x, uint16_t y, uint16_t width, bool tail_on_left)
{
    fill_rect(plane, output, row, x, y, width, 3u);
    if ((row >= (uint16_t)(y - 4u)) && (row <= (uint16_t)(y + 6u))) {
        const uint16_t offset = (row <= (uint16_t)(y + 1u)) ?
            (uint16_t)((uint16_t)(y + 1u) - row) :
            (uint16_t)(row - (uint16_t)(y + 1u));
        if (offset <= 5u) {
            const uint16_t px = tail_on_left ?
                (uint16_t)(x + offset) :
                (uint16_t)(x + width - 1u - offset);
            set_pixel(plane, output, px);
        }
    }
}

static bool render_clock_row(void *opaque, uint16_t row, uint8_t output[APP_ROW_BYTES])
{
    render_context_t *context = (render_context_t *)opaque;
    clear_row(context->plane, output);

    const uint8_t digit_scale = 8u;
    const uint16_t clock_top = 61u;
    const uint16_t hour_x0 = 34u;
    const uint16_t hour_x1 = 99u;
    const uint16_t minute_x0 = 231u;
    const uint16_t minute_x1 = 296u;

    if (context->plane == EPD42_PLANE_BLACK) {
        draw_text_row(context->plane, output, row, 10u, 8u, 1u, APP_DEVICE_NAME);
        draw_text_row(context->plane, output, row, 10u, 24u, 1u,
                      context->ble_connected ? "BLE CONNECTED" : "BLE READY");

        draw_digit_segments(context->plane, output, row, hour_x0, clock_top,
                            context->date_time.hour / 10u, digit_scale);
        draw_digit_segments(context->plane, output, row, hour_x1, clock_top,
                            context->date_time.hour % 10u, digit_scale);
        draw_digit_segments(context->plane, output, row, minute_x0, clock_top,
                            context->date_time.minute / 10u, digit_scale);
        draw_digit_segments(context->plane, output, row, minute_x1, clock_top,
                            context->date_time.minute % 10u, digit_scale);

        char date[15];
        format_solar_date(&context->date_time, date);
        draw_text_centered(context->plane, output, row, 205u, 2u, date);
        draw_text_centered(context->plane, output, row, 276u, 1u,
                           (context->language == APP_LANGUAGE_EN) ?
                           "OPEN SOURCE REFERENCE" : "MA NGUON MO THAM KHAO");
    } else {
        char lunar[16];
        format_lunar_date(&context->date_time, context->language, lunar);
        const uint16_t lunar_width = text_width(lunar, 1u);
        const uint16_t lunar_x = (lunar_width < 390u) ?
            (uint16_t)(390u - lunar_width) : 260u;
        draw_text_row(context->plane, output, row, lunar_x, 8u, 1u, lunar);
        fill_rect(context->plane, output, row, 12u, 43u, 376u, 2u);

        fill_rect(context->plane, output, row, 195u, 91u, 10u, 10u);
        fill_rect(context->plane, output, row, 195u, 132u, 10u, 10u);

        draw_ribbon_row(context->plane, output, row, 34u, 216u, 72u, true);
        draw_ribbon_row(context->plane, output, row, 294u, 216u, 58u, false);
        fill_rect(context->plane, output, row, 188u, 287u, 24u, 2u);
    }
    return true;
}

static void calendar_title(const render_context_t *context, char output[16])
{
    static const char *const months[12] = {
        "JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
        "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"
    };
    if (context->language == APP_LANGUAGE_EN) {
        const char *month = months[context->date_time.month - 1u];
        uint8_t index = 0u;
        while ((*month != '\0') && (index < 10u)) {
            output[index++] = *month++;
        }
        output[index++] = ' ';
        output[index++] = (char)('0' + (context->date_time.year / 1000u) % 10u);
        output[index++] = (char)('0' + (context->date_time.year / 100u) % 10u);
        output[index++] = (char)('0' + (context->date_time.year / 10u) % 10u);
        output[index++] = (char)('0' + context->date_time.year % 10u);
        output[index] = '\0';
    } else {
        memcpy(output, "THANG 00 0000", 14u);
        put_two_digits(&output[6], context->date_time.month);
        output[9] = (char)('0' + (context->date_time.year / 1000u) % 10u);
        output[10] = (char)('0' + (context->date_time.year / 100u) % 10u);
        output[11] = (char)('0' + (context->date_time.year / 10u) % 10u);
        output[12] = (char)('0' + context->date_time.year % 10u);
        output[13] = '\0';
    }
}

static bool render_calendar_row(void *opaque, uint16_t row, uint8_t output[APP_ROW_BYTES])
{
    render_context_t *context = (render_context_t *)opaque;
    clear_row(context->plane, output);

    char title[16];
    calendar_title(context, title);
    if (context->plane == EPD42_PLANE_RED) {
        draw_text_centered(context->plane, output, row, 12u, 3u, title);
        fill_rect(context->plane, output, row, 12u, 39u, 376u, 2u);
    } else {
        static const char *const labels_vi[7] = {"CN","T2","T3","T4","T5","T6","T7"};
        static const char *const labels_en[7] = {"SU","MO","TU","WE","TH","FR","SA"};
        const char *const *labels = (context->language == APP_LANGUAGE_EN) ? labels_en : labels_vi;
        for (uint8_t column = 0u; column < 7u; ++column) {
            const uint16_t x = (uint16_t)(10u + (uint16_t)column * 56u);
            draw_text_row(context->plane, output, row, x, 49u, 2u, labels[column]);
        }
    }

    const uint8_t first = calendar_weekday(context->date_time.year, context->date_time.month, 1u);
    const uint8_t days = calendar_days_in_month(context->date_time.year, context->date_time.month);
    for (uint8_t day = 1u; day <= days; ++day) {
        const uint8_t cell = (uint8_t)(first + day - 1u);
        const uint8_t column = (uint8_t)(cell % 7u);
        const uint8_t week = (uint8_t)(cell / 7u);
        const uint16_t cell_x = (uint16_t)(4u + (uint16_t)column * 56u);
        const uint16_t x = (uint16_t)(cell_x + 15u);
        const uint16_t y = (uint16_t)(77u + (uint16_t)week * 31u);
        char number[3] = {' ', '0', '\0'};
        if (day >= 10u) number[0] = (char)('0' + day / 10u);
        number[1] = (char)('0' + day % 10u);
        const bool today = (day == context->date_time.day);
        const bool sunday = (column == 0u);
        if ((context->plane == EPD42_PLANE_RED) && (today || sunday)) {
            draw_text_row(context->plane, output, row, x, y, 2u, number);
            if (today) {
                outline_rect(context->plane, output, row, (uint16_t)(cell_x + 7u),
                             (uint16_t)(y - 5u), 43u, 25u, 2u);
            }
        } else if ((context->plane == EPD42_PLANE_BLACK) && !today && !sunday) {
            draw_text_row(context->plane, output, row, x, y, 2u, number);
        }
    }

    if (context->plane == EPD42_PLANE_BLACK) {
        char footer[15];
        if (context->language == APP_LANGUAGE_EN) {
            memcpy(footer, "TODAY 00/00", 12u);
            put_two_digits(&footer[6], context->date_time.day);
            put_two_digits(&footer[9], context->date_time.month);
            footer[11] = '\0';
        } else {
            memcpy(footer, "HOM NAY 00/00", 14u);
            put_two_digits(&footer[8], context->date_time.day);
            put_two_digits(&footer[11], context->date_time.month);
            footer[13] = '\0';
        }
        draw_text_centered(context->plane, output, row, 279u, 1u, footer);
    } else {
        fill_rect(context->plane, output, row, 12u, 269u, 376u, 1u);
    }
    return true;
}

static bool render_standby_row(void *opaque, uint16_t row, uint8_t output[APP_ROW_BYTES])
{
    render_context_t *context = (render_context_t *)opaque;
    clear_row(context->plane, output);

    if (context->plane == EPD42_PLANE_BLACK) {
        draw_text_centered(context->plane, output, row, 18u, 2u, APP_DEVICE_NAME);
        draw_text_centered(context->plane, output, row, 58u, 1u,
                           (context->language == APP_LANGUAGE_EN) ?
                           "4.2 INCH E-PAPER DISPLAY" : "MAN HINH E-PAPER 4.2 INCH");
        draw_text_centered(context->plane, output, row, 72u, 1u, "400 X 300 / BLACK RED WHITE");

        const char *steps_en[5] = {
            "1  TURN ON BLUETOOTH",
            "2  OPEN EPD42 STUDIO",
            "3  CONNECT AND SELECT THIS DEVICE",
            "4  SYNC TIME BEFORE FIRST USE",
            "5  SEND IMAGE OR CHOOSE A VIEW"
        };
        const char *steps_vi[5] = {
            "1  BAT BLUETOOTH TREN DIEN THOAI",
            "2  MO EPD42 STUDIO",
            "3  KET NOI VA CHON THIET BI NAY",
            "4  DONG BO GIO TRUOC KHI DUNG",
            "5  GUI ANH HOAC CHON MAN HINH"
        };
        const char *const *steps = (context->language == APP_LANGUAGE_EN) ? steps_en : steps_vi;
        for (uint8_t i = 0u; i < 5u; ++i) {
            draw_text_row(context->plane, output, row, 46u,
                          (uint16_t)(119u + (uint16_t)i * 27u), 1u, steps[i]);
        }
        draw_text_centered(context->plane, output, row, 274u, 1u,
                           (context->language == APP_LANGUAGE_EN) ?
                           "NO CODE EDIT REQUIRED" : "KHONG CAN SUA CODE");
    } else {
        fill_rect(context->plane, output, row, 55u, 47u, 290u, 3u);
        outline_rect(context->plane, output, row, 116u, 89u, 168u, 22u, 2u);
        draw_text_centered(context->plane, output, row, 96u, 1u,
                           context->ble_connected ? "BLUETOOTH CONNECTED" : "BLUETOOTH READY");
        for (uint8_t i = 0u; i < 5u; ++i) {
            fill_rect(context->plane, output, row, 27u,
                      (uint16_t)(117u + (uint16_t)i * 27u), 9u, 9u);
        }
        fill_rect(context->plane, output, row, 150u, 288u, 100u, 2u);
    }
    return true;
}

static epd42_row_source_t source_for_mode(render_mode_t mode)
{
    switch (mode) {
    case RENDER_STANDBY: return render_standby_row;
    case RENDER_CLOCK: return render_clock_row;
    case RENDER_CALENDAR: return render_calendar_row;
    default: return render_standby_row;
    }
}

static bool render_screen(render_mode_t mode, const datetime_t *date_time)
{
    if ((mode != RENDER_STANDBY) &&
        ((date_time == NULL) || !timekeeper_is_valid(date_time))) {
        return false;
    }
    if (epd42_init() != EPD42_OK) {
        return false;
    }

    render_context_t context;
    memset(&context, 0, sizeof(context));
    context.mode = mode;
    if (date_time != NULL) {
        context.date_time = *date_time;
    }
    context.language = current_language;
    context.ble_connected = current_ble_connected;

    if (epd42_begin_frame() != EPD42_OK) {
        (void)epd42_sleep();
        return false;
    }
    const epd42_row_source_t source = source_for_mode(mode);
    context.plane = EPD42_PLANE_BLACK;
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

void renderer_set_language(app_language_t language)
{
    if ((language == APP_LANGUAGE_VI) || (language == APP_LANGUAGE_EN)) {
        current_language = language;
    }
}

void renderer_set_ble_connected(bool connected)
{
    current_ble_connected = connected;
}

bool renderer_show_standby(void)
{
    return render_screen(RENDER_STANDBY, NULL);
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
    if ((date_time == NULL) || !timekeeper_is_valid(date_time)) {
        return false;
    }
    if (epd42_init() != EPD42_OK) {
        return false;
    }
    const uint16_t y = 61u;
    const uint16_t height = 104u;
    if (epd42_begin_window(x, y, width, height) != EPD42_OK) {
        (void)epd42_sleep();
        return false;
    }

    render_context_t context;
    memset(&context, 0, sizeof(context));
    context.mode = RENDER_CLOCK;
    context.date_time = *date_time;
    context.language = current_language;
    context.ble_connected = current_ble_connected;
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
        /* v2.5 unit digit: x=296..351, y=61..164. The region is exactly
         * byte-aligned, so the tens digit and the rest of the UI stay still. */
        return render_clock_partial_window(date_time, 296u, 56u);
    }
    /* Compatibility path for tools that explicitly request both minute digits. */
    return render_clock_partial_window(date_time, 231u, 121u);
}
