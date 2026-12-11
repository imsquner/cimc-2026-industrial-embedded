#include "HeaderFiles.h"

void adcPortInit(void)
{
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_ADC0);

    gpio_mode_set(GPIOC, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_0 | GPIO_PIN_1);

    adc_clock_config(ADC_ADCCK_PCLK2_DIV8);
    adc_deinit();
    adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, ENABLE);
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);
    adc_channel_length_config(ADC0, ADC_ROUTINE_CHANNEL, 1);
    adc_routine_channel_config(ADC0, 0, ADC_CHANNEL_10, ADC_SAMPLETIME_56);

    adc_external_trigger_config(ADC0, ADC_ROUTINE_CHANNEL, ENABLE);
    adc_external_trigger_config(ADC0, ADC_ROUTINE_CHANNEL, DISABLE);

    adc_enable(ADC0);
    delay_1ms(1);
    adc_calibration_enable(ADC0);
}

float adcReadVoltage(void)
{
    adc_software_trigger_enable(ADC0, ADC_ROUTINE_CHANNEL);
    while (SET != adc_flag_get(ADC0, ADC_FLAG_EOC));
    adc_flag_clear(ADC0, ADC_FLAG_EOC);
    uint16_t val = ADC_RDATA(ADC0);
    return (float)val * 3.3f / 4095.0f;
}

float adcReadChannel1(void)
{
    adc_routine_channel_config(ADC0, 0, ADC_CHANNEL_11, ADC_SAMPLETIME_56);
    delay_1ms(1);
    adc_software_trigger_enable(ADC0, ADC_ROUTINE_CHANNEL);
    while (SET != adc_flag_get(ADC0, ADC_FLAG_EOC));
    adc_flag_clear(ADC0, ADC_FLAG_EOC);
    uint16_t val = ADC_RDATA(ADC0);
    adc_routine_channel_config(ADC0, 0, ADC_CHANNEL_10, ADC_SAMPLETIME_56);
    delay_1ms(1);
    return (float)val * 3.3f / 4095.0f;
}
