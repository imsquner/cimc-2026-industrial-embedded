#ifndef __MODBUS_H__
#define __MODBUS_H__

#include <stdint.h>

#define MODBUS_FC_READ_HOLDING   0x03
#define MODBUS_FC_WRITE_SINGLE   0x06
#define MODBUS_FC_WRITE_MULTIPLE 0x10

#define MODBUS_REG_ADC_RAW       0x0000
#define MODBUS_REG_VOLTAGE       0x0001
#define MODBUS_REG_TEMP          0x0002
#define MODBUS_REG_LIMIT         0x0003
#define MODBUS_REG_RATIO         0x0004
#define MODBUS_REG_CYCLE         0x0005
#define MODBUS_REG_STATUS        0x0006
#define MODBUS_REG_DAC_V         0x0007

#define MODBUS_REG_COUNT         16

#define MODBUS_FRAME_MAX         256
#define MODBUS_DATA_MAX          252

#define MODBUS_EXP_NONE          0x00
#define MODBUS_EXP_ILLEGAL_FC    0x01
#define MODBUS_EXP_ILLEGAL_ADDR  0x02
#define MODBUS_EXP_ILLEGAL_DATA  0x03

typedef struct {
    uint16_t regs[MODBUS_REG_COUNT];
    uint8_t  slave_addr;
} modbus_ctx_t;

void modbus_init(modbus_ctx_t *ctx, uint8_t slave_addr);
void modbus_set_reg(modbus_ctx_t *ctx, uint16_t addr, uint16_t value);
uint16_t modbus_get_reg(modbus_ctx_t *ctx, uint16_t addr);

int modbus_process(modbus_ctx_t *ctx,
                   const uint8_t *rx_buf, uint16_t rx_len,
                   uint8_t *tx_buf, uint16_t *tx_len);

uint16_t modbus_crc16(const uint8_t *buf, uint16_t len);

#endif
