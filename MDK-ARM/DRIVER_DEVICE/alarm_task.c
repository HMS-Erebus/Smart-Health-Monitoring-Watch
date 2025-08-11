/* File: alarm_task.c */
#include "alarm_task.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os.h"
#include "dht11.h"
#include "max30102.h"
#include "bh1750.h"
#include "blood.h"
#include "mq7.h"
#include "tim.h" 
#include "GY_906.h"
// 确保包含定时器头文件
// 外部全局变量声明
//extern DHT11_Data DHT11_DATA;
//extern MAX30102_Data MAX30102_DATA;
//extern uint32_t BH1750_DATA;
//extern bool MQ7_ALARM;
//extern float body_temp;
//初始化传感器报警状态
Alarm_state alarm_state={0};


// GPIO定义（根据CubeMX配置）
#define LED_PIN        GPIO_PIN_11
#define LED_GPIO_PORT  GPIOG
#define BUZZER_PIN     GPIO_PIN_6
#define BUZZER_PORT    GPIOA

static bool check_alarm_conditions(void)
{

  alarm_state.bodytemp_is_alarm=0;
	alarm_state.co_is_alarm=0;
	alarm_state.hr__is_alarm=0;
	alarm_state.humi_is_alarm=0;
	alarm_state.light_is_alarm=0;
	alarm_state.spo2_is_alarm=0;
	alarm_state.temp_is_alarm=0;

    if(DHT11_DATA.status==0){
	    	if(	DHT11_DATA.temperature > TEMP_UPPER_LIMIT)
		    	{
						alarm_state.temp_is_alarm=1;
		    		return true;
		    	}
				if(DHT11_DATA.humidity > HUMI_UPPER_LIMIT)
				{		
					alarm_state.humi_is_alarm=1;	
					return true;
				}
	}
  if(MAX30102_DATA.heart_rate!=0 && MAX30102_DATA.spO2!=0){
    if(MAX30102_DATA.heart_rate < HEART_RATE_LOWER || 
       MAX30102_DATA.heart_rate > HEART_RATE_UPPER)
    {
			alarm_state.hr__is_alarm=1;
        return true;
    }
		if(MAX30102_DATA.spO2 < SPO2_LOWER_LIMIT)
		{
			 alarm_state.spo2_is_alarm=1;
		    return true;
		}
	}
if(BH1750_DATA>=1 && BH1750_DATA<=5000 ){
    if(BH1750_DATA > LIGHT_UPPER_LIMIT || BH1750_DATA < LIGHT_LOWER_LIMIT)
    { alarm_state.light_is_alarm=1;
        return true;
    }
	}

    if(MQ7_ALARM)
    { alarm_state.co_is_alarm=1;
        return true;
    }

    /* 体温异常报警 */
    if(GY906_DATA > BODY_TEMP_LIMIT)
    { alarm_state.bodytemp_is_alarm=1;
        return true;
    }

    return false;
}

void Alarm_Task()
	
{
    bool alarm = false;
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
    for(;;)
    {
        alarm = check_alarm_conditions();
        
        if(alarm)
        {
					
					for(uint8_t i=0;i<3;i++){
            // 声光交替报警模式
            HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, GPIO_PIN_SET);
            HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
            vTaskDelay(250);
            
            HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
            vTaskDelay(250);
						
					}		
					alarm = false;
        }
        else
        {
            // 关闭所有报警设备
            HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
					  alarm=0;
            vTaskDelay(1000); // 降低检测频率
        }
				alarm=0;
    }
}