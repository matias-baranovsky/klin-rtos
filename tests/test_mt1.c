#include "rtos.h"
#include <stdio.h>

/* Tarea dummy para verificar asignación del puntero de entrada */
static void dummy_task_entry(void *arg)
{
    (void)arg;
}

/* Almacenamiento puramente estático (cero memoria dinámica) */
static rtos_task_t s_task_pool[RTOS_MAX_TASKS];
static uint32_t s_dummy_stack[RTOS_MIN_STACK_WORDS];

int main(void)
{
    /* 1. Inicializar todas las tareas en estado no utilizado */
    for (uint32_t i = 0; i < RTOS_MAX_TASKS; ++i) {
        s_task_pool[i].sp = NULL;
        s_task_pool[i].stack_base = NULL;
        s_task_pool[i].stack_words = 0U;
        s_task_pool[i].priority = 0U;
        s_task_pool[i].state = RTOS_TASK_STATE_UNUSED;
        s_task_pool[i].wake_tick = 0U;
        s_task_pool[i].entry = NULL;
        s_task_pool[i].arg = NULL;
    }

    /* 2. Configurar una tarea de prueba en el TCB estático */
    rtos_task_t *task = &s_task_pool[0];
    task->stack_base = s_dummy_stack;
    task->stack_words = RTOS_MIN_STACK_WORDS;
    /* Puntero de pila apuntando al tope de la pila (crecimiento hacia abajo típico) */
    task->sp = &s_dummy_stack[RTOS_MIN_STACK_WORDS - 1];
    task->priority = 1U;
    task->state = RTOS_TASK_STATE_READY;
    task->wake_tick = 100U;
    task->entry = dummy_task_entry;
    task->arg = NULL;

    /* 3. Verificaciones de integridad y consistencia */
    if (task->state != RTOS_TASK_STATE_READY) {
        return 1;
    }

    if (task->stack_words < RTOS_MIN_STACK_WORDS) {
        return 2;
    }

    if (task->sp == NULL || task->stack_base == NULL) {
        return 3;
    }

    if (task->entry != dummy_task_entry) {
        return 4;
    }

    printf("MT1: Verificaciones de tipos, estructuras TCB y asignacion estatica OK.\n");
    return 0;
}
