# Phase 2 - Board and STM32CubeIDE setup

## Target

- Board: NUCLEO-F103RB
- MCU: STM32F103RBTx, LQFP64
- Debug: Serial Wire (SWD)
- Clock source: HSI / 2 x PLL x 16; SYSCLK = 64 MHz
- Scheduler timer: TIM2, 10 ms update interrupt

The CubeMX file is `STM32CubeIDE/CO3009_PROJECT.ioc`. It defines GPIO, I2C1,
TIM2, and NVIC settings. The four external button inputs are configured with
internal pull-ups and the firmware treats a low level as pressed. Confirm this
assumption against the button modules before connecting them.

STM32CubeIDE has generated the peripheral initialization code, and the Debug
configuration builds successfully with no errors or warnings. This verifies
code generation and compilation, not the physical board or attached modules.

## Arduino connector pin map

| Connector | STM32 pin | Label | Configuration |
|---|---|---|---|
| D3 | PB3 | TL1_A | GPIO output, push-pull |
| D4 | PB5 | TL1_B | GPIO output, push-pull |
| D5 | PB4 | TL2_A | GPIO output, push-pull |
| D6 | PB10 | TL2_B | GPIO output, push-pull |
| D7 | PA8 | BTN_1 | GPIO input, no pull |
| D8 | PA9 | BTN_2 | GPIO input, no pull |
| D9 | PC7 | BTN_3 | GPIO input, no pull |
| D10 | PB6 | BTN_4 | GPIO input, no pull |
| On-board LED LD2 | PA5 | LD2 | GPIO output, push-pull |
| On-board LED LD3 | PC9 | LD3 | GPIO output, push-pull |
| On-board USER button | PC13 | BTN_USER | EXTI rising edge, no pull |
| I2C1 SCL | PB8 | I2C1_SCL | Alternate-function open-drain |
| I2C1 SDA | PB9 | I2C1_SDA | Alternate-function open-drain |

PB8/PB9 are the remapped I2C1 pins; this keeps PB6 available for D10. Confirm
the Grove I2C connector's SCL/SDA wiring against the board schematic. Determine
the active logic of each external button and the on-board USER button during
hardware bring-up rather than assuming they are all active-low.

PB3 and PB4 are associated with JTAG functions. Selecting Serial Wire debug
uses PA13/PA14 for SWD and releases PB3/PB4 for the two traffic-light outputs.

## TIM2 tick calculation

SYSCLK is 64 MHz and APB1 is divided by two, so PCLK1 is 32 MHz. STM32F1 timer
clocks double when the APB prescaler is greater than one; therefore TIM2 runs at
64 MHz. The configured prescaler and auto-reload values give:

```text
T = (PSC + 1) x (ARR + 1) / f_TIM
  = (6399 + 1) x (99 + 1) / 64,000,000
  = 0.010 s = 10 ms
```

The TIM2 global interrupt is enabled in NVIC. Its callback calls
`SCH_Update()`, which advances the scheduler's delta-delay queue.

The generated project initializes TIM2 but does not start it. The scheduler
phase will start the timer in interrupt mode and connect the callback.

## Generated files and remaining checks

- `Core/Src/main.c` initializes GPIO, I2C1, TIM2, and USART2.
- `Core/Src/stm32f1xx_hal_msp.c` configures I2C1 on PB8/PB9 and applies the
  I2C1 remap.
- The Phase 2 generated Debug build included `stm32f1xx_hal_i2c.c` and
  completed with zero errors and warnings. After the application modules were
  added, an STM32CubeIDE Debug incremental build compiled and linked the
  project, generated ELF/BIN files, and completed with zero errors and zero
  warnings. ARM GCC syntax-only checks also pass for the application sources
  with `-Wall -Wextra -Werror`. A clean build and hardware tests are not
  claimed.
- PC0 is also configured as a GPIO output in the IOC, but is not part of the
  pin map above. Confirm whether that extra output is intentional before
  connecting hardware.

## Verification checklist

- [x] Configure the `.ioc` for NUCLEO-F103RB and Serial Wire.
- [ ] Confirm D3-D10 and the I2C1 remap match the board/module schematics.
- [x] Generate code and build successfully in STM32CubeIDE.
- [ ] Test the GPIO and button electrical levels on the physical board.
- [ ] Verify the actual I2C devices and record their addresses.
- [ ] Verify TIM2 interrupts at 10 ms on target hardware.
