#include "rtos.h"
#include <stdio.h>
#include <stdint.h>

static void dummy_task_entry(void *arg)
{
    (void)arg;
}

int main(void)
{
    static rtos_task_t task;
    static rtos_task_t task_prio1;
    static rtos_task_t task_prio5;
    static uint32_t stack[RTOS_MIN_STACK_WORDS];
    static uint32_t stack1[RTOS_MIN_STACK_WORDS];
    static uint32_t stack5[RTOS_MIN_STACK_WORDS];
    static rtos_sem_t sem;

    task.state = RTOS_TASK_STATE_UNUSED;
    task_prio1.state = RTOS_TASK_STATE_UNUSED;
    task_prio5.state = RTOS_TASK_STATE_UNUSED;

    /* 1. Inicializar kernel */
    if (rtos_kernel_init() != RTOS_OK) {
        printf("Error: rtos_kernel_init falló.\n");
        return 1;
    }

    /* 2. Pruebas de Stack High-Water Mark (rtos_task_free_stack_words) */
    if (rtos_task_init(&task, dummy_task_entry, NULL, 1U, stack, RTOS_MIN_STACK_WORDS) != RTOS_OK) {
        printf("Error: rtos_task_init falló para prueba de stack.\n");
        return 2;
    }

    uint32_t free_words = rtos_task_free_stack_words(&task);
    if (free_words != RTOS_MIN_STACK_WORDS) {
        printf("Error: High-Water Mark inicial incorrecto (%u).\n", (unsigned int)free_words);
        return 3;
    }

    /* Edge Case: rtos_task_free_stack_words(NULL) debe retornar 0U */
    if (rtos_task_free_stack_words(NULL) != 0U) {
        printf("Error: rtos_task_free_stack_words(NULL) no devolvió 0U.\n");
        return 4;
    }

    /* Simular consumo escribiendo desde el tope de la pila hacia abajo */
    for (uint32_t i = RTOS_MIN_STACK_WORDS - 10U; i < RTOS_MIN_STACK_WORDS; ++i) {
        stack[i] = 0x12345678U;
    }

    free_words = rtos_task_free_stack_words(&task);
    if (free_words != (RTOS_MIN_STACK_WORDS - 10U)) {
        printf("Error: High-Water Mark tras consumo incorrecto (%u).\n", (unsigned int)free_words);
        return 5;
    }

    /* 3. Edge Cases y códigos de error específicos */
    /* Rechazo de prioridad 0 en tarea de usuario (reservada para idle) -> Debe resetear task.state a UNUSED para reusar */
    task.state = RTOS_TASK_STATE_UNUSED;
    if (rtos_task_init(&task, dummy_task_entry, NULL, 0U, stack, RTOS_MIN_STACK_WORDS) != RTOS_ERR_INVALID_PRIO) {
        printf("Error: rtos_task_init no rechazó prioridad 0 con RTOS_ERR_INVALID_PRIO.\n");
        return 6;
    }

    /* Inicializar task con prioridad válida (1U) para siguientes pruebas */
    task.state = RTOS_TASK_STATE_UNUSED;
    if (rtos_task_init(&task, dummy_task_entry, NULL, 1U, stack, RTOS_MIN_STACK_WORDS) != RTOS_OK) {
        printf("Error inicializando task con prioridad 1U.\n");
        return 60;
    }

    /* Registro de tarea UNUSED debe devolver RTOS_ERR_INVALID_STATE */
    rtos_task_t uninit_task;
    uninit_task.state = RTOS_TASK_STATE_UNUSED;
    if (rtos_task_register(&uninit_task) != RTOS_ERR_INVALID_STATE) {
        printf("Error: rtos_task_register no rechazó tarea UNUSED con RTOS_ERR_INVALID_STATE.\n");
        return 7;
    }

    /* Doble registro de una misma tarea debe retornar RTOS_OK sin duplicar */
    if (rtos_task_register(&task) != RTOS_OK || rtos_task_register(&task) != RTOS_OK) {
        printf("Error: Doble registro de tarea falló.\n");
        return 8;
    }

    /* Delay con ticks excediendo RTOS_MAX_DELAY_TICKS debe devolver RTOS_ERR_INVALID_PARAM */
    if (rtos_task_delay(&task, RTOS_MAX_DELAY_TICKS + 1U) != RTOS_ERR_INVALID_PARAM) {
        printf("Error: rtos_task_delay no rechazó retardo excesivo con RTOS_ERR_INVALID_PARAM.\n");
        return 9;
    }

    /* 4. Pruebas de semáforo: despertar por prioridad entre múltiples tareas bloqueadas */
    if (rtos_sem_init(&sem, 0U, 2U) != RTOS_OK) {
        printf("Error inicializando semáforo para pruebas de prioridad.\n");
        return 10;
    }

    if (rtos_task_init(&task_prio1, dummy_task_entry, NULL, 1U, stack1, RTOS_MIN_STACK_WORDS) != RTOS_OK ||
        rtos_task_register(&task_prio1) != RTOS_OK) {
        printf("Error registrando task_prio1.\n");
        return 11;
    }

    if (rtos_task_init(&task_prio5, dummy_task_entry, NULL, 5U, stack5, RTOS_MIN_STACK_WORDS) != RTOS_OK ||
        rtos_task_register(&task_prio5) != RTOS_OK) {
        printf("Error registrando task_prio5.\n");
        return 12;
    }

    /* Ambas toman el semáforo en 0 y quedan BLOCKED */
    (void)rtos_sem_take(&sem, &task_prio1);
    (void)rtos_sem_take(&sem, &task_prio5);

    if (task_prio1.state != RTOS_TASK_STATE_BLOCKED || task_prio5.state != RTOS_TASK_STATE_BLOCKED) {
        printf("Error: Las tareas no quedaron bloqueadas.\n");
        return 13;
    }

    /* Al hacer give, debe despertar a task_prio5 (prioridad 5 > 1) antes que a task_prio1 */
    if (rtos_sem_give(&sem) != RTOS_OK) {
        printf("Error en rtos_sem_give.\n");
        return 14;
    }

    if (task_prio5.state != RTOS_TASK_STATE_READY) {
        printf("Error: rtos_sem_give no despertó a la tarea de mayor prioridad (task_prio5).\n");
        return 15;
    }

    if (task_prio1.state != RTOS_TASK_STATE_BLOCKED) {
        printf("Error: task_prio1 no debió despertar todavía.\n");
        return 16;
    }

    printf("MT7: Pruebas de edge cases, prioridad 0, High-Water Mark y despertar por prioridad OK.\n");
    return 0;
}
