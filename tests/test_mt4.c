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
        printf("Error: rtos_kernel_init falló.\n");
        return 1;
    }

    rtos_task_t *current = rtos_get_current_task();
    if (current == NULL || current->priority != 0U || current->state != RTOS_TASK_STATE_RUNNING) {
        printf("Error: La tarea actual tras kernel_init no es la idle en estado RUNNING.\n");
        return 2;
    }

    /* Initialize and register taskA (prio 2) and taskB (prio 4) */
    if (rtos_task_init(&taskA, dummy_task_entry, NULL, 2U, stackA, RTOS_MIN_STACK_WORDS) != RTOS_OK) {
        printf("Error: rtos_task_init falló para taskA.\n");
        return 3;
    }
    if (rtos_task_register(&taskA) != RTOS_OK) {
        printf("Error: rtos_task_register falló para taskA.\n");
        return 4;
    }

    if (rtos_task_init(&taskB, dummy_task_entry, NULL, 4U, stackB, RTOS_MIN_STACK_WORDS) != RTOS_OK) {
        printf("Error: rtos_task_init falló para taskB.\n");
        return 5;
    }
    if (rtos_task_register(&taskB) != RTOS_OK) {
        printf("Error: rtos_task_register falló para taskB.\n");
        return 6;
    }

    /* Context switch must promote highest-priority READY taskB to RUNNING */
    current = rtos_context_switch();
    if (current != &taskB) {
        printf("Error: rtos_context_switch no seleccionó taskB (prio 4).\n");
        return 7;
    }
    if (taskB.state != RTOS_TASK_STATE_RUNNING) {
        printf("Error: taskB no está en estado RUNNING.\n");
        return 8;
    }
    if (taskA.state != RTOS_TASK_STATE_READY) {
        printf("Error: taskA no está en estado READY.\n");
        return 9;
    }

    /* Delay taskB for 3 ticks and switch: taskA must take over as RUNNING */
    if (rtos_task_delay(&taskB, 3U) != RTOS_OK) {
        printf("Error: rtos_task_delay falló para taskB.\n");
        return 10;
    }

    current = rtos_context_switch();
    if (current != &taskA) {
        printf("Error: rtos_context_switch no seleccionó taskA cuando taskB está retardada.\n");
        return 11;
    }
    if (taskB.state != RTOS_TASK_STATE_DELAYED) {
        printf("Error: taskB no está en estado DELAYED.\n");
        return 12;
    }
    if (taskA.state != RTOS_TASK_STATE_RUNNING) {
        printf("Error: taskA no está en estado RUNNING.\n");
        return 13;
    }

    /* Advance 3 ticks so taskB transitions from DELAYED back to READY */
    rtos_tick(); 
    rtos_tick(); 
    rtos_tick(); 

    if (taskB.state != RTOS_TASK_STATE_READY) {
        printf("Error: taskB no despertó tras cumplirse los 3 ticks de retardo.\n");
        return 14;
    }

    /* Next context switch preempts taskA back to READY and resumes taskB */
    current = rtos_context_switch();
    if (current != &taskB) {
        printf("Error: rtos_context_switch no devolvió el control a taskB tras su despertar.\n");
        return 15;
    }
    if (taskB.state != RTOS_TASK_STATE_RUNNING) {
        printf("Error: taskB despertada no está en RUNNING.\n");
        return 16;
    }
    if (taskA.state != RTOS_TASK_STATE_READY) {
        printf("Error: taskA desplazada no pasó a READY.\n");
        return 17;
    }

    printf("MT4: Todas las pruebas de tarea actual, estados RUNNING/READY/DELAYED y cambio de contexto OK.\n");
    return 0;
}
