#include "lunar_calendar.h"
#include "timekeeper.h"
#include <math.h>
#include <stddef.h>

#define LUNAR_PI 3.14159265358979323846

static int32_t jd_from_date(uint8_t day, uint8_t month, uint16_t year)
{
    const int32_t a = (14 - (int32_t)month) / 12;
    const int32_t y = (int32_t)year + 4800 - a;
    const int32_t m = (int32_t)month + 12 * a - 3;
    int32_t jd = (int32_t)day + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
    if (jd < 2299161) {
        jd = (int32_t)day + (153 * m + 2) / 5 + 365 * y + y / 4 - 32083;
    }
    return jd;
}

static double new_moon(int32_t k)
{
    const double t = (double)k / 1236.85;
    const double t2 = t * t;
    const double t3 = t2 * t;
    const double dr = LUNAR_PI / 180.0;
    double jd1 = 2415020.75933 + 29.53058868 * (double)k + 0.0001178 * t2 - 0.000000155 * t3;
    jd1 += 0.00033 * sin((166.56 + 132.87 * t - 0.009173 * t2) * dr);

    const double m = 359.2242 + 29.10535608 * (double)k - 0.0000333 * t2 - 0.00000347 * t3;
    const double mpr = 306.0253 + 385.81691806 * (double)k + 0.0107306 * t2 + 0.00001236 * t3;
    const double f = 21.2964 + 390.67050646 * (double)k - 0.0016528 * t2 - 0.00000239 * t3;

    double c1 = (0.1734 - 0.000393 * t) * sin(m * dr) + 0.0021 * sin(2.0 * m * dr);
    c1 -= 0.4068 * sin(mpr * dr) + 0.0161 * sin(2.0 * mpr * dr);
    c1 -= 0.0004 * sin(3.0 * mpr * dr);
    c1 += 0.0104 * sin(2.0 * f * dr) - 0.0051 * sin((m + mpr) * dr);
    c1 -= 0.0074 * sin((m - mpr) * dr) + 0.0004 * sin((2.0 * f + m) * dr);
    c1 -= 0.0004 * sin((2.0 * f - m) * dr) - 0.0006 * sin((2.0 * f + mpr) * dr);
    c1 += 0.0010 * sin((2.0 * f - mpr) * dr) + 0.0005 * sin((2.0 * mpr + m) * dr);

    const double delta_t = (t < -11.0)
        ? (0.001 + 0.000839 * t + 0.0002261 * t2 - 0.00000845 * t3 - 0.000000081 * t * t3)
        : (-0.000278 + 0.000265 * t + 0.000262 * t2);
    return jd1 + c1 - delta_t;
}

static double sun_longitude(double jdn)
{
    const double t = (jdn - 2451545.0) / 36525.0;
    const double t2 = t * t;
    const double dr = LUNAR_PI / 180.0;
    const double m = 357.52910 + 35999.05030 * t - 0.0001559 * t2 - 0.00000048 * t * t2;
    const double l0 = 280.46645 + 36000.76983 * t + 0.0003032 * t2;
    double dl = (1.914600 - 0.004817 * t - 0.000014 * t2) * sin(dr * m);
    dl += (0.019993 - 0.000101 * t) * sin(2.0 * dr * m) + 0.000290 * sin(3.0 * dr * m);
    double longitude = (l0 + dl) * dr;
    longitude -= LUNAR_PI * 2.0 * floor(longitude / (LUNAR_PI * 2.0));
    return longitude;
}

static int32_t new_moon_day(int32_t k, double timezone_hours)
{
    return (int32_t)floor(new_moon(k) + 0.5 + timezone_hours / 24.0);
}

static int32_t sun_longitude_sector(int32_t day_number, double timezone_hours)
{
    return (int32_t)floor(sun_longitude((double)day_number - 0.5 - timezone_hours / 24.0) / LUNAR_PI * 6.0);
}

static int32_t lunar_month_11(uint16_t year, double timezone_hours)
{
    const int32_t off = jd_from_date(31u, 12u, year) - 2415021;
    const int32_t k = (int32_t)floor((double)off / 29.530588853);
    int32_t nm = new_moon_day(k, timezone_hours);
    if (sun_longitude_sector(nm, timezone_hours) >= 9) {
        nm = new_moon_day(k - 1, timezone_hours);
    }
    return nm;
}

static int32_t leap_month_offset(int32_t a11, double timezone_hours)
{
    const int32_t k = (int32_t)floor(0.5 + ((double)a11 - 2415021.076998695) / 29.530588853);
    int32_t last = 0;
    int32_t i = 1;
    int32_t arc = sun_longitude_sector(new_moon_day(k + i, timezone_hours), timezone_hours);
    do {
        last = arc;
        ++i;
        arc = sun_longitude_sector(new_moon_day(k + i, timezone_hours), timezone_hours);
    } while ((arc != last) && (i < 14));
    return i - 1;
}

bool lunar_calendar_from_solar(uint16_t year, uint8_t month, uint8_t day,
                               int8_t timezone_quarters,
                               lunar_date_t *out)
{
    if ((out == NULL) || (year < 1900u) || (year > 2199u) ||
        (month < 1u) || (month > 12u) || (day < 1u) ||
        (day > calendar_days_in_month(year, month)) ||
        (timezone_quarters < -48) || (timezone_quarters > 56)) {
        return false;
    }

    const double timezone_hours = (double)timezone_quarters / 4.0;
    const int32_t day_number = jd_from_date(day, month, year);
    int32_t k = (int32_t)floor(((double)day_number - 2415021.076998695) / 29.530588853);
    int32_t month_start = new_moon_day(k + 1, timezone_hours);
    if (month_start > day_number) {
        month_start = new_moon_day(k, timezone_hours);
    }

    int32_t a11 = lunar_month_11(year, timezone_hours);
    int32_t b11 = a11;
    uint16_t lunar_year;
    if (a11 >= month_start) {
        lunar_year = year;
        a11 = lunar_month_11((uint16_t)(year - 1u), timezone_hours);
    } else {
        lunar_year = (uint16_t)(year + 1u);
        b11 = lunar_month_11((uint16_t)(year + 1u), timezone_hours);
    }

    const int32_t lunar_day = day_number - month_start + 1;
    const int32_t diff = (int32_t)floor(((double)month_start - (double)a11) / 29.0);
    int32_t lunar_month = diff + 11;
    bool leap = false;

    if ((b11 - a11) > 365) {
        const int32_t leap_diff = leap_month_offset(a11, timezone_hours);
        if (diff >= leap_diff) {
            lunar_month = diff + 10;
            if (diff == leap_diff) {
                leap = true;
            }
        }
    }
    if (lunar_month > 12) {
        lunar_month -= 12;
    }
    if ((lunar_month >= 11) && (diff < 4)) {
        lunar_year = (uint16_t)(lunar_year - 1u);
    }

    if ((lunar_day < 1) || (lunar_day > 30) ||
        (lunar_month < 1) || (lunar_month > 12)) {
        return false;
    }

    out->day = (uint8_t)lunar_day;
    out->month = (uint8_t)lunar_month;
    out->year = lunar_year;
    out->leap_month = leap;
    return true;
}
