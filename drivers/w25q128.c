#include "w25q128.h"
#include "spi.h"
#include <stdint.h>

uint32_t w25q128_read_jedec_id(void) {
    uint32_t mfg_id;
    uint32_t mem_type;
    uint32_t cap;

    SPI2_cs_low();
    (void)SPI2_transfer(0x9F); // 0x9F -> "read JEDEC ID" instruction
    mfg_id = (uint32_t)SPI2_transfer(0);
    mem_type = (uint32_t)SPI2_transfer(0);
    cap = (uint32_t)SPI2_transfer(0);
    SPI2_cs_high();

    return ((mfg_id << 16U) | (mem_type << 8U) | cap);
}

static void w25q128_send_addr24(uint32_t addr) {
    // we AND using 0xFF to clear everything except the 8 bits we are looking at
    (void)SPI2_transfer((uint8_t)((addr >> 16U) & 0xFFU));
    (void)SPI2_transfer((uint8_t)((addr >> 8U) & 0xFFU));
    (void)SPI2_transfer((uint8_t)(addr & 0xFFU));
}

uint8_t w25q128_read_status_reg1(void) {
    SPI2_cs_low();
    (void)SPI2_transfer(0x05U); // 0x05 -> "read status register" instruction
    uint8_t result = SPI2_transfer(0x00U);
    SPI2_cs_high();
    return result;
}

void w25q128_wait_busy(void) {
    while ((w25q128_read_status_reg1() & 0x01U) != 0U) {} // BUSY -> bit 0, active HIGH
}

void w25q128_write_enable(void) {
    SPI2_cs_low();
    (void)SPI2_transfer(0x06U); // 0x06 -> "write enable" instruction
    SPI2_cs_high();
}

void w25q128_read_data(uint32_t addr, uint8_t *buf, uint32_t len) {
    SPI2_cs_low();
    (void)SPI2_transfer(0x03U); // 0x03 -> "read data" instruction
    w25q128_send_addr24(addr);
    for (uint32_t i = 0; i < len; ++i) {
        buf[i] = SPI2_transfer(0x00U);
    }
    SPI2_cs_high();
}

void w25q128_sector_erase_4k(uint32_t addr) {
    w25q128_write_enable();
    SPI2_cs_low();
    (void)SPI2_transfer(0x20U); // 0x20 -> "sector erase" instruction
    w25q128_send_addr24(addr);
    SPI2_cs_high();
    w25q128_wait_busy();
}

void w25q128_page_program(uint32_t addr, const uint8_t *data, uint16_t len) {
    if ((len > 0U) && (len < 257U) && (((addr & 0xFFU) + len) < (257U))) {
        w25q128_write_enable();
        SPI2_cs_low();
        (void)SPI2_transfer(0x02U); // 0x02 -> "page program" instruction
        w25q128_send_addr24(addr);
        for (uint16_t i = 0; i < len; ++i) {
            (void)SPI2_transfer((uint8_t)(data[i]));
        }
        SPI2_cs_high();
        w25q128_wait_busy();
    }
}
