#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    bool leap_month;
} lunar_date_t;

/* Convert a Gregorian date to the Vietnamese lunar calendar using the
 * timezone carried by datetime_t (15-minute units). */
bool lunar_calendar_from_solar(uint16_t year, uint8_t month, uint8_t day,
                               int8_t timezone_quarters,
                               lunar_date_t *out);
