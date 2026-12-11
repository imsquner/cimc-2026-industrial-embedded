/* LED 指示灯驱动接口 */

#ifndef __LED_H__
#define __LED_H__

#include "HeaderFiles.h"

void led_init(void);
void ledDisp(uint8_t *state);

#endif
