#ifndef __OLED_H
#define __OLED_H

#include "main.h"
#include "stm32f4xx_hal.h"
#include "cmsis_os.h"

// 外部传感器数据结构声明
//extern DHT11_Data DHT11_DATA;
//extern MAX30102_Data MAX30102_DATA;
//extern uint32_t BH1750_DATA;
//extern NMEA_Frame GPS_DATA;
//extern float BodyTemp_DATA;

// 菜单枚举
typedef enum {
    MENU_CLIMATE,
    MENU_VITAL_SIGNS,
    MENU_LIGHT,
    MENU_LOCATION,
    MENU_BODY_TEMP,
    MENU_MAX
} MenuItem;

extern uint8_t need_refresh;
extern uint8_t is_in_submenu;
extern MenuItem current_menu;
// OLED操作函数
void OLED_Init(SPI_HandleTypeDef *hspi);
void OLED_Refresh_Menu(void);
void OLED_Show_Data(MenuItem item);
void OLED_Process_Input(uint8_t key);
void OLED_Clear();

void OLED_AllOff(void);
void OLED_AllOn(void);
#endif