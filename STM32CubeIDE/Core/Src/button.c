#include "button.h"
#include "main.h"

#define BUTTON_DEBOUNCE_SAMPLES 5U

typedef struct
{
  GPIO_TypeDef *port;
  uint16_t pin;
  uint8_t stable_pressed;
  uint8_t sample_count;
  uint8_t press_event;
} button_state_t;

static button_state_t buttons[BUTTON_COUNT] =
{
  {BTN_1_GPIO_Port, BTN_1_Pin, 0U, 0U, 0U},
  {BTN_2_GPIO_Port, BTN_2_Pin, 0U, 0U, 0U},
  {BTN_3_GPIO_Port, BTN_3_Pin, 0U, 0U, 0U},
  {BTN_4_GPIO_Port, BTN_4_Pin, 0U, 0U, 0U}
};

void button_init(void)
{
  for (uint8_t index = 0U; index < BUTTON_COUNT; index++)
  {
    buttons[index].stable_pressed =
        (HAL_GPIO_ReadPin(buttons[index].port, buttons[index].pin) == GPIO_PIN_RESET) ? 1U : 0U;
    buttons[index].sample_count = 0U;
    buttons[index].press_event = 0U;
  }
}

void button_scan(void)
{
  for (uint8_t index = 0U; index < BUTTON_COUNT; index++)
  {
    uint8_t sample =
        (HAL_GPIO_ReadPin(buttons[index].port, buttons[index].pin) == GPIO_PIN_RESET) ? 1U : 0U;

    if (sample == buttons[index].stable_pressed)
    {
      buttons[index].sample_count = 0U;
    }
    else
    {
      buttons[index].sample_count++;
      if (buttons[index].sample_count >= BUTTON_DEBOUNCE_SAMPLES)
      {
        buttons[index].stable_pressed = sample;
        buttons[index].sample_count = 0U;
        if (sample != 0U)
        {
          buttons[index].press_event = 1U;
        }
      }
    }
  }
}

uint8_t button_is_pressed(button_id_t button_id)
{
  if ((uint32_t)button_id >= (uint32_t)BUTTON_COUNT)
  {
    return 0U;
  }

  return buttons[button_id].stable_pressed;
}

uint8_t button_take_press(button_id_t button_id)
{
  uint8_t pressed;

  if ((uint32_t)button_id >= (uint32_t)BUTTON_COUNT)
  {
    return 0U;
  }

  pressed = buttons[button_id].press_event;
  buttons[button_id].press_event = 0U;
  return pressed;
}
