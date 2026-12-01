#ifndef GLOBAL_H
#define GLOBAL_H

#include <stdint.h>

typedef enum
{
  APP_MODE_AUTOMATIC = 0,
  APP_MODE_MANUAL,
  APP_MODE_TUNING
} app_mode_t;

typedef enum
{
  TRAFFIC_RED = 0,
  TRAFFIC_YELLOW,
  TRAFFIC_GREEN,
  TRAFFIC_OFF
} traffic_color_t;

typedef struct
{
  uint16_t green_seconds;
  uint16_t yellow_seconds;
  uint16_t red_seconds;
} traffic_timing_t;

extern app_mode_t g_app_mode;
extern traffic_timing_t g_traffic_timing;

#endif
