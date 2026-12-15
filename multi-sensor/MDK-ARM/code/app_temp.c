/**
  ******************************************************************************
  * @file    app_temp.c
  * @brief   MAX31865 高精度温度采集应用层
  * @note    非阻塞三态状态机: 启动单次转换 -> 等待转换完成 -> 读取并上报,
  *          周期由 TEMP_CONV_WAIT_MS 决定 (PT100 + 50Hz 滤波约需 52~62ms)
  ******************************************************************************
  */
#include "app_temp.h"
#include "max31865.h"
#include "spi.h"
#include "app_protocol.h"

#define TEMP_CONV_WAIT_MS   500     /* 单次转换等待时间(ms), 兼容 50Hz 滤波 */
#define TEMP_BIAS_SETTLE_MS 20      /* 上电后偏置电压稳定等待时间(ms)       */

/* 温度采集状态机 */
typedef enum {
    TEMP_IDLE = 0,                      /* 空闲, 可启动转换   */
    TEMP_WAIT_CONV,                     /* 等待转换完成       */
    TEMP_READ                           /* 读取温度并上报     */
} TempState_TypeDef;

static MAX31865_HandleTypeDef hmax31865;        /* MAX31865 器件句柄 */
static TempState_TypeDef temp_state = TEMP_IDLE;
static uint32_t temp_conv_start_tick = 0;       /* 转换启动时刻      */

/**
  * @brief  初始化 MAX31865: SPI2 + PB12 片选, PT100, 430Ω 参考电阻, 3 线制
  */
void TempSensor_Init(void)
{
    if (MAX31865_Init(&hmax31865,
                      &hspi2,
                      MAX31865_CS_GPIO_Port,
                      MAX31865_CS_Pin,
                      RTD_PT100,
                      430,
                      WIRE_3,
                      FILTER_50HZ) == HAL_OK) {
        HAL_Delay(TEMP_BIAS_SETTLE_MS);             /* 等待偏置电压稳定 */
    }
}

/**
  * @brief  温度采集任务 (主循环调用, 无阻塞)
  */
void TempSensor_Task(void)
{
    switch (temp_state) {
    case TEMP_IDLE:                                 /* 启动一次单次转换 */
        if (MAX31865_StartOneShotConversion(&hmax31865) == HAL_OK) {
            temp_conv_start_tick = HAL_GetTick();
            temp_state = TEMP_WAIT_CONV;
        }
        break;

    case TEMP_WAIT_CONV:                            /* 等待转换完成 */
        if (HAL_GetTick() - temp_conv_start_tick >= TEMP_CONV_WAIT_MS) {
            temp_state = TEMP_READ;
        }
        break;

    case TEMP_READ: {                               /* 读取并上报 */
        uint8_t fault_status;
        float resistance, temp_approx, temp_precise;

        MAX31865_ReadFaultStatus(&hmax31865, &fault_status);
        if (fault_status == 0) {
            if (MAX31865_ReadAll(&hmax31865, &resistance, &temp_approx, &temp_precise) == HAL_OK) {
                Send_Temperature_Frame(temp_precise);
            }
        } else {
            MAX31865_ClearFaultStatus(&hmax31865);  /* 清除故障后重新转换 */
        }
        temp_state = TEMP_IDLE;
        break;
    }

    default:
        temp_state = TEMP_IDLE;
        break;
    }
}
