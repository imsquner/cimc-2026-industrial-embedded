#include "HeaderFiles.h"

/* ²Á³ýÉÈÇø */
void rom_erase_sector(uint32_t sector_number)
{
    boot_feed_watchdog();
    fmc_unlock();
    fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_OPERR | FMC_FLAG_WPERR |
                   FMC_FLAG_PGMERR | FMC_FLAG_PGSERR);
    fmc_sector_erase(sector_number);
    fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_OPERR | FMC_FLAG_WPERR |
                   FMC_FLAG_PGMERR | FMC_FLAG_PGSERR);
    fmc_lock();
    boot_feed_watchdog();
}

/* ²Á³ýÒ³ */
void rom_erase_page(uint32_t page_addr)
{
    boot_feed_watchdog();
    fmc_unlock();
    fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_OPERR | FMC_FLAG_WPERR |
                   FMC_FLAG_PGMERR | FMC_FLAG_PGSERR);
    fmc_page_erase(page_addr);
    fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_OPERR | FMC_FLAG_WPERR |
                   FMC_FLAG_PGMERR | FMC_FLAG_PGSERR);
    fmc_lock();
    boot_feed_watchdog();
}

/* ²Á³ýµØÖ··¶Î§ */
void rom_erase_addr_range(uint32_t start_addr, uint32_t end_addr)
{
    static const uint32_t sector_start[] = {
        0x08000000, 0x08004000, 0x08008000, 0x0800C000,
        0x08010000, 0x08020000, 0x08040000, 0x08060000,
        0x08080000
    };
    static const uint32_t sector_number[] = {
        CTL_SECTOR_NUMBER_0, CTL_SECTOR_NUMBER_1,
        CTL_SECTOR_NUMBER_2, CTL_SECTOR_NUMBER_3,
        CTL_SECTOR_NUMBER_4, CTL_SECTOR_NUMBER_5,
        CTL_SECTOR_NUMBER_6, CTL_SECTOR_NUMBER_7
    };

    uint32_t s = start_addr;
    uint32_t e = end_addr;
    int i = 0;

    for (i = 0; i < 8; i++) {
        if (sector_start[i + 1] <= s) continue;
        if (sector_start[i] >= e) break;
        rom_erase_sector(sector_number[i]);
    }
}

/* Ð´°ë×Ö */
void rom_write_halfword(uint32_t addr, uint16_t data)
{
    fmc_unlock();
    fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_OPERR | FMC_FLAG_WPERR |
                   FMC_FLAG_PGMERR | FMC_FLAG_PGSERR);
    fmc_halfword_program(addr, data);
    fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_OPERR | FMC_FLAG_WPERR |
                   FMC_FLAG_PGMERR | FMC_FLAG_PGSERR);
    fmc_lock();
}

/* Ð´×Ö */
void rom_write_word(uint32_t addr, uint32_t data)
{
    fmc_unlock();
    fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_OPERR | FMC_FLAG_WPERR |
                   FMC_FLAG_PGMERR | FMC_FLAG_PGSERR);
    fmc_word_program(addr, data);
    fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_OPERR | FMC_FLAG_WPERR |
                   FMC_FLAG_PGMERR | FMC_FLAG_PGSERR);
    fmc_lock();
}

/* Ð´×Ö½ÚÊý¾Ý */
void rom_write_bytes(uint32_t addr, const uint8_t *data, uint32_t len)
{
    uint32_t i = 0;

    while (i + 1 < len) {
        uint16_t hw = ((uint16_t)data[i + 1] << 8) | data[i];
        if ((i & 0xFFu) == 0u) {
            boot_feed_watchdog();
        }
        rom_write_halfword(addr + i, hw);
        i += 2;
    }

    if (i < len) {
        fmc_unlock();
        fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_OPERR | FMC_FLAG_WPERR |
                       FMC_FLAG_PGMERR | FMC_FLAG_PGSERR);
        fmc_byte_program(addr + i, data[i]);
        fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_OPERR | FMC_FLAG_WPERR |
                       FMC_FLAG_PGMERR | FMC_FLAG_PGSERR);
        fmc_lock();
    }
}

/* Ð´°ë×ÖÊý×é */
void rom_write_halfwords(uint32_t addr, const uint16_t *data, uint32_t count)
{
    uint32_t i;
    for (i = 0; i < count; i++) {
        if ((i & 0x7Fu) == 0u) {
            boot_feed_watchdog();
        }
        rom_write_halfword(addr + i * 2, data[i]);
    }
}

/* ¶Á°ë×Ö */
uint16_t rom_read_halfword(uint32_t addr)
{
    return *(volatile uint16_t *)addr;
}

/* ¶Á×Ö */
uint32_t rom_read_word(uint32_t addr)
{
    return *(volatile uint32_t *)addr;
}

/* ¶Á×Ö½ÚÊý¾Ý */
void rom_read_bytes(uint32_t addr, uint8_t *buf, uint32_t len)
{
    uint32_t i;
    for (i = 0; i < len; i++) {
        if ((i & 0xFFu) == 0u) {
            boot_feed_watchdog();
        }
        buf[i] = *(volatile uint8_t *)(addr + i);
    }
}
