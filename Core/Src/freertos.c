/* USER CODE BEGIN Header */
/**
  ​******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ​******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ​******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "dht11.h"
#include "max30102.h"
#include "bh1750.h"
#include "usart.h"
#include "algorithm.h"
#include "blood.h"
#include "gps_parser.h"
#include "mq7.h"
#include "alarm_task.h"
#include "oled.h"
#include "key.h"
#include "GY_906.h"
#include "gsm.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
#define BUFFER_SIZE 500
#define SAMPLE_WINDOW 400
static uint8_t presence_pulse = 0;
static uint32_t ulRedBuffer[BUFFER_SIZE];
static uint32_t ulIrBuffer[BUFFER_SIZE];
static int32_t lBufferIndex = 0;

extern uint8_t usart3_rx_buffer[];
extern volatile uint16_t usart3_rx_head;
extern volatile uint16_t usart3_rx_tail;
extern SPI_HandleTypeDef hspi2;  // 在main.c中实际定义的SPI2句柄
extern UART_HandleTypeDef huart1;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void DHT11_SendTask(void * argument){
   // char buffer[64] = {0};
    for(;;) {
        DHT11_ReadData();
       // if(DHT11_DATA.status == 0) {
          //  sprintf(buffer, "Temp: %dC, Humi: %d%%\r\n", 
          //         DHT11_DATA.temperature, 
          //         DHT11_DATA.humidity);
          //  HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), 100);
       // } else {
       //     HAL_UART_Transmit(&huart1, (uint8_t*)"DHT11 Error!\r\n", 13, 100);
       // }
              vTaskDelay(2000);
    }
}

void MAX30102_SendTask(void * argument) {
    //char buffer1[64] = {0};
    Max30102_reset();     
    MAX30102_Config();    
    //HAL_UART_Transmit(&huart1, (uint8_t*)"MAX30102 finished\r\n", 18, 100);
    
    for(;;) {
        blood_Loop();
			  vTaskDelay(1000);
			
        //sprintf(buffer1, "Hr: %dBPM, Spo2: %f%%\r\n", 
        //       MAX30102_DATA.heart_rate, 
        //       MAX30102_DATA.spO2);
        //HAL_UART_Transmit(&huart1, (uint8_t*)buffer1, strlen(buffer1), 100);
    }
}

void BH1750_SendTask(void * argument){
   // char buffer2[64] = {0};
    bh1750_init();
    for(;;) {
        bh1750_updata();
        vTaskDelay(2000);
     //   sprintf(buffer2,"bh1750_light=%d lux\r\n", BH1750_DATA);
     //   HAL_UART_Transmit(&huart1, (uint8_t*)buffer2, strlen(buffer2), 100);
    }
}

void GPS_Task(void * argument) {
    NMEA_Frame frame;
    char output[128];

    //Test_GPS_Parser();
    while(1) {
        if(GPS_GetFrame(&frame)) {
             //原始数据输出
            snprintf(output, sizeof(output), "[%s] %s\r\n", 
                   frame.checksum_valid ? "OK" : "ERR", 
                   frame.data);
            HAL_UART_Transmit(&huart1, (uint8_t*)output, strlen(output), 100);

             //RMC数据解析

                snprintf(output, sizeof(output), 
                       "LAT:%.6f LON:%.6f\r\n",
                       latitude, 
                       longitude);
                HAL_UART_Transmit(&huart1, (uint8_t*)output, strlen(output), 100);


        }
              vTaskDelay(1500);
    }
}





void MQ7_Task(void *argument) {
    
     //预热60秒
   // for(int i=0; i<60; i++){
   //     HAL_UART_Transmit(&huart1, (uint8_t*)".", 1, 100);
    //  vTaskDelay(1000);
  //  }
    
    // 直接运行检测
    MQ7_Task_Run();
}







void USART3_IRQHandler(void) {
    if(__HAL_UART_GET_FLAG(&huart3, UART_FLAG_RXNE)) {
        uint8_t data = huart3.Instance->DR;
        GPS_RxCallback(data);
    }
}


void alarm_Task(void *argument) {
    
    
    // 告警系统
    Alarm_Task();
	  vTaskDelay(100);
	
}


void GY_906_Task(void *argument) {

	
SMBus_Init();
for(;;){
	//char buffer2[64] = {0};
GY906_DATA=SMBus_ReadTemp();
//GY906_DATA+=1;	
       // sprintf(buffer2,"body_temp=%f C\r\n", GY906_DATA);
       // HAL_UART_Transmit(&huart1, (uint8_t*)buffer2, strlen(buffer2), 100);
				vTaskDelay(1000);
}
}




void StartOLEDTask(void  * argument) {
		//char output[128];
    KEY_Init();
		//snprintf(output, sizeof(output), "key init is done\r\n");
   // HAL_UART_Transmit(&huart1, (uint8_t*)output, strlen(output), 100);
    OLED_Init(&hspi2);
		//snprintf(output, sizeof(output), "oled init is done\r\n");
    //HAL_UART_Transmit(&huart1, (uint8_t*)output, strlen(output), 100);
    for(;;) {
        KeyState key = KEY_Scan();
        OLED_Process_Input(key);
        
        if (is_in_submenu) {
            OLED_Show_Data(current_menu);
        } else {
            OLED_Refresh_Menu();
        }
        osDelay(100);  // 100ms刷新周期
    }
}



void gsm_task(void  * argument){ 

				GSM_Task();

}


/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
xTaskCreate(DHT11_SendTask, "DHT11_Task", 128, NULL, 6, NULL);
xTaskCreate(BH1750_SendTask, "BH1750_Task", 128, NULL, 3, NULL);
xTaskCreate(MAX30102_SendTask, "MAX30102_Task", 512, NULL, 3, NULL);
xTaskCreate(gsm_task,"GSM_Task",512,NULL,4,NULL);
xTaskCreate(GPS_Task, "GPS", 256, NULL, 3, NULL);
xTaskCreate(MQ7_Task,"MQ7_Task",128,NULL,3,NULL);
xTaskCreate(GY_906_Task,"GY-906_Task",256,NULL,3,NULL);
xTaskCreate(alarm_Task,"alarm_Task",256,NULL,5,NULL);
xTaskCreate(StartOLEDTask,"StartOLEDTask",256,NULL,4,NULL);



  HAL_NVIC_SetPriority(USART3_IRQn, 5, 0);
	
  HAL_NVIC_EnableIRQ(USART3_IRQn);
  __HAL_UART_ENABLE_IT(&huart3, UART_IT_RXNE);
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

