#include "gpiote_utils.h"
#include "nrfx_gpiote.h"
#include "interrupts.h"
#include "leds_switch.h"

void init_gpiote_and_sw1_and_enable_event(void)
{
    nrfx_gpiote_init();

    nrfx_gpiote_in_config_t config = NRFX_GPIOTE_CONFIG_IN_SENSE_TOGGLE(true);
    config.pull = NRF_GPIO_PIN_PULLUP;

    nrfx_gpiote_in_init(SWITCH1_PIN, &config, switch1_handler);
    nrfx_gpiote_in_event_enable(SWITCH1_PIN, true);
}