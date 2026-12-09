#include "rtos.h"
#include <stdio.h>
#include <stdint.h>

static void sample_task_entry(void *arg)
{
    (void)arg;
}

int main(void)
{
    static rtos_task_t task;
    static uint32_t stack[RTOS_MIN_STACK_WORDS];

    /* 1. Inicializar TCB explícitamente en UNUSED para la prueba */
    task.state = RTOS_TASK_STATE_UNUSED;

    /* 2. Prueba de rechazo de punteros nulos */
    if (rtos_task_init(NULL, sample_task_entry, NULL, 1U, stack, RTOS_MIN_STACK_WORDS) != RTOS_ERR_NULL_PTR) {
        printf("Error: No se rechazó puntero nulo a TCB.\n");
        return 1;
    }

    if (rtos_task_init(&task, NULL, NULL, 1U, stack, RTOS_MIN_STACK_WORDS) != RTOS_ERR_NULL_PTR) {
        printf("Error: No se rechazó puntero nulo a función de entrada.\n");
        return 2;
    }

    if (rtos_task_init(&task, sample_task_entry, NULL, 1U, NULL, RTOS_MIN_STACK_WORDS) != RTOS_ERR_NULL_PTR) {
        printf("Error: No se rechazó puntero nulo a stack.\n");
        return 3;
    }

    /* 3. Prueba de rechazo de stack insuficiente */
    if (rtos_task_init(&task, sample_task_entry, NULL, 1U, stack, RTOS_MIN_STACK_WORDS - 1U) != RTOS_ERR_INVALID_STACK) {
        printf("Error: No se rechazó stack menor a RTOS_MIN_STACK_WORDS.\n");
        return 4;
    }

    /* 4. Prueba de inicialización válida */
    rtos_status_t status = rtos_task_init(&task, sample_task_entry, (void *)0x12345678U, 2U, stack, RTOS_MIN_STACK_WORDS);
    if (status != RTOS_OK) {
        printf("Error: rtos_task_init falló con código %d.\n", (int)status);
        return 5;
    }

    /* 5. Prueba de rechazo de doble inicialización (TCB ya en uso) */
    if (rtos_task_init(&task, sample_task_entry, NULL, 1U, stack, RTOS_MIN_STACK_WORDS) != RTOS_ERR_ALREADY_INIT) {
        printf("Error: No se rechazó doble inicialización sobre TCB activo.\n");
        return 6;
    }

    /* 6. Verificación de centinela en la pila y alineación de sp a 8 bytes */
    /* Comprobar que los elementos de la pila (excepto posiblemente donde sp apunta) tengan el centinela 0xA5A5A5A5U */
    for (uint32_t i = 0U; i < RTOS_MIN_STACK_WORDS; ++i) {
        if (stack[i] != 0xA5A5A5A5U) {
            printf("Error: Patrón centinela alterado o no aplicado en stack[%u].\n", (unsigned int)i);
            return 7;
        }
    }

    /* Comprobar que sp esté alineado a 8 bytes (múltiplo de 8 bytes, es decir, ((uintptr_t)sp & 0x7U) == 0) */
    if (((uintptr_t)task.sp & 0x7U) != 0U) {
        printf("Error: El stack pointer (sp) no está alineado a 8 bytes (%p).\n", (void *)task.sp);
        return 8;
    }

    /* Comprobar campos del TCB */
    if (task.state != RTOS_TASK_STATE_READY ||
        task.priority != 2U ||
        task.entry != sample_task_entry ||
        task.arg != (void *)0x12345678U ||
        task.stack_base != stack ||
        task.stack_words != RTOS_MIN_STACK_WORDS) {
        printf("Error: Campos del TCB no coinciden con los valores esperados.\n");
        return 9;
    }

    printf("MT2: Todas las pruebas de inicialización estática, centinelas y alineación OK.\n");
    return 0;
}
