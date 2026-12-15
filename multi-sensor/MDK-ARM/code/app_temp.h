/**
  ******************************************************************************
  * @file    app_temp.h
  * @brief   MAX31865 高精度温度采集应用层
  ******************************************************************************
  */

#ifndef __APP_TEMP_H
#define __APP_TEMP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

void TempSensor_Init(void);             /* MAX31865 初始化 */
void TempSensor_Task(void);             /* 主循环调用: 采集状态机, 自动上报温度帧 */

#ifdef __cplusplus
}
#endif

#endif /* __APP_TEMP_H */
