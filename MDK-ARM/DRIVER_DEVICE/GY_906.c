/*****************************************************************************
  ???: MX90614.c
  ??: Zhengyu https://gzwelink.taobao.com
  °汾: V1.0.0
  ??亠20200401
	??:MINI-STM32F103C8T6

*******************************************************************************/
#include "GY_906.h"
#include "freertos.h"
void SMBus_StartBit(void);
void SMBus_StopBit(void);
void SMBus_SendBit(uint8_t);
uint8_t SMBus_SendByte(uint8_t);
uint8_t SMBus_ReceiveBit(void);
uint8_t SMBus_ReceiveByte(uint8_t);
void SMBus_Delay(uint16_t);
void SMBus_Init(void);
uint16_t SMBus_ReadMemory(uint8_t, uint8_t);
uint8_t PEC_Calculation(uint8_t*);
float SMBus_ReadTemp(void); //?????
float GY906_DATA=0;
float  WenduZhi=0;
#define ACK         0
#define NACK        1
#define SA                        0x00 
#define RAM_ACCESS                0x00 
#define EEPROM_ACCESS             0x20 
#define RAM_TOBJ1                 0x07 

#define SMBUS_PORT               GPIOB
#define SMBUS_SCK                GPIO_PIN_6
#define SMBUS_SDA                GPIO_PIN_7

#define RCC_APB2Periph_SMBUS_PORT                RCC_APB2Periph_GPIOB

#define SMBUS_SCK_H()            SMBUS_PORT->BSRR = SMBUS_SCK
#define SMBUS_SCK_L() SMBUS_PORT->BSRR = (uint32_t)SMBUS_SCK << 16
#define SMBUS_SDA_H()            SMBUS_PORT->BSRR = SMBUS_SDA
#define SMBUS_SDA_L() SMBUS_PORT->BSRR = (uint32_t)SMBUS_SDA << 16

#define SMBUS_SDA_PIN() ((SMBUS_PORT->IDR & SMBUS_SDA) == SMBUS_SDA) 

void DWT_DelayUs(uint32_t us) {
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = us * (SystemCoreClock / 1000000);  // 计算 CPU 周期数
    while ((DWT->CYCCNT - start) < cycles) {
        // 空循环，等待周期数达到目标
    };
}

void SMBus_StartBit(void)
{
    SMBUS_SDA_H();                // Set SDA line
    SMBus_Delay(8);            // Wait a few microseconds
    SMBUS_SCK_H();                // Set SCL line
    SMBus_Delay(8);            // Generate bus free time between Stop
    SMBUS_SDA_L();                // Clear SDA line
    SMBus_Delay(8);            // Hold time after (Repeated) Start
    // Condition. After this period, the first clock is generated.
    //(Thd:sta=4.0us min)
    SMBUS_SCK_L();            // Clear SCL line
    SMBus_Delay(8);            // Wait a few microseconds
}

void SMBus_StopBit(void)
{
    SMBUS_SCK_L();                // Clear SCL line
    SMBus_Delay(8);            // Wait a few microseconds
    SMBUS_SDA_L();                // Clear SDA line
    SMBus_Delay(8);            // Wait a few microseconds
    SMBUS_SCK_H();                // Set SCL line
    SMBus_Delay(8);            // Stop condition setup time(Tsu:sto=4.0us min)
    SMBUS_SDA_H();                // Set SDA line
}

uint8_t SMBus_SendByte(uint8_t Tx_buffer)
{
    uint8_t        Bit_counter;
    uint8_t        Ack_bit;
    uint8_t        bit_out;

    for(Bit_counter=8; Bit_counter; Bit_counter--)
    {
        if (Tx_buffer&0x80)
        {
            bit_out=1;   // If the current bit of Tx_buffer is 1 set bit_out
        }
        else
        {
            bit_out=0;  // else clear bit_out
        }
        SMBus_SendBit(bit_out);                // Send the current bit on SDA
        Tx_buffer<<=1;                                // Get next bit for checking
    }

    Ack_bit=SMBus_ReceiveBit();                // Get acknowledgment bit
    return        Ack_bit;
}

void SMBus_SendBit(uint8_t bit_out)
{
    if(bit_out==0)
    {
        SMBUS_SDA_L();
    }
    else
    {
        SMBUS_SDA_H();
    }
    SMBus_Delay(6);                                        // Tsu:dat = 250ns minimum
    SMBUS_SCK_H();                                        // Set SCL line
    SMBus_Delay(8);                                        // High Level of Clock Pulse
    SMBUS_SCK_L();                                        // Clear SCL line
    SMBus_Delay(8);                                        // Low Level of Clock Pulse
    return;
}

uint8_t SMBus_ReceiveBit(void)
{
    uint8_t Ack_bit;

    SMBUS_SDA_H();          
        SMBus_Delay(6);                        // High Level of Clock Pulse
    SMBUS_SCK_H();                        // Set SCL line
    SMBus_Delay(8);                        // High Level of Clock Pulse
    if (SMBUS_SDA_PIN())
    {
        Ack_bit=1;
    }
    else
    {
        Ack_bit=0;
    }
    SMBUS_SCK_L();                        // Clear SCL line
    SMBus_Delay(8);                        // Low Level of Clock Pulse

    return        Ack_bit;
}

uint8_t SMBus_ReceiveByte(uint8_t ack_nack)
{
    uint8_t         RX_buffer;
    uint8_t        Bit_Counter;

    for(Bit_Counter=8; Bit_Counter; Bit_Counter--)
    {
        if(SMBus_ReceiveBit())                        // Get a bit from the SDA line
        {
            RX_buffer <<= 1;                        // If the bit is HIGH save 1  in RX_buffer
            RX_buffer |=0x01;
        }
        else
        {
            RX_buffer <<= 1;                        // If the bit is LOW save 0 in RX_buffer
            RX_buffer &=0xfe;
        }
    }
    SMBus_SendBit(ack_nack);                        // Sends acknowledgment bit
    return RX_buffer;
}

void SMBus_Delay(uint16_t time_us) {
    DWT_DelayUs(time_us);  // 直接调用微秒级延时
}
void SMBus_Init()
{
     GPIO_InitTypeDef GPIO_InitStruct = {0};
		__HAL_RCC_GPIOB_CLK_ENABLE();
       
		 
		 
	GPIO_InitStruct.Pin = SMBUS_SCK|SMBUS_SDA;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(SMBUS_PORT, &GPIO_InitStruct);

    SMBUS_SCK_H();
    SMBUS_SDA_H();
}

uint16_t SMBus_ReadMemory(uint8_t slaveAddress, uint8_t command)
{
    uint16_t data;                        // Data storage (DataH:DataL)
    uint8_t Pec;                                // PEC byte storage
    uint8_t DataL=0;                        // Low data byte storage
    uint8_t DataH=0;                        // High data byte storage
    uint8_t arr[6];                        // Buffer for the sent bytes
    uint8_t PecReg;                        // Calculated PEC byte storage
    uint8_t ErrorCounter;        // Defines the number of the attempts for communication with MLX90614

    ErrorCounter=0x00;                                // Initialising of ErrorCounter
        slaveAddress <<= 1;        //2-7???????
        
    do
    {
repeat:
        SMBus_StopBit();                            //If slave send NACK stop comunication
        --ErrorCounter;                                    //Pre-decrement ErrorCounter
        if(!ErrorCounter)                             //ErrorCounter=0?
        {
            break;                                            //Yes,go out from do-while{}
        }

        SMBus_StartBit();                                //Start condition
        if(SMBus_SendByte(slaveAddress))//Send SlaveAddress ???Wr=0????????
        {
            goto        repeat;                            //Repeat comunication again
        }
        if(SMBus_SendByte(command))            //Send command
        {
            goto        repeat;                            //Repeat comunication again
        }

        SMBus_StartBit();                                        //Repeated Start condition
        if(SMBus_SendByte(slaveAddress+1))        //Send SlaveAddress ???Rd=1????????
        {
            goto        repeat;                     //Repeat comunication again
        }

        DataL = SMBus_ReceiveByte(ACK);        //Read low data,master must send ACK
        DataH = SMBus_ReceiveByte(ACK); //Read high data,master must send ACK
        Pec = SMBus_ReceiveByte(NACK);        //Read PEC byte, master must send NACK
        SMBus_StopBit();                                //Stop condition

        arr[5] = slaveAddress;                //
        arr[4] = command;                        //
        arr[3] = slaveAddress+1;        //Load array arr
        arr[2] = DataL;                                //
        arr[1] = DataH;                                //
        arr[0] = 0;                                        //
        PecReg=PEC_Calculation(arr);//Calculate CRC
    }
    while(PecReg != Pec);                //If received and calculated CRC are equal go out from do-while{}

        data = (DataH<<8) | DataL;        //data=DataH:DataL
    return data;
}

uint8_t PEC_Calculation(uint8_t pec[])
{
    uint8_t         crc[6];
    uint8_t        BitPosition=47;
    uint8_t        shift;
    uint8_t        i;
    uint8_t        j;
    uint8_t        temp;

    do
    {
        /*Load pattern value 0x000000000107*/
        crc[5]=0;
        crc[4]=0;
        crc[3]=0;
        crc[2]=0;
        crc[1]=0x01;
        crc[0]=0x07;

        /*Set maximum bit position at 47 ( six bytes byte5...byte0,MSbit=47)*/
        BitPosition=47;

        /*Set shift position at 0*/
        shift=0;

        /*Find first "1" in the transmited message beginning from the MSByte byte5*/
        i=5;
        j=0;
        while((pec[i]&(0x80>>j))==0 && i>0)
        {
            BitPosition--;
            if(j<7)
            {
                j++;
            }
            else
            {
                j=0x00;
                i--;
            }
        }/*End of while */

        /*Get shift value for pattern value*/
        shift=BitPosition-8;

        /*Shift pattern value */
        while(shift)
        {
            for(i=5; i<0xFF; i--)
            {
                if((crc[i-1]&0x80) && (i>0))
                {
                    temp=1;
                }
                else
                {
                    temp=0;
                }
                crc[i]<<=1;
                crc[i]+=temp;
            }/*End of for*/
            shift--;
        }/*End of while*/

        /*Exclusive OR between pec and crc*/
        for(i=0; i<=5; i++)
        {
            pec[i] ^=crc[i];
        }/*End of for*/
    }
    while(BitPosition>8); /*End of do-while*/

    return pec[0];
}
//???????
uint16_t MLX906_ReadMemory(void)
{
    uint8_t Pec,PecReg,ErrorCounter;
    uint8_t TempL=0;
    uint8_t TempH=0;
    uint8_t arr[6];
    ErrorCounter=0;
    do
    {
        ErrorCounter++;
        if(ErrorCounter==10)
        {
            return 0;
        }            
        SMBus_StartBit();//????ō
        if(SMBus_SendByte(0x00))//·??MLX90614??·
            continue;
        if(SMBus_SendByte(0x07))//·????MLX90614 RAM??·
            continue;
        SMBus_StartBit();//?????
        if(SMBus_SendByte(0x01))//·???????ü??            continue;
        TempL=SMBus_ReceiveByte(ACK);//?????????
        TempH=SMBus_ReceiveByte(ACK);//?????????
        Pec=SMBus_ReceiveByte(NACK);//???У?λ
        SMBus_StopBit();//????ō
        arr[5]= 0x00;
        arr[4]= 0x07;
        arr[3]= 0x01;
        arr[2]= TempL;
        arr[1]= TempH;
        arr[0]= 0;
        PecReg=PEC_Calculation(arr);//??ヒCУ?
    }while(PecReg!=Pec);
    return (uint16_t)((TempH<<8)|TempL);
}

//???????÷?·?????
uint16_t MLX906_ReadInterTemp(void)
{
    uint8_t Pec,PecReg,ErrorCounter;
    uint8_t TempL=0;
    uint8_t TempH=0;
    uint8_t arr[6];
    ErrorCounter=0;
    do
    {
        ErrorCounter++;
        if(ErrorCounter==10)
        {
            return 0;
        }            
        SMBus_StartBit();//????ō
        if(SMBus_SendByte(0x00))//·??MLX90614??·
            continue;
        if(SMBus_SendByte(0x06))//·????MLX90614 RAM??·
            continue;
        SMBus_StartBit();//?????
        if(SMBus_SendByte(0x01))//·???????ü??            continue;
        TempL=SMBus_ReceiveByte(ACK);//?????????
        TempH=SMBus_ReceiveByte(ACK);//?????????
        Pec=SMBus_ReceiveByte(NACK);//???У?λ
        SMBus_StopBit();//????ō
        arr[5]= 0x00;
        arr[4]= 0x06;
        arr[3]= 0x01;
        arr[2]= TempL;
        arr[1]= TempH;
        arr[0]= 0;
        PecReg=PEC_Calculation(arr);//??ヒCУ?
    }while(PecReg!=Pec);
    return (uint16_t)((TempH<<8)|TempL);
}
float DataTemp;
extern float  WenduZhi;
float SMBus_ReadTemp(void)
{   
	DataTemp=MLX906_ReadInterTemp();//????·?????
	DataTemp*=0.02;
	DataTemp-=273.15;//????????
	WenduZhi=SMBus_ReadMemory(SA, RAM_ACCESS|RAM_TOBJ1)*0.02-273.15;//?????±?????
	  return (WenduZhi);
}

#define TA_LEVEL    25

//ta??·??????tf???±????TBody???
//extern float  WenduZhi,TBody,DataTemp;
/*void TF_to_Tbody(void)
{

        float tf_low, tf_high = 0;
				float ta;//?·?????
				float tf;//??±????
	
				ta=DataTemp;
				tf=	WenduZhi;
        if(ta <= TA_LEVEL)

        {

                 tf_low  = 32.66 + 0.186*(ta-TA_LEVEL);

                 tf_high = 34.84 + 0.148*(ta-TA_LEVEL);

        }

        else

        {

                 tf_low  = 32.66 + 0.086*(ta-TA_LEVEL);

                 tf_high = 34.84 + 0.1*(ta-TA_LEVEL);

        }

        if((tf_low <= tf) && (tf <= tf_high))

        {

                 TBody = 36.3 + 0.5/(tf_high - tf_low)*(tf - tf_low);//????

        }

        else if(tf > tf_high)

        {

                 TBody = 36.8 + (0.829321 + 0.002364*ta)*(tf-tf_high);//????


        }

        else if(tf < tf_low)

        {

                 TBody =  36.3 + (0.551658 + 0.021525*ta)*(tf-tf_low);//????


        }

}  */