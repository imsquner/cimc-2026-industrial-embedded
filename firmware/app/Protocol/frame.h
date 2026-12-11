#ifndef __FRAME_H__
#define __FRAME_H__

#include <stdint.h>

/* 通信协议帧 */

#define FRAME_START      0xA5B6
#define FRAME_END        0xB6A5
#define FRAME_VER        0x02
#define FRAME_CONTENT_MAX  256
#define FRAME_BIN_MAX     (13 + FRAME_CONTENT_MAX)
#define FRAME_ASCII_MAX   (FRAME_BIN_MAX * 2 + 1)

#define FRAME_TYPE_CMD     0x01
#define FRAME_TYPE_RSP     0x02
#define FRAME_TYPE_SPECIAL 0x05
#define FRAME_TYPE_ERROR   0xFF

#define CMD_HEARTBEAT      0x8888
#define CMD_BROADCAST      0xFFFF
#define CMD_ERROR_RSP      0xEEEE

/* 帧内容 */
typedef struct {
    uint16_t id;
    uint8_t  type;
    uint16_t cmd;
    uint8_t  len;
    uint16_t content[128];
} frame_t;

/* 帧接口 */
int frame_parse_ascii(const char *ascii, frame_t *out);
int frame_build(const frame_t *f, char *out, int out_max);

uint16_t frame_crc16(const uint8_t *data, int len);

void hex_to_bytes(const char *hex, uint8_t *bytes, int n);
void bytes_to_hex(const uint8_t *bytes, char *hex, int n);

#endif
