#ifndef __ADC_H
#define __ADC_H

#include "HeaderFiles.h"

void  adcPortInit(void);

float adcReadVoltage(void);
float adcReadChannel1(void);

#endif
