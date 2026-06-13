#include "controller_regs.h"
#include "gpio.h"
#include "systick.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define AF_TIM2_CH2 1

#define PRESCALER 0x000FU
#define AUTORR 0x00F9U

uint16_t s_pin_buzzer;

#define BEEP_TONE_DUTY 40U

typedef enum {
	BEEP_IDLE = 0,
	BEEP_ON,
	BEEP_OFF,
} beep_phase_t;

static beep_phase_t s_beep_phase;
static uint32_t s_phase_deadline_ms;
static uint8_t s_beeps_done;
static uint8_t s_beeps_total;
static uint32_t s_on_ms;
static uint32_t s_off_ms;


/**
 * Helper function that enables the TIM2 peripheral clock on APB1
 * 
 */
static inline void tim2_enable(void){

	RCC->APB1ENR |= 1U;
}

/**
 * Configures the buzzer pin for TIM2 channel 2 PWM and programs timer
 * prescaler, auto-reload, and output compare for tone generation
 * 
 * @param pin_buzzer    pin identifier for the buzzer PWM output
 * 
 */
void buzzer_init(uint16_t pin_buzzer){

	s_pin_buzzer = pin_buzzer;
	gpio_set_mode(pin_buzzer, GPIO_MODE_AF);
	gpio_set_af(pin_buzzer, (uint8_t)AF_TIM2_CH2);

	tim2_enable();

	// Order: stop (CEN), gate OC (CC2E), CCMR, ARPE then PSC/ARR/CCR, CC2E, UG, UIF, CEN.

	TIM2->CR1 &= ~1U;
	TIM2->CCER &= ~0x0010U;

	TIM2->CCMR1 &= ~0x7800U;
	TIM2->CCMR1 |= 0x6800U;

	TIM2->CR1 |= 0x0080U; // ARPE before ARR so period write goes to preload

	TIM2->PSC = PRESCALER;
	TIM2->ARR = AUTORR;
	TIM2->CCR2 = 0U;

	TIM2->CCER |= 0x0010U;

	TIM2->EGR |= 1U;
	TIM2->SR &= ~1U;

	TIM2->CR1 |= 1U;
}

/**
 * Sets the PWM duty cycle on TIM2 channel 2 as a percentage of the auto-reload value
 * 
 * @param dc_percent    duty cycle from 0 (off) to 100 (full on)
 * 
 */
void buzzer_set_duty_cycle(uint8_t dc_percent){

	TIM2->CCR2 = (uint32_t)((AUTORR * dc_percent) / 100U);

}

/**
 * Turns the buzzer on or off using string commands "on" and "off"
 * 
 * @param buzzer_state    pointer to a null-terminated "on" or "off" string
 * 
 */
void buzzer_set_on_off(char *buzzer_state){

	if(strcmp(buzzer_state, "on") == 0){
		buzzer_set_duty_cycle(1);

	}else if(strcmp(buzzer_state, "off") == 0){
		buzzer_set_duty_cycle(0);

	}

}

/**
 * Returns true while a non-blocking beep sequence is in progress
 * 
 */
bool buzzer_busy(void) { return s_beep_phase != BEEP_IDLE; }

/**
 * Stops any active beep sequence and silences the buzzer output
 * 
 */
void buzzer_cancel(void) {
	s_beep_phase = BEEP_IDLE;
	buzzer_set_duty_cycle(0U);
}

/**
 * Starts a non-blocking sequence of count on/off tone pulses.
 * Call buzzer_process from the main loop to advance the sequence
 * 
 * @param count    number of beeps to play
 * 
 * @param on_ms    duration of each tone pulse in milliseconds
 * 
 * @param off_ms   gap between pulses in milliseconds; zero repeats back-to-back
 * 
 */
void buzzer_beep(uint8_t count, uint32_t on_ms, uint32_t off_ms) {
	if (count == 0U || on_ms == 0U) return;
	if (s_beep_phase != BEEP_IDLE) return;

	s_beeps_total = count;
	s_beeps_done = 0U;
	s_on_ms = on_ms;
	s_off_ms = off_ms;
	buzzer_set_duty_cycle((uint8_t)BEEP_TONE_DUTY);
	s_phase_deadline_ms = s_ticks + on_ms;
	s_beep_phase = BEEP_ON;
}

/**
 * Plays a single non-blocking tone for the given duration in milliseconds
 * 
 * @param duration_ms    length of the tone in milliseconds
 * 
 */
void buzzer_beep_ms(uint32_t duration_ms) {
	if (duration_ms == 0U) return;
	buzzer_beep(1U, duration_ms, 0U);
}

/**
 * Advances the non-blocking beep state machine using systick millisecond timing.
 * Call from the main loop on each iteration
 * 
 */
void buzzer_process(void) {
	if (s_beep_phase == BEEP_IDLE) return;

	uint32_t now = s_ticks;
	if ((int32_t)(now - s_phase_deadline_ms) < 0) return;

	if (s_beep_phase == BEEP_ON) {
		buzzer_set_duty_cycle(0U);
		s_beeps_done++;
		if (s_beeps_done >= s_beeps_total) {
			s_beep_phase = BEEP_IDLE;
			return;
		}
		if (s_off_ms == 0U) {
			buzzer_set_duty_cycle((uint8_t)BEEP_TONE_DUTY);
			s_phase_deadline_ms = now + s_on_ms;
		} else {
			s_beep_phase = BEEP_OFF;
			s_phase_deadline_ms = now + s_off_ms;
		}
		return;
	}

	/* BEEP_OFF */
	buzzer_set_duty_cycle((uint8_t)BEEP_TONE_DUTY);
	s_beep_phase = BEEP_ON;
	s_phase_deadline_ms = now + s_on_ms;
}
