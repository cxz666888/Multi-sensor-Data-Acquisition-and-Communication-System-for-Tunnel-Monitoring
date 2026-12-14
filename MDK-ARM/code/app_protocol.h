/**
  ******************************************************************************
  * @file    app_protocol.h
  * @brief   上位机串口协议层 (USART2) 对外接口
  * @note    帧格式: 0xFF | 0xAA(上位机)/0xAB(IM948) | len | cmd | data... | sum
  *          len = cmd + data 的字节数
  *          sum = len 字节至最后一个 data 字节的累加和 (取低 8 位)
  ******************************************************************************
  */

#ifndef __APP_PROTOCOL_H
#define __APP_PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* --------------------- 协议收发 --------------------- */
void Protocol_RxByte(uint8_t byte);         /* ISR: 送入 USART2 收到的 1 字节 */
void Protocol_ProcessCmd(void);             /* 主循环: 处理缓存的命令帧 */
void Protocol_TxCpltISR(void);              /* ISR: DMA 发送完成, 释放忙标志 */
void Protocol_SendFrame(const uint8_t *data, uint16_t size); /* DMA 安全发送 */

/* --------------------- 上行数据帧 --------------------- */
void Send_Attitude_Frame(float ang_x, float ang_y, float ang_z,
                         float off_x, float off_y, float off_z); /* 0x07 姿态帧  */
void Send_Environment_Frame(float temp, float pressure, float height); /* 0x11 环境 */
void Send_Gamma_Frame(uint32_t gamma_val);  /* 0x09 伽马帧        */
void Send_Temperature_Frame(float temp_val);/* 0x10 高精度温度帧  */
void Send_Acknowledge(uint8_t reply_cmd, uint8_t orig_cmd, uint8_t status);
void Send_FlashData_Frame(uint8_t cmd, uint8_t *data);
void Send_IM948_Response(uint8_t orig_cmd, uint8_t status);

#ifdef __cplusplus
}
#endif

#endif /* __APP_PROTOCOL_H */
