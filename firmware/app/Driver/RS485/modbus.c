#include "HeaderFiles.h"
#include <string.h>

static const uint16_t crc16_table[256] = {
    0x0000,0xC0C1,0xC181,0x0140,0xC301,0x03C0,0x0280,0xC241,
    0xC601,0x06C0,0x0780,0xC741,0x0500,0xC5C1,0xC481,0x0440,
    0xCC01,0x0CC0,0x0D80,0xCD41,0x0F00,0xCFC1,0xCE81,0x0E40,
    0x0A00,0xCAC1,0xCB81,0x0B40,0xC901,0x09C0,0x0880,0xC841,
    0xD801,0x18C0,0x1980,0xD941,0x1B00,0xDBC1,0xDA81,0x1A40,
    0x1E00,0xDEC1,0xDF81,0x1F40,0xDD01,0x1DC0,0x1C80,0xDC41,
    0x1400,0xD4C1,0xD581,0x1540,0xD701,0x17C0,0x1680,0xD641,
    0xD201,0x12C0,0x1380,0xD341,0x1100,0xD1C1,0xD081,0x1040,
    0xF001,0x30C0,0x3180,0xF141,0x3300,0xF3C1,0xF281,0x3240,
    0x3600,0xF6C1,0xF781,0x3740,0xF501,0x35C0,0x3480,0xF441,
    0x3C00,0xFCC1,0xFD81,0x3D40,0xFF01,0x3FC0,0x3E80,0xFE41,
    0xFA01,0x3AC0,0x3B80,0xFB41,0x3900,0xF9C1,0xF881,0x3840,
    0x2800,0xE8C1,0xE981,0x2940,0xEB01,0x2BC0,0x2A80,0xEA41,
    0xEE01,0x2EC0,0x2F80,0xEF41,0x2D00,0xEDC1,0xEC81,0x2C40,
    0xE401,0x24C0,0x2580,0xE541,0x2700,0xE7C1,0xE681,0x2640,
    0x2200,0xE2C1,0xE381,0x2340,0xE101,0x21C0,0x2080,0xE041,
    0xA001,0x60C0,0x6180,0xA141,0x6300,0xA3C1,0xA281,0x6240,
    0x6600,0xA6C1,0xA781,0x6740,0xA501,0x65C0,0x6480,0xA441,
    0x6C00,0xACC1,0xAD81,0x6D40,0xAF01,0x6FC0,0x6E80,0xAE41,
    0xAA01,0x6AC0,0x6B80,0xAB41,0x6900,0xA9C1,0xA881,0x6840,
    0x7800,0xB8C1,0xB981,0x7940,0xBB01,0x7BC0,0x7A80,0xBA41,
    0xBE01,0x7EC0,0x7F80,0xBF41,0x7D00,0xBDC1,0xBC81,0x7C40,
    0xB401,0x74C0,0x7580,0xB541,0x7700,0xB7C1,0xB681,0x7640,
    0x7200,0xB2C1,0xB381,0x7340,0xB101,0x71C0,0x7080,0xB041,
    0x5000,0x90C1,0x9181,0x5140,0x9301,0x53C0,0x5280,0x9241,
    0x9601,0x56C0,0x5780,0x9741,0x5500,0x95C1,0x9481,0x5440,
    0x9C01,0x5CC0,0x5D80,0x9D41,0x5F00,0x9FC1,0x9E81,0x5E40,
    0x5A00,0x9AC1,0x9B81,0x5B40,0x9901,0x59C0,0x5880,0x9841,
    0x8801,0x48C0,0x4980,0x8941,0x4B00,0x8BC1,0x8A81,0x4A40,
    0x4E00,0x8EC1,0x8F81,0x4F40,0x8D01,0x4DC0,0x4C80,0x8C41,
    0x4400,0x84C1,0x8581,0x4540,0x8701,0x47C0,0x4680,0x8641,
    0x8201,0x42C0,0x4380,0x8341,0x4100,0x81C1,0x8081,0x4040
};

uint16_t modbus_crc16(const uint8_t *buf, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    while (len--) {
        uint8_t idx = (crc ^ (*buf++)) & 0xFF;
        crc = (crc >> 8) ^ crc16_table[idx];
    }
    return crc;
}

void modbus_init(modbus_ctx_t *ctx, uint8_t slave_addr)
{
    if (!ctx) return;
    memset(ctx->regs, 0, sizeof(ctx->regs));
    ctx->slave_addr = slave_addr;
}

void modbus_set_reg(modbus_ctx_t *ctx, uint16_t addr, uint16_t value)
{
    if (!ctx || addr >= MODBUS_REG_COUNT) return;
    if (addr == MODBUS_REG_ADC_RAW) return;
    ctx->regs[addr] = value;
}

uint16_t modbus_get_reg(modbus_ctx_t *ctx, uint16_t addr)
{
    if (!ctx || addr >= MODBUS_REG_COUNT) return 0;
    return ctx->regs[addr];
}

static uint16_t build_exception(uint8_t slave, uint8_t func, uint8_t exp_code,
                                uint8_t *tx_buf)
{
    tx_buf[0] = slave;
    tx_buf[1] = func | 0x80;
    tx_buf[2] = exp_code;
    uint16_t crc = modbus_crc16(tx_buf, 3);
    tx_buf[3] = crc & 0xFF;
    tx_buf[4] = crc >> 8;
    return 5;
}

static uint16_t handle_read_holding(modbus_ctx_t *ctx,
                                    const uint8_t *rx_buf,
                                    uint8_t *tx_buf)
{
    uint16_t start_addr = ((uint16_t)rx_buf[2] << 8) | rx_buf[3];
    uint16_t quantity   = ((uint16_t)rx_buf[4] << 8) | rx_buf[5];

    if (start_addr >= MODBUS_REG_COUNT ||
        quantity == 0 ||
        quantity > 125 ||
        (start_addr + quantity) > MODBUS_REG_COUNT) {
        return build_exception(ctx->slave_addr, MODBUS_FC_READ_HOLDING,
                               MODBUS_EXP_ILLEGAL_ADDR, tx_buf);
    }

    uint16_t byte_count = quantity * 2;
    tx_buf[0] = ctx->slave_addr;
    tx_buf[1] = MODBUS_FC_READ_HOLDING;
    tx_buf[2] = (uint8_t)byte_count;

    for (uint16_t i = 0; i < quantity; i++) {
        uint16_t val = ctx->regs[start_addr + i];
        tx_buf[3 + i * 2]     = val >> 8;
        tx_buf[3 + i * 2 + 1] = val & 0xFF;
    }

    uint16_t resp_len = 3 + byte_count;
    uint16_t crc = modbus_crc16(tx_buf, resp_len);
    tx_buf[resp_len]     = crc & 0xFF;
    tx_buf[resp_len + 1] = crc >> 8;

    return resp_len + 2;
}

static uint16_t handle_write_single(modbus_ctx_t *ctx,
                                    const uint8_t *rx_buf,
                                    uint8_t *tx_buf)
{
    uint16_t reg_addr = ((uint16_t)rx_buf[2] << 8) | rx_buf[3];
    uint16_t reg_val  = ((uint16_t)rx_buf[4] << 8) | rx_buf[5];

    if (reg_addr >= MODBUS_REG_COUNT) {
        return build_exception(ctx->slave_addr, MODBUS_FC_WRITE_SINGLE,
                               MODBUS_EXP_ILLEGAL_ADDR, tx_buf);
    }

    if (reg_addr == MODBUS_REG_ADC_RAW) {
        return build_exception(ctx->slave_addr, MODBUS_FC_WRITE_SINGLE,
                               MODBUS_EXP_ILLEGAL_DATA, tx_buf);
    }

    ctx->regs[reg_addr] = reg_val;

    memcpy(tx_buf, rx_buf, 6);
    uint16_t crc = modbus_crc16(tx_buf, 6);
    tx_buf[6] = crc & 0xFF;
    tx_buf[7] = crc >> 8;

    return 8;
}

static uint16_t handle_write_multiple(modbus_ctx_t *ctx,
                                       const uint8_t *rx_buf, uint16_t rx_len,
                                       uint8_t *tx_buf)
{
    uint16_t start_addr = ((uint16_t)rx_buf[2] << 8) | rx_buf[3];
    uint16_t quantity   = ((uint16_t)rx_buf[4] << 8) | rx_buf[5];
    uint8_t  byte_count = rx_buf[6];

    if (rx_len < 9 || byte_count != quantity * 2 ||
        rx_len != (uint16_t)(9 + byte_count)) {
        return build_exception(ctx->slave_addr, MODBUS_FC_WRITE_MULTIPLE,
                               MODBUS_EXP_ILLEGAL_DATA, tx_buf);
    }

    if (start_addr >= MODBUS_REG_COUNT ||
        quantity == 0 ||
        quantity > 123 ||
        (start_addr + quantity) > MODBUS_REG_COUNT) {
        return build_exception(ctx->slave_addr, MODBUS_FC_WRITE_MULTIPLE,
                               MODBUS_EXP_ILLEGAL_ADDR, tx_buf);
    }

    for (uint16_t i = 0; i < quantity; i++) {
        if ((start_addr + i) == MODBUS_REG_ADC_RAW) {
            return build_exception(ctx->slave_addr, MODBUS_FC_WRITE_MULTIPLE,
                                   MODBUS_EXP_ILLEGAL_DATA, tx_buf);
        }
    }

    for (uint16_t i = 0; i < quantity; i++) {
        uint16_t val = ((uint16_t)rx_buf[7 + i * 2] << 8)
                     |  rx_buf[7 + i * 2 + 1];
        ctx->regs[start_addr + i] = val;
    }

    memcpy(tx_buf, rx_buf, 6);
    uint16_t crc = modbus_crc16(tx_buf, 6);
    tx_buf[6] = crc & 0xFF;
    tx_buf[7] = crc >> 8;

    return 8;
}

int modbus_process(modbus_ctx_t *ctx,
                   const uint8_t *rx_buf, uint16_t rx_len,
                   uint8_t *tx_buf, uint16_t *tx_len)
{
    *tx_len = 0;

    if (!ctx || !rx_buf || !tx_buf || !tx_len || rx_len < 4) {
        return -1;
    }

    uint16_t rx_crc = ((uint16_t)rx_buf[rx_len - 1] << 8)
                    |  rx_buf[rx_len - 2];
    uint16_t calc_crc = modbus_crc16(rx_buf, rx_len - 2);
    if (rx_crc != calc_crc) {
        return -1;
    }

    uint8_t addr = rx_buf[0];
    if (addr == 0) {
        uint8_t func = rx_buf[1];
        if (func == MODBUS_FC_WRITE_SINGLE) {
            uint16_t reg_addr = ((uint16_t)rx_buf[2] << 8) | rx_buf[3];
            uint16_t reg_val  = ((uint16_t)rx_buf[4] << 8) | rx_buf[5];
            if (reg_addr < MODBUS_REG_COUNT &&
                reg_addr != MODBUS_REG_ADC_RAW) {
                ctx->regs[reg_addr] = reg_val;
            }
            *tx_len = 0;
            return 0;
        }
        if (func == MODBUS_FC_WRITE_MULTIPLE) {
            uint16_t start_addr = ((uint16_t)rx_buf[2] << 8) | rx_buf[3];
            uint16_t quantity   = ((uint16_t)rx_buf[4] << 8) | rx_buf[5];
            uint8_t  byte_count = rx_buf[6];
            if (byte_count == quantity * 2 &&
                start_addr < MODBUS_REG_COUNT && quantity > 0 &&
                (start_addr + quantity) <= MODBUS_REG_COUNT) {
                for (uint16_t i = 0; i < quantity; i++) {
                    uint16_t r = start_addr + i;
                    if (r == MODBUS_REG_ADC_RAW) continue;
                    ctx->regs[r] = ((uint16_t)rx_buf[7 + i * 2] << 8)
                                 |  rx_buf[7 + i * 2 + 1];
                }
            }
            *tx_len = 0;
            return 0;
        }
        *tx_len = 0;
        return 0;
    }
    if (addr != ctx->slave_addr) {
        return -2;
    }

    uint8_t func = rx_buf[1];

    switch (func) {

        case MODBUS_FC_READ_HOLDING:
            if (rx_len < 8) return -1;
            *tx_len = handle_read_holding(ctx, rx_buf, tx_buf);
            return 0;

        case MODBUS_FC_WRITE_SINGLE:
            if (rx_len < 8) return -1;
            *tx_len = handle_write_single(ctx, rx_buf, tx_buf);
            return 0;

        case MODBUS_FC_WRITE_MULTIPLE:
            if (rx_len < 9) return -1;
            *tx_len = handle_write_multiple(ctx, rx_buf, rx_len, tx_buf);
            return 0;

        default:
            *tx_len = build_exception(ctx->slave_addr, func,
                                      MODBUS_EXP_ILLEGAL_FC, tx_buf);
            return -3;
    }
}
