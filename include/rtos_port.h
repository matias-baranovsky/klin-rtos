#ifndef RTOS_PORT_H
#define RTOS_PORT_H

#include "rtos_types.h"

/*
 * Inicialización del stack frame para ARM Cortex-M.
 * Prepara un marco de pila inicial alineado a 8 bytes con:
 * - xPSR (con bit Thumb 0x01000000U)
 * - PC (función de entrada)
 * - LR (dirección de retorno / terminación de tarea)
 * - R12, R3, R2, R1
 * - R0 (argumento de entrada)
 * - R4-R11 (registros preservados por el callee)
 */
uint32_t *rtos_port_stack_init(uint32_t *stack_base,
                               uint32_t stack_words,
                               rtos_task_func_t entry,
                               void *arg);

/* Control de secciones críticas / interrupciones */
void rtos_enter_critical(void);
void rtos_exit_critical(void);

/* Manejadores estructurados en C para interrupciones del kernel */
void rtos_systick_handler(void);
rtos_task_t *rtos_pendsv_handler(void);

#endif /* RTOS_PORT_H */
