#include "lcd.h"
#include <string.h>

#define LCD_COLUMNS       16U
#define LCD_ROWS          2U
#define LCD_I2C_TIMEOUT   50U
#define LCD_BACKLIGHT     0x08U
#define LCD_ENABLE        0x04U
#define LCD_REGISTER_SEL  0x01U

static I2C_HandleTypeDef *lcd_i2c;
static uint8_t lcd_address;
static uint8_t lcd_ready;
static uint8_t line_cache_valid[LCD_ROWS];
static char line_cache[LCD_ROWS][LCD_COLUMNS];

static HAL_StatusTypeDef lcd_write_bytes(const uint8_t *bytes, uint16_t length)
{
  HAL_StatusTypeDef result = HAL_I2C_Master_Transmit(lcd_i2c,
                                                      (uint16_t)(lcd_address << 1),
                                                      (uint8_t *)bytes,
                                                      length,
                                                      LCD_I2C_TIMEOUT);
  if (result != HAL_OK)
  {
    lcd_ready = 0U;
  }

  return result;
}

static void lcd_append_nibble(uint8_t *buffer,
                              uint16_t *length,
                              uint8_t nibble,
                              uint8_t register_select)
{
  uint8_t value = (uint8_t)((nibble & 0xF0U) |
                            LCD_BACKLIGHT |
                            ((register_select != 0U) ? LCD_REGISTER_SEL : 0U));
  buffer[(*length)++] = (uint8_t)(value | LCD_ENABLE);
  buffer[(*length)++] = value;
}

static void lcd_append_byte(uint8_t *buffer,
                            uint16_t *length,
                            uint8_t value,
                            uint8_t register_select)
{
  lcd_append_nibble(buffer, length, value, register_select);
  lcd_append_nibble(buffer, length, (uint8_t)(value << 4), register_select);
}

static HAL_StatusTypeDef lcd_send_nibble(uint8_t nibble)
{
  uint8_t buffer[2];
  uint16_t length = 0U;
  lcd_append_nibble(buffer, &length, nibble, 0U);
  return lcd_write_bytes(buffer, length);
}

static HAL_StatusTypeDef lcd_send_command(uint8_t command)
{
  uint8_t buffer[4];
  uint16_t length = 0U;
  lcd_append_byte(buffer, &length, command, 0U);

  if (lcd_write_bytes(buffer, length) != HAL_OK)
  {
    return HAL_ERROR;
  }

  if ((command == 0x01U) || (command == 0x02U))
  {
    HAL_Delay(2U);
  }

  return HAL_OK;
}

static uint8_t lcd_find_address(void)
{
  static const uint8_t candidates[] =
  {
    0x27U, 0x3FU, 0x26U, 0x25U, 0x24U, 0x23U, 0x22U, 0x21U, 0x20U,
    0x3EU, 0x3DU, 0x3CU, 0x3BU, 0x3AU, 0x39U
  };

  for (uint8_t index = 0U; index < sizeof(candidates); index++)
  {
    if (HAL_I2C_IsDeviceReady(lcd_i2c,
                              (uint16_t)(candidates[index] << 1),
                              1U,
                              5U) == HAL_OK)
    {
      lcd_address = candidates[index];
      return 1U;
    }
  }

  return 0U;
}

HAL_StatusTypeDef lcd_init(I2C_HandleTypeDef *hi2c)
{
  if (hi2c == 0)
  {
    return HAL_ERROR;
  }

  lcd_i2c = hi2c;
  lcd_ready = 0U;
  memset(line_cache_valid, 0, sizeof(line_cache_valid));

  if (lcd_find_address() == 0U)
  {
    return HAL_ERROR;
  }

  HAL_Delay(50U);
  if ((lcd_send_nibble(0x30U) != HAL_OK))
  {
    return HAL_ERROR;
  }
  HAL_Delay(5U);
  if (lcd_send_nibble(0x30U) != HAL_OK)
  {
    return HAL_ERROR;
  }
  HAL_Delay(1U);
  if (lcd_send_nibble(0x30U) != HAL_OK)
  {
    return HAL_ERROR;
  }
  HAL_Delay(1U);
  if (lcd_send_nibble(0x20U) != HAL_OK)
  {
    return HAL_ERROR;
  }
  HAL_Delay(1U);

  lcd_ready = 1U;
  if ((lcd_send_command(0x28U) != HAL_OK) ||
      (lcd_send_command(0x08U) != HAL_OK) ||
      (lcd_send_command(0x01U) != HAL_OK) ||
      (lcd_send_command(0x06U) != HAL_OK) ||
      (lcd_send_command(0x0CU) != HAL_OK))
  {
    return HAL_ERROR;
  }

  return HAL_OK;
}

HAL_StatusTypeDef lcd_write_line(uint8_t row, const char *text)
{
  uint8_t buffer[4U * (LCD_COLUMNS + 1U)];
  char formatted[LCD_COLUMNS];
  uint16_t length = 0U;

  if ((lcd_ready == 0U) || (text == 0) || (row >= LCD_ROWS))
  {
    return HAL_ERROR;
  }

  memset(formatted, ' ', sizeof(formatted));
  for (uint8_t index = 0U; (index < LCD_COLUMNS) && (text[index] != '\0'); index++)
  {
    formatted[index] = text[index];
  }

  if ((line_cache_valid[row] != 0U) &&
      (memcmp(line_cache[row], formatted, sizeof(formatted)) == 0))
  {
    return HAL_OK;
  }

  lcd_append_byte(buffer,
                  &length,
                  (row == 0U) ? 0x80U : 0xC0U,
                  0U);
  for (uint8_t index = 0U; index < LCD_COLUMNS; index++)
  {
    lcd_append_byte(buffer, &length, (uint8_t)formatted[index], 1U);
  }

  if (lcd_write_bytes(buffer, length) != HAL_OK)
  {
    return HAL_ERROR;
  }

  memcpy(line_cache[row], formatted, sizeof(formatted));
  line_cache_valid[row] = 1U;
  return HAL_OK;
}

uint8_t lcd_is_ready(void)
{
  return lcd_ready;
}
