/**
  ******************************************************************************
  * @file    app_protocol.c
  * @brief   上位机串口协议层 (USART2)：帧组包、DMA 发送、接收状态机、命令分发
  * @note    上行帧:   0xFF 0xAA | len | cmd | data... | sum
  *          下行帧:   0xFF 0xAA(主机) / 0xFF 0xAB(IM948) | len | cmd | data... | sum
  *          接收采用"中断缓存 + 主循环处理"模式, 中断内只做校验与缓存
  ******************************************************************************
  */
#include "app_protocol.h"
#include "usart.h"
#include "im948_CMD.h"
#include "app_flash.h"
#include "app_motor.h"
#include <string.h>

/* ------------------------------ 宏定义 ------------------------------ */
#define TX_BUF_SIZE             128     /* DMA 发送缓冲区大小(字节)          */
#define TX_WAIT_TIMEOUT_MS      100     /* 等待上一次 DMA 发送完成的超时     */
#define FRAME_LEN_MAX           64      /* 合法帧 len 字段上限(防误同步)     */
#define CMD_FRAME_BUF_SIZE      128     /* 命令帧缓存大小                    */
#define RX_BYTE_GAP_TIMEOUT_MS  10      /* 帧内字节间隔超时: 断帧保护        */
#define HOST_WRITE_DATA_LEN     16      /* Flash 参数帧携带的数据长度(字节)  */

/* ------------------------------ 内部类型 ------------------------------ */
/* 串口接收状态机 */
typedef enum {
    RX_SYNC_HEAD1 = 0,                  /* 等待帧头 0xFF   */
    RX_SYNC_HEAD2,                      /* 等待 0xAA/0xAB  */
    RX_LEN,                             /* 接收长度字节    */
    RX_DATA,                            /* 接收 cmd + data */
    RX_CHECKSUM                         /* 接收校验和      */
} RxState_TypeDef;

/* ------------------------------ 内部变量 ------------------------------ */
/* DMA 发送管理 */
static uint8_t tx2_dma_buf[TX_BUF_SIZE];
static volatile uint8_t tx2_dma_busy = 0;

/* 接收状态机 */
static RxState_TypeDef rx_state = RX_SYNC_HEAD1;
static uint8_t  rx_buf[CMD_FRAME_BUF_SIZE];
static uint8_t  rx_len = 0;             /* 本帧 len 字段(= cmd+data 字节数) */
static uint8_t  rx_cnt = 0;             /* 已收数据字节计数                 */
static uint32_t rx_tick = 0;            /* 最近一次有效字节的时刻           */

/* 命令帧缓存: 中断校验通过后暂存, 由主循环处理 */
static volatile uint8_t cmd_ready = 0;
static uint8_t cmd_frame_buf[CMD_FRAME_BUF_SIZE];
static uint8_t cmd_frame_len = 0;
static uint8_t cmd_frame_type = 0;      /* 0=主机命令(0xAA) 1=IM948命令(0xAB) */

extern U8 im948_ctl;                    /* im948_CMD.c: 单字符调试指令入口 */

/* ------------------------------ 内部函数声明 ------------------------------ */
static void Process_Host_Command(uint8_t *frame);
static void Process_IM948_Command(uint8_t *frame, uint8_t len);

/**
  * @brief  发送前清除 ORE 溢出错误(读 SR 后再读 DR)
  */
static void UART_ClearOverrun(void)
{
    if (__HAL_UART_GET_FLAG(&huart2, UART_FLAG_ORE)) {
        volatile uint32_t tmp = huart2.Instance->SR;
        tmp = huart2.Instance->DR;
        (void)tmp;
    }
}

/**
  * @brief  计算帧尾校验和并写入末字节: 累加 frame[2] .. frame[total_len-2]
  */
static void Frame_AppendChecksum(uint8_t *frame, uint8_t total_len)
{
    uint8_t sum = 0;
    for (uint8_t i = 2; i < (uint8_t)(total_len - 1); i++) {
        sum += frame[i];
    }
    frame[total_len - 1] = sum;
}

/* ============================== 发送管理 ============================== */

/**
  * @brief  DMA 安全发送: 等待上一次发送完成后, 拷贝到专用缓冲区再启动 DMA
  * @note   使用全局缓冲区中转, 调用方局部数组在函数返回后依然安全
  */
void Protocol_SendFrame(const uint8_t *data, uint16_t size)
{
    /* 1. 等待上一次 DMA 发送完成(带超时保护, 防止卡死) */
    uint32_t start = HAL_GetTick();
    while (tx2_dma_busy) {
        if (HAL_GetTick() - start > TX_WAIT_TIMEOUT_MS) {
            HAL_UART_DMAStop(&huart2);
            tx2_dma_busy = 0;
            break;
        }
    }

    if (size > TX_BUF_SIZE) {
        size = TX_BUF_SIZE;
    }

    /* 2. 拷贝数据到全局 DMA 缓冲区 */
    memcpy(tx2_dma_buf, data, size);
    UART_ClearOverrun();

    /* 3. 先置忙再启动发送, 完成中断里清零 */
    tx2_dma_busy = 1;
    HAL_UART_Transmit_DMA(&huart2, tx2_dma_buf, size);
}

/**
  * @brief  DMA 发送完成中断回调处理 (由 HAL_UART_TxCpltCallback 调用)
  */
void Protocol_TxCpltISR(void)
{
    tx2_dma_busy = 0;
}

/* ============================== 上行数据帧 ============================== */

/**
  * @brief  发送伽马计数率帧 (9 字节, 指令 0x09)
  */
void Send_Gamma_Frame(uint32_t gamma_val)
{
    uint8_t frame[9];

    frame[0] = 0xFF;
    frame[1] = 0xAA;
    frame[2] = 0x06;
    frame[3] = 0x09;
    frame[4] = (uint8_t)((gamma_val >> 24) & 0xFF);
    frame[5] = (uint8_t)((gamma_val >> 16) & 0xFF);
    frame[6] = (uint8_t)((gamma_val >> 8) & 0xFF);
    frame[7] = (uint8_t)(gamma_val & 0xFF);
    Frame_AppendChecksum(frame, 9);

    Protocol_SendFrame(frame, 9);
}

/**
  * @brief  发送高精度温度帧 (9 字节, 指令 0x10), 温度放大 100 倍大端发送
  */
void Send_Temperature_Frame(float temp_val)
{
    uint8_t frame[9];

    int32_t temp_scaled = (int32_t)(temp_val * 100);

    frame[0] = 0xFF;
    frame[1] = 0xAA;
    frame[2] = 0x06;
    frame[3] = 0x10;
    frame[4] = (uint8_t)((temp_scaled >> 24) & 0xFF);
    frame[5] = (uint8_t)((temp_scaled >> 16) & 0xFF);
    frame[6] = (uint8_t)((temp_scaled >> 8) & 0xFF);
    frame[7] = (uint8_t)(temp_scaled & 0xFF);
    Frame_AppendChecksum(frame, 9);

    Protocol_SendFrame(frame, 9);
}

/**
  * @brief  发送环境数据帧 (11 字节, 指令 0x11)
  * @param  temp     温度 (℃), 放大 100 倍
  * @param  pressure 气压 (hPa), 放大 10 倍
  * @param  height   高度 (mm), 取整
  */
void Send_Environment_Frame(float temp, float pressure, float height)
{
    uint8_t frame[11];

    int16_t temp_scaled  = (int16_t)(temp * 100);
    int16_t press_scaled = (int16_t)(pressure * 10);
    int16_t height_scaled = (int16_t)height;

    frame[0] = 0xFF;
    frame[1] = 0xAA;
    frame[2] = 0x06;
    frame[3] = 0x11;
    frame[4] = (temp_scaled >> 8) & 0xFF;
    frame[5] = temp_scaled & 0xFF;
    frame[6] = (press_scaled >> 8) & 0xFF;
    frame[7] = press_scaled & 0xFF;
    frame[8] = (height_scaled >> 8) & 0xFF;
    frame[9] = height_scaled & 0xFF;
    Frame_AppendChecksum(frame, 11);

    Protocol_SendFrame(frame, 11);
}

/**
  * @brief  发送姿态数据帧 (17 字节, 指令 0x07)
  * @note   欧拉角放大 100 倍, 偏移量放大 1000 倍, 均为大端序
  */
void Send_Attitude_Frame(float ang_x, float ang_y, float ang_z,
                         float off_x, float off_y, float off_z)
{
    uint8_t frame[17];

    int16_t ix = (int16_t)(ang_x * 100);
    int16_t iy = (int16_t)(ang_y * 100);
    int16_t iz = (int16_t)(ang_z * 100);
    int16_t offx_mm = (int16_t)(off_x * 1000);
    int16_t offy_mm = (int16_t)(off_y * 1000);
    int16_t offz_mm = (int16_t)(off_z * 1000);

    frame[0]  = 0xFF;
    frame[1]  = 0xAA;
    frame[2]  = 12;                     /* 长度 = 1(自身) + 1(指令) + 12(数据) */
    frame[3]  = 0x07;                   /* 指令码: 欧拉角上报 */
    frame[4]  = (ix >> 8) & 0xFF;
    frame[5]  = ix & 0xFF;
    frame[6]  = (iy >> 8) & 0xFF;
    frame[7]  = iy & 0xFF;
    frame[8]  = (iz >> 8) & 0xFF;
    frame[9]  = iz & 0xFF;
    frame[10] = (offx_mm >> 8) & 0xFF;
    frame[11] = offx_mm & 0xFF;
    frame[12] = (offy_mm >> 8) & 0xFF;
    frame[13] = offy_mm & 0xFF;
    frame[14] = (offz_mm >> 8) & 0xFF;
    frame[15] = offz_mm & 0xFF;
    Frame_AppendChecksum(frame, 17);

    Protocol_SendFrame(frame, 17);
}

/**
  * @brief  发送写操作确认帧 (7 字节)
  * @param  reply_cmd 回复指令码 0x33
  * @param  orig_cmd  原始写命令 0x31 / 0x32
  * @param  status    0=成功 0xFF=长度错误 1/2=Flash 操作失败
  */
void Send_Acknowledge(uint8_t reply_cmd, uint8_t orig_cmd, uint8_t status)
{
    uint8_t ack[7];

    ack[0] = 0xFF;
    ack[1] = 0xAA;
    ack[2] = 0x04;
    ack[3] = reply_cmd;
    ack[4] = orig_cmd;
    ack[5] = status;
    Frame_AppendChecksum(ack, 7);

    Protocol_SendFrame(ack, 7);
}

/**
  * @brief  发送 Flash 读取回复帧 (21 字节, 携带 16 字节数据)
  * @param  cmd  0x35 / 0x37
  * @param  data 16 字节数据
  */
void Send_FlashData_Frame(uint8_t cmd, uint8_t *data)
{
    uint8_t frame[21];

    frame[0] = 0xFF;
    frame[1] = 0xAA;
    frame[2] = 0x12;
    frame[3] = cmd;
    for (uint8_t i = 0; i < APP_FLASH_CFG_SIZE; i++) {
        frame[4 + i] = data[i];
    }
    Frame_AppendChecksum(frame, 21);

    Protocol_SendFrame(frame, 21);
}

/**
  * @brief  发送 IM948 命令转发应答帧 (6 字节, 帧头 0xAB)
  */
void Send_IM948_Response(uint8_t orig_cmd, uint8_t status)
{
    uint8_t resp[6];

    resp[0] = 0xFF;
    resp[1] = 0xAB;
    resp[2] = 0x03;
    resp[3] = orig_cmd;
    resp[4] = status;
    Frame_AppendChecksum(resp, 6);

    Protocol_SendFrame(resp, 6);
}

/* ============================== 命令处理 ============================== */

/**
  * @brief  处理主机命令帧 (帧头 0xFF 0xAA)
  * @note   0x0B LED 亮度 | 0x0C 电机控制 | 0x31/0x32 写参数 | 0x34/0x36 读参数
  */
static void Process_Host_Command(uint8_t *frame)
{
    uint8_t cmd = frame[3];

    switch (cmd) {
    case 0x0B:                          /* 设置 LED 亮度 (0~100) */
        Led_SetBrightness(frame[4]);
        break;

    case 0x0C:                          /* 电机控制: 方向 + 速度 + 定时 */
        Motor_CmdRun(frame[4], frame[5], frame[6], frame[7]);
        break;

    case 0x31:                          /* 写参数组 1 (16 字节) */
        if (frame[2] >= (HOST_WRITE_DATA_LEN + 1)) {
            uint8_t status = AppFlash_Write(APP_FLASH_CFG1_ADDR, &frame[4]);
            Send_Acknowledge(0x33, 0x31, status);
        } else {
            Send_Acknowledge(0x33, 0x31, 0xFF);
        }
        break;

    case 0x32:                          /* 写参数组 2 (16 字节) */
        if (frame[2] >= (HOST_WRITE_DATA_LEN + 1)) {
            uint8_t status = AppFlash_Write(APP_FLASH_CFG2_ADDR, &frame[4]);
            Send_Acknowledge(0x33, 0x32, status);
        } else {
            Send_Acknowledge(0x33, 0x32, 0xFF);
        }
        break;

    case 0x34: {                        /* 读参数组 1 */
        uint8_t buf[HOST_WRITE_DATA_LEN];
        AppFlash_Read(APP_FLASH_CFG1_ADDR, buf);
        Send_FlashData_Frame(0x35, buf);
        break;
    }

    case 0x36: {                        /* 读参数组 2 */
        uint8_t buf[HOST_WRITE_DATA_LEN];
        AppFlash_Read(APP_FLASH_CFG2_ADDR, buf);
        Send_FlashData_Frame(0x37, buf);
        break;
    }

    default:                            /* 未知命令 */
        Send_Acknowledge(cmd, cmd, 1);
        break;
    }
}

/**
  * @brief  处理 IM948 命令帧 (帧头 0xFF 0xAB): 解析参数后转发给 IM948 库
  * @param  frame 完整帧缓存
  * @param  len   帧长度字段 (cmd + data 字节数)
  */
static void Process_IM948_Command(uint8_t *frame, uint8_t len)
{
    uint8_t cmd = frame[3];
    uint8_t status = 0x00;

    switch (cmd) {
    /* --- 无参数命令 --- */
    case 0x02: Cmd_02(); break;
    case 0x03: Cmd_03(); break;
    case 0x18: Cmd_18(); break;
    case 0x19: Cmd_19(); break;
    case 0x11: Cmd_11(); break;
    case 0x10: Cmd_10(); break;
    case 0x13: Cmd_13(); break;
    case 0x16: Cmd_16(); break;
    case 0x14: Cmd_14(); break;
    case 0x15: Cmd_15(); break;
    case 0x07: Cmd_07(); break;
    case 0x32: Cmd_32(); break;
    case 0x04: Cmd_04(); break;
    case 0x05: Cmd_05(); break;
    case 0x06: Cmd_06(); break;
    case 0x08: Cmd_08(); break;
    case 0x21: Cmd_21(); break;
    case 0x23: Cmd_23(); break;
    case 0x25: Cmd_25(); break;
    case 0x26: Cmd_26(); break;
    case 0x2A: Cmd_2A(); break;
    case 0x2B: Cmd_2B(); break;
    case 0x2D: Cmd_2D(); break;
    case 0x2F: Cmd_2F(); break;
    case 0x31: Cmd_31(); break;
    case 0x34: Cmd_34(); break;
    case 0x36: Cmd_36(); break;
    case 0x38: Cmd_38(); break;
    case 0x41: Cmd_41(); break;
    case 0x44: Cmd_44(); break;
    case 0x48: Cmd_48(); break;
    case 0x49: Cmd_49(); break;

    /* --- 带参数命令: len = 1(cmd) + 参数字节数 --- */
    case 0x12:                          /* 10 字节参数 -> len = 11 */
        if (len >= 11) {
            Cmd_12(frame[4],                          /* accStill       */
                   frame[5],                          /* stillToZero    */
                   frame[6],                          /* moveToZero     */
                   frame[7] & 0x01,                   /* isCompassOn    */
                   (frame[7] >> 1) & 0x03,            /* barometerFilter*/
                   frame[8],                          /* reportHz       */
                   frame[9],                          /* gyroFilter     */
                   frame[10],                         /* accFilter      */
                   frame[11],                         /* compassFilter  */
                   ((U16)frame[13] << 8) | frame[12]);// reportTag
        } else { status = 0x01; }
        break;

    case 0x17:                          /* 1 字节参数 */
        if (len >= 2) { Cmd_17(frame[4]); } else { status = 0x01; }
        break;

    case 0x28:                          /* 4 字节参数(小端 S32) */
        if (len >= 5) {
            S32 val = (S32)((U32)frame[4] | ((U32)frame[5] << 8) |
                            ((U32)frame[6] << 16) | ((U32)frame[7] << 24));
            Cmd_28(val);
        } else { status = 0x01; }
        break;

    case 0x20:                          /* 18 字节参数: 两个 3x3 安装矩阵 */
        if (len >= 19) {
            S8 accMatrix[9], comMatrix[9];
            for (int i = 0; i < 9; i++) accMatrix[i] = (S8)frame[4 + i];
            for (int i = 0; i < 9; i++) comMatrix[i] = (S8)frame[13 + i];
            Cmd_20(accMatrix, comMatrix);
        } else { status = 0x01; }
        break;

    case 0x22:                          /* 蓝牙名称, 至少 1 字节 */
        if (len >= 2) {
            U8 name[17] = {0};
            int nameLen = (len - 1 < 16) ? (len - 1) : 16;
            for (int i = 0; i < nameLen; i++) name[i] = frame[4 + i];
            Cmd_22(name);
        } else { status = 0x01; }
        break;

    case 0x24:                          /* 4 字节参数 */
        if (len >= 5) { Cmd_24(frame[4], frame[5], frame[6], frame[7]); }
        else { status = 0x01; }
        break;

    case 0x27:                          /* 以下均为 1 字节参数 */
    case 0x2C:
    case 0x2E:
    case 0x30:
    case 0x35:
    case 0x37:
    case 0x40:
    case 0x43:
    case 0x47:
    case 0x51:
        if (len >= 2) {
            switch (cmd) {
            case 0x27: Cmd_27(frame[4]); break;
            case 0x2C: Cmd_2C(frame[4]); break;
            case 0x2E: Cmd_2E(frame[4]); break;
            case 0x30: Cmd_30(frame[4]); break;
            case 0x35: Cmd_35(frame[4]); break;
            case 0x37: Cmd_37(frame[4]); break;
            case 0x40: Cmd_40(frame[4]); break;
            case 0x43: Cmd_43(frame[4]); break;
            case 0x47: Cmd_47(frame[4]); break;
            case 0x51: Cmd_51(frame[4]); break;
            default:   status = 0x01;    break;
            }
        } else { status = 0x01; }
        break;

    case 0x33:                          /* 2 字节参数: 加速度+陀螺仪量程 */
        if (len >= 3) { Cmd_33(frame[4], frame[5]); } else { status = 0x01; }
        break;

    case 0x42: {                        /* 4 字节参数(小端 S32): 设置当前高度 */
        if (len >= 5) {
            S32 val = (S32)((U32)frame[4] | ((U32)frame[5] << 8) |
                            ((U32)frame[6] << 16) | ((U32)frame[7] << 24));
            Cmd_42(val);
        } else { status = 0x01; }
        break;
    }

    case 0x50:                          /* 数据透传, 至少 1 字节 */
        if (len >= 2) {
            uint8_t dlen = len - 1;
            if (dlen >= CmdPacketMaxDatSizeTx) {
                status = 0x01;
            } else {
                Cmd_50(&frame[4], dlen);
            }
        } else { status = 0x01; }
        break;

    default:
        status = 0x01;
        break;
    }

    Send_IM948_Response(cmd, status);
}

/* ============================== 接收状态机 ============================== */

/**
  * @brief  USART2 接收字节处理 (在 RX 完成中断上下文中调用)
  * @param  byte 本人次中断收到的字节
  * @note   校验通过后仅缓存帧并置 cmd_ready, 实际处理在主循环完成
  */
void Protocol_RxByte(uint8_t byte)
{
    /* 帧内字节间隔超时(10ms 无新字节): 丢弃半帧, 重新同步 */
    if (rx_state != RX_SYNC_HEAD1 &&
        (HAL_GetTick() - rx_tick > RX_BYTE_GAP_TIMEOUT_MS)) {
        rx_state = RX_SYNC_HEAD1;
    }

    switch (rx_state) {
    case RX_SYNC_HEAD1:                 /* 等待帧头 1 */
        if (byte == 0xFF) {
            rx_buf[0] = byte;
            rx_state = RX_SYNC_HEAD2;
            rx_tick = HAL_GetTick();
        } else {
            im948_ctl = byte;           /* 兼容单字符调试指令 */
        }
        break;

    case RX_SYNC_HEAD2:                 /* 等待帧头 2 */
        if (byte == 0xAA || byte == 0xAB) {
            rx_buf[1] = byte;
            rx_state = RX_LEN;
        } else {
            rx_state = RX_SYNC_HEAD1;
        }
        break;

    case RX_LEN:                        /* 接收长度 */
        rx_buf[2] = byte;
        rx_len = byte;
        rx_cnt = 0;
        if (rx_len > FRAME_LEN_MAX) {
            rx_state = RX_SYNC_HEAD1;
        } else {
            rx_state = RX_DATA;
            rx_tick = HAL_GetTick();
        }
        break;

    case RX_DATA:                       /* 接收 cmd + data */
        rx_buf[3 + rx_cnt] = byte;
        rx_cnt++;
        if (rx_cnt >= rx_len) {
            rx_state = RX_CHECKSUM;
        } else {
            rx_tick = HAL_GetTick();
        }
        break;

    case RX_CHECKSUM: {                 /* 接收并校验校验和 */
        uint8_t calc_cs = 0;
        for (int i = 2; i <= (2 + rx_len); i++) {
            calc_cs += rx_buf[i];
        }
        if (calc_cs == byte && cmd_ready == 0) {
            /* 上一帧未处理则丢弃本帧(单帧缓存); 拷贝帧头+长度+数据+校验 */
            memcpy(cmd_frame_buf, rx_buf, rx_len + 4);
            cmd_frame_len = rx_len;
            cmd_frame_type = (rx_buf[1] == 0xAA) ? 0 : 1;
            cmd_ready = 1;
        }
        rx_state = RX_SYNC_HEAD1;
        break;
    }

    default:
        rx_state = RX_SYNC_HEAD1;
        break;
    }
}

/**
  * @brief  主循环: 处理缓存的命令帧 (非中断上下文, 可安全执行耗时操作)
  */
void Protocol_ProcessCmd(void)
{
    if (cmd_ready) {
        if (cmd_frame_type == 0) {
            Process_Host_Command(cmd_frame_buf);
        } else {
            Process_IM948_Command(cmd_frame_buf, cmd_frame_len);
        }
        cmd_ready = 0;
    }
}
