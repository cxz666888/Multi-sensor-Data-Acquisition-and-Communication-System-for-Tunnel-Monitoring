/*******************************************************************
* @Company:	WuHan GOOD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	ledctrl.c
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2016-07-05:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/

#include "ledctrl.h"
#include "memerymanage.h"
#include "packoperate.h"

///
/// \brief ledCtrlInit
/// LED初始化
///
void ledCtrlInit(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    // HEART_LED灯IO配置
    GPIO_InitStruct.GPIO_Pin = HEART_LED_PIN;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(HEART_LED_PORT, &GPIO_InitStruct);
}

///
/// \brief ledTask
/// LED任务状态机
///
void ledTask(void)
{
    if(gSysMsTick % 500 > 250)
    {
        GPIO_SetBits(HEART_LED_PORT, HEART_LED_PIN);
    }
    else
    {
        GPIO_ResetBits(HEART_LED_PORT, HEART_LED_PIN);;
    }
}

