#include "cmdctrl.h"
#include "memerymanage.h"
#include "packoperate.h"
#include "uartctrl.h"
#include "global.h"

///
/// \brief gCmdUartContext
/// 命令端口
///
uartContextDs gCmdUartContext[eCmdUartNODefCnt];

///
/// \brief cmdCtrlInit
/// 命令初始化
///
void cmdCtrlInit(void)
{
    gCmdUartContext[eCmdUartNOSensor].dev = (void*)USART3;//接受传感器的数据
    gCmdUartContext[eCmdUartNOSensor].sendData = uart5Send;//发送数据给上位机
    gCmdUartContext[eCmdUartNOX86].dev = (void*)UART5;
    gCmdUartContext[eCmdUartNOX86].sendData = uart3Send;
    uartContextReset(&(gCmdUartContext[eCmdUartNOSensor]));
}

///
/// \brief cmdTask
/// 命令任务
///
/// \param pUart
/// 串口结构
///
void cmdTask(uartContextDs *pUart)
{
    cmdListItemDs *pCmdListItem;
    pCmdListItem = (cmdListItemDs *)mymalloc(sizeof(cmdListItemDs));
    if (pCmdListItem != NULL)
    {
        pCmdListItem->pCmdBuf = (u8*)mymalloc(pUart->rxLen);
        if (pCmdListItem->pCmdBuf != NULL)
        {
            pCmdListItem->bufLength = dataUnPack(pUart->rxBuf, pCmdListItem->pCmdBuf, pUart->rxLen);
            pCmdListItem->pSendData = pUart->sendData;
            pCmdListItem->dev = pUart->dev;
            pCmdListItem->pContext = pUart;

            // ★ 保存原始帧副本（在重置之前）
            pCmdListItem->rawLen = pUart->rxLen;
            if (pCmdListItem->rawLen > COMM_RX_BUF_SIZE) pCmdListItem->rawLen = COMM_RX_BUF_SIZE;
            memcpy(pCmdListItem->rawFrame, pUart->rxBuf, pCmdListItem->rawLen);

            doCmd(pCmdListItem);
            uartContextReset(pUart);   // 重置串口上下文
        }
        else
        {
            myfree(pCmdListItem);
            uartContextReset(pUart);
        }
    }
    else
    {
        uartContextReset(pUart);
    }
}

///
/// \brief doCmd
/// 处理命令
///
/// \param pCmdListItem
/// 命令节点
///
static inline void doCmd(cmdListItemDs *pCmdListItem)
{
    if(gPSensorCmdListItem != NULL)
    {
        myfree(gPSensorCmdListItem->pCmdBuf);
        myfree((void*)gPSensorCmdListItem);
        gPSensorCmdListItem = NULL;
    }
    gPSensorCmdListItem = pCmdListItem;
}
