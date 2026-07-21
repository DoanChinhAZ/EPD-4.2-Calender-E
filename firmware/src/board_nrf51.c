#include "board.h"
#include "app_config.h"
#include "nrf.h"
#include "nrf_nvic.h"
#include "nrf_soc.h"

static bool epd_bus_enabled;
static volatile bool wakeup_event;

static void configure_output(uint32_t pin)
{
    NRF_GPIO->PIN_CNF[pin] =
        (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos) |
        (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos) |
        (GPIO_PIN_CNF_PULL_Disabled << GPIO_PIN_CNF_PULL_Pos) |
        (GPIO_PIN_CNF_DRIVE_S0S1 << GPIO_PIN_CNF_DRIVE_Pos) |
        (GPIO_PIN_CNF_SENSE_Disabled << GPIO_PIN_CNF_SENSE_Pos);
}

static void configure_input(uint32_t pin)
{
    NRF_GPIO->PIN_CNF[pin] =
        (GPIO_PIN_CNF_DIR_Input << GPIO_PIN_CNF_DIR_Pos) |
        (GPIO_PIN_CNF_INPUT_Connect << GPIO_PIN_CNF_INPUT_Pos) |
        (GPIO_PIN_CNF_PULL_Disabled << GPIO_PIN_CNF_PULL_Pos) |
        (GPIO_PIN_CNF_DRIVE_S0S1 << GPIO_PIN_CNF_DRIVE_Pos) |
        (GPIO_PIN_CNF_SENSE_Disabled << GPIO_PIN_CNF_SENSE_Pos);
}

static void configure_wakeup_input(void)
{
    /* The ESL wake/coil line produces a HIGH pulse. GPIO SENSE can wake the
     * nRF51 from System OFF without keeping RTC or BLE alive. */
    NRF_GPIO->PIN_CNF[PIN_WAKEUP_COIL] =
        (GPIO_PIN_CNF_DIR_Input << GPIO_PIN_CNF_DIR_Pos) |
        (GPIO_PIN_CNF_INPUT_Connect << GPIO_PIN_CNF_INPUT_Pos) |
        (GPIO_PIN_CNF_PULL_Pulldown << GPIO_PIN_CNF_PULL_Pos) |
        (GPIO_PIN_CNF_DRIVE_S0S1 << GPIO_PIN_CNF_DRIVE_Pos) |
        ((APP_WAKEUP_ACTIVE_HIGH ? GPIO_PIN_CNF_SENSE_High : GPIO_PIN_CNF_SENSE_Low) << GPIO_PIN_CNF_SENSE_Pos);
}

static void configure_disabled(uint32_t pin)
{
    NRF_GPIO->PIN_CNF[pin] =
        (GPIO_PIN_CNF_DIR_Input << GPIO_PIN_CNF_DIR_Pos) |
        (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos) |
        (GPIO_PIN_CNF_PULL_Disabled << GPIO_PIN_CNF_PULL_Pos) |
        (GPIO_PIN_CNF_DRIVE_S0S1 << GPIO_PIN_CNF_DRIVE_Pos) |
        (GPIO_PIN_CNF_SENSE_Disabled << GPIO_PIN_CNF_SENSE_Pos);
}

void board_pin_write(uint32_t pin, bool high)
{
    if (high) {
        NRF_GPIO->OUTSET = (1u << pin);
    } else {
        NRF_GPIO->OUTCLR = (1u << pin);
    }
}

bool board_pin_read(uint32_t pin)
{
    return ((NRF_GPIO->IN >> pin) & 1u) != 0u;
}

static uint32_t led_pin(board_led_id_t led)
{
    switch (led) {
    case BOARD_LED_OTA: return PIN_LED_OTA;
    case BOARD_LED_COMMAND: return PIN_LED_COMMAND;
    case BOARD_LED_EPD: return PIN_LED_EPD;
    default: return PIN_LED_COMMAND;
    }
}

void board_led_set(board_led_id_t led, bool on)
{
    /* All three LEDs on this ESL revision are active-low. */
    board_pin_write(led_pin(led), !on);
}

void board_led_all_off(void)
{
    board_led_set(BOARD_LED_OTA, false);
    board_led_set(BOARD_LED_COMMAND, false);
    board_led_set(BOARD_LED_EPD, false);
}

void board_led_pulse(board_led_id_t led, uint8_t brightness, uint16_t duration_ms)
{
    if ((brightness == 0u) || (duration_ms == 0u)) {
        board_led_set(led, false);
        return;
    }
    if (brightness > APP_LED_BRIGHTNESS_MAX) {
        brightness = APP_LED_BRIGHTNESS_MAX;
    }

    /* A short low-duty software pulse is preferable to holding the active-low
     * LED at full current for the complete EPD waveform. Ten-millisecond
     * periods keep the pulse soft while adding no permanent timer/IRQ cost. */
    const uint8_t period_ms = 10u;
    uint8_t on_ms = (uint8_t)(((uint16_t)brightness * period_ms) /
                              APP_LED_BRIGHTNESS_MAX);
    if (on_ms == 0u) on_ms = 1u;
    if (on_ms > period_ms) on_ms = period_ms;
    const uint8_t off_ms = (uint8_t)(period_ms - on_ms);
    uint16_t elapsed = 0u;
    while (elapsed < duration_ms) {
        board_led_set(led, true);
        board_delay_ms(on_ms);
        board_led_set(led, false);
        if (off_ms != 0u) board_delay_ms(off_ms);
        elapsed = (uint16_t)(elapsed + period_ms);
    }
    board_led_set(led, false);
}

void board_startup_animation(void)
{
    static const board_led_id_t pattern[3] = {
        BOARD_LED_OTA,
        BOARD_LED_COMMAND,
        BOARD_LED_EPD
    };

    /* A restrained two-pass signature instead of three full-bright sweeps. */
    for (uint8_t i = 0u; i < APP_STARTUP_ANIMATION_STEPS; ++i) {
        board_led_pulse(pattern[i % 3u], APP_LED_BRIGHTNESS_DEFAULT,
                        APP_STARTUP_ANIMATION_STEP_MS);
    }
    board_led_all_off();
}

void board_command_pulse(void)
{
    board_led_pulse(BOARD_LED_COMMAND, APP_LED_BRIGHTNESS_COMMAND,
                    APP_LED_PULSE_COMMAND_MS);
}

void board_epd_bus_enable(void)
{
    if (epd_bus_enabled) {
        return;
    }

#if PIN_EPD_EN < 32u
    configure_output(PIN_EPD_EN);
    board_pin_write(PIN_EPD_EN, true);
#endif

    configure_output(PIN_EPD_MOSI);
    configure_output(PIN_EPD_SCLK);
    configure_output(PIN_EPD_CS);
    configure_output(PIN_EPD_DC);
    configure_output(PIN_EPD_RST);
    configure_output(PIN_EPD_BS);
    configure_input(PIN_EPD_BUSY);

    board_pin_write(PIN_EPD_BS, false);
    board_pin_write(PIN_EPD_CS, true);
    board_pin_write(PIN_EPD_DC, false);
    board_pin_write(PIN_EPD_RST, true);
    board_pin_write(PIN_EPD_SCLK, false);
    board_pin_write(PIN_EPD_MOSI, false);

    NRF_SPI0->ENABLE = SPI_ENABLE_ENABLE_Disabled;
    NRF_SPI0->PSELSCK = PIN_EPD_SCLK;
    NRF_SPI0->PSELMOSI = PIN_EPD_MOSI;
    NRF_SPI0->PSELMISO = 0xFFFFFFFFu;
    NRF_SPI0->FREQUENCY = SPI_FREQUENCY_FREQUENCY_M4;
    NRF_SPI0->CONFIG =
        (SPI_CONFIG_ORDER_MsbFirst << SPI_CONFIG_ORDER_Pos) |
        (SPI_CONFIG_CPOL_ActiveHigh << SPI_CONFIG_CPOL_Pos) |
        (SPI_CONFIG_CPHA_Leading << SPI_CONFIG_CPHA_Pos);
    NRF_SPI0->ENABLE = SPI_ENABLE_ENABLE_Enabled;
    epd_bus_enabled = true;
}

void board_epd_bus_disable(void)
{
    NRF_SPI0->ENABLE = SPI_ENABLE_ENABLE_Disabled;

    board_pin_write(PIN_EPD_CS, false);
    board_pin_write(PIN_EPD_DC, false);
    board_pin_write(PIN_EPD_RST, false);
    board_pin_write(PIN_EPD_BS, false);
    board_pin_write(PIN_EPD_SCLK, false);
    board_pin_write(PIN_EPD_MOSI, false);

    configure_disabled(PIN_EPD_MOSI);
    configure_disabled(PIN_EPD_SCLK);
    configure_disabled(PIN_EPD_CS);
    configure_disabled(PIN_EPD_DC);
    configure_disabled(PIN_EPD_RST);
    configure_disabled(PIN_EPD_BUSY);
    configure_disabled(PIN_EPD_BS);

#if PIN_EPD_EN < 32u
    configure_output(PIN_EPD_EN);
    board_pin_write(PIN_EPD_EN, false);
#endif

    epd_bus_enabled = false;
}

void GPIOTE_IRQHandler(void)
{
    if (NRF_GPIOTE->EVENTS_IN[0] != 0u) {
        NRF_GPIOTE->EVENTS_IN[0] = 0u;
        (void)NRF_GPIOTE->EVENTS_IN[0];
        wakeup_event = true;
    }
}

void board_wakeup_monitor_init(void)
{
    wakeup_event = false;
    NRF_GPIOTE->CONFIG[0] =
        (GPIOTE_CONFIG_MODE_Event << GPIOTE_CONFIG_MODE_Pos) |
        (PIN_WAKEUP_COIL << GPIOTE_CONFIG_PSEL_Pos) |
        (GPIOTE_CONFIG_POLARITY_Toggle << GPIOTE_CONFIG_POLARITY_Pos);
    NRF_GPIOTE->EVENTS_IN[0] = 0u;
    NRF_GPIOTE->INTENSET = GPIOTE_INTENSET_IN0_Msk;
    (void)sd_nvic_SetPriority(GPIOTE_IRQn, 3u);
    (void)sd_nvic_ClearPendingIRQ(GPIOTE_IRQn);
    (void)sd_nvic_EnableIRQ(GPIOTE_IRQn);
}

bool board_take_wakeup_event(void)
{
    uint8_t nested = 0u;
    (void)sd_nvic_critical_region_enter(&nested);
    const bool event = wakeup_event;
    wakeup_event = false;
    (void)sd_nvic_critical_region_exit(nested);
    return event;
}

void board_init(void)
{
    configure_input(PIN_WAKEUP_COIL);
    wakeup_event = false;
    configure_output(PIN_LED_OTA);
    configure_output(PIN_LED_COMMAND);
    configure_output(PIN_LED_EPD);
    board_led_all_off();
    epd_bus_enabled = false;
    board_epd_bus_disable();
}

uint8_t board_spi_transfer(uint8_t byte)
{
    if (!epd_bus_enabled) {
        return 0u;
    }
    NRF_SPI0->EVENTS_READY = 0u;
    NRF_SPI0->TXD = byte;
    while (NRF_SPI0->EVENTS_READY == 0u) {
        /* One SPI byte only; SoftDevice interrupts remain enabled. */
    }
    return (uint8_t)NRF_SPI0->RXD;
}

void board_delay_ms(uint32_t milliseconds)
{
    while (milliseconds-- != 0u) {
        for (volatile uint32_t i = 0u; i < 3900u; ++i) {
            __NOP();
        }
    }
}

void board_idle(void)
{
    (void)sd_app_evt_wait();
}

void board_enter_system_off(void)
{
    board_epd_bus_disable();
    board_led_all_off();
    NRF_GPIOTE->INTENCLR = GPIOTE_INTENCLR_IN0_Msk;
    NRF_GPIOTE->CONFIG[0] = 0u;
    (void)sd_nvic_DisableIRQ(GPIOTE_IRQn);
    configure_wakeup_input();
    (void)sd_power_system_off();
    for (;;) {
        __WFE();
    }
}

void board_reset(void)
{
    (void)sd_nvic_SystemReset();
    for (;;) {
        __NOP();
    }
}
