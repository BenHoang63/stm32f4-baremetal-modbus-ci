#include "lsm6ds3.h"
#include "spi.h"
#include <stdint.h>

uint8_t lsm6ds3_read_reg(uint8_t reg_addr) {
    uint8_t txbyte = (uint8_t)(reg_addr | 0x80U); // 0x80 -> MSB set to 1 (read)
    uint8_t rxbyte;

    SPI1_cs_low();
    (void)SPI1_transfer(txbyte);
    rxbyte = SPI1_transfer(0x00U);
    SPI1_cs_high();

    return rxbyte;
}

uint8_t lsm6ds3_read_whoami(void) {
    return lsm6ds3_read_reg(LSM6DS3_REG_WHOAMI);
}


void lsm6ds3_write_reg(uint8_t reg_addr, uint8_t value) {
    uint8_t txbyte = (uint8_t)(reg_addr & ~0x80U); // ~0x80 -> MSB set to 0 (write)

    SPI1_cs_low();
    (void)SPI1_transfer(txbyte);
    (void)SPI1_transfer(value);
    SPI1_cs_high();
}

void lsm6ds3_read_regs(uint8_t start_addr, uint8_t *buffer, uint8_t length) {
    uint8_t txbyte = (uint8_t)(start_addr | 0x80U);

    SPI1_cs_low();
    (void)SPI1_transfer(txbyte);
    for (uint16_t i = 0; i < length; ++i) {
        // IF_INC in CTRL3_C register allows us to read multiple registers sequentially 
        buffer[i] = SPI1_transfer(0x00U);
    }
    SPI1_cs_high();
}

void lsm6ds3_init(void) {
    lsm6ds3_write_reg(LSM6DS3_REG_CTRL1_XL, 0b01000000);  // ODR 104Hz, FS 2g
    lsm6ds3_write_reg(LSM6DS3_REG_CTRL2_G,  0b01000000);  // ODR 104Hz, FS 250dps
    lsm6ds3_write_reg(LSM6DS3_REG_CTRL3_C,  0b01000100);  // IF_INC, BDU
}

static int16_t combine_bytes(uint8_t lsb, uint8_t msb) {
    uint16_t raw = (uint16_t)((((uint16_t)msb) << 8U) | (uint16_t)lsb);
    return (int16_t)raw;
}

void lsm6ds3_read_accel(lsm6ds3_vec3_t *out) {
    uint8_t buffer[6U];
    lsm6ds3_read_regs(LSM6DS3_REG_OUTX_L_XL, buffer, 6U);
    out->x = combine_bytes(buffer[0U], buffer[1U]);
    out->y = combine_bytes(buffer[2U], buffer[3U]);
    out->z = combine_bytes(buffer[4U], buffer[5U]);
}

void lsm6ds3_read_gyro(lsm6ds3_vec3_t *out) {
    uint8_t buffer[6U];
    lsm6ds3_read_regs(LSM6DS3_REG_OUTX_L_G, buffer, 6U);
    out->x = combine_bytes(buffer[0U], buffer[1U]);
    out->y = combine_bytes(buffer[2U], buffer[3U]);
    out->z = combine_bytes(buffer[4U], buffer[5U]);
}

