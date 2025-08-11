#ifndef MQ7_H
#define MQ7_H

#include "stm32f4xx_hal.h"
#include "stdbool.h"

extern bool MQ7_ALARM;
void MQ7_Task_Run(void);
extern GPIO_PinState state;
#endif

