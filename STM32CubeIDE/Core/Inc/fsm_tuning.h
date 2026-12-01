#ifndef FSM_TUNING_H
#define FSM_TUNING_H

#include <stdint.h>
#include "global.h"

void fsm_tuning_enter(void);
void fsm_tuning_run(void);
uint8_t fsm_tuning_commit(void);
uint8_t fsm_tuning_take_rejected(void);
traffic_timing_t fsm_tuning_get_timing(void);
char fsm_tuning_get_selected_field(void);

#endif
