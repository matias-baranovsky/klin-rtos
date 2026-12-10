#include "rtos.h"
#include <stdio.h>
#include <stdint.h>

/* No-op task entry used to exercise multi-port stack and critical-section rules */
static void sample_task_entry(void *arg)
{
    (void)arg;
}

int main(void)
{
    /* Static stack buffer for port boundary and nesting verification */
    static uint32_t test_stack[RTOS_MIN_STACK_WORDS];

    /* Reject NULL stack/entry pointers and undersized stacks before framing */
    if (rtos_port_stack_init(NULL, RTOS_MIN_STACK_WORDS, sample_task_entry, NULL) != NULL) {
        printf("Error: rtos_port_stack_init no rechazó stack_base == NULL.\n");
        return 10;
    }
    if (rtos_port_stack_init(test_stack, RTOS_MIN_STACK_WORDS, NULL, NULL) != NULL) {
        printf("Error: rtos_port_stack_init no rechazó entry == NULL.\n");
        return 11;
    }
    if (rtos_port_stack_init(test_stack, RTOS_MIN_STACK_WORDS - 1U, sample_task_entry, NULL) != NULL) {
        printf("Error: rtos_port_stack_init no rechazó stack_words insuficiente.\n");
        return 12;
    }

    /* Initialize valid frame with argument 0xCAFEBABEU and verify non-NULL SP */
    uint32_t *sp = rtos_port_stack_init(test_stack, RTOS_MIN_STACK_WORDS, sample_task_entry, (void *)0xCAFEBABEU);
    if (sp == NULL) {
        printf("Error: rtos_port_stack_init devolvió NULL.\n");
        return 1;
    }

    /* Enforce 8-byte SP alignment across active ports */
    if (((uintptr_t)sp & 0x7U) != 0U) {
        printf("Error: El SP inicial del port no está alineado a 8 bytes (%p).\n", (void *)sp);
        return 2;
    }

    /* Test nested critical sections and underflow safety on extra exits */
    rtos_enter_critical();
    rtos_enter_critical();
    rtos_exit_critical();
    /* Nesting depth is still 1 here; extra exits clamp safely at 0 */
    rtos_exit_critical();
    rtos_exit_critical(); /* Extra exit seguro */

    /* Initialize kernel and verify SysTick tick increment and PendSV hook */
    if (rtos_kernel_init() != RTOS_OK) {
        printf("Error: rtos_kernel_init falló en test_mt8.\n");
        return 3;
    }

    rtos_tick_t tick_before = rtos_get_tick_count();
    rtos_systick_handler();
    if (rtos_get_tick_count() != tick_before + 1U) {
        printf("Error: rtos_systick_handler no incrementó los ticks.\n");
        return 4;
    }

    rtos_task_t *switched = rtos_pendsv_handler();
    if (switched == NULL) {
        printf("Error: rtos_pendsv_handler devolvió NULL.\n");
        return 5;
    }

    printf("MT8: Pruebas avanzadas del contrato multi-port (edge cases, anidamiento crítico) OK.\n");
    return 0;
}
