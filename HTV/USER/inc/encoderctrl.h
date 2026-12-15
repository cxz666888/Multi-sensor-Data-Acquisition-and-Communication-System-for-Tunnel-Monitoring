/*******************************************************************
* @Company:	WuHan GOOD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	encoderctrl.h
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2016-07-05:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/

#ifndef ENCODERCTRL_H
#define ENCODERCTRL_H

#include "global.h"
#include "main.h"
#include "memerymanage.h"
#include "packoperate.h"
#include "cmddatastruct.h"
#include "macro.h"
#include "datastruct.h"

void encoderCtrlInit(void);

int getLineLength(void);

#endif  // ENCODERCTRL_H
