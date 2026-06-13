#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>

#include "controller_regs.h"
#include "font5x7.h"
#include "gpio.h"
#include "spi.h"
#include "st7789.h"
#include "systick.h"

enum {
  ST7789_CMD_SWRESET = 0x01,
  ST7789_CMD_SLPOUT = 0x11,
  ST7789_CMD_COLMOD = 0x3A,
  ST7789_CMD_MADCTL = 0x36,
  ST7789_CMD_CASET = 0x2A,
  ST7789_CMD_RASET = 0x2B,
  ST7789_CMD_RAMWR = 0x2C,
  ST7789_CMD_INVON = 0x21,
  ST7789_CMD_NORON = 0x13,
  ST7789_CMD_DISPON = 0x29
};

#define FLASH_DELAY 25
#define NUM_FLASHES 4

/**
 * Helper function that blocks for the given number of milliseconds using systick
 * 
 * @param ms    delay duration in milliseconds
 * 
 */
static void st7789_delay_ms(uint32_t ms) {
  uint32_t start = s_ticks;
  while ((uint32_t)(s_ticks - start) < ms) {
  }
}

/**
 * Helper function that sends a byte buffer to the display over polled SPI
 * 
 * @param buf    pointer to the data to transmit
 * 
 * @param len    number of bytes to send
 * 
 */
static void st7789_spi_write(const uint8_t *buf, size_t len) {
  for (size_t i = 0; i < len; i++) {
    (void)transfer_SPI(buf[i]);
  }
}

/**
 * Asserts chip select low to begin an ST7789 SPI transaction
 * 
 */
static void st7789_select(void) { gpio_write(ST7789_PIN_CS, LOW); }

/**
 * Deasserts chip select to end an ST7789 SPI transaction
 * 
 */
static void st7789_deselect(void) { gpio_write(ST7789_PIN_CS, HIGH); }

/**
 * Sets the data/command pin low for command byte transfers
 * 
 */
static void st7789_cmd_mode(void) { gpio_write(ST7789_PIN_DC, LOW); }

/**
 * Sets the data/command pin high for parameter and pixel transfers
 * 
 */
static void st7789_data_mode(void) { gpio_write(ST7789_PIN_DC, HIGH); }

/**
 * Sends a single command byte to the display controller
 * 
 * @param cmd    ST7789 command opcode
 * 
 */
static void st7789_write_command(uint8_t cmd) {
  st7789_select();
  st7789_cmd_mode();
  st7789_spi_write(&cmd, 1);
  st7789_deselect();
}

/**
 * Sends a data buffer to the display controller after a command has been issued
 * 
 * @param data    pointer to the parameter or pixel data
 * 
 * @param len     number of bytes to send
 * 
 */
static void st7789_write_data(const uint8_t *data, size_t len) {
  if (len == 0U) return;
  st7789_select();
  st7789_data_mode();
  st7789_spi_write(data, len);
  st7789_deselect();
}

/**
 * Helper function that writes a single 8 bit data byte to the display
 * 
 * @param v    byte value to send
 * 
 */
static void st7789_write_u8(uint8_t v) { st7789_write_data(&v, 1); }

/**
 * Sets the column and row address window and issues RAMWR for pixel streaming
 * 
 * @param x    left edge of the window in display coordinates
 * 
 * @param y    top edge of the window in display coordinates
 * 
 * @param w    window width in pixels
 * 
 * @param h    window height in pixels
 * 
 */
static void st7789_set_addr_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  uint16_t x0 = (uint16_t)(x + ST7789_X_OFFSET);
  uint16_t x1 = (uint16_t)(x0 + w - 1U);
  uint16_t y0 = (uint16_t)(y + ST7789_Y_OFFSET);
  uint16_t y1 = (uint16_t)(y0 + h - 1U);
  uint8_t data[4];

  st7789_write_command(ST7789_CMD_CASET);
  data[0] = (uint8_t)(x0 >> 8);
  data[1] = (uint8_t)x0;
  data[2] = (uint8_t)(x1 >> 8);
  data[3] = (uint8_t)x1;
  st7789_write_data(data, sizeof(data));

  st7789_write_command(ST7789_CMD_RASET);
  data[0] = (uint8_t)(y0 >> 8);
  data[1] = (uint8_t)y0;
  data[2] = (uint8_t)(y1 >> 8);
  data[3] = (uint8_t)y1;
  st7789_write_data(data, sizeof(data));

  st7789_write_command(ST7789_CMD_RAMWR);
}

/**
 * Configures GPIO for CS, DC, RST, and backlight, resets the panel,
 * and sends the ST7789 initialization command sequence
 * 
 */
void st7789_init(void) {
  gpio_set_mode(ST7789_PIN_CS, GPIO_MODE_OUTPUT);
  gpio_set_mode(ST7789_PIN_DC, GPIO_MODE_OUTPUT);
  gpio_set_mode(ST7789_PIN_RST, GPIO_MODE_OUTPUT);
  gpio_set_mode(ST7789_PIN_BL, GPIO_MODE_OUTPUT);

  st7789_deselect();
  st7789_data_mode();

  gpio_write(ST7789_PIN_BL, LOW);
  gpio_write(ST7789_PIN_RST, HIGH);
  st7789_delay_ms(10);
  gpio_write(ST7789_PIN_RST, LOW);
  st7789_delay_ms(10);
  gpio_write(ST7789_PIN_RST, HIGH);
  st7789_delay_ms(120);

  st7789_write_command(ST7789_CMD_SWRESET);
  st7789_delay_ms(150);

  st7789_write_command(ST7789_CMD_SLPOUT);
  st7789_delay_ms(120);

  st7789_write_command(ST7789_CMD_COLMOD);
  st7789_write_u8(0x55); // 16-bit color
  st7789_delay_ms(10);

  st7789_write_command(ST7789_CMD_MADCTL);
  
  st7789_write_u8(0x70);

  st7789_write_command(ST7789_CMD_INVON);
  st7789_delay_ms(10);

  st7789_write_command(ST7789_CMD_NORON);
  st7789_delay_ms(10);

  st7789_write_command(ST7789_CMD_DISPON);
  st7789_delay_ms(120);

  gpio_write(ST7789_PIN_BL, HIGH);
}

/**
 * Writes a single RGB565 pixel at the given display coordinates
 * 
 * @param x       horizontal position
 * 
 * @param y       vertical position
 * 
 * @param color   16 bit RGB565 color value
 * 
 */
void st7789_draw_pixel(uint16_t x, uint16_t y, uint16_t color) {
  if ((x >= ST7789_WIDTH) || (y >= ST7789_HEIGHT)) return;
  st7789_set_addr_window(x, y, 1, 1);
  uint8_t px[2] = {(uint8_t)(color >> 8), (uint8_t)color};
  st7789_write_data(px, sizeof(px));
}

/**
 * Fills a rectangular region with a solid RGB565 color
 * 
 * @param x       left edge of the rectangle
 * 
 * @param y       top edge of the rectangle
 * 
 * @param w       rectangle width in pixels
 * 
 * @param h       rectangle height in pixels
 * 
 * @param color   16 bit RGB565 fill color
 * 
 */
void st7789_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
  if ((x >= ST7789_WIDTH) || (y >= ST7789_HEIGHT) || (w == 0U) || (h == 0U)) return;
  if ((uint32_t)x + w > ST7789_WIDTH) w = (uint16_t)(ST7789_WIDTH - x);
  if ((uint32_t)y + h > ST7789_HEIGHT) h = (uint16_t)(ST7789_HEIGHT - y);

  st7789_set_addr_window(x, y, w, h);

  uint8_t chunk[128];
  for (size_t i = 0; i < sizeof(chunk); i += 2U) {
    chunk[i] = (uint8_t)(color >> 8);
    chunk[i + 1] = (uint8_t)color;
  }

  uint32_t pixels = (uint32_t)w * h;
  st7789_select();
  st7789_data_mode();
  while (pixels > 0U) {
    size_t burst_pixels = (pixels > 64U) ? 64U : (size_t)pixels;
    st7789_spi_write(chunk, burst_pixels * 2U);
    pixels -= (uint32_t)burst_pixels;
  }
  st7789_deselect();
}

/**
 * Fills the entire display framebuffer with a solid color
 * 
 * @param color    16 bit RGB565 fill color
 * 
 */
void st7789_fill_screen(uint16_t color) {
  st7789_fill_rect(0, 0, ST7789_WIDTH, ST7789_HEIGHT, color);
}

/**
 * Draws a horizontal line one pixel tall
 * 
 * @param x       left edge of the line
 * 
 * @param y       vertical position
 * 
 * @param w       line length in pixels
 * 
 * @param color   16 bit RGB565 color
 * 
 */
void st7789_draw_hline(uint16_t x, uint16_t y, uint16_t w, uint16_t color) {
  st7789_fill_rect(x, y, w, 1, color);
}

/**
 * Draws a vertical line one pixel wide
 * 
 * @param x       horizontal position
 * 
 * @param y       top edge of the line
 * 
 * @param h       line length in pixels
 * 
 * @param color   16 bit RGB565 color
 * 
 */
void st7789_draw_vline(uint16_t x, uint16_t y, uint16_t h, uint16_t color) {
  st7789_fill_rect(x, y, 1, h, color);
}

/**
 * Draws a horizontal progress bar below the center point proportional to
 * progress_permille out of 1000
 * 
 * @param cx                  center x coordinate of the reference circle
 * 
 * @param cy                  center y coordinate of the reference circle
 * 
 * @param r                   reference radius used to size the bar
 * 
 * @param progress_permille   progress from 0 to 1000 permille
 * 
 * @param color               16 bit RGB565 bar color
 * 
 */
void st7789_draw_circle_progress(uint16_t cx, uint16_t cy, uint16_t r,
                                 uint16_t progress_permille, uint16_t color) {
  if ((r == 0U) || (progress_permille == 0U)) return;
  if (progress_permille > 1000U) progress_permille = 1000U;

  /*
   * Lightweight placeholder for future graphics:
   * draw a horizontal bar under the center with width proportional to progress.
   */
  uint16_t width = (uint16_t)(((uint32_t)(r * 2U) * progress_permille) / 1000U);
  uint16_t x0 = (cx >= r) ? (uint16_t)(cx - r) : 0U;
  uint16_t y0 = (uint16_t)(cy + r + 2U);
  if (y0 < ST7789_HEIGHT) st7789_fill_rect(x0, y0, width, 3U, color);
}

/**
 * Updates the progress bar with minimal redraw by extending or erasing only
 * the changed portion. prev_width holds the last drawn green width (start at 0)
 * 
 * @param cx                  center x coordinate of the reference circle
 * 
 * @param cy                  center y coordinate of the reference circle
 * 
 * @param r                   reference radius used to size the bar
 * 
 * @param progress_permille   progress from 0 to 1000 permille
 * 
 * @param color               16 bit RGB565 bar color
 * 
 * @param prev_width          pointer to the last drawn bar width in pixels
 * 
 */
void st7789_update_progress(uint16_t cx, uint16_t cy, uint16_t r,
                                   uint16_t progress_permille, uint16_t color,
                                   uint16_t *prev_width) {
  if ((r == 0U) || (prev_width == NULL)) return;
  if (progress_permille > 1000U) progress_permille = 1000U;

  uint16_t width = (uint16_t)(((uint32_t)(r * 2U) * progress_permille) / 1000U);
  uint16_t x0 = (cx >= r) ? (uint16_t)(cx - r) : 0U;
  uint16_t y0 = (uint16_t)(cy + r + 2U);
  if (y0 >= ST7789_HEIGHT) return;

  uint16_t prev = *prev_width;
  if (width > prev) {
    st7789_fill_rect((uint16_t)(x0 + prev), y0, (uint16_t)(width - prev), 3U, color);
  } else if (width < prev) {
    st7789_fill_rect((uint16_t)(x0 + width), y0, (uint16_t)(prev - width), 3U, ST7789_RED);
  }
  *prev_width = width;
}

/**
 * Draws a single 5x7 font glyph at the given position with independent scaling
 * 
 * @param x       left edge of the character
 * 
 * @param y       top edge of the character
 * 
 * @param c       ASCII character to render
 * 
 * @param fg      foreground RGB565 color
 * 
 * @param bg      background RGB565 color
 * 
 * @param scale   pixel scale factor for each font dot
 * 
 */
void st7789_draw_char(int16_t x, int16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale) {
  if (scale == 0U) scale = 1U;
  const uint8_t *glyph = font5x7_get(c);
  for (uint8_t col = 0; col < 5U; col++) {
    uint8_t bits = glyph[col];
    for (uint8_t row = 0; row < 7U; row++) {
      uint16_t color = ((bits & (1U << row)) != 0U) ? fg : bg;
      int16_t px = (int16_t)(x + (int16_t)(col * scale));
      int16_t py = (int16_t)(y + (int16_t)(row * scale));
      if ((px >= 0) && (py >= 0)) {
        st7789_fill_rect((uint16_t)px, (uint16_t)py, scale, scale, color);
      }
    }
  }

  // one empty column as spacing
  if (bg != fg) {
    int16_t space_x = (int16_t)(x + (int16_t)(5U * scale));
    if ((space_x >= 0) && (y >= 0)) {
      st7789_fill_rect((uint16_t)space_x, (uint16_t)y, scale, (uint16_t)(7U * scale), bg);
    }
  }
}

/**
 * Draws a null-terminated string using the scaled 5x7 font
 * 
 * @param x       left edge of the first character
 * 
 * @param y       top edge of the text line
 * 
 * @param s       pointer to the string to render
 * 
 * @param fg      foreground RGB565 color
 * 
 * @param bg      background RGB565 color
 * 
 * @param scale   pixel scale factor for each font dot
 * 
 */
void st7789_draw_string(int16_t x, int16_t y, const char *s, uint16_t fg, uint16_t bg,
                        uint8_t scale) {
  if ((s == NULL) || (scale == 0U)) return;
  int16_t cursor_x = x;
  while (*s != '\0') {
    st7789_draw_char(cursor_x, y, *s, fg, bg, scale);
    cursor_x += (int16_t)(6U * scale);
    s++;
  }
}


/**
 * Draws the pause indicator (greater-than glyph) on the display
 * 
 */
void st7789_display_pause(void){
  st7789_draw_char(113, 16, '>', ST7789_WHITE, ST7789_BLACK, 4);
}

/**
 * Draws the running indicator (vertical bar glyph) on the display
 * 
 */
void st7789_display_play(void){
  st7789_draw_char(113, 16, '|', ST7789_WHITE, ST7789_BLACK, 4);
}


/**
 * Formats a second count into an MM:SS string with a null terminator
 * 
 * @param total_seconds    elapsed or remaining time in seconds (clamped to 99:59)
 * 
 * @param out              six byte output buffer for "MM:SS\0"
 * 
 */
void format_mmss(uint32_t total_seconds, char out[6]) {
  uint32_t minutes = total_seconds / 60U;
  uint32_t seconds = total_seconds % 60U;

  if (minutes > 99U) minutes = 99U;
  out[0] = (char)('0' + (minutes / 10U));
  out[1] = (char)('0' + (minutes % 10U));
  out[2] = ':';
  out[3] = (char)('0' + (seconds / 10U));
  out[4] = (char)('0' + (seconds % 10U));
  out[5] = '\0';
}

/**
 * Redraws the timer display and flashes the minutes digits green to indicate
 * minute-step adjustment mode
 * 
 * @param timer_secs    current timer value in seconds
 * 
 */
void st7789_flash_mins(uint32_t timer_secs){

  char time_display[6];

  format_mmss(timer_secs, time_display);
  st7789_draw_string(50, 70, time_display, ST7789_WHITE, ST7789_BLACK, TIME_DISPLAY_SCALER);


  char min_display[3];

  min_display[0] = time_display[0];
  min_display[1] = time_display[1];
  min_display[2] = '\0';
  
  for (uint8_t flashes = 0; flashes < NUM_FLASHES; flashes++)
  {
    st7789_draw_string(50, 70, min_display, ST7789_GREEN, ST7789_BLACK, TIME_DISPLAY_SCALER);
    st7789_delay_ms(FLASH_DELAY);
    st7789_draw_string(50, 70, min_display, ST7789_WHITE, ST7789_BLACK, TIME_DISPLAY_SCALER);
    
  }
  
}

/**
 * Redraws the timer display and flashes the seconds digits green to indicate
 * second-step adjustment mode
 * 
 * @param timer_secs    current timer value in seconds
 * 
 */
void st7789_flash_secs(uint32_t timer_secs){

  char time_display[6];
  
  format_mmss(timer_secs, time_display);
  st7789_draw_string(50, 70, time_display, ST7789_WHITE, ST7789_BLACK, TIME_DISPLAY_SCALER);


  char sec_display[3];

  sec_display[0] = time_display[3];
  sec_display[1] = time_display[4];
  sec_display[2] = '\0';

  for (uint8_t flashes = 0; flashes < NUM_FLASHES; flashes++)
  {
    st7789_draw_string((50 + 3*TIME_X_OFFSET), 70, sec_display, ST7789_GREEN, ST7789_BLACK, TIME_DISPLAY_SCALER);
    st7789_delay_ms(FLASH_DELAY);
    st7789_draw_string((50 + 3*TIME_X_OFFSET), 70, sec_display, ST7789_WHITE, ST7789_BLACK, TIME_DISPLAY_SCALER);
    
  }
  
}
