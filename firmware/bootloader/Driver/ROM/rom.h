/* Æ¬ÄÚ Flash ¶ÁĞ´ */

#ifndef __ROM_H__
#define __ROM_H__

#include <stdint.h>

void rom_erase_sector(uint32_t sector_number);
void rom_erase_page(uint32_t page_addr);
void rom_erase_addr_range(uint32_t start_addr, uint32_t end_addr);

void rom_write_halfword(uint32_t addr, uint16_t data);
void rom_write_word(uint32_t addr, uint32_t data);
void rom_write_bytes(uint32_t addr, const uint8_t *data, uint32_t len);
void rom_write_halfwords(uint32_t addr, const uint16_t *data, uint32_t count);

uint16_t rom_read_halfword(uint32_t addr);
uint32_t rom_read_word(uint32_t addr);
void rom_read_bytes(uint32_t addr, uint8_t *buf, uint32_t len);

#endif
