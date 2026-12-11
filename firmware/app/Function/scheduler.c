#include "HeaderFiles.h"

/* 简单轮询调度 */

static sched_task_t *task_table[SCHED_MAX_TASKS];
static int task_count = 0;

void sched_init(void)
{
    task_count = 0;
}

/* 添加任务 */
void sched_add(sched_task_t *task, void (*func)(void), uint32_t period_ms)
{
    if (task_count >= SCHED_MAX_TASKS) return;

    task->func      = func;
    task->period_ms = period_ms;
    task->last_run  = 0;
    task_table[task_count++] = task;
}

/* 执行到期任务 */
void sched_run(void)
{
    uint32_t now = (uint32_t)getSysRunTime();

    for (int i = 0; i < task_count; i++) {
        sched_task_t *t = task_table[i];
        if (now - t->last_run >= t->period_ms) {
            t->last_run = now;
            t->func();
        }
    }
}
