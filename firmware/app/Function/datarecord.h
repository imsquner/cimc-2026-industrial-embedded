#ifndef __DATARECORD_H
#define __DATARECORD_H

#include <stdint.h>

/* 采样、超限和日志记录 */

typedef struct {
    char datetime[20];
    float ch0V;
    float temperature;   /* Pt100温度, -999无效 */
    float ratio;
    uint8_t sampleCycle;
} sample_rec_t;

#define SAMPLE_BUF_CNT 10

typedef struct {
    char datetime[20];
    float ch0V;
    float limit;
} over_rec_t;

#define OVER_BUF_CNT 10

typedef struct {
    char datetime[20];
    char operation[40];
} log_rec_t;

#define LOG_BUF_CNT 20

typedef struct {
    sample_rec_t buffer[SAMPLE_BUF_CNT];
    int head;
    int count;
} sample_rb_t;

typedef struct {
    over_rec_t buffer[OVER_BUF_CNT];
    int head;
    int count;
} over_rb_t;

typedef struct {
    log_rec_t buffer[LOG_BUF_CNT];
    int head;
    int count;
} log_rb_t;

void sample_rb_init(sample_rb_t *rb);
void sample_rb_add(sample_rb_t *rb, const sample_rec_t *rec);
int  sample_rb_get_last(const sample_rb_t *rb, sample_rec_t *out, int n);

void over_rb_init(over_rb_t *rb);
void over_rb_add(over_rb_t *rb, const over_rec_t *rec);
int  over_rb_get_last(const over_rb_t *rb, over_rec_t *out, int n);

void log_rb_init(log_rb_t *rb);
void log_rb_add(log_rb_t *rb, const log_rec_t *rec);
int  log_rb_get_last(const log_rb_t *rb, log_rec_t *out, int n);

int cmd_sample_read(const sample_rb_t *rb, char *outStr, int outLen);
int cmd_over_read(const over_rb_t *rb, char *outStr, int outLen);
int cmd_log_read(const log_rb_t *rb, char *outStr, int outLen);

#endif

