#ifndef LCD_H
#define LCD_H

#include "stm32f1xx_hal.h"

HAL_StatusTypeDef lcd_init(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef lcd_write_line(uint8_t row, const char *text);
uint8_t lcd_is_ready(void);

#endif
