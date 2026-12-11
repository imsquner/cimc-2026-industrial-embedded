#include "HeaderFiles.h"

/* App侧IAP */
static const uint32_t app_sectors[APP_SECTOR_COUNT] = {
    CTL_SECTOR_NUMBER_2,
    CTL_SECTOR_NUMBER_3,
    CTL_SECTOR_NUMBER_4,
    CTL_SECTOR_NUMBER_5
};

const uint32_t crc32_tab[256] = {
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA,
    0x076DC419, 0x706AF48F, 0xE963A535, 0x9E6495A3,
    0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988,
    0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91,
    0x1DB71064, 0x6AB020F2, 0xF3B97148, 0x84BE41DE,
    0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC,
    0x14015C4F, 0x63066CD9, 0xFA0F3D63, 0x8D080DF5,
    0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172,
    0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B,
    0x35B5A8FA, 0x42B2986C, 0xDBBBC9D6, 0xACBCF940,
    0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116,
    0x21B4F4B5, 0x56B3C423, 0xCFBA9599, 0xB8BDA50F,
    0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924,
    0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D,
    0x76DC4190, 0x01DB7106, 0x98D220BC, 0xEFD5102A,
    0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818,
    0x7F6A0DBB, 0x086D3D2D, 0x91646C97, 0xE6635C01,
    0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E,
    0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457,
    0x65B0D9C6, 0x12B7E950, 0x8BBEB8EA, 0xFCB9887C,
    0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2,
    0x4ADFA541, 0x3DD895D7, 0xA4D1C46D, 0xD3D6F4FB,
    0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0,
    0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9,
    0x5005713C, 0x270241AA, 0xBE0B1010, 0xC90C2086,
    0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4,
    0x59B33D17, 0x2EB40D81, 0xB7BD5C3B, 0xC0BA6CAD,
    0xEDB88320, 0x9B64C2B0, 0x02D6A18E, 0x74D3A618,
    0xEA6C3C42, 0x9D3A0CD4, 0x0453C76E, 0x7354F7F8,
    0xE3B8F369, 0x94BFC3FF, 0x0DF6A845, 0x7AF198D3,
    0xE433E070, 0x9334D0E6, 0x0A2D815C, 0x7D2AB1CA,
    0x3A20B83F, 0x4D2788A9, 0xD42E1913, 0xA3293985,
    0x3D8BAC26, 0x4A8C9CB0, 0xD385CD0A, 0xA482FD9C,
    0x34C2F00D, 0x43C5C09B, 0xDACB1021, 0xADCC20B7,
    0x3373AD14, 0x44749D82, 0xDD7DCC38, 0xAA7AACAE,
    0x7A0E4180, 0x0D097116, 0x943020AC, 0xE337103A,
    0x7D898599, 0x0A8EB50F, 0x9387E4B5, 0xE480EF23,
    0x744FACB2, 0x03489C24, 0x9A41CD9E, 0xED46FD08,
    0x73DC67AB, 0x04DB573D, 0x9DD20E87, 0xEAD52F11,
    0x67D926E4, 0x10DE1672, 0x89D747C8, 0xFED0775E,
    0x60B4F0FD, 0x17B3C06B, 0x8EBA91D1, 0xF9BDA047,
    0x69026DD6, 0x1E055D40, 0x870C4CFA, 0xF00B3D6C,
    0x6E4FB8CF, 0x1948C859, 0x804199E3, 0xF746A975,
    0x7B1F2C88, 0x0C181C1E, 0x95112DA4, 0xE2161D32,
    0x7C768891, 0x0B71B807, 0x9278E9BD, 0xE57FD92B,
    0x55C0D4BA, 0x22C7E42C, 0xBBCEB596, 0xCCC98500,
    0x52A510A3, 0x25A22035, 0xBCAB718F, 0xCBAC4119,
    0x2A8433EC, 0x5D83037A, 0xC48A52C0, 0xB38D6256,
    0x2DE9F7F5, 0x5AEEE763, 0xC3E7B6D9, 0xB4E0864F,
    0x241C38DE, 0x531B0848, 0xCA1259F2, 0xBD156964,
    0x23D8ECC7, 0x54DFDC51, 0xCDB78DEB, 0xBAB0BD7D,
    0x41D951EA, 0x36DE617C, 0xAFD730C6, 0xD8D00050,
    0x46BE45F3, 0x31B97565, 0xA8B024DF, 0xDFB71449,
    0x4F8023D8, 0x3887134E, 0xA18E62F4, 0xD6897362,
    0x48C7E6C1, 0x3FC0D657, 0xA6C987ED, 0xD1CEB77B,
    0x56C2B08E, 0x21C58018, 0xB8CCD1A2, 0xCFCBE134,
    0x51A5F497, 0x26A2C401, 0xBFAB95BB, 0xC8ACA52D,
    0x584BB3BC, 0x2F4C832A, 0xB645D290, 0xC142E206,
    0x5F2C77A5, 0x282B4733, 0xB1221689, 0xC625261F
};

/* CRC校验 */
uint32_t crc32_calc(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFF;
    uint32_t i;
    for (i = 0; i < len; i++) {
        crc = crc32_tab[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFF;
}

/* 跳转到App */
void iap_load_app(uint32_t app_addr)
{
    uint32_t sp = *(volatile uint32_t *)app_addr;
    uint32_t pc = *(volatile uint32_t *)(app_addr + 4);

    if ((sp & 0x2FFE0000) != 0x20000000) return;
    if (pc < 0x08000000 || pc > 0x08080000) return;

    uint32_t i;
    for (i = 0; i < 8; i++) {
        NVIC->ICER[i] = 0xFFFFFFFF;
        NVIC->ICPR[i] = 0xFFFFFFFF;
    }

    __disable_irq();
    __DSB();
    __ISB();

    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL = 0;

    SCB->VTOR = app_addr;
    __DSB();
    __ISB();

    __set_MSP(sp);
    __DSB();
    __ISB();

    void (*app_reset)(void) = (void (*)(void))pc;
    app_reset();
}

/* 软件复位 */
void mcu_software_reset(void)
{
    __set_FAULTMASK(1);
    NVIC_SystemReset();
}

/* 检查升级包 */
int bootloader_check_update(void)
{
    uint32_t i;

    uint32_t fw_magic = rom_read_word(DOWNLOAD_START);
    uint32_t fw_size  = rom_read_word(DOWNLOAD_START + 4);
    uint32_t fw_crc   = rom_read_word(DOWNLOAD_START + 8);

    if (fw_magic != BOOT_MAGIC) return 0;

    if (fw_size == 0 || fw_size > 0x20000) {
        rom_write_word(DOWNLOAD_START, 0);
        return -1;
    }

    uint32_t calc_crc = 0xFFFFFFFF;
    uint32_t bytes_left = fw_size;
    uint32_t addr = DOWNLOAD_START + 12;
    uint8_t buf[1024];

    while (bytes_left > 0) {
        uint32_t chunk = (bytes_left > sizeof(buf)) ? sizeof(buf) : bytes_left;
        rom_read_bytes(addr, buf, chunk);
        for (uint32_t j = 0; j < chunk; j++) {
            calc_crc = crc32_tab[(calc_crc ^ buf[j]) & 0xFF] ^ (calc_crc >> 8);
        }
        addr += chunk;
        bytes_left -= chunk;
    }
    calc_crc ^= 0xFFFFFFFF;

    if (calc_crc != fw_crc) return -1;

    for (i = 0; i < APP_SECTOR_COUNT; i++) {
        rom_erase_sector(app_sectors[i]);
    }

    uint32_t halfwords = fw_size / 2;
    if (fw_size % 2) halfwords++;

    uint32_t src = DOWNLOAD_START + 12;
    uint32_t dst = APP_START_ADDR;

    for (i = 0; i < halfwords; i++) {
        uint16_t hw = rom_read_halfword(src + i * 2);
        rom_write_halfword(dst + i * 2, hw);
    }

    bytes_left = fw_size;
    addr = APP_START_ADDR;
    uint32_t verify_crc = 0xFFFFFFFF;
    while (bytes_left > 0) {
        uint32_t chunk = (bytes_left > sizeof(buf)) ? sizeof(buf) : bytes_left;
        rom_read_bytes(addr, buf, chunk);
        for (uint32_t j = 0; j < chunk; j++) {
            verify_crc = crc32_tab[(verify_crc ^ buf[j]) & 0xFF] ^ (verify_crc >> 8);
        }
        addr += chunk;
        bytes_left -= chunk;
    }
    verify_crc ^= 0xFFFFFFFF;

    if (verify_crc != fw_crc) return -1;

    rom_write_word(DOWNLOAD_START, 0);

    return 1;
}

/* Boot命令直发字符串 */
static void boot_direct_print(const char *str)
{
    while (*str) {
        usart_data_transmit(USART0, (uint8_t)*str);
        while (RESET == usart_flag_get(USART0, USART_FLAG_TBE));
        str++;
    }
}

/* Boot状态初始化 */
void bootloader_init(bootloader_t *ctx)
{
    ctx->mode = BOOT_MODE_UNKNOWN;
    ctx->appValid = 1;
}

/* 判断启动模式 */
void bootloader_check_mode(bootloader_t *ctx)
{
    if (boot_key_is_pressed()) {
        ctx->mode = BOOT_MODE_BOOTLOADER;
    } else {
        ctx->mode = BOOT_MODE_APP;
    }
}

boot_mode_t bootloader_get_mode(const bootloader_t *ctx)
{
    return ctx->mode;
}

const char* boot_mode_to_str(boot_mode_t mode)
{
    switch (mode) {
        case BOOT_MODE_APP:         return "APP";
        case BOOT_MODE_BOOTLOADER:  return "Bootloader";
        default:                    return "Unknown";
    }
}

/* 查询Boot信息 */
int boot_cmd_query(const bootloader_t *ctx, char *outStr, int outLen)
{
    uint32_t magic = rom_read_word(DOWNLOAD_START);
    uint32_t fw_size = rom_read_word(DOWNLOAD_START + 4);

    snprintf(outStr, outLen,
        "BootMode:%s\r\n"
        "APP Status:Valid\r\n"
        "DL Magic:0x%08lX\r\n"
        "FW Size:%lu\r\n",
        boot_mode_to_str(ctx->mode),
        magic, fw_size);
    boot_direct_print(outStr);
    return 0;
}

/* 执行App跳转 */
int boot_cmd_run_app(bootloader_t *ctx, char *outStr, int outLen)
{
    if (!ctx->appValid) {
        snprintf(outStr, outLen, "APP Status:Invalid\r\nCannot jump");
        boot_direct_print(outStr);
        return -1;
    }
    ctx->mode = BOOT_MODE_APP;
    snprintf(outStr, outLen, "Jump to APP at 0x%08X\r\n", APP_START_ADDR);
    boot_direct_print(outStr);

    delay_1ms(100);
    iap_load_app(APP_START_ADDR);

    snprintf(outStr, outLen, "APP jump failed!\r\n");
    boot_direct_print(outStr);
    return -1;
}

/* 复位命令 */
int boot_cmd_reset(bootloader_t *ctx, char *outStr, int outLen)
{
    snprintf(outStr, outLen, "Resetting...\r\n");
    boot_direct_print(outStr);
    delay_1ms(100);
    mcu_software_reset();
    return 0;
}
