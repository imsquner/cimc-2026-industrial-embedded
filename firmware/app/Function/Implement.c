#include "HeaderFiles.h"

/* 系统参数 */

sys_param_t sysCfg = {
    .devID = "2026580972",
    .ratio = 1.0f,
    .limit  = 100.0f,
    .dacVoltage = 0.0f,
    .sampleCycle = 5,
};

sample_rb_t sample_rb;
over_rb_t   over_rb;
log_rb_t    log_rb;

bootloader_t boot_ctx;

uint8_t is_sampling  = 0;

modbus_ctx_t mb_ctx;

/* 系统初始化 */
void systemStartup(void)
{
    systick_config();
    KEY_Init();
    dac_init();
    led_init();
    OLED_Init();
    adcPortInit();
    uart0_init();
    rs485_init();
    ad3344_init();
    RTC_Init();
    spi_flash_init();
    wdt_init();

    sample_rb_init(&sample_rb);
    over_rb_init(&over_rb);
    log_rb_init(&log_rb);
    bootloader_init(&boot_ctx);
    modbus_init(&mb_ctx, 1);

    spi_flash_buffer_read((uint8_t *)&sysCfg, 0, sizeof(sys_param_t));
    if ((uint8_t)sysCfg.devID[0] == 0xFF || sysCfg.devID[0] == 0x00) {
        strcpy(sysCfg.devID, "2026580972");
        sysCfg.ratio = 1.0f;
        sysCfg.limit = 100.0f;
        sysCfg.dacVoltage = 1.0f;
        sysCfg.sampleCycle = 5;
    }

    OLED_ShowString(0, 0, "2026580972      ", 16);
    OLED_ShowString(0, 16, "IDLE            ", 16);
    OLED_Refresh();

    uint8_t off[2] = {0, 0};
    ledDisp(off);

    spi_flash_buffer_read((uint8_t*)&sample_rb, FLASH_ADDR_SAMPLE, sizeof(sample_rb_t));
    spi_flash_buffer_read((uint8_t*)&over_rb,   FLASH_ADDR_OVER,   sizeof(over_rb_t));
    spi_flash_buffer_read((uint8_t*)&log_rb,    FLASH_ADDR_LOG,    sizeof(log_rb_t));

    if (sample_rb.count < 0 || sample_rb.count > SAMPLE_BUF_CNT) sample_rb_init(&sample_rb);
    if (over_rb.count   < 0 || over_rb.count   > OVER_BUF_CNT)   over_rb_init(&over_rb);
    if (log_rb.count    < 0 || log_rb.count    > LOG_BUF_CNT)    log_rb_init(&log_rb);
}

/* 写系统日志 */
void record_sys_log(const char* operation_str)
{
    log_rec_t l_rec;
    memset(&l_rec, 0, sizeof(l_rec));
    rtcShowTime();
    snprintf(l_rec.datetime, sizeof(l_rec.datetime), "20%02d-%02d-%02d %02d:%02d:%02d",
        sysCfg.year, sysCfg.month, sysCfg.day, sysCfg.hour, sysCfg.min, sysCfg.sec);
    snprintf(l_rec.operation, sizeof(l_rec.operation), "%s", operation_str);
    log_rb_add(&log_rb, &l_rec);
    flash_save_logs();
}

/* Boot按键 */
int boot_key_is_pressed(void)
{
    return (RESET == gpio_input_bit_get(GPIOE, GPIO_PIN_6)) ? 1 : 0;
}

/* 软件复位 */
int sys_software_reset(void)
{
    delay_1ms(10);
    __set_FAULTMASK(1);
    NVIC_SystemReset();
    return 0;
}
