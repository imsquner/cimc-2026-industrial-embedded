/* RS485 ½Ó¿Ú */

#ifndef __RS485_H__
#define __RS485_H__

#include <stdint.h>

void rs485_init(void);
void rs485_send(const uint8_t *buf, uint16_t len);
uint16_t rs485_rx_available(void);
void rs485_get_frame(uint8_t *buf, uint16_t len);

extern volatile uint8_t rs485_frame_ready;
extern uint8_t  rs485_rx_buf[256];
extern volatile uint16_t rs485_rx_len;

void rs485_set_baud(uint32_t baud);

#endif
