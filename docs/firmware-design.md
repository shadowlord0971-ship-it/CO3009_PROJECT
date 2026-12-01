# Firmware design

## Runtime and scheduler

TIM2 interrupts every 10 ms and calls `SCH_Update()`. The scheduler stores
tasks in a fixed-capacity, delta-delay array; insertion and deletion are
performed outside the interrupt, while each update only checks the first task.
`SCH_Dispatch_Tasks()` runs ready tasks in the main loop. A period of zero
creates a one-shot task.

The application schedules button sampling, software-timer updates, state
machines, DHT20 servicing, LCD refresh, and the heartbeat without using
`HAL_Delay()` in the runtime loop. The LCD driver uses short delays only during
its one-time startup sequence.

## Button controls

The four external buttons are active-low and use GPIO pull-ups. Each state must
be sampled consistently for five 10 ms scans before it is accepted.

| Button | Automatic mode | Manual mode | Tuning mode |
|---|---|---|---|
| BTN_1 (D7 / PA8) | Enter manual | Enter tuning | Save and return to automatic |
| BTN_2 (D8 / PA9) | — | Toggle requested road | Select green, yellow, or all-red time |
| BTN_3 (D9 / PC7) | — | Request road 1 green | Decrease selected time |
| BTN_4 (D10 / PB6) | — | Request road 2 green | Increase selected time |

The on-board USER button is not used by the application.

## Traffic-light behavior and safety

Automatic mode repeats these phases:

1. Road 1 green, road 2 red.
2. Road 1 yellow, road 2 red.
3. Both roads red for the clearance interval.
4. Road 1 red, road 2 green.
5. Road 1 red, road 2 yellow.
6. Both roads red for the clearance interval.

Defaults are green 10 s, yellow 3 s, and all-red clearance 1 s. The tuning
screen edits a draft; it is applied only when BTN_1 returns the system to
automatic mode. Valid values are green 1–60 s, yellow 1–15 s, all-red 1–5 s,
with a combined cycle limit of 70 s. An out-of-range edit is rejected and
shown briefly on the LCD.

Manual mode starts with road 1 green. A request for the other road always
passes through the active road's yellow phase and then an all-red interval
before the requested road turns green. The traffic-light driver also rejects
any request that would set both roads green.

The two output bits are currently encoded as `00=red`, `01=green`,
`10=yellow`, and `11=off` in `traffic_light.c`. Confirm the actual module's
truth table before connecting it; changing that mapping does not require
changing the state machines.

## DHT20 and I2C LCD

The DHT20 driver uses its fixed 7-bit address `0x38`, performs calibration and
measurement as non-blocking steps, checks the response CRC, and updates the
reading every 2 seconds. Temperature and relative humidity are converted to
tenths for display.

The LCD driver probes common PCF8574/PCF8574A addresses, excluding `0x38`
because that is the DHT20 address. It expects a 16x2 HD44780-compatible display
with the common PCF8574 pin mapping. The display shows the current mode and
timings on row 1 and the latest environmental reading on row 2. LD3 is on only
when the LCD is responding and a valid DHT20 reading is available; LD2 is the
heartbeat.

## Source layout

- `scheduler.c`, `software_timer.c`: cooperative scheduler and application
  timers.
- `button.c`, `traffic_light.c`, `dht20.c`, `lcd.c`, `status_led.c`: peripheral
  modules.
- `fsm_automatic.c`, `fsm_manual.c`, `fsm_tuning.c`: mode-specific state
  machines. These files contain no HAL calls.
- `app.c`: mode transitions and scheduled application services.

## Build status

The Phase 2 generated project built successfully before application modules
were added. After integration, the STM32CubeIDE Debug incremental build
compiled and linked the application and generated ELF/BIN files with 0 errors
and 0 warnings. ARM GCC syntax-only checks also pass for the application
sources with `-Wall -Wextra -Werror`. No physical-board or Proteus test is
claimed.
