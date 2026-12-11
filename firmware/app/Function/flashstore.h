#ifndef __FLASHSTORE_H__
#define __FLASHSTORE_H__

#include <stdint.h>
#include "datarecord.h"

/* 外部Flash记录区 */

#define FLASH_ADDR_SAMPLE  0x001000
#define FLASH_ADDR_OVER    0x002000
#define FLASH_ADDR_LOG     0x003000

int flash_save_samples(void);
int flash_save_overs(void);
int flash_save_logs(void);

int flash_append_sample(const sample_rec_t *rec);
int flash_append_over(const over_rec_t *rec);
int flash_append_log(const log_rec_t *rec);

int flash_read_last_samples(sample_rec_t *buf, int n);

#endif
