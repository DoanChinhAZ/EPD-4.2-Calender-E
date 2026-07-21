#include "board.h"
#include <stddef.h>
#include <assert.h>

#define LOG_CAPACITY 70000u

typedef struct {
    bool data;
    uint8_t byte;
} spi_log_item_t;

static bool pins[32];
static spi_log_item_t log_items[LOG_CAPACITY];
static size_t log_count;
static bool bus_enabled;
static bool leds[3];

void fake_board_reset_log(void) { log_count = 0u; }
size_t fake_board_log_count(void) { return log_count; }
bool fake_board_log_data(size_t index) { return log_items[index].data; }
uint8_t fake_board_log_byte(size_t index) { return log_items[index].byte; }

void board_init(void) { bus_enabled = false; }
void board_startup_animation(void) {}
void board_wakeup_monitor_init(void) {}
bool board_take_wakeup_event(void) { return false; }
void board_epd_bus_enable(void) { bus_enabled = true; }
void board_epd_bus_disable(void) { bus_enabled = false; }
bool fake_board_bus_enabled(void) { return bus_enabled; }
void board_led_set(board_led_id_t led, bool on) { if ((unsigned)led < 3u) leds[led] = on; }
void board_led_all_off(void) { leds[0] = leds[1] = leds[2] = false; }
void board_command_pulse(void) {}
void board_pin_write(uint32_t pin, bool high) { if (pin < 32u) pins[pin] = high; }
bool board_pin_read(uint32_t pin)
{
    if (pin == PIN_EPD_BUSY) return true;
    return (pin < 32u) ? pins[pin] : false;
}
uint8_t board_spi_transfer(uint8_t byte)
{
    assert(bus_enabled);
    if (log_count < LOG_CAPACITY) {
        log_items[log_count].data = pins[PIN_EPD_DC];
        log_items[log_count].byte = byte;
        ++log_count;
    }
    return 0u;
}
void board_delay_ms(uint32_t ms) { (void)ms; }
void board_idle(void) {}
void board_enter_system_off(void) {}
void board_reset(void) {}
