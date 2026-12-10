#ifndef APP_TIMER_UTILS_H
#define APP_TIMER_UTILS_H

#include <stdbool.h>

#define TICK_PERIOD_MS 30

extern volatile bool g_tick;

void init_app_timer_and_lfck(void);

void create_tick_timer(void);

void tick_enable(bool enable);

#endif
