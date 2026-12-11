#include "HeaderFiles.h"

/* RS485 端口配置 */

#define RS485_USART        USART1
#define RS485_RCU_USART    RCU_USART1
#define RS485_RCU_GPIO     RCU_GPIOD
#define RS485_RCU_DIR_GPIO RCU_GPIOE
#define RS485_TX_PORT      GPIOD
#define RS485_TX_PIN       GPIO_PIN_5
#define RS485_RX_PORT      GPIOD
#define RS485_RX_PIN       GPIO_PIN_6
#define RS485_GPIO_AF      GPIO_AF_7
#define RS485_DIR_PORT     GPIOE
#define RS485_DIR_PIN      GPIO_PIN_8
#define RS485_BAUDRATE     19200u
#define RS485_IRQ_NUM      USART1_IRQn
#define RS485_BUF_SIZE     256u

#define RS485_DIR_TX()     gpio_bit_set(RS485_DIR_PORT, RS485_DIR_PIN)
#define RS485_DIR_RX()     gpio_bit_reset(RS485_DIR_PORT, RS485_DIR_PIN)

uint8_t rs485_rx_buf[RS485_BUF_SIZE];
volatile uint16_t rs485_rx_len;
volatile uint8_t rs485_frame_ready;

static volatile uint8_t rs485_tx_busy;

/* 初始化串口和方向脚 */
void rs485_init(void)
{
    rcu_periph_clock_enable(RS485_RCU_USART);
    rcu_periph_clock_enable(RS485_RCU_GPIO);
    rcu_periph_clock_enable(RS485_RCU_DIR_GPIO);

    gpio_mode_set(RS485_DIR_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_PULLDOWN, RS485_DIR_PIN);
    gpio_output_options_set(RS485_DIR_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, RS485_DIR_PIN);
    RS485_DIR_RX();

    gpio_af_set(RS485_TX_PORT, RS485_GPIO_AF, RS485_TX_PIN);
    gpio_mode_set(RS485_TX_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, RS485_TX_PIN);
    gpio_output_options_set(RS485_TX_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, RS485_TX_PIN);

    gpio_af_set(RS485_RX_PORT, RS485_GPIO_AF, RS485_RX_PIN);
    gpio_mode_set(RS485_RX_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, RS485_RX_PIN);

    usart_deinit(RS485_USART);
    usart_baudrate_set(RS485_USART, RS485_BAUDRATE);
    usart_word_length_set(RS485_USART, USART_WL_8BIT);
    usart_stop_bit_set(RS485_USART, USART_STB_1BIT);
    usart_parity_config(RS485_USART, USART_PM_NONE);
    usart_hardware_flow_rts_config(RS485_USART, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(RS485_USART, USART_CTS_DISABLE);
    usart_transmit_config(RS485_USART, USART_TRANSMIT_ENABLE);
    usart_receive_config(RS485_USART, USART_RECEIVE_ENABLE);

    rs485_rx_len = 0;
    rs485_frame_ready = 0;
    rs485_tx_busy = 0;

    nvic_irq_enable(RS485_IRQ_NUM, 0, 0);
    usart_interrupt_enable(RS485_USART, USART_INT_RBNE);
    usart_interrupt_enable(RS485_USART, USART_INT_IDLE);
    usart_enable(RS485_USART);
}

/* 发送数据 */
void rs485_send(const uint8_t *buf, uint16_t len)
{
    uint16_t i;
    uint32_t timeout;

    if (buf == NULL || len == 0u) return;

    while (rs485_tx_busy) {
    }
    rs485_tx_busy = 1;

    RS485_DIR_TX();

    for (i = 0; i < len; i++) {
        usart_data_transmit(RS485_USART, buf[i]);
        timeout = 100000u;
        while (RESET == usart_flag_get(RS485_USART, USART_FLAG_TBE)) {
            if (--timeout == 0u) break;
        }
    }

    timeout = 100000u;
    while (RESET == usart_flag_get(RS485_USART, USART_FLAG_TC)) {
        if (--timeout == 0u) break;
    }

    RS485_DIR_RX();
    rs485_tx_busy = 0;
}

/* 接收帧长度 */
uint16_t rs485_rx_available(void)
{
    return rs485_frame_ready ? rs485_rx_len : 0u;
}

/* 取出接收帧 */
void rs485_get_frame(uint8_t *buf, uint16_t len)
{
    uint16_t copy_len;

    if (buf == NULL || len == 0u) return;

    copy_len = (len < rs485_rx_len) ? len : rs485_rx_len;
    memcpy(buf, rs485_rx_buf, copy_len);
    rs485_rx_len = 0;
    rs485_frame_ready = 0;
}

/* 保留接口 */
void rs485_rx_isr(uint8_t byte)
{
    (void)byte;
}

/* 串口接收中断 */
void USART1_IRQHandler(void)
{
    if (usart_interrupt_flag_get(RS485_USART, USART_INT_FLAG_RBNE) != RESET) {
        if (rs485_rx_len < (RS485_BUF_SIZE - 1u)) {
            rs485_rx_buf[rs485_rx_len++] = (uint8_t)usart_data_receive(RS485_USART);
        } else {
            (void)usart_data_receive(RS485_USART);
        }
    }

    if (usart_interrupt_flag_get(RS485_USART, USART_INT_FLAG_IDLE) != RESET) {
        (void)usart_data_receive(RS485_USART);
        if (rs485_rx_len != 0u) {
            rs485_rx_buf[rs485_rx_len] = '\0';
            rs485_frame_ready = 1;
        }
    }
}

/* 修改波特率 */
void rs485_set_baud(uint32_t baud)
{
    usart_disable(RS485_USART);
    usart_baudrate_set(RS485_USART, baud);
    usart_enable(RS485_USART);
}
