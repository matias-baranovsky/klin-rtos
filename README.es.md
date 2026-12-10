# Klin-RTOS

*([English version available in README.md])*

Núcleo RTOS en C99 estricto, modular, determinista y de cero memoria dinámica (`malloc`/`free` prohibidos), diseñado como cimiento para sistemas empotrados (con orientación a ARM Cortex-M), arquitectura multi-port y verificación de lógica en host.

Es un núcleo a nivel de código fuente en C99 destinado a integrarse en proyectos de *firmware* o verificarse en un entorno de host, no un binario ejecutable final o aplicación de usuario.

## Arquitectura en Capas y Multi-Port

1. **Núcleo (`src/kernel/` y `include/`)**:
   - Independiente de la arquitectura de hardware (sin ensamblador ni registros de CPU). Toda interacción con el hardware pasa por la interfaz declarada en `include/rtos_port.h`.
   - Módulos: Gestión de TCB y análisis de High-Water Mark de pila (`rtos_task.c`), scheduler preemptivo por prioridades con tarea idle y gestión de ticks/retardos (`rtos_sched.c`), y semáforos estáticos con colas de espera acotadas (`rtos_sync.c`).

2. **Capa Multi-Port (`src/port/`)**:
   - **`src/port/cortex_m/`**: Capa de port orientada a ARM Cortex-M con inicialización de marcos de pila alineados a 8 bytes y manejadores base para el contrato de ticks y cambio de contexto.
   - **`src/port/host_sim/`**: Port de simulación en host utilizado para validar el contrato del port y la lógica del núcleo sin dependencias de hardware de destino.
   - **Cómo agregar un nuevo port (ej. RISC-V, AVR)**: Crear un directorio en `src/port/<familia_isa>/` implementando las funciones declaradas en `include/rtos_port.h`.

3. **Ejemplos y Pruebas (`examples/` y `tests/`)**:
   - Ejemplo de uso de tareas y semáforos (`examples/stm32_blinky_sem.c`).
   - Batería de pruebas unitarias, de contrato de port y de casos de borde desde `MT1` hasta `MT8` (`tests/test_mt1.c` a `tests/test_mt8.c`).

## Estructura del Repositorio

```text
.
├── include/          # Cabeceras públicas y contrato de port (rtos.h, rtos_types.h, rtos_port.h)
├── src/
│   ├── kernel/       # Lógica de RTOS agnóstica de hardware (rtos_task.c, rtos_sched.c, rtos_sync.c)
│   └── port/
│       ├── cortex_m/ # Implementación / contrato de port para ARM Cortex-M
│       └── host_sim/ # Port de simulación en host
├── examples/         # Código de ejemplo de aplicación
├── tests/            # Suite de pruebas de MT1 a MT8
└── Makefile          # Compilación multi-port con dependencias automáticas de cabeceras (-MMD -MP)
```

## Restricciones y Estándares

- **C99 Estricto**: Compilado y verificado bajo `-std=c99 -Wall -Wextra -Werror -pedantic`.
- **Cero Memoria Dinámica**: `malloc`, `calloc`, `realloc` y `free` están estrictamente prohibidos en el núcleo, la capa de port y las pruebas. Todos los objetos (TCBs, pilas, semáforos, elementos en espera) se asignan de forma estática.
- **Tipos de Ancho Fijo**: Uso estricto de `<stdint.h>`, `<stdbool.h>` y `<stddef.h>`.
- **Separación de Capas**: El núcleo no incluye cabeceras específicas de hardware ni utilidades de registro (`printf`).

## Estado Actual y Próximos Pasos

- **Verificado en Host (`MT1` - `MT8`)**:
  - Inicialización estática de tareas, verificación de centinelas contra desbordamiento de pila y alineación a 8 bytes del puntero de pila.
  - Scheduler basado en prioridades, tarea `idle` reservada con prioridad `0`, conteo robusto de ticks modulares (`RTOS_MAX_DELAY_TICKS`) y estados de tarea (`RUNNING`, `READY`, `DELAYED`, `BLOCKED`).
  - Semáforos estáticos con despertar basado en prioridades entre múltiples tareas en espera y control de saturación de cola.
  - Inspección de High-Water Mark de pila (`rtos_task_free_stack_words`).
  - Validación del contrato multi-port tanto para los objetivos de ARM Cortex-M como de simulación en host.
  - Contrato del port ARM Cortex-M, disposición del marco de pila alineado a 8 bytes y manejadores base verificados en host (`MT6` y `MT8`), junto con `host_sim`, y automatizados en cada push mediante GitHub Actions CI.
- **Próximos Pasos para Despliegue en Silicio Real / Hardware**:
  - Implementar las rutinas de ensamblador para cambio de contexto físico (`PendSV_Handler`) en ARM Cortex-M.
  - Configurar los vectores reales de interrupción SysTick y NVIC en microcontroladores STM32 de destino.
  - Conectar periféricos GPIO/LED de destino con las implementaciones de tareas productoras y consumidoras.
  - Validar en silicio real o en un emulador/debugger ARM Cortex-M una vez implementadas las rutinas físicas de cambio de contexto en ensamblador (`PendSV_Handler`) y las interrupciones de hardware `SysTick`/NVIC.

## Compilación y Ejecución de Pruebas

La suite de pruebas corre en host mediante `gcc` utilizando el `Makefile`. Puede seleccionar el port activo empleando la variable `PORT` (`cortex_m` o `host_sim`).

- **Ejecución con el contrato de port ARM Cortex-M**:
  ```bash
  make clean && make PORT=cortex_m test
  ```
- **Ejecución con el port de simulación en Host**:
  ```bash
  make clean && make PORT=host_sim test
  ```
