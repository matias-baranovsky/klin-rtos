#include "rtos.h"
#include <stddef.h>
#include <stdint.h>

/* Sentinel pattern used to paint task stacks for high-water usage checks */
#define RTOS_STACK_SENTINEL ((uint32_t)0xA5A5A5A5U)

rtos_status_t rtos_task_init(rtos_task_t *task,
                              rtos_task_func_t entry,
                              void *arg,
                              rtos_prio_t priority,
                              uint32_t *stack_base,
                              uint32_t stack_words)
{
    if (task == NULL || stack_base == NULL || entry == NULL) {
        return RTOS_ERR_NULL_PTR;
    }

    if (stack_words < RTOS_MIN_STACK_WORDS) {
        return RTOS_ERR_INVALID_STACK;
    }

    if (task->state != RTOS_TASK_STATE_UNUSED) {
        return RTOS_ERR_ALREADY_INIT;
    }

    /* Priority 0 is reserved for the internal idle task so user tasks cannot starve it */
    if (priority == 0U) {
        return RTOS_ERR_INVALID_PRIO;
    }

    /* Paint full stack buffer upfront so untouched words stay identifiable */
    for (uint32_t i = 0U; i < stack_words; ++i) {
        stack_base[i] = RTOS_STACK_SENTINEL;
    }

    /*
     * Compute initial top-of-stack SP aligned down to 8 bytes (2 x 32-bit
     * words) to satisfy ARM Cortex-M stack alignment requirements.
     */
    uint32_t *top_of_stack = stack_base + stack_words;
    uintptr_t raw_sp = (uintptr_t)top_of_stack;
    
    raw_sp &= ~(uintptr_t)0x7U;
    
    uint32_t *aligned_sp = (uint32_t *)raw_sp;

    /* Clamp SP within [stack_base, top_of_stack] if alignment steps below base */
    if (aligned_sp <= stack_base || aligned_sp > top_of_stack) {
        aligned_sp = stack_base + stack_words;
        uintptr_t safe_raw = ((uintptr_t)aligned_sp) & ~(uintptr_t)0x7U;
        if (safe_raw <= (uintptr_t)stack_base) {
            safe_raw = ((uintptr_t)stack_base + 0x7U) & ~(uintptr_t)0x7U;
        }
        aligned_sp = (uint32_t *)safe_raw;
    }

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

    /*
     * Count contiguous sentinel words from the bottom (lowest address) upward:
     * stack grows downward toward stack_base, so the first non-sentinel word
     * marks the deepest point reached so far.
     */
    for (uint32_t i = 0U; i < total; ++i) {
        if (stack[i] == RTOS_STACK_SENTINEL) {
            free_words++;
        } else {
            break;
        }
    }

    return free_words;
}


