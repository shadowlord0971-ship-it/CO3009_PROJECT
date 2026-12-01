#include "fsm_manual.h"
#include "button.h"
#include "global.h"
#include "software_timer.h"
#include "traffic_light.h"

#define TICKS_PER_SECOND 100U

typedef enum
{
  MANUAL_GREEN = 0,
  MANUAL_YELLOW,
  MANUAL_ALL_RED
} manual_state_t;

static manual_state_t manual_state;
static uint8_t current_route;
static uint8_t requested_route;

static void manual_apply_lights(void)
{
  if (manual_state == MANUAL_ALL_RED)
  {
    (void)traffic_light_set(TRAFFIC_RED, TRAFFIC_RED);
  }
  else if (current_route == 1U)
  {
    (void)traffic_light_set((manual_state == MANUAL_GREEN) ? TRAFFIC_GREEN : TRAFFIC_YELLOW,
                            TRAFFIC_RED);
  }
  else
  {
    (void)traffic_light_set(TRAFFIC_RED,
                            (manual_state == MANUAL_GREEN) ? TRAFFIC_GREEN : TRAFFIC_YELLOW);
  }
}

void fsm_manual_enter(void)
{
  current_route = 1U;
  requested_route = 1U;
  manual_state = MANUAL_GREEN;
  software_timer_stop(SOFTWARE_TIMER_TRAFFIC);
  manual_apply_lights();
}

void fsm_manual_leave(void)
{
  software_timer_stop(SOFTWARE_TIMER_TRAFFIC);
  (void)traffic_light_set(TRAFFIC_RED, TRAFFIC_RED);
}

void fsm_manual_run(void)
{
  if (button_take_press(BUTTON_SELECT) != 0U)
  {
    requested_route = (requested_route == 1U) ? 2U : 1U;
  }
  if (button_take_press(BUTTON_DECREASE) != 0U)
  {
    requested_route = 1U;
  }
  if (button_take_press(BUTTON_INCREASE) != 0U)
  {
    requested_route = 2U;
  }

  if ((manual_state == MANUAL_GREEN) && (requested_route != current_route))
  {
    manual_state = MANUAL_YELLOW;
    manual_apply_lights();
    (void)software_timer_set(SOFTWARE_TIMER_TRAFFIC,
                             (uint32_t)g_traffic_timing.yellow_seconds * TICKS_PER_SECOND);
    return;
  }

  if (software_timer_take_expired(SOFTWARE_TIMER_TRAFFIC) == 0U)
  {
    return;
  }

  if (manual_state == MANUAL_YELLOW)
  {
    manual_state = MANUAL_ALL_RED;
    manual_apply_lights();
    (void)software_timer_set(SOFTWARE_TIMER_TRAFFIC,
                             (uint32_t)g_traffic_timing.red_seconds * TICKS_PER_SECOND);
  }
  else if (manual_state == MANUAL_ALL_RED)
  {
    current_route = requested_route;
    manual_state = MANUAL_GREEN;
    manual_apply_lights();
  }
}

const char *fsm_manual_status(void)
{
  if (manual_state == MANUAL_ALL_RED)
  {
    return "ALL RED";
  }

  if (current_route == 1U)
  {
    return (manual_state == MANUAL_GREEN) ? "R1 GREEN" : "R1 YELLOW";
  }

  return (manual_state == MANUAL_GREEN) ? "R2 GREEN" : "R2 YELLOW";
}
