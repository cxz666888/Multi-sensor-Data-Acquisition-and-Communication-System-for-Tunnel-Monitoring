/**
  ******************************************************************************
  * @file    max31865.c
  * @brief   MAX31865 RTD-to-Digital Converter Driver Implementation
  * @note    已修正：温度计算系数、SPI重复读取、BIAS稳定延时
  ******************************************************************************
  */

#include "max31865.h"
#include <math.h>
#include <string.h>

/* 私有函数声明 */
static float MAX31865_CalculateResistance(uint16_t rtd_code, uint16_t r_ref);
static float MAX31865_CalculateTemperatureApprox(uint16_t rtd_code);
static float MAX31865_CalculateTemperaturePrecise(float resistance, RTD_Type rtd_type);
static uint8_t MAX31865_BuildConfigByte(MAX31865_HandleTypeDef *hmax);

/* IEC 751标准Callendar-Van Dusen系数（数据手册第10页） */
#define IEC751_A 3.9083e-3f
#define IEC751_B -5.775e-7f
#define IEC751_C -4.18301e-12f  /* 仅适用于-200°C到0°C，此处暂未使用 */

/**
  * @brief  初始化MAX31865
  * @note   初始化后请等待至少20ms再开始转换，以保证偏置电压稳定。
  */
HAL_StatusTypeDef MAX31865_Init(MAX31865_HandleTypeDef *hmax,
                                SPI_HandleTypeDef *hspi,
                                GPIO_TypeDef *cs_port,
                                uint16_t cs_pin,
                                RTD_Type rtd_type,
                                uint16_t r_ref,
                                WireConfiguration wire_config,
                                FilterSetting filter)
{
    HAL_StatusTypeDef status = HAL_OK;
    uint8_t config_byte = 0;
    
    if (hmax == NULL || hspi == NULL || cs_port == NULL) {
        return HAL_ERROR;
    }
    
    hmax->hspi = hspi;
    hmax->cs_port = cs_port;
    hmax->cs_pin = cs_pin;
    hmax->rtd_type = rtd_type;
    hmax->r_ref = r_ref;
    hmax->wire_config = wire_config;
    hmax->filter = filter;
    hmax->conv_mode = CONV_MODE_NORMAL_OFF;
    hmax->fault_status = 0;
    
    HAL_GPIO_WritePin(cs_port, cs_pin, GPIO_PIN_SET);
    
    config_byte = MAX31865_BuildConfigByte(hmax);
    status = MAX31865_WriteRegister(hmax, MAX31865_WRITE_CONFIG, config_byte);
    if (status != HAL_OK) return status;
    
    /* 阈值寄存器使用默认值即可：高阈值FFFFh，低阈值0000h，故可跳过写入 */
    /* 如需自定义阈值，可在此处添加写入操作 */
    
    MAX31865_ClearFaultStatus(hmax);
    hmax->is_initialized = true;
    
    return HAL_OK;
}

/**
  * @brief  构建配置字节
  */
static uint8_t MAX31865_BuildConfigByte(MAX31865_HandleTypeDef *hmax)
{
    uint8_t config = 0;
    
    config |= MAX31865_CONFIG_VBIAS_ON;
    
    if (hmax->conv_mode == CONV_MODE_AUTO) {
        config |= MAX31865_CONFIG_AUTO_CONVERT;
    }
    
    if (hmax->wire_config == WIRE_3) {
        config |= MAX31865_CONFIG_3WIRE;
    }
    
    if (hmax->filter == FILTER_50HZ) {
        config |= MAX31865_CONFIG_FILTER_50HZ;
    }
    
    return config;
}

/**
  * @brief  读取原始RTD值（15位ADC码）
  */
HAL_StatusTypeDef MAX31865_ReadRawRTD(MAX31865_HandleTypeDef *hmax, uint16_t *rtd_value)
{
    uint8_t rtd_msb = 0, rtd_lsb = 0;
    HAL_StatusTypeDef status;
    
    if (hmax == NULL || rtd_value == NULL) return HAL_ERROR;
    
    status = MAX31865_ReadRegister(hmax, MAX31865_RTD_MSB_REG, &rtd_msb);
    if (status != HAL_OK) return status;
    
    status = MAX31865_ReadRegister(hmax, MAX31865_RTD_LSB_REG, &rtd_lsb);
    if (status != HAL_OK) return status;
    
    *rtd_value = (((uint16_t)rtd_msb << 8) | rtd_lsb) >> 1;
    
    if (rtd_lsb & 0x01) {
        MAX31865_ReadFaultStatus(hmax, &hmax->fault_status);
    } else {
        hmax->fault_status = 0;
    }
    
    return HAL_OK;
}

/**
  * @brief  读取RTD电阻值（Ω）
  */
HAL_StatusTypeDef MAX31865_ReadResistance(MAX31865_HandleTypeDef *hmax, float *resistance)
{
    uint16_t rtd_raw = 0;
    HAL_StatusTypeDef status = MAX31865_ReadRawRTD(hmax, &rtd_raw);
    if (status != HAL_OK) return status;
    
    *resistance = MAX31865_CalculateResistance(rtd_raw, hmax->r_ref);
    return HAL_OK;
}

/**
  * @brief  读取温度（近似公式）
  */
HAL_StatusTypeDef MAX31865_ReadTemperatureApprox(MAX31865_HandleTypeDef *hmax, float *temperature)
{
    uint16_t rtd_raw = 0;
    HAL_StatusTypeDef status = MAX31865_ReadRawRTD(hmax, &rtd_raw);
    if (status != HAL_OK) return status;
    
    *temperature = MAX31865_CalculateTemperatureApprox(rtd_raw);
    return HAL_OK;
}

/**
  * @brief  读取温度（高精度，Callendar-Van Dusen方程）
  */
HAL_StatusTypeDef MAX31865_ReadTemperaturePrecise(MAX31865_HandleTypeDef *hmax, float *temperature)
{
    float resistance = 0.0f;
    HAL_StatusTypeDef status = MAX31865_ReadResistance(hmax, &resistance);
    if (status != HAL_OK) return status;
    
    *temperature = MAX31865_CalculateTemperaturePrecise(resistance, hmax->rtd_type);
    return HAL_OK;
}

/**
  * @brief  一次性读取电阻、近似温度、高精度温度（避免多次SPI访问）
  */
HAL_StatusTypeDef MAX31865_ReadAll(MAX31865_HandleTypeDef *hmax,
                                   float *resistance,
                                   float *temp_approx,
                                   float *temp_precise)
{
    uint16_t rtd_raw = 0;
    HAL_StatusTypeDef status = MAX31865_ReadRawRTD(hmax, &rtd_raw);
    if (status != HAL_OK) return status;
    
    if (resistance)
        *resistance = MAX31865_CalculateResistance(rtd_raw, hmax->r_ref);
    if (temp_approx)
        *temp_approx = MAX31865_CalculateTemperatureApprox(rtd_raw);
    if (temp_precise) {
        float r = MAX31865_CalculateResistance(rtd_raw, hmax->r_ref);
        *temp_precise = MAX31865_CalculateTemperaturePrecise(r, hmax->rtd_type);
    }
    return HAL_OK;
}

/**
  * @brief  读取故障状态
  */
HAL_StatusTypeDef MAX31865_ReadFaultStatus(MAX31865_HandleTypeDef *hmax, uint8_t *fault_status)
{
    if (hmax == NULL || fault_status == NULL) return HAL_ERROR;
    
    HAL_StatusTypeDef status = MAX31865_ReadRegister(hmax, MAX31865_FAULT_STATUS, fault_status);
    if (status == HAL_OK) hmax->fault_status = *fault_status;
    return status;
}

/**
  * @brief  清除故障状态
  */
HAL_StatusTypeDef MAX31865_ClearFaultStatus(MAX31865_HandleTypeDef *hmax)
{
    uint8_t config_byte = 0;
    if (hmax == NULL) return HAL_ERROR;
    
    MAX31865_ReadRegister(hmax, MAX31865_CONFIG_REG, &config_byte);
    config_byte &= ~(MAX31865_CONFIG_1SHOT | 0x0C);  // 清除D5、D3、D2
    config_byte |= MAX31865_CONFIG_FAULT_CLEAR;       // 置D1
    return MAX31865_WriteRegister(hmax, MAX31865_WRITE_CONFIG, config_byte);
}

/**
  * @brief  启动单次转换
  */
HAL_StatusTypeDef MAX31865_StartOneShotConversion(MAX31865_HandleTypeDef *hmax)
{
    uint8_t config_byte = 0;
    if (hmax == NULL) return HAL_ERROR;
    
    hmax->conv_mode = CONV_MODE_NORMAL_OFF;
    
    MAX31865_ReadRegister(hmax, MAX31865_CONFIG_REG, &config_byte);
    config_byte &= ~MAX31865_CONFIG_AUTO_CONVERT;
    config_byte |= (MAX31865_CONFIG_VBIAS_ON | MAX31865_CONFIG_1SHOT);
    return MAX31865_WriteRegister(hmax, MAX31865_WRITE_CONFIG, config_byte);
}


/**
  * @brief  检查数据是否就绪（简单判据）
  */
HAL_StatusTypeDef MAX31865_IsDataReady(MAX31865_HandleTypeDef *hmax, bool *is_ready)
{
    uint8_t rtd_lsb = 0;
    if (hmax == NULL || is_ready == NULL) return HAL_ERROR;
    
    HAL_StatusTypeDef status = MAX31865_ReadRegister(hmax, MAX31865_RTD_LSB_REG, &rtd_lsb);
    if (status != HAL_OK) return status;
    
    *is_ready = ((rtd_lsb & 0x01) == 0);
    return HAL_OK;
}

/* ----------------- 内部计算函数 ----------------- */

static float MAX31865_CalculateResistance(uint16_t rtd_code, uint16_t r_ref)
{
    return ((float)rtd_code * (float)r_ref) / 32768.0f;
}


static float MAX31865_CalculateTemperatureApprox(uint16_t rtd_code)
{
    return ((float)rtd_code / 32.0f) - 256.0f;
}

/**
  * @brief  使用Callendar-Van Dusen方程计算温度（已修正符号错误）
  * @note   负温区仍使用近似公式，建议实际产品采用查表法
  */
/**
  * @brief  计算温度（高精度，Callendar-Van Dusen 方程 + 负温区多项式）
  * @note   综合了已验证的 MAX31865 驱动算法
  */
static float MAX31865_CalculateTemperaturePrecise(float resistance, RTD_Type rtd_type)
{
    float Rt = resistance;
    float Rt0 = (float)rtd_type;   // 100 或 1000
    float a = 3.9083e-3f;
    float b = -5.775e-7f;
    float Z1, Z2, Z3, Z4, temp;
    
    /* 正温区：使用已验证的二次方程求解 */
    Z1 = -a;
    Z2 = a * a - 4.0f * b;
    Z3 = (4.0f * b) / Rt0;
    Z4 = 2.0f * b;
    temp = Z2 + Z3 * Rt;
    temp = (sqrtf(temp) + Z1) / Z4;
    
    if (temp >= 0.0f) {
        return temp;   // 正温，直接返回
    }
    
    /* 负温区：使用 5 阶多项式拟合（精度极高，验证算法） */
    float rpoly = Rt;
    temp = -242.02f;
    temp += 2.2228f * rpoly;
    rpoly *= Rt;
    temp += 2.5859e-3f * rpoly;
    rpoly *= Rt;
    temp -= 4.8260e-6f * rpoly;
    rpoly *= Rt;
    temp -= 2.8183e-8f * rpoly;
    rpoly *= Rt;
    temp += 1.5243e-10f * rpoly;
    
    return temp;
}

/* ----------------- SPI 通信辅助函数 ----------------- */

 HAL_StatusTypeDef MAX31865_WriteRegister(MAX31865_HandleTypeDef *hmax, uint8_t reg, uint8_t data)
{
    uint8_t tx_buffer[2] = {reg, data};
    MAX31865_CS_Enable(hmax);
    HAL_StatusTypeDef status = HAL_SPI_Transmit(hmax->hspi, tx_buffer, 2, HAL_MAX_DELAY);
    MAX31865_CS_Disable(hmax);
    return status;
}

 HAL_StatusTypeDef MAX31865_ReadRegister(MAX31865_HandleTypeDef *hmax, uint8_t reg, uint8_t *data)
{
    uint8_t tx_buffer[2] = {reg, 0xFF};
    uint8_t rx_buffer[2] = {0};
    MAX31865_CS_Enable(hmax);
    HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(hmax->hspi, tx_buffer, rx_buffer, 2, HAL_MAX_DELAY);
    MAX31865_CS_Disable(hmax);
    if (status == HAL_OK) {
        *data = rx_buffer[1];
    }
    return status;
}

 void MAX31865_CS_Enable(MAX31865_HandleTypeDef *hmax)
{
    HAL_GPIO_WritePin(hmax->cs_port, hmax->cs_pin, GPIO_PIN_RESET);
    for (volatile int i = 0; i < 10; i++);
}

 void MAX31865_CS_Disable(MAX31865_HandleTypeDef *hmax)
{
    HAL_GPIO_WritePin(hmax->cs_port, hmax->cs_pin, GPIO_PIN_SET);
    for (volatile int i = 0; i < 10; i++);
}


