#ifndef TIMER_H
#define TIMER_H

#include "rotary_encoder.h"
#include <inttypes.h>
#include <stdbool.h>

#define MS_PER_SECOND 1000U

typedef enum
{
	TIMER_OFF = 0,
	TIMER_ON,
	TIMER_PAUSED,
	TIMER_FINISHED
	
}timer_state_t;

typedef struct{

	uint32_t timer_secs;
	uint32_t timer_secs_save;
	uint32_t timer_secs_initial;

} timer_values_t;

void timer_init(void);
uint32_t timer_millis(void);

void timer_start_stopwatch(void);
uint32_t timer_get_elapsed_ms(void);

void timer_start_countdown(uint32_t duration_ms);
uint32_t timer_get_remaining_ms(void);
bool timer_countdown_done(void);
uint32_t update_timer_time(int32_t previous_timer_secs, encoder_t * encoder);
void timer_toggle_increment_type(uint32_t timer_secs);
timer_state_t timer_state_off_handler(sw_event_t sw_state, timer_values_t * t_vals,
                                     encoder_t * encoder);
timer_state_t timer_state_on_handler(sw_event_t sw_state, timer_values_t * t_vals,
                                     encoder_t * encoder);
timer_state_t timer_state_paused_handler(sw_event_t sw_state, timer_values_t * t_vals,
                                     encoder_t * encoder);
timer_state_t timer_state_finished_handler(sw_event_t sw_state, timer_values_t * t_vals,
                                     encoder_t * encoder);



#endif
