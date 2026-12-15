/**
  ******************************************************************************
  * @file    max31865.h
  * @brief   MAX31865 RTD-to-Digital Converter Driver Header
  * @note    Based on Maxim Integrated MAX31865 Data Sheet Rev 3
  ******************************************************************************
  */

#ifndef __MAX31865_H
#define __MAX31865_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"
#include <stdbool.h>

/* 寄存器地址定义（数据手册表1） */
#define MAX31865_CONFIG_REG      0x00
#define MAX31865_RTD_MSB_REG     0x01
#define MAX31865_RTD_LSB_REG     0x02
#define MAX31865_HIGH_FAULT_MSB  0x03
#define MAX31865_HIGH_FAULT_LSB  0x04
#define MAX31865_LOW_FAULT_MSB   0x05
#define MAX31865_LOW_FAULT_LSB   0x06
#define MAX31865_FAULT_STATUS    0x07

/* 写寄存器地址（地址最高位置1，数据手册表1） */
#define MAX31865_WRITE_CONFIG    0x80

/* 配置寄存器位定义（数据手册表2） */
#define MAX31865_CONFIG_VBIAS_ON     (1 << 7)  /* D7: VBIAS=1 ON, 0 OFF */
#define MAX31865_CONFIG_AUTO_CONVERT (1 << 6)  /* D6: 1=自动转换模式 */
#define MAX31865_CONFIG_1SHOT        (1 << 5)  /* D5: 1=单次转换（自清除） */
#define MAX31865_CONFIG_3WIRE        (1 << 4)  /* D4: 1=3线制, 0=2/4线制 */
#define MAX31865_CONFIG_FAULT_CLEAR  (1 << 1)  /* D1: 故障状态清除（自清除） */
#define MAX31865_CONFIG_FILTER_50HZ  (1 << 0)  /* D0: 1=50Hz滤波, 0=60Hz滤波 */

/* 故障检测周期控制位（数据手册表3） */
#define MAX31865_FAULT_DETECTION_AUTO    0x04  /* D3:D2 = 01b: 自动故障检测 */
#define MAX31865_FAULT_DETECTION_MANUAL1 0x08  /* D3:D2 = 10b: 手动周期1 */
#define MAX31865_FAULT_DETECTION_MANUAL2 0x0C  /* D3:D2 = 11b: 手动周期2 */

/* 故障状态寄存器位定义（数据手册表7） */
#define MAX31865_FAULT_RTD_HIGH      (1 << 7)  /* RTD电阻超过高阈值 */
#define MAX31865_FAULT_RTD_LOW       (1 << 6)  /* RTD电阻低于低阈值 */
#define MAX31865_FAULT_REFIN_HIGH    (1 << 5)  /* REFIN- > 0.85×VBIAS */
#define MAX31865_FAULT_REFIN_LOW     (1 << 4)  /* REFIN- < 0.85×VBIAS（FORCE-开路） */
#define MAX31865_FAULT_RTDIN_LOW     (1 << 3)  /* RTDIN- < 0.85×VBIAS（FORCE-开路） */
#define MAX31865_FAULT_OV_UV         (1 << 2)  /* 过压/欠压故障 */


#define READ_ID               0x40000091
#define READ_STATUS_SUMMARY   0x180000E5
/* RTD类型定义 */
typedef enum {
    RTD_PT100 = 100,   /* PT100 RTD, 0°C时电阻100Ω */
    RTD_PT1000 = 1000  /* PT1000 RTD, 0°C时电阻1000Ω */
} RTD_Type;

/* 接线方式 */
typedef enum {
    WIRE_2_OR_4 = 0,   /* 2线或4线制 */
    WIRE_3 = 1         /* 3线制 */
} WireConfiguration;

/* 滤波器设置 */
typedef enum {
    FILTER_60HZ = 0,   /* 60Hz工频抑制 */
    FILTER_50HZ = 1    /* 50Hz工频抑制 */
} FilterSetting;

/* 转换模式 */
typedef enum {
    CONV_MODE_NORMAL_OFF = 0,  /* 正常关闭模式，单次转换 */
    CONV_MODE_AUTO = 1         /* 自动连续转换模式 */
} ConversionMode;

/* 设备结构体 */
typedef struct {
    SPI_HandleTypeDef *hspi;      /* SPI句柄 */
    GPIO_TypeDef *cs_port;        /* 片选引脚端口 */
    uint16_t cs_pin;              /* 片选引脚编号 */
    
    /* 配置参数 */
    RTD_Type rtd_type;            /* RTD类型 */
    uint16_t r_ref;               /* 参考电阻值（单位：Ω） */
    WireConfiguration wire_config;/* 接线方式 */
    FilterSetting filter;         /* 滤波器设置 */
    ConversionMode conv_mode;     /* 转换模式 */
    
    /* 状态标志 */
    uint8_t fault_status;         /* 故障状态 */
    bool is_initialized;          /* 初始化标志 */
} MAX31865_HandleTypeDef;

/* ----------------- 函数原型声明 ----------------- */

HAL_StatusTypeDef MAX31865_Init(MAX31865_HandleTypeDef *hmax,
                                SPI_HandleTypeDef *hspi,
                                GPIO_TypeDef *cs_port,
                                uint16_t cs_pin,
                                RTD_Type rtd_type,
                                uint16_t r_ref,
                                WireConfiguration wire_config,
                                FilterSetting filter);

HAL_StatusTypeDef MAX31865_ReadRawRTD(MAX31865_HandleTypeDef *hmax, uint16_t *rtd_value);
HAL_StatusTypeDef MAX31865_ReadResistance(MAX31865_HandleTypeDef *hmax, float *resistance);
HAL_StatusTypeDef MAX31865_ReadTemperatureApprox(MAX31865_HandleTypeDef *hmax, float *temperature);
HAL_StatusTypeDef MAX31865_ReadTemperaturePrecise(MAX31865_HandleTypeDef *hmax, float *temperature);
HAL_StatusTypeDef MAX31865_ReadAll(MAX31865_HandleTypeDef *hmax,
                                   float *resistance,
                                   float *temp_approx,
                                   float *temp_precise);
HAL_StatusTypeDef MAX31865_ReadFaultStatus(MAX31865_HandleTypeDef *hmax, uint8_t *fault_status);
HAL_StatusTypeDef MAX31865_ClearFaultStatus(MAX31865_HandleTypeDef *hmax);
HAL_StatusTypeDef MAX31865_StartOneShotConversion(MAX31865_HandleTypeDef *hmax);
HAL_StatusTypeDef MAX31865_IsDataReady(MAX31865_HandleTypeDef *hmax, bool *is_ready);

/* 辅助函数 */
 HAL_StatusTypeDef MAX31865_WriteRegister(MAX31865_HandleTypeDef *hmax, uint8_t reg, uint8_t data);
 HAL_StatusTypeDef MAX31865_ReadRegister(MAX31865_HandleTypeDef *hmax, uint8_t reg, uint8_t *data);
 void MAX31865_CS_Enable(MAX31865_HandleTypeDef *hmax);
void MAX31865_CS_Disable(MAX31865_HandleTypeDef *hmax);

#ifdef __cplusplus
}
#endif

#endif /* __MAX31865_H */

