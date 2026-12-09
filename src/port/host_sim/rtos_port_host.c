#include "rtos_port.h"
#include "rtos.h"
#include <stdint.h>
#include <stddef.h>

/* Contador interno de anidamiento de secciones críticas para host sim genérico */
static volatile uint32_t s_host_critical_nesting = 0U;

uint32_t *rtos_port_stack_init(uint32_t *stack_base,
                               uint32_t stack_words,
                               rtos_task_func_t entry,
                               void *arg)
{
    if (stack_base == NULL || stack_words < RTOS_MIN_STACK_WORDS || entry == NULL) {
        return NULL;
    }

    /* Calcular tope de pila y asegurar alineación estricta de 8 bytes usando uintptr_t */
    uintptr_t top = (uintptr_t)(stack_base + stack_words);
    top &= ~(uintptr_t)0x7U;
    uint32_t *sp = (uint32_t *)top;

    /*
     * Marco de pila simulado para host genérico (agnóstico de ISA):
     * Simula el almacenamiento de registros y paso de argumentos de forma totalmente genérica.
     */
    sp--; *sp = (uint32_t)0x01000000U;             /* Estado de procesador simulado */
    sp--; *sp = (uint32_t)(uintptr_t)entry;        /* PC (punto de entrada de la tarea) */
    sp--; *sp = (uint32_t)0xFFFFFFFDU;             /* Dirección de retorno (LR) simulada */
    sp--; *sp = (uint32_t)0x12121212U;             /* Registro de trabajo general 3 */
    sp--; *sp = (uint32_t)0x03030303U;             /* Registro de trabajo general 2 */
    sp--; *sp = (uint32_t)0x02020202U;             /* Registro de trabajo general 1 */
    sp--; *sp = (uint32_t)0x01010101U;             /* Registro temporal */
    sp--; *sp = (uint32_t)(uintptr_t)arg;          /* R0 / Argumento de entrada de la tarea */

    /* Registros preservados por el callee simulados (equivalentes a callee-saved) */
    sp--; *sp = (uint32_t)0x11111111U; /* Callee-saved 8 */
    sp--; *sp = (uint32_t)0x10101010U; /* Callee-saved 7 */
    sp--; *sp = (uint32_t)0x09090909U; /* Callee-saved 6 */
    sp--; *sp = (uint32_t)0x08080808U; /* Callee-saved 5 */
    sp--; *sp = (uint32_t)0x07070707U; /* Callee-saved 4 */
    sp--; *sp = (uint32_t)0x06060606U; /* Callee-saved 3 */
    sp--; *sp = (uint32_t)0x05050505U; /* Callee-saved 2 */
    sp--; *sp = (uint32_t)0x04040404U; /* Callee-saved 1 */

    return sp;
}

void rtos_enter_critical(void)
{
    s_host_critical_nesting++;
}

void rtos_exit_critical(void)
{
    if (s_host_critical_nesting > 0U) {
        s_host_critical_nesting--;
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
