#include "traffic_light.h"
#include "main.h"

#define TRAFFIC_CODE_RED    0x00U
#define TRAFFIC_CODE_GREEN  0x01U
#define TRAFFIC_CODE_YELLOW 0x02U
#define TRAFFIC_CODE_OFF    0x03U

static uint8_t traffic_code(traffic_color_t color)
{
  switch (color)
  {
    case TRAFFIC_RED:
      return TRAFFIC_CODE_RED;
    case TRAFFIC_GREEN:
      return TRAFFIC_CODE_GREEN;
    case TRAFFIC_YELLOW:
      return TRAFFIC_CODE_YELLOW;
    case TRAFFIC_OFF:
      return TRAFFIC_CODE_OFF;
    default:
      return TRAFFIC_CODE_RED;
  }
}

static void traffic_write_route(GPIO_TypeDef *port,
                                uint16_t pin_a,
                                uint16_t pin_b,
                                traffic_color_t color)
{
  uint8_t code = traffic_code(color);
  HAL_GPIO_WritePin(port, pin_a, ((code & 0x02U) != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(port, pin_b, ((code & 0x01U) != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void traffic_light_init(void)
{
  (void)traffic_light_set(TRAFFIC_RED, TRAFFIC_RED);
}

uint8_t traffic_light_set(traffic_color_t route1, traffic_color_t route2)
{
  if ((route1 > TRAFFIC_OFF) || (route2 > TRAFFIC_OFF))
  {
    traffic_write_route(GPIOB, TL1_A_Pin, TL1_B_Pin, TRAFFIC_RED);
    traffic_write_route(GPIOB, TL2_A_Pin, TL2_B_Pin, TRAFFIC_RED);
    return 0U;
  }

  if ((route1 == TRAFFIC_GREEN) && (route2 == TRAFFIC_GREEN))
  {
    traffic_write_route(GPIOB, TL1_A_Pin, TL1_B_Pin, TRAFFIC_RED);
    traffic_write_route(GPIOB, TL2_A_Pin, TL2_B_Pin, TRAFFIC_RED);
    return 0U;
  }

  traffic_write_route(GPIOB, TL1_A_Pin, TL1_B_Pin, route1);
  traffic_write_route(GPIOB, TL2_A_Pin, TL2_B_Pin, route2);
  return 1U;
}
