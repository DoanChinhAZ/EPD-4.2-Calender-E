#include "crc32.h"
#include "timekeeper.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_calendar(void)
{
    assert(calendar_days_in_month(2024u, 2u) == 29u);
    assert(calendar_days_in_month(2100u, 2u) == 28u);
    assert(calendar_weekday(2026u, 7u, 20u) == 1u);
    datetime_t dt = {2024u, 2u, 29u, 23u, 59u, 58u, 0u, 28};
    assert(timekeeper_set(&dt));
    timekeeper_host_advance(2u);
    timekeeper_get(&dt);
    assert(dt.year == 2024u && dt.month == 3u && dt.day == 1u);
    assert(dt.hour == 0u && dt.minute == 0u && dt.second == 0u);
    dt.month = 13u;
    assert(!timekeeper_set(&dt));
}

static void test_crc(void)
{
    static const char text[] = "123456789";
    assert(crc32_compute(text, strlen(text)) == 0xCBF43926u);
}

int main(void)
{
    test_calendar();
    test_crc();
    puts("core tests passed");
    return 0;
}
