/**
  ******************************************************************************
  * @file    app_motor.h
  * @brief   电机 (TIM3 CH1 + PB5 方向) 与 LED 亮度 (TIM2 CH1) 控制
  ******************************************************************************
  */

#ifndef __APP_MOTOR_H
#define __APP_MOTOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

void Motor_SetSpeed(int16_t speed);     /* 设置电机速度 -100~100 (%) */
void Motor_CmdRun(uint8_t dir, uint8_t pwm, uint8_t time_h, uint8_t time_l);
void Motor_TimedStopTask(void);         /* 主循环调用: 定时停机检查 */
void Led_SetBrightness(uint8_t duty);   /* 设置 LED 亮度 0~100 (%) */

#ifdef __cplusplus
}
#endif

#endif /* __APP_MOTOR_H */
