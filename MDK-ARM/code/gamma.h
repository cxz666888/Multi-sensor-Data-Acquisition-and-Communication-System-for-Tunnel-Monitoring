#ifndef GAMMA_H
#define GAMMA_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h> 

/* 命令定义 */
#define GAMMA_CMD_GET_VERSION 0x41  //读固件版本号
#define GAMMA_ACK_GET_VERSION 0x61 
#define GAMMA_CMD_GET_CPS     0x54  //读当前计数率
#define GAMMA_ACK_GET_CPS     0x74
#define GAMMA_CMD_SET_LED     0x51  //设置LED状态
#define GAMMA_ACK_SET_LED     0x71

/* 探测器对象结构体 */
typedef struct {
    UART_HandleTypeDef *huart;  // 串口句柄指针

    // 接收状态机参数
    uint8_t rx_buf[64];         // 接收缓冲区
    uint8_t rx_state;           // 接收状态机状态
    uint8_t rx_len;             // 接收缓冲区长度 (数据域 + 1校验和)
    uint8_t rx_cnt;             // 已接收字节计数
    
    // ======== 防卡死超时机制 ========
    uint32_t last_rx_tick;      // 最后一次接收到字节的系统时间戳
    
    // 解析后的有效数据
    uint32_t latest_cps;        // 最新的计数率值
    uint8_t cps_updated_flag;   // CPS 更新标志(1: 有更新, 0: 已读)
    char version_str[16];       // 固件版本字符串
    
} Gamma_HandleTypeDef;

/* 基础功能函数 */
void Gamma_Init(Gamma_HandleTypeDef *hgamma, UART_HandleTypeDef *huart);
void Gamma_ParseByte(Gamma_HandleTypeDef *hgamma, uint8_t byte);
void Gamma_CheckTimeout(Gamma_HandleTypeDef *hgamma); // 状态机超时守护者

/* 业务指令发送函数 (非阻塞) */
void Gamma_Req_CountRate(Gamma_HandleTypeDef *hgamma);
void Gamma_Req_Version(Gamma_HandleTypeDef *hgamma);
void Gamma_Set_LED(Gamma_HandleTypeDef *hgamma, uint8_t enable);

#endif // GAMMA_H
