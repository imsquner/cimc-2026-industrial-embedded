#ifndef __BOOTLOADER_H
#define __BOOTLOADER_H

#include <stdint.h>
#include "BootConfig.h"

/* BootºÍIAP½Ó¿Ú */

typedef enum {
    BOOT_MODE_UNKNOWN = 0,
    BOOT_MODE_APP,
    BOOT_MODE_BOOTLOADER
} boot_mode_t;

typedef struct {
    boot_mode_t mode;
    int appValid;
} bootloader_t;

void bootloader_init(bootloader_t *ctx);
void bootloader_check_mode(bootloader_t *ctx);
boot_mode_t bootloader_get_mode(const bootloader_t *ctx);
const char* boot_mode_to_str(boot_mode_t mode);

int boot_cmd_query(const bootloader_t *ctx, char *outStr, int outLen);
int boot_cmd_run_app(bootloader_t *ctx, char *outStr, int outLen);
int boot_cmd_reset(bootloader_t *ctx, char *outStr, int outLen);

uint32_t crc32_calc(const uint8_t *data, uint32_t len);
extern const uint32_t crc32_tab[256];
void iap_load_app(uint32_t app_addr);
void mcu_software_reset(void);
int  bootloader_check_update(void);

extern int  boot_key_is_pressed(void);

#endif
