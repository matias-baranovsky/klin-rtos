#ifndef RTOS_TYPES_H
#define RTOS_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* Límites estáticos configurables (literales puros sin casts para directivas #if) */
#ifndef RTOS_MAX_TASKS
#define RTOS_MAX_TASKS          8
#endif

#ifndef RTOS_MIN_STACK_WORDS
#define RTOS_MIN_STACK_WORDS    64
#endif

#ifndef RTOS_SEM_MAX_WAITERS
#define RTOS_SEM_MAX_WAITERS    8
#endif

/* Rango seguro para retardos de ticks evitando ambigüedad ante wrap-around */
#ifndef RTOS_MAX_DELAY_TICKS
#define RTOS_MAX_DELAY_TICKS    ((uint32_t)0x7FFFFFFFU)
#endif

/* Códigos de estado / error del RTOS */
typedef enum {
    RTOS_OK = 0,
    RTOS_ERR_NULL_PTR,
    RTOS_ERR_INVALID_STACK,
    RTOS_ERR_ALREADY_INIT,
    RTOS_ERR_INVALID_PRIO,
    RTOS_ERR_FULL,
    RTOS_ERR_EMPTY,
    RTOS_ERR_WOULD_BLOCK,
    RTOS_ERR_INVALID_PARAM,
    RTOS_ERR_INVALID_STATE
} rtos_status_t;

/* Tipos base para prioridades y ticks */
typedef uint32_t rtos_prio_t;
typedef uint32_t rtos_tick_t;

/* Firma de la función de entrada de una tarea */
typedef void (*rtos_task_func_t)(void *arg);

/* Enumeración de estados de tarea */
typedef enum {
    RTOS_TASK_STATE_UNUSED = 0,
    RTOS_TASK_STATE_READY,
    RTOS_TASK_STATE_RUNNING,
    RTOS_TASK_STATE_BLOCKED,
    RTOS_TASK_STATE_DELAYED,
    RTOS_TASK_STATE_SUSPENDED
} rtos_task_state_t;

/*
 * Bloque de Control de Tarea (Task Control Block - TCB)
 * Estructura mínima estática y determinista para representar el contexto de una tarea.
 */
typedef struct rtos_task {
    uint32_t           *sp;           /* Puntero de pila actual (Stack Pointer) */
    uint32_t           *stack_base;   /* Base de memoria asignada a la pila */
    uint32_t            stack_words;  /* Tamaño de la pila en palabras de 32 bits */
    rtos_prio_t         priority;     /* Prioridad estática de la tarea */
    rtos_task_state_t   state;        /* Estado actual de la tarea */
    rtos_tick_t         wake_tick;    /* Ticks objetivo para retardo o despertar */
    rtos_task_func_t    entry;        /* Función de entrada de la tarea */
    void               *arg;          /* Parámetro de entrada a la tarea */
} rtos_task_t;

/*
 * Estructura de Semáforo Estático
 * Cero memoria dinámica, cola acotada de tareas esperando.
 */
typedef struct rtos_sem {
    uint32_t       count;                          /* Contador actual del semáforo */
    uint32_t       max_count;                      /* Contador máximo */
    rtos_task_t   *waiters[RTOS_SEM_MAX_WAITERS];  /* Cola estática de tareas en espera */
    uint32_t       waiter_head;                    /* Índice de inicio de la cola */
    uint32_t       waiter_tail;                    /* Índice de fin de la cola */
    uint32_t       waiter_count;                   /* Número actual de tareas en espera */
} rtos_sem_t;

#endif /* RTOS_TYPES_H */


