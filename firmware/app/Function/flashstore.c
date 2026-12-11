#include "HeaderFiles.h"

/* 外部Flash保存记录 */
int flash_save_samples(void)
{
    spi_flash_sector_erase(FLASH_ADDR_SAMPLE);
    spi_flash_buffer_write((uint8_t*)&sample_rb, FLASH_ADDR_SAMPLE, sizeof(sample_rb_t));
    return 0;
}

int flash_save_overs(void)
{
    spi_flash_sector_erase(FLASH_ADDR_OVER);
    spi_flash_buffer_write((uint8_t*)&over_rb, FLASH_ADDR_OVER, sizeof(over_rb_t));
    return 0;
}

int flash_save_logs(void)
{
    spi_flash_sector_erase(FLASH_ADDR_LOG);
    spi_flash_buffer_write((uint8_t*)&log_rb, FLASH_ADDR_LOG, sizeof(log_rb_t));
    return 0;
}

int flash_append_sample(const sample_rec_t *rec) { return flash_save_samples(); }
int flash_append_over(const over_rec_t *rec)     { return flash_save_overs(); }
int flash_append_log(const log_rec_t *rec)       { return flash_save_logs(); }


/* 读取最近采样 */
int flash_read_last_samples(sample_rec_t *buf, int n)
{
    sample_rb_t temp_rb;
    spi_flash_buffer_read((uint8_t*)&temp_rb, FLASH_ADDR_SAMPLE, sizeof(sample_rb_t));
    return sample_rb_get_last(&temp_rb, buf, n);
}
