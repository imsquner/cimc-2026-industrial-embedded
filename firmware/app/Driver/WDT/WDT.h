/* 独立看门狗接口 */

#ifndef __WDT_H__
#define __WDT_H__

#include "gd32f4xx.h"

void wdt_init(void);
void wdt_feed(void);

#endif
