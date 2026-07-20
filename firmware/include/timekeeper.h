#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t weekday; /* 0=Sunday..6=Saturday */
    int8_t timezone_quarters; /* signed UTC offset in 15-minute units */
} datetime_t;

void timekeeper_init(void);
bool timekeeper_set(const datetime_t *value);
void timekeeper_get(datetime_t *out);
bool timekeeper_is_valid(const datetime_t *value);
uint8_t calendar_days_in_month(uint16_t year, uint8_t month);
uint8_t calendar_weekday(uint16_t year, uint8_t month, uint8_t day);
void timekeeper_process(void);
bool timekeeper_take_minute_changed(void);

#ifdef APP_HOST_TEST
void timekeeper_host_advance(uint8_t seconds);
#endif
