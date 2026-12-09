#include "rtos.h"
#include <stddef.h>
#include <stdint.h>

#define RTOS_STACK_SENTINEL ((uint32_t)0xA5A5A5A5U)

rtos_status_t rtos_task_init(rtos_task_t *task,
                              rtos_task_func_t entry,
                              void *arg,
                              rtos_prio_t priority,
                              uint32_t *stack_base,
                              uint32_t stack_words)
{
    /* 1. Validaciones defensivas de punteros y parámetros */
    if (task == NULL || stack_base == NULL || entry == NULL) {
        return RTOS_ERR_NULL_PTR;
    }

    if (stack_words < RTOS_MIN_STACK_WORDS) {
        return RTOS_ERR_INVALID_STACK;
    }

    if (task->state != RTOS_TASK_STATE_UNUSED) {
        return RTOS_ERR_ALREADY_INIT;
    }

    /* La prioridad 0 está reservada exclusivamente para la tarea idle interna del kernel */
    if (priority == 0U) {
        return RTOS_ERR_INVALID_PRIO;
    }

    /* 2. Rellenar todo el buffer de pila con el patrón centinela */
    for (uint32_t i = 0U; i < stack_words; ++i) {
        stack_base[i] = RTOS_STACK_SENTINEL;
    }

    /*
     * 3. Calcular puntero inicial de pila alineado a 8 bytes (múltiplo de 8 bytes,
     * es decir, múltiplo de 2 palabras de 32 bits en memoria).
     * Tomamos el tope de la pila (stack_base + stack_words), y bajamos
     * asegurando alineación de 64 bits (uintptr_t múltiplo de 8).
     */
    uint32_t *top_of_stack = stack_base + stack_words;
    uintptr_t raw_sp = (uintptr_t)top_of_stack;
    
    /* Alinear hacia abajo a 8 bytes */
    raw_sp &= ~(uintptr_t)0x7U;
    
    uint32_t *aligned_sp = (uint32_t *)raw_sp;

    /* Asegurar que el sp alineado no quede por debajo o fuera de los límites de stack_base */
    if (aligned_sp <= stack_base || aligned_sp > top_of_stack) {
        aligned_sp = stack_base + stack_words;
        uintptr_t safe_raw = ((uintptr_t)aligned_sp) & ~(uintptr_t)0x7U;
        if (safe_raw <= (uintptr_t)stack_base) {
            safe_raw = ((uintptr_t)stack_base + 0x7U) & ~(uintptr_t)0x7U;
        }
        aligned_sp = (uint32_t *)safe_raw;
    }

    /* 4. Inicializar campos del TCB */
    task->stack_base = stack_base;
    task->stack_words = stack_words;
    task->sp = aligned_sp;
    task->priority = priority;
    task->entry = entry;
    task->arg = arg;
    task->wake_tick = 0U;
    task->state = RTOS_TASK_STATE_READY;

    return RTOS_OK;
}

uint32_t rtos_task_free_stack_words(const rtos_task_t *task)
{
    if (task == NULL || task->stack_base == NULL || task->state == RTOS_TASK_STATE_UNUSED) {
        return 0U;
    }

    uint32_t free_words = 0U;
    const uint32_t *stack = task->stack_base;
    uint32_t total = task->stack_words;

    /* Contar palabras consecutivas desde stack_base hacia arriba que conservan el centinela */
    for (uint32_t i = 0U; i < total; ++i) {
        if (stack[i] == RTOS_STACK_SENTINEL) {
            free_words++;
        } else {
            break;
        }
    }

    return free_words;
}


