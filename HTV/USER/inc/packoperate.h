/*******************************************************************
* @Company:	WuHan GOOD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	packoperate.h
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2016-07-05:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/

#ifndef PACKOPERATE_H
#define PACKOPERATE_H

#include "global.h"

void uartContextReset(uartContextDs *pCmdContext);

void uartPutRxChar(uartContextDs *pCmdContext, u8 curchar);

u32 dataPack(u8 *in, u8 *out, u32 len);

u32 dataUnPack(u8 *in, u8 *out, u32 len);

u8 crcCheck(u8 *p, u32 len);

#endif // PACKOPERATE_H
