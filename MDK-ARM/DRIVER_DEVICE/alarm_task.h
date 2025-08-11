/* File: alarm_task.h */
#ifndef __ALARM_TASK_H__
#define __ALARM_TASK_H__

#include "stdbool.h"
// 报警阈值定义（可根据实际情况调整）
#define TEMP_UPPER_LIMIT     40.0f    // 温度报警阈值
#define HUMI_UPPER_LIMIT     80       // 湿度报警阈值
#define HEART_RATE_LOWER     45       // 心率下限
#define HEART_RATE_UPPER     150      // 心率上限
#define SPO2_LOWER_LIMIT     90.0f    // 血氧下限
#define LIGHT_UPPER_LIMIT    15000    // 光照上限
#define LIGHT_LOWER_LIMIT    5      // 光照下限
#define BODY_TEMP_LIMIT      38.0f    // 体温报警阈值

typedef struct{
bool temp_is_alarm;
bool humi_is_alarm;
bool hr__is_alarm;
bool spo2_is_alarm;
bool light_is_alarm;
bool bodytemp_is_alarm;
bool co_is_alarm;
}Alarm_state;

extern Alarm_state alarm_state;

void Alarm_Task();

#endif /* __ALARM_TASK_H__ */