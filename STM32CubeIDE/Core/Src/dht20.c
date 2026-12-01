#include "dht20.h"

#define DHT20_ADDRESS                 0x38U
#define DHT20_POWER_ON_DELAY_MS       100U
#define DHT20_MEASUREMENT_INTERVAL_MS 2000U
#define DHT20_CONVERSION_TIME_MS      80U
#define DHT20_CONVERSION_TIMEOUT_MS   500U
#define DHT20_RETRY_INTERVAL_MS       1000U

typedef enum
{
  DHT20_POWER_ON_WAIT = 0,
  DHT20_CALIBRATING,
  DHT20_IDLE,
  DHT20_MEASURING
} dht20_state_t;

static I2C_HandleTypeDef *dht20_i2c;
static dht20_state_t dht20_state;
static uint32_t next_action_ms;
static uint32_t calibration_deadline_ms;
static uint32_t conversion_deadline_ms;
static uint32_t next_measurement_ms;
static uint8_t reading_valid;
static uint8_t sensor_fault;
static int16_t temperature_tenths;
static uint16_t humidity_tenths;

static uint8_t dht20_time_reached(uint32_t now, uint32_t deadline)
{
  return ((int32_t)(now - deadline) >= 0) ? 1U : 0U;
}

static HAL_StatusTypeDef dht20_read_status(uint8_t *status)
{
  uint8_t command = 0x71U;
  HAL_StatusTypeDef result = HAL_I2C_Master_Transmit(dht20_i2c,
                                                      (uint16_t)(DHT20_ADDRESS << 1),
                                                      &command,
                                                      1U,
                                                      20U);
  if (result != HAL_OK)
  {
    return result;
  }

  return HAL_I2C_Master_Receive(dht20_i2c,
                                (uint16_t)(DHT20_ADDRESS << 1),
                                status,
                                1U,
                                20U);
}

static HAL_StatusTypeDef dht20_start_calibration(uint32_t now)
{
  uint8_t command[3] = {0xBEU, 0x08U, 0x00U};
  HAL_StatusTypeDef result = HAL_I2C_Master_Transmit(dht20_i2c,
                                                      (uint16_t)(DHT20_ADDRESS << 1),
                                                      command,
                                                      sizeof(command),
                                                      20U);

  if (result == HAL_OK)
  {
    dht20_state = DHT20_CALIBRATING;
    calibration_deadline_ms = now + DHT20_RETRY_INTERVAL_MS;
    next_action_ms = now + 10U;
  }
  else
  {
    sensor_fault = 1U;
    dht20_state = DHT20_POWER_ON_WAIT;
    next_action_ms = now + DHT20_RETRY_INTERVAL_MS;
  }

  return result;
}

static uint8_t dht20_crc_valid(const uint8_t data[7])
{
  uint8_t crc = 0xFFU;

  for (uint8_t index = 0U; index < 6U; index++)
  {
    crc ^= data[index];
    for (uint8_t bit = 0U; bit < 8U; bit++)
    {
      crc = ((crc & 0x80U) != 0U) ?
            (uint8_t)((crc << 1) ^ 0x31U) :
            (uint8_t)(crc << 1);
    }
  }

  return (crc == data[6]) ? 1U : 0U;
}

void dht20_init(I2C_HandleTypeDef *hi2c)
{
  dht20_i2c = hi2c;
  dht20_state = DHT20_POWER_ON_WAIT;
  next_action_ms = HAL_GetTick() + DHT20_POWER_ON_DELAY_MS;
  calibration_deadline_ms = 0U;
  conversion_deadline_ms = 0U;
  next_measurement_ms = 0U;
  reading_valid = 0U;
  sensor_fault = 0U;
  temperature_tenths = 0;
  humidity_tenths = 0U;
}

void dht20_process(void)
{
  uint32_t now = HAL_GetTick();

  if ((dht20_i2c == 0) || (dht20_time_reached(now, next_action_ms) == 0U))
  {
    return;
  }

  if ((dht20_state == DHT20_POWER_ON_WAIT) ||
      (dht20_state == DHT20_CALIBRATING))
  {
    uint8_t status;
    HAL_StatusTypeDef result = dht20_read_status(&status);

    if (result != HAL_OK)
    {
      sensor_fault = 1U;
      dht20_state = DHT20_POWER_ON_WAIT;
      next_action_ms = now + DHT20_RETRY_INTERVAL_MS;
      return;
    }

    if ((status & 0x80U) != 0U)
    {
      next_action_ms = now + 10U;
      return;
    }

    if ((status & 0x08U) == 0U)
    {
      if ((dht20_state == DHT20_POWER_ON_WAIT) ||
          (dht20_time_reached(now, calibration_deadline_ms) != 0U))
      {
        (void)dht20_start_calibration(now);
      }
      else
      {
        next_action_ms = now + 10U;
      }
      return;
    }

    dht20_state = DHT20_IDLE;
    next_measurement_ms = now;
    sensor_fault = 0U;
  }

  if ((dht20_state == DHT20_IDLE) &&
      (dht20_time_reached(now, next_measurement_ms) != 0U))
  {
    uint8_t command[3] = {0xACU, 0x33U, 0x00U};
    HAL_StatusTypeDef result = HAL_I2C_Master_Transmit(dht20_i2c,
                                                        (uint16_t)(DHT20_ADDRESS << 1),
                                                        command,
                                                        sizeof(command),
                                                        20U);

    if (result == HAL_OK)
    {
      dht20_state = DHT20_MEASURING;
      next_action_ms = now + DHT20_CONVERSION_TIME_MS;
      conversion_deadline_ms = now + DHT20_CONVERSION_TIMEOUT_MS;
    }
    else
    {
      sensor_fault = 1U;
      next_measurement_ms = now + DHT20_MEASUREMENT_INTERVAL_MS;
    }
    return;
  }

  if ((dht20_state == DHT20_MEASURING) &&
      (dht20_time_reached(now, next_action_ms) != 0U))
  {
    uint8_t data[7];
    HAL_StatusTypeDef result = HAL_I2C_Master_Receive(dht20_i2c,
                                                       (uint16_t)(DHT20_ADDRESS << 1),
                                                       data,
                                                       sizeof(data),
                                                       20U);

    if ((result != HAL_OK) ||
        (((data[0] & 0x80U) != 0U) &&
         (dht20_time_reached(now, conversion_deadline_ms) != 0U)))
    {
      sensor_fault = 1U;
      dht20_state = DHT20_IDLE;
      next_measurement_ms = now + DHT20_MEASUREMENT_INTERVAL_MS;
      return;
    }

    if ((data[0] & 0x80U) != 0U)
    {
      next_action_ms = now + 10U;
      return;
    }

    if (dht20_crc_valid(data) == 0U)
    {
      sensor_fault = 1U;
      dht20_state = DHT20_IDLE;
      next_measurement_ms = now + DHT20_MEASUREMENT_INTERVAL_MS;
      return;
    }

    uint32_t raw_humidity =
        (((uint32_t)data[1] << 16) |
         ((uint32_t)data[2] << 8) |
         (uint32_t)data[3]) >> 4;
    uint32_t raw_temperature =
        (((uint32_t)(data[3] & 0x0FU) << 16) |
         ((uint32_t)data[4] << 8) |
         (uint32_t)data[5]);

    humidity_tenths = (uint16_t)(((uint64_t)raw_humidity * 1000U) / 1048576U);
    temperature_tenths =
        (int16_t)(((int64_t)raw_temperature * 2000) / 1048576 - 500);
    reading_valid = 1U;
    sensor_fault = 0U;
    dht20_state = DHT20_IDLE;
    next_measurement_ms = now + DHT20_MEASUREMENT_INTERVAL_MS;
  }
}

uint8_t dht20_get_reading(int16_t *temperature, uint16_t *humidity)
{
  if ((reading_valid == 0U) || (temperature == 0) || (humidity == 0))
  {
    return 0U;
  }

  *temperature = temperature_tenths;
  *humidity = humidity_tenths;
  return 1U;
}

uint8_t dht20_is_healthy(void)
{
  return ((reading_valid != 0U) && (sensor_fault == 0U)) ? 1U : 0U;
}
