
// 单片机头文件
#include "stm32f10x.h"

// 网络协议层
#include "onenet.h"

// 网络设备
#include "esp8266.h"

// C库
#include <stdio.h>

// 硬件驱动
#include "delay.h"
#include "usart.h"
#include "beep.h"
#include "fan.h"
#include "key.h"
#include "dht11.h"
#include "oled.h"
#include "mq2.h"
#include "fan_pwm.h"

// C库
#include <string.h>

#define ESP8266_ONENET_INFO "AT+CIPSTART=\"TCP\",\"mqtts.heclouds.com\",1883\r\n"

void Hardware_Init(void);
void Display_Init(void);
void Refresh_Data(void);

u8 temp, humi, fan_adj;
float mq2_vol, smog_th = 0.3;

/*
************************************************************
*	函数名称：	main
*
*	函数功能：
*
*	入口参数：	无
*
*	返回参数：	0
*
*	说明：
************************************************************
*/
int main(void)
{

	unsigned short timeCount = 0; // 发送间隔变量

	unsigned char *dataPtr = NULL;

	uint8_t smog_lock = 0;

	Hardware_Init(); // 初始化外围硬件

	ESP8266_Init(); // 初始化ESP8266

	//	UsartPrintf(USART_DEBUG, "Connect MQTTs Server...\r\n");
	OLED_Clear();
	OLED_ShowString(0, 0, "Connect MQTTs Server...", 16);
	while (ESP8266_SendCmd(ESP8266_ONENET_INFO, "CONNECT"))
		DelayXms(500);
	//	UsartPrintf(USART_DEBUG, "Connect MQTT Server Success\r\n");
	OLED_ShowString(0, 4, "Connect MQTT Server Success", 16);
	DelayXms(500);

	OLED_Clear();
	OLED_ShowString(0, 0, "Device login ...", 16);
	while (OneNet_DevLink()) // 接入OneNET
	{
		ESP8266_SendCmd(ESP8266_ONENET_INFO, "CONNECT");
		DelayXms(500);
	}

	OneNET_Subscribe();

	Display_Init();
	while (1)
	{

		if (++timeCount >= 100) // 发送间隔5s
		{
			DHT11_Read_Data(&temp, &humi);

			//			UsartPrintf(USART_DEBUG, "OneNet_SendData\r\n");
			OneNet_SendData(); // 发送数据

			timeCount = 0;
			ESP8266_Clear();

			mq2_vol = adcValueToVoltage();
			UsartPrintf(USART_DEBUG, "VOL----%.2f\r\n", mq2_vol);
		}

		dataPtr = ESP8266_GetIPD(0);
		if (dataPtr != NULL)
			OneNet_RevPro(dataPtr);

		Refresh_Data();

		/***利用smog_lock进行自锁操作，避免重复无效控制，超阈值后，只执行一次，实现蜂鸣器可以被手动按停，
		直到降到阈值以下，才解锁，进入下轮阈值检测***/
		if (mq2_vol > smog_th && smog_lock == 0)
		{
			smog_lock = 1;
			Fan_Set(FAN_ON);
			Beep_Set(BEEP_ON);
		}
		if (mq2_vol < smog_th && smog_lock == 1)
		{
			smog_lock = 0;
		}

		DelayMs(10);
	}
}
/*
************************************************************
*	函数名称：	Hardware_Init
*
*	函数功能：	硬件初始化
*
*	入口参数：	无
*
*	返回参数：	无
*
*	说明：		初始化单片机功能以及外接设备
************************************************************
*/
void Hardware_Init(void)
{

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); // 中断控制器分组设置

	Delay_Init(); // systick初始化

	Usart1_Init(115200); // 串口1，打印信息用

	Usart2_Init(115200); // 串口2，驱动ESP8266用

	Key_Init();

	Beep_Init();

	Mq2_Init();

	OLED_Init(); // 初始化OLED

	while (DHT11_Init())
	{
		//		UsartPrintf(USART_DEBUG, "DHT11 Error \r\n");
		OLED_ShowString(0, 0, "DHT11 Error", 16);
		DelayMs(1000);
	}

	Fan_Init();

	UsartPrintf(USART_DEBUG, " Hardware init OK\r\n");
	OLED_Clear();
	OLED_ShowString(0, 0, "Hardware init OK", 16);
	DelayMs(1000);
}

void Display_Init(void)
{

	OLED_Clear();

	OLED_ShowCHinese(0, 0, 1);	// 温
	OLED_ShowCHinese(18, 0, 2); // 度
	OLED_ShowCHinese(36, 0, 0); // ：
	OLED_ShowCHinese(72, 0, 3); // ℃

	OLED_ShowCHinese(0, 3, 4);		 // 湿
	OLED_ShowCHinese(18, 3, 5);		 // 度
	OLED_ShowCHinese(36, 3, 0);		 // ：
	OLED_ShowString(72, 3, "%", 16); //%

	OLED_ShowCHinese(0, 6, 10);	 // 烟
	OLED_ShowCHinese(18, 6, 11); // 雾
	OLED_ShowCHinese(36, 6, 0);	 // ：
}

void Refresh_Data(void)
{
	u8 buf[5];
	sprintf((char *)buf, "%2d", temp);
	OLED_ShowString(54, 0, buf, 16); // 温度值

	sprintf((char *)buf, "%2d", humi);
	OLED_ShowString(54, 3, buf, 16); // 湿度值

	sprintf((char *)buf, "%4.2f", mq2_vol);
	OLED_ShowString(54, 6, buf, 16); // 烟雾浓度
}
