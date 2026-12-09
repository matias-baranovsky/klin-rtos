#include "rtos.h"
#include <stddef.h>

rtos_status_t rtos_sem_init(rtos_sem_t *sem, uint32_t initial_count, uint32_t max_count)
{
    if (sem == NULL) {
        return RTOS_ERR_NULL_PTR;
    }

    if (max_count == 0U || initial_count > max_count) {
        return RTOS_ERR_INVALID_PARAM;
    }

    sem->count = initial_count;
    sem->max_count = max_count;
    sem->waiter_head = 0U;
    sem->waiter_tail = 0U;
    sem->waiter_count = 0U;

    for (uint32_t i = 0U; i < RTOS_SEM_MAX_WAITERS; ++i) {
        sem->waiters[i] = NULL;
    }

    return RTOS_OK;
}

rtos_status_t rtos_sem_take(rtos_sem_t *sem, rtos_task_t *task)
{
    if (sem == NULL) {
        return RTOS_ERR_NULL_PTR;
    }

    if (sem->count > 0U) {
        sem->count--;
        return RTOS_OK;
    }

    /* Si el contador es 0 y no se proporciona tarea, se rechaza/devuelve WOULD_BLOCK */
    if (task == NULL) {
        return RTOS_ERR_WOULD_BLOCK;
    }

    if (task->state == RTOS_TASK_STATE_UNUSED) {
        return RTOS_ERR_INVALID_STATE;
    }

    if (sem->waiter_count >= RTOS_SEM_MAX_WAITERS) {
        return RTOS_ERR_FULL; /* Cola de espera saturada */
    }

    /* Encolar la tarea en espera */
    sem->waiters[sem->waiter_tail] = task;
    sem->waiter_tail = (sem->waiter_tail + 1U) % RTOS_SEM_MAX_WAITERS;
    sem->waiter_count++;

    /* Bloquear la tarea */
    task->state = RTOS_TASK_STATE_BLOCKED;

    return RTOS_ERR_WOULD_BLOCK;
}

rtos_status_t rtos_sem_give(rtos_sem_t *sem)
{
    if (sem == NULL) {
        return RTOS_ERR_NULL_PTR;
    }

    /* Si hay tareas bloqueadas esperando en el semáforo, despertamos a la de mayor prioridad numérica */
    if (sem->waiter_count > 0U) {
        uint32_t best_waiter_index = sem->waiter_head;
        rtos_task_t *best_task = sem->waiters[sem->waiter_head];
        rtos_prio_t highest_prio = (best_task != NULL) ? best_task->priority : 0U;

        /* Buscar en toda la cola circular de wait list la tarea bloqueada de mayor prioridad */
        uint32_t current_idx = sem->waiter_head;
        for (uint32_t i = 0U; i < sem->waiter_count; ++i) {
            rtos_task_t *candidate = sem->waiters[current_idx];
            if (candidate != NULL) {
                if (best_task == NULL || candidate->priority > highest_prio) {
                    highest_prio = candidate->priority;
                    best_task = candidate;
                    best_waiter_index = current_idx;
                }
            }
            current_idx = (current_idx + 1U) % RTOS_SEM_MAX_WAITERS;
        }

        if (best_task != NULL) {
            /* Compactar o reordenar la cola circular eliminando al elemento seleccionado */
            /* Para mantener simplicidad y determinismo en array estático, rellenamos o desplazamos */
            /* Dado que RTOS_SEM_MAX_WAITERS es pequeño, re-indexamos la cola de waiters */
            rtos_task_t *temp_waiters[RTOS_SEM_MAX_WAITERS];
            uint32_t new_count = 0U;

            for (uint32_t i = 0U; i < RTOS_SEM_MAX_WAITERS; ++i) {
                temp_waiters[i] = NULL;
            }

            current_idx = sem->waiter_head;
            for (uint32_t i = 0U; i < sem->waiter_count; ++i) {
                rtos_task_t *t = sem->waiters[current_idx];
                if (current_idx != best_waiter_index && t != NULL) {
                    temp_waiters[new_count++] = t;
                }
                current_idx = (current_idx + 1U) % RTOS_SEM_MAX_WAITERS;
            }

            for (uint32_t i = 0U; i < RTOS_SEM_MAX_WAITERS; ++i) {
                sem->waiters[i] = temp_waiters[i];
            }

            sem->waiter_head = 0U;
            sem->waiter_tail = new_count % RTOS_SEM_MAX_WAITERS;
            sem->waiter_count = new_count;

            if (best_task->state == RTOS_TASK_STATE_BLOCKED) {
                best_task->state = RTOS_TASK_STATE_READY;
            }
        }

        return RTOS_OK;
    }

    /* Si no hay tareas esperando, incrementar contador si no alcanza el máximo */
    if (sem->count >= sem->max_count) {
        return RTOS_ERR_FULL;
    }

    sem->count++;
    return RTOS_OK;
}

