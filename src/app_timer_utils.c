#include "app_timer_utils.h"
#include "app_timer.h"
#include "drv_rtc.h"
#include "nrf_drv_clock.h"
#include "app_error.h"  

APP_TIMER_DEF(m_tick_timer);

volatile bool g_tick = false;
static bool m_tick_running = false;

static void tick_handler(void * p_context)
{
    g_tick = true;
}

void create_tick_timer(void) {
    ret_code_t err = app_timer_create(&m_tick_timer, APP_TIMER_MODE_REPEATED, tick_handler);
    APP_ERROR_CHECK(err);
}

void tick_enable(bool enable) {
    if (enable == m_tick_running) {
        return;
    }
    m_tick_running = enable;

    if (enable) {
        g_tick = true;
        APP_ERROR_CHECK(app_timer_start(m_tick_timer, APP_TIMER_TICKS(TICK_PERIOD_MS), NULL));
    } else {
        APP_ERROR_CHECK(app_timer_stop(m_tick_timer));
        g_tick = false;
    }
}

void init_app_timer_and_lfck(void) {
    ret_code_t err = nrf_drv_clock_init();
    if (err != NRF_ERROR_MODULE_ALREADY_INITIALIZED) {
        APP_ERROR_CHECK(err);
    }
    nrf_drv_clock_lfclk_request(NULL);
    while (!nrf_drv_clock_lfclk_is_running()) {}
    app_timer_init();
}