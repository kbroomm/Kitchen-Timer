

#include <stdint.h>
#include <stdbool.h>

#include "rotary_encoder.h"
#include "gpio.h"
#include "controller_regs.h"
#include "systick.h"

#define ENCODER_SW_DEBOUNCE_MS 25U
#define ENCODER_SW_HOLD_MS 500U
enum {
  EXTI0_IRQn = 6,
  EXTI9_5_IRQn = 23,
  EXTI15_10_IRQn = 40,
};



static uint32_t s_exti_mask;

/**
 * Helper function that reads the current logic level of a GPIO pin
 * 
 * @param pin    pin identifier to sample
 * 
 */
static inline uint8_t pin_level (uint16_t pin){

	return (uint8_t)((GPIO(PINBANK(pin))->IDR >> PINNO(pin)) & 1U);
}

/**
 * Helper function that combines CLK and DT pin levels into a 2 bit quadrature state
 * 
 * @param encoder    pointer to the encoder instance
 * 
 */
static inline uint8_t encoder_state(encoder_t * encoder){

	return (uint8_t) (pin_level(encoder->pin_clk) << 1 | pin_level(encoder->pin_dt));
} 


/**
 * Helper function that routes a GPIO pin to its EXTI line via SYSCFG EXTICR
 * 
 * @param pin    pin identifier to connect to EXTI
 * 
 */
static inline void exti_route_pin(uint16_t pin){

	uint32_t pin_num = PINNO(pin);
	uint32_t exticr_idx = pin_num >> 2; // Finds the EXTICR for the pin
	uint32_t exticr_shift = (pin_num & 3U) * 4U; // Finds the offset in the EXTICR for the pin
	uint32_t mask = 0xFU << exticr_shift;
	uint32_t port = PINBANK(pin) & 0xFU;
	SYSCFG->EXTICR[exticr_idx] &= ~mask;
	SYSCFG->EXTICR[exticr_idx] |= (port << exticr_shift);
}


/**
 * Helper function that enables rising and falling edge detection on an EXTI line
 * 
 * @param line    EXTI line number (0--15)
 * 
 */
static inline void exti_enable_line(uint32_t line){

	uint32_t line_bit = BIT(line);

	EXTI->IMR |= line_bit;
	EXTI->RTSR |= line_bit;
	EXTI->FTSR |= line_bit;
	EXTI->PR = line_bit;
}


/**
 * Helper function that enables the NVIC interrupt for an EXTI line.
 * Lines 0--4 are individual; lines 5--9 and 10--15 share IRQ handlers
 * 
 * @param line    EXTI line number (0--15)
 * 
 */
static inline void nvic_enable_exti_for_line(uint32_t line){

	if (line <= 4U){

		nvic_enable_irq((uint8_t)(EXTI0_IRQn + line));
		nvic_set_priority((uint8_t)(EXTI0_IRQn + line), 2U);
	}
	else if(line <= 9U){

		nvic_enable_irq((uint8_t)EXTI9_5_IRQn);
		nvic_set_priority((uint8_t)EXTI9_5_IRQn, 2U);
	}
	else{

		nvic_enable_irq((uint8_t)EXTI15_10_IRQn);
		nvic_set_priority((uint8_t)EXTI15_10_IRQn, 2U);
	}
}



/**
 * Configures encoder CLK, DT, and SW pins, routes EXTI for quadrature edges,
 * and initializes count, delta, and switch debounce state
 * 
 * @param encoder    pointer to the encoder instance to initialize
 * 
 */
void rotary_encoder_init(encoder_t * encoder){

	uint32_t line_clk = PINNO(encoder->pin_clk);
	uint32_t line_dt = PINNO(encoder->pin_dt);

	uint16_t pin_clk = encoder->pin_clk;
	uint16_t pin_dt = encoder->pin_dt;
	uint16_t pin_sw = encoder->pin_sw;

	encoder->count = 0;
	encoder->delta = 0;
	
	s_exti_mask = BIT(line_clk) | BIT(line_dt);


	gpio_set_mode(pin_clk, GPIO_MODE_INPUT);
	gpio_set_mode(pin_dt, GPIO_MODE_INPUT);
	gpio_set_mode(pin_sw, GPIO_MODE_INPUT);

	gpio_set_pull(pin_clk, GPIO_PULL_UP);
	gpio_set_pull(pin_dt, GPIO_PULL_UP);
	gpio_set_pull(pin_sw, GPIO_PULL_UP);


	exti_route_pin(pin_clk);
	exti_route_pin(pin_dt);

	exti_enable_line(line_clk);
	exti_enable_line(line_dt);

	nvic_enable_exti_for_line(line_clk);
	nvic_enable_exti_for_line(line_dt);


	encoder->prev_state = encoder_state(encoder);
	encoder->sw_info.stable_level =  0x1U; // dummy high to stop on start beeping
}

/**
 * Enables or disables EXTI quadrature input and clears pending delta on change
 * 
 * @param enabled    true to accept encoder edges, false to mask EXTI lines
 * 
 * @param encoder    pointer to the encoder instance
 * 
 */
void encoder_input_set_enabled(bool enabled, encoder_t * encoder) {
  uint32_t line_clk = PINNO(encoder->pin_clk);
  uint32_t line_dt = PINNO(encoder->pin_dt);
  uint32_t mask = BIT(line_clk) | BIT(line_dt);

  if (!enabled) {
    EXTI->IMR &= ~mask;
    EXTI->PR = mask;
    encoder->delta = 0;
  } else {
    encoder->prev_state = encoder_state(encoder);
    encoder->delta = 0;
    EXTI->IMR |= mask;
  }
}

/**
 * Returns the cumulative quadrature step count since initialization
 * 
 * @param encoder    pointer to the encoder instance
 * 
 */
int32_t encoder_get_count(encoder_t * encoder) {
  return encoder->count;
}


/**
 * Returns accumulated delta in multiples of four quadrature steps and
 * discards any remainder still in the delta accumulator
 * 
 * @param encoder    pointer to the encoder instance
 * 
 */
int32_t encoder_consume_delta(encoder_t * encoder) {
	// return on multiples of 4, discard negtive remainders
	if (encoder->delta % 4 == 0) {
        int32_t d = encoder->delta;
        encoder->delta = 0;
        return d;
    } else {
        // Strip the non-multiple of 4 remainder, preserve the rest
        int32_t d = (encoder->delta / 4) * 4;
        encoder->delta -= d;
        return d;
    }
}

/**
 * Returns the EXTI pending mask for encoder CLK and DT lines, used by IRQ handlers
 * 
 */
uint32_t encoder_get_exti_mask(void) {
  return s_exti_mask;
}


/**
 * Quadrature decoder called from EXTI ISR on each CLK or DT edge.
 * Updates count and delta using a 16 entry transition lookup table
 * 
 * @param encoder    pointer to the encoder instance
 * 
 */
void encoder_isr_on_edge(encoder_t * encoder) {
  static const int8_t k_transition[16] = {
      0, -1,  1, 0,
      1,  0,  0, -1,
     -1,  0,  0, 1,
      0,  1, -1, 0
  };
  uint8_t curr = encoder_state(encoder);
  uint8_t idx = (uint8_t) ((encoder->prev_state << 2) | curr);
  int8_t step = k_transition[idx];
  if (step != 0) {
    encoder->count += step;
    encoder->delta += step;
  }
  encoder->prev_state = curr;
}



/**
 * Returns the raw logic level of the encoder switch pin
 * 
 * @param encoder    pointer to the encoder instance
 * 
 */
uint8_t get_encoder_sw_level(encoder_t * encoder){
	return pin_level(encoder->pin_sw);
}

/**
 * Polls the encoder switch with debounce and long-press detection.
 * Returns press, release, long press, or long release events once per transition.
 * Call from the main loop; do not poll faster than the systick resolution (1 ms)
 * 
 * @param encoder    pointer to the encoder instance
 * 
 */
sw_event_t encoder_sw_pressed(encoder_t * encoder) {

	uint8_t  raw = pin_level(encoder->pin_sw);
	uint32_t now = s_ticks;
	encoder_sw_t *sw = &encoder->sw_info;

	if (raw != encoder->sw_info.last_raw_level) {
		sw->last_raw_level = raw;
		sw->last_change_ms = now;
		return SW_EVENT_NONE;
	}

	if ((uint32_t)(now - sw->last_change_ms) < ENCODER_SW_DEBOUNCE_MS) {
		return SW_EVENT_NONE;
	}

	if (raw != sw->stable_level) {
        sw->stable_level = raw;

        if (raw == 0U) {
            // Falling edge → button pressed down
            sw->press_start_ms = now;
            sw->long_press_active = 0U;
            return SW_EVENT_PRESS;
        } else {
            // Rising edge → button released
            sw_event_t event = sw->long_press_active ? SW_EVENT_LONG_RELEASE
                                                  : SW_EVENT_RELEASE;
            sw->long_press_active = 0U;
            return event;
        }
  }

  if (raw == 0U &&
        !sw->long_press_active &&
        (uint32_t)(now - sw->press_start_ms) >= ENCODER_SW_HOLD_MS)
    {
        sw->long_press_active = 1U;
        return SW_EVENT_LONG_PRESS;
    }

    return SW_EVENT_NONE;
	
}
