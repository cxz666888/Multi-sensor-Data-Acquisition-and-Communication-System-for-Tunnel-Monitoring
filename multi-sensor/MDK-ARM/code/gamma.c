#include "gamma.h"
#include <string.h>

/**
  * @brief  计算一帧数据的校验和
  * @note   校验和为总接收(或发送)的字节累加和取一个字节
  */
static uint8_t Gamma_CalcChecksum(uint8_t *data, uint8_t len)
{
    uint8_t sum = 0;
    for (uint8_t i = 0; i < len; i++) {
        sum += data[i];
    }
    return sum;
}

/**
  * @brief  初始化探测器句柄
  */
void Gamma_Init(Gamma_HandleTypeDef *hgamma, UART_HandleTypeDef *huart)
{
    memset(hgamma, 0, sizeof(Gamma_HandleTypeDef));
    hgamma->huart = huart;
    hgamma->rx_state = 0;
}

/**
  * @brief  串口字节流解析状态机（需在串口RX中断中调用）
  * @param  byte: 串口刚接收到的1个字节
  */
void Gamma_ParseByte(Gamma_HandleTypeDef *hgamma, uint8_t byte)
{
    // 刷新接收时间戳，喂狗
    hgamma->last_rx_tick = HAL_GetTick(); 
    
    switch (hgamma->rx_state) 
    {
        case 0: // 寻找同步字 0x1B
            if (byte == 0x1B) {
                hgamma->rx_buf[0] = byte;
                hgamma->rx_state = 1;
            }
            break;
            
        case 1: // 接收命令字
            hgamma->rx_buf[1] = byte;
            hgamma->rx_state = 2;
            break;
            
        case 2: // 接收数据长度 (数据域长度 + 1字节校验和)
            hgamma->rx_buf[2] = byte;
            hgamma->rx_len = byte;
            hgamma->rx_cnt = 0;
            if (hgamma->rx_len > 61 || hgamma->rx_len == 0) { // 防呆过滤非法长度
                hgamma->rx_state = 0;
            } else {
                hgamma->rx_state = 3;
            }
            break;
            
        case 3: // 接收数据域与校验和
            hgamma->rx_buf[3 + hgamma->rx_cnt] = byte;
            hgamma->rx_cnt++;
            
            if (hgamma->rx_cnt >= hgamma->rx_len) 
            {
                // 接收完成一帧，开始校验。总长度 = 3个头 + rx_len
                uint8_t total_len = 3 + hgamma->rx_len;
                uint8_t target_cs = hgamma->rx_buf[total_len - 1]; // 最后一字节是校验位
                uint8_t calc_cs = Gamma_CalcChecksum(hgamma->rx_buf, total_len - 1);
                
                if (calc_cs == target_cs) 
                {
                    // === 校验通过，执行业务解析 ===
                    uint8_t cmd = hgamma->rx_buf[1];
                    uint8_t *data_payload = &hgamma->rx_buf[3];
                    
                    if (cmd == GAMMA_ACK_GET_CPS && hgamma->rx_len == 5) {
                        // 解析计数率 (低字节在前)
                        hgamma->latest_cps = (data_payload[3] << 24) | 
                                             (data_payload[2] << 16) | 
                                             (data_payload[1] << 8)  | 
                                             data_payload[0];
                        hgamma->cps_updated_flag = 1; // 通知主循环数据已更新
                    }
                    else if (cmd == GAMMA_ACK_GET_VERSION) {
                        // 解析固件版本
                        uint8_t str_len = hgamma->rx_len - 1;
                        if(str_len < 15) {
                            memcpy(hgamma->version_str, data_payload, str_len);
                            hgamma->version_str[str_len] = '\0';
                        }
                    }
                }
                // 一帧处理完毕，重新寻找下一帧
                hgamma->rx_state = 0; 
            }
            break;
            
        default:
            hgamma->rx_state = 0;
            break;
    }
}

/**
  * @brief  状态机接收超时检测（断帧保护）
  */
void Gamma_CheckTimeout(Gamma_HandleTypeDef *hgamma)
{
    if (hgamma->rx_state != 0) 
    {
        // 超过 20ms 未收到新字节，视为断帧，强制复位状态机
        if ((HAL_GetTick() - hgamma->last_rx_tick) > 20) 
        {
            hgamma->rx_state = 0;  
            hgamma->rx_cnt = 0;    
        }
    }
}

/**
  * @brief  基础发送函数 (内部使用)
  */
static void Gamma_SendFrame(Gamma_HandleTypeDef *hgamma, uint8_t cmd, uint8_t *data, uint8_t data_len)
{
    uint8_t tx_buf[64];
    tx_buf[0] = 0x1B;                 // 同步字
    tx_buf[1] = cmd;                  // 命令字
    tx_buf[2] = data_len + 1;         // 数据长度 = 数据域长度 + 1字节校验
    
    if (data_len > 0 && data != NULL) {
        memcpy(&tx_buf[3], data, data_len);
    }
    
    // 校验和计算 (累加前 3+data_len 个字节)
    tx_buf[3 + data_len] = Gamma_CalcChecksum(tx_buf, 3 + data_len);
    
    // 触发硬件发送 (阻塞最大100ms保证发送完成)
    HAL_UART_Transmit(hgamma->huart, tx_buf, 3 + data_len + 1, 100);
}

/* ================= 业务层请求函数 ================= */

void Gamma_Req_CountRate(Gamma_HandleTypeDef *hgamma)
{
    Gamma_SendFrame(hgamma, GAMMA_CMD_GET_CPS, NULL, 0);
}

void Gamma_Req_Version(Gamma_HandleTypeDef *hgamma)
{
    Gamma_SendFrame(hgamma, GAMMA_CMD_GET_VERSION, NULL, 0);
}

void Gamma_Set_LED(Gamma_HandleTypeDef *hgamma, uint8_t enable)
{
    uint8_t val = enable ? 1 : 0;
    Gamma_SendFrame(hgamma, GAMMA_CMD_SET_LED, &val, 1);
}
