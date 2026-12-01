#ifndef STATUS_LED_H
#define STATUS_LED_H

#include <stdint.h>

void status_led_toggle_heartbeat(void);
void status_led_set_health(uint8_t healthy);

#endif
