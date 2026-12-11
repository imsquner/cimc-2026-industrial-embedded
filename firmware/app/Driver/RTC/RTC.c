/* RTC 驱动*/

#include "HeaderFiles.h"

#define BKP_VALUE 0x32F0
rtc_parameter_struct rtcParams;
__IO uint32_t prescaler_a = 0, prescaler_s = 0;

/*RTC预配置*/
void rtcPreConfig(void)
{
    rcu_osci_on(RCU_LXTAL);
    rcu_osci_stab_wait(RCU_LXTAL);
    rcu_rtc_clock_config(RCU_RTCSRC_LXTAL);
    prescaler_s = 0xFF;
    prescaler_a = 0x7F;
    rcu_periph_clock_enable(RCU_RTC);
    rtc_register_sync_wait();
}

/* 十进制转BCD */
uint32_t dec2hex(int num)
{
    return ((num / 10) << 4) | (num % 10);
}

/* BCD转十进制 */
uint32_t hex2dec(uint32_t hex)
{
    return ((hex >> 4) * 10) + (hex & 0x0F);
}

/* 设置RTC日期和时间 */
void rtcSetupSelf(int year, int month, int day, int hour, int min, int sec)
{
    uint32_t yy = 0xFF, mm = 0xFF, dd = 0xFF;
    uint32_t hh = 0xFF, mn = 0xFF, ss = 0xFF;

    rtcParams.factor_asyn = prescaler_a;
    rtcParams.factor_syn  = prescaler_s;
    rtcParams.display_format = RTC_24HOUR;
    rtcParams.am_pm = RTC_AM;

    while (yy == 0xFF) yy = dec2hex(year);
    rtcParams.year = yy;
    while (mm == 0xFF) mm = dec2hex(month);
    rtcParams.month = mm;
    while (dd == 0xFF) dd = dec2hex(day);
    rtcParams.date = dd;
    while (hh == 0xFF) hh = dec2hex(hour);
    rtcParams.hour = hh;
    while (mn == 0xFF) mn = dec2hex(min);
    rtcParams.minute = mn;
    while (ss == 0xFF) ss = dec2hex(sec);
    rtcParams.second = ss;

    if (ERROR == rtc_init(&rtcParams)) {
        while (1);
    }
    RTC_BKP0 = BKP_VALUE;
}

/* 读取当前RTC时间到 sysCfg */
void rtcShowTime(void)
{
    rtc_current_time_get(&rtcParams);

    sysCfg.year  = hex2dec(rtcParams.year);
    sysCfg.month = hex2dec(rtcParams.month);
    sysCfg.day   = hex2dec(rtcParams.date);
    sysCfg.hour  = hex2dec(rtcParams.hour);
    sysCfg.min   = hex2dec(rtcParams.minute);
    sysCfg.sec   = hex2dec(rtcParams.second);
}

/* 初始化RTC；备份域有效则恢复，否则设置默认时间 */
void RTC_Init(void)
{
    rcu_periph_clock_enable(RCU_PMU);
    pmu_backup_write_enable();
    rtcPreConfig();

    if ((BKP_VALUE != RTC_BKP0) || (0x00 == (RCU_BDCTL & 0x300))) {
        rtcSetupSelf(25, 6, 1, 12, 0, 0);
    } else {
        rtcShowTime();
    }
    rcu_all_reset_flag_clear();
}
