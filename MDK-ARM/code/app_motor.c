/**
  ******************************************************************************
  * @file    app_motor.c
  * @brief   电机与 LED 控制
  * @note    电机: TIM3 CH1 PWM 调速, PB5 (MOTO_PHS) 控制方向
  *          LED : TIM2 CH1 PWM 调光
  ******************************************************************************
  */
#include "app_motor.h"
#include "tim.h"

#define MOTOR_SPEED_MAX      100     /* 速度限幅 (%) */
#define MOTOR_TIME_UNIT_MS   4       /* 上位机命令时间字段单位: 4ms/LSB */

/* 定时停机管理 */
static uint32_t motor_stop_tick = 0;    /* 定时停机时刻 (系统 tick)   */
static uint8_t  motor_timed_flag = 0;   /* 1=定时停机已使能           */

/**
  * @brief  设置电机速度与方向
  * @param  speed -100~100, 正值正转, 负值反转, 0 停止
  */
void Motor_SetSpeed(int16_t speed)
{
    if (speed > MOTOR_SPEED_MAX)   speed = MOTOR_SPEED_MAX;
    if (speed < -MOTOR_SPEED_MAX)  speed = -MOTOR_SPEED_MAX;

    if (speed >= 0) {                                   /* 正转(或停止) */
        HAL_GPIO_WritePin(MOTO_PHS_GPIO_Port, MOTO_PHS_Pin, GPIO_PIN_RESET);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, speed);
    } else {                                            /* 反转 */
        HAL_GPIO_WritePin(MOTO_PHS_GPIO_Port, MOTO_PHS_Pin, GPIO_PIN_SET);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, (uint16_t)(-speed));
    }
}

/**
  * @brief  处理上位机 0x0C 电机控制命令
  * @param  dir     方向: 0x01=正转 0x10=反转, 其他值停车
  * @param  pwm     速度 0~100
  * @param  time_h  运行时长高字节 (单位 4ms, 0=持续运行)
  * @param  time_l  运行时长低字节
  */
void Motor_CmdRun(uint8_t dir, uint8_t pwm, uint8_t time_h, uint8_t time_l)
{
    int16_t target_speed = pwm;

    if (target_speed > MOTOR_SPEED_MAX) target_speed = MOTOR_SPEED_MAX;

    if (dir == 0x10) {                                  /* 反转 */
        target_speed = -target_speed;
    } else if (dir != 0x01) {                           /* 非法方向: 停车 */
        Motor_SetSpeed(0);
        motor_timed_flag = 0;
        return;
    }

    Motor_SetSpeed(target_speed);

    uint16_t time_val = (uint16_t)(((uint16_t)time_h << 8) | time_l);
    if (time_val > 0 && pwm > 0) {                      /* 使能定时停机 */
        motor_stop_tick = HAL_GetTick() + (uint32_t)time_val * MOTOR_TIME_UNIT_MS;
        motor_timed_flag = 1;
    } else {
        motor_timed_flag = 0;
    }
}

/**
  * @brief  定时停机检查 (主循环调用, 到时自动停车)
  */
void Motor_TimedStopTask(void)
{
    if (motor_timed_flag && HAL_GetTick() >= motor_stop_tick) {
        Motor_SetSpeed(0);
        motor_timed_flag = 0;
    }
}

/**
  * @brief  设置 LED 亮度
  * @param  duty 0~100, 自动限幅
  */
void Led_SetBrightness(uint8_t duty)
{
    if (duty > 100) duty = 100;
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, duty);
}
