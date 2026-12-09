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

    /* 1. Probar robustez con parámetros nulos o inválidos en rtos_port_stack_init() */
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

    /* 2. Probar contrato genérico rtos_port_stack_init() del port activo */
    uint32_t *sp = rtos_port_stack_init(test_stack, RTOS_MIN_STACK_WORDS, sample_task_entry, (void *)0xCAFEBABEU);
    if (sp == NULL) {
        printf("Error: rtos_port_stack_init devolvió NULL.\n");
        return 1;
    }

    /* 3. Verificar alineación estricta a 8 bytes del sp resultante */
    if (((uintptr_t)sp & 0x7U) != 0U) {
        printf("Error: El SP inicial del port no está alineado a 8 bytes (%p).\n", (void *)sp);
        return 2;
    }

    /* 4. Probar anidamiento real de secciones críticas (ej. 2 entradas, 1 salida y salidas extra) */
    rtos_enter_critical();
    rtos_enter_critical();
    rtos_exit_critical();
    /* Debería seguir protegida (anidamiento = 1), y llamadas extra a exit no deben causar desbordamiento negativo */
    rtos_exit_critical();
    rtos_exit_critical(); /* Extra exit seguro */

    /* 5. Probar handlers agnósticos de interrupción (SysTick y PendSV) */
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
