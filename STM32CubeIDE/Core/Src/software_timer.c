#include "software_timer.h"

typedef struct
{
  uint32_t remaining_ticks;
  uint8_t active;
  uint8_t expired;
} software_timer_t;

static software_timer_t timers[SOFTWARE_TIMER_COUNT];

void software_timer_init(void)
{
  for (uint8_t index = 0U; index < SOFTWARE_TIMER_COUNT; index++)
  {
    timers[index].remaining_ticks = 0U;
    timers[index].active = 0U;
    timers[index].expired = 0U;
  }
}

uint8_t software_timer_set(software_timer_id_t timer_id, uint32_t ticks)
{
  if ((uint32_t)timer_id >= (uint32_t)SOFTWARE_TIMER_COUNT)
  {
    return 0U;
  }

  timers[timer_id].remaining_ticks = ticks;
  timers[timer_id].active = (ticks > 0U) ? 1U : 0U;
  timers[timer_id].expired = (ticks == 0U) ? 1U : 0U;
  return 1U;
}

void software_timer_stop(software_timer_id_t timer_id)
{
  if ((uint32_t)timer_id < (uint32_t)SOFTWARE_TIMER_COUNT)
  {
    timers[timer_id].remaining_ticks = 0U;
    timers[timer_id].active = 0U;
    timers[timer_id].expired = 0U;
  }
}

void software_timer_tick(void)
{
  for (uint8_t index = 0U; index < SOFTWARE_TIMER_COUNT; index++)
  {
    if ((timers[index].active != 0U) && (timers[index].remaining_ticks > 0U))
    {
      timers[index].remaining_ticks--;
      if (timers[index].remaining_ticks == 0U)
      {
        timers[index].active = 0U;
        timers[index].expired = 1U;
      }
    }
  }
}

uint8_t software_timer_take_expired(software_timer_id_t timer_id)
{
  uint8_t expired;

  if ((uint32_t)timer_id >= (uint32_t)SOFTWARE_TIMER_COUNT)
  {
    return 0U;
  }

  expired = timers[timer_id].expired;
  timers[timer_id].expired = 0U;
  return expired;
}
