#include "rtos.h"
#include <stdio.h>
#include <stdint.h>

/* Stub task entry used to verify PC and stack frame layout in MT6 */
static void sample_task_entry(void *arg)
{
    (void)arg;
}

int main(void)
{
    /* Static stack buffer for port stack-initialization verification */
    static uint32_t test_stack[RTOS_MIN_STACK_WORDS];

    /* Initialize initial simulated stack frame with task argument 0xDEADBEEFU */
    uint32_t *sp = rtos_port_stack_init(test_stack, RTOS_MIN_STACK_WORDS, sample_task_entry, (void *)0xDEADBEEFU);
    if (sp == NULL) {
        printf("Error: rtos_port_stack_init devolvió NULL.\n");
        return 1;
    }

    /* Resulting SP must satisfy strict 8-byte alignment */
    if (((uintptr_t)sp & 0x7U) != 0U) {
        printf("Error: El SP inicial del port no está alineado a 8 bytes (%p).\n", (void *)sp);
        return 2;
    }

    /*
     * Verify 16-word frame layout starting at sp:
     * [R4..R11 (sp[0..7]), R0..R3, R12, LR, PC, xPSR (sp[8..15])].
     */
    if (sp[0] != 0x04040404U) { printf("Error en R4\n"); return 3; }
    if (sp[7] != 0x11111111U) { printf("Error en R11\n"); return 4; }
    if (sp[8] != (uint32_t)(uintptr_t)0xDEADBEEFU) { printf("Error en R0 (argumento)\n"); return 5; }
    if (sp[11] != 0x03030303U) { printf("Error en R3\n"); return 6; }
    if (sp[13] != 0xFFFFFFFDU) { printf("Error en LR (EXC_RETURN)\n"); return 7; }
    if (sp[14] != (uint32_t)(uintptr_t)sample_task_entry) { printf("Error en PC (entry)\n"); return 8; }
    if (sp[15] != 0x01000000U) { printf("Error en xPSR (Thumb bit)\n"); return 9; }

    /* Exercise critical-section entry/exit pairing */
    rtos_enter_critical();
    rtos_exit_critical();

    /* Bring up kernel and verify SysTick tick advancement and PendSV switch hook */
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
