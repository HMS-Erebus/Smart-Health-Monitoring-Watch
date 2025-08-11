/* dht11.h */
#ifndef __DHT11_H
#define __DHT11_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

typedef struct {
    uint8_t humidity;
    uint8_t temperature;
    uint8_t checksum;
    uint8_t status;  // 0:OK 1:Error
} DHT11_Data;

extern DHT11_Data DHT11_DATA;  // 全局变量声明

void DHT11_ReadData(void);

#ifdef __cplusplus
}
#endif

#endif /* __DHT11_H */c