#ifndef RTOS_H
#define RTOS_H

#include "rtos_types.h"
#include "rtos_port.h"

/* Static task setup and stack watermark inspection */
rtos_status_t rtos_task_init(rtos_task_t *task,
                              rtos_task_func_t entry,
                              void *arg,
                              rtos_prio_t priority,
                              uint32_t *stack_base,
                              uint32_t stack_words);

uint32_t rtos_task_free_stack_words(const rtos_task_t *task);

/* Kernel initialization, task registration, and tick/delay timing */
rtos_status_t rtos_kernel_init(void);
rtos_status_t rtos_task_register(rtos_task_t *task);
void rtos_tick(void);
rtos_status_t rtos_task_delay(rtos_task_t *task, rtos_tick_t ticks);
rtos_task_t *rtos_pick_next_task(void);
rtos_tick_t rtos_get_tick_count(void);

/* Active task access and core context-switch selection */
rtos_task_t *rtos_get_current_task(void);
rtos_task_t *rtos_context_switch(void);

/* Static semaphore synchronization primitives */
rtos_status_t rtos_sem_init(rtos_sem_t *sem, uint32_t initial_count, uint32_t max_count);
rtos_status_t rtos_sem_take(rtos_sem_t *sem, rtos_task_t *task);
rtos_status_t rtos_sem_give(rtos_sem_t *sem);

#endif /* RTOS_H */





