#include "rtos.h"
#include <stddef.h>
#include <stdint.h>

#ifndef RTOS_IDLE_STACK_WORDS
#define RTOS_IDLE_STACK_WORDS ((uint32_t)64)
#endif

static rtos_task_t s_idle_task;
static uint32_t s_idle_stack[RTOS_IDLE_STACK_WORDS];
static rtos_tick_t s_system_ticks = 0U;
static rtos_task_t *s_current_task = NULL;
static rtos_task_t *s_registered_tasks[RTOS_MAX_TASKS];
static uint32_t s_registered_count = 0U;

static void rtos_idle_task_entry(void *arg)
{
    (void)arg;
    while (true) {
    }
}

rtos_status_t rtos_kernel_init(void)
{
    s_system_ticks = 0U;
    s_registered_count = 0U;
    s_current_task = NULL;

    for (uint32_t i = 0U; i < RTOS_MAX_TASKS; ++i) {
        s_registered_tasks[i] = NULL;
    }

    s_idle_task.state = RTOS_TASK_STATE_UNUSED;
    for (uint32_t i = 0U; i < RTOS_IDLE_STACK_WORDS; ++i) {
        s_idle_stack[i] = (uint32_t)0xA5A5A5A5U;
    }
    uint32_t *top_of_stack = s_idle_stack + RTOS_IDLE_STACK_WORDS;
    uintptr_t raw_sp = (uintptr_t)top_of_stack & ~(uintptr_t)0x7U;

    s_idle_task.stack_base = s_idle_stack;
    s_idle_task.stack_words = RTOS_IDLE_STACK_WORDS;
    s_idle_task.sp = (uint32_t *)raw_sp;
    s_idle_task.priority = 0U;
    s_idle_task.entry = rtos_idle_task_entry;
    s_idle_task.arg = NULL;
    s_idle_task.wake_tick = 0U;
    s_idle_task.state = RTOS_TASK_STATE_READY;

    rtos_status_t status = rtos_task_register(&s_idle_task);
    if (status != RTOS_OK) {
        return status;
    }

    s_idle_task.state = RTOS_TASK_STATE_RUNNING;
    s_current_task = &s_idle_task;

    return RTOS_OK;
}

rtos_status_t rtos_task_register(rtos_task_t *task)
{
    if (task == NULL) {
        return RTOS_ERR_NULL_PTR;
    }

    if (task->state == RTOS_TASK_STATE_UNUSED) {
        return RTOS_ERR_INVALID_STATE;
    }

    for (uint32_t i = 0U; i < s_registered_count; ++i) {
        if (s_registered_tasks[i] == task) {
            return RTOS_OK;
        }
    }

    if (s_registered_count >= RTOS_MAX_TASKS) {
        return RTOS_ERR_FULL;
    }

    s_registered_tasks[s_registered_count] = task;
    s_registered_count++;

    return RTOS_OK;
}

void rtos_tick(void)
{
    /*
     * rtos_tick(): Incrementa s_system_ticks y evalúa las tareas en estado DELAYED.
     * Si el tiempo objetivo (wake_tick) se ha alcanzado o superado (usando aritmética modular de 32 bits),
     * la tarea pasa a estado READY. El cambio de contexto efectivo ocurre posteriormente al invocar
     * rtos_context_switch() o mediante el manejador de interrupción del port (PendSV).
     */
    s_system_ticks++;

    for (uint32_t i = 0U; i < s_registered_count; ++i) {
        rtos_task_t *task = s_registered_tasks[i];
        if (task != NULL && task->state == RTOS_TASK_STATE_DELAYED) {
            int32_t diff = (int32_t)(task->wake_tick - s_system_ticks);
            if (diff <= 0) {
                task->state = RTOS_TASK_STATE_READY;
            }
        }
    }
}

rtos_status_t rtos_task_delay(rtos_task_t *task, rtos_tick_t ticks)
{
    if (task == NULL) {
        return RTOS_ERR_NULL_PTR;
    }

    if (task->state == RTOS_TASK_STATE_UNUSED) {
        return RTOS_ERR_INVALID_STATE;
    }

    if (ticks > RTOS_MAX_DELAY_TICKS) {
        return RTOS_ERR_INVALID_PARAM;
    }

    if (ticks == 0U) {
        if (task->state != RTOS_TASK_STATE_RUNNING) {
            task->state = RTOS_TASK_STATE_READY;
        }
        return RTOS_OK;
    }

    task->wake_tick = s_system_ticks + ticks;
    task->state = RTOS_TASK_STATE_DELAYED;

    return RTOS_OK;
}

rtos_task_t *rtos_pick_next_task(void)
{
    rtos_task_t *best_task = NULL;
    rtos_prio_t highest_prio = 0U;
    bool found_ready = false;

    for (uint32_t i = 0U; i < s_registered_count; ++i) {
        rtos_task_t *task = s_registered_tasks[i];
        if (task != NULL && task->state == RTOS_TASK_STATE_READY) {
            if (!found_ready || (task->priority > highest_prio)) {
                highest_prio = task->priority;
                best_task = task;
                found_ready = true;
            }
        }
    }

    if (!found_ready || best_task == NULL) {
        best_task = &s_idle_task;
    }

    return best_task;
}

rtos_tick_t rtos_get_tick_count(void)
{
    return s_system_ticks;
}

rtos_task_t *rtos_get_current_task(void)
{
    return s_current_task;
}

rtos_task_t *rtos_context_switch(void)
{
    rtos_task_t *prev_task = s_current_task;
    rtos_task_t *next_task = rtos_pick_next_task();

    if (prev_task != NULL && prev_task->state == RTOS_TASK_STATE_RUNNING) {
        prev_task->state = RTOS_TASK_STATE_READY;
    }

    if (next_task != NULL) {
        next_task->state = RTOS_TASK_STATE_RUNNING;
        s_current_task = next_task;
    }

    return s_current_task;
}
