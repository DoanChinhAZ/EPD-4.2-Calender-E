#include "epd42.h"
#include "renderer.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

void fake_board_reset_log(void);
size_t fake_board_log_count(void);
bool fake_board_log_data(size_t index);
uint8_t fake_board_log_byte(size_t index);

static size_t find_command(uint8_t command, size_t start)
{
    for (size_t i = start; i < fake_board_log_count(); ++i) {
        if (!fake_board_log_data(i) && fake_board_log_byte(i) == command) return i;
    }
    return (size_t)-1;
}

int main(void)
{
    renderer_set_language(APP_LANGUAGE_VI);
    renderer_set_ble_connected(false);
    fake_board_reset_log();
    assert(renderer_show_standby());
    assert(find_command(0x12u, 0u) != (size_t)-1);

    const datetime_t dt = {2025u, 1u, 29u, 4u, 48u, 0u, 3u, 28};
    fake_board_reset_log();
    assert(renderer_show_clock(&dt));
    assert(find_command(0x12u, 0u) != (size_t)-1);

    fake_board_reset_log();
    assert(renderer_update_clock_partial(&dt, RENDER_CLOCK_PARTIAL_UNIT));
    assert(find_command(0x91u, 0u) != (size_t)-1);
    assert(find_command(0x90u, 0u) != (size_t)-1);
    puts("renderer tests passed");
    return 0;
}
