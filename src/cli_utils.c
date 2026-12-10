#include "cli_utils.h"
#include "app_usbd_cdc_acm.h"
#include "nrf_log.h"

#include "nrfx_pwm_utils.h"

#include "global_state.h"

#include "nvmc_utils.h"

#include "hsv.h"

#include "colors_db.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#define READ_SIZE 1

static char m_rx_buffer[READ_SIZE];

#define CMD_BUFFER_SIZE 128

static char m_cmd_buffer[CMD_BUFFER_SIZE];
static uint32_t m_cmd_len = 0;  

#define CLI_CDC_ACM_COMM_INTERFACE  2
#define CLI_CDC_ACM_COMM_EPIN       NRF_DRV_USBD_EPIN3

#define CLI_CDC_ACM_DATA_INTERFACE  3
#define CLI_CDC_ACM_DATA_EPIN       NRF_DRV_USBD_EPIN4
#define CLI_CDC_ACM_DATA_EPOUT      NRF_DRV_USBD_EPOUT4

static void usb_ev_handler(app_usbd_class_inst_t const * p_inst,
                           app_usbd_cdc_acm_user_event_t event);

APP_USBD_CDC_ACM_GLOBAL_DEF(usb_cdc_acm,
                            usb_ev_handler,
                            CLI_CDC_ACM_COMM_INTERFACE,
                            CLI_CDC_ACM_DATA_INTERFACE,
                            CLI_CDC_ACM_COMM_EPIN,
                            CLI_CDC_ACM_DATA_EPIN,
                            CLI_CDC_ACM_DATA_EPOUT,
                            APP_USBD_CDC_COMM_PROTOCOL_NONE);


void cli_init(void) {
    app_usbd_class_inst_t const * class_inst = app_usbd_cdc_acm_class_inst_get(&usb_cdc_acm);
    ret_code_t ret = app_usbd_class_append(class_inst);
    APP_ERROR_CHECK(ret);
}

static void cli_send_string(const char *str) {
    app_usbd_cdc_acm_write(&usb_cdc_acm, str, strlen(str));
}

static bool parse_and_validate(const char *str, int min, int max, int *result) {
    if (str == NULL) return false;
    
    char *endptr;
    long val = strtol(str, &endptr, 10); 

    if (*endptr != '\0' || val < min || val > max) {
        return false;
    }
    
    *result = (int)val;
    return true;
}

static void send_colors_error(int result) {
    switch (result) {
        case COLORS_BAD_NAME:
            cli_send_string("Error: bad name (1-15 chars: letters, digits, _ or -)\r\n");
            break;
        case COLORS_EXISTS:
            cli_send_string("Error: color with this name already exists\r\n");
            break;
        case COLORS_FULL:
            cli_send_string("Error: no free space, max 10 colors\r\n");
            break;
        case COLORS_NOT_FOUND:
            cli_send_string("Error: no color with this name\r\n");
            break;
    }
}

static void parse_cli_comand(char *string) {

    if (string[0] == '\0') return;

    char *cmd = strtok(string, " ");
    if (cmd == NULL) return;

    if (strcmp(cmd, "help") == 0) {
        cli_send_string("Supported commands:\r\n"
                    "RGB <red> <green> <blue>\r\n"
                    "HSV <hue> <saturation> <value>\r\n"
                    "add_rgb_color <r> <g> <b> <color_name>\r\n"
                    "add_hsv_color <h> <s> <v> <color_name>\r\n"
                    "add_current_color <color_name>\r\n"
                    "del_color <color_name>\r\n"
                    "apply_color <color_name>\r\n"
                    "list_colors\r\n");
    } 
    else if (strcmp(cmd, "RGB") == 0) {
        char *r_str = strtok(NULL, " ");
        char *g_str = strtok(NULL, " ");
        char *b_str = strtok(NULL, " ");
        
        int r, g, b;

        if (parse_and_validate(r_str, 0, 255, &r) &&
            parse_and_validate(g_str, 0, 255, &g) && 
            parse_and_validate(b_str, 0, 255, &b)) {
            
            rgb_to_hsv(r, g, b, &g_hue, &g_sat, &g_val);
            set_led_color_rgb(r, g, b);
            
            save_color_to_flash(g_hue, g_sat, g_val);
            
            char response[64];
            snprintf(response, sizeof(response), "Color set to R=%d G=%d B=%d\r\n", r, g, b);
            cli_send_string(response);
        } else {
            cli_send_string("Error: wrong RGB values. Range is 0-255\r\n");
        }
    }
    else if (strcmp(cmd, "HSV") == 0) {
        char *h_str = strtok(NULL, " ");
        char *s_str = strtok(NULL, " ");
        char *v_str = strtok(NULL, " ");
        
        int h, s, v;
    
        if (parse_and_validate(h_str, 0, 360, &h) &&
            parse_and_validate(s_str, 0, 100, &s) &&
            parse_and_validate(v_str, 0, 100, &v)) {
            
            g_hue = h;
            g_sat = s;
            g_val = v;
            set_led_color_hsv(h, s, v);
            
            save_color_to_flash(g_hue, g_sat, g_val);
            
            char response[64];
            snprintf(response, sizeof(response), "Color set to H=%d S=%d V=%d\r\n", h, s, v);
            cli_send_string(response);
        } else {
            cli_send_string("Error: Invalid HSV values. Hue: 0-360, S/V: 0-100\r\n");
        }
    }
    else if (strcmp(cmd, "add_rgb_color") == 0) {
        char *r_str = strtok(NULL, " ");
        char *g_str = strtok(NULL, " ");
        char *b_str = strtok(NULL, " ");
        char *name = strtok(NULL, " ");

        int r, g, b;

        if (name != NULL &&
            parse_and_validate(r_str, 0, 255, &r) &&
            parse_and_validate(g_str, 0, 255, &g) &&
            parse_and_validate(b_str, 0, 255, &b)) {

            int result = colors_db_add(name, r, g, b);
            if (result == COLORS_OK) {
                cli_send_string("Color saved\r\n");
            } else {
                send_colors_error(result);
            }
        } else {
            cli_send_string("Error: add_rgb_color <r 0-255> <g 0-255> <b 0-255> <color_name>\r\n");
        }
    }
    else if (strcmp(cmd, "add_hsv_color") == 0) {
        char *h_str = strtok(NULL, " ");
        char *s_str = strtok(NULL, " ");
        char *v_str = strtok(NULL, " ");
        char *name = strtok(NULL, " ");

        int h, s, v;

        if (name != NULL &&
            parse_and_validate(h_str, 0, 360, &h) &&
            parse_and_validate(s_str, 0, 100, &s) &&
            parse_and_validate(v_str, 0, 100, &v)) {

            uint8_t r, g, b;
            hsv_to_rgb(h, s, v, &r, &g, &b);

            int result = colors_db_add(name, r, g, b);
            if (result == COLORS_OK) {
                cli_send_string("Color saved\r\n");
            } else {
                send_colors_error(result);
            }
        } else {
            cli_send_string("Error: add_hsv_color <h 0-360> <s 0-100> <v 0-100> <color_name>\r\n");
        }
    }
    else if (strcmp(cmd, "add_current_color") == 0) {
        char *name = strtok(NULL, " ");

        if (name != NULL) {
            uint8_t r, g, b;
            hsv_to_rgb(g_hue, g_sat, g_val, &r, &g, &b);

            int result = colors_db_add(name, r, g, b);
            if (result == COLORS_OK) {
                cli_send_string("Color saved\r\n");
            } else {
                send_colors_error(result);
            }
        } else {
            cli_send_string("Error: add_current_color <color_name>\r\n");
        }
    }
    else if (strcmp(cmd, "del_color") == 0) {
        char *name = strtok(NULL, " ");

        if (name != NULL) {
            int result = colors_db_del(name);
            if (result == COLORS_OK) {
                cli_send_string("Color deleted\r\n");
            } else {
                send_colors_error(result);
            }
        } else {
            cli_send_string("Error: del_color <color_name>\r\n");
        }
    }
    else if (strcmp(cmd, "apply_color") == 0) {
        char *name = strtok(NULL, " ");

        if (name != NULL) {
            const saved_color_t *c = colors_db_find(name);

            if (c != NULL) {
                rgb_to_hsv(c->r, c->g, c->b, &g_hue, &g_sat, &g_val);
                set_led_color_rgb(c->r, c->g, c->b);

                save_color_to_flash(g_hue, g_sat, g_val);

                cli_send_string("Color applied\r\n");
            } else {
                send_colors_error(COLORS_NOT_FOUND);
            }
        } else {
            cli_send_string("Error: apply_color <color_name>\r\n");
        }
    }
    else if (strcmp(cmd, "list_colors") == 0) {
        if (g_colors.count == 0) {
            cli_send_string("No saved colors\r\n");
        } else {
            static char list[512];
            int len = snprintf(list, sizeof(list), "Saved colors: %d\r\n", (int)g_colors.count);

            for (uint32_t i = 0; i < g_colors.count; i++) {
                saved_color_t *c = &g_colors.colors[i];
                len += snprintf(list + len, sizeof(list) - len, "%d. %s R=%d G=%d B=%d\r\n",
                                (int)(i + 1), c->name, c->r, c->g, c->b);
            }
            cli_send_string(list);
        }
    }
    else {
        cli_send_string("Unknown command\r\n");
    }
}

static void usb_ev_handler(app_usbd_class_inst_t const * p_inst,
                           app_usbd_cdc_acm_user_event_t event) {
    switch (event) {
        case APP_USBD_CDC_ACM_USER_EVT_PORT_OPEN:
        {
            ret_code_t ret;
            ret = app_usbd_cdc_acm_read(&usb_cdc_acm, m_rx_buffer, READ_SIZE);
            UNUSED_VARIABLE(ret);
            break;
        }
        case APP_USBD_CDC_ACM_USER_EVT_PORT_CLOSE:
        {
            break;
        }
        case APP_USBD_CDC_ACM_USER_EVT_TX_DONE:
        {
            NRF_LOG_INFO("tx done");
            
            break;
        }
        case APP_USBD_CDC_ACM_USER_EVT_RX_DONE:
        {
            ret_code_t ret;

            do
            {
                char c = m_rx_buffer[0];
                size_t size = app_usbd_cdc_acm_rx_size(&usb_cdc_acm);
                NRF_LOG_INFO("rx size: %d", size);

                if (c == '\r' || c == '\n')
                {
                    ret = app_usbd_cdc_acm_write(&usb_cdc_acm, "\r\n", 2);

                    m_cmd_buffer[m_cmd_len] = '\0';

                    parse_cli_comand(m_cmd_buffer);

                    m_cmd_len = 0;
                }
                else if (c == '\b' || c == 0x7F)
                { 
                    if (m_cmd_len > 0) {
                        m_cmd_len--;
                        const char *erase_seq = "\b \b"; 
                        app_usbd_cdc_acm_write(&usb_cdc_acm, erase_seq, 3);
                    }
                } 
                else
                {
                    if (m_cmd_len < CMD_BUFFER_SIZE - 1) {
                        m_cmd_buffer[m_cmd_len++] = c;
                    }

                    ret = app_usbd_cdc_acm_write(&usb_cdc_acm,
                                                &c,
                                                READ_SIZE);
                }

                ret = app_usbd_cdc_acm_read(&usb_cdc_acm,
                                            m_rx_buffer,
                                            READ_SIZE);
            } while (ret == NRF_SUCCESS);
            break;
        }
    }
}


