#ifndef __AD3344_H__
#define __AD3344_H__

#include <stdint.h>

#define AD3344_SPI          SPI1
#define AD3344_RCU_SPI      RCU_SPI1
#define AD3344_RCU_GPIO     RCU_GPIOB

#define AD3344_SCK_PORT     GPIOB		//PB13
#define AD3344_SCK_PIN      GPIO_PIN_13
#define AD3344_MOSI_PORT    GPIOB		//PB15
#define AD3344_MOSI_PIN     GPIO_PIN_15
#define AD3344_MISO_PORT    GPIOB		//PB14
#define AD3344_MISO_PIN     GPIO_PIN_14
#define AD3344_GPIO_AF      GPIO_AF_5	//SPI1 = AF5

#define AD3344_CS_PORT      GPIOB		//PB12
#define AD3344_CS_PIN       GPIO_PIN_12

typedef enum {
    AD3344_RANGE_6144 = 0,
    AD3344_RANGE_4096 = 1,
    AD3344_RANGE_2048 = 2,
    AD3344_RANGE_1024 = 3,
    AD3344_RANGE_512  = 4,
    AD3344_RANGE_256  = 5,
} ad3344_range_t;

void ad3344_init(void);
void ad3344_start_conversion(uint8_t channel, ad3344_range_t range, uint8_t rate);
uint8_t ad3344_data_ready(void);
int16_t ad3344_read_data(void);
int16_t ad3344_read_raw_once(uint8_t channel, ad3344_range_t range, uint8_t rate, uint8_t *ok);
int16_t ad3344_read_raw_stable(uint8_t *ok);
float ad3344_raw_to_mv(int16_t raw_val, ad3344_range_t range);

#endif
