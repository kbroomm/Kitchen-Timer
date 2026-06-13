#ifndef ENCODER_H
#define ENCODER_H


#include <inttypes.h>
#include <stdbool.h>

typedef struct {
    uint8_t  last_raw_level;
    uint8_t  stable_level;
    uint8_t long_press_active;
    uint32_t last_change_ms;
    uint32_t press_start_ms;
} encoder_sw_t;

typedef struct{

	uint8_t prev_state;

	uint16_t pin_clk;
	uint16_t pin_dt;
	uint16_t pin_sw;

	volatile int32_t count;
	volatile int32_t delta;

	encoder_sw_t sw_info;

} encoder_t;

typedef enum {
    SW_EVENT_NONE = 0,
    SW_EVENT_PRESS,       
    SW_EVENT_RELEASE,     
    SW_EVENT_LONG_PRESS,  
    SW_EVENT_LONG_RELEASE 
} sw_event_t;



void rotary_encoder_init(encoder_t * encoder);
void encoder_input_set_enabled(bool enabled, encoder_t * encoder);
int32_t encoder_get_count(encoder_t * encoder);
int32_t encoder_consume_delta(encoder_t * encoder);
uint32_t encoder_get_exti_mask(void);
void encoder_isr_on_edge(encoder_t * encoder);
uint8_t get_encoder_sw_level(encoder_t * encoder);
sw_event_t encoder_sw_pressed(encoder_t * encoder);
#endif
