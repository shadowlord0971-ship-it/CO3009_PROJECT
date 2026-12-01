#include "status_led.h"
#include "main.h"

void status_led_toggle_heartbeat(void)
{
  HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
}

void status_led_set_health(uint8_t healthy)
{
  HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, (healthy != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
