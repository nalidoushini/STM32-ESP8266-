#ifndef __OLED_H
#define __OLED_H
#include "stm32f10x.h"
#include "stdlib.h"
#define OLED_MODE 0
#define SIZE 8
#define XLevelL 0x00
#define XLevelH 0x10
#define Max_Column 128
#define Max_Row 64
#define Brightness 0xFF
#define X_WIDTH 128
#define Y_WIDTH 64
#define OLED_SCLK_Clr() GPIO_ResetBits(GPIOB, GPIO_Pin_1) // SCL
#define OLED_SCLK_Set() GPIO_SetBits(GPIOB, GPIO_Pin_1)

#define OLED_SDIN_Clr() GPIO_ResetBits(GPIOB, GPIO_Pin_0) // SDA
#define OLED_SDIN_Set() GPIO_SetBits(GPIOB, GPIO_Pin_0)

#define OLED_CMD 0
#define OLED_DATA 1

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowString(u8 x, u8 y, u8 *p, u8 Char_Size);
void OLED_ShowCHinese(u8 x, u8 y, u8 no);
#endif
