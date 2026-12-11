#include "HeaderFiles.h"

/* 采样记录 */
void sample_rb_init(sample_rb_t *rb)
{
    rb->head = 0;
    rb->count = 0;
    memset(rb->buffer, 0, sizeof(rb->buffer));
}

void sample_rb_add(sample_rb_t *rb, const sample_rec_t *rec)
{
    memcpy(&rb->buffer[rb->head], rec, sizeof(sample_rec_t));
    rb->head = (rb->head + 1) % SAMPLE_BUF_CNT;
    if (rb->count < SAMPLE_BUF_CNT) rb->count++;
}

int sample_rb_get_last(const sample_rb_t *rb, sample_rec_t *out, int n)
{
    int actual = (n < rb->count) ? n : rb->count;
    if (actual <= 0) return 0;

    int start = (rb->count < SAMPLE_BUF_CNT) ? 0 : rb->head;

    for (int i = 0; i < actual; i++) {
        int idx = (start + i) % SAMPLE_BUF_CNT;
        memcpy(&out[i], &rb->buffer[idx], sizeof(sample_rec_t));
    }
    return actual;
}

/* 超限记录 */
void over_rb_init(over_rb_t *rb)
{
    rb->head = 0;
    rb->count = 0;
    memset(rb->buffer, 0, sizeof(rb->buffer));
}

void over_rb_add(over_rb_t *rb, const over_rec_t *rec)
{
    memcpy(&rb->buffer[rb->head], rec, sizeof(over_rec_t));
    rb->head = (rb->head + 1) % OVER_BUF_CNT;
    if (rb->count < OVER_BUF_CNT) rb->count++;
}

int over_rb_get_last(const over_rb_t *rb, over_rec_t *out, int n)
{
    int actual = (n < rb->count) ? n : rb->count;
    if (actual <= 0) return 0;

    int start = (rb->count < OVER_BUF_CNT) ? 0 : rb->head;

    for (int i = 0; i < actual; i++) {
        int idx = (start + i) % OVER_BUF_CNT;
        memcpy(&out[i], &rb->buffer[idx], sizeof(over_rec_t));
    }
    return actual;
}

/* 日志记录 */
void log_rb_init(log_rb_t *rb)
{
    rb->head = 0;
    rb->count = 0;
    memset(rb->buffer, 0, sizeof(rb->buffer));
}

void log_rb_add(log_rb_t *rb, const log_rec_t *rec)
{
    memcpy(&rb->buffer[rb->head], rec, sizeof(log_rec_t));
    rb->head = (rb->head + 1) % LOG_BUF_CNT;
    if (rb->count < LOG_BUF_CNT) rb->count++;
}

int log_rb_get_last(const log_rb_t *rb, log_rec_t *out, int n)
{
    int actual = (n < rb->count) ? n : rb->count;
    if (actual <= 0) return 0;

    int start = (rb->count < LOG_BUF_CNT) ? 0 : rb->head;

    for (int i = 0; i < actual; i++) {
        int idx = (start + i) % LOG_BUF_CNT;
        memcpy(&out[i], &rb->buffer[idx], sizeof(log_rec_t));
    }
    return actual;
}

/* 串口查询输出 */
int cmd_sample_read(const sample_rb_t *rb, char *outStr, int outLen)
{
    sample_rec_t buf[SAMPLE_BUF_CNT];
    int count = sample_rb_get_last(rb, buf, SAMPLE_BUF_CNT);

    int pos = 0;
    pos += snprintf(outStr + pos, outLen - pos,
        "=== Sample Data (last %d) ===\r\n", count);
    for (int i = 0; i < count; i++) {
        pos += snprintf(outStr + pos, outLen - pos,
            "[%d] %s ch0=%.2fV ratio=%.1f cycle=%ds Temp=%.1fC\r\n",
            i, buf[i].datetime, buf[i].ch0V, buf[i].ratio,
            buf[i].sampleCycle, buf[i].temperature);
    }
    return 0;
}

int cmd_over_read(const over_rb_t *rb, char *outStr, int outLen)
{
    over_rec_t buf[OVER_BUF_CNT];
    int count = over_rb_get_last(rb, buf, OVER_BUF_CNT);

    int pos = 0;
    pos += snprintf(outStr + pos, outLen - pos,
        "=== OverLimit Data (last %d) ===\r\n", count);
    for (int i = 0; i < count; i++) {
        pos += snprintf(outStr + pos, outLen - pos,
            "[%d] %s ch0=%.2fV limit=%.2f\r\n",
            i, buf[i].datetime, buf[i].ch0V, buf[i].limit);
    }
    return 0;
}

int cmd_log_read(const log_rb_t *rb, char *outStr, int outLen)
{
    static log_rec_t buf[LOG_BUF_CNT];
    int count = log_rb_get_last(rb, buf, LOG_BUF_CNT);

    int pos = 0;
    pos += snprintf(outStr + pos, outLen - pos,
        "=== Operation Log (last %d) ===\r\n", count);
    for (int i = 0; i < count; i++) {
        pos += snprintf(outStr + pos, outLen - pos,
            "[%d] %s %s\r\n", i, buf[i].datetime, buf[i].operation);
    }
    return 0;
}
