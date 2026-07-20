#include "app_actions.h"
#include "app_config.h"
#include "ble_service.h"
#include "board.h"
#include "image_stream.h"
#include "protocol.h"
#include "renderer.h"
#include "timekeeper.h"

static bool same_date_and_hour(const datetime_t *a, const datetime_t *b)
{
    return (a->year == b->year) && (a->month == b->month) &&
           (a->day == b->day) && (a->hour == b->hour);
}

int main(void)
{
    board_init();
    board_startup_animation();
    image_stream_init();
    app_actions_init();
    protocol_init();
    ble_service_init();
    board_wakeup_monitor_init();
    timekeeper_init();

    app_action_t current_view = APP_ACTION_NONE;
    uint8_t elapsed_clock_minutes = 0u;
    uint8_t partial_count = 0u;
    datetime_t displayed_clock = {0};
    bool displayed_clock_valid = false;

#if APP_EPD_AUTO_REFRESH_AT_BOOT
    (void)app_actions_push(APP_ACTION_SHOW_CLOCK);
#endif

    for (;;) {
        ble_service_process();

        protocol_rx_packet_t packet;
        while (ble_service_poll(&packet)) {
            protocol_process_packet(&packet);
        }

        protocol_process_async();
        timekeeper_process();

        if (timekeeper_take_minute_changed()) {
            datetime_t now;
            timekeeper_get(&now);
            if ((current_view == APP_ACTION_SHOW_CALENDAR) &&
                (now.hour == 0u) && (now.minute == 0u)) {
                (void)app_actions_push(APP_ACTION_SHOW_CALENDAR);
            } else if (current_view == APP_ACTION_SHOW_CLOCK) {
                const uint8_t interval = protocol_auto_refresh_minutes();
                if (interval != 0u) {
                    ++elapsed_clock_minutes;
                    if (elapsed_clock_minutes >= interval) {
                        elapsed_clock_minutes = 0u;
#if APP_CLOCK_PARTIAL_REFRESH
                        if (displayed_clock_valid &&
                            same_date_and_hour(&displayed_clock, &now) &&
                            (partial_count < APP_CLOCK_PARTIAL_FULL_AFTER)) {
                            const bool same_tens =
                                (displayed_clock.minute / 10u) == (now.minute / 10u);
                            (void)app_actions_push(same_tens ?
                                APP_ACTION_CLOCK_MINUTE_UNIT : APP_ACTION_CLOCK_MINUTES);
                        } else {
                            (void)app_actions_push(APP_ACTION_SHOW_CLOCK);
                        }
#else
                        (void)app_actions_push(APP_ACTION_SHOW_CLOCK);
#endif
                    }
                }
            }
        }

        app_action_t action;
        if (app_actions_pop(&action)) {
            if (action == APP_ACTION_SYSTEM_OFF) {
                /* Give the final DONE notification time to enter the SoftDevice
                 * TX queue, then wake only through the P0.09 coil or reset. */
                for (uint8_t i = 0u; i < 4u; ++i) {
                    ble_service_process();
                    board_delay_ms(25u);
                }
                board_enter_system_off();
            }

            bool success = false;
            datetime_t date_time;
            timekeeper_get(&date_time);
            board_led_set(BOARD_LED_EPD, true);
            switch (action) {
            case APP_ACTION_SHOW_CLOCK:
                success = renderer_show_clock(&date_time);
                if (success) {
                    displayed_clock = date_time;
                    displayed_clock_valid = true;
                    partial_count = 0u;
                }
                break;
            case APP_ACTION_SHOW_CALENDAR:
                success = renderer_show_calendar(&date_time);
                break;
            case APP_ACTION_CLOCK_MINUTE_UNIT:
                success = renderer_update_clock_partial(
                    &date_time, RENDER_CLOCK_PARTIAL_UNIT);
                if (!success) {
                    success = renderer_show_clock(&date_time);
                    partial_count = 0u;
                } else {
                    ++partial_count;
                }
                if (success) {
                    displayed_clock = date_time;
                    displayed_clock_valid = true;
                }
                break;
            case APP_ACTION_CLOCK_MINUTES:
                success = renderer_update_clock_partial(
                    &date_time, RENDER_CLOCK_PARTIAL_MINUTES);
                if (!success) {
                    success = renderer_show_clock(&date_time);
                    partial_count = 0u;
                } else {
                    ++partial_count;
                }
                if (success) {
                    displayed_clock = date_time;
                    displayed_clock_valid = true;
                }
                break;
            default:
                break;
            }
            board_led_set(BOARD_LED_EPD, false);
            if (success) {
                if ((action == APP_ACTION_SHOW_CLOCK) ||
                    (action == APP_ACTION_CLOCK_MINUTE_UNIT) ||
                    (action == APP_ACTION_CLOCK_MINUTES)) {
                    current_view = APP_ACTION_SHOW_CLOCK;
                    elapsed_clock_minutes = 0u;
                } else {
                    current_view = action;
                    displayed_clock_valid = false;
                }
            }
            protocol_report_display_result(success);
        }

        protocol_process_async();
        ble_service_process();
        board_idle();
    }
}
