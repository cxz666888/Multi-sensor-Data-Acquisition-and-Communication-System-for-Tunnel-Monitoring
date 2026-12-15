#include "encoderctrl.h"
#include "Includes.h"
#include "macro.h"

///
/// \brief EncoderConfig
/// 编码器控制器初始化
///
void encoderCtrlInit(void)
{
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
    TIM_ICInitTypeDef TIM_ICInitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    GPIO_InitStructure.GPIO_Pin = DEPTH_ENCODER_A_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEPTH_ENCODER_A_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = DEPTH_ENCODER_B_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEPTH_ENCODER_B_PORT, &GPIO_InitStructure);

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    TIM_DeInit(DEPTH_ENCODER_TIMER);
    TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);
    TIM_TimeBaseStructure.TIM_Prescaler = 0x0;
    TIM_TimeBaseStructure.TIM_Period = DEPTH_ENCODER_PPR * 4;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(DEPTH_ENCODER_TIMER, &TIM_TimeBaseStructure);
    TIM_EncoderInterfaceConfig(DEPTH_ENCODER_TIMER, TIM_EncoderMode_TI12,
            TIM_ICPolarity_BothEdge, TIM_ICPolarity_BothEdge);
    TIM_ICStructInit(&TIM_ICInitStructure);
    TIM_ICInitStructure.TIM_ICFilter = 6;
    TIM_ICInit(DEPTH_ENCODER_TIMER, &TIM_ICInitStructure);
    DEPTH_ENCODER_TIMER->CNT = 0;
    NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    TIM_ClearITPendingBit(DEPTH_ENCODER_TIMER,TIM_FLAG_Update);
    TIM_ITConfig(DEPTH_ENCODER_TIMER, TIM_IT_Update, ENABLE);
    TIM_Cmd(DEPTH_ENCODER_TIMER, ENABLE);

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);
    TIM_DeInit(GET_ENCODER_TIMER);
    TIM_TimeBaseStructure.TIM_Period = 2;
    TIM_TimeBaseStructure.TIM_Prescaler = (36000-1);
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_CenterAligned1;
    TIM_TimeBaseInit(GET_ENCODER_TIMER, &TIM_TimeBaseStructure);
    TIM_ITConfig(GET_ENCODER_TIMER,TIM_IT_Update,ENABLE );
    NVIC_InitStructure.NVIC_IRQChannel = TIM6_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 4;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    TIM_Cmd(GET_ENCODER_TIMER,ENABLE);
}

///
/// \brief TIM6_IRQHandler
/// TIM6中断服务函数，计算速度
///
void TIM6_IRQHandler(void)
{
    if(TIM_GetITStatus(GET_ENCODER_TIMER,TIM_IT_Update)!=RESET)
    {
        TIM_ClearITPendingBit(GET_ENCODER_TIMER,TIM_IT_Update);
        {
            gSystemCfg.depthEncoderData.preEncoderNum = gSystemCfg.depthEncoderData.curEncoderNum;
            gSystemCfg.depthEncoderData.curEncoderNum = DEPTH_ENCODER_TIMER->CNT;
            gSystemCfg.depthEncoderData.preCycles = gSystemCfg.depthEncoderData.curCycles;
        }
    }
}

///
/// \brief TIM1_UP_IRQHandler
/// 深度编码器溢出中断
///
void TIM2_IRQHandler(void)
{
    if(TIM_GetITStatus(DEPTH_ENCODER_TIMER,TIM_FLAG_Update)!= RESET)
    {
        TIM_ClearITPendingBit(DEPTH_ENCODER_TIMER,TIM_FLAG_Update);
        gSystemCfg.depthEncoderData.direction = (DEPTH_ENCODER_TIMER->CR1) & 0x10;
        if(gSystemCfg.depthEncoderData.direction == 0)
        {
            gSystemCfg.depthEncoderData.curCycles++;
        }
        else
        {
            gSystemCfg.depthEncoderData.curCycles--;
        }
    }
}

///
/// \brief getLineLength
///
/// 获取线长度
///
/// \return
/// 返回线长度
///
int getLineLength()
{
    int lineLength = 0;
    lineLength = gSystemCfg.depthEncoderData.curCycles * DEPTH_ENCODER_PPR + gSystemCfg.depthEncoderData.curEncoderNum / 4;
    return lineLength * -1;
}
