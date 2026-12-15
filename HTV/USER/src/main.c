
#include "main.h"
#include "bspinit.h"
#include "ledctrl.h"
#include "encoderctrl.h"
#include "uartctrl.h"
#include "cmdctrl.h"

///
/// \brief pSensorCmdListItem
/// 命令节点
 volatile cmdListItemDs *pSensorCmdListItem;

int a = 0;

///
/// \brief main
/// 主程序入口
///
/// \return
///
int main(void)
{
    systemInit();
    int tmp = 0;
    while (1)
    {
        FEED_DOG();
        EXTI_GenerateSWInterrupt(EXTI_Line5);
        ledTask();
        if(tmp + 10 < gSysMsTick)
        {
            sensorCmdTask();
            tmp = gSysMsTick;
        }
        else
        {
            depthTask();
        }
    }
}

///
/// \brief systemInit
/// 系统初始化
///
static void systemInit(void)
{
    gSystemCfg.depthEncoderData.curCycles = 0;
    gSystemCfg.depthEncoderData.curEncoderNum = 0;
    gSystemCfg.depthEncoderData.direction = 0;
    gSystemCfg.depthEncoderData.preCycles = 0;
    gSystemCfg.depthEncoderData.preEncoderNum = 0;
    bspInit();
    ledCtrlInit();
    encoderCtrlInit();
    cmdCtrlInit();
    uartCtrlInit();
    softInterruptInit();
    myDelay_MS(30000);
}

///
/// \brief softInterruptInit
/// 软中断初始化
///
static void softInterruptInit(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;

    GPIO_InitStructure.GPIO_Pin = SOFTWARE_INTERRUPT_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_Init(SOFTWARE_INTERRUPT_PORT, &GPIO_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource5);
    EXTI_InitStructure.EXTI_Line = EXTI_Line5;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);
}

///
/// \brief EXTI9_5_IRQHandler
/// 软中断
///
void EXTI9_5_IRQHandler(void)
{
    if (EXTI->PR & (EXTI_Line5))
    {
        EXTI_ClearITPendingBit(EXTI_Line5);
        if(gPSensorCmdListItem != NULL)
        {
            pSensorCmdListItem = gPSensorCmdListItem;
            gPSensorCmdListItem = NULL;
        }
    }
}

///
/// \brief sensorCmdTask
/// 传感器命令
///
int S_count =0;
int Leng_old = 0;
//static void sensorCmdTask(void)
//{
//    S_count++;
//    if(pSensorCmdListItem != NULL)
//    {
//        // 使用保存的原始帧
//        u8 *frame = pSensorCmdListItem->rawFrame;
//        u16 len = pSensorCmdListItem->rawLen;

//        // 只处理伽马和温度帧（指令为0x09或0x0A）
//        if(len >= 4 && frame[0]==0xFF && frame[1]==0xAA &&
//           (frame[3]==0x09 || frame[3]==0x0A))
//        {
//            frame[3] += 5;   // 0x09→0x0E, 0x0A→0x0F

//            // 重新计算校验和（从长度字段到数据区末尾）
//            u8 sum = 0;
//            for(int i = 2; i < len - 1; i++) {
//                sum += frame[i];
//            }
//            frame[len - 1] = sum;

//            // 发送
//            pSensorCmdListItem->pSendData(frame, len);
//        }

//        // 释放内存
//        myfree(pSensorCmdListItem->pCmdBuf);
//        myfree((void*)pSensorCmdListItem);
//        pSensorCmdListItem = NULL;
//    }
//}
static void sensorCmdTask(void)
{
    S_count++;
    if(pSensorCmdListItem != NULL)
    {
        u8 *frame = pSensorCmdListItem->rawFrame;
        u16 len = pSensorCmdListItem->rawLen;

        // 转发所有有效的传感器帧（帧头正确即可）
        if(len >= 4 && frame[0]==0xFF && frame[1]==0xAA)
        {
            frame[3] += 5;   // 指令加5

            u8 sum = 0;
            for(int i = 2; i < len - 1; i++) sum += frame[i];
            frame[len - 1] = sum;

            pSensorCmdListItem->pSendData(frame, len);
        }

        myfree(pSensorCmdListItem->pCmdBuf);
        myfree((void*)pSensorCmdListItem);
        pSensorCmdListItem = NULL;
    }
}

///
/// \brief depthTask
/// 深度任务
///

static void depthTask(void)
{
    
    
    u8 sendBuf[sizeof(uploadDepthCmdMsg) * 2];
    uploadDepthCmdMsg depthCmdMsg;
    depthCmdMsg.head.cmdID = 0x08;
    depthCmdMsg.head.datalength = sizeof(uploadDepthCmdMsg);
    depthCmdMsg.depth = getLineLength();
	
	  if(Leng_old == getLineLength())return;
	  Leng_old = getLineLength();
	
    int tmp = (depthCmdMsg.depth & 0x000000FF) << 24 | (depthCmdMsg.depth & 0x0000FF00U) << 8 |
              (depthCmdMsg.depth & 0x00FF0000) >> 8 | (depthCmdMsg.depth & 0xFF000000U) >> 24;
    depthCmdMsg.depth = tmp;
    int len = dataPack((u8*)(&depthCmdMsg), sendBuf, sizeof(depthCmdMsg));
    uart5Send(sendBuf,len);
}

