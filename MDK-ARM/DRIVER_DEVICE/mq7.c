#include "mq7.h"
#include "main.h"
#include "usart.h"
#include "cmsis_os.h"
bool MQ7_ALARM=0;
void MQ7_Task_Run(void)
{
   // static GPIO_PinState last_state = GPIO_PIN_SET;
    
for(;;) 
{
    GPIO_PinState current = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_3);
    
    // 低电平立即响应
    if(current == GPIO_PIN_RESET) 
    {
        HAL_UART_Transmit(&huart1, (uint8_t*)"co warning!!\n", 16, 100);
        MQ7_ALARM=1;
        vTaskDelay(pdMS_TO_TICKS(250)); // 保持报警250ms
        MQ7_ALARM=0;
    }
    
   // last_state = current; // 保持状态更新（虽然已不需要状态比较）
    vTaskDelay(pdMS_TO_TICKS(250)); // 保持250ms轮询间隔
}
}
