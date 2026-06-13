#ifndef ST7789_H
#define ST7789_H

#include <inttypes.h>
#include <stddef.h>

#include "st7789_cfg.h"

#define TIME_DISPLAY_SCALER 5
#define X_CHAR_PIXEL_OFFSET 6
#define TIME_X_OFFSET (TIME_DISPLAY_SCALER*X_CHAR_PIXEL_OFFSET)

#define ST7789_RGB(r, g, b) \
  (uint16_t)((((r) & 0xF8U) << 8) | (((g) & 0xFCU) << 3) | ((b) >> 3))

enum {
  ST7789_BLACK = 0x0000,
  ST7789_WHITE = 0xFFFF,
  ST7789_RED = 0xF800,
  ST7789_GREEN = 0x07E0,
  ST7789_BLUE = 0x001F,
  ST7789_YELLOW = 0xFFE0,
  ST7789_CYAN = 0x07FF,
  ST7789_MAGENTA = 0xF81F
};

void st7789_init(void);
void st7789_fill_screen(uint16_t color);
void st7789_draw_pixel(uint16_t x, uint16_t y, uint16_t color);
void st7789_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void st7789_draw_hline(uint16_t x, uint16_t y, uint16_t w, uint16_t color);
void st7789_draw_vline(uint16_t x, uint16_t y, uint16_t h, uint16_t color);
void st7789_draw_circle_progress(uint16_t cx, uint16_t cy, uint16_t r,
                                 uint16_t progress_permille, uint16_t color);
// Updates the same bar with minimal redraw; *prev_width is last green width (start at 0)
void st7789_update_progress(uint16_t cx, uint16_t cy, uint16_t r,
                                   uint16_t progress_permille, uint16_t color, uint16_t *prev_width);
void st7789_draw_char(int16_t x, int16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale);
void st7789_draw_string(int16_t x, int16_t y, const char *s, uint16_t fg, uint16_t bg,
                        uint8_t scale);
void st7789_display_play(void);
void st7789_display_pause(void);
void st7789_flash_mins(uint32_t timer_secs);
void st7789_flash_secs(uint32_t timer_secs);
void format_mmss(uint32_t total_seconds, char out[6]);


#endif
