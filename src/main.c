#include <stdbool.h>
#include <stdint.h>

#include "nrf.h"

#include "nrfx_gpiote.h"
#include "gpiote_utils.h"

#include "app_timer_utils.h"
#include "interrupts.h"

#include "leds_switch.h"
#include "nrfx_pwm_utils.h"

#include "hsv.h"

#include "my_logs.h"                      
#include "nrf_log.h"

#include "nvmc_utils.h"

#include "cli_utils.h"

#include "app_usbd.h"

#include "global_state.h"

#include "colors_db.h"

void global_init() {
    // logs initialization
    logs_init();
    NRF_LOG_INFO("Main function started");
    process_front_and_usb();

    // timers initializetion
    init_app_timer_and_lfck();
    create_debounce_timer();
    create_double_click_timer();
    create_tick_timer();

    // gpiote initialization
    init_gpiote_and_sw1_and_enable_event();
    
    // nrfx pwm initialization
    init_nrfx_pwm();

    // cdc acm port initialization
    #if ESTC_USB_CLI_ENABLED
        cli_init();
    #endif

    // color database initialization
    colors_db_init();

}

int main(void)
{
    global_init();

    if (load_color_from_flash(&g_hue, &g_sat, &g_val)) {
        NRF_LOG_INFO("Colors loaded succesfully! h = %d, s = %d, v = %d. \n", g_hue, g_sat, g_val);
    } else {
        NRF_LOG_INFO("No colors to load. \n");
    }

    int current_brightness = 0; 

    // hsv color initialization
    set_led_color_hsv(g_hue, g_sat, g_val);
    int cur_mode = 0;
    int led1_blink_dir = 1;
    int led1_blink_speed = 0;

    int s_dir = -1;
    int v_dir = -1;

    while (true)
    {
        while (app_usbd_event_queue_process()){}

        bool double_clicked = false;

        if (button_double_clicked) {

            button_double_clicked = false;
            double_clicked = true;
            cur_mode++;
            cur_mode %= 4;
            set_led1_duty(0);
            
            NRF_LOG_INFO("Button double clicked enter:\n \tcurrent mode: %d, current colors: h = %d, s = %d, v = %d\n", cur_mode,
                 g_hue, g_sat, g_val);


            switch (cur_mode) {
                case 0: // no input
                    led1_blink_speed = 0;
                    save_color_to_flash(g_hue, g_sat, g_val);
                    NRF_LOG_INFO("Colors saved succesfuly in addres = 0x%X!\n", (uint32_t)APP_DATA_START_ADDR);
                    break;
                case 1: // h selection
                    led1_blink_speed = 12;
                    break;
                case 2: // s selection
                    led1_blink_speed = 25;
                    break;
                case 3: // v selection
                    set_led1_duty(255);
                    led1_blink_speed = 0;
                    break;
            }
        }

        tick_enable((button_pressed && cur_mode != 0) || led1_blink_speed > 0);

        if (g_tick) {
            g_tick = false;

            if (!double_clicked && button_pressed) {
                switch (cur_mode) {
                    case 1: // h selection
                        g_hue++;
                        g_hue %= 360;
                        break;
                    case 2: // s selection
                        g_sat += s_dir;
                        if (g_sat <= 0 || g_sat >= 100) {
                            s_dir *= -1;
                        }
                        break;
                    case 3: // v selection
                        g_val += v_dir;
                        if (g_val <= 0 || g_val >= 100) {
                            v_dir *= -1;
                        }
                        break;
                }
                set_led_color_hsv(g_hue, g_sat, g_val);
            }

            if (led1_blink_speed > 0) {
                current_brightness += (led1_blink_dir * led1_blink_speed);

                if (current_brightness >= 255) {
                    current_brightness = 255;
                    led1_blink_dir = -1;
                } else if (current_brightness <= 0) {
                    current_brightness = 0;
                    led1_blink_dir = 1;
                }
                set_led1_duty(current_brightness);
            }
        }
        process_front_and_usb();

        __WFE();
    }
}
