
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>

#include "controller_regs.h"
#include "rotary_encoder.h"
#include "spi.h"
#include "st7789.h"
#include "systick.h"
#include "timer.h"
#include "buzzer.h"



#define ENCODER_PIN_CLK PIN('B', 6)
#define ENCODER_PIN_DT PIN('B', 7)
#define ENCODER_PIN_SW PIN('B', 8)


#define BUZZER_PIN_PWM PIN('A', 1)


void EXTI3_IRQHandler(void);
void EXTI4_IRQHandler(void);
void EXTI9_5_IRQHandler(void);
void EXTI15_10_IRQHandler(void);

encoder_t g_encoder = {0};




static inline void encoder_handle_exti_group(uint32_t group_mask) {
  uint32_t pending = EXTI->PR & group_mask & encoder_get_exti_mask();
  if (pending == 0U) return;
  EXTI->PR = pending;  // Write 1 to clear pending bits
  encoder_isr_on_edge(&g_encoder);
}


void EXTI0_IRQHandler(void) { encoder_handle_exti_group(BIT(0)); }
void EXTI1_IRQHandler(void) { encoder_handle_exti_group(BIT(1)); }
void EXTI2_IRQHandler(void) { encoder_handle_exti_group(BIT(2)); }
void EXTI3_IRQHandler(void) { encoder_handle_exti_group(BIT(3)); }
void EXTI4_IRQHandler(void) { encoder_handle_exti_group(BIT(4)); }
void EXTI9_5_IRQHandler(void) { encoder_handle_exti_group(0x03E0U); }
void EXTI15_10_IRQHandler(void) { encoder_handle_exti_group(0xFC00U); }



int main(void) {

  init_SPI_Clocks();
  config_Pin_af();
  config_SPI();
  timer_init();

  g_encoder.pin_clk = ENCODER_PIN_CLK;
  g_encoder.pin_dt = ENCODER_PIN_DT;
  g_encoder.pin_sw = ENCODER_PIN_SW;
  rotary_encoder_init(&g_encoder);

  st7789_init();
  buzzer_init(BUZZER_PIN_PWM);



  st7789_fill_screen(ST7789_BLACK);
  
  st7789_display_pause();

  uint32_t last_drawn_seconds = 0xFFFFFFFFUL;
  uint16_t last_drawn_progress = 0xFFFFU;
  uint16_t progress_bar_prev_w = 0;
  
  timer_values_t t_vals = {0};

  sw_event_t encoder_sw_state;
  timer_state_t timer_state = TIMER_OFF;
  
  char time_text[6];

  for (;;) {

    encoder_sw_state = encoder_sw_pressed(&g_encoder);
    buzzer_process();
    

    switch (timer_state){

      case TIMER_OFF:

        timer_state = timer_state_off_handler(encoder_sw_state, 
                                             &t_vals,
                                             &g_encoder);
        
      break;

      case TIMER_ON:

        timer_state = timer_state_on_handler(encoder_sw_state, 
                                             &t_vals,
                                             &g_encoder);
      break;

      case TIMER_PAUSED:
        
        timer_state = timer_state_paused_handler(encoder_sw_state, 
                                             &t_vals,
                                             &g_encoder);

      break;

      case TIMER_FINISHED:
        
        timer_state = timer_state_finished_handler(encoder_sw_state, 
                                             &t_vals,
                                             &g_encoder);
        
      break;
    
    }
    
    if (t_vals.timer_secs != last_drawn_seconds) {
      format_mmss(t_vals.timer_secs, time_text);
      st7789_draw_string(50, 70, time_text, ST7789_WHITE, ST7789_BLACK, TIME_DISPLAY_SCALER);
      last_drawn_seconds = t_vals.timer_secs;
    }

    uint16_t progress_permille;
    if (t_vals.timer_secs_initial != 0U) {
      if (timer_state == TIMER_ON) {
        uint32_t remaining_ms = timer_get_remaining_ms();
        uint32_t initial_ms = t_vals.timer_secs_initial * MS_PER_SECOND;
        progress_permille = (uint16_t)((remaining_ms * 1000UL) / initial_ms);
      } else {
        progress_permille =
            (uint16_t)((t_vals.timer_secs * 1000UL) / t_vals.timer_secs_initial);
      }
    } else {
      progress_permille = 1000U;
    }

    if (progress_permille != last_drawn_progress) {
      st7789_update_progress(
          120, 58, 72, progress_permille, ST7789_GREEN, &progress_bar_prev_w);
      last_drawn_progress = progress_permille;
    }
  }
}

// Startup code
__attribute__((naked, noreturn)) void _reset(void) {
  // memset .bss to zero, and copy .data section to RAM region
  extern long _sbss, _ebss, _sdata, _edata, _sidata; //linker symbols declared in the .ld file
  for (long *dst = &_sbss; dst < &_ebss; dst++) *dst = 0;
  for (long *dst = &_sdata, *src = &_sidata; dst < &_edata;) *dst++ = *src++;

  main();             
  for (;;) (void) 0;  // Infinite loop in the case if main() returns
}

extern void _estack(void);  // Defined in link.ld

// 16 standard and 82 STM32 specific handlers
__attribute__((section(".vectors"))) void (*const tab[16 + 82])(void) = { // defines the interrupt vector table and dumps it into .vectors via the linker script
    [0] = _estack,
    [1] = _reset,
    [15] = SysTick_Handler,
    [16 + 6] = EXTI0_IRQHandler,
    [16 + 7] = EXTI1_IRQHandler,
    [16 + 8] = EXTI2_IRQHandler,
    [16 + 9] = EXTI3_IRQHandler,
    [16 + 10] = EXTI4_IRQHandler,
    [16 + 23] = EXTI9_5_IRQHandler,
    [16 + 40] = EXTI15_10_IRQHandler,
};