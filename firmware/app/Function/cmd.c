#include "HeaderFiles.h"


/* cmd */
static uint16_t dev_id = 0x0001;
static uint8_t baud_code = 0x13;
static uint32_t fw_version = 0x02000100;

static float ratio_ch0 = 1.0f;

static void float_to_be(float v, uint8_t *out)
{
    uint8_t *src = (uint8_t *)&v;
    out[0] = src[3]; out[1] = src[2]; out[2] = src[1]; out[3] = src[0];
}
static float be_to_float(const uint8_t *b)
{
    uint8_t le[4] = {b[3], b[2], b[1], b[0]};
    return *(float *)le;
}

static uint8_t time_is_leap(uint16_t year)
{
    return ((year % 4u == 0u && year % 100u != 0u) || (year % 400u == 0u));
}

static uint8_t time_days_in_month(uint16_t year, uint8_t month)
{
    static const uint8_t days[12] = {
        31u, 28u, 31u, 30u, 31u, 30u,
        31u, 31u, 30u, 31u, 30u, 31u
    };

    if (month == 2u) {
        return (uint8_t)(days[1] + time_is_leap(year));
    }
    if (month < 1u || month > 12u) {
        return 0u;
    }
    return days[month - 1u];
}

static uint8_t time_fields_valid(uint16_t year, uint16_t month, uint16_t day,
                                 uint16_t hour, uint16_t min, uint16_t sec)
{
    uint16_t full_year = (year < 100u) ? (uint16_t)(2000u + year) : year;
    uint8_t mdays;

    if (full_year < 2000u || full_year > 2099u) return 0u;
    if (month < 1u || month > 12u) return 0u;
    mdays = time_days_in_month(full_year, (uint8_t)month);
    if (day < 1u || day > mdays) return 0u;
    if (hour > 23u || min > 59u || sec > 59u) return 0u;
    return 1u;
}

static void utc_to_ymdhms(uint32_t utc, uint16_t *year, uint16_t *month,
                          uint16_t *day, uint16_t *hour, uint16_t *min,
                          uint16_t *sec)
{
    uint32_t days = utc / 86400u;
    uint32_t rem = utc % 86400u;
    uint16_t y = 1970u;
    uint8_t m = 1u;

    *hour = (uint16_t)(rem / 3600u);
    rem %= 3600u;
    *min = (uint16_t)(rem / 60u);
    *sec = (uint16_t)(rem % 60u);

    while (y < 2099u) {
        uint16_t ydays = (uint16_t)(365u + time_is_leap(y));
        if (days < ydays) break;
        days -= ydays;
        y++;
    }

    while (m < 12u) {
        uint8_t mdays = time_days_in_month(y, m);
        if (days < mdays) break;
        days -= mdays;
        m++;
    }

    *year = y;
    *month = m;
    *day = (uint16_t)(days + 1u);
}

static uint32_t ymdhms_to_utc(uint16_t year, uint16_t month, uint16_t day,
                              uint16_t hour, uint16_t min, uint16_t sec)
{
    uint32_t days = 0u;
    uint16_t y;
    uint8_t m;
    uint16_t full_year = (year < 100u) ? (uint16_t)(2000u + year) : year;

    if (!time_fields_valid(full_year, month, day, hour, min, sec)) {
        return 0u;
    }

    for (y = 1970u; y < full_year; y++) {
        days += (uint32_t)(365u + time_is_leap(y));
    }
    for (m = 1u; m < month; m++) {
        days += time_days_in_month(full_year, m);
    }
    days += (uint32_t)(day - 1u);

    return days * 86400u + (uint32_t)hour * 3600u + (uint32_t)min * 60u + sec;
}

static float ratio_ch1 = 1.0f;
static float thresh_ch0 = 100.0f;
static float thresh_ch1 = 100.0f;

uint8_t  auto_report = 0;
uint32_t report_interval = 5;
uint8_t  alarm_mode  = 0;

/* rtc base */
static uint32_t utc_base  = 0;
static uint32_t tick_base = 0;

/* UTC */
static uint32_t cmd_time_now_utc(void)
{
    rtcShowTime();
    if (time_fields_valid(sysCfg.year, sysCfg.month, sysCfg.day,
                          sysCfg.hour, sysCfg.min, sysCfg.sec)) {
        utc_base = ymdhms_to_utc(sysCfg.year, sysCfg.month, sysCfg.day,
                                 sysCfg.hour, sysCfg.min, sysCfg.sec);
        tick_base = (uint32_t)getSysRunTime();
        return utc_base;
    }

    return utc_base + (((uint32_t)getSysRunTime() - tick_base) / 1000u);
}

/* alarm */
#define ALARM_BUF_SIZE 10
static char alarm_records[ALARM_BUF_SIZE][80];
static int  alarm_count = 0;

#define FLASH_CFG_OFFSET  0x0000
#define FLASH_ALARM_OFFSET 0x004000

#define BOOT_PARAM_ADDR       0x08010000u
#define BOOT_PARAM_SIZE       0x00001000u
#define BOOT_PARAM_REC_SIZE   0x00000010u
#define BOOT_PARAM_MAGIC      0x5AA50001u
#define BOOT_PARAM_INFO_MAGIC 0x43494D43u
#define BOOT_PARAM_OTA_MAGIC  0x4F544131u
#define BOOT_OTA_REQ_MAGIC    0xA55A0501u

static uint32_t baud_code_to_val(uint8_t code);
static void cmd_send_ok(frame_t *req);
static void cmd_send_error(frame_t *req);
static void cmd_send_raw(const char *str);
static void cmd_send_content(frame_t *req, const uint8_t *content, uint8_t len);

static void cmd_sys_reboot(frame_t *req);
static void cmd_sys_version(frame_t *req);
static void cmd_sys_set_time(frame_t *req);
static void cmd_sys_get_time(frame_t *req);
static void cmd_sys_set_id(frame_t *req);
static void cmd_sys_set_baud(frame_t *req);
static void cmd_sys_get_id(frame_t *req);
static void cmd_sys_get_baud(frame_t *req);

static void cmd_data_ch0(frame_t *req);
static void cmd_data_ch1(frame_t *req);
static void cmd_data_ch2(frame_t *req);
static void cmd_data_set_ratio0(frame_t *req);
static void cmd_data_set_ratio1(frame_t *req);
static void cmd_data_set_interval(frame_t *req);

static void cmd_ctrl_dac(frame_t *req);
static void cmd_ctrl_report_start(frame_t *req);
static void cmd_ctrl_report_stop(frame_t *req);
static void cmd_ctrl_sleep(frame_t *req);

static void cmd_cfg_read_all_thresh(frame_t *req);
static void cmd_cfg_read_thresh0(frame_t *req);
static void cmd_cfg_read_thresh1(frame_t *req);
static void cmd_cfg_write_thresh0(frame_t *req);
static void cmd_cfg_write_thresh1(frame_t *req);

static void cmd_ota_request(frame_t *req);

static void cmd_alarm_set_mode(frame_t *req);
static void cmd_alarm_query(frame_t *req);
static void cmd_alarm_clear(frame_t *req);

static void cmd_special_heartbeat(frame_t *req);
static void cmd_special_broadcast(frame_t *req);


/* 读配置 */
static void flash_load_cfg(void)
{
    spi_flash_buffer_read((uint8_t *)&sysCfg, 0, sizeof(sys_param_t));
    if ((uint8_t)sysCfg.devID[0] == 0xFF || sysCfg.devID[0] == 0x00) {
        sysCfg.ratio = 1.0f; sysCfg.limit = 100.0f;
        sysCfg.dacVoltage = 1.0f; sysCfg.sampleCycle = 5;
        sysCfg.dev_id = 0x0001; sysCfg.baud_code = 0x13;
        sysCfg.ratio_ch1 = 1.0f; sysCfg.thresh_ch1 = 100.0f;
    }
    dev_id = (sysCfg.dev_id == 0 || sysCfg.dev_id > 0xFFFE) ? 0x0001 : sysCfg.dev_id;
    baud_code = (sysCfg.baud_code < 0x11 || sysCfg.baud_code > 0x14) ? 0x13 : sysCfg.baud_code;
    ratio_ch0 = sysCfg.ratio;
    ratio_ch1 = (sysCfg.ratio_ch1 != sysCfg.ratio_ch1 || sysCfg.ratio_ch1 == 0.0f) ? 1.0f : sysCfg.ratio_ch1;
    thresh_ch0 = sysCfg.limit;
    thresh_ch1 = (sysCfg.thresh_ch1 != sysCfg.thresh_ch1 || sysCfg.thresh_ch1 == 0.0f) ? 100.0f : sysCfg.thresh_ch1;
    if (sysCfg.dacVoltage != sysCfg.dacVoltage || sysCfg.dacVoltage < 0.0f || sysCfg.dacVoltage > 3.3f) {
        sysCfg.dacVoltage = 1.0f;
    }

}

/* 存配置 */
static void flash_save_cfg(void)
{
    sysCfg.dev_id = dev_id;
    sysCfg.baud_code = baud_code;
    sysCfg.ratio = ratio_ch0;
    sysCfg.limit = thresh_ch0;
    sysCfg.ratio_ch1 = ratio_ch1;
    sysCfg.thresh_ch1 = thresh_ch1;
    spi_flash_sector_erase(FLASH_CFG_OFFSET);
    spi_flash_buffer_write((uint8_t *)&sysCfg, FLASH_CFG_OFFSET, sizeof(sys_param_t));
}

/* boot参数 */
static void boot_param_write_current(void)
{
    uint32_t addr;

    for (addr = BOOT_PARAM_ADDR; addr < BOOT_PARAM_ADDR + BOOT_PARAM_SIZE; addr += BOOT_PARAM_REC_SIZE) {
        if (rom_read_word(addr) == 0xFFFFFFFFu) {
            rom_write_word(addr, BOOT_PARAM_MAGIC);
            rom_write_word(addr + 4u, BOOT_PARAM_INFO_MAGIC);
            rom_write_word(addr + 8u, (uint32_t)dev_id);
            rom_write_word(addr + 12u, (uint32_t)baud_code);
            return;
        }
    }
}

static void boot_param_write_ota_request(void)
{
    uint32_t addr;

    for (addr = BOOT_PARAM_ADDR; addr < BOOT_PARAM_ADDR + BOOT_PARAM_SIZE; addr += BOOT_PARAM_REC_SIZE) {
        if (rom_read_word(addr) == 0xFFFFFFFFu) {
            rom_write_word(addr, BOOT_PARAM_MAGIC);
            rom_write_word(addr + 4u, BOOT_PARAM_OTA_MAGIC);
            rom_write_word(addr + 8u, BOOT_OTA_REQ_MAGIC);
            rom_write_word(addr + 12u, 0u);
            return;
        }
    }
}
void cmd_init(void)
{
    flash_load_cfg();
    (void)cmd_time_now_utc();

    rs485_set_baud(baud_code_to_val(baud_code));
    DAC_SetV(sysCfg.dacVoltage);

    rcu_periph_clock_enable(RCU_PMU);
    if (pmu_flag_get(PMU_FLAG_STANDBY) == SET) {
        pmu_flag_clear(PMU_FLAG_RESET_STANDBY);
        rs485_send((const uint8_t *)"instrument wakeup\n", 18);
    }
}

/* OK */
static void cmd_send_ok(frame_t *req)
{
    uint8_t ok = 0xFF;
    cmd_send_content(req, &ok, 1);
}

/* 错误应答 */
static void cmd_send_error(frame_t *req)
{
    char buf[128];
    uint8_t raw[11];
    raw[0]=0xA5; raw[1]=0xB6;
    raw[2]=(dev_id>>8); raw[3]=dev_id;
    raw[4]=0xFF;
    raw[5]=0xEE; raw[6]=0xEE;
    raw[7]=0x00;
    raw[8]=0x02;
    uint16_t crc = frame_crc16(raw, 9);
    raw[9]=(crc>>8); raw[10]=crc;
    char *p = buf;
    for(int i=0;i<11;i++){*p++="0123456789ABCDEF"[raw[i]>>4];*p++="0123456789ABCDEF"[raw[i]&0xF];}
    *p++='B';*p++='6';*p++='A';*p++='5';*p=0;
    (void)req;
    rs485_send((const uint8_t *)buf, p-buf);
}

static void cmd_send_raw(const char *str)
{
    rs485_send((const uint8_t *)str, strlen(str));
}

/* 协议应答 */
static void cmd_send_content(frame_t *req, const uint8_t *content, uint8_t len)
{
    char buf[512];
    uint8_t raw[FRAME_BIN_MAX];
    raw[0]=0xA5; raw[1]=0xB6;
    raw[2]=(dev_id>>8); raw[3]=dev_id;
    raw[4]=FRAME_TYPE_RSP;
    raw[5]=(req->cmd>>8); raw[6]=req->cmd;
    raw[7]=len;
    raw[8]=FRAME_VER;
    memcpy(&raw[9], content, len);
    uint16_t crc = frame_crc16(raw, 9+len);
    raw[9+len]=(crc>>8); raw[9+len+1]=crc;
    int tp = 9+len+2;
    raw[tp]=0xB6; raw[tp+1]=0xA5;
    char *p = buf;
    for(int i=0; i<tp+2; i++) {
        *p++ = "0123456789ABCDEF"[raw[i]>>4];
        *p++ = "0123456789ABCDEF"[raw[i]&0xF];
    }
    *p=0;
    rs485_send((const uint8_t *)buf, p-buf);
}

/* 复位 */
static void cmd_sys_reboot(frame_t *req)
{
    cmd_send_ok(req);
    delay_1ms(100);
    mcu_software_reset();
}

/* 版本 */
static void cmd_sys_version(frame_t *req)
{
    uint8_t ver[4];
    ver[0] = (fw_version >> 24) & 0xFF;
    ver[1] = (fw_version >> 16) & 0xFF;
    ver[2] = (fw_version >> 8) & 0xFF;
    ver[3] = fw_version & 0xFF;
    cmd_send_content(req, ver, 4);
}

/* 设置时间 */
static void cmd_sys_set_time(frame_t *req)
{
    uint16_t year, month, day, hour, min, sec;
    if (req->len < 4) { cmd_send_error(req); return; }
    uint8_t *b = (uint8_t *)req->content;

    utc_base  = ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16)
              | ((uint32_t)b[2] << 8)  | b[3];
    utc_to_ymdhms(utc_base, &year, &month, &day, &hour, &min, &sec);
    if (!time_fields_valid(year, month, day, hour, min, sec)) {
        cmd_send_error(req);
        return;
    }
    rcu_periph_clock_enable(RCU_PMU);
    pmu_backup_write_enable();
    rtcSetupSelf((int)(year % 100u), (int)month, (int)day,
                 (int)hour, (int)min, (int)sec);
    sysCfg.year = (uint16_t)(year % 100u);
    sysCfg.month = month;
    sysCfg.day = day;
    sysCfg.hour = hour;
    sysCfg.min = min;
    sysCfg.sec = sec;
    tick_base = (uint32_t)getSysRunTime();
    cmd_send_ok(req);
}

/* 查询时间 */
static void cmd_sys_get_time(frame_t *req)
{
    char buf[128];
    uint32_t t = cmd_time_now_utc();
    uint8_t c0 = (t >> 24) & 0xFF;
    uint8_t c1 = (t >> 16) & 0xFF;
    uint8_t c2 = (t >> 8) & 0xFF;
    uint8_t c3 = t & 0xFF;
    uint8_t raw[15];
    raw[0]=0xA5; raw[1]=0xB6;
    raw[2]=(dev_id>>8); raw[3]=dev_id;
    raw[4]=0x02;
    raw[5]=(req->cmd>>8); raw[6]=req->cmd;
    raw[7]=0x04;
    raw[8]=0x02;
    raw[9]=c0; raw[10]=c1; raw[11]=c2; raw[12]=c3;
    uint16_t crc = frame_crc16(raw, 13);
    raw[13]=(crc>>8); raw[14]=crc;
    char *p = buf;
    for(int i=0;i<15;i++) { *p++="0123456789ABCDEF"[raw[i]>>4]; *p++="0123456789ABCDEF"[raw[i]&0xF]; }
    *p++='B'; *p++='6'; *p++='A'; *p++='5'; *p=0;
    rs485_send((const uint8_t *)buf, p-buf);
}

/* 设置ID */
static void cmd_sys_set_id(frame_t *req)
{
    if (req->len < 2) { cmd_send_error(req); return; }
    dev_id = ((uint8_t*)req->content)[0] << 8 | ((uint8_t*)req->content)[1];
    flash_save_cfg();
    boot_param_write_current();
    cmd_send_ok(req);
}

static void cmd_sys_get_id(frame_t *req)
{
    uint8_t d[2] = { (dev_id >> 8) & 0xFF, dev_id & 0xFF };
    cmd_send_content(req, d, 2);
}

static uint32_t baud_code_to_val(uint8_t code)
{
    switch (code) {
        case 0x11: return 4800;
        case 0x12: return 9600;
        case 0x13: return 19200;
        case 0x14: return 115200;
        default:   return 19200;
    }
}

/* 设置波特率 */
static void cmd_sys_set_baud(frame_t *req)
{
    if (req->len < 1) { cmd_send_error(req); return; }
    baud_code = ((uint8_t*)req->content)[0];
    flash_save_cfg();
    boot_param_write_current();
    cmd_send_ok(req);
    delay_1ms(100);
    rs485_set_baud(baud_code_to_val(baud_code));
}

static void cmd_sys_get_baud(frame_t *req)
{
    uint8_t d[1] = { baud_code };
    cmd_send_content(req, d, 1);
}

/* CH0 */
static void cmd_data_ch0(frame_t *req)
{
    float v = adcReadVoltage() * ratio_ch0;
    uint8_t d[4]; float_to_be(v, d);
    cmd_send_content(req, d, 4);
}

/* CH1 */
static void cmd_data_ch1(frame_t *req)
{
    float v = adcReadChannel1() * ratio_ch1;
    uint8_t d[4]; float_to_be(v, d);
    cmd_send_content(req, d, 4);
}

/* CH2 */
static void cmd_data_ch2(frame_t *req)
{
    float temp = SENSOR_TEMP_INVALID;
    uint8_t ok = 0;
    int16_t raw = ad3344_read_raw_stable(&ok);
    if (ok) {
        temp = sensor_pt100_from_ad3344(raw, AD3344_RANGE_4096);
    }
    { uint8_t d[4]; float_to_be(temp, d); cmd_send_content(req, d, 4); }
}

static void cmd_data_set_ratio0(frame_t *req)
{
    if (req->len < 4) { cmd_send_error(req); return; }
      ratio_ch0 = be_to_float((uint8_t *)req->content);
    sysCfg.ratio = ratio_ch0;
    flash_save_cfg();
    cmd_send_ok(req);
}

static void cmd_data_set_ratio1(frame_t *req)
{
    if (req->len < 4) { cmd_send_error(req); return; }
      ratio_ch1 = be_to_float((uint8_t *)req->content);
    flash_save_cfg(); cmd_send_ok(req);
}

static void cmd_data_set_interval(frame_t *req)
{
    if (req->len < 1) { cmd_send_error(req); return; }
    uint8_t c = ((uint8_t*)req->content)[0];
    if (c == 0x01) report_interval = 1;
    else if (c == 0x02) report_interval = 3;
    else if (c == 0x03) report_interval = 5;
    else { cmd_send_error(req); return; }
    sysCfg.sampleCycle = (int)report_interval;
    flash_save_cfg();
    cmd_send_ok(req);
}

/* DAC */
static void cmd_ctrl_dac(frame_t *req)
{
    if (req->len < 2) { cmd_send_error(req); return; }
    uint16_t val = ((uint8_t*)req->content)[0] << 8 | ((uint8_t*)req->content)[1];
    float v = (float)val * 3.3f / 4095.0f;
    sysCfg.dacVoltage = v;
    DAC_SetV(v);
    flash_save_cfg();
    cmd_send_ok(req);
}

/* 开始上报 */
static void cmd_ctrl_report_start(frame_t *req)
{
    auto_report = 1;
    uint32_t utc = cmd_time_now_utc();
    float ch0 = adcReadVoltage() * ratio_ch0;
    float ch1 = adcReadChannel1() * ratio_ch1;

    uint8_t data[12];
    data[0] = (utc >> 24) & 0xFF; data[1] = (utc >> 16) & 0xFF;
    data[2] = (utc >> 8) & 0xFF;  data[3] = utc & 0xFF;
      float_to_be(ch0, data + 4);
      float_to_be(ch1, data + 8);
    cmd_send_content(req, data, 12);
}

static void cmd_ctrl_report_stop(frame_t *req)
{
    auto_report = 0;
    cmd_send_ok(req);
}

/* 周期上报 */
void cmd_report_send(void)
{
    uint32_t utc = cmd_time_now_utc();
    float ch0 = adcReadVoltage() * ratio_ch0;
    float ch1 = adcReadChannel1() * ratio_ch1;

    uint8_t data[12];
    data[0] = (utc >> 24) & 0xFF; data[1] = (utc >> 16) & 0xFF;
    data[2] = (utc >> 8) & 0xFF;  data[3] = utc & 0xFF;
    float_to_be(ch0, data + 4);
    float_to_be(ch1, data + 8);

    char buf[512];
    uint8_t raw[25];
    raw[0]=0xA5; raw[1]=0xB6;
    raw[2]=(dev_id>>8); raw[3]=dev_id;
    raw[4]=0x02;
    raw[5]=0x03; raw[6]=0x02;
    raw[7]=0x0C;
    raw[8]=0x02;
    memcpy(&raw[9], data, 12);
    uint16_t crc = frame_crc16(raw, 21);
    raw[21]=(crc>>8); raw[22]=crc;
    raw[23]=0xB6; raw[24]=0xA5;
    char *p = buf;
    for(int i=0; i<25; i++) {
        *p++ = "0123456789ABCDEF"[raw[i]>>4];
        *p++ = "0123456789ABCDEF"[raw[i]&0xF];
    }
    *p=0;
    rs485_send((const uint8_t *)buf, p-buf);
}

static void cmd_ctrl_sleep(frame_t *req)
{
    cmd_send_ok(req);
    delay_1ms(10);
    enter_standby_rtc(10);
}

static void cmd_cfg_read_all_thresh(frame_t *req)
{
    uint8_t d[8];
      float_to_be(thresh_ch0, d);
      float_to_be(thresh_ch1, d + 4);
    cmd_send_content(req, d, 8);
}

static void cmd_cfg_read_thresh0(frame_t *req)
{
    uint8_t d[4]; float_to_be(thresh_ch0, d);
    cmd_send_content(req, d, 4);
}

static void cmd_cfg_read_thresh1(frame_t *req)
{
    uint8_t d[4]; float_to_be(thresh_ch1, d);
    cmd_send_content(req, d, 4);
}

static void cmd_cfg_write_thresh0(frame_t *req)
{
    if (req->len < 4) { cmd_send_error(req); return; }
      thresh_ch0 = be_to_float((uint8_t *)req->content);
    sysCfg.limit = thresh_ch0;
    flash_save_cfg();
    cmd_send_ok(req);
}

static void cmd_cfg_write_thresh1(frame_t *req)
{
    if (req->len < 4) { cmd_send_error(req); return; }
      thresh_ch1 = be_to_float((uint8_t *)req->content);
    flash_save_cfg(); cmd_send_ok(req);
}

/* 进Boot */
static void cmd_ota_request(frame_t *req)
{
    boot_param_write_current();
    boot_param_write_ota_request();
    cmd_send_ok(req);
    delay_1ms(500);
    mcu_software_reset();
}

static void cmd_alarm_set_mode(frame_t *req)
{
    if (req->len < 1) { cmd_send_error(req); return; }
    uint8_t mode = ((uint8_t*)req->content)[0];
    if (mode != 0x01 && mode != 0x02) { cmd_send_error(req); return; }
    alarm_mode = mode;
    cmd_send_ok(req);
}

static void cmd_alarm_query(frame_t *req)
{
    if (alarm_count == 0) {
        cmd_send_raw("empty\r\n");
        return;
    }
    for (int i = 0; i < alarm_count && i < 10; i++) {
        cmd_send_raw(alarm_records[i]);
        cmd_send_raw("\r\n");
    }
}

static void cmd_alarm_clear(frame_t *req)
{
    alarm_count = 0;
    cmd_send_ok(req);
}

/* 告警记录 */
void alarm_add(int ch, float threshold, float actual)
{
    if (alarm_count >= ALARM_BUF_SIZE) {
        for (int i = 0; i < ALARM_BUF_SIZE - 1; i++)
            memcpy(alarm_records[i], alarm_records[i + 1], 80);
        alarm_count = ALARM_BUF_SIZE - 1;
    }
    rtcShowTime();
    snprintf(alarm_records[alarm_count], 80,
        "20%02d-%02d-%02d %02d:%02d:%02d | CH%d | %.2f | %.2f",
        sysCfg.year, sysCfg.month, sysCfg.day,
        sysCfg.hour, sysCfg.min, sysCfg.sec,
        ch, (double)threshold, (double)actual);
    alarm_count++;
}

/* 心跳 */
static void cmd_send_heartbeat_frame(void)
{
    char buf[128];
    uint8_t raw[11];
    raw[0]=0xA5; raw[1]=0xB6;
    raw[2]=(dev_id>>8); raw[3]=dev_id;
    raw[4]=0x05; raw[5]=0x88; raw[6]=0x88;
    raw[7]=0x00; raw[8]=0x02;
    uint16_t crc = frame_crc16(raw, 9);
    raw[9]=(crc>>8); raw[10]=crc;
    char *p = buf;
    for(int i=0;i<11;i++){*p++="0123456789ABCDEF"[raw[i]>>4];*p++="0123456789ABCDEF"[raw[i]&0xF];}
    *p++='B';*p++='6';*p++='A';*p++='5';*p=0;
    rs485_send((const uint8_t *)buf, p-buf);
}

static void cmd_special_heartbeat(frame_t *req)
{
    (void)req;
    cmd_send_heartbeat_frame();
}

static void cmd_special_broadcast(frame_t *req)
{
    cmd_special_heartbeat(req);
}

static const struct { uint16_t cmd; void (*fn)(frame_t*); } _tab[] = {
    {0x0101, cmd_sys_reboot},{0x0104, cmd_sys_version},
    {0x0105, cmd_sys_set_time},{0x0106, cmd_sys_get_time},
    {0x01A1, cmd_sys_set_id},{0x01A2, cmd_sys_set_baud},
    {0x0111, cmd_sys_get_id},{0x0112, cmd_sys_get_baud},
    {0x0201, cmd_data_ch0},{0x0202, cmd_data_ch1},
    {0x0221, cmd_data_ch2},{0x0241, cmd_data_set_ratio0},
    {0x0242, cmd_data_set_ratio1},{0x0261, cmd_data_set_interval},
    {0x0301, cmd_ctrl_dac},{0x0302, cmd_ctrl_report_start},
    {0x0303, cmd_ctrl_report_stop},{0x03AA, cmd_ctrl_sleep},
    {0x0400, cmd_cfg_read_all_thresh},{0x0401, cmd_cfg_read_thresh0},
    {0x0402, cmd_cfg_read_thresh1},{0x0411, cmd_cfg_write_thresh0},
    {0x0412, cmd_cfg_write_thresh1},
    {0x0501, cmd_ota_request},
    {0x0601, cmd_alarm_set_mode},{0x0602, cmd_alarm_query},
    {0x0603, cmd_alarm_clear},
    {CMD_HEARTBEAT, cmd_special_heartbeat},
    {CMD_BROADCAST, cmd_special_broadcast},
    {0, NULL}
};

/* 命令分发 */
void cmd_dispatch(const char *ascii)
{
    frame_t f;
    if (!frame_parse_ascii(ascii, &f)) {
        cmd_send_error((frame_t *)0);
        return;
    }

    if (f.id != 0xFFFF && f.id != dev_id) return;

    if (f.type == FRAME_TYPE_SPECIAL) {
        if (f.cmd == CMD_BROADCAST) cmd_special_broadcast(&f);
        else if (f.cmd == CMD_HEARTBEAT) cmd_special_heartbeat(&f);
        return;
    }

    if (f.type != FRAME_TYPE_CMD) {
        cmd_send_error((frame_t *)0);
        return;
    }

    if (auto_report && f.cmd != 0x0303) {
        return;
    }

    for (int i = 0; _tab[i].fn; i++) {
        if (_tab[i].cmd == f.cmd) { _tab[i].fn(&f); return; }
    }
    cmd_send_error(&f);
}

void cmd_heartbeat(void)
{
    cmd_send_heartbeat_frame();
}

