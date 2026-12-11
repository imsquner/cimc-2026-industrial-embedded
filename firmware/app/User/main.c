#include "HeaderFiles.h"

#define APP_VECTOR_BASE 0x08011000u

int main(void)
{
    SCB->VTOR = APP_VECTOR_BASE;
    __DSB();
    __ISB();

    systemStartup();
    cmd_init();

    cmd_heartbeat();

    static sched_task_t t_display;
    static sched_task_t t_sample;
    static sched_task_t t_rs485;
    static sched_task_t t_wdt;

    sched_init();
    sched_add(&t_rs485,task_rs485,5);
    sched_add(&t_display,task_display,500);
    sched_add(&t_sample,task_sample,200);
    sched_add(&t_wdt,task_wdt,4000);

    while (1) {
        sched_run();
    }
}
