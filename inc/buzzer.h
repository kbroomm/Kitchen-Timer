#ifndef BUZZER_H
#define BUZZER_H

#include <stdbool.h>
#include <stdint.h>

void buzzer_init(uint16_t pin_buzzer);
void buzzer_set_duty_cycle(uint8_t dc_percent);
void buzzer_set_on_off(char *buzzer_state);

void buzzer_process(void);

void buzzer_beep(uint8_t count, uint32_t on_ms, uint32_t off_ms);

void buzzer_beep_ms(uint32_t duration_ms);

bool buzzer_busy(void);
void buzzer_cancel(void);

#endif