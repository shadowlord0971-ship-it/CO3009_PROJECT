#include "fsm_tuning.h"
#include "button.h"

#define GREEN_MIN_SECONDS  1U
#define GREEN_MAX_SECONDS  60U
#define YELLOW_MIN_SECONDS 1U
#define YELLOW_MAX_SECONDS 15U
#define RED_MIN_SECONDS    1U
#define RED_MAX_SECONDS    5U
#define MAX_CYCLE_SECONDS  70U

typedef enum
{
  TUNING_GREEN = 0,
  TUNING_YELLOW,
  TUNING_RED
} tuning_field_t;

static traffic_timing_t draft_timing;
static tuning_field_t selected_field;
static uint8_t edit_rejected;

static uint8_t tuning_is_valid(const traffic_timing_t *timing)
{
  uint32_t cycle_seconds;

  if ((timing->green_seconds < GREEN_MIN_SECONDS) ||
      (timing->green_seconds > GREEN_MAX_SECONDS) ||
      (timing->yellow_seconds < YELLOW_MIN_SECONDS) ||
      (timing->yellow_seconds > YELLOW_MAX_SECONDS) ||
      (timing->red_seconds < RED_MIN_SECONDS) ||
      (timing->red_seconds > RED_MAX_SECONDS))
  {
    return 0U;
  }

  cycle_seconds = (uint32_t)timing->green_seconds +
                  timing->yellow_seconds +
                  timing->red_seconds;
  return (cycle_seconds <= MAX_CYCLE_SECONDS) ? 1U : 0U;
}

void fsm_tuning_enter(void)
{
  draft_timing = g_traffic_timing;
  selected_field = TUNING_GREEN;
  edit_rejected = 0U;
}

void fsm_tuning_run(void)
{
  uint8_t decrease = button_take_press(BUTTON_DECREASE);
  uint8_t increase = button_take_press(BUTTON_INCREASE);

  if (button_take_press(BUTTON_SELECT) != 0U)
  {
    selected_field = (tuning_field_t)(((uint32_t)selected_field + 1U) % 3U);
  }

  if ((decrease == 0U) && (increase == 0U))
  {
    return;
  }

  traffic_timing_t candidate = draft_timing;
  uint16_t *value;
  uint16_t minimum;
  uint16_t maximum;
  uint8_t changed = 0U;

  switch (selected_field)
  {
    case TUNING_GREEN:
      value = &candidate.green_seconds;
      minimum = GREEN_MIN_SECONDS;
      maximum = GREEN_MAX_SECONDS;
      break;
    case TUNING_YELLOW:
      value = &candidate.yellow_seconds;
      minimum = YELLOW_MIN_SECONDS;
      maximum = YELLOW_MAX_SECONDS;
      break;
    case TUNING_RED:
      value = &candidate.red_seconds;
      minimum = RED_MIN_SECONDS;
      maximum = RED_MAX_SECONDS;
      break;
    default:
      return;
  }

  if (increase != 0U)
  {
    if (*value < maximum)
    {
      (*value)++;
      changed = 1U;
    }
    else
    {
      edit_rejected = 1U;
    }
  }
  else if ((decrease != 0U) && (*value > minimum))
  {
    (*value)--;
    changed = 1U;
  }
  else if (decrease != 0U)
  {
    edit_rejected = 1U;
  }

  if ((changed != 0U) && (tuning_is_valid(&candidate) != 0U))
  {
    draft_timing = candidate;
    edit_rejected = 0U;
  }
  else if (changed != 0U)
  {
    edit_rejected = 1U;
  }
}

uint8_t fsm_tuning_commit(void)
{
  if (tuning_is_valid(&draft_timing) == 0U)
  {
    return 0U;
  }

  g_traffic_timing = draft_timing;
  return 1U;
}

uint8_t fsm_tuning_take_rejected(void)
{
  uint8_t rejected = edit_rejected;
  edit_rejected = 0U;
  return rejected;
}

traffic_timing_t fsm_tuning_get_timing(void)
{
  return draft_timing;
}

char fsm_tuning_get_selected_field(void)
{
  switch (selected_field)
  {
    case TUNING_GREEN:
      return 'G';
    case TUNING_YELLOW:
      return 'Y';
    case TUNING_RED:
      return 'R';
    default:
      return '?';
  }
}
