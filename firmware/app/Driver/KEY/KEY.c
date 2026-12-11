/* 按键输入驱动 */

#include "HeaderFiles.h"

#define KEY_CLK RCU_GPIOE
#define KEY_PORT GPIOE
#define KEY1_PIN GPIO_PIN_2
#define KEY2_PIN GPIO_PIN_3
#define KEY3_PIN GPIO_PIN_4
#define KEY4_PIN GPIO_PIN_5

/* 初始化按键 GPIO：PE2~PE6、PC13 上拉输入 */
void KEY_Init(void)
{
    /* KEY1~KEY5：PE2~PE6 */
    rcu_periph_clock_enable(RCU_GPIOE);
    gpio_mode_set(GPIOE, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP,
                  GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6);

    /* KEY6：PC13 */
    rcu_periph_clock_enable(RCU_GPIOC);
    gpio_mode_set(GPIOC, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP, GPIO_PIN_13);
}

/* 读取按键状态，带 10ms 消抖：1=按下，0=松开 */
uint8_t KEY_Stat(uint32_t port, uint16_t pin)
{
    if (RESET == gpio_input_bit_get(port, pin)) {
        delay_1ms(10);
        if (RESET == gpio_input_bit_get(port, pin)) {
            return 1;
        }
    }
    return 0;
}
