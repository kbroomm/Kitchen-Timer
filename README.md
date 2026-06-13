# Bare-Metal Countdown Timer

Firmware for an STM32F4 microcontroller that drives a rotary encoder, ST7789 TFT display, and PWM buzzer to run a kitchen-style countdown timer. All the drivers, UI, and state machine are written in C without a HAL.

## What it does

On boot the display shows `00:00` with a pause indicator. Turn the rotary encoder to set the countdown in five-second or one-minute steps. A short button press toggles which unit you are adjusting (the active digits flash green). Long-press to start the countdown. While running, a short press pauses; another short press resumes. Long-press while running cancels and returns to the set-time screen. When the countdown reaches zero the buzzer sounds a repeating alert until the sequence finishes, then a single acknowledgment tone resets the timer.

A progress bar under the time display tracks remaining time during countdown and set value while idle.

## What I built

- **Register-level peripheral drivers** for GPIO, SPI, SysTick, EXTI, and TIM2 PWM, mapped directly from the STM32 reference manual
- **Rotary encoder driver** with EXTI edge detection, quadrature decoding in the ISR, and debounced switch events (press, release, long press)
- **ST7789 display driver** over SPI with 5x7 font rendering, partial progress-bar updates, and timer-specific UI helpers
- **Buzzer module** using TIM2 channel 2 PWM with non-blocking multi-beep sequencing driven from the main loop
- **Timer** with countdown timing, encoder-based adjustment, and four state handlers (off, on, paused, finished)
- **Bare-metal startup**: custom linker script, vector table with EXTI and SysTick handlers, `.data`/`.bss` initialization

## Hardware

| Component | Details |
|-----------|---------|
| MCU | STM32F4 (Cortex-M4, 16 MHz assumed for SysTick) |
| Display | Adafruit 1.14" ST7789 (240x135) over SPI |
| Encoder | CLK on PB6, DT on PB7, switch on PB8 (internal pull-ups) |
| Buzzer | PWM on PA1 (TIM2 channel 2) |
| SPI | Shared SPI bus; CS and pin assignments in `inc/st7789_cfg.h` and `inc/spi.h` |

## Building

Requires an ARM GCC toolchain (`arm-none-eabi-gcc`) and `make`.

```bash
make build
```

This produces `firmware.bin` and `firmware.elf`. Flash the binary with:

```bash
make flash
```

That target uses `st-flash` to write to `0x08000000`. 

## Usage

| Action | When | Effect |
|--------|------|--------|
| Rotate encoder | Timer off | Adjust countdown time |
| Short press (release) | Timer off | Toggle seconds vs minutes adjustment |
| Long press | Timer off | Start countdown |
| Short press (release) | Timer running | Pause |
| Short press (release) | Timer paused | Resume |
| Long press | Timer running | Cancel and return to set-time screen |
| Wait | Timer finished | Alert beeps, then acknowledgment tone; returns to off state |

Time is shown as `MM:SS`, clamped to 60:00. Encoder steps are five seconds or one full minute per increment, depending on the active mode.

## Project layout

```
inc/          Header files and register definitions
src/          Firmware source (drivers, timer logic, main)
link.ld       Linker script
Makefile      Build configuration
```
