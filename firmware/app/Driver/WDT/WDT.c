/* 独立看门狗驱动 */

#include "WDT.h"

/* 配置 FWDGT：计数 4000，64 分频 */
void wdt_init(void)
{
    fwdgt_config(4000, FWDGT_PSC_DIV64);
    fwdgt_enable();
}

/* 喂狗，防止超时复位 */
void wdt_feed(void)
{
    fwdgt_counter_reload();
}
