# CO3009 Project

Traffic-light controller for two roads on the **XNUCLEO-F103RB**
(STM32F103RB).

## Project status

The CubeIDE project and peripheral configuration are in place. The scheduler,
drivers, and application state machines have been implemented. The
STM32CubeIDE Debug incremental build after these changes succeeded with 0
errors and 0 warnings; no physical-board or Proteus verification is claimed.

1. Repository and project conventions (complete)
2. NUCLEO-F103RB project and peripheral configuration (complete)
3. Hardware bring-up and pin verification (not performed)
4. O(1) scheduler (implemented)
5. Supporting modules (implemented)
6. State-machine design (implemented)
7. State-machine implementation and integration (implemented)
8. Firmware build (complete); system verification, report, and submission (pending)

## Requirements

- Automatic, manual, and timing-adjustment traffic-light modes.
- Temperature and humidity monitoring using DHT20 and an I2C LCD.
- An O(1) scheduler with periodic and one-shot tasks.
- Target board: NUCLEO-F103RB; use `STM32CubeIDE/CO3009_PROJECT.ioc`.

## Repository

- GitHub: https://github.com/shadowlord0971-ship-it/CO3009_PROJECT
- Working group: one student.
- Student name and ID: to be completed by the student.

## Development conventions

- Keep hardware access in supporting modules; state machines should use module
  APIs rather than calling HAL GPIO or I2C functions directly.
- Use lower-case file names with underscores, for example `fsm_automatic.c`.
- Use module-prefixed function names, for example `button_read()`.
- Commit each coherent change with a descriptive message. Do not commit generated
  build outputs.

## Board setup

The STM32CubeIDE configuration and D3-D10 pin map are documented in
[`docs/phase2-board-setup.md`](docs/phase2-board-setup.md).
The application control mapping, timing defaults, and module design are in
[`docs/firmware-design.md`](docs/firmware-design.md).

## Build

1. Open `STM32CubeIDE/CO3009_PROJECT.ioc` in STM32CubeIDE.
2. Confirm the selected MCU is STM32F103RBTx and SYS Debug is Serial Wire.
3. If CubeMX asks, keep the current project settings and generate code.
4. Refresh the project, then select **Project → Clean** and **Project → Build**.

The latest application changes built and linked successfully in STM32CubeIDE.
The build generated the ELF and BIN files. Hardware and Proteus tests are
outside the current code-completion pass.
