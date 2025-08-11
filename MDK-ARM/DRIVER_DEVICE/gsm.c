/* gsm.c */
#include "gsm.h"
#include <stdio.h>
#include <string.h>
#include "alarm_task.h"
#include "dht11.h"
#include "max30102.h"
#include "bh1750.h"
#include "mq7.h"
#include "GY_906.h"
#include "gps_parser.h"
extern UART_HandleTypeDef huart5;
extern UART_HandleTypeDef huart1;
static uint8_t rx_char;
static char rx_buffer[256];
static uint16_t rx_index = 0;

    SensorData sensor = {
        // 初始化默认值（实际应从传感器读取）
        .temp = 22.5,
        .humi = 55.0,
        .hr = 75,
        .spo2 = 98,
        .light = 1200,
        .body_temp = 36.6,
        .lat = 39.915131,
        .lon = 116.403951,
        .temp_alarm = 1,
        .humi_alarm = 1,
        .hr_alarm = 1,
        .spo2_alarm = 1,
        .light_alarm = 1,
        .body_temp_alarm = 1,
        .co_alarm = 1
    };




static GSM_Status wait_response(const char *expect, uint32_t timeout) {
    uint32_t tick = HAL_GetTick();
    uint8_t manual_rx[512] = {0};
    uint16_t manual_index = 0;

    while((HAL_GetTick() - tick) < timeout) {

        // 手动轮询接收数据
       while(HAL_UART_Receive(&huart5, &manual_rx[manual_index], 1, 10) == HAL_OK) {
            HAL_UART_Transmit(&huart1, &manual_rx[manual_index], 1, 100); //实时转发
            if(++manual_index >= sizeof(manual_rx)-1) break;
        }
        manual_rx[manual_index] = '\0';

        if(strstr((char*)manual_rx, expect)) {
            return GSM_OK;
        }

        osDelay(1);// 改用基本延时
    }
    return GSM_TIMEOUT;
}
// 修改后的发送函数
static void send_at_command(const char *cmd) {
    // 发送到GSM模块
    HAL_UART_Transmit(GSM_UART, (uint8_t*)cmd, strlen(cmd), HAL_MAX_DELAY);

    
    // 转发到USART1用于调试
    HAL_UART_Transmit(&huart1, (uint8_t*)"[TX] ", 5, HAL_MAX_DELAY); // 添加前缀标识发送数据
    HAL_UART_Transmit(&huart1, (uint8_t*)cmd, strlen(cmd), HAL_MAX_DELAY);
    HAL_UART_Transmit(&huart1, (uint8_t*)"\r\n", 2, HAL_MAX_DELAY);
}


void GSM_Task() {
    __HAL_UART_DISABLE(&huart5);
    osDelay(100);
    __HAL_UART_ENABLE(&huart5);
    osDelay(1000); // 等待模块重启

    char json_buf[JSON_BUF_SIZE];
    char at_cmd_buf[JSON_BUF_SIZE + 100];

    // 初始化序列
   // do {
        send_at_command("AT\r\n");
    //    if(wait_response("OK", 1000)==GSM_OK) break;
    //    osDelay(2000);
    //} while(1);
    osDelay(1000);
    send_at_command("ATE0\r\n");
    //wait_response("OK", 1000);
    osDelay(1000);
    send_at_command("AT+CPIN?\r\n");
    //wait_response("READY", 1000);
osDelay(1000);
    send_at_command("AT+CGATT?\r\n");
    wait_response("+CGATT: 1", 1000);
osDelay(1000);
    send_at_command("AT+CSTT=\"\",\"\",\"\"\r\n");
    //wait_response("OK", 1000);
osDelay(1000);
    send_at_command("AT+CIICR\r\n");
    //wait_response("OK", 5000);
osDelay(1000);
    send_at_command("AT+CIFSR\r\n");
    //wait_response("10.", 5000);  // 等待IP地址
osDelay(1000);
    // MQTT配置
    send_at_command("AT+MCONFIG=\"kaka\",\"JiPxxpI0fm\",\"version=2018-10-31&res=products%2FJiPxxpI0fm%2Fdevices%2Fkaka&et=1780093572&method=sha1&sign=L1%2BPxIOcnDjbcF9M5k%2Bcovn%2BWs8%3D\"\r\n");
    //wait_response("OK", 2000);
osDelay(1000);
    // MQTT连接

    send_at_command("AT+MIPSTART=\"mqtts.heclouds.com\",\"1883\"\r\n");
    //wait_response("CONNECT OK", 5000);

    send_at_command("AT+MCONNECT=1,120\r\n");
    //wait_response("CONNACK OK", 5000);
osDelay(1000);
    //topic订阅
		send_at_command("AT+MSUB=\"$sys/JiPxxpI0fm/kaka/dp/post/json/+\",0\r\n");
    //wait_response("SUBACK", 2000);
osDelay(1000);
    // 主循环

					    while(1) {
			  sensor.temp = DHT11_DATA.temperature;
        sensor.humi = DHT11_DATA.humidity;
        sensor.hr   = MAX30102_DATA.heart_rate;
				sensor.spo2 = MAX30102_DATA.spO2;
				sensor.light= BH1750_DATA;
				sensor.body_temp=GY906_DATA;
				sensor.lat=latitude;
				sensor.lon=longitude;
				sensor.temp_alarm=alarm_state.temp_is_alarm;
				sensor.humi_alarm=alarm_state.humi_is_alarm;
				sensor.hr_alarm=alarm_state.hr__is_alarm;
				sensor.spo2_alarm=alarm_state.spo2_is_alarm;
				sensor.light_alarm=alarm_state.light_is_alarm;
				sensor.body_temp_alarm=alarm_state.bodytemp_is_alarm;
				sensor.co_alarm=MQ7_ALARM;
			
        // 构造JSON负载（使用\22转义）
int len = snprintf(json_buf, sizeof(json_buf),
    "{"
    "\\22id\\22:123,"
    "\\22dp\\22:{"
    "\\22temp\\22:[{\\22v\\22:%.1f}],"
    "\\22humi\\22:[{\\22v\\22:%.1f}],"
    "\\22hr\\22:[{\\22v\\22:%d}],"
    "\\22spo2\\22:[{\\22v\\22:%d}],"
    "\\22light\\22:[{\\22v\\22:%d}],"
    "\\22body_temp\\22:[{\\22v\\22:%.1f}],"
    "\\22location2\\22:[{\\22v\\22:{\\22lat\\22:%.6f,\\22lon\\22:%.6f}}],"  // 保持原始字段名
    "\\22temp_alarm\\22:[{\\22v\\22:%d}],"
    "\\22humi_alarm\\22:[{\\22v\\22:%d}],"
    "\\22hr_alarm\\22:[{\\22v\\22:%d}],"
    "\\22spo2_alarm\\22:[{\\22v\\22:%d}],"
    "\\22light_alarm\\22:[{\\22v\\22:%d}],"
    "\\22body_temp_alarm\\22:[{\\22v\\22:%d}],"
    "\\22co_alarm\\22:[{\\22v\\22:%d}]"
    "}"
    "}",
    sensor.temp,     // %.1f
    sensor.humi,     // %.1f
    sensor.hr,       // %d
    sensor.spo2,     // %d
    sensor.light,    // %d
    sensor.body_temp,// %.1f
    sensor.lat, sensor.lon,  // %.6f
    sensor.temp_alarm,       // %d
    sensor.humi_alarm,       // %d
    sensor.hr_alarm,         // %d
    sensor.spo2_alarm,       // %d
    sensor.light_alarm,      // %d
    sensor.body_temp_alarm,  // %d
    sensor.co_alarm          // %d
);

        // 构造完整AT指令
        snprintf(at_cmd_buf, sizeof(at_cmd_buf),
            "AT+MPUB=\"$sys/JiPxxpI0fm/kaka/dp/post/json\",1,0,\"%s\"\r\n",
            json_buf);

        // 发送命令
        send_at_command(at_cmd_buf);
        GSM_Status status = wait_response("OK", 1000);

        // 错误处理
       // if(status != GSM_OK) {
       //     // 重连逻辑
        //    send_at_command("AT+MRECONNECT");
       //     wait_response("CONNACK OK", 5000);
       // }

        osDelay(4000);  // 5秒间隔
    }
}
