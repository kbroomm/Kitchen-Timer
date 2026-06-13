
#include "controller_regs.h"
#include "gpio.h"
#include "spi.h"





void init_SPI_Clocks (void) {

    RCC->APB2ENR |= BIT(12); // Enable SPI1 Clock

    // GPIO Clocks configured upon mode set (in gpio_set_mode())
}

// Set the SPI pins to operate in alternate function mode five (SPI1 mode)
void config_Pin_af (void){

    uint16_t Pin_SPI1_MOSI = PIN('A', 7);
    uint16_t Pin_SPI1_MISO = PIN('A', 6);
    uint16_t Pin_SPI1_SCK  = PIN('A', 5);
    uint16_t Pin_SPI1_CS   = PIN('A', 4);


    gpio_set_mode(Pin_SPI1_MOSI,GPIO_MODE_AF);
    gpio_set_mode(Pin_SPI1_MISO,GPIO_MODE_AF);
    gpio_set_mode(Pin_SPI1_SCK,GPIO_MODE_AF);
    gpio_set_mode(Pin_SPI1_CS,GPIO_MODE_OUTPUT);

    uint8_t SPI1_af = 5; // 0b0101

    gpio_set_af(Pin_SPI1_MOSI, SPI1_af);
    gpio_set_af(Pin_SPI1_MISO, SPI1_af);
    gpio_set_af(Pin_SPI1_SCK, SPI1_af);


    gpio_write(Pin_SPI1_CS, HIGH); // Initialize CS high
    
}

void config_SPI (void){
    // Cleared Bits 
    SPI1->CR1 &= ~(BIT(15) // Full duplex mode --> 2 line unidirectional
                  |BIT(13) // Disable hardware CRC claclulation
                  |BIT(11) // Set 8 Bit transmission/reception
                  |BIT(10) // Disbale RX only --> Full Duplex enabled
                  |BIT(7) // MSB transmitted first
                  |(7U << 3) //Reset bits that set Baud Rate (BR)
                  |BIT(1) // CPOL == 0
                  |BIT(0) // CPHA == 0
                  );

    
    // Set Bits 
    // Bit 6 (Enable SPI) should be set last in config to avoid errors
    SPI1->CR1 |= (BIT(9) // Enable software slave managment
                 |BIT(8) // Internal slave select
                 |(2U << 3) // Set BR to mode 3 --> fpclk / 8
                 |BIT(2) // Master mode for MCU
                 );


    // Clear Bits
    SPI1->CR2 &= ~(BIT(7) // Disable TX interupt Buffer
                  |BIT(6) // Disable RX interupt Buffer
                  |BIT(5) // Disable error interupt
                  |BIT(4) // Motorola mode
                  |BIT(1) // Disable Direct Memory Access (DMA) TX buffer
                  |BIT(0) // Disable DMA RX buffer
                  );

    SPI1->CR1 |= BIT(6); // Enable SPI
}

uint8_t transfer_SPI (uint8_t data){

    uint8_t rx_data = 0;

    SPI1->DR = data; // Write TX to SPI1 data register
    
    // Keep waiting if SPI is busy OR RX buffer is empty 
    while( ((SPI1->SR)&BIT(7)) || (!((SPI1->SR)&BIT(0))) );

    rx_data = (uint8_t)SPI1->DR; // Read data

    return rx_data;

}


