#ifndef TRAFFIC_LIGHT_H
#define TRAFFIC_LIGHT_H

#include <stdint.h>
#include "global.h"

void traffic_light_init(void);
uint8_t traffic_light_set(traffic_color_t route1, traffic_color_t route2);

#endif
