#ifndef __SCHEDULER_H__
#define __SCHEDULER_H__

#include <stdint.h>

/* ÂÖÑ¯ÈÎÎñ±í */

#define SCHED_MAX_TASKS 8

typedef struct {
    void (*func)(void);
    uint32_t period_ms;
    uint32_t last_run;
} sched_task_t;

void sched_init(void);
void sched_add(sched_task_t *task, void (*func)(void), uint32_t period_ms);
void sched_run(void);

#endif
