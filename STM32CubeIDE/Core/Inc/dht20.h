#ifndef DHT20_H
#define DHT20_H

#include <stdint.h>
#include "stm32f1xx_hal.h"

void dht20_init(I2C_HandleTypeDef *hi2c);
void dht20_process(void);
uint8_t dht20_get_reading(int16_t *temperature_tenths,
                          uint16_t *humidity_tenths);
uint8_t dht20_is_healthy(void);

#endif
