/**
  ******************************************************************************
  * @file    app_gamma.c
  * @brief   伽马探测器应用层: 周期请求计数率, 超时守护, 新数据转发上位机
  ******************************************************************************
  */
#include "app_gamma.h"
#include "gamma.h"
#include "usart.h"
#include "app_protocol.h"

#define GAMMA_REQ_PERIOD_MS     1000    /* 计数率请求周期(ms) */

static Gamma_HandleTypeDef hGamma;      /* 伽马探测器对象 */
static uint32_t last_req_tick = 0;      /* 上次请求时刻   */

/**
  * @brief  初始化: 绑定 USART3, 复位解析状态机与请求周期
  */
void GammaSensor_Init(void)
{
    Gamma_Init(&hGamma, &huart3);
    last_req_tick = HAL_GetTick();
}

/**
  * @brief  USART3 接收字节处理 (在 RX 完成中断上下文中调用)
  */
void GammaSensor_RxByte(uint8_t byte)
{
    Gamma_ParseByte(&hGamma, byte);
}

/**
  * @brief  伽马探测器任务 (主循环调用)
  * @param  now 当前系统 tick
  */
void GammaSensor_Task(uint32_t now)
{
    /* 1. 超时看门狗: 防止干扰导致解析状态机卡死 */
    Gamma_CheckTimeout(&hGamma);

    /* 2. 周期请求计数率 */
    if (now - last_req_tick >= GAMMA_REQ_PERIOD_MS) {
        last_req_tick = now;
        Gamma_Req_CountRate(&hGamma);
    }

    /* 3. 解析到新数据则转发上位机 */
    if (hGamma.cps_updated_flag == 1) {
        hGamma.cps_updated_flag = 0;
        Send_Gamma_Frame(hGamma.latest_cps);
    }
}
