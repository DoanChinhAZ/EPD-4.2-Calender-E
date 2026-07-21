#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Exact board label mapping: 0A 0B 0C 0D 0E 0F 10.
 * P0.09 is the ESL wakeup/coil input, not an EPD power-enable output.
 */
#define PIN_WAKEUP_COIL  9u
#define PIN_EPD_MOSI    10u
#define PIN_EPD_SCLK    11u
#define PIN_EPD_CS      12u
#define PIN_EPD_DC      13u
#define PIN_EPD_RST     14u
#define PIN_EPD_BUSY    15u
#define PIN_EPD_BS      16u
#define PIN_LED_OTA      3u
#define PIN_LED_COMMAND  4u
#define PIN_LED_EPD      5u

#define PIN_UNUSED      0xFFu
#ifndef PIN_EPD_EN
#define PIN_EPD_EN      PIN_UNUSED
#endif

typedef enum {
    BOARD_LED_OTA = 0,
    BOARD_LED_COMMAND,
    BOARD_LED_EPD
} board_led_id_t;

void board_init(void);
void board_startup_animation(void);
void board_wakeup_monitor_init(void);
bool board_take_wakeup_event(void);
void board_epd_bus_enable(void);
void board_epd_bus_disable(void);
void board_led_set(board_led_id_t led, bool on);
void board_led_pulse(board_led_id_t led, uint8_t brightness, uint16_t duration_ms);
void board_led_all_off(void);
void board_command_pulse(void);
void board_pin_write(uint32_t pin, bool high);
bool board_pin_read(uint32_t pin);
uint8_t board_spi_transfer(uint8_t byte);
void board_delay_ms(uint32_t ms);
void board_idle(void);
void board_enter_system_off(void);
void board_reset(void);
