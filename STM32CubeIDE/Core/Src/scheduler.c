#include "scheduler.h"
#include "main.h"

static sTask tasks[SCH_MAX_TASKS];
static uint8_t task_count;
static uint32_t next_task_id;
static uint32_t running_task_id;
static uint32_t running_task_period;
static uint8_t dispatching_task;
static uint8_t cancel_running_task;

static uint32_t scheduler_enter_critical(void)
{
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  return primask;
}

static void scheduler_exit_critical(uint32_t primask)
{
  __set_PRIMASK(primask);
}

static uint8_t scheduler_insert_task(sTask task)
{
  uint8_t index = 0U;
  uint64_t remaining = task.Delay;

  while ((index < task_count) && (remaining >= tasks[index].Delay))
  {
    remaining -= tasks[index].Delay;
    index++;
  }

  if (index < task_count)
  {
    tasks[index].Delay -= (uint32_t)remaining;
  }

  for (uint8_t move = task_count; move > index; move--)
  {
    tasks[move] = tasks[move - 1U];
  }

  task.Delay = (uint32_t)remaining;
  tasks[index] = task;
  task_count++;
  return 1U;
}

static void scheduler_remove_task(uint8_t index)
{
  if ((index + 1U) < task_count)
  {
    tasks[index + 1U].Delay += tasks[index].Delay;
  }

  for (uint8_t move = index; (move + 1U) < task_count; move++)
  {
    tasks[move] = tasks[move + 1U];
  }

  task_count--;
}

void SCH_Init(void)
{
  uint32_t primask = scheduler_enter_critical();

  task_count = 0U;
  next_task_id = 1U;
  running_task_id = SCH_INVALID_TASK_ID;
  running_task_period = 0U;
  dispatching_task = 0U;
  cancel_running_task = 0U;

  scheduler_exit_critical(primask);
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD)
{
  uint32_t task_id;
  uint32_t primask;
  sTask task;

  if (pFunc == 0)
  {
    return SCH_INVALID_TASK_ID;
  }

  primask = scheduler_enter_critical();

  if ((task_count >= SCH_MAX_TASKS) ||
      ((dispatching_task != 0U) &&
       (running_task_period > 0U) &&
       (task_count >= (SCH_MAX_TASKS - 1U))))
  {
    scheduler_exit_critical(primask);
    return SCH_INVALID_TASK_ID;
  }

  task_id = next_task_id++;
  if ((next_task_id == 0U) || (next_task_id == SCH_INVALID_TASK_ID))
  {
    next_task_id = 1U;
  }

  task.pTask = pFunc;
  task.Delay = DELAY;
  task.Period = PERIOD;
  task.RunMe = 0U;
  task.TaskID = task_id;

  if (scheduler_insert_task(task) == 0U)
  {
    scheduler_exit_critical(primask);
    return SCH_INVALID_TASK_ID;
  }

  scheduler_exit_critical(primask);
  return task_id;
}

uint8_t SCH_Delete_Task(uint32_t taskID)
{
  uint32_t primask = scheduler_enter_critical();
  uint8_t index;

  if ((dispatching_task != 0U) && (running_task_id == taskID))
  {
    cancel_running_task = 1U;
    scheduler_exit_critical(primask);
    return 1U;
  }

  for (index = 0U; index < task_count; index++)
  {
    if (tasks[index].TaskID == taskID)
    {
      scheduler_remove_task(index);
      scheduler_exit_critical(primask);
      return 1U;
    }
  }

  scheduler_exit_critical(primask);
  return 0U;
}

void SCH_Update(void)
{
  if (task_count == 0U)
  {
    return;
  }

  if (tasks[0].Delay > 0U)
  {
    tasks[0].Delay--;
  }

  if (tasks[0].Delay == 0U)
  {
    tasks[0].RunMe = 1U;
  }
}

void SCH_Dispatch_Tasks(void)
{
  for (;;)
  {
    uint32_t primask = scheduler_enter_critical();
    sTask task;

    if (task_count == 0U)
    {
      scheduler_exit_critical(primask);
      return;
    }

    if (tasks[0].Delay == 0U)
    {
      tasks[0].RunMe = 1U;
    }

    if (tasks[0].RunMe == 0U)
    {
      scheduler_exit_critical(primask);
      return;
    }

    task = tasks[0];
    scheduler_remove_task(0U);
    running_task_id = task.TaskID;
    running_task_period = task.Period;
    dispatching_task = 1U;
    cancel_running_task = 0U;
    scheduler_exit_critical(primask);

    task.pTask();

    primask = scheduler_enter_critical();
    dispatching_task = 0U;
    running_task_id = SCH_INVALID_TASK_ID;
    running_task_period = 0U;

    if ((task.Period > 0U) && (cancel_running_task == 0U))
    {
      task.Delay = task.Period;
      task.RunMe = 0U;
      if (scheduler_insert_task(task) == 0U)
      {
        cancel_running_task = 1U;
      }
    }

    scheduler_exit_critical(primask);
  }
}
