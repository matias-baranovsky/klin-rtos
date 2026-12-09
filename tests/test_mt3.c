#include "rtos.h"
#include <stdio.h>
#include <stdint.h>

static void dummy_task_entry(void *arg)
{
    (void)arg;
}

int main(void)
{
    static rtos_task_t task1;
    static rtos_task_t task2;
    static uint32_t stack1[RTOS_MIN_STACK_WORDS];
    static uint32_t stack2[RTOS_MIN_STACK_WORDS];

    task1.state = RTOS_TASK_STATE_UNUSED;
    task2.state = RTOS_TASK_STATE_UNUSED;

    /* 1. Inicializar kernel y verificar tarea idle por defecto */
    if (rtos_kernel_init() != RTOS_OK) {
        printf("Error: rtos_kernel_init falló.\n");
        return 1;
    }

    if (rtos_get_tick_count() != 0U) {
        printf("Error: Contador de ticks inicial no es 0.\n");
        return 2;
    }

    /* Fallback a idle cuando no hay tareas listas */
    rtos_task_t *next = rtos_pick_next_task();
    if (next == NULL || next->priority != 0U) {
        printf("Error: El scheduler no devolvió la tarea idle por defecto.\n");
        return 3;
    }

    /* 2. Inicializar y registrar dos tareas con diferentes prioridades */
    /* Tarea 1: Prioridad baja (1) */
    if (rtos_task_init(&task1, dummy_task_entry, NULL, 1U, stack1, RTOS_MIN_STACK_WORDS) != RTOS_OK) {
        printf("Error: rtos_task_init falló para task1.\n");
        return 4;
    }
    if (rtos_task_register(&task1) != RTOS_OK) {
        printf("Error: rtos_task_register falló para task1.\n");
        return 5;
    }

    /* Tarea 2: Prioridad alta (5) */
    if (rtos_task_init(&task2, dummy_task_entry, NULL, 5U, stack2, RTOS_MIN_STACK_WORDS) != RTOS_OK) {
        printf("Error: rtos_task_init falló para task2.\n");
        return 6;
    }
    if (rtos_task_register(&task2) != RTOS_OK) {
        printf("Error: rtos_task_register falló para task2.\n");
        return 7;
    }

    /* 3. Comprobar selección por prioridad: task2 (prio 5) debe ganar sobre task1 (prio 1) */
    next = rtos_pick_next_task();
    if (next != &task2) {
        printf("Error: Scheduler no seleccionó la tarea de mayor prioridad (task2).\n");
        return 8;
    }

    /* 4. Probar retardo y avance de ticks */
    /* Si ponemos task2 en delay por 5 ticks, task1 debe ganar la selección */
    if (rtos_task_delay(&task2, 5U) != RTOS_OK) {
        printf("Error: rtos_task_delay falló.\n");
        return 9;
    }

    next = rtos_pick_next_task();
    if (next != &task1) {
        printf("Error: Scheduler no seleccionó task1 cuando task2 está retardada.\n");
        return 10;
    }

    /* Avanzar ticks de a uno hasta antes de cumplirse el retardo (4 ticks) */
    for (uint32_t t = 0U; t < 4U; ++t) {
        rtos_tick();
    }

    if (rtos_pick_next_task() != &task1) {
        printf("Error: task2 despertó antes de tiempo.\n");
        return 11;
    }

    /* El tick 5 cumple el retardo de task2 */
    rtos_tick();

    /* Ahora task2 (prio 5) vuelve a estar READY y debe ganar nuevamente */
    next = rtos_pick_next_task();
    if (next != &task2) {
        printf("Error: task2 no volvió a estado READY al cumplirse sus ticks de retardo.\n");
        return 12;
    }

    printf("MT3: Todas las pruebas de prioridades, idle, retardo y ticks OK.\n");
    return 0;
}
