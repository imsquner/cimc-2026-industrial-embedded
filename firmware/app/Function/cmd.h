#ifndef __CMD_H__
#define __CMD_H__

void cmd_init(void);
void cmd_dispatch(const char *ascii);
void cmd_heartbeat(void);
void cmd_report_send(void);
void alarm_add(int ch, float threshold, float actual);
extern uint8_t  auto_report;
extern uint32_t report_interval;
extern uint8_t  alarm_mode;

#endif
