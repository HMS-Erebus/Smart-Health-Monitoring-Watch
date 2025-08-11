#include "oled.h"
#include "oled_font.h"
#include "main.h"
#include "string.h"
#include "dht11.h"
#include "max30102.h"
#include "bh1750.h"
#include "usart.h"
#include "gps_parser.h"
#include "key.h"
#include "GY_906.h"
/* 硬件引脚定义 */
#define OLED_CS_PORT    GPIOB
#define OLED_CS_PIN     GPIO_PIN_0
#define OLED_DC_PORT    GPIOB
#define OLED_DC_PIN     GPIO_PIN_1
#define OLED_RES_PORT   GPIOB
#define OLED_RES_PIN    GPIO_PIN_2
#define OLED_CMD        0  // DC引脚低电平
#define OLED_DATA       1  // DC引脚高电平
/* 全局变量 */
SPI_HandleTypeDef *hspi_oled;        // SPI句柄
MenuItem current_menu = MENU_CLIMATE;
uint8_t need_refresh = 1;
uint8_t is_in_submenu = 0;
uint8_t oled_buffer[1024];           // 128x64/8

/* 初始化命令序列（保持不变） */
static const uint8_t oled_init_cmd[] = {
    0xAE, 0x00, 0x10, 0x40, 0xB0, 0x81, 0xFF,
    0xA1, 0xA6, 0xA8, 0x3F, 0xC8, 0xD3,
    0x00, 0xD5, 0x80, 0xD8, 0x05, 0xD9, 0xF1, 0xDA,
    0x12, 0xDB, 0x30, 0x8D, 0x14, 0xAF
};

//​/​
//  * @brief  SPI写入单字节
// * @param  dat: 数据字节
//  * @param  mode: 命令/数据模式
//  **/
static void OLED_WR_Byte(uint8_t dat, uint8_t mode)
{
    /* 设置DC引脚状态 */
    HAL_GPIO_WritePin(OLED_DC_PORT, OLED_DC_PIN, 
        (mode == OLED_CMD) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    
    /* 片选信号拉低 */
    HAL_GPIO_WritePin(OLED_CS_PORT, OLED_CS_PIN, GPIO_PIN_RESET);
    
    /* SPI传输数据 */
    HAL_SPI_Transmit(hspi_oled, &dat, 1, 100);
    
    /* 片选信号拉高 */
    HAL_GPIO_WritePin(OLED_CS_PORT, OLED_CS_PIN, GPIO_PIN_SET);
}

///​**​
//  * @brief  SPI写入多字节
//  * @param  dat: 数据指针
//  * @param  len: 数据长度
//  * @param  mode: 命令/数据模式
//  */
static void OLED_WR_Bytes(uint8_t *dat, uint16_t len, uint8_t mode)
{
    /* 设置DC引脚状态 */
    HAL_GPIO_WritePin(OLED_DC_PORT, OLED_DC_PIN, 
        (mode == OLED_CMD) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    
    /* 片选信号拉低 */
    HAL_GPIO_WritePin(OLED_CS_PORT, OLED_CS_PIN, GPIO_PIN_RESET);
    
    /* SPI传输数据 */
    HAL_SPI_Transmit(hspi_oled, dat, len, 1000);
    
    /* 片选信号拉高 */
    HAL_GPIO_WritePin(OLED_CS_PORT, OLED_CS_PIN, GPIO_PIN_SET);
}

////​**​
///  * @brief  OLED硬件复位
 /// */
static void OLED_Reset(void)
{
    HAL_GPIO_WritePin(OLED_RES_PORT, OLED_RES_PIN, GPIO_PIN_RESET);
    vTaskDelay(20);
    HAL_GPIO_WritePin(OLED_RES_PORT, OLED_RES_PIN, GPIO_PIN_SET);
    vTaskDelay(50);
}

////​**​
///  * @brief  OLED初始化
///  * @param  hspi: SPI句柄指针
 /// */
void OLED_Init(SPI_HandleTypeDef *hspi2)
{
    hspi_oled = hspi2;
    
    /* 初始化GPIO */
    HAL_GPIO_WritePin(OLED_CS_PORT, OLED_CS_PIN, GPIO_PIN_SET);   // CS初始高电平
    HAL_GPIO_WritePin(OLED_DC_PORT, OLED_DC_PIN, GPIO_PIN_SET);   // DC初始高电平
    
    /* 硬件复位序列 */
    OLED_Reset();
    
    /* 发送初始化命令 */
    for(uint8_t i=0; i<sizeof(oled_init_cmd); ) {
        uint8_t cmd = oled_init_cmd[i];
        
        if(cmd == 0xD5 || cmd == 0xA8 || cmd == 0xD3 || 
           cmd == 0x20 || cmd == 0x8D || cmd == 0x81 ||
           cmd == 0xDA || cmd == 0xD9 || cmd == 0xDB) {
            OLED_WR_Byte(cmd, OLED_CMD);
            OLED_WR_Byte(oled_init_cmd[i+1], OLED_CMD);
            i += 2;
        } else {
            OLED_WR_Byte(cmd, OLED_CMD);
            i += 1;
        }
        
        if(cmd == 0xAE || cmd == 0x8D || cmd == 0xAF) {
            vTaskDelay(10);
        }
    }
    
    OLED_Clear();
    vTaskDelay(100);
}

/* 以下函数仅修改通信接口，逻辑保持不变 */

void OLED_AllOn(void)
{
    uint8_t full_buffer[128] = {0xFF};
    for(uint8_t page=0; page<8; page++) {
        OLED_WR_Byte(0xB0|page, OLED_CMD);
        OLED_WR_Byte(0x00, OLED_CMD);
        OLED_WR_Byte(0x10, OLED_CMD);
        OLED_WR_Bytes(full_buffer, 128, OLED_DATA);
    }
}

void OLED_AllOff(void)
{
    uint8_t empty_buffer[128] = {0x00};
    for(uint8_t page=0; page<8; page++) {
        OLED_WR_Byte(0xB0|page, OLED_CMD);
        OLED_WR_Byte(0x00, OLED_CMD);
        OLED_WR_Byte(0x10, OLED_CMD);
        OLED_WR_Bytes(empty_buffer, 128, OLED_DATA);
    }
}

void OLED_Clear()
{
    uint8_t zero_buffer[128] = {0};
    for(uint8_t page=0; page<8; page++) {
        OLED_WR_Byte(0xB0|page, OLED_CMD);
        OLED_WR_Byte(0x00, OLED_CMD);
        OLED_WR_Byte(0x10, OLED_CMD);
        OLED_WR_Bytes(zero_buffer, 128, OLED_DATA);
    }
}

void OLED_Set_Pos(uint8_t x, uint8_t y)
{
    OLED_WR_Byte(0xB0|y, OLED_CMD);
    OLED_WR_Byte(((x&0xF0)>>4)|0x10, OLED_CMD);
    OLED_WR_Byte(x&0x0F, OLED_CMD);
}

void OLED_ShowChar(uint8_t x, uint8_t y, char chr, uint8_t size)
{
    uint8_t c = chr - ' ';
    if(size == 16) {
        OLED_Set_Pos(x, y);
        OLED_WR_Bytes((uint8_t*)&F8X16[c*16], 8, OLED_DATA);
        OLED_Set_Pos(x, y+1);
        OLED_WR_Bytes((uint8_t*)&F8X16[c*16+8], 8, OLED_DATA);
    } else {
        OLED_Set_Pos(x, y);
        OLED_WR_Bytes((uint8_t*)F6x8[c], 6, OLED_DATA);
    }
}

void OLED_ShowString(uint8_t x, uint8_t y, char *str, uint8_t size)
{
    while(*str) {
        OLED_ShowChar(x, y, *str, size);
        x += (size == 16) ? 8 : 6;
        if(x > 120) {
            x = 0;
            y += 2;
        }
        str++;
    }
}

void OLED_ShowCHinese(uint8_t x, uint8_t y, uint8_t no)
{
    OLED_Set_Pos(x, y);
    OLED_WR_Bytes((uint8_t*)Hzk[2*no], 16, OLED_DATA);
    OLED_Set_Pos(x, y+1);
    OLED_WR_Bytes((uint8_t*)Hzk[2*no+1], 16, OLED_DATA);
}

/* 以下菜单和业务逻辑函数完全保持不变 */

void OLED_Refresh_Menu(void) {
    static const char *menu_items[MENU_MAX] = {
        "气候", "体征", "光照", "位置", "体温"
    };
    
    if (need_refresh) {
        OLED_Clear();
        const uint8_t visible_max = 4; // 屏幕显示4个菜单项
        uint8_t start_index = 0;
        
        // 动态计算起始位置
        if (current_menu >= visible_max) {
            start_index = current_menu - visible_max + 1;
            start_index = (start_index < MENU_MAX - visible_max) ? start_index : MENU_MAX - visible_max;
        }
        
        uint8_t y_page = 0;
        for (uint8_t i = start_index; i < start_index + visible_max && i < MENU_MAX; i++) {
            OLED_ShowChar(0, y_page, (i == current_menu) ? '>' : ' ', 16);
            OLED_ShowCHinese(16, y_page, i * 4);     // 第一个汉字
            OLED_ShowCHinese(32, y_page, i * 4 + 1); // 第二个汉字
						OLED_ShowCHinese(48, y_page, i * 4 + 2); // 第二个汉字
						OLED_ShowCHinese(64, y_page, i * 4 + 3); // 第二个汉字
            y_page += 2;
            
            if (y_page >= 8) break; // 防止超出屏幕
        }
        need_refresh = 0;
    }
}

/**
  * @brief  显示传感器数据
  * @param  item: 当前菜单项
  */
void OLED_Show_Data(MenuItem item)
{
    char display_buffer[64];
    
    OLED_Clear();
    switch(item) {
        case MENU_CLIMATE:
            if(DHT11_DATA.status == 0) {
                sprintf(display_buffer, "Temp:%2dC\nHumi:%2d%%", 
                       DHT11_DATA.temperature, DHT11_DATA.humidity);
            } else {
                strcpy(display_buffer, "DHT11 Error!");
            }
            break;
            
        case MENU_VITAL_SIGNS:
            if(MAX30102_DATA.status == 0) {
                sprintf(display_buffer, "HR:%3d\nSpO2:%.1f%%",
                       MAX30102_DATA.heart_rate, MAX30102_DATA.spO2);
            } else {
                strcpy(display_buffer, "MAX30102 Error!");
            }
            break;
            
        case MENU_LIGHT:
            sprintf(display_buffer, "Light:%5d lux", BH1750_DATA);
            break;
            
        case MENU_LOCATION:

            sprintf(display_buffer, "Lat:%.4f\nLon:%.4f",
                       latitude, longitude);

            break;
            
        case MENU_BODY_TEMP:
            sprintf(display_buffer, "BodyTemp:%.1fC", GY906_DATA);
            break;
            
        default: break;
    }
    
    /* 多行显示处理 */
    char *line = strtok(display_buffer, "\n");
    uint8_t y_page = 2;
    while(line != NULL) {
        OLED_ShowString(0, y_page, line, 16);
        y_page += 2;
        line = strtok(NULL, "\n");
    }
}

/**
  * @brief  处理按键输入
  * @param  key: 按键状态
  */
void OLED_Process_Input(uint8_t key)
{
    switch(key) {
        case KEY_UP:
            if(!is_in_submenu) {
                current_menu = (current_menu > 0) ? current_menu-1 : MENU_MAX-1;
                need_refresh = 1;
            }
            break;
            
        case KEY_DOWN:
            if(!is_in_submenu) {
                current_menu = (current_menu+1) % MENU_MAX;
                need_refresh = 1;
            }
            break;
            
        case KEY_ENTER:
            is_in_submenu = !is_in_submenu;
            need_refresh = 1;
            break;
            
        default: break;
    }
}
