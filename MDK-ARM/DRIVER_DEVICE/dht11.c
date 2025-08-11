/* dht11.c */
#include "dht11.h"
#include "usart.h"
#include "gpio.h"
#include "FreeRTOS.h"
#include "task.h"

DHT11_Data DHT11_DATA = {0};
void USART1_SendString(char *str);
// 微秒级延时函数（基于FreeRTOS的时钟）
static void DHT11_DelayUs(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = us * (SystemCoreClock / 1000000);
    while((DWT->CYCCNT - start) < cycles);
}

void DHT11_ReadData(void)
{
    uint8_t data[5] = {0};
    uint8_t retry = 0;
    
    // 主机启动信号
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

    // 拉低至少18ms
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_10, GPIO_PIN_RESET);
    vTaskDelay(pdMS_TO_TICKS(20));  // 精确20ms延时
    
    // 拉高20-40us
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_10, GPIO_PIN_SET);
    DHT11_DelayUs(13);  // 精确13μs延时

    // 切换为输入模式
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

    // 等待从机响应
    while(HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_10) == GPIO_PIN_SET) {
        if(++retry > 100) {
            DHT11_DATA.status = 1;
            return;
        }
        DHT11_DelayUs(1);
    }
    
    retry = 0;
    while(HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_10) == GPIO_PIN_RESET) {
        if(++retry > 200) {
            DHT11_DATA.status = 1;
            return;
        }
        DHT11_DelayUs(1);
    }

    retry = 0;
    while(HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_10) == GPIO_PIN_SET) {
        if(++retry > 200) {
            DHT11_DATA.status = 1;
            return;
        }
        DHT11_DelayUs(1);
    }

    // 读取40位数据
    for(uint8_t i=0; i<5; i++) {
        for(uint8_t j=0; j<8; j++) {
            retry = 0;
            while(HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_10) == GPIO_PIN_RESET) {
                if(++retry > 100) {
                    DHT11_DATA.status = 1;
                    return;
                }
                DHT11_DelayUs(1);
            }

            uint32_t time = 0;
            while(HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_10) == GPIO_PIN_SET) {
                time++;
                DHT11_DelayUs(1);
                if(time > 100) break;
            }

            data[i] <<= 1;
            if(time > 30) data[i] |= 1;
        }
    }

    // 校验数据
    if(data[4] == (data[0] + data[1] + data[2] + data[3])) {
        DHT11_DATA.humidity = data[0];
        DHT11_DATA.temperature = data[2];
        DHT11_DATA.checksum = data[4];
        DHT11_DATA.status = 0;
    } else {
        DHT11_DATA.status = 1;
    }
}

