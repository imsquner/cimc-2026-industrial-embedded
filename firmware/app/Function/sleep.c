#include "HeaderFiles.h"

/* Ë¯ÃßÄ£Ê½ */
void enter_sleep_mode_task(void)
{
    OLED_ShowString(0, 0, (u8*)"2026580972      ", 16);
    OLED_ShowString(0, 16, (u8*)"IDLE            ", 16);
    OLED_Refresh();

    gpio_bit_reset(GPIOC, GPIO_PIN_4);
    gpio_bit_reset(GPIOC, GPIO_PIN_5);

    rcu_periph_clock_enable(RCU_SYSCFG);
    syscfg_exti_line_config(EXTI_SOURCE_GPIOE, EXTI_SOURCE_PIN2);
    exti_init(EXTI_2, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_interrupt_flag_clear(EXTI_2);
    nvic_irq_enable(EXTI2_IRQn, 0U, 0U);

    rcu_periph_clock_enable(RCU_PMU);

    printf("entering sleep mode...\r\n");
    delay_1ms(10);

    wdt_feed();

    pmu_to_deepsleepmode(PMU_LDO_NORMAL, PMU_LOWDRIVER_DISABLE, WFI_CMD);

    SystemInit();
    systick_config();
    adcPortInit();

    nvic_irq_disable(EXTI2_IRQn);

    printf("Wake Up OK\r\n");
    OLED_ShowString(0, 0, (u8*)"2026580972      ", 16);
    OLED_Refresh();
    delay_1ms(1500);
    OLED_ShowString(0, 16, (u8*)"IDLE            ", 16);
    OLED_Refresh();
}



/* PE2»½ÐÑÖÐ¶Ï */
void EXTI2_IRQHandler(void)
{
    if (RESET != exti_interrupt_flag_get(EXTI_2)) {
        exti_interrupt_flag_clear(EXTI_2);
    }
}


/* ´®¿Ú»½ÐÑ */
void enter_sleep_uart(void)
{
    rcu_periph_clock_enable(RCU_PMU);

    printf("entering sleep (UART wakeup)...\r\n");
    delay_1ms(10);

    wdt_feed();

    pmu_to_sleepmode(WFI_CMD);

    printf("Wake Up (UART)\r\n");
}



/* RTC´ý»ú»½ÐÑ */
void enter_standby_rtc(uint32_t seconds)
{
    if (seconds == 0) return;

    rtc_parameter_struct now;
    rtc_current_time_get(&now);

    uint32_t cur_hour   = hex2dec(now.hour);
    uint32_t cur_minute = hex2dec(now.minute);
    uint32_t cur_second = hex2dec(now.second);
    uint32_t cur_day    = hex2dec(now.date);

    uint32_t total = cur_hour * 3600 + cur_minute * 60 + cur_second + seconds;

    uint32_t new_day  = cur_day + total / 86400;
    uint32_t remainder = total % 86400;
    uint32_t new_hour   = remainder / 3600;
    uint32_t new_minute = (remainder % 3600) / 60;
    uint32_t new_second = remainder % 60;

    rcu_periph_clock_enable(RCU_PMU);
    pmu_backup_write_enable();

    rtc_alarm_disable(RTC_ALARM0);

    rtc_alarm_struct alarm_cfg;
    alarm_cfg.alarm_mask  = 0;
    alarm_cfg.weekday_or_date = RTC_ALARM_DATE_SELECTED;
    alarm_cfg.am_pm       = RTC_AM;
    alarm_cfg.alarm_day   = dec2hex(new_day);
    alarm_cfg.alarm_hour  = dec2hex(new_hour);
    alarm_cfg.alarm_minute = dec2hex(new_minute);
    alarm_cfg.alarm_second = dec2hex(new_second);

    rtc_alarm_config(RTC_ALARM0, &alarm_cfg);
    rtc_interrupt_enable(RTC_INT_ALARM0);
    rtc_alarm_enable(RTC_ALARM0);
    rtc_flag_clear(RTC_FLAG_ALRM0);

    pmu_flag_clear(PMU_FLAG_RESET_STANDBY);

    printf("entering standby, wake after %lu seconds...\r\n", seconds);
    delay_1ms(10);

    pmu_to_standbymode();

    while (1);
}
