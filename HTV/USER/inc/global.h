/*******************************************************************
* @Company:	WuHan GOOD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	global.h
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2016-07-05:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/
#ifndef GLOBAL_H
#define GLOBAL_H

#include "datastruct.h"

// 软件版本号
extern u32 gSoftMajorVersion ;
extern u32 gSoftMinorVersion;
extern u32 gSoftRevisionVersion;
extern u32 gSoftBuildVersion ;

// 硬件版本号
extern u32 gHardMajorVersion;
extern u32 gHardMinorVersion ;
extern u32 gHardRevisionVersion;
extern u32 gHardBuildVersion ;

///
/// \brief debugPrintEnable
/// 打印输出
///
extern BOOL debugPrintEnable ;

///
/// \brief gCmdUartContext
/// 命令端口
///
extern uartContextDs gCmdUartContext[eCmdUartNODefCnt];

///
/// \brief gPSensorCmdListItem
/// 命令节点
///
extern cmdListItemDs *gPSensorCmdListItem;

///
/// \brief gSysMsTick
/// 系统时钟
///
extern u32 gSysMsTick;

///
/// \brief gSystemCfg
/// 系统配置
///
extern systemCfgDs gSystemCfg;


#define gHardVersion() ((gHardMajorVersion << 24) + (gHardMinorVersion << 16) + (gHardRevisionVersion << 8) + gHardBuildVersion)
#define gSoftVersion() ((gSoftMajorVersion << 24) + (gSoftMinorVersion << 16) + (gSoftRevisionVersion << 8) + gSoftBuildVersion)

#define HTV_DEBUG
#ifdef HTV_DEBUG
#define debugPrint(format, ...) do{if(debugPrintEnable == FALSE){break;} printf("file:%s func:%s line:%d\r\n", __FILE__, __FUNCTION__, __LINE__); printf(format, ##__VA_ARGS__);printf("\r\n");}while(0)
#define debugMsg(format, ...) do{if(debugPrintEnable == FALSE){break;} printf("file:%s func:%s line:%d\r\n", __FILE__, __FUNCTION__, __LINE__); debugMsgAct(format, ##__VA_ARGS__);}while(0)
#else
#define debugPrint(format, ...)
#define debugMsg(format, ...)
#endif

void Delay_US(u16 nCount);

void Delay_MS(u16 nCount);

void myDelay_MS(int time);

void debugMsgAct(void *msgBuf, int msgLen);

int debugPrintAct(const char * format, ...);
#endif // GLOBAL_H
