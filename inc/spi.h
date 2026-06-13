

#ifndef SPI_H
#define SPI_H

#include <inttypes.h>

#define LOW 0
#define HIGH 1

#define CS_PIN PIN('A', 4)

void init_SPI_Clocks(void);
void config_Pin_af(void);
void config_SPI(void);
uint8_t transfer_SPI(uint8_t data);

#endif