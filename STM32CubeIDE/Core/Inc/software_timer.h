#ifndef SOFTWARE_TIMER_H
#define SOFTWARE_TIMER_H

#include <stdint.h>

typedef enum
{
  SOFTWARE_TIMER_TRAFFIC = 0,
  SOFTWARE_TIMER_COUNT
} software_timer_id_t;

void software_timer_init(void);
uint8_t software_timer_set(software_timer_id_t timer_id, uint32_t ticks);
void software_timer_stop(software_timer_id_t timer_id);
void software_timer_tick(void);
uint8_t software_timer_take_expired(software_timer_id_t timer_id);

#endif
