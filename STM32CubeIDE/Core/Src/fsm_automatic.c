#include "fsm_automatic.h"
#include "global.h"
#include "software_timer.h"
#include "traffic_light.h"

#define TICKS_PER_SECOND 100U

typedef enum
{
  AUTO_ROUTE1_GREEN = 0,
  AUTO_ROUTE1_YELLOW,
  AUTO_ALL_RED_TO_ROUTE2,
  AUTO_ROUTE2_GREEN,
  AUTO_ROUTE2_YELLOW,
  AUTO_ALL_RED_TO_ROUTE1
} automatic_state_t;

static automatic_state_t automatic_state;

static void automatic_set_state(automatic_state_t state, uint16_t duration_seconds)
{
  automatic_state = state;

  switch (state)
  {
    case AUTO_ROUTE1_GREEN:
      (void)traffic_light_set(TRAFFIC_GREEN, TRAFFIC_RED);
      break;
    case AUTO_ROUTE1_YELLOW:
      (void)traffic_light_set(TRAFFIC_YELLOW, TRAFFIC_RED);
      break;
    case AUTO_ALL_RED_TO_ROUTE2:
    case AUTO_ALL_RED_TO_ROUTE1:
      (void)traffic_light_set(TRAFFIC_RED, TRAFFIC_RED);
      break;
    case AUTO_ROUTE2_GREEN:
      (void)traffic_light_set(TRAFFIC_RED, TRAFFIC_GREEN);
      break;
    case AUTO_ROUTE2_YELLOW:
      (void)traffic_light_set(TRAFFIC_RED, TRAFFIC_YELLOW);
      break;
    default:
      (void)traffic_light_set(TRAFFIC_RED, TRAFFIC_RED);
      duration_seconds = 1U;
      break;
  }

  (void)software_timer_set(SOFTWARE_TIMER_TRAFFIC,
                           (uint32_t)duration_seconds * TICKS_PER_SECOND);
}

void fsm_automatic_enter(void)
{
  automatic_set_state(AUTO_ROUTE1_GREEN, g_traffic_timing.green_seconds);
}

void fsm_automatic_leave(void)
{
  software_timer_stop(SOFTWARE_TIMER_TRAFFIC);
  (void)traffic_light_set(TRAFFIC_RED, TRAFFIC_RED);
}

void fsm_automatic_run(void)
{
  if (software_timer_take_expired(SOFTWARE_TIMER_TRAFFIC) == 0U)
  {
    return;
  }

  switch (automatic_state)
  {
    case AUTO_ROUTE1_GREEN:
      automatic_set_state(AUTO_ROUTE1_YELLOW, g_traffic_timing.yellow_seconds);
      break;
    case AUTO_ROUTE1_YELLOW:
      automatic_set_state(AUTO_ALL_RED_TO_ROUTE2, g_traffic_timing.red_seconds);
      break;
    case AUTO_ALL_RED_TO_ROUTE2:
      automatic_set_state(AUTO_ROUTE2_GREEN, g_traffic_timing.green_seconds);
      break;
    case AUTO_ROUTE2_GREEN:
      automatic_set_state(AUTO_ROUTE2_YELLOW, g_traffic_timing.yellow_seconds);
      break;
    case AUTO_ROUTE2_YELLOW:
      automatic_set_state(AUTO_ALL_RED_TO_ROUTE1, g_traffic_timing.red_seconds);
      break;
    case AUTO_ALL_RED_TO_ROUTE1:
      automatic_set_state(AUTO_ROUTE1_GREEN, g_traffic_timing.green_seconds);
      break;
    default:
      fsm_automatic_enter();
      break;
  }
}
