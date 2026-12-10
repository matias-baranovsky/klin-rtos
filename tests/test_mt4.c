#include "rtos.h"
#include <stdio.h>
#include <stdint.h>

/* No-op task entry used to exercise context-switch state transitions */
static void dummy_task_entry(void *arg)
{
    (void)arg;
}

int main(void)
{
    /* Static TCBs and stack buffers (no heap allocation) */
    static rtos_task_t taskA;
    static rtos_task_t taskB;
    static uint32_t stackA[RTOS_MIN_STACK_WORDS];
    static uint32_t stackB[RTOS_MIN_STACK_WORDS];

    taskA.state = RTOS_TASK_STATE_UNUSED;
    taskB.state = RTOS_TASK_STATE_UNUSED;

    /* Initialize kernel and confirm idle starts as the active RUNNING task */
    if (rtos_kernel_init() != RTOS_OK) {
        printf("Error: rtos_kernel_init failed.\n");
        return 1;
    }

    rtos_task_t *current = rtos_get_current_task();
    if (current == NULL || current->priority != 0U || current->state != RTOS_TASK_STATE_RUNNING) {
        printf("Error: Current task after kernel_init is not idle in RUNNING state.\n");
        return 2;
    }

    /* Initialize and register taskA (prio 2) and taskB (prio 4) */
    if (rtos_task_init(&taskA, dummy_task_entry, NULL, 2U, stackA, RTOS_MIN_STACK_WORDS) != RTOS_OK) {
        printf("Error: rtos_task_init failed for taskA.\n");
        return 3;
    }
    if (rtos_task_register(&taskA) != RTOS_OK) {
        printf("Error: rtos_task_register failed for taskA.\n");
        return 4;
    }

    if (rtos_task_init(&taskB, dummy_task_entry, NULL, 4U, stackB, RTOS_MIN_STACK_WORDS) != RTOS_OK) {
        printf("Error: rtos_task_init failed for taskB.\n");
        return 5;
    }
    if (rtos_task_register(&taskB) != RTOS_OK) {
        printf("Error: rtos_task_register failed for taskB.\n");
        return 6;
    }

    /* Context switch must promote highest-priority READY taskB to RUNNING */
    current = rtos_context_switch();
    if (current != &taskB) {
        printf("Error: rtos_context_switch did not select taskB (prio 4).\n");
        return 7;
    }
    if (taskB.state != RTOS_TASK_STATE_RUNNING) {
        printf("Error: taskB is not in RUNNING state.\n");
        return 8;
    }
    if (taskA.state != RTOS_TASK_STATE_READY) {
        printf("Error: taskA is not in READY state.\n");
        return 9;
    }

    /* Delay taskB for 3 ticks and switch: taskA must take over as RUNNING */
    if (rtos_task_delay(&taskB, 3U) != RTOS_OK) {
        printf("Error: rtos_task_delay failed for taskB.\n");
        return 10;
    }

    current = rtos_context_switch();
    if (current != &taskA) {
        printf("Error: rtos_context_switch did not select taskA while taskB is delayed.\n");
        return 11;
    }
    if (taskB.state != RTOS_TASK_STATE_DELAYED) {
        printf("Error: taskB is not in DELAYED state.\n");
        return 12;
    }
    if (taskA.state != RTOS_TASK_STATE_RUNNING) {
        printf("Error: taskA is not in RUNNING state.\n");
        return 13;
    }

    /* Advance 3 ticks so taskB transitions from DELAYED back to READY */
    rtos_tick(); 
    rtos_tick(); 
    rtos_tick(); 

    if (taskB.state != RTOS_TASK_STATE_READY) {
        printf("Error: taskB did not wake up after 3 delay ticks.\n");
        return 14;
    }

    /* Next context switch preempts taskA back to READY and resumes taskB */
    current = rtos_context_switch();
    if (current != &taskB) {
        printf("Error: rtos_context_switch did not return control to taskB upon wake-up.\n");
        return 15;
    }
    if (taskB.state != RTOS_TASK_STATE_RUNNING) {
        printf("Error: Woken taskB is not in RUNNING state.\n");
        return 16;
    }
    if (taskA.state != RTOS_TASK_STATE_READY) {
        printf("Error: Displaced taskA did not transition to READY state.\n");
        return 17;
    }

    printf("MT4: All current task, RUNNING/READY/DELAYED state, and context switch tests OK.\n");
    return 0;
}
