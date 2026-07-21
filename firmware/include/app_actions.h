#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    APP_ACTION_NONE = 0,
    APP_ACTION_SHOW_STANDBY,
    APP_ACTION_SHOW_CLOCK,
    APP_ACTION_SHOW_CALENDAR,
    APP_ACTION_CLOCK_MINUTE_UNIT,
    APP_ACTION_CLOCK_MINUTES,
    APP_ACTION_SYSTEM_OFF
} app_action_t;

void app_actions_init(void);
bool app_actions_push(app_action_t action);
bool app_actions_pop(app_action_t *action);
