#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    APP_LANGUAGE_VI = 0,
    APP_LANGUAGE_EN = 1
} app_language_t;

static inline bool app_language_is_valid(uint8_t value)
{
    return (value == (uint8_t)APP_LANGUAGE_VI) ||
           (value == (uint8_t)APP_LANGUAGE_EN);
}
