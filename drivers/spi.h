#ifndef SPI_H
#define SPI_H

#include <stdint.h>

/*  
Initialize SPI1 bus for accelerometer breakout board
    SCK     -> PB3
    MISO    -> PA6
    MOSI    -> PA7
    CS      -> PB6 
*/
void SPI1_init(void);

/* 
    Toggle the chip select pin to its inactive HIGH state.
*/
void SPI1_cs_high(void);
/* 
    Toggle the chip select pin to its active LOW state.
*/
void SPI1_cs_low(void);

/* 
    Transfer a byte over the SPI bus.
    @param tx_byte: The byte to transmit
    @return The byte received
*/
uint8_t SPI1_transfer(uint8_t txbyte);




/*  
    Initialize SPI2 bus for W25Q128JV 128Mb NOR Flash breakout board
    SCK     -> PB13
    MISO    -> PB14
    MOSI    -> PB15
    CS      -> PB12 
*/
void SPI2_init(void);

/* 
    Toggle the chip select pin to its inactive HIGH state.
*/
void SPI2_cs_high(void);

/* 
    Toggle the chip select pin to its active LOW state.
*/
void SPI2_cs_low(void);

/* 
    Transfer a byte over the SPI bus.
    @param tx_byte: The byte to transmit
    @return The byte received
*/
uint8_t SPI2_transfer(uint8_t txbyte);

#endif  // SPI_H
