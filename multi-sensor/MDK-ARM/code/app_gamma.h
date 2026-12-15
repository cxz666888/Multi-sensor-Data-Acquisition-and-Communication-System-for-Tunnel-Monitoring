/**
  ******************************************************************************
  * @file    app_gamma.h
  * @brief   伽马探测器应用层 (驱动见 gamma.c)
  ******************************************************************************
  */

#ifndef __APP_GAMMA_H
#define __APP_GAMMA_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

void GammaSensor_Init(void);            /* 绑定 USART3 并复位请求周期 */
void GammaSensor_RxByte(uint8_t byte);  /* ISR: 送入 USART3 收到的 1 字节 */
void GammaSensor_Task(uint32_t now);    /* 主循环调用: 周期请求 + 数据转发 */

#ifdef __cplusplus
}
#endif

#endif /* __APP_GAMMA_H */
