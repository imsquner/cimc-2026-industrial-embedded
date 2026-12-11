/* 按键输入驱动接口 */

#ifndef __KEY_H
#define __KEY_H

#include "HeaderFiles.h"

/* 按键引脚定义 */
#define KEY1_PIN        GPIO_PIN_2
#define KEY2_PIN        GPIO_PIN_3
#define KEY3_PIN        GPIO_PIN_4
#define KEY4_PIN        GPIO_PIN_5
#define KEY5_PIN        GPIO_PIN_6
#define KEY6_PIN        GPIO_PIN_13

#define KEY_PORT        GPIOE
#define KEY_CLK         RCU_GPIOE

void KEY_Init(void);
uint8_t KEY_Stat(uint32_t port, uint16_t pin);

#endif
