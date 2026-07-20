#include "timekeeper.h"
#ifndef APP_HOST_TEST
#include "nrf.h"
#include "nrf_nvic.h"
#include "nrf_soc.h"
#endif

static datetime_t current_time = {2026u, 1u, 1u, 0u, 0u, 0u, 4u, 28};
static volatile uint16_t pending_seconds;
#ifndef APP_HOST_TEST
static volatile uint16_t rtc_step_seconds;
#endif
static bool minute_changed;

static bool is_leap_year(uint16_t year)
{
    return ((year % 4u) == 0u) && (((year % 100u) != 0u) || ((year % 400u) == 0u));
}

uint8_t calendar_days_in_month(uint16_t year, uint8_t month)
{
    static const uint8_t days[12] = {31u, 28u, 31u, 30u, 31u, 30u,
                                     31u, 31u, 30u, 31u, 30u, 31u};
    if ((month < 1u) || (month > 12u)) {
        return 0u;
    }
    if (month == 2u) {
        return (uint8_t)(28u + (is_leap_year(year) ? 1u : 0u));
    }
    return days[month - 1u];
}

uint8_t calendar_weekday(uint16_t year, uint8_t month, uint8_t day)
{
    static const uint8_t offsets[12] = {0u, 3u, 2u, 5u, 0u, 3u,
                                        5u, 1u, 4u, 6u, 2u, 4u};
    if ((month < 1u) || (month > 12u) || (day < 1u)) {
        return 0u;
    }
    if (month < 3u) {
        --year;
    }
    return (uint8_t)((year + year / 4u - year / 100u + year / 400u +
                      offsets[month - 1u] + day) % 7u);
}

bool timekeeper_is_valid(const datetime_t *value)
{
    if (value == 0) {
        return false;
    }
    if ((value->year < 2000u) || (value->year > 2199u) ||
        (value->month < 1u) || (value->month > 12u) ||
        (value->day < 1u) ||
        (value->day > calendar_days_in_month(value->year, value->month)) ||
        (value->hour > 23u) || (value->minute > 59u) || (value->second > 59u) ||
        (value->timezone_quarters < -48) || (value->timezone_quarters > 56)) {
        return false;
    }
    return true;
}

#ifndef APP_HOST_TEST
static void rtc_schedule_from_now(uint16_t seconds)
{
    if (seconds == 0u) {
        seconds = 60u;
    }
    uint8_t nested = 0u;
    (void)sd_nvic_critical_region_enter(&nested);
    rtc_step_seconds = seconds;
    pending_seconds = 0u;
    NRF_RTC1->EVENTS_COMPARE[0] = 0u;
    NRF_RTC1->CC[0] = (NRF_RTC1->COUNTER + ((uint32_t)seconds * 32768u)) & 0x00FFFFFFu;
    (void)sd_nvic_critical_region_exit(nested);
}
#endif

bool timekeeper_set(const datetime_t *value)
{
    if (!timekeeper_is_valid(value)) {
        return false;
    }
    current_time = *value;
    current_time.weekday = calendar_weekday(value->year, value->month, value->day);
    minute_changed = true;
#ifndef APP_HOST_TEST
    rtc_schedule_from_now((uint16_t)(60u - current_time.second));
#endif
    return true;
}

void timekeeper_get(datetime_t *out)
{
    if (out != 0) {
        *out = current_time;
    }
}

static void advance_one_second(void)
{
    ++current_time.second;
    if (current_time.second < 60u) {
        return;
    }
    current_time.second = 0u;
    ++current_time.minute;
    minute_changed = true;
    if (current_time.minute < 60u) {
        return;
    }
    current_time.minute = 0u;
    ++current_time.hour;
    if (current_time.hour < 24u) {
        return;
    }
    current_time.hour = 0u;
    current_time.weekday = (uint8_t)((current_time.weekday + 1u) % 7u);
    ++current_time.day;
    if (current_time.day <= calendar_days_in_month(current_time.year, current_time.month)) {
        return;
    }
    current_time.day = 1u;
    ++current_time.month;
    if (current_time.month <= 12u) {
        return;
    }
    current_time.month = 1u;
    ++current_time.year;
}

#ifndef APP_HOST_TEST
void RTC1_IRQHandler(void)
{
    if (NRF_RTC1->EVENTS_COMPARE[0] != 0u) {
        NRF_RTC1->EVENTS_COMPARE[0] = 0u;
        (void)NRF_RTC1->EVENTS_COMPARE[0];

        const uint16_t elapsed = rtc_step_seconds;
        rtc_step_seconds = 60u;
        NRF_RTC1->CC[0] =
            (NRF_RTC1->CC[0] + ((uint32_t)rtc_step_seconds * 32768u)) & 0x00FFFFFFu;

        const uint32_t total = (uint32_t)pending_seconds + elapsed;
        pending_seconds = (total > 65535u) ? 65535u : (uint16_t)total;
    }
}

void timekeeper_init(void)
{
    pending_seconds = 0u;
    minute_changed = false;
    rtc_step_seconds = 60u;
    NRF_RTC1->TASKS_STOP = 1u;
    NRF_RTC1->TASKS_CLEAR = 1u;
    NRF_RTC1->EVENTS_COMPARE[0] = 0u;
    NRF_RTC1->PRESCALER = 0u;
    NRF_RTC1->CC[0] = 60u * 32768u;
    NRF_RTC1->EVTENSET = RTC_EVTENSET_COMPARE0_Msk;
    NRF_RTC1->INTENSET = RTC_INTENSET_COMPARE0_Msk;
    (void)sd_nvic_SetPriority(RTC1_IRQn, 3u);
    (void)sd_nvic_ClearPendingIRQ(RTC1_IRQn);
    (void)sd_nvic_EnableIRQ(RTC1_IRQn);
    NRF_RTC1->TASKS_START = 1u;
}

#else
void timekeeper_init(void)
{
    pending_seconds = 0u;
    minute_changed = false;
}

void timekeeper_host_advance(uint8_t seconds)
{
    while (seconds-- != 0u) {
        advance_one_second();
    }
}
#endif

void timekeeper_process(void)
{
    uint16_t ticks;
#ifndef APP_HOST_TEST
    uint8_t nested = 0u;
    (void)sd_nvic_critical_region_enter(&nested);
    ticks = pending_seconds;
    pending_seconds = 0u;
    (void)sd_nvic_critical_region_exit(nested);
#else
    ticks = pending_seconds;
    pending_seconds = 0u;
#endif
    while (ticks-- != 0u) {
        advance_one_second();
    }
}

bool timekeeper_take_minute_changed(void)
{
    const bool changed = minute_changed;
    minute_changed = false;
    return changed;
}
