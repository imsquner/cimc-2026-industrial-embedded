#ifndef __HEADERFILES_H__
#define __HEADERFILES_H__

#include "gd32f4xx.h"
#include "gd32f4xx_libopt.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>

/* Driver */
#include "LED.h"
#include "OLED.h"
#include "ADC.h"
#include "RTC.h"
#include "UART.h"
#include "SPI_FLASH.h"
#include "KEY.h"
#include "DAC.h"
#include "WDT.h"
#include "rs485.h"
#include "sensor.h"
#include "ad3344.h"
#include "rom.h"
#include "systick.h"
#include "modbus.h"

/* Protocol */
#include "frame.h"

/* Function  */
#include "datarecord.h"
#include "BootConfig.h"
#include "bootloader.h"
#include "flashstore.h"
#include "Implement.h"
#include "scheduler.h"
#include "task.h"
#include "cmd.h"
#include "sleep.h"

#endif
