#include "rtos.h"
#include <stdint.h>
#include <stdbool.h>

/*
 * Ejemplo de aplicación multitarea estática para STM32 / ARM Cortex-M (compatible con host):
 * - Tarea Productora (Prioridad 3): Hace delay periódico y libera un semáforo.
 * - Tarea Consumidora (Prioridad 4): Espera el semáforo y realiza procesamiento/contador.
 */

#ifndef APP_STACK_WORDS
#define APP_STACK_WORDS ((uint32_t)128)
#endif

static rtos_task_t s_producer_task;
static rtos_task_t s_consumer_task;

static uint32_t s_producer_stack[APP_STACK_WORDS];
static uint32_t s_consumer_stack[APP_STACK_WORDS];

static rtos_sem_t s_app_sem;

/* Contadores estáticos para supervisión de la aplicación */
static uint32_t s_produced_events = 0U;
static uint32_t s_consumed_events = 0U;

static void producer_entry(void *arg)
{
    (void)arg;
    while (true) {
        /* Simular producción de evento */
        s_produced_events++;
        (void)rtos_sem_give(&s_app_sem);

        /* Retardo de 10 ticks */
        (void)rtos_task_delay(&s_producer_task, 10U);
    }
}

static void consumer_entry(void *arg)
{
    (void)arg;
    while (true) {
        /* Esperar evento del semáforo con bloqueo */
        if (rtos_sem_take(&s_app_sem, rtos_get_current_task()) == RTOS_OK) {
            s_consumed_events++;
        }
    }
}

int app_init_and_run_demo(void)
{
    /* 1. Inicializar kernel */
    if (rtos_kernel_init() != RTOS_OK) {
        return -1;
    }

    /* 2. Inicializar semáforo de sincronización (cuenta inicial 0, máximo 5) */
    if (rtos_sem_init(&s_app_sem, 0U, 5U) != RTOS_OK) {
        return -2;
    }

    /* 3. Inicializar y registrar tarea productora (prio 3) */
    s_producer_task.state = RTOS_TASK_STATE_UNUSED;
    if (rtos_task_init(&s_producer_task, producer_entry, NULL, 3U, s_producer_stack, APP_STACK_WORDS) != RTOS_OK) {
        return -3;
    }
    if (rtos_task_register(&s_producer_task) != RTOS_OK) {
        return -4;
    }

    /* 4. Inicializar y registrar tarea consumidora (prio 4) */
    s_consumer_task.state = RTOS_TASK_STATE_UNUSED;
    if (rtos_task_init(&s_consumer_task, consumer_entry, NULL, 4U, s_consumer_stack, APP_STACK_WORDS) != RTOS_OK) {
        return -5;
    }
    if (rtos_task_register(&s_consumer_task) != RTOS_OK) {
        return -6;
    }

    return 0;
}

uint32_t app_get_produced_count(void)
{
    return s_produced_events;
}

uint32_t app_get_consumed_count(void)
{
    return s_consumed_events;
}
