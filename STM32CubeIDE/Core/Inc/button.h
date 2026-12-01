#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>

typedef enum
{
  BUTTON_MODE = 0,
  BUTTON_SELECT,
  BUTTON_DECREASE,
  BUTTON_INCREASE,
  BUTTON_COUNT
} button_id_t;

void button_init(void);
void button_scan(void);
uint8_t button_is_pressed(button_id_t button_id);
uint8_t button_take_press(button_id_t button_id);

#endif
