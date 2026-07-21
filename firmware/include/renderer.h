#pragma once
#include <stdbool.h>
#include "localization.h"
#include "timekeeper.h"

typedef enum {
    RENDER_CLOCK_PARTIAL_UNIT = 0,
    RENDER_CLOCK_PARTIAL_MINUTES
} renderer_clock_partial_t;

void renderer_set_language(app_language_t language);
void renderer_set_ble_connected(bool connected);
bool renderer_show_standby(void);
bool renderer_show_clock(const datetime_t *date_time);
bool renderer_show_calendar(const datetime_t *date_time);
bool renderer_update_clock_partial(const datetime_t *date_time,
                                   renderer_clock_partial_t mode);
