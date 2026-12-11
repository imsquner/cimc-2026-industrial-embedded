#ifndef __IMPLEMENT_H__
#define __IMPLEMENT_H__

#include "HeaderFiles.h"

/* AppÈ«¾Ö×´Ì¬ */

typedef struct {
    char devID[30];
    float ratio;
    float limit;
    float dacVoltage;
    int   sampleCycle;
    uint16_t year, month, day;
    uint16_t hour, min, sec;
    uint16_t dev_id;
    uint8_t  baud_code;
    uint8_t  _pad;
    float    ratio_ch1;
    float    thresh_ch1;
} sys_param_t;

extern sys_param_t sysCfg;
extern sample_rb_t sample_rb;
extern over_rb_t over_rb;
extern log_rb_t log_rb;
extern bootloader_t boot_ctx;
extern modbus_ctx_t mb_ctx;
extern uint8_t is_sampling;

void systemStartup(void);
void record_sys_log(const char* operation_str);
int  boot_key_is_pressed(void);
int  sys_software_reset(void);
void DAC_SetV(float v);

#endif
