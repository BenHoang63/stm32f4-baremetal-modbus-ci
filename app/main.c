#include "stm32f4xx.h"

void delay_ms(uint32_t ms) {
    SysTick->LOAD = 16000 - 1;
    SysTick->VAL = 0;
    SysTick->CTRL = 5;
    for (uint32_t i = 0; i < ms; ++i){
        while (!(SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk));
    }
    SysTick->CTRL = 0;
}

int main() {
    RCC->AHB1ENR |= 1;      // Enable GPIO A clock
    GPIOA->MODER &= ~0b110000000000;    // Clear PA5 mode bits
    GPIOA->MODER |=  0b010000000000;    // Set PA5 as output
    while (1) {
        GPIOA->ODR |= (1 << 5);    // Turn on LED connected to PA5
        delay_ms(1000);
        GPIOA->ODR &= ~(1 << 5);   // Turn off LED connected to PA5
        delay_ms(1000);
    }
}
