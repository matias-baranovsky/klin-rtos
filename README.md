# Klin-RTOS

Núcleo RTOS en C99 estricto, modular, determinista y de cero memoria dinámica (`malloc`/`free` prohibidos), diseñado para microcontroladores ARM Cortex-M (STM32) con verificación completa en host.

## Arquitectura en Capas y Multi-Port

1. **Núcleo (`src/kernel/` y `include/`)**:
   - Independiente de la arquitectura de hardware (sin ensamblador ni registros de CPU). Toda interacción pasa por la interfaz genérica `include/rtos_port.h`.
   - Módulos: TCB y análisis de High-Water Mark (`rtos_task.c`), Scheduler preemptivo por prioridades y ticks (`rtos_sched.c`), y Semáforos estáticos con colas acotadas (`rtos_sync.c`).
2. **Capa Multi-Port (`src/port/`)**:
   - **`src/port/cortex_m/`**: Port oficial para ARM Cortex-M con inicialización de stack frame alineada a 8 bytes y manejo de SysTick/PendSV.
   - **`src/port/host_sim/`**: Port de referencia para simulación genérica en host (x86/x64).
   - **Cómo agregar un nuevo port (ej. RISC-V, AVR)**: Basta con crear una nueva carpeta en `src/port/<nombre_port>/` implementando las funciones de `include/rtos_port.h`.
3. **Ejemplos y Pruebas (`examples/` y `tests/`)**:
   - Aplicación de ejemplo productora/consumidora (`examples/stm32_blinky_sem.c`).
   - Suite completa de pruebas unitarias y de borde de MT1 a MT8 (`tests/test_mt1.c` a `tests/test_mt8.c`).

## Restricciones Obligatorias
- **C99 Estricto**: Compilación con `-std=c99 -Wall -Wextra -Werror -pedantic`.
- **Cero Memoria Dinámica**: Estructuras y buffers 100% estáticos.
- **Tipos de Ancho Fijo**: Uso de `<stdint.h>`, `<stdbool.h>` y `<stddef.h>`.

## Cómo Compilar y Ejecutar Pruebas por Port

Para compilar y ejecutar toda la suite de pruebas unitarias seleccionando el port:

- Con el port **ARM Cortex-M**:
  ```bash
  make clean && make PORT=cortex_m test
  ```
- Con el port **Host Simulation**:
  ```bash
  make clean && make PORT=host_sim test
  ```
