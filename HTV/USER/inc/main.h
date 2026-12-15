/*******************************************************************
* @Company:	WuHan GOOD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	main.h
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2016-07-05:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/
#ifndef MAIN_H
#define MAIN_H

#include "global.h"

static void systemInit(void);

static void softInterruptInit(void);

static void sensorCmdTask(void);

static void depthTask(void);

#endif // MAIN_H
