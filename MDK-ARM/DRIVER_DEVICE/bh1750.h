#ifndef __BH1750_H
#define __BH1750_H

#include "stm32f4xx_hal.h"

// 外部依赖声明
extern I2C_HandleTypeDef hi2c3;  // 确保实际使用的I2C实例名称正确

// BH1750设备地址（7位地址）
#define BH1750_ADDR        0x23    // 7位地址

// 操作指令（来自BH1750数据手册）
#define BH1750_POWER_ON    0x01    // 上电
#define BH1750_RESET       0x07    // 重置数据寄存器（仅在断电后有效）
#define BH1750_CONT_H_MODE 0x10    // 连续H分辨率模式（修正：原0x11错误）

// 全局变量声明
extern uint32_t BH1750_DATA;           // 光照强度数值
extern uint8_t DataBuff[2];
// 函数声明
void bh1750_init(void);           // 初始化传感器
void bh1750_updata(void);         // 更新光照数据
void BH1750_WriteCmd(uint8_t cmd); // 发送单字节命令（关键修改）
void BH1750_ReadData(uint8_t* data, uint8_t len); // 读取原始数据
void I2C_Scan(void);
#endif