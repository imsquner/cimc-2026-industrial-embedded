#include "HeaderFiles.h"

/* ad3344 */

/* cfg bit */
#define CFG_SS           (1 << 15)
#define CFG_MUX_SHIFT    12
#define CFG_PGA_SHIFT    9
#define CFG_MODE         (1 << 8)
#define CFG_DR_SHIFT     5

static uint16_t s_current_config = 0x858B;

/* pga */
static const uint16_t pga_bits[] = {
    0x0000,
    0x0200,
    0x0400,
    0x0600,
    0x0800,
    0x0A00,
};

/* fs, mV */
static const float pga_fullscale_mv[] = {
    6144.0f,
    4096.0f,
    2048.0f,
    1024.0f,
    512.0f,
    256.0f,
};

/* SPI 16bit */
static uint16_t ad3344_spi_txrx16(uint16_t data)
{
    uint32_t timeout = 10000;

    while (RESET == spi_i2s_flag_get(AD3344_SPI, SPI_FLAG_TBE)) {
        if (--timeout == 0) break;
    }

    spi_i2s_data_transmit(AD3344_SPI, data);

    timeout = 10000;
    while (RESET == spi_i2s_flag_get(AD3344_SPI, SPI_FLAG_RBNE)) {
        if (--timeout == 0) break;
    }

    timeout = 10000;
    while (SET == spi_i2s_flag_get(AD3344_SPI, SPI_FLAG_TRANS)) {
        if (--timeout == 0) break;
    }

    return spi_i2s_data_receive(AD3344_SPI);
}

/* 组配置字 */
static uint16_t ad3344_make_config(uint8_t channel, ad3344_range_t range, uint8_t rate)
{
    return CFG_SS
         | ((uint16_t)channel << CFG_MUX_SHIFT)
         | pga_bits[range]
         | CFG_MODE
         | ((uint16_t)rate << CFG_DR_SHIFT)
         | 0x0B;
}

/* ADC 初始化 */
void ad3344_init(void)
{
    rcu_periph_clock_enable(AD3344_RCU_GPIO);
    rcu_periph_clock_enable(AD3344_RCU_SPI);

    gpio_af_set(AD3344_SCK_PORT,  AD3344_GPIO_AF, AD3344_SCK_PIN);
    gpio_af_set(AD3344_MOSI_PORT, AD3344_GPIO_AF, AD3344_MOSI_PIN);
    gpio_af_set(AD3344_MISO_PORT, AD3344_GPIO_AF, AD3344_MISO_PIN);

    gpio_mode_set(AD3344_SCK_PORT,  GPIO_MODE_AF, GPIO_PUPD_NONE,  AD3344_SCK_PIN);
    gpio_mode_set(AD3344_MOSI_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE,  AD3344_MOSI_PIN);
    gpio_mode_set(AD3344_MISO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE,  AD3344_MISO_PIN);

    gpio_output_options_set(AD3344_SCK_PORT,  GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, AD3344_SCK_PIN);
    gpio_output_options_set(AD3344_MOSI_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, AD3344_MOSI_PIN);

    gpio_mode_set(AD3344_CS_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, AD3344_CS_PIN);
    gpio_output_options_set(AD3344_CS_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, AD3344_CS_PIN);
    gpio_bit_set(AD3344_CS_PORT, AD3344_CS_PIN);

    spi_parameter_struct spi_init_struct;
    spi_struct_para_init(&spi_init_struct);

    spi_init_struct.trans_mode = SPI_TRANSMODE_FULLDUPLEX;
    spi_init_struct.device_mode = SPI_MASTER;
    spi_init_struct.frame_size = SPI_FRAMESIZE_16BIT;
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_2EDGE;
    spi_init_struct.nss = SPI_NSS_SOFT;
    spi_init_struct.prescale = SPI_PSC_64;
    spi_init_struct.endian = SPI_ENDIAN_MSB;

    spi_init(AD3344_SPI, &spi_init_struct);
    spi_enable(AD3344_SPI);

    gpio_bit_reset(AD3344_CS_PORT, AD3344_CS_PIN);
    ad3344_spi_txrx16(0x858B);
    gpio_bit_set(AD3344_CS_PORT, AD3344_CS_PIN);

    gpio_bit_reset(AD3344_CS_PORT, AD3344_CS_PIN);
    delay_1ms(1); ad3344_spi_txrx16(0x8100);
    delay_1ms(1); ad3344_spi_txrx16(0x0012);
    delay_1ms(1); ad3344_spi_txrx16(0xACCA);
    delay_1ms(1); gpio_bit_set(AD3344_CS_PORT, AD3344_CS_PIN); delay_1ms(1);

    gpio_bit_reset(AD3344_CS_PORT, AD3344_CS_PIN);
    delay_1ms(1); ad3344_spi_txrx16(0x8106);
    delay_1ms(1); ad3344_spi_txrx16(0x0014);
    delay_1ms(1);
    uint16_t rdval = ad3344_spi_txrx16(0x0000);
    delay_1ms(1); gpio_bit_set(AD3344_CS_PORT, AD3344_CS_PIN); delay_1ms(1);

    gpio_bit_reset(AD3344_CS_PORT, AD3344_CS_PIN);
    delay_1ms(1); ad3344_spi_txrx16(0x8100);
    delay_1ms(1); ad3344_spi_txrx16(0x0014);
    delay_1ms(1); ad3344_spi_txrx16(rdval | 0x0040);
    delay_1ms(1); gpio_bit_set(AD3344_CS_PORT, AD3344_CS_PIN); delay_1ms(1);
}

/* SPI 恢复 */
static void ad3344_spi_reconfig(void)
{
    spi_parameter_struct spi_init_struct;
    spi_struct_para_init(&spi_init_struct);
    spi_init_struct.trans_mode = SPI_TRANSMODE_FULLDUPLEX;
    spi_init_struct.device_mode = SPI_MASTER;
    spi_init_struct.frame_size = SPI_FRAMESIZE_16BIT;
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_2EDGE;
    spi_init_struct.nss = SPI_NSS_SOFT;
    spi_init_struct.prescale = SPI_PSC_64;
    spi_init_struct.endian = SPI_ENDIAN_MSB;
    spi_init(AD3344_SPI, &spi_init_struct);
    spi_enable(AD3344_SPI);
}

/* 启动转换 */
void ad3344_start_conversion(uint8_t channel, ad3344_range_t range, uint8_t rate)
{
    ad3344_spi_reconfig();

    s_current_config = ad3344_make_config(channel, range, rate);

    gpio_bit_reset(AD3344_CS_PORT, AD3344_CS_PIN);
    ad3344_spi_txrx16(s_current_config);
    gpio_bit_set(AD3344_CS_PORT, AD3344_CS_PIN);
}

uint8_t ad3344_data_ready(void)
{
    return (gpio_input_bit_get(AD3344_MISO_PORT, AD3344_MISO_PIN) == RESET)
           ? 1 : 0;
}

/* 读原始值 */
int16_t ad3344_read_data(void)
{
    ad3344_spi_reconfig();
    gpio_bit_reset(AD3344_CS_PORT, AD3344_CS_PIN);
    uint16_t raw = ad3344_spi_txrx16(s_current_config);
    gpio_bit_set(AD3344_CS_PORT, AD3344_CS_PIN);

    return (int16_t)raw;
}

int16_t ad3344_read_raw_once(uint8_t channel, ad3344_range_t range, uint8_t rate, uint8_t *ok)
{
    int16_t raw;

    if (ok) *ok = 0;

    ad3344_start_conversion(channel, range, rate);
    delay_1ms(12);
    raw = ad3344_read_data();

    if (ok) *ok = 1;
    return raw;
}

/* AIN0 稳定读数 */
int16_t ad3344_read_raw_stable(uint8_t *ok)
{
    uint8_t one_ok = 0;
    uint8_t all_ok = 1;
    int16_t raw = 0;
    int i;

    for (i = 0; i < 5; i++) {
        raw = ad3344_read_raw_once(4, AD3344_RANGE_4096, 4, &one_ok);
        if (!one_ok) all_ok = 0;
        delay_1ms(20);
    }

    if (ok) *ok = all_ok;
    return raw;
}

float ad3344_raw_to_mv(int16_t raw_val, ad3344_range_t range)
{
    float fs_mv = pga_fullscale_mv[range];
    return (float)raw_val * fs_mv / 32768.0f;
}
