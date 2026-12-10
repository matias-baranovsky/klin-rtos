#include "rtos.h"
#include <stdio.h>
#include <stdint.h>

/* No-op task entry for semaphore blocking and wake-up tests */
static void dummy_task_entry(void *arg)
{
    (void)arg;
}

int main(void)
{
    /* Static semaphore, TCB, and stack storage (no heap allocation) */ 
    static rtos_sem_t sem;
    static rtos_task_t task1;
    static uint32_t stack1[RTOS_MIN_STACK_WORDS];

    task1.state = RTOS_TASK_STATE_UNUSED;

    /* Bring up kernel before testing semaphore primitives */
    if (rtos_kernel_init() != RTOS_OK) {
        printf("Error: rtos_kernel_init failed.\n");
        return 1;
    }

    /* Validate semaphore parameter checks: NULL pointer, initial > max, and max == 0 */
    if (rtos_sem_init(NULL, 1U, 1U) != RTOS_ERR_NULL_PTR) {
        printf("Error: Failed to reject NULL pointer in rtos_sem_init.\n");
        return 2;
    }
    if (rtos_sem_init(&sem, 2U, 1U) != RTOS_ERR_INVALID_PARAM) {
        printf("Error: Failed to reject initial_count > max_count.\n");
        return 3;
    }
    if (rtos_sem_init(&sem, 0U, 0U) != RTOS_ERR_INVALID_PARAM) {
        printf("Error: Failed to reject max_count == 0.\n");
        return 4;
    }
    if (rtos_sem_init(&sem, 1U, 2U) != RTOS_OK) {
        printf("Error: Valid rtos_sem_init failed.\n");
        return 5;
    }

    /* Non-blocking take succeeds while count > 0, then returns WOULD_BLOCK at count == 0 */
    if (rtos_sem_take(&sem, NULL) != RTOS_OK) {
        printf("Error: rtos_sem_take failed while count = 1.\n");
        return 6;
    }
    if (rtos_sem_take(&sem, NULL) != RTOS_ERR_WOULD_BLOCK) {
        printf("Error: rtos_sem_take without task did not return WOULD_BLOCK with count = 0.\n");
        return 7;
    }

    /* Giving with no waiters increments count up to max_count and rejects overflow */
    if (rtos_sem_give(&sem) != RTOS_OK) {
        printf("Error: rtos_sem_give failed.\n");
        return 8;
    }

    if (rtos_sem_give(&sem) != RTOS_OK) {
        printf("Error: Second rtos_sem_give failed upon reaching max_count.\n");
        return 9;
    }
    if (rtos_sem_give(&sem) != RTOS_ERR_FULL) {
        printf("Error: rtos_sem_give did not return RTOS_ERR_FULL when exceeding max_count.\n");
        return 10;
    }

    /* Re-init semaphore at count = 0 to exercise task blocking and wake-up on give */
    rtos_sem_init(&sem, 0U, 1U);

    if (rtos_task_init(&task1, dummy_task_entry, NULL, 3U, stack1, RTOS_MIN_STACK_WORDS) != RTOS_OK ||
        rtos_task_register(&task1) != RTOS_OK) {
        printf("Error registering task1.\n");
        return 11;
    }

    /* Passing a task when count == 0 enqueues it as BLOCKED and returns WOULD_BLOCK */
    if (rtos_sem_take(&sem, &task1) != RTOS_ERR_WOULD_BLOCK) {
        printf("Error: rtos_sem_take with task did not return WOULD_BLOCK.\n");
        return 12;
    }
    if (task1.state != RTOS_TASK_STATE_BLOCKED) {
        printf("Error: task1 did not transition to BLOCKED state.\n");
        return 13;
    }

    /* Scheduler must skip BLOCKED tasks during ready-task selection */
    rtos_task_t *next = rtos_pick_next_task();
    if (next == &task1) {
        printf("Error: Scheduler selected a blocked task (task1).\n");
        return 14;
    }

    /* Giving wakes task1 to READY so it becomes eligible for scheduling again */
    if (rtos_sem_give(&sem) != RTOS_OK) {
        printf("Error: rtos_sem_give failed with a blocked task.\n");
        return 15;
    }
    if (task1.state != RTOS_TASK_STATE_READY) {
        printf("Error: task1 did not transition to READY state after rtos_sem_give.\n");
        return 16;
    }

    next = rtos_pick_next_task();
    if (next != &task1) {
        printf("Error: Scheduler did not select task1 after wake-up.\n");
        return 17;
    }

    printf("MT5: All semaphore, blocking, wake-up, and saturation tests OK.\n");
    return 0;
}

