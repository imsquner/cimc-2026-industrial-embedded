#include "HeaderFiles.h"

char uartRxBuf[64];
volatile uint8_t uartRxFlag = 0;

void uart0_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART0);

    gpio_af_set(GPIOA, GPIO_AF_7, GPIO_PIN_9 | GPIO_PIN_10);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_9 | GPIO_PIN_10);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);

    usart_deinit(USART0);
    usart_baudrate_set(USART0, 115200U);
    usart_word_length_set(USART0, USART_WL_8BIT);
    usart_stop_bit_set(USART0, USART_STB_1BIT);
    usart_parity_config(USART0, USART_PM_NONE);
    usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE);
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);
    usart_enable(USART0);

    nvic_irq_enable(USART0_IRQn, 0, 0);
    usart_interrupt_enable(USART0, USART_INT_RBNE);
}

void USART0_IRQHandler(void)
{
    static uint8_t idx = 0;

    if (RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_RBNE)) {
        char ch = usart_data_receive(USART0);

        if (ch == '\n' || ch == '\r') {
            if (idx != 0) {
                uartRxBuf[idx] = '\0';
                uartRxFlag = 1;
                idx = 0;
            }
        } else {
            if (idx < sizeof(uartRxBuf) - 1) {
                uartRxBuf[idx++] = ch;
            } else {
                idx = 0;
            }
        }
        usart_interrupt_flag_clear(USART0, USART_INT_FLAG_RBNE);
    }
}

int fputc(int ch, FILE *f)
{
    usart_data_transmit(USART0, (uint8_t)ch);
    while (RESET == usart_flag_get(USART0, USART_FLAG_TBE));
    return ch;
}

static int uart_poll_byte(uint8_t *out, int first)
{
    uint32_t timeout = first ? 3600000000U : 360000000U;
    uint32_t wdt_tick = 0;
    while (RESET == usart_flag_get(USART0, USART_FLAG_RBNE)) {
        if (--timeout == 0) return 0;
        if (++wdt_tick > 3000000) {
            wdt_feed();
            wdt_tick = 0;
        }
    }
    *out = usart_data_receive(USART0);
    return 1;
}

int fw_update_receive(uint32_t size)
{
    if (size == 0 || size > 0x20000) return -1;

    printf("Erasing download area...\r\n");
    rom_erase_sector(SECTOR_DOWNLOAD);

    printf("Waiting for %lu bytes...\r\n", size);

    usart_interrupt_disable(USART0, USART_INT_RBNE);

    while (RESET != usart_flag_get(USART0, USART_FLAG_RBNE))
        usart_data_receive(USART0);

    uint32_t fw_addr = DOWNLOAD_START + 12;
    uint32_t count = 0;
    uint32_t crc  = 0xFFFFFFFF;
    uint8_t  buf[256];
    uint8_t  buf_idx = 0;

    int first = 1;
    while (count < size) {
        uint8_t byte;
        if (!uart_poll_byte(&byte, first)) {
            printf("Timeout @ %lu/%lu\r\n", count, size);
            return -1;
        }
        first = 0;
        buf[buf_idx++] = byte;
        crc = crc32_tab[(crc ^ byte) & 0xFF] ^ (crc >> 8);
        count++;

        if (buf_idx >= 256 || count == size) {
            rom_write_bytes(fw_addr, buf, buf_idx);
            fw_addr += buf_idx;
            buf_idx = 0;
        }
        wdt_feed();
    }

    usart_interrupt_enable(USART0, USART_INT_RBNE);

    crc ^= 0xFFFFFFFF;
    printf("\r\nReceived: %lu bytes, CRC32=0x%08lX\r\n", count, crc);

    uint32_t header[3];
    header[0] = BOOT_MAGIC;
    header[1] = size;
    header[2] = crc;
    rom_write_word(DOWNLOAD_START,      header[0]);
    rom_write_word(DOWNLOAD_START + 4,  header[1]);
    rom_write_word(DOWNLOAD_START + 8,  header[2]);

    printf("Committing & rebooting...\r\n");
    delay_1ms(100);
    mcu_software_reset();
    return 0;
}
