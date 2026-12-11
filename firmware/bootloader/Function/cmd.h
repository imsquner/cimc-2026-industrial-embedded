#ifndef __CMD_H__
#define __CMD_H__

#include <stdint.h>

#define BOOT_DEV_ID              0x0001u
#define BOOT_PARAM_ADDR          0x08010000u
#define BOOT_PARAM_SIZE          0x00001000u
#define BOOT_APP_ADDR            0x08011000u
#define BOOT_APP_SIZE            0x00020000u
#define BOOT_BACKUP_ADDR         0x08031000u
#define BOOT_BACKUP_SIZE         0x00020000u
#define BOOT_DOWNLOAD_ADDR       0x08060000u
#define BOOT_DOWNLOAD_SIZE       0x00020000u

int  cmd_dispatch(const char *ascii);
void cmd_heartbeat(void);

int  boot_app_is_valid(uint32_t app_addr);
void boot_jump_app(uint32_t app_addr);
void boot_feed_watchdog(void);
void boot_param_init(void);
int  boot_upgrade_requested(void);
void boot_param_clear_upgrade_request(void);
int  boot_download_is_ready(void);
int  boot_restore_backup(void);
int  boot_ota_is_active(void);
int  boot_ota_text_should_stop(void);

#endif
