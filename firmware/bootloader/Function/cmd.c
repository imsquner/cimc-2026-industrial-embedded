#include "HeaderFiles.h"

#define BOOT_FRAME_RAW_MAX   (13u + 256u)
#define OTA_RECV_TIMEOUT_MS   3000u
#define OTA_FILE_MAGIC   0x3CC3A55Au
#define OTA_RAM_MAX   0x00018000u

#define BACKUP_HEAD_SIZE   0x0000F000u
#define BACKUP_TAIL_SIZE   0x00011000u
#define SECTOR6_BACKUP_ADDR 0x08040000u
#define BOOT_PARAM_INFO_MAGIC   0x43494D43u
#define BOOT_PARAM_OTA_MAGIC  0x4F544131u
#define BOOT_OTA_REQ_MAGIC    0xA55A0501u
#define BOOT_OTA_CLR_MAGIC    0xA55A0000u
#define BOOT_PARAM_REC_SIZE  0x00000010u

static uint32_t ota_size = 0;
static uint32_t ota_image_addr = BOOT_DOWNLOAD_ADDR;
static uint8_t ota_error = 0;
static uint8_t ota_active = 0;
static uint8_t boot_upgrade_req = 0;
static uint16_t boot_dev_id = BOOT_DEV_ID;
static uint8_t boot_baud_code = 0x13u;
static uint8_t ota_ram_buf[OTA_RAM_MAX];
static uint8_t param_shadow[BOOT_PARAM_SIZE];
static uint8_t flash_shadow[BACKUP_TAIL_SIZE];

/* 喂狗 */
void boot_feed_watchdog(void)
{
    FWDGT_CTL = FWDGT_KEY_RELOAD;
}

static uint32_t boot_baud_code_to_val(uint8_t code)
{
    switch (code) {
    case 0x11u: return 4800u;
    case 0x12u: return 9600u;
    case 0x14u: return 115200u;
    case 0x13u:
    default: return 19200u;
    }
}

/* 读参数 */
void boot_param_init(void)
{
    uint32_t addr;

    for (addr = BOOT_PARAM_ADDR; addr < BOOT_PARAM_ADDR + BOOT_PARAM_SIZE; addr += BOOT_PARAM_REC_SIZE) {
        uint32_t magic = rom_read_word(addr);
        uint32_t info_magic = rom_read_word(addr + 4u);
        uint32_t id = rom_read_word(addr + 8u);
        uint32_t baud = rom_read_word(addr + 12u);

        if (magic == 0xFFFFFFFFu) {
            break;
        }

        if (info_magic == BOOT_PARAM_INFO_MAGIC) {
            if (id > 0u && id <= 0xFFFEu) {
                boot_dev_id = (uint16_t)id;
            }
            if (baud >= 0x11u && baud <= 0x14u) {
                boot_baud_code = (uint8_t)baud;
            }
        } else if (info_magic == BOOT_PARAM_OTA_MAGIC) {
            if (id == BOOT_OTA_REQ_MAGIC) {
                boot_upgrade_req = 1u;
            } else if (id == BOOT_OTA_CLR_MAGIC) {
                boot_upgrade_req = 0u;
            }
        }
    }

    rs485_set_baud(boot_baud_code_to_val(boot_baud_code));
}

/* 发帧 */
int boot_upgrade_requested(void)
{
    return boot_upgrade_req ? 1 : 0;
}

void boot_param_clear_upgrade_request(void)
{
    uint32_t addr;

    if (!boot_upgrade_req) return;

    for (addr = BOOT_PARAM_ADDR; addr < BOOT_PARAM_ADDR + BOOT_PARAM_SIZE; addr += BOOT_PARAM_REC_SIZE) {
        if (rom_read_word(addr) == 0xFFFFFFFFu) {
            rom_write_word(addr, 0x5AA50001u);
            rom_write_word(addr + 4u, BOOT_PARAM_OTA_MAGIC);
            rom_write_word(addr + 8u, BOOT_OTA_CLR_MAGIC);
            rom_write_word(addr + 12u, 0u);
            break;
        }
    }

    boot_upgrade_req = 0u;
}
static void boot_send_frame(uint16_t id, uint8_t type, uint16_t cmd,
                            const uint8_t *content, uint8_t len)
{
    uint8_t raw[BOOT_FRAME_RAW_MAX];
    char ascii[BOOT_FRAME_RAW_MAX * 2u + 1u];
    uint16_t crc;
    uint32_t raw_len;

    raw[0] = (FRAME_START >> 8) & 0xFF;
    raw[1] = FRAME_START & 0xFF;
    raw[2] = (id >> 8) & 0xFF;
    raw[3] = id & 0xFF;
    raw[4] = type;
    raw[5] = (cmd >> 8) & 0xFF;
    raw[6] = cmd & 0xFF;
    raw[7] = len;
    raw[8] = FRAME_VER;

    if (len > 0u && content != NULL) {
        memcpy(&raw[9], content, len);
    }

    crc = frame_crc16(raw, 9 + len);
    raw[9 + len] = (crc >> 8) & 0xFF;
    raw[10 + len] = crc & 0xFF;
    raw[11 + len] = (FRAME_END >> 8) & 0xFF;
    raw[12 + len] = FRAME_END & 0xFF;

    raw_len = 13u + len;
    bytes_to_hex(raw, ascii, (int)raw_len);
    rs485_send((const uint8_t *)ascii, (uint16_t)(raw_len * 2u));
}

static void cmd_send_ok(uint16_t cmd)
{
    uint8_t ok = 0xFFu;
    boot_send_frame(boot_dev_id, FRAME_TYPE_RSP, cmd, &ok, 1u);
}

static void cmd_send_error(void)
{
    boot_send_frame(boot_dev_id, FRAME_TYPE_ERROR, CMD_ERROR_RSP, NULL, 0u);
}

static void cmd_send_ota_error(uint16_t cmd)
{
    boot_send_frame(boot_dev_id, FRAME_TYPE_ERROR, cmd, NULL, 0u);
}

void cmd_heartbeat(void)
{
    boot_send_frame(boot_dev_id, FRAME_TYPE_SPECIAL, CMD_HEARTBEAT, NULL, 0u);
}

/* App向量 */
static int is_valid_app_vector(uint32_t base)
{
    uint32_t sp = *(volatile uint32_t *)base;
    uint32_t pc = *(volatile uint32_t *)(base + 4u);

    if ((sp & 0x2FFE0000u) != 0x20000000u) return 0;
    if (pc < BOOT_APP_ADDR) return 0;
    if (pc >= (BOOT_APP_ADDR + BOOT_APP_SIZE)) return 0;
    if ((pc & 1u) == 0u) return 0;

    return 1;
}

int boot_app_is_valid(uint32_t app_addr)
{
    return is_valid_app_vector(app_addr);
}

/* 跳App */
void boot_jump_app(uint32_t app_addr)
{
    uint32_t sp;
    uint32_t pc;
    void (*app_entry)(void);
    uint32_t i;

    if (!boot_app_is_valid(app_addr)) return;

    sp = *(volatile uint32_t *)app_addr;
    pc = *(volatile uint32_t *)(app_addr + 4u);

    __disable_irq();

    SysTick->CTRL = 0u;
    SysTick->LOAD = 0u;
    SysTick->VAL = 0u;

    for (i = 0u; i < 8u; i++) {
        NVIC->ICER[i] = 0xFFFFFFFFu;
        NVIC->ICPR[i] = 0xFFFFFFFFu;
    }

    SCB->VTOR = app_addr;
    __DSB();
    __ISB();

    __set_MSP(sp);
    __DSB();
    __ISB();

    __enable_irq();
    app_entry = (void (*)(void))pc;
    app_entry();
}

/* 收固件前 */
static void ota_rx_disable_irq(void)
{
    usart_interrupt_disable(USART1, USART_INT_RBNE);
    usart_interrupt_disable(USART1, USART_INT_IDLE);

    while (RESET != usart_flag_get(USART1, USART_FLAG_RBNE)) {
        (void)usart_data_receive(USART1);
    }

    rs485_rx_len = 0u;
    rs485_frame_ready = 0u;
}

/* 收固件后 */
static void ota_rx_enable_irq(void)
{
    while (RESET != usart_flag_get(USART1, USART_FLAG_RBNE)) {
        (void)usart_data_receive(USART1);
    }

    rs485_rx_len = 0u;
    rs485_frame_ready = 0u;
    usart_interrupt_enable(USART1, USART_INT_RBNE);
    usart_interrupt_enable(USART1, USART_INT_IDLE);
}

/* 串口收1B */
static int ota_get_byte(uint8_t *out, uint32_t timeout_ms)
{
    uint64_t start = getSysRunTime();

    while ((uint32_t)(getSysRunTime() - start) < timeout_ms) {
        boot_feed_watchdog();
        if (RESET != usart_flag_get(USART1, USART_FLAG_RBNE)) {
            *out = (uint8_t)usart_data_receive(USART1);
            return 1;
        }
    }

    return 0;
}

/* Flash拷贝 */
static void copy_flash(uint32_t src, uint32_t dst, uint32_t size)
{
    uint8_t buf[256];
    uint32_t left = size;

    while (left > 0u) {
        uint32_t n = (left > sizeof(buf)) ? sizeof(buf) : left;
        boot_feed_watchdog();
        rom_read_bytes(src, buf, n);
        rom_write_bytes(dst, buf, n);
        src += n;
        dst += n;
        left -= n;
    }
}

static void copy_flash_clamped(uint32_t src, uint32_t dst, uint32_t size)
{
    if (size > 0u) {
        copy_flash(src, dst, size);
    }
}

/* 擦下载区 */
static void erase_download_area(void)
{
    boot_feed_watchdog();
    rom_erase_sector(CTL_SECTOR_NUMBER_7);
}

/* 擦App区 */
static void erase_app_area_preserve_param_and_backup_head(void)
{
    boot_feed_watchdog();
    rom_read_bytes(BOOT_PARAM_ADDR, param_shadow, BOOT_PARAM_SIZE);
    rom_read_bytes(BOOT_BACKUP_ADDR, flash_shadow, BACKUP_HEAD_SIZE);

    boot_feed_watchdog();
    rom_erase_sector(CTL_SECTOR_NUMBER_4);
    boot_feed_watchdog();
    rom_erase_sector(CTL_SECTOR_NUMBER_5);

    boot_feed_watchdog();
    rom_write_bytes(BOOT_PARAM_ADDR, param_shadow, BOOT_PARAM_SIZE);
    rom_write_bytes(BOOT_BACKUP_ADDR, flash_shadow, BACKUP_HEAD_SIZE);
}

/* 更新备份 */
static void update_backup_from_app(uint32_t size)
{
    uint32_t head_size;
    uint32_t tail_size;

    if (size == 0u || size > BOOT_APP_SIZE) return;

    boot_feed_watchdog();
    rom_read_bytes(BOOT_APP_ADDR + BACKUP_HEAD_SIZE, flash_shadow, BACKUP_TAIL_SIZE);
    boot_feed_watchdog();
    rom_erase_sector(CTL_SECTOR_NUMBER_5);
    boot_feed_watchdog();
    rom_write_bytes(BOOT_APP_ADDR + BACKUP_HEAD_SIZE, flash_shadow, BACKUP_TAIL_SIZE);

    head_size = (size > BACKUP_HEAD_SIZE) ? BACKUP_HEAD_SIZE : size;
    copy_flash_clamped(BOOT_APP_ADDR, BOOT_BACKUP_ADDR, head_size);

    if (size <= BACKUP_HEAD_SIZE) {
        tail_size = 0u;
    } else {
        tail_size = size - BACKUP_HEAD_SIZE;
    }
    if (tail_size > BACKUP_TAIL_SIZE) {
        tail_size = BACKUP_TAIL_SIZE;
    }

    boot_feed_watchdog();
    rom_erase_sector(CTL_SECTOR_NUMBER_6);
    copy_flash_clamped(BOOT_APP_ADDR + BACKUP_HEAD_SIZE, SECTOR6_BACKUP_ADDR, tail_size);
}

/* 恢复备份 */
int boot_restore_backup(void)
{
    if (!is_valid_app_vector(BOOT_BACKUP_ADDR)) return 0;

    boot_feed_watchdog();
    rom_read_bytes(BOOT_BACKUP_ADDR, flash_shadow, BACKUP_HEAD_SIZE);
    rom_read_bytes(BOOT_PARAM_ADDR, param_shadow, BOOT_PARAM_SIZE);

    boot_feed_watchdog();
    rom_erase_sector(CTL_SECTOR_NUMBER_4);
    boot_feed_watchdog();
    rom_erase_sector(CTL_SECTOR_NUMBER_5);

    boot_feed_watchdog();
    rom_write_bytes(BOOT_PARAM_ADDR, param_shadow, BOOT_PARAM_SIZE);
    rom_write_bytes(BOOT_APP_ADDR, flash_shadow, BACKUP_HEAD_SIZE);
    rom_write_bytes(BOOT_BACKUP_ADDR, flash_shadow, BACKUP_HEAD_SIZE);

    boot_feed_watchdog();
    copy_flash(SECTOR6_BACKUP_ADDR, BOOT_APP_ADDR + BACKUP_HEAD_SIZE, BACKUP_TAIL_SIZE);

    return boot_app_is_valid(BOOT_APP_ADDR);
}

int boot_download_is_ready(void)
{
    return (ota_size > 0u && ota_error == 0u) ? 1 : 0;
}

int boot_ota_is_active(void)
{
    return ota_active ? 1 : 0;
}

int boot_ota_text_should_stop(void)
{
    return ota_active ? 1 : 0;
}

/* OTA收包 */
static void cmd_ota_prepare(void)
{
    uint32_t total = 0u;
    uint8_t byte = 0u;
    uint8_t overflow = 0u;

    ota_size = 0u;
    ota_image_addr = BOOT_DOWNLOAD_ADDR;
    ota_error = 0u;
    ota_active = 1u;

    ota_rx_disable_irq();
    while (ota_get_byte(&byte, OTA_RECV_TIMEOUT_MS)) {
        if (total < OTA_RAM_MAX) {
            ota_ram_buf[total] = byte;
        } else {
            overflow = 1u;
        }
        total++;
    }

    ota_rx_enable_irq();

    if (total == 0u || overflow != 0u || total > OTA_RAM_MAX) {
        ota_error = 1u;
        ota_size = 0u;
        cmd_send_ota_error(0x0502u);
        return;
    }

    erase_download_area();
    rom_write_bytes(BOOT_DOWNLOAD_ADDR, ota_ram_buf, total);

    if (rom_read_word(BOOT_DOWNLOAD_ADDR) == OTA_FILE_MAGIC) {
        ota_image_addr = BOOT_DOWNLOAD_ADDR + 4u;
        ota_size = total - 4u;
    } else {
        ota_image_addr = BOOT_DOWNLOAD_ADDR;
        ota_size = total;
    }

    if (ota_size == 0u || !is_valid_app_vector(ota_image_addr)) {
        ota_error = 1u;
        cmd_send_ota_error(0x0502u);
        return;
    }

    cmd_send_ok(0x0502u);
}

/* 写入App */
static int copy_download_to_app(uint32_t src, uint32_t size)
{
    if (size == 0u || size > BOOT_APP_SIZE) return 0;
    if (!is_valid_app_vector(src)) return 0;

    erase_app_area_preserve_param_and_backup_head();
    copy_flash(src, BOOT_APP_ADDR, size);

    if (!boot_app_is_valid(BOOT_APP_ADDR)) return 0;

    update_backup_from_app(size);
    return 1;
}

/* OTA执行 */
static void cmd_ota_execute(void)
{
    if (ota_error != 0u || !copy_download_to_app(ota_image_addr, ota_size)) {
        cmd_send_ota_error(0x0503u);
        return;
    }

    cmd_send_ok(0x0503u);
    ota_size = 0u;
    delay_1ms(2000u);
    boot_jump_app(BOOT_APP_ADDR);
}

/* boot cmd */
int cmd_dispatch(const char *ascii)
{
    frame_t req;

    if (!frame_parse_ascii(ascii, &req)) {
        cmd_send_error();
        return -1;
    }

    if (req.id != 0xFFFFu && req.id != boot_dev_id) return 0;

    if (req.type == FRAME_TYPE_SPECIAL) {
        if (req.cmd == CMD_HEARTBEAT || req.cmd == CMD_BROADCAST) {
            cmd_heartbeat();
            return 1;
        }
        return 0;
    }

    if (req.type != FRAME_TYPE_CMD) return 0;

    switch (req.cmd) {
    case 0x0501u:
        ota_active = 1u;
        cmd_send_ok(0x0501u);
        return 1;
    case 0x0502u:
        cmd_ota_prepare();
        return 1;
    case 0x0503u:
        cmd_ota_execute();
        return 1;
    case CMD_HEARTBEAT:
    case CMD_BROADCAST:
        cmd_heartbeat();
        return 1;
    default:
        cmd_send_error();
        return -1;
    }
}
