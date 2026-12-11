#ifndef __UART_H__
#define __UART_H__

#include "HeaderFiles.h"

extern char uartRxBuf[64];
extern volatile uint8_t uartRxFlag;

void uart0_init(void);
void USART0_IRQHandler(void);
int  fputc(int ch, FILE *f);

int  fw_update_receive(uint32_t size);

#endif
