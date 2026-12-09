#include "rtos_port.h"
#include "rtos.h"
#include <stdint.h>
#include <stddef.h>

/* Contador interno de anidamiento de secciones críticas */
static volatile uint32_t s_critical_nesting = 0U;

uint32_t *rtos_port_stack_init(uint32_t *stack_base,
                               uint32_t stack_words,
                               rtos_task_func_t entry,
                               void *arg)
{
    if (stack_base == NULL || stack_words < RTOS_MIN_STACK_WORDS || entry == NULL) {
        return NULL;
    }

    /* Calcular tope de pila y asegurar alineación estricta de 8 bytes */
    uintptr_t top = (uintptr_t)(stack_base + stack_words);
    top &= ~(uintptr_t)0x7U;
    uint32_t *sp = (uint32_t *)top;

    /*
     * Marco de excepción (Hardware Stack Frame - Cortex-M):
     * Se apilan automáticamente por el procesador al entrar a excepción o simulación:
     * xPSR, PC, LR, R12, R3, R2, R1, R0
     */
    sp--; *sp = (uint32_t)0x01000000U;         /* xPSR (Thumb state bit 24 = 1) */
    sp--; *sp = (uint32_t)(uintptr_t)entry;    /* PC (punto de entrada de la tarea) */
    sp--; *sp = (uint32_t)0xFFFFFFFDU;         /* LR (EXC_RETURN estándar para Return to Thread mode, SP_process) */
    sp--; *sp = (uint32_t)0x12121212U;         /* R12 */
    sp--; *sp = (uint32_t)0x03030303U;         /* R3 */
    sp--; *sp = (uint32_t)0x02020202U;         /* R2 */
    sp--; *sp = (uint32_t)0x01010101U;         /* R1 */
    sp--; *sp = (uint32_t)(uintptr_t)arg;      /* R0 (argumento de la tarea) */

    /*
     * Registros guardados por software (Callee-saved registers: R4-R11):
     */
    sp--; *sp = (uint32_t)0x11111111U; /* R11 */
    sp--; *sp = (uint32_t)0x10101010U; /* R10 */
    sp--; *sp = (uint32_t)0x09090909U; /* R9 */
    sp--; *sp = (uint32_t)0x08080808U; /* R8 */
    sp--; *sp = (uint32_t)0x07070707U; /* R7 */
    sp--; *sp = (uint32_t)0x06060606U; /* R6 */
    sp--; *sp = (uint32_t)0x05050505U; /* R5 */
    sp--; *sp = (uint32_t)0x04040404U; /* R4 */

    return sp;
}

void rtos_enter_critical(void)
{
#ifdef __ARM_ARCH
    __asm volatile ("cpsid i" : : : "memory");
#endif
    s_critical_nesting++;
}

void rtos_exit_critical(void)
{
    if (s_critical_nesting > 0U) {
        s_critical_nesting--;
    }

    if (s_critical_nesting == 0U) {
#ifdef __ARM_ARCH
        __asm volatile ("cpsie i" : : : "memory");
#endif
    }
}

void rtos_systick_handler(void)
{
    rtos_tick();
}

rtos_task_t *rtos_pendsv_handler(void)
{
    return rtos_context_switch();
}
