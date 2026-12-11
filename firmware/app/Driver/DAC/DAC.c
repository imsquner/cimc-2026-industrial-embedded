/* DAC0 输出驱动 */

#include "HeaderFiles.h"

/* 初始化PA4上的DAC0输出 */
void dac_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_DAC);

    gpio_mode_set(GPIOA, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_4);

    dac_deinit(DAC0);
    dac_trigger_source_config(DAC0, DAC_OUT0, DAC_TRIGGER_SOFTWARE);
    dac_trigger_enable(DAC0, DAC_OUT0);
    dac_wave_mode_config(DAC0, DAC_OUT0, DAC_WAVE_DISABLE);
    dac_output_buffer_enable(DAC0, DAC_OUT0);
    dac_enable(DAC0, DAC_OUT0);
}

/* 设置DAC输出电压，范围 0-3.3*/
void DAC_SetV(float v)
{
    if (v < 0.0f) v = 0.0f;
    if (v > 3.3f) v = 3.3f;

    uint16_t dac_val = (uint16_t)((v / 3.3f) * 4095.0f);
    dac_data_set(DAC0, DAC_OUT0, DAC_ALIGN_12B_R, dac_val);
    dac_software_trigger_enable(DAC0, DAC_OUT0);
}
