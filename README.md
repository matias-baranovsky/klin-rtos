# Klin-RTOS

*([Español / Spanish](README.es.md))*

A modular, deterministic C99 RTOS kernel with static memory allocation (`malloc`/`free` prohibited), designed as a foundation for embedded systems (targeting ARM Cortex-M) with a multi-port architecture and host-side logic verification.

It is a C99 source-level kernel intended for integration into firmware projects or verification on a host environment, rather than a standalone binary or end-user application.

## Layered and Multi-Port Architecture

1. **Kernel (`src/kernel/` and `include/`)**:
   - Hardware-agnostic (no assembly or CPU-specific registers). All hardware-facing operations go through the interface defined in `include/rtos_port.h`.
   - Modules: TCB management and stack High-Water Mark analysis (`rtos_task.c`), priority-based preemptive scheduler with idle task and tick/delay management (`rtos_sched.c`), and static semaphores with bounded wait queues (`rtos_sync.c`).

2. **Multi-Port Layer (`src/port/`)**:
   - **`src/port/cortex_m/`**: Port layer targeting ARM Cortex-M with 8-byte aligned stack frame initialization and baseline tick/context-switch contract handlers.
   - **`src/port/host_sim/`**: Host simulation port used to validate the port contract and kernel logic without target hardware dependencies.
   - **Adding a new port (e.g., RISC-V, AVR)**: Create a directory under `src/port/<isa_family>/` implementing the functions declared in `include/rtos_port.h`.

3. **Examples and Tests (`examples/` and `tests/`)**:
   - Task/semaphore usage example (`examples/stm32_blinky_sem.c`).
   - Unit, port-contract, and edge-case test suite from `MT1` to `MT8` (`tests/test_mt1.c` through `tests/test_mt8.c`).

## Repository Layout

```text
.
├── include/          # Public headers and port contract (rtos.h, rtos_types.h, rtos_port.h)
├── src/
│   ├── kernel/       # Hardware-agnostic RTOS logic (rtos_task.c, rtos_sched.c, rtos_sync.c)
│   └── port/
│       ├── cortex_m/ # ARM Cortex-M port implementation / contract
│       └── host_sim/ # Host simulation port
├── examples/         # Example application code
├── tests/            # MT1 through MT8 test suite
└── Makefile          # Multi-port build with automatic header dependencies (-MMD -MP)
```

## Constraints and Standards

- **Strict C99**: Compiled and verified under `-std=c99 -Wall -Wextra -Werror -pedantic`.
- **Zero Dynamic Memory**: `malloc`, `calloc`, `realloc`, and `free` are strictly prohibited in the core kernel, port layer, and test suite. All objects (TCBs, stacks, semaphores, waiters) are statically allocated.
- **Fixed-Width Types**: Strict usage of `<stdint.h>`, `<stdbool.h>`, and `<stddef.h>`.
- **Layer Separation**: The kernel does not include hardware-specific headers or logging utilities (`printf`).

## Current Status and Next Steps

- **Verified on Host (`MT1` - `MT8`)**:
  - Static task initialization, sentinel stack overflow checks, and 8-byte stack pointer alignment.
  - Priority-based scheduler, reserved priority `0` idle task, robust modular tick counting (`RTOS_MAX_DELAY_TICKS`), and task states (`RUNNING`, `READY`, `DELAYED`, `BLOCKED`).
  - Static semaphores with priority-based wakeup among multiple waiting tasks and queue saturation checks.
  - Stack High-Water Mark inspection (`rtos_task_free_stack_words`).
  - Multi-port contract validation under both ARM Cortex-M and host simulation targets.
  - ARM Cortex-M port contract, 8-byte aligned stack frame layout, and baseline handlers verified on host (`MT6` and `MT8`), alongside `host_sim`, and automated via GitHub Actions CI on every push.
- **Future Steps for Real Silicon / Hardware Deployment**:
  - Implement physical context switching assembly routines (`PendSV_Handler`) for ARM Cortex-M.
  - Configure actual SysTick and NVIC interrupt vectors on target STM32 microcontrollers.
  - Connect target GPIO/LED peripherals to producer/consumer task implementations.
  - Validate on real silicon or an ARM Cortex-M emulator/debugger once physical context-switching assembly (`PendSV_Handler`) and hardware `SysTick`/NVIC interrupts are in place.

## Building and Running Tests

The test suite runs on host via `gcc` using the `Makefile`. You can select the active port using the `PORT` variable (`cortex_m` or `host_sim`).

- **Running with ARM Cortex-M port contract**:
  ```bash
  make clean && make PORT=cortex_m test
  ```
- **Running with Host Simulation port**:
  ```bash
  make clean && make PORT=host_sim test
  ```
