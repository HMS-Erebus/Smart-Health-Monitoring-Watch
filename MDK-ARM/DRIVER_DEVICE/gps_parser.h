/* gps_parser.h - 完整代码 */
#ifndef __GPS_PARSER_H
#define __GPS_PARSER_H

#include "stm32f4xx_hal.h"

#define RAW_BUF_SIZE  82    
#define VALID_CHARS   "$,*0123456789ABCDEFabcdef.GHIJKLMNOPQRSTUVWXYZ"

/* RMC数据结构 */
typedef struct {
    float latitude;   // 十进制格式
    float longitude;
    uint8_t valid;    // A/V
} RMC_Data;

/* NMEA帧结构 */
typedef struct {
    char data[RAW_BUF_SIZE];
    uint16_t length;
    uint8_t checksum_valid;
    uint8_t is_rmc;    // RMC标识位
    RMC_Data rmc;      // RMC数据
} NMEA_Frame;
extern float latitude;
extern float longitude;
extern char valid;
void GPS_Init(void);
void GPS_RxCallback(uint8_t ch);
uint8_t GPS_GetFrame(NMEA_Frame *frame);

#endif