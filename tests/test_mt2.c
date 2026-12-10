#include "rtos.h"
#include <stdio.h>
#include <stdint.h>

/* Stub task entry used to test TCB initialization and parameter storage */
static void sample_task_entry(void *arg)
{
    (void)arg;
}

int main(void)
{
    /* Static TCB and stack storage with no heap usage */
    static rtos_task_t task;
    static uint32_t stack[RTOS_MIN_STACK_WORDS];

    /* Seed initial state as UNUSED so rtos_task_init can claim the TCB */
    task.state = RTOS_TASK_STATE_UNUSED;

    /* Reject NULL pointers for TCB, task entry function, and stack buffer */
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

    /* Reject stack sizes smaller than the minimum word threshold */
    if (rtos_task_init(&task, sample_task_entry, NULL, 1U, stack, RTOS_MIN_STACK_WORDS - 1U) != RTOS_ERR_INVALID_STACK) {
        printf("Error: No se rechazó stack menor a RTOS_MIN_STACK_WORDS.\n");
        return 4;
    }

    /* Happy-path initialization with a non-NULL argument pointer and priority 2 */
    rtos_status_t status = rtos_task_init(&task, sample_task_entry, (void *)0x12345678U, 2U, stack, RTOS_MIN_STACK_WORDS);
    if (status != RTOS_OK) {
        printf("Error: rtos_task_init falló con código %d.\n", (int)status);
        return 5;
    }

    /* Prevent re-initializing an already active/initialized TCB */
    if (rtos_task_init(&task, sample_task_entry, NULL, 1U, stack, RTOS_MIN_STACK_WORDS) != RTOS_ERR_ALREADY_INIT) {
        printf("Error: No se rechazó doble inicialización sobre TCB activo.\n");
        return 6;
    }

    /* Verify sentinel fill across the entire stack and 8-byte SP alignment */
    for (uint32_t i = 0U; i < RTOS_MIN_STACK_WORDS; ++i) {
        if (stack[i] != 0xA5A5A5A5U) {
            printf("Error: Patrón centinela alterado o no aplicado en stack[%u].\n", (unsigned int)i);
            return 7;
        }
    }

    /* Low 3 bits of SP must be zero to guarantee 8-byte stack alignment */
    if (((uintptr_t)task.sp & 0x7U) != 0U) {
        printf("Error: El stack pointer (sp) no está alineado a 8 bytes (%p).\n", (void *)task.sp);
        return 8;
    }

    /* Verify all initialized TCB fields match expected inputs */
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
