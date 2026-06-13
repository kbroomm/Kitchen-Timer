#ifndef GPIO_H
#define GPIO_H

#include <inttypes.h>
#include <stdbool.h>

// Stores both the bank number (upper byte) and pin number (lower byte) in a uint16_t
#define PIN(bank, num) ((((bank) - 'A') << 8) | (num))

// Returns bank or pin number from a uint16_t
#define PINNO(pin) (pin & 255)
#define PINBANK(pin) (pin >> 8)

// Enum values are per datasheet: 0, 1, 2, 3, etc
enum { GPIO_MODE_INPUT, GPIO_MODE_OUTPUT, GPIO_MODE_AF, GPIO_MODE_ANALOG };
enum { GPIO_PULL_NONE, GPIO_PULL_UP, GPIO_PULL_DOWN };


void gpio_write(uint16_t pin, bool val);
void gpio_set_mode(uint16_t pin, uint8_t mode);
void gpio_set_af(uint16_t pin, uint8_t af_num);
void gpio_set_pull(uint16_t pin, uint8_t pull_mode);

#endif