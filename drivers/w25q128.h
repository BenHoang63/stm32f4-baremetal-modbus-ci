#ifndef W25Q128_H
#define W25Q128_H
#include <stdint.h>

/**
 * Read JEDEC ID from W25Q128
 * 
 * @return uint32_t JEDEC ID
 */
uint32_t w25q128_read_jedec_id(void);


uint8_t  w25q128_read_status_reg1(void);
void     w25q128_wait_busy(void);
void     w25q128_write_enable(void);

void     w25q128_read_data(uint32_t addr, uint8_t *buf, uint32_t len);
void     w25q128_sector_erase_4k(uint32_t addr);
void     w25q128_page_program(uint32_t addr, const uint8_t *data, uint16_t len);

#endif /* W25Q128_H */
