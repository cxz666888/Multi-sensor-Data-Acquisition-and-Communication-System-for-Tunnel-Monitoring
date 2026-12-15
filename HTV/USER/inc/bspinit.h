/*******************************************************************
* @Company:	WuHan GOOD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	bspinit.h
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2017-03-25:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/

#ifndef BSPINIT_H
#define BSPINIT_H

#include "global.h"

void bspInit(void);

static void RCC_Configuration(void);

static void NVIC_Configuration(void);

static void SysTick_Configuration(void);

static void IWDG_Configuration(void);

#endif // BSP_INIT_H
