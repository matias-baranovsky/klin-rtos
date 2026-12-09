#include "rtos.h"
#include <stdio.h>
#include <stdint.h>

static void dummy_task_entry(void *arg)
{
    (void)arg;
}

int main(void)
{
    static rtos_sem_t sem;
    static rtos_task_t task1;
    static uint32_t stack1[RTOS_MIN_STACK_WORDS];

    task1.state = RTOS_TASK_STATE_UNUSED;

    /* 1. Inicializar kernel */
    if (rtos_kernel_init() != RTOS_OK) {
        printf("Error: rtos_kernel_init falló.\n");
        return 1;
    }

    /* 2. Pruebas de inicialización de semáforo */
    if (rtos_sem_init(NULL, 1U, 1U) != RTOS_ERR_NULL_PTR) {
        printf("Error: No se rechazó puntero nulo en rtos_sem_init.\n");
        return 2;
    }
    if (rtos_sem_init(&sem, 2U, 1U) != RTOS_ERR_INVALID_PARAM) {
        printf("Error: No se rechazó initial_count > max_count.\n");
        return 3;
    }
    if (rtos_sem_init(&sem, 0U, 0U) != RTOS_ERR_INVALID_PARAM) {
        printf("Error: No se rechazó max_count == 0.\n");
        return 4;
    }
    if (rtos_sem_init(&sem, 1U, 2U) != RTOS_OK) {
        printf("Error: rtos_sem_init válido falló.\n");
        return 5;
    }

    /* 3. Give y Take sin bloqueo cuando hay recursos */
    /* Semáforo inicializado en count = 1, max = 2 */
    if (rtos_sem_take(&sem, NULL) != RTOS_OK) {
        printf("Error: rtos_sem_take falló teniendo count = 1.\n");
        return 6;
    }
    /* Ahora count = 0 */
    if (rtos_sem_take(&sem, NULL) != RTOS_ERR_WOULD_BLOCK) {
        printf("Error: rtos_sem_take sin tarea no devolvió WOULD_BLOCK con count = 0.\n");
        return 7;
    }

    /* Hacer give cuando count = 0 y sin waiters incrementa count a 1 */
    if (rtos_sem_give(&sem) != RTOS_OK) {
        printf("Error: rtos_sem_give falló.\n");
        return 8;
    }

    /* Saturación en max_count (max = 2) */
    if (rtos_sem_give(&sem) != RTOS_OK) {
        printf("Error: segundo rtos_sem_give falló al llegar a max_count.\n");
        return 9;
    }
    if (rtos_sem_give(&sem) != RTOS_ERR_FULL) {
        printf("Error: rtos_sem_give no devolvió RTOS_ERR_FULL al superar max_count.\n");
        return 10;
    }

    /* 4. Bloqueo de una tarea cuando el semáforo está en 0 y despertar con rtos_sem_give */
    /* Dejar el semáforo en 0 consumiendo los 2 recursos */
    rtos_sem_init(&sem, 0U, 1U);

    /* Inicializar y registrar tarea1 (prio 3) */
    if (rtos_task_init(&task1, dummy_task_entry, NULL, 3U, stack1, RTOS_MIN_STACK_WORDS) != RTOS_OK ||
        rtos_task_register(&task1) != RTOS_OK) {
        printf("Error registrando task1.\n");
        return 11;
    }

    /* Intentar take con task1 provista cuando count = 0 -> debe bloquear task1 */
    if (rtos_sem_take(&sem, &task1) != RTOS_ERR_WOULD_BLOCK) {
        printf("Error: rtos_sem_take con tarea no devolvió WOULD_BLOCK.\n");
        return 12;
    }
    if (task1.state != RTOS_TASK_STATE_BLOCKED) {
        printf("Error: task1 no pasó a estado BLOCKED.\n");
        return 13;
    }

    /* Verificar que el scheduler ignora tareas bloqueadas (no deben ser elegidas como READY) */
    rtos_task_t *next = rtos_pick_next_task();
    if (next == &task1) {
        printf("Error: El scheduler eligió una tarea bloqueada (task1).\n");
        return 14;
    }

    /* Hacer give en el semáforo -> debe sacar a task1 de espera y pasarla a READY */
    if (rtos_sem_give(&sem) != RTOS_OK) {
        printf("Error: rtos_sem_give falló con tarea bloqueada.\n");
        return 15;
    }
    if (task1.state != RTOS_TASK_STATE_READY) {
        printf("Error: task1 no pasó a estado READY tras rtos_sem_give.\n");
        return 16;
    }

    /* Ahora el scheduler debe poder elegir a task1 si es la de mayor prioridad */
    next = rtos_pick_next_task();
    if (next != &task1) {
        printf("Error: El scheduler no seleccionó a task1 tras su despertar.\n");
        return 17;
    }

    printf("MT5: Todas las pruebas de semáforos, bloqueo, despertar y saturación OK.\n");
    return 0;
}

