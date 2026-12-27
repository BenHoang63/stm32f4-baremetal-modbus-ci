#ifndef LSM6DS3_H
#define LSM6DS3_H

#include <stdint.h>

#define LSM6DS3_REG_WHOAMI 0x0FU
#define LSM6DS3_WHOAMI 0x69U

#define LSM6DS3_REG_CTRL1_XL 0x10
#define LSM6DS3_REG_CTRL2_G 0x11
#define LSM6DS3_REG_CTRL3_C 0x12
#define LSM6DS3_REG_OUTX_L_G 0x22
#define LSM6DS3_REG_OUTX_L_XL 0x28

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} lsm6ds3_vec3_t;

/*
    Read a single byte from the LSM6DS3 at the specified register address.
    @param reg_addr: The address of the register to read from.
    @return The value read from the register.
*/
uint8_t lsm6ds3_read_reg(uint8_t reg_addr);

/*
    Read the whoami register from the LSM6DS3.
    @return The value read from the whoami register.
*/
uint8_t lsm6ds3_read_whoami(void);


void lsm6ds3_write_reg(uint8_t reg_addr, uint8_t value);
void lsm6ds3_read_regs(uint8_t start_addr, uint8_t *buffer, uint8_t length);

void lsm6ds3_init(void);
void lsm6ds3_read_accel(lsm6ds3_vec3_t *out);
void lsm6ds3_read_gyro(lsm6ds3_vec3_t *out);

#endif
