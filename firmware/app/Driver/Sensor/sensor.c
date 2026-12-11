#include "sensor.h"

/* Pt100查表 */
static const int temp_points[] = {
    -50, -40, -30, -20, -10, 0, 10, 20, 30, 40,
    50, 60, 70, 80, 90, 100, 110, 120, 130, 140,
    150, 160, 170, 180, 190, 200
};

static const float ohm_points[] = {
    80.31f, 84.27f, 88.22f, 92.16f, 96.09f, 100.00f,
    103.90f, 107.79f, 111.67f, 115.54f, 119.40f, 123.24f,
    127.07f, 130.89f, 134.70f, 138.50f, 142.29f, 146.06f,
    149.82f, 153.58f, 157.32f, 161.04f, 164.76f, 168.47f,
    172.17f, 175.85f
};

#define PT100_TABLE_SIZE  (sizeof(temp_points) / sizeof(temp_points[0]))

/* 测试电阻表 */
#define TEAM_RESISTOR_COUNT 12

static const float team_ohm_table[TEAM_RESISTOR_COUNT] = {
     80.6f,  82.5f, 100.0f, 107.0f, 113.0f, 115.0f,
    115.0f, 124.0f, 130.0f, 140.0f, 150.0f, 154.0f
};

#define PT100_RAW_TO_OHM_K  0.0137578445f
#define PT100_RAW_TO_OHM_B  (-0.4659171f)

/* 电压系数 */
float sensor_voltage_scale(float raw_v, float ratio)
{
    return raw_v * ratio;
}

/* 分压转电阻 */
float sensor_adc_to_ohm(float v_adc, float r_fixed, float v_ref)
{
    if (v_adc >= v_ref) {
        return 999999.0f;
    }
    if (v_adc <= 0.0f) {
        return 0.0f;
    }
    return r_fixed * v_adc / (v_ref - v_adc);
}

/* 电阻转温度 */
float sensor_pt100_to_temp(float ohm)
{
    if (ohm <= ohm_points[0]) {
        return (float)temp_points[0];
    }

    if (ohm >= ohm_points[PT100_TABLE_SIZE - 1]) {
        return (float)temp_points[PT100_TABLE_SIZE - 1];
    }

    uint16_t i = 1;
    while (i < PT100_TABLE_SIZE && ohm_points[i] < ohm) {
        i++;
    }

    float r1 = ohm_points[i - 1];
    float r2 = ohm_points[i];
    float t1 = (float)temp_points[i - 1];
    float t2 = (float)temp_points[i];

    return t1 + (t2 - t1) * (ohm - r1) / (r2 - r1);
}

/* 温度转电阻 */
float sensor_pt100_get_ohm(float temp)
{
    float t = temp;

    if (t <= (float)temp_points[0]) {
        return ohm_points[0];
    }
    if (t >= (float)temp_points[PT100_TABLE_SIZE - 1]) {
        return ohm_points[PT100_TABLE_SIZE - 1];
    }

    uint16_t i = 1;
    while (i < PT100_TABLE_SIZE && (float)temp_points[i] < t) {
        i++;
    }

    float t1 = (float)temp_points[i - 1];
    float t2 = (float)temp_points[i];
    float r1 = ohm_points[i - 1];
    float r2 = ohm_points[i];

    return r1 + (r2 - r1) * (t - t1) / (t2 - t1);
}

/* AD原始值转温度 */
float sensor_pt100_from_ad3344(int16_t raw, uint8_t range)
{
    (void)range;

    /* 故障值 */
    if (raw > 32000) return SENSOR_TEMP_OPEN;
    if (raw < -32000) return SENSOR_TEMP_SHORT;

    float r_pt100 = PT100_RAW_TO_OHM_K * (float)raw + PT100_RAW_TO_OHM_B;

    return sensor_pt100_to_temp(r_pt100);
}

/* 匹配测试电阻 */
float sensor_teammate_resistor_temp(float ohm)
{
    for (int i = 0; i < TEAM_RESISTOR_COUNT; i++) {
        float diff = ohm - team_ohm_table[i];
        if (diff < 0.0f) diff = -diff;
        if (diff < 0.5f) {
            return sensor_pt100_to_temp(team_ohm_table[i]);
        }
    }
    return sensor_pt100_to_temp(ohm);
}

/* 取最接近的电阻 */
float sensor_pt100_temp_to_resistor(float target_temp)
{
    float target_ohm = sensor_pt100_get_ohm(target_temp);

    int   best_idx = 0;
    float best_diff = target_ohm - team_ohm_table[0];
    if (best_diff < 0.0f) best_diff = -best_diff;

    for (int i = 1; i < TEAM_RESISTOR_COUNT; i++) {
        float diff = target_ohm - team_ohm_table[i];
        if (diff < 0.0f) diff = -diff;
        if (diff < best_diff) {
            best_diff = diff;
            best_idx  = i;
        }
    }

    return team_ohm_table[best_idx];
}
