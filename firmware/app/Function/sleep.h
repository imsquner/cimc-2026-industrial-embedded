#ifndef __SLEEP_H__
#define __SLEEP_H__

#include <stdint.h>

/* Ë¯Ãß½Ó¿Ú */

void enter_sleep_mode_task(void);

void enter_sleep_uart(void);

void enter_standby_rtc(uint32_t seconds);

#endif
