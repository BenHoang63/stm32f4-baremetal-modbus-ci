#include "spi.h"
#include "stm32f446xx.h"

void SPI1_cs_high(void) {
    GPIOB->BSRR = 0x00000040U; // set PB6
}

void SPI1_cs_low(void) {
    GPIOB->BSRR = 0x00400000U; // reset PB6
}

void SPI1_init(void) {
    RCC->AHB1ENR |= 0b11U; // enable GPIOA and GPIOB clock
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN; // enable SPI1 clock

    // configure CS PB6 (output) and PB3 (alternate function)
    SPI1_cs_high();
    GPIOB->MODER   &= ~0b11000011000000U;
    GPIOB->MODER   |=  0b01000010000000U;
    GPIOB->OTYPER  &= ~0x0040U;
    GPIOB->OSPEEDR |=  0b11000011000000U;

    // configure MISO and MOSI pins (alternate function)
    GPIOA->MODER   &= ~0b1111000000000000U;
    GPIOA->MODER   |=  0b1010000000000000U;
    GPIOA->OSPEEDR |=  0b1111000000000000U;
    GPIOA->AFR[0]  &= ~0xFF000000U;
    GPIOA->AFR[0]  |=  0x55000000U;
}

uint8_t SPI1_transfer(uint8_t txbyte) {
    // wait for the TXE flag to raise
    while (!(SPI1->SR & SPI_SR_TXE));
    SPI1->DR = (uint32_t)txbyte;

    // wait for the RXNE flag to raise
    while (!(SPI1->SR & SPI_SR_RXNE));
    uint8_t rxbyte = (uint8_t)(SPI1->DR & 0xFFU); // mask the upper bits to 0 before typecasting

    // wait for the BSY flag to clear, then return the byte
    while (SPI1->SR & SPI_SR_BSY);
    return rxbyte;
}