#include "app.h"
#include <stdio.h>
#include "button.h"
#include "dht20.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
#include "global.h"
#include "lcd.h"
#include "status_led.h"

static uint8_t configuration_rejected;

static void app_change_mode(void)
{
  switch (g_app_mode)
  {
    case APP_MODE_AUTOMATIC:
      fsm_automatic_leave();
      g_app_mode = APP_MODE_MANUAL;
      fsm_manual_enter();
      break;
    case APP_MODE_MANUAL:
      fsm_manual_leave();
      g_app_mode = APP_MODE_TUNING;
      fsm_tuning_enter();
      break;
    case APP_MODE_TUNING:
      if (fsm_tuning_commit() == 0U)
      {
        configuration_rejected = 1U;
      }
      g_app_mode = APP_MODE_AUTOMATIC;
      fsm_automatic_enter();
      break;
    default:
      g_app_mode = APP_MODE_AUTOMATIC;
      fsm_automatic_enter();
      break;
  }
}

void app_init(void)
{
  g_app_mode = APP_MODE_AUTOMATIC;
  configuration_rejected = 0U;
  fsm_automatic_enter();
}

void app_run(void)
{
  if (button_take_press(BUTTON_MODE) != 0U)
  {
    app_change_mode();
  }

  switch (g_app_mode)
  {
    case APP_MODE_AUTOMATIC:
      fsm_automatic_run();
      break;
    case APP_MODE_MANUAL:
      fsm_manual_run();
      break;
    case APP_MODE_TUNING:
      fsm_tuning_run();
      break;
    default:
      g_app_mode = APP_MODE_AUTOMATIC;
      fsm_automatic_enter();
      break;
  }
}

void app_sensor_update(void)
{
  dht20_process();
}

void app_display_update(void)
{
  char line1[17];
  char line2[17];
  int16_t temperature;
  uint16_t humidity;

  if ((g_app_mode == APP_MODE_TUNING) &&
      (fsm_tuning_take_rejected() != 0U))
  {
    configuration_rejected = 1U;
  }

  if (lcd_is_ready() == 0U)
  {
    status_led_set_health(0U);
    return;
  }

  if (configuration_rejected != 0U)
  {
    (void)snprintf(line1, sizeof(line1), "CONFIG REJECTED");
    configuration_rejected = 0U;
  }
  else if (g_app_mode == APP_MODE_AUTOMATIC)
  {
    (void)snprintf(line1,
                   sizeof(line1),
                   "AUTO G%02u Y%02u R%02u",
                   (unsigned int)g_traffic_timing.green_seconds,
                   (unsigned int)g_traffic_timing.yellow_seconds,
                   (unsigned int)g_traffic_timing.red_seconds);
  }
  else if (g_app_mode == APP_MODE_MANUAL)
  {
    (void)snprintf(line1, sizeof(line1), "MAN %s", fsm_manual_status());
  }
  else
  {
    traffic_timing_t timing = fsm_tuning_get_timing();
    char field = fsm_tuning_get_selected_field();
    const char *format = (field == 'G') ? "T>G%02u Y%02u R%02u" :
                         (field == 'Y') ? "T G%02u >Y%02u R%02u" :
                                          "T G%02u Y%02u >R%02u";
    (void)snprintf(line1,
                   sizeof(line1),
                   format,
                   (unsigned int)timing.green_seconds,
                   (unsigned int)timing.yellow_seconds,
                   (unsigned int)timing.red_seconds);
  }

  if (dht20_get_reading(&temperature, &humidity) != 0U)
  {
    if (temperature < 0)
    {
      uint16_t magnitude = (uint16_t)(-temperature);
      (void)snprintf(line2,
                     sizeof(line2),
                     "T:-%u.%uC RH:%u%%",
                     (unsigned int)(magnitude / 10U),
                     (unsigned int)(magnitude % 10U),
                     (unsigned int)(humidity / 10U));
    }
    else
    {
      (void)snprintf(line2,
                     sizeof(line2),
                     "T:%u.%uC RH:%u%%",
                     (unsigned int)((uint16_t)temperature / 10U),
                     (unsigned int)((uint16_t)temperature % 10U),
                     (unsigned int)(humidity / 10U));
    }
  }
  else
  {
    (void)snprintf(line2, sizeof(line2), "DHT20 NO DATA");
  }

  if ((lcd_write_line(0U, line1) != HAL_OK) ||
      (lcd_write_line(1U, line2) != HAL_OK))
  {
    status_led_set_health(0U);
    return;
  }

  status_led_set_health(dht20_is_healthy());
}

void app_status_heartbeat(void)
{
  status_led_toggle_heartbeat();
}
