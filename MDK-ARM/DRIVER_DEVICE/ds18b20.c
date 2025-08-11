/* ds18b20.c */
#include "ds18b20.h"
#include "main.h"
#include "usart.h"

volatile float DS18B20_DATA = 0;

// 私有函数声明
void DWT_Init(void);
 void delay_us(uint32_t us);
 void SetGPIO_Output(void);
 void SetGPIO_Input(void);
void DS18B20_Reset(void);
 uint8_t DS18B20_Check(void);
 uint8_t DS18B20_ReadBit(void);
 uint8_t DS18B20_ReadByte(void);
 void DS18B20_WriteByte(uint8_t dat);
 void DS18B20_Start(void);
float DS18B20_GetTemp(void);

/********************* DWT延时初始化 ​*********************/
void DWT_Init(void)
{
    if (!(CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk)) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    }
}

static void delay_us(uint32_t us)
{
    uint32_t ticks = us * (SystemCoreClock / 1000000);
    uint32_t start = DWT->CYCCNT;
    while ((DWT->CYCCNT - start) < ticks);
}

/********************* GPIO模式切换 ​*********************/
static void SetGPIO_Output(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {
        .Pin = DS18B20_GPIO_PIN,
        .Mode = GPIO_MODE_OUTPUT_PP,
        .Pull = GPIO_PULLUP,
        .Speed = GPIO_SPEED_FREQ_HIGH
    };
    HAL_GPIO_Init(DS18B20_GPIO_PORT, &GPIO_InitStruct);
}

static void SetGPIO_Input(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {
        .Pin = DS18B20_GPIO_PIN,
        .Mode = GPIO_MODE_INPUT,
        .Pull = GPIO_NOPULL
    };
    HAL_GPIO_Init(DS18B20_GPIO_PORT, &GPIO_InitStruct);
}

/********************* 复位脉冲 ​*********************/
void DS18B20_Reset(void)
{
    SetGPIO_Output();
    HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN, GPIO_PIN_RESET);
    delay_us(600);    // 750us低电平
    HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN, GPIO_PIN_SET);
    delay_us(15);     // 15us等待
}

/********************* 存在脉冲检测 ​*********************/
uint8_t DS18B20_Check(void)
{
    uint8_t retry = 0;
    
    SetGPIO_Input();
    while (HAL_GPIO_ReadPin(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN) && retry < 200) {
        retry++;
        delay_us(1);
    }
    if (retry >= 200) return 1;
    
    else    retry = 0;
    while (!HAL_GPIO_ReadPin(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN) && retry < 240) {
        retry++;
        delay_us(1);
    }
    return (retry >= 240) ? 1 : 0;
}

/********************* 单字节读写 ​*********************/
static uint8_t DS18B20_ReadBit(void)
{
    uint8_t bit = 0;
    SetGPIO_Output();
    HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN, GPIO_PIN_RESET);
    delay_us(2);
    HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN, GPIO_PIN_SET);
    SetGPIO_Input();
    delay_us(12);
    if (HAL_GPIO_ReadPin(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN)) bit = 1;
		else bit=0;
    delay_us(50);
    return bit;
}

static uint8_t DS18B20_ReadByte(void)
{
    uint8_t i,j,dat;
    dat=0;
	for (i=1;i<=8;i++) 
	{
        j=DS18B20_ReadBit();
        dat=(j<<7)|(dat>>1);
    }						    
    return dat;
}

static void DS18B20_WriteByte(uint8_t dat)
{
    uint8_t j;
    uint8_t testb;
    SetGPIO_Output();
    for (uint8_t j = 0; j < 8; j++) {
				testb=dat & 0x01;
			  dat=dat>>1;
        if (testb) { // 写1
            HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN, GPIO_PIN_RESET);
            delay_us(2);
            HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN, GPIO_PIN_SET);
            delay_us(60);
        } else { // 写0
            HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN, GPIO_PIN_RESET);
            delay_us(60);
            HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN, GPIO_PIN_SET);
            delay_us(2);
        }
    }
}

/********************* 温度转换 ​*********************/
static void DS18B20_Start(void)
{
    DS18B20_Reset();
	  DS18B20_Check();
    DS18B20_WriteByte(0xcc); // Skip ROM
    DS18B20_WriteByte(0x44);  // Convert T
	  delay_us(750000);
}

float DS18B20_GetTemp(void)
{		short tem;
    uint8_t TL, TH,temp;
    DS18B20_Start();
    DS18B20_Reset();
	  DS18B20_Check();
    DS18B20_WriteByte(0xcc); // Skip ROM
    DS18B20_WriteByte(0xbe); // Read Scratchpad
    
    TL = DS18B20_ReadByte();
    TH = DS18B20_ReadByte();
    
if(TH>7)
    {
        TH=~TH;
        TL=~TL; 
        temp=0;					//΂¶Ȏª¸º  
    }else temp=1;				//΂¶Ȏªս	  	  
    tem=TH; 					//»񵃸߰ˎ»
    tem<<=8;    
    tem+=TL;					//»񵃵װˎ»
    tem=(float)tem*0.0625;		//ת»»     
	if(temp)return tem; 		//·µ»؎¶Ȗµ
	else return -tem;    
}

/********************* FreeRTOS任务 ​*********************/
