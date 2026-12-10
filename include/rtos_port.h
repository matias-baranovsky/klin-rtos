#ifndef RTOS_PORT_H
#define RTOS_PORT_H

#include "rtos_types.h"

/*
 * Builds an initial 8-byte aligned Cortex-M stack frame for a new task so
 * the first context restore enters `entry(arg)` cleanly and lands on `LR`
 * if the task function returns.
 *
 * Frame layout (top to bottom on switch):
 * - Callee-saved registers: R4-R11 (manually saved/restored in port)
 * - Hardware exception frame: R0 (arg), R1, R2, R3, R12, LR, PC (entry),
 *   xPSR (Thumb bit 0x01000000U set to avoid HardFault on Cortex-M)
 */
uint32_t *rtos_port_stack_init(uint32_t *stack_base,
                               uint32_t stack_words,
                               rtos_task_func_t entry,
                               void *arg);

/* Nestable critical section guards around shared kernel state */
void rtos_enter_critical(void);
void rtos_exit_critical(void);

/* C-level kernel hooks invoked from Cortex-M SysTick and PendSV handlers */
void rtos_systick_handler(void);
rtos_task_t *rtos_pendsv_handler(void);

#endif /* RTOS_PORT_H */
