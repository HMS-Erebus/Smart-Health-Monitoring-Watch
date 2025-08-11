/* gsm.h */
#ifndef __GSM_H__
#define __GSM_H__

#include "stm32f4xx_hal.h"
#include "cmsis_os.h"

#define GSM_UART        &huart5
#define JSON_BUF_SIZE   512

typedef enum {
    GSM_OK,
    GSM_ERROR,
    GSM_TIMEOUT
} GSM_Status;

typedef struct {
    float temp;
    float humi;
    int hr;
    int spo2;
    int light;
    float body_temp;
    double lat;
    double lon;
    int temp_alarm;
    int humi_alarm;
    int hr_alarm;
    int spo2_alarm;
    int light_alarm;
    int body_temp_alarm;
    int co_alarm;
} SensorData;


extern SensorData sensor;
void GSM_Init(void);
void GSM_Task();
void Test_UART_Loopback(void);
#endif
