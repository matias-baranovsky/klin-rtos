#include "rtos.h"
#include <stdio.h>
#include <stdint.h>

static void sample_task_entry(void *arg)
{
    (void)arg;
}

int main(void)
{
    static uint32_t test_stack[RTOS_MIN_STACK_WORDS];

    /* 1. Probar rtos_port_stack_init() */
    uint32_t *sp = rtos_port_stack_init(test_stack, RTOS_MIN_STACK_WORDS, sample_task_entry, (void *)0xDEADBEEFU);
    if (sp == NULL) {
        printf("Error: rtos_port_stack_init devolvió NULL.\n");
        return 1;
    }

    /* 2. Verificar alineación a 8 bytes del sp resultante */
    if (((uintptr_t)sp & 0x7U) != 0U) {
        printf("Error: El SP inicial del port no está alineado a 8 bytes (%p).\n", (void *)sp);
        return 2;
    }

    /* 3. Verificar el frame inicial simulado para Cortex-M */
    /*
     * Orden de apilado en rtos_port_stack_init (desde sp actual hacia arriba):
     * [R4..R11, R0, R1, R2, R3, R12, LR, PC, xPSR]
     */
    /* sp apunta actualmente al registro R4 */
    if (sp[0] != 0x04040404U) { printf("Error en R4\n"); return 3; }
    if (sp[7] != 0x11111111U) { printf("Error en R11\n"); return 4; }
    if (sp[8] != (uint32_t)(uintptr_t)0xDEADBEEFU) { printf("Error en R0 (argumento)\n"); return 5; }
    if (sp[11] != 0x03030303U) { printf("Error en R3\n"); return 6; }
    if (sp[13] != 0xFFFFFFFDU) { printf("Error en LR (EXC_RETURN)\n"); return 7; }
    if (sp[14] != (uint32_t)(uintptr_t)sample_task_entry) { printf("Error en PC (entry)\n"); return 8; }
    if (sp[15] != 0x01000000U) { printf("Error en xPSR (Thumb bit)\n"); return 9; }

    /* 4. Probar rtos_enter_critical() / rtos_exit_critical() */
    rtos_enter_critical();
    rtos_exit_critical();

    /* 5. Probar rtos_systick_handler() y rtos_pendsv_handler() */
    if (rtos_kernel_init() != RTOS_OK) {
        printf("Error: rtos_kernel_init falló en test_mt6.\n");
        return 10;
    }

    rtos_tick_t tick_before = rtos_get_tick_count();
    rtos_systick_handler();
    if (rtos_get_tick_count() != tick_before + 1U) {
        printf("Error: rtos_systick_handler no incrementó los ticks.\n");
        return 11;
    }

    rtos_task_t *switched = rtos_pendsv_handler();
    if (switched == NULL) {
        printf("Error: rtos_pendsv_handler devolvió NULL.\n");
        return 12;
    }

    printf("MT6: Verificaciones del port ARM Cortex-M (stack init, alineación, handlers) OK.\n");
    return 0;
}
