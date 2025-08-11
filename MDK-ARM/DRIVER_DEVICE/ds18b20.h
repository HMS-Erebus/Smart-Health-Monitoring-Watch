/* ds18b20.h */
#ifndef __DS18B20_H
#define __DS18B20_H

#include "main.h"
#include "cmsis_os.h"

// 硬件配置
#define DS18B20_GPIO_PORT  GPIOG
#define DS18B20_GPIO_PIN   GPIO_PIN_9

// 全局变量
extern volatile float DS18B20_DATA;

// 函数声明
void DS18B20_Init(void);
void DS18B20_Task(void const *argument);
float DS18B20_GetTemp(void);
void DWT_Init(void);
void DS18B20_Reset(void);
 uint8_t DS18B20_Check(void);
#endif