#include "rtos.h"
#include <stdio.h>
#include <stdint.h>

static void dummy_task_entry(void *arg)
{
    (void)arg;
}

int main(void)
{
    static rtos_task_t taskA;
    static rtos_task_t taskB;
    static uint32_t stackA[RTOS_MIN_STACK_WORDS];
    static uint32_t stackB[RTOS_MIN_STACK_WORDS];

    taskA.state = RTOS_TASK_STATE_UNUSED;
    taskB.state = RTOS_TASK_STATE_UNUSED;

    /* 1. Inicializar kernel */
    if (rtos_kernel_init() != RTOS_OK) {
        printf("Error: rtos_kernel_init falló.\n");
        return 1;
    }

    /* Verificar que tras kernel_init, la tarea actual es la idle en RUNNING */
    rtos_task_t *current = rtos_get_current_task();
    if (current == NULL || current->priority != 0U || current->state != RTOS_TASK_STATE_RUNNING) {
        printf("Error: La tarea actual tras kernel_init no es la idle en estado RUNNING.\n");
        return 2;
    }

    /* 2. Inicializar y registrar dos tareas de usuario con distintas prioridades */
    /* taskA: Prioridad 2 */
    if (rtos_task_init(&taskA, dummy_task_entry, NULL, 2U, stackA, RTOS_MIN_STACK_WORDS) != RTOS_OK) {
        printf("Error: rtos_task_init falló para taskA.\n");
        return 3;
    }
    if (rtos_task_register(&taskA) != RTOS_OK) {
        printf("Error: rtos_task_register falló para taskA.\n");
        return 4;
    }

    /* taskB: Prioridad 4 (mayor que taskA) */
    if (rtos_task_init(&taskB, dummy_task_entry, NULL, 4U, stackB, RTOS_MIN_STACK_WORDS) != RTOS_OK) {
        printf("Error: rtos_task_init falló para taskB.\n");
        return 5;
    }
    if (rtos_task_register(&taskB) != RTOS_OK) {
        printf("Error: rtos_task_register falló para taskB.\n");
        return 6;
    }

    /* 3. Despachar scheduler: taskB (prio 4) debe pasar a RUNNING, taskA pasa a READY */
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

    /* 4. Retardar taskB por 3 ticks. Al despachar, taskA (prio 2) debe pasar a RUNNING */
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

    /* 5. Avanzar 3 ticks: taskB debe despertar (pasar a READY) */
    rtos_tick(); /* tick 1 */
    rtos_tick(); /* tick 2 */
    rtos_tick(); /* tick 3 */

    if (taskB.state != RTOS_TASK_STATE_READY) {
        printf("Error: taskB no despertó tras cumplirse los 3 ticks de retardo.\n");
        return 14;
    }

    /* Despachar nuevamente: taskB (prio 4) debe recuperar el control (RUNNING), taskA pasa a READY */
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
