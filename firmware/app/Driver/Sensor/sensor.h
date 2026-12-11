#ifndef __SENSOR_H__
#define __SENSOR_H__

#include <stdint.h>

/* 传感器换算接口 */

float sensor_voltage_scale(float raw_v, float ratio);
float sensor_adc_to_ohm(float v_adc, float r_fixed, float v_ref);
float sensor_pt100_to_temp(float ohm);
float sensor_pt100_get_ohm(float temp);

#define SENSOR_TEMP_INVALID  -999.0f
#define SENSOR_TEMP_OPEN     -998.0f
#define SENSOR_TEMP_SHORT    -997.0f

float sensor_pt100_from_ad3344(int16_t raw, uint8_t range);
float sensor_teammate_resistor_temp(float ohm);
float sensor_pt100_temp_to_resistor(float target_temp);

#endif
