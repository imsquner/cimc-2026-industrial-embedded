/* LED 指示灯驱动 */

#include "HeaderFiles.h"

#define LED1_GPIO_PORT  GPIOC
#define LED1_GPIO_PIN   GPIO_PIN_4
#define LED2_GPIO_PORT  GPIOC
#define LED2_GPIO_PIN   GPIO_PIN_5

uint8_t ledBuf[2] = {0};

/* 初始化 LED GPIO：PC4、PC5 推挽输出 */
void led_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOC);
    gpio_mode_set(LED1_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE,
                  LED1_GPIO_PIN | LED2_GPIO_PIN);
    gpio_output_options_set(LED1_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ,
                            LED1_GPIO_PIN | LED2_GPIO_PIN);
    gpio_bit_reset(LED1_GPIO_PORT, LED1_GPIO_PIN | LED2_GPIO_PIN);
}

/* 更新 LED 状态：state[0]=LED1，state[1]=LED2，非 0 点亮 */
void ledDisp(uint8_t *state)
{
    if (state[0])
        gpio_bit_set(LED1_GPIO_PORT, LED1_GPIO_PIN);
    else
        gpio_bit_reset(LED1_GPIO_PORT, LED1_GPIO_PIN);

    if (state[1])
        gpio_bit_set(LED2_GPIO_PORT, LED2_GPIO_PIN);
    else
        gpio_bit_reset(LED2_GPIO_PORT, LED2_GPIO_PIN);
}
