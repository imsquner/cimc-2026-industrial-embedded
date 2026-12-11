/* RTC 驱动接口 */

#ifndef __RTC_H__
#define __RTC_H__

#include "gd32f4xx.h"

void RTC_Init(void);
void rtcSetupSelf(int year, int month, int day, int hour, int min, int sec);
void rtcShowTime(void);

uint32_t dec2hex(int num);
uint32_t hex2dec(uint32_t hex);

#endif
