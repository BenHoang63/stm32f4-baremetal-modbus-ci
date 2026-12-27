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
    GPIOB->MODER   &= ~0x30C0U;
    GPIOB->MODER   |=  0x1080U;
    GPIOB->OTYPER  &= ~0x0040U;
    GPIOB->OSPEEDR |=  0x30C0U;
    GPIOB->AFR[0]  &= ~0xF000U;
    GPIOB->AFR[0]  |=  0x5000U; // set PB3 to AF5 (0101)

    // configure MISO and MOSI pins (alternate function)
    GPIOA->MODER   &= ~0xF000U;
    GPIOA->MODER   |=  0xA000U;
    GPIOA->OSPEEDR |=  0xF000U;
    GPIOA->AFR[0]  &= ~0xFF000000U; 
    GPIOA->AFR[0]  |=  0x55000000U; // set pins to AF5 (0101)

    // configure SPI
    SPI1->CR1 = 0U; // clear control register
    SPI1->CR1 |= (  SPI_CR1_MSTR | 
                    SPI_CR1_CPOL | 
                    SPI_CR1_CPHA | 
                    SPI_CR1_BR_0 | 
                    SPI_CR1_BR_1 | 
                    SPI_CR1_SSM  | 
                    SPI_CR1_SSI );
    SPI1->CR1 |= SPI_CR1_SPE; // enable SPI
}

uint8_t SPI1_transfer(uint8_t txbyte) {
    // wait for the TXE flag to raise
    while (!(SPI1->SR & SPI_SR_TXE)) {}
    SPI1->DR = (uint32_t)txbyte;

    // wait for the RXNE flag to raise
    while (!(SPI1->SR & SPI_SR_RXNE)) {}
    uint8_t rxbyte = (uint8_t)(SPI1->DR & 0xFFU); // mask the upper bits to 0 before typecasting

    // wait for the BSY flag to clear, then return the byte
    while (SPI1->SR & SPI_SR_BSY) {}
    return rxbyte;
}

void SPI2_cs_high(void) {
    GPIOB->BSRR = 0x00001000U; // set PB12
}

void SPI2_cs_low(void) {
    GPIOB->BSRR = 0x10000000U; // reset PB12
}

void SPI2_init(void) {
    RCC->AHB1ENR |= 0b10U; // enable GPIOB clock
    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN; // enable SPI2 clock

    // configure pins
    SPI2_cs_high();
    GPIOB->MODER   &= ~0xFF000000U;
    GPIOB->MODER   |=  0xA9000000U;
    GPIOB->OTYPER  &= ~0x1000U; // CS pin (PB12) only, to push-pull
    GPIOB->OSPEEDR |=  0xFF000000U; // set all to high speed (11)
    GPIOB->AFR[1]  &= ~0xFFF00000U;
    GPIOB->AFR[1]  |=  0x55500000U; // set pins to AF5 (0101)

    // configure SPI
    SPI2->CR1 = 0U;
    SPI2->CR1 |= ( SPI_CR1_MSTR | SPI_CR1_BR_0 | SPI_CR1_BR_1 | SPI_CR1_SSI | SPI_CR1_SSM);
    SPI2->CR1 |= SPI_CR1_SPE; // enable SPI2
}

uint8_t SPI2_transfer(uint8_t txbyte) {
    // wait for the TXE flag to raise
    while (!(SPI2->SR & SPI_SR_TXE)) {}
    SPI2->DR = (uint32_t)txbyte;

    // wait for the RXNE flag to raise
    while (!(SPI2->SR & SPI_SR_RXNE)) {}
    uint8_t rxbyte = (uint8_t)(SPI2->DR & 0xFFU); // mask the upper bits to 0 before typecasting

    // wait for the BSY flag to clear, then return the byte
    while (SPI2->SR & SPI_SR_BSY) {}
    return rxbyte;
}
