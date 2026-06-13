
#include <stdbool.h>
#include <stdint.h>
#include <sys/stat.h>

#include "systick.h"
#include "timer.h"
#include "rotary_encoder.h"
#include "st7789.h"
#include "buzzer.h"


#define TIMER_CPU_HZ      16000000UL
#define TIMER_TICK_HZ     1000UL
#define TIMER_SYSTICK_DIV (TIMER_CPU_HZ / TIMER_TICK_HZ)

#define EDGES_PER_STEP 4
#define STEP_SEC_SCALER 5
#define STEP_MINUTE_SCALER 60

static uint32_t g_stopwatch_start_ms;
static uint32_t g_countdown_start_ms;
static uint32_t g_countdown_duration_ms;
static bool g_countdown_active;
static bool g_increment_by_secs = true;

/**
 * Initializes systick for 1 ms ticks and resets stopwatch and countdown state
 * 
 */
void timer_init(void) {
  systick_init(TIMER_SYSTICK_DIV);
  g_stopwatch_start_ms = s_ticks;
  g_countdown_start_ms = 0;
  g_countdown_duration_ms = 0;
  g_countdown_active = false;
}

/**
 * Returns the millisecond count from systick since boot
 * 
 */
uint32_t timer_millis(void) { return s_ticks; }

/**
 * Resets the stopwatch start timestamp to the current tick count
 * 
 */
void timer_start_stopwatch(void) { g_stopwatch_start_ms = s_ticks; }

/**
 * Returns elapsed milliseconds since the last stopwatch start
 * 
 */
uint32_t timer_get_elapsed_ms(void) { return (uint32_t)(s_ticks - g_stopwatch_start_ms); }

/**
 * Starts a countdown for the given duration in milliseconds
 * 
 * @param duration_ms    countdown length in milliseconds
 * 
 */
void timer_start_countdown(uint32_t duration_ms) {
  g_countdown_start_ms = s_ticks;
  g_countdown_duration_ms = duration_ms;
  g_countdown_active = true;
}

/**
 * Returns remaining milliseconds on the active countdown, or zero if inactive or expired
 * 
 */
uint32_t timer_get_remaining_ms(void) {
  if (!g_countdown_active) return 0;
  uint32_t elapsed = (uint32_t)(s_ticks - g_countdown_start_ms);
  if (elapsed >= g_countdown_duration_ms) return 0;
  return g_countdown_duration_ms - elapsed;
}

/**
 * Returns true when a countdown is active and has reached zero
 * 
 */
bool timer_countdown_done(void) { return g_countdown_active && (timer_get_remaining_ms() == 0U); }


/**
 * Helper function that switches encoder adjustment to five-second steps
 * 
 */
static void timer_increment_by_secs(void){
  g_increment_by_secs = true;
}

/**
 * Helper function that switches encoder adjustment to one-minute steps
 * 
 */
static void timer_increment_by_mins(void){
  g_increment_by_secs = false;
}

/**
 * Toggles between second and minute encoder adjustment modes and flashes
 * the corresponding digits on the display
 * 
 * @param timer_secs    current timer value in seconds, used for the flash display
 * 
 */
void timer_toggle_increment_type(uint32_t timer_secs){
  g_increment_by_secs ? timer_increment_by_mins() : timer_increment_by_secs();

  g_increment_by_secs ? st7789_flash_secs(timer_secs) : st7789_flash_mins(timer_secs);

}

/**
 * Applies encoder rotation to the timer value in five-second or one-minute steps.
 * Clamps the result between 0 and 3600 seconds
 * 
 * @param previous_timer_secs    current timer value before adjustment
 * 
 * @param encoder                pointer to the encoder instance
 * 
 */
uint32_t update_timer_time(int32_t previous_timer_secs, encoder_t * encoder) {

  int32_t delta = encoder_consume_delta(encoder);
  if (delta == 0) {
    return previous_timer_secs < 0 ? 0U : (uint32_t)previous_timer_secs;
  }

  int32_t next;

  if (g_increment_by_secs)
  {
    next = previous_timer_secs + (delta / EDGES_PER_STEP) * STEP_SEC_SCALER;
  } 
  else 
  {
    next = previous_timer_secs + (delta / EDGES_PER_STEP) * STEP_MINUTE_SCALER;
  }
  
  if (next < 0) next = 0;
  if (next > 3600) next = 3600;
  return (uint32_t)next;
}


/**
 * Handles TIMER_OFF state: encoder time adjustment, increment mode toggle on
 * short release, and countdown start on long press
 * 
 * @param sw_state    debounced switch event from the encoder button
 * 
 * @param t_vals      pointer to the shared timer value structure
 * 
 * @param encoder     pointer to the encoder instance
 * 
 */
timer_state_t timer_state_off_handler(sw_event_t sw_state, timer_values_t * t_vals,
                                     encoder_t * encoder){

  t_vals->timer_secs = update_timer_time((int32_t)t_vals->timer_secs, encoder);
  t_vals->timer_secs_initial = t_vals->timer_secs;
  if(sw_state == SW_EVENT_LONG_PRESS){

    encoder_input_set_enabled(false, encoder);
    t_vals->timer_secs_initial = t_vals->timer_secs;
    timer_start_countdown(t_vals->timer_secs * MS_PER_SECOND);
    st7789_display_play();

    return TIMER_ON;
    
  } else if(sw_state == SW_EVENT_RELEASE){
    timer_toggle_increment_type(t_vals->timer_secs);
    //st7789_flash_mins(t_vals->timer_secs);
    
  }

  return TIMER_OFF;
}


/**
 * Handles TIMER_ON state: updates remaining time, detects countdown completion,
 * and handles pause or cancel on button events
 * 
 * @param sw_state    debounced switch event from the encoder button
 * 
 * @param t_vals      pointer to the shared timer value structure
 * 
 * @param encoder     pointer to the encoder instance
 * 
 */
timer_state_t timer_state_on_handler(sw_event_t sw_state, timer_values_t * t_vals,
                                     encoder_t * encoder){

  t_vals->timer_secs = timer_get_remaining_ms() / MS_PER_SECOND;
  t_vals->timer_secs_save = t_vals->timer_secs;

  if(timer_countdown_done()){
    buzzer_beep(6, 200, 250);
    st7789_display_pause();

    return TIMER_FINISHED;
  }

  if (sw_state == SW_EVENT_RELEASE)
  {

    st7789_display_pause();
    return TIMER_PAUSED;
  } 
  else if(sw_state == SW_EVENT_LONG_PRESS)
  {

    t_vals->timer_secs = t_vals->timer_secs_initial;
    
    encoder_input_set_enabled(true, encoder);
    st7789_display_pause();

    return TIMER_OFF;
  }


  return TIMER_ON;

}


/**
 * Handles TIMER_PAUSED state: resumes the countdown on short button release
 * 
 * @param sw_state    debounced switch event from the encoder button
 * 
 * @param t_vals      pointer to the shared timer value structure
 * 
 * @param encoder     pointer to the encoder instance
 * 
 */
timer_state_t timer_state_paused_handler(sw_event_t sw_state, timer_values_t * t_vals,
                                     encoder_t * encoder){

  (void)encoder;

  if (sw_state == SW_EVENT_RELEASE)
  {
    
    t_vals->timer_secs = t_vals->timer_secs_save;
    timer_start_countdown(t_vals->timer_secs * MS_PER_SECOND);
    st7789_display_play();

    return TIMER_ON;
  } 

  return TIMER_PAUSED;
}


/**
 * Handles TIMER_FINISHED state: plays an acknowledgment beep after the alert
 * sequence completes, then returns to TIMER_OFF with encoder input re-enabled
 * 
 * @param sw_state    debounced switch event from the encoder button
 * 
 * @param t_vals      pointer to the shared timer value structure
 * 
 * @param encoder     pointer to the encoder instance
 * 
 */
timer_state_t timer_state_finished_handler(sw_event_t sw_state, timer_values_t * t_vals,
                                     encoder_t * encoder){
  (void)sw_state; 

  if(buzzer_busy() == false)
  {
    buzzer_beep_ms(500);
    t_vals->timer_secs = t_vals->timer_secs_initial;
    encoder_input_set_enabled(true, encoder);

    return TIMER_OFF;
  }

  return TIMER_FINISHED;
}
