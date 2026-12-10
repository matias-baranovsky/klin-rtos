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
        printf("Error: rtos_port_stack_init returned NULL.\n");
        return 1;
    }

    /* Resulting SP must satisfy strict 8-byte alignment */
    if (((uintptr_t)sp & 0x7U) != 0U) {
        printf("Error: Port initial SP is not 8-byte aligned (%p).\n", (void *)sp);
        return 2;
    }

    /*
     * Verify 16-word frame layout starting at sp:
     * [R4..R11 (sp[0..7]), R0..R3, R12, LR, PC, xPSR (sp[8..15])].
     */
    if (sp[0] != 0x04040404U) { printf("Error in R4\n"); return 3; }
    if (sp[7] != 0x11111111U) { printf("Error in R11\n"); return 4; }
    if (sp[8] != (uint32_t)(uintptr_t)0xDEADBEEFU) { printf("Error in R0 (argument)\n"); return 5; }
    if (sp[11] != 0x03030303U) { printf("Error in R3\n"); return 6; }
    if (sp[13] != 0xFFFFFFFDU) { printf("Error in LR (EXC_RETURN)\n"); return 7; }
    if (sp[14] != (uint32_t)(uintptr_t)sample_task_entry) { printf("Error in PC (entry)\n"); return 8; }
    if (sp[15] != 0x01000000U) { printf("Error in xPSR (Thumb bit)\n"); return 9; }

    /* Exercise critical-section entry/exit pairing */
    rtos_enter_critical();
    rtos_exit_critical();

    /* Bring up kernel and verify SysTick tick advancement and PendSV switch hook */
    if (rtos_kernel_init() != RTOS_OK) {
        printf("Error: rtos_kernel_init failed in test_mt6.\n");
        return 10;
    }

    rtos_tick_t tick_before = rtos_get_tick_count();
    rtos_systick_handler();
    if (rtos_get_tick_count() != tick_before + 1U) {
        printf("Error: rtos_systick_handler did not increment ticks.\n");
        return 11;
    }

    rtos_task_t *switched = rtos_pendsv_handler();
    if (switched == NULL) {
        printf("Error: rtos_pendsv_handler returned NULL.\n");
        return 12;
    }

    printf("MT6: ARM Cortex-M port verifications (stack init, alignment, handlers) OK.\n");
    return 0;
}
