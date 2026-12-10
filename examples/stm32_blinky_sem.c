#include "rtos.h"
#include <stdint.h>
#include <stdbool.h>

/*
 * Static producer-consumer demo portable across ARM Cortex-M and host targets.
 * Uses fixed TCBs, stacks, and a counting semaphore to verify deterministic
 * task synchronization without dynamic allocation.
 */

#ifndef APP_STACK_WORDS
#define APP_STACK_WORDS ((uint32_t)128)
#endif

/* Static kernel objects and 32-bit aligned task stacks (no heap usage) */

static rtos_task_t s_producer_task;
static rtos_task_t s_consumer_task;

static uint32_t s_producer_stack[APP_STACK_WORDS];
static uint32_t s_consumer_stack[APP_STACK_WORDS];

static rtos_sem_t s_app_sem;

/* Runtime counters exposed to verify 1:1 event delivery in tests or debugger */
static uint32_t s_produced_events = 0U;
static uint32_t s_consumed_events = 0U;

static void producer_entry(void *arg)
{
    (void)arg;
    while (true) {
        s_produced_events++;
        (void)rtos_sem_give(&s_app_sem);

        /* Yield CPU for 10 system ticks so lower-priority tasks can execute */
        (void)rtos_task_delay(&s_producer_task, 10U);
    }
}

static void consumer_entry(void *arg)
{
    (void)arg;
    while (true) {
        /* Blocks until producer signals the semaphore; avoids busy-waiting */
        if (rtos_sem_take(&s_app_sem, rtos_get_current_task()) == RTOS_OK) {
            s_consumed_events++;
        }
    }
}

int app_init_and_run_demo(void)
{
    if (rtos_kernel_init() != RTOS_OK) {
        return -1;
    }

    /* Cap semaphore at 5 pending events to bound backlog under load */
    if (rtos_sem_init(&s_app_sem, 0U, 5U) != RTOS_OK) {
        return -2;
    }

    /* Producer runs at higher priority (3) to pace event generation */
    s_producer_task.state = RTOS_TASK_STATE_UNUSED;
    if (rtos_task_init(&s_producer_task, producer_entry, NULL, 3U, s_producer_stack, APP_STACK_WORDS) != RTOS_OK) {
        return -3;
    }
    if (rtos_task_register(&s_producer_task) != RTOS_OK) {
        return -4;
    }

    /* Consumer runs at lower priority (4) and drains events while producer sleeps */
    s_consumer_task.state = RTOS_TASK_STATE_UNUSED;
    if (rtos_task_init(&s_consumer_task, consumer_entry, NULL, 4U, s_consumer_stack, APP_STACK_WORDS) != RTOS_OK) {
        return -5;
    }
    if (rtos_task_register(&s_consumer_task) != RTOS_OK) {
        return -6;
    }

    return 0;
}

uint32_t app_get_produced_count(void)
{
    return s_produced_events;
}

uint32_t app_get_consumed_count(void)
{
    return s_consumed_events;
}
