#include "bh1750.h"
#include "i2c.h"
#include "usart.h"
#include "cmsis_os.h"
uint32_t BH1750_DATA = 0;
uint8_t DataBuff[2];      // 存储读取的数据
float LightData;          // 光照强度（单位lx，浮点数）
uint32_t LightData_Hex;   // 光照强度（单位lx，整数）
char buffer2[64] = {0};
#define I2C_TIMEOUT 100  // 超时时间
// 发送单字节命令到BH1750
void BH1750_WriteCmd(uint8_t cmd) {
    HAL_StatusTypeDef status =HAL_I2C_Master_Transmit(&hi2c3, 0x23 << 1, &cmd, 1, 1000);
		//    if (status != HAL_OK) {
     //   sprintf(buffer2,"write error code=%d\r\n", 
    //               status);
  // HAL_UART_Transmit(&huart1, (uint8_t*)buffer2, strlen(buffer2), 100);
   // }
}

// 从BH1750读取数据
void BH1750_ReadData(uint8_t* data, uint8_t len) {
   HAL_StatusTypeDef status = HAL_I2C_Master_Receive(&hi2c3, (0x23 << 1) | 1, data, len, 1000);
	   // if (status != HAL_OK) {
     //       sprintf(buffer2,"read error code=%d\r\n", 
    //               status);
   // HAL_UART_Transmit(&huart1, (uint8_t*)buffer2, strlen(buffer2), 100);
   //}
}

// 初始化BH1750
void bh1750_init(void) {
    BH1750_WriteCmd(0x01); // 上电
		BH1750_WriteCmd(0x07);
    BH1750_WriteCmd(0x10); // 连续高分辨率模式
	 // sprintf(buffer2,"bh1750 init is done\r\n");
   //HAL_UART_Transmit(&huart1, (uint8_t*)buffer2, strlen(buffer2), 100);
          vTaskDelay(180);        // 首次测量需等待
}

// 更新光照数据
void bh1750_updata(void) {
    BH1750_ReadData(DataBuff, 2);              // 读取2字节数据
    LightData = ((DataBuff[0] << 8) | DataBuff[1]) / 1.2f;
    LightData_Hex = (uint32_t)LightData;       // 转换为整数
    BH1750_DATA = LightData_Hex;               // 更新全局变量
}
