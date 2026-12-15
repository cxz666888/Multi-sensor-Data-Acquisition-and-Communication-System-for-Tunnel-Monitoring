#include "packoperate.h"
#include "includes.h"

///
/// \brief uartContextReset
/// 清空串口的状态
///
/// \param pCmdContext
/// 串口收发数据结构
///
void uartContextReset(uartContextDs *pCmdContext)
{
    pCmdContext->rxCurPtr = pCmdContext->rxBuf;
    pCmdContext->recvPackage = FALSE;
    pCmdContext->rxLen = 0;
    pCmdContext->uartstate = eUartRecvStateIdle;
}

///
/// \brief UartPutRxChar
/// 协议包的收包加解析
///
/// \param pCmdContext
/// 串口收发数据结构
///
/// \param curchar
/// 接收到的数据
///
void uartPutRxChar(uartContextDs *pCmdContext, u8 curchar)
{
    if (pCmdContext->rxLen >= COMM_RX_BUF_SIZE)
    {
        uartContextReset(pCmdContext);
    }
    uartContextDs* uart = pCmdContext;
    *(uart->rxCurPtr)++ = curchar;
    (uart->rxLen)++;
    switch(uart->uartstate)
    {
        case eUartRecvStateIdle:
        {
            if(curchar == FRAME_HEAD_LOW)
            {
                uart->uartstate = eUartRecvStateBegin;
            }
            else
            {
                uart->rxLen = 0;
                uart->rxCurPtr = uart->rxBuf;
            }
            break;
        }
        case eUartRecvStateBegin:
        {
            if(curchar == FRAME_HEAD_HIGH)
            {
                uart->uartstate = eUartRecvStateLength;
            }
            else
            {
                uart->rxLen = 0;
                uart->rxCurPtr = uart->rxBuf;
                uart->uartstate = eUartRecvStateIdle;
            }
            break;
        }
        case eUartRecvStateLength:
        {
            uart->uartstate = eUartRecvStateData;
            break;
        }
case eUartRecvStateData:
{
    // 确保至少收到了4个字节（包含了命令字 rxBuf[3]），再做长度计算
    if (uart->rxLen >= 4)
    {
        u16 targetLen = 0;
        
        if (uart->rxBuf[3] == 0x09 || uart->rxBuf[3] == 0x0A) 
        {
            targetLen = uart->rxBuf[2] + 3; // 维持原有逻辑
        } 
        // 针对新加的姿态帧 (指令为 0x07)
        else if (uart->rxBuf[3] == 0x07)
        {
            targetLen = uart->rxBuf[2] + 5; // 帧头2 + 长度1 + 指令1 + 数据12 + 校验1 = 17
        }
        // 默认兜底逻辑，防止未知帧死锁
        else 
        {
            targetLen = uart->rxBuf[2] + 3; 
        }

        // 当接收长度精确达到目标总长度时，才认为一包完整接收完成
        if(uart->rxLen == targetLen)
        {
            uart->uartstate = eUartRecvStateBusy;
            uart->recvPackage = TRUE;
        }
    }
    break;
}
        case eUartRecvStateBusy:
        {
            *(uart->rxCurPtr)--;
            (uart->rxLen)--;
            break;
        }
    }
}

///
/// \brief DataPack
/// 数据打包
///
/// \param in
/// 原始数据
///
/// \param out
/// 打包后的数据
///
/// \param len
/// 数据长度
///
/// \return
/// 打包后数据长度
///
u32 dataPack(u8 *in, u8 *out, u32 len)
{
    u8  *ptr=out;
    u32  i;
    *ptr++ = FRAME_HEAD_LOW;
    *ptr++ = FRAME_HEAD_HIGH;
    for(i = 0;i < len;i++)
    {
       *ptr++ = in[i];
    }
    *ptr++ = crcCheck(in,len);
    return ptr - out;
}

///
/// \brief DataUnPack
/// 数据解包
///
/// \param in
/// 原.始数据
///
/// \param out
/// 解包后的数据
///
/// \param len
/// 数据长度
///
/// \return
/// 解包后数据长度
///
u32 dataUnPack(u8 *in, u8 *out, u32 len)
{
    if (len < 4) return 0;
    if (in[0] != FRAME_HEAD_LOW || in[1] != FRAME_HEAD_HIGH) return 0;
    u8 dataLen = len - 4;   // 不依赖长度字段，直接用总长计算
    if (dataLen <= 0) return 0;
    u8 crc = 0;
    for (u32 i = 2; i < len - 1; i++) crc += in[i];
    if (in[len-1] != crc) return 0;
    for (u32 i = 0; i < dataLen; i++) out[i] = in[3+i];
    return dataLen;
}


///
/// \brief crcCheck
/// crc校验
///
/// \param p
/// 校验数据
///
/// \param len
/// 数据长度
///
/// \return
/// CRC校验值
///
u8 crcCheck(u8 *p, u32 len)
{
    u8 crc = 0;
    while (len--)
    {
        crc += *p++;
    }
    return crc;
}


