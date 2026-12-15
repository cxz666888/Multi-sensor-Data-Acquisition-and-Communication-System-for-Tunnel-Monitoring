/*******************************************************************
* @Company:	WuHan GOOD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	cmddatastruct.h
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2016-07-05:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/
#ifndef CMDDATASTRUCT_H
#define CMDDATASTRUCT_H

#include "includes.h"

#pragma pack(1)
///
/// \brief The packHead struct
/// 包头
///
typedef struct packHead
{
    ///
    /// \brief datalength
    /// 命令长度
    ///
    u8 datalength;

    ///
    /// \brief cmdID
    /// 命令ID
    ///
    u8 cmdID;
}packHead;

///
/// \brief The uploadDepthCmdMsg struct
/// 上传深度的命令包
///
typedef struct uploadDepthCmdMsg
{
    ///
    /// \brief head
    /// 包头
    ///
    packHead head;

    ///
    /// \brief depth
    /// 当前深度，脉冲数
    ///
    int depth;
}uploadDepthCmdMsg;

///
/// \brief The uploadAxisCmdMsg struct
/// 上传十轴的命令包
///
typedef struct uploadAxisCmdMsg
{
    ///
    /// \brief head
    /// 包头
    ///
    packHead head;

    ///
    /// \brief accX
    /// 加速度X
    ///
    short accX;

    ///
    /// \brief accY
    /// 加速度Y
    ///
    short accY;

    ///
    /// \brief accZ
    /// 加速度Z
    ///
    short accZ;

    ///
    /// \brief magX
    /// 磁场X
    ///
    short magX;

    ///
    /// \brief magY
    /// 磁场Y
    ///
    short magY;

    ///
    /// \brief magZ
    /// 磁场Z
    ///
    short magZ;
 }uploadAxisCmdMsg;
#pragma pack()

#endif // CMDDATASTRUCT_H
