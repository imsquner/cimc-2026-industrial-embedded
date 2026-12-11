#include "HeaderFiles.h"

static void boot_print(const char *s)
{
    rs485_send((const uint8_t *)s, (uint16_t)strlen(s));
}

static void boot_poll_rs485(void)
{
    boot_feed_watchdog();

    if (rs485_frame_ready) {
        char frame[257];
        uint16_t len = rs485_rx_len;

        if (len > 256u) len = 256u;
        memcpy(frame, rs485_rx_buf, len);
        frame[len] = '\0';

        rs485_rx_len = 0;
        rs485_frame_ready = 0;
        cmd_dispatch(frame);
    }
}

static void boot_ui_init(void)
{
    uint8_t led_off[2] = {0u, 0u};

    led_init();
    OLED_Init();
    OLED_ShowString(0, 0, (u8 *)"2026580972      ", 16);
    OLED_ShowString(0, 16, (u8 *)"Bootloader      ", 16);
    OLED_Refresh();
    ledDisp(led_off);
}

static void boot_wait_ms(uint32_t ms)
{
    uint64_t start = getSysRunTime();

    while ((uint32_t)(getSysRunTime() - start) < ms) {
        boot_feed_watchdog();
        boot_poll_rs485();
    }
}

static void boot_start_window(uint32_t ms)
{
    uint64_t start = getSysRunTime();

    while ((uint32_t)(getSysRunTime() - start) < ms) {
        boot_wait_ms(20u);
        if (boot_ota_text_should_stop()) return;
    }
}

int main(void)
{
    uint8_t upgrade_req;

    systick_config();
    rs485_init();
    boot_param_init();
    upgrade_req = (uint8_t)boot_upgrade_requested();

    boot_ui_init();

    if (upgrade_req) {
        boot_print("using command to interrupt start Application\r\n");
        boot_print("wait for start Application(10s)......\r\n");
        boot_param_clear_upgrade_request();
        boot_start_window(10000u);
    } else {
        boot_start_window(5000u);
    }

    if (!boot_ota_is_active() && !boot_download_is_ready()) {
        if (!boot_app_is_valid(BOOT_APP_ADDR)) {
            (void)boot_restore_backup();
        }
        if (boot_app_is_valid(BOOT_APP_ADDR)) {
            boot_jump_app(BOOT_APP_ADDR);
        }
    }

    while (1) {
        boot_feed_watchdog();
        boot_poll_rs485();
    }
}
