#include "HeaderFiles.h"

/* OLED 刷新 */
void task_display(void)
{
    static uint8_t led_state = 0u;
    static uint32_t last_led_tick = 0u;
    static uint8_t last_report_state = 0xFFu;
    uint32_t now = (uint32_t)getSysRunTime();

    if (now - last_led_tick >= 1000u) {
        last_led_tick = now;
        led_state = led_state ? 0u : 1u;
    }

    if (led_state)
        gpio_bit_set(GPIOC, GPIO_PIN_4);
    else
        gpio_bit_reset(GPIOC, GPIO_PIN_4);

    if (auto_report)
        gpio_bit_set(GPIOC, GPIO_PIN_5);
    else
        gpio_bit_reset(GPIOC, GPIO_PIN_5);

    if (last_report_state == auto_report) return;
    last_report_state = auto_report;

    OLED_ShowString(0, 0, (u8*)"2026580972      ", 16);
    if (auto_report)
        OLED_ShowString(0, 16, (u8*)"AutoSample      ", 16);
    else
        OLED_ShowString(0, 16, (u8*)"IDLE            ", 16);
    OLED_Refresh();
}



/* 采样处理 */
void task_sample(void)
{
    static uint32_t last_adc_tick = 0;
    static uint32_t last_store_tick = 0;
    uint32_t now = (uint32_t)getSysRunTime();

    static uint32_t last_report_tick = 0;
    static float raw_v = 0.0f;
    static float real_v = 0.0f;

    /* ADC 刷新 */
    if (now - last_adc_tick >= 200) {
        last_adc_tick = now;
        raw_v  = adcReadVoltage();
        real_v = raw_v * sysCfg.ratio;
        mb_ctx.regs[MODBUS_REG_VOLTAGE] = (uint16_t)(real_v * 100);
        mb_ctx.regs[MODBUS_REG_ADC_RAW] = (uint16_t)(raw_v * 1000);
    }

    /* 自动上报 */
    if (auto_report && now - last_report_tick >= report_interval * 1000) {
        last_report_tick = now;
        extern void cmd_report_send(void);
        cmd_report_send();
    }

    /* 告警 */
    {
        static int over_cnt = 0;
        static int alarmed  = 0;
        if (real_v > sysCfg.limit) {
            if (over_cnt < 3) over_cnt++;
            if (over_cnt >= 3 && !alarmed) {
                alarmed = 1;
                alarm_add(0, sysCfg.limit, real_v);
                if (alarm_mode != 0) {
                    char alarm_str[80];
                    snprintf(alarm_str, sizeof(alarm_str),
                        "20%02d-%02d-%02d %02d:%02d:%02d | CH0 | %.2f | %.2f",
                        sysCfg.year, sysCfg.month, sysCfg.day,
                        sysCfg.hour, sysCfg.min, sysCfg.sec,
                        (double)sysCfg.limit, (double)real_v);
                    rs485_send((const uint8_t *)alarm_str, strlen(alarm_str));
                }
            }
        } else {
            over_cnt = 0;
            alarmed  = 0;
        }
    }

    if (!is_sampling) return;
    if (now - last_store_tick < (uint32_t)(sysCfg.sampleCycle * 1000)) return;
    last_store_tick = now;

    /* Pt100 */
    float pt100_temp = SENSOR_TEMP_INVALID;
    {
        uint8_t ok = 0;
        int16_t raw_ad3344 = ad3344_read_raw_stable(&ok);
        if (ok) {
            pt100_temp = sensor_pt100_from_ad3344(raw_ad3344, AD3344_RANGE_4096);
        }
    }

    char timeStr[32];
    snprintf(timeStr, sizeof(timeStr), "20%02d-%02d-%02d %02d:%02d:%02d",
        sysCfg.year, sysCfg.month, sysCfg.day,
        sysCfg.hour, sysCfg.min, sysCfg.sec);

    int is_over = (real_v > sysCfg.limit) ? 1 : 0;
    /* 存记录 */
    sample_rec_t rec;
    strcpy(rec.datetime, timeStr);
    rec.ch0V         = real_v;
    rec.temperature  = pt100_temp;
    rec.ratio        = sysCfg.ratio;
    rec.sampleCycle  = sysCfg.sampleCycle;
    sample_rb_add(&sample_rb, &rec);
    flash_save_samples();

    if (is_over) {
        over_rec_t o_rec;
        strcpy(o_rec.datetime, timeStr);
        o_rec.ch0V  = real_v;
        o_rec.limit = sysCfg.limit;
        over_rb_add(&over_rb, &o_rec);
        flash_save_overs();
    }

    /* Modbus 寄存器 */
    mb_ctx.regs[MODBUS_REG_ADC_RAW] = (uint16_t)(raw_v * 1000);
    modbus_set_reg(&mb_ctx, MODBUS_REG_VOLTAGE, (uint16_t)(real_v * 100));
    modbus_set_reg(&mb_ctx, MODBUS_REG_TEMP,   (uint16_t)((pt100_temp + 50) * 10));
    modbus_set_reg(&mb_ctx, MODBUS_REG_LIMIT,  (uint16_t)(sysCfg.limit * 100));
    modbus_set_reg(&mb_ctx, MODBUS_REG_RATIO,  (uint16_t)(sysCfg.ratio * 100));
    modbus_set_reg(&mb_ctx, MODBUS_REG_CYCLE,  (uint16_t)sysCfg.sampleCycle);
    modbus_set_reg(&mb_ctx, MODBUS_REG_STATUS,  is_over ? 0x01 : 0x00);

    char tempStr[12];
    if (pt100_temp <= SENSOR_TEMP_INVALID + 0.5f ||
        pt100_temp <= SENSOR_TEMP_OPEN + 0.5f ||
        pt100_temp <= SENSOR_TEMP_SHORT + 0.5f ||
        pt100_temp <= -49.5f)
        snprintf(tempStr, sizeof(tempStr), "----");
    else
        snprintf(tempStr, sizeof(tempStr), "%.1fC", pt100_temp);

    /* printf("[%s] Raw:%.2fV Real:%.2fV Temp:%s (R:%.1f) %s\r\n",
        timeStr, raw_v, real_v, tempStr, sysCfg.ratio,
        is_over ? "OverLimit" : ""); */
}



/* 喂狗 */
void task_wdt(void)
{
    wdt_feed();
}



/* RS485 收帧 */
void task_rs485(void)
{
    if (!rs485_frame_ready) return;

    char *ascii = (char *)rs485_rx_buf;
    cmd_dispatch(ascii);

    rs485_rx_len = 0;
    rs485_frame_ready = 0;
}
