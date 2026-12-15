/*******************************************************************
* @Company:	WuHan GOOD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	cmdctrl.h
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2016-07-05:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/

#ifndef CMDCTRL_H
#define CMDCTRL_H

#include "global.h"

void cmdCtrlInit(void);

void cmdTask(uartContextDs *pUart);

static inline void doCmd(cmdListItemDs *pCmdListItem);

#endif	// CMDCTRL_H
