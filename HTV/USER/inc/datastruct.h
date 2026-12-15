/*******************************************************************
* @Company:	WuHan GOOD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	datastruct.h
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2016-07-05:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/

#ifndef DATASTRUCT_H
#define DATASTRUCT_H

#include "cmddatastruct.h"
#include "macro.h"

///
/// \brief The BOOL enum
/// 布尔类型
///
typedef enum BOOL
{
    // 假
    FALSE = 0,

    // 真
    TRUE = !FALSE
} BOOL;

///
/// \brief The eLedState enum
/// LED灯状态
///
typedef enum eLedState
{
    // LED开
    eLedStateON = 0x00,

    // LED关
    eLedStateOFF = 0x01,

    // 计数
    eLedStateCnt = 0x02,
}eLedState;

///
/// \brief The eCmdUartNO enum
/// 命令串口编号
///
typedef enum eCmdUartNO
{
    // 探头
    eCmdUartNOSensor = 0x00,

    // X86
    eCmdUartNOX86 = 0x01,

    // 计数
    eCmdUartNODefCnt = 0x02,
}eCmdUartNO;

///
/// \brief The eUartRecvState enum
/// 串口接收状态
///
typedef enum eUartRecvState
{
    // 串口空闲
    eUartRecvStateIdle = 0x00,

    // 接收起始
    eUartRecvStateBegin = 0x01,

    // 接收长度
    eUartRecvStateLength = 0x02,

    // 接收数据
    eUartRecvStateData = 0x04,

    // 接收繁忙
    eUartRecvStateBusy = 0x06,

    // 计数
    eUartRecvStateCnt = 0x07,
}eUartRecvState;


///
/// \brief The _m_mallco_dev struct
/// 内存管理控制器
///
struct _m_mallco_dev
{
    ///
    /// \brief init
    /// 初始化
    ///
    void (*init)(void);

    ///
    /// \brief init
    /// 内存使用率
    ///
    u8 (*perused)(void);

    ///
    /// \brief membase
    /// 内存池
    ///
    u8 *membase;

    ///
    /// \brief memmap
    /// 内存管理状态表
    ///
    u16 *memmap;

    ///
    /// \brief memrdy
    /// 内存管理是否就绪
    ///
    u8 memrdy;
};

///
/// \brief The uartContextDs struct
/// 串口收发数据结构
///
typedef struct uartContextDs
{
    ///
    /// \brief rxBuf
    /// 接收缓存
    ///
    u8 rxBuf[COMM_RX_BUF_SIZE];

    ///
    /// \brief rxCurPtr
    /// 当前需要放置字符的指针
    ///
    u8* rxCurPtr;

    ///
    /// \brief recvPackage
    /// 是否收到完整的包
    ///
    BOOL recvPackage;

    ///
    /// \brief rxLen
    /// 接收总长度
    ///
    u16 rxLen;

    ///
    /// \brief uartstate
    /// 串口状态
    ///
    u8  uartstate;

    ///
    /// \brief dev
    /// 设备类型
    ///
    void *dev;

    ///
    /// \brief sendData
    /// 发送数据接口
    ///
    int (*sendData)(u8* msgbuf, int msgLen);
}uartContextDs;

///
/// \brief The cmdListItemDs struct
/// 命令队列的节点数据结构
///
typedef struct cmdListItemDs
{
    ///
    /// \brief pCmdBuf
    /// 命令内容
    ///
    u8* pCmdBuf;

    ///
    /// \brief bufLength
    /// 命令内容长度
    ///
    int bufLength;

    ///
    /// \brief dev
    /// 设备
    ///
    void *dev;

    ///
    /// \brief pSendData
    /// 回复数据的函数
    ///
    int (*pSendData)(u8* msgbuf, int msgLen);

    ///
    /// \brief pContext
    /// 串口收发数据结构
    ///
    uartContextDs* pContext;
    u8 rawFrame[COMM_RX_BUF_SIZE];   // 原始帧缓冲区（足够大）
    u16 rawLen;                      // 原始帧实际长度
}cmdListItemDs;

///
/// \brief The encoderDs struct
/// 编码器数据结构
///
typedef struct encoderDs
{
    ///
    /// \brief direction
    /// 编码器方向
    ///
    u8 direction;

    ///
    /// \brief preEncoderNum
    /// 上一次记录的编码器的值
    ///
    int preEncoderNum;

    ///
    /// \brief curEncoderNum
    /// 当前的编码器的值
    ///
    int curEncoderNum;

    ///
    /// \brief preCycles
    /// 上一次记录的整圈数
    ///
    int preCycles;

    ///
    /// \brief curCycles
    /// 当前的整圈数
    ///
    int curCycles;
}encoderDs;

///
/// \brief The systemCfgDs struct
/// 系统配置数据结构
///
typedef struct systemCfgDs
{
    ///
    /// \brief depthEncoderData
    /// 编码器数据
    ///
    encoderDs depthEncoderData;
}systemCfgDs;

#endif // DATASTRUCT_H
