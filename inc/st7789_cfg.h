#ifndef ST7789_CFG_H
#define ST7789_CFG_H

#include "gpio.h"


#define ST7789_PIN_CS   CS_PIN
#define ST7789_PIN_DC   PIN('C', 0)
#define ST7789_PIN_RST  PIN('C', 1)
#define ST7789_PIN_BL   PIN('C', 2)

// Adafruit 1.14" ST7789
#define ST7789_WIDTH    240U
#define ST7789_HEIGHT   135U

// CASET/RASET offsets for 240x135 visible area in controller memory
#define ST7789_X_OFFSET 40U
#define ST7789_Y_OFFSET 53U



#endif
