/* USER CODE BEGIN Header */
/**                                              // Doxygen 文档注释开始
  ****************************************************************************** // 分隔线
  * @file           : main.c                     // 文件名
  * @brief          : Main program body          // 简要说明：主程序体
  ****************************************************************************** // 分隔线
  */                                             // Doxygen 文档注释结束
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "headfile.h"   
#include "max31865.h"
uint8_t rx_byte_im948;

// 空实现display函数，解决链接报错
void display(float val)
{
	// 无硬件，空函数占位
}
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
extern SPI_HandleTypeDef hspi2;                  // 声明外部 SPI2 句柄
extern UART_HandleTypeDef huart2;                // 声明外部 UART2 句柄
MAX31865_HandleTypeDef hmax31865;                // 定义 MAX31865 器件句柄变量
extern U8 im948_ctl;
extern void im948_test(void);
/* 温度状态机 */                                 // 温度采集状态机枚举说明
typedef enum {                                   // 定义枚举类型
    TEMP_IDLE = 0,                               // 空闲状态，可启动转换
    TEMP_WAIT_CONV,                              // 等待转换完成状态
    TEMP_READ                                    // 读取温度数据状态
} TempState_TypeDef;                             // 状态机类型名
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* UART 发送超时(ms)，避免死等 */                // 说明
#define UART_TX_TIMEOUT     100                  // 定义 UART 发送超时时间为 100ms
/* Flash 出厂设置存储地址（使用芯片最后两页，每页1KB，只使用前16字节） */
#define FLASH_ADDR_CFG1     0x0800F800   // 倒数第二页
#define FLASH_ADDR_CFG2     0x0800FC00   // 最后一页
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* 串口接收状态机 */                             // 说明
uint8_t rx_byte;                                 // 接收中断的单个字节
uint8_t rx_buf[128];                              // 接收数据帧缓冲区
uint8_t rx_state = 0;                            // 接收状态机状态
uint8_t rx_len = 0;                              // 期望的数据帧长度
uint8_t rx_cnt = 0;                              // 已接收的数据字节计数
/* 电机控制 */                                   // 说明
uint32_t motor_stop_tick = 0;                    // 电机定时停机时刻（系统tick）
uint8_t motor_timed_flag = 0;                    // 电机定时标志（1=使能定时停机）

/* 非阻塞定时 */                                 // 说明
uint32_t last_attitude_tick = 0;                 // 上次发送姿态帧的系统tick
uint32_t last_gamma_tick = 0;                    // 上次发送伽马帧的系统tick

/* 温度状态机 */                                 // 说明
TempState_TypeDef temp_state = TEMP_IDLE;        // 温度状态机当前状态，初始为空闲
uint32_t temp_conv_start_tick = 0;               // 温度转换开始时刻的系统tick
uint32_t last_env_tick = 0;      // 上次发送环境数据帧的时刻

/* 串口三(伽马探测器) 接收状态机 */
Gamma_HandleTypeDef hGamma;   // 实例化一个伽马探测器对象
uint8_t rx3_byte;             // 串口3接收单字节缓存

#define TX2_BUF_SIZE 128
uint8_t tx2_dma_buf[TX2_BUF_SIZE];
volatile uint8_t tx2_dma_busy = 0;
volatile uint8_t cmd_ready = 0;          // 1 = 有新命令待处理
uint8_t cmd_frame_buf[128];              // 存储完整命令帧
uint8_t cmd_frame_len = 0;               // 帧的数据长度（从帧头第3字节获取）
uint8_t cmd_frame_type = 0;              // 0=主机命令(AA)，1=IM948命令(AB)
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void MAX31865_App_Init(void);                    // MAX31865 初始化函数
void SCL3300_App_Init(void);                     // SCL3300 初始化函数

void Send_Attitude_Frame(float ang_x, float ang_y, float ang_z, float off_x, float off_y, float off_z);//发送欧拉角和位移函数声明
void Send_Environment_Frame(float temp, float pressure, float height); // 温度(℃)、气压(hPa)、高度(mm)
void Send_Gamma_Frame(uint32_t gamma_val);       // 发送伽马帧函数声明
void Send_Temperature_Frame(float temp_val);     // 发送温度帧函数声明
void Set_Motor_Speed(int16_t speed);             // 设置电机速度函数声明
void Process_Host_Command(uint8_t *frame);       // 处理上位机命令函数声明
void Send_Acknowledge(uint8_t reply_cmd, uint8_t orig_cmd, uint8_t Status);
void Send_FlashData_Frame(uint8_t cmd, uint8_t *data);
 static uint8_t Flash_Write(uint32_t address, uint8_t *data);
static void Flash_ReadCfg(uint32_t address, uint8_t *data);
//void Send_Geological_Frame(float strike, float dip_dir, float dip_angle);
void Process_IM948_Command(uint8_t *frame, uint8_t len);
void Send_IM948_Response(uint8_t orig_cmd, uint8_t status);
void UART_SafeTransmit_DMA(uint8_t *data, uint16_t size);


// /* 安全发送辅助函数：发送前清除 ORE 并带超时 */ // 说明
// static HAL_StatusTypeDef UART_SafeTransmit_DMA(uint8_t *data, uint16_t size) // 安全串口发送函数定义
// {
//     /* 如果发生过载错误，主动清除，否则发送函数可能直接失败或卡死 */ // 注释
//     if (__HAL_UART_GET_FLAG(&huart2, UART_FLAG_ORE)) { // 检查 ORE (过载错误) 标志
//         /* 读取 SR 和 DR 以清除 ORE */           // 清除 ORE 的方法说明
//         volatile uint32_t tmp = huart2.Instance->SR; // 读取状态寄存器，清除部分标志
//         tmp = huart2.Instance->DR;               // 读取数据寄存器，彻底清除 ORE
//         (void)tmp;                               // 避免编译警告，明确表示未使用变量
//     }
//     return HAL_UART_Transmit(&huart2, data, size, UART_TX_TIMEOUT); // 带超时的阻塞发送
// }
//dma非阻塞发送
void UART_SafeTransmit_DMA(uint8_t *data, uint16_t size)
{
    // 1. 等待上一次发送完成
    uint32_t timeout = HAL_GetTick();
    while (tx2_dma_busy)
    {
        if(HAL_GetTick() - timeout > 100)
        {
            HAL_UART_DMAStop(&huart2);
            tx2_dma_busy = 0;
            break;
        }
    }

    if (size > TX2_BUF_SIZE ) size  = TX2_BUF_SIZE;

    // 2. 拷贝数据到全局缓冲区（这就是为什么外层不需要 static 的原因）
    memcpy(tx2_dma_buf, data, size);

    if (__HAL_UART_GET_FLAG(&huart2, UART_FLAG_ORE))
    {
        volatile uint32_t tmp = huart2.Instance->SR;
        tmp = huart2.Instance->DR;
        (void)tmp;
    }
    
    // 3. 只有在这里才设置忙碌标志！
    tx2_dma_busy = 1;
    HAL_UART_Transmit_DMA(&huart2, tx2_dma_buf, size);
}
/**
  * @brief  发送伽马值(Gamma)二进制数据帧 (9 字节) // 函数简要说明
  */
void Send_Gamma_Frame(uint32_t gamma_val)
{
    // 1. 改为静态局部数组
  uint8_t frame[9];
    
    // 2. 等待上一次 DMA 发送完成

    frame[0] = 0xFF;
    frame[1] = 0xAA;
    frame[2] = 0x06;
    frame[3] = 0x09;
    frame[4] = (uint8_t)((gamma_val >> 24) & 0xFF);
    frame[5] = (uint8_t)((gamma_val >> 16) & 0xFF);
    frame[6] = (uint8_t)((gamma_val >> 8) & 0xFF);
    frame[7] = (uint8_t)(gamma_val & 0xFF);
    
    uint8_t checksum = 0x06 + 0x09;
    checksum += frame[4] + frame[5] + frame[6] + frame[7];
    frame[8] = checksum;

    // 3. 标记忙碌并发送
    UART_SafeTransmit_DMA(frame, 9);
}
/**
  * @brief  发送高精度温度帧 (9 字节, 指令: 0x10)
  */
void Send_Temperature_Frame(float temp_val)
{
     uint8_t frame[9]; // 静态数组
    

    frame[0] = 0xFF;
    frame[1] = 0xAA;
    frame[2] = 0x06;
    frame[3] = 0x10;

    int32_t temp_scaled = (int32_t)(temp_val * 100);
    frame[4] = (uint8_t)((temp_scaled >> 24) & 0xFF);
    frame[5] = (uint8_t)((temp_scaled >> 16) & 0xFF);
    frame[6] = (uint8_t)((temp_scaled >> 8) & 0xFF);
    frame[7] = (uint8_t)(temp_scaled & 0xFF);

    uint8_t checksum = 0x06 + 0x10;
    checksum += frame[4] + frame[5] + frame[6] + frame[7];
    frame[8] = checksum;

    UART_SafeTransmit_DMA(frame, 9);
}

/**
  * @brief  发送环境数据帧 (温度、气压、高度) 11 字节, 指令: 0x11
  */
void Send_Environment_Frame(float temp, float pressure, float height)
{
     uint8_t frame[11]; // 静态数组
    
    frame[0] = 0xFF;
    frame[1] = 0xAA;
    frame[2] = 6;
    frame[3] = 0x11;

    int16_t temp_scaled = (int16_t)(temp * 100);
    frame[4] = (temp_scaled >> 8) & 0xFF;
    frame[5] = temp_scaled & 0xFF;

    int16_t press_scaled = (int16_t)(pressure * 10);
    frame[6] = (press_scaled >> 8) & 0xFF;
    frame[7] = press_scaled & 0xFF;

    int16_t height_scaled = (int16_t)height;
    frame[8] = (height_scaled >> 8) & 0xFF;
    frame[9] = height_scaled & 0xFF;

    uint8_t checksum = 0;
    for (int i = 2; i <= 9; i++) {
        checksum += frame[i];
    }
    frame[10] = checksum;

    UART_SafeTransmit_DMA(frame, 11);
}


void Process_IM948_Command(uint8_t *frame, uint8_t len)
{
    uint8_t cmd = frame[3];
    uint8_t status = 0x00;

    switch (cmd) {
        // --- 无参数命令，len 必须为 1，但可通过调用直接触发，此处不检查 ---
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

        // --- 带参数命令，修正长度和索引 ---
        case 0x12: // 10 字节参数 -> len = 11
            if (len >= 11) {
                Cmd_12(frame[4],                          // accStill
                       frame[5],                          // stillToZero
                       frame[6],                          // moveToZero
                       frame[7] & 0x01,                   // isCompassOn
                       (frame[7] >> 1) & 0x03,            // barometerFilter
                       frame[8],                          // reportHz
                       frame[9],                          // gyroFilter
                       frame[10],                         // accFilter
                       frame[11],                         // compassFilter
                       ((U16)frame[13] << 8) | frame[12]);// reportTag
            } else { status = 0x01; }
            break;

        case 0x17: // 1 字节参数 -> len = 2
            if (len >= 2) { Cmd_17(frame[4]); } else { status = 0x01; }
            break;

        case 0x28: // 4 字节参数 -> len = 5
            if (len >= 5) {
                S32 val = (S32)((U32)frame[4] | ((U32)frame[5]<<8) |
                                ((U32)frame[6]<<16) | ((U32)frame[7]<<24));
                Cmd_28(val);
            } else { status = 0x01; }
            break;

        case 0x20: // 18 字节参数 -> len = 19
            if (len >= 19) {
                S8 accMatrix[9], comMatrix[9];
                for (int i=0; i<9; i++) accMatrix[i] = (S8)frame[4+i];
                for (int i=0; i<9; i++) comMatrix[i] = (S8)frame[13+i];
                Cmd_20(accMatrix, comMatrix);
            } else { status = 0x01; }
            break;

        case 0x22: // 至少 1 字节参数 -> len >= 2
            if (len >= 2) {
                U8 name[17] = {0};
                int nameLen = (len - 1 < 16) ? (len - 1) : 16; // 净数据长度 = len - 1
                for (int i=0; i<nameLen; i++) name[i] = frame[4+i];
                Cmd_22(name);
            } else { status = 0x01; }
            break;

        case 0x24: // 4 字节参数 -> len = 5
            if (len >= 5) { Cmd_24(frame[4], frame[5], frame[6], frame[7]); }
            else { status = 0x01; }
            break;

        case 0x27: // 1 字节 -> len = 2
            if (len >= 2) { Cmd_27(frame[4]); } else { status = 0x01; }
            break;

        case 0x2C: // 1 字节 -> len = 2
            if (len >= 2) { Cmd_2C(frame[4]); } else { status = 0x01; }
            break;

        case 0x2E: // 1 字节 -> len = 2
            if (len >= 2) { Cmd_2E(frame[4]); } else { status = 0x01; }
            break;

        case 0x30: // 1 字节 -> len = 2
            if (len >= 2) { Cmd_30(frame[4]); } else { status = 0x01; }
            break;

        case 0x33: // 2 字节 -> len = 3
            if (len >= 3) { Cmd_33(frame[4], frame[5]); } else { status = 0x01; }
            break;

        case 0x35: // 1 字节 -> len = 2
            if (len >= 2) { Cmd_35(frame[4]); } else { status = 0x01; }
            break;

        case 0x37: // 1 字节 -> len = 2
            if (len >= 2) { Cmd_37(frame[4]); } else { status = 0x01; }
            break;

        case 0x40: // 1 字节 -> len = 2
            if (len >= 2) { Cmd_40(frame[4]); } else { status = 0x01; }
            break;

        case 0x42: // 4 字节 -> len = 5
            if (len >= 5) {
                S32 val = (S32)((U32)frame[4] | ((U32)frame[5]<<8) |
                                ((U32)frame[6]<<16) | ((U32)frame[7]<<24));
                Cmd_42(val);
            } else { status = 0x01; }
            break;

        case 0x43: // 1 字节 -> len = 2
            if (len >= 2) { Cmd_43(frame[4]); } else { status = 0x01; }
            break;

        case 0x47: // 1 字节 -> len = 2
            if (len >= 2) { Cmd_47(frame[4]); } else { status = 0x01; }
            break;

        case 0x50: // 透传，至少 1 字节数据 -> len >= 2
            if (len >= 2) {
                // 透传净数据长度 = len - 1（减去指令码），需检查不超过最大发送限制
                uint8_t dlen = len - 1;
                if (dlen >= CmdPacketMaxDatSizeTx) {
                    status = 0x01; // 数据过长
                } else {
                    Cmd_50(&frame[4], dlen);
                }
            } else { status = 0x01; }
            break;

        case 0x51: // 1 字节 -> len = 2
            if (len >= 2) { Cmd_51(frame[4]); } else { status = 0x01; }
            break;

        default:
            status = 0x01;
            break;
    }

    Send_IM948_Response(cmd, status);
}

/**
 * @brief 发送姿态数据帧，包含欧拉角和偏移量信息
 * @details 通过 UART 发送指令码 0x07 的姿态帧，帧格式为：
 *          帧头(0xFF 0xAA) + 长度 + 指令码 + 欧拉角数据(6字节) +
 *          偏移量数据(6字节) + 校验和。欧拉角放大100倍后取整，
 *          偏移量放大1000倍后取整，均以大端序排列。
 * @param ang_x X轴欧拉角，单位：度
 * @param ang_y Y轴欧拉角，单位：度
 * @param ang_z Z轴欧拉角，单位：度
 * @param off_x X轴偏移量，单位：毫米
 * @param off_y Y轴偏移量，单位：毫米
 * @param off_z Z轴偏移量，单位：毫米
 * @return 无
 */
void Send_Attitude_Frame(float ang_x, float ang_y, float ang_z,float off_x, float off_y, float off_z)

{
      uint8_t frame[17];
     {}

    frame[0] = 0xFF;
    frame[1] = 0xAA;
    frame[2] = 12;                     // 长度 = 1(自身) + 1(指令) + 12(数据)
    frame[3] = 0x07;                     // 指令码 0x07 表示欧拉角上报

    int16_t ix = (int16_t)(ang_x * 100);
    int16_t iy = (int16_t)(ang_y * 100);
    int16_t iz = (int16_t)(ang_z * 100);

    frame[4] = (ix >> 8) & 0xFF;
    frame[5] = ix & 0xFF;
    frame[6] = (iy >> 8) & 0xFF;
    frame[7] = iy & 0xFF;
    frame[8] = (iz >> 8) & 0xFF;
    frame[9] = iz & 0xFF;
    
    int16_t offx_mm = (int16_t)(off_x * 1000);
    int16_t offy_mm = (int16_t)(off_y * 1000);
    int16_t offz_mm = (int16_t)(off_z * 1000);
    
    frame[10] = (offx_mm >> 8) & 0xFF;
    frame[11] = offx_mm & 0xFF;
    frame[12] = (offy_mm >> 8) & 0xFF;
    frame[13] = offy_mm & 0xFF;
    frame[14] = (offz_mm >> 8) & 0xFF;
    frame[15] = offz_mm & 0xFF;
    

    uint8_t checksum = 0;
    for (int i = 2; i <= 15; i++) {
        checksum += frame[i];
    }
    frame[16] = checksum;
    UART_SafeTransmit_DMA(frame, 17);
}

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void MAX31865_App_Init(void)                     // MAX31865 应用初始化函数
{
    HAL_StatusTypeDef status = MAX31865_Init(&hmax31865, // 调用初始化函数并获取返回状态
                                             &hspi2,      // SPI 句柄
                                             GPIOB,       // CS 引脚所在 GPIO 端口
                                             GPIO_PIN_12, // CS 引脚号
                                             RTD_PT100,   // 使用 PT100 型 RTD
                                             430,         // 参考电阻值 430Ω
                                             WIRE_3,      // 3 线制
                                             FILTER_50HZ);// 50Hz 陷波滤波器
    if (status == HAL_OK) {                      // 若初始化成功
        uint32_t start = HAL_GetTick();          // 获取当前系统 tick
        while ((HAL_GetTick() - start) < 20) {   // 延时 20ms，等待偏置电压稳定
            // 等待偏置电压稳定                 // 空循环，不做其他操作
        }
    }
}

/**
  * @brief  发送地质产状帧 (11 字节, 指令: 0x08)
  */
//void Send_Geological_Frame(float strike, float dip_dir, float dip_angle)
//{
//    uint8_t frame[11];
//    frame[0] = 0xFF;
//    frame[1] = 0xAA;
//    frame[2] = 6;                      
//    frame[3] = 0x08;                   

//    int16_t st_scaled = (int16_t)(strike * 100);
//    int16_t dd_scaled = (int16_t)(dip_dir * 100);
//    int16_t da_scaled = (int16_t)(dip_angle * 100);

//    frame[4] = (st_scaled >> 8) & 0xFF;
//    frame[5] = st_scaled & 0xFF;
//    frame[6] = (dd_scaled >> 8) & 0xFF;
//    frame[7] = dd_scaled & 0xFF;
//    frame[8] = (da_scaled >> 8) & 0xFF;
//    frame[9] = da_scaled & 0xFF;

//    uint8_t checksum = 0;
//    for (int i = 2; i <= 9; i++) {
//        checksum += frame[i];
//    }
//    frame[10] = checksum;
//    UART_SafeTransmit_DMA(frame, 11);
//}


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SPI1_Init();
  MX_USART2_UART_Init();
  MX_SPI2_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */
    HAL_UART_Receive_IT(&huart1, &rx_byte_im948, 1);	// 打开串口接收中断
  Dbp("--- IM948 HAL test start FirmwareVer:%s ---\r\n", "V1.05");
    
  HAL_Delay(1500);    						// 传感器上电延时

  Cmd_03();									// 1 唤醒传感器
  HAL_Delay(50);
    /* * 设置设备参数
 * @param accStill    惯导-静止状态加速度阀值 单位dm/s?
 * @param stillToZero 惯导-静止归零速度(单位cm/s) 0:不归零 255:立即归零
 * @param moveToZero  惯导-动态归零速度(单位cm/s) 0:不归零
 * @param isCompassOn 1=需融合磁场 0=不融合磁场
 * @param barometerFilter 气压计的滤波等级[取值0-3],数值越大越平稳但实时性越差
 * @param reportHz 数据主动上报的传输帧率[取值0-250HZ], 0表示0.5HZ
 * @param gyroFilter    陀螺仪滤波系数[取值0-2],数值越大越平稳但实时性越差
 * @param accFilter     加速计滤波系数[取值0-4],数值越大越平稳但实时性越差
 * @param compassFilter 磁力计滤波系数[取值0-9],数值越大越平稳但实时性越差
 * @param Cmd_ReportTag 功能订阅标识*/
  Cmd_12(8, 0, 0,  1, 2, 10, 1, 2, 5, 0x00D0); // 2 设置设备参数
  Cmd_19();									// 3 开启数据主动上报
 //Cmd_18();
  HAL_Delay(50);
  MAX31865_App_Init();                                  // 初始化 MAX31865 温度传感器

  HAL_TIM_Base_Start(&htim1);                        // 启动定时器1的时基（用于脉冲计数）
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);          // 启动定时器2通道1 PWM（控制LED亮度）
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);         // 启动定时器3通道1 PWM（控制电机）

  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 1); // 设置 LED 初始占空比为1（几乎熄灭）
  Set_Motor_Speed(0);                            // 设置电机初始速度为0（停止）

  /* 启动接收中断前，清空 USART2 可能存在的错误标志 */ // 注释
  __HAL_UART_CLEAR_OREFLAG(&huart2);             // 清除 UART2 的溢出标志
  HAL_UART_Receive_IT(&huart2, &rx_byte, 1);    // 启动 UART2 中断接收，一次一个字节

  last_gamma_tick = HAL_GetTick();               // 记录当前时刻作为伽马定时基准
    uint32_t last_attitude_send_tick = 0;
    last_env_tick = HAL_GetTick();
    // 初始化对象，绑定 USART3
Gamma_Init(&hGamma, &huart3);

// 开启串口3中断接收 (一次接收1个字节)
HAL_UART_Receive_IT(&huart3, &rx3_byte, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)                                      // 主循环
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
//    static uint32_t uart_test_tick = 0;        // 定义静态计时变量
//    
//    if (HAL_GetTick() - uart_test_tick >= 1000) // 每隔 1000ms（1秒）触发一次
//    {
//        uart_test_tick = HAL_GetTick();        // 更新计时
//        
//        // 定义要发送的 ASCII 测试字符串
//        uint8_t tx_msg[] = "MCU TX Test!\r\n"; 
//        
//        // 通过 USART2 (H1的2脚) 发送出去
//        HAL_UART_Transmit(&huart2, tx_msg, sizeof(tx_msg)-1, 100);
        
        // HAL_UART_Transmit(&huart1, tx_msg, sizeof(tx_msg)-1, 100);
                 // 获取当前系统滴答值
        im948_test();
    uint32_t now = HAL_GetTick();
    // 持续处理 FIFO，不丢任何数据
    U8 rxByte;
    while (UartFifo.Cnt > 0) 
        {
        rxByte = UartFifo.RxBuf[UartFifo.Out];
        if (++UartFifo.Out >= FifoSize) UartFifo.Out = 0;
        __disable_irq();
        UartFifo.Cnt--;
        __enable_irq();
        Cmd_GetPkt(rxByte);   // 不断喂数据，isNewData 会被置位
    }

if ((now - last_attitude_send_tick >= 100) && isNewData)
    {
        last_attitude_send_tick = now;
        
        // 1. 发送最新的欧拉角
        Send_Attitude_Frame(AngleX, AngleY, AngleZ, offsetX_m, offsetY_m, offsetZ_m);
        
        // 2. 调用封装好的转换层进行解算 (一行代码搞定)
        GeologicalAttitude geo = convertFullRangeEulerToGeological(AngleZ, AngleY, AngleX);
        
        // 3. 将解算结果打包发送给上位机
       // Send_Geological_Frame((float)geo.strike, (float)geo.dipDirection, (float)geo.dipAngle);
        
        isNewData = 0;   
    }
    // 环境数据帧：每 2000ms 发送一次
    if (now - last_env_tick >= 1000) {
        last_env_tick = now;
        Send_Environment_Frame(temperature, airPressure, height_mm);
    }


    // ---------- 2. 伽马 (1000ms) ----------
// 1. 运行超时看门狗 (防止干扰导致状态机卡死)
    Gamma_CheckTimeout(&hGamma);
    
// 2. 每隔 1000ms 请求一次 CPS 数据
    if (now - last_gamma_tick >= 1000) 
    {
        last_gamma_tick = now;
        Gamma_Req_CountRate(&hGamma); 
    }
    
    // 3. 检查是否成功解析到新数据返回
    if (hGamma.cps_updated_flag == 1) 
    {
        hGamma.cps_updated_flag = 0; // 清除标志位，等待下一次更新
        
        // 取出最新的数据
        uint32_t current_cps = hGamma.latest_cps;
        
        // 发送给你电脑上的串口助手
        Send_Gamma_Frame(current_cps); 
    }
    // ---------- 3. 温度状态机 ----------
    switch (temp_state) {                        // 根据当前温度状态机状态执行
        case TEMP_IDLE:                          // 空闲状态
            if (MAX31865_StartOneShotConversion(&hmax31865) == HAL_OK) { // 启动单次转换并判断成功
                temp_conv_start_tick = HAL_GetTick(); // 记录转换启动时刻
                temp_state = TEMP_WAIT_CONV;     // 进入等待转换完成状态
            }
            break;                               // 跳出 switch

        case TEMP_WAIT_CONV:                     // 等待转换完成状态
            if ((HAL_GetTick() - temp_conv_start_tick) >= 500) { // 判断是否超过 70ms 转换时间
                temp_state = TEMP_READ;          // 切换到读取状态
            }
            break;

        case TEMP_READ: {                        // 读取温度数据状态
            uint8_t fault_status;                // 故障状态变量
            float resistance, temp_approx, temp_precise; // 电阻、近似温度、精确温度
            MAX31865_ReadFaultStatus(&hmax31865, &fault_status); // 读取故障状态
            if (fault_status == 0) {             // 若无故障
                if (MAX31865_ReadAll(&hmax31865, &resistance, &temp_approx, &temp_precise) == HAL_OK) { // 读取全部温度信息并成功
                    Send_Temperature_Frame(temp_precise); // 发送精确温度帧
                }
            } else {
                MAX31865_ClearFaultStatus(&hmax31865); // 有故障则清除故障状态
            }
            temp_state = TEMP_IDLE;              // 返回空闲状态，准备下一次转换
            break;
        }

        default:                                 // 意外状态
            temp_state = TEMP_IDLE;              // 直接回到空闲
            break;
    }

    // ---------- 4. 电机定时停机 ----------
    if (motor_timed_flag == 1 && HAL_GetTick() >= motor_stop_tick) { // 若使能定时停机且已到时间
        Set_Motor_Speed(0);                      // 停止电机
        motor_timed_flag = 0;                    // 清除定时标志
    }
    /* 处理缓存的命令帧（非中断上下文，可以安全阻塞） */
if (cmd_ready) {
    if (cmd_frame_type == 0) {
        Process_Host_Command(cmd_frame_buf);
    } else {
        Process_IM948_Command(cmd_frame_buf, cmd_frame_len);
    }
    cmd_ready = 0;

}
//    // 主循环快速轮询，无阻塞延时          // 注释
 
    }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void Set_Motor_Speed(int16_t speed)              // 设置电机速度，速度范围 -100~100
{
    if (speed > 100)  speed = 100;               // 正向限幅
    if (speed < -100) speed = -100;              // 反向限幅

    if (speed >= 0) {                            // 正向旋转（或停止）
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET); // 方向引脚设为低电平（正转）
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, speed);  // 设置 PWM 占空比
    } else {                                     // 反向旋转
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);   // 方向引脚设为高电平（反转）
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, (uint16_t)(-speed)); // 设置 PWM 占空比（绝对值）
    }
}

void Process_Host_Command(uint8_t *frame)        // 处理来自上位机的命令帧
{
    uint8_t cmd = frame[3];                      // 获取指令码（帧索引3）

    if (cmd == 0x0B) {                           // 指令 0x0B：设置 LED 亮度
        uint8_t led_pwm = frame[4];              // 读取 PWM 值
        if (led_pwm > 100) led_pwm = 100;        // 限幅最大 100
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, led_pwm); // 更新 LED 占空比
    }
    else if (cmd == 0x0C) {                      // 指令 0x0C：电机控制     
        uint8_t dir     = frame[4];              // 方向字节
        uint8_t pwm     = frame[5];              // 速度字节
        uint8_t time_h  = frame[6];              // 运行时间高字节
        uint8_t time_l  = frame[7];              // 运行时间低字节

        int16_t target_speed = pwm;              // 目标速度
        if (target_speed > 100) target_speed = 100; // 限幅
        if (dir == 0x10)                         // 如果方向字节为 0x10，表示反向
            
        {
            target_speed = -target_speed;        // 速度取反
        } 
        else if (dir != 0x01) {                  // 若方向既非 0x01 也非 0x10
            Set_Motor_Speed(0);                  // 非法方向，停车
            motor_timed_flag = 0;                // 取消定时
            return;                              // 退出处理
        }
        Set_Motor_Speed(target_speed);           // 设置速度

        uint16_t time_val = (time_h << 8) | time_l; // 组合 16 位时间值（单位可能是4ms）
        if (time_val > 0 && pwm > 0) {           // 若时间>0 且速度不为0
            uint32_t run_time_ms = time_val * 4; // 计算实际毫秒时间
            motor_stop_tick = HAL_GetTick() + run_time_ms; // 计算停机时刻
            motor_timed_flag = 1;                // 使能定时停机
        } else {
            motor_timed_flag = 0;                // 否则取消定时
        }

    }
    else if (cmd == 0x31)
    {
        if (rx_len >= 17)
        {
            uint8_t status = Flash_Write(FLASH_ADDR_CFG1, &frame[4]); // 将数据写入 Flash
            Send_Acknowledge(0x33, 0x31, status); // 发送确认帧，回复命令码和状态
        }
        else {
            Send_Acknowledge(0x33, 0x31, 0xFF); // 数据长度不足，回复错误状态
        }
    }
    else if (cmd == 0x32)
    {
        if (rx_len >= 17)
        {
            uint8_t status = Flash_Write(FLASH_ADDR_CFG2, &frame[4]); // 将数据写入 Flash
            Send_Acknowledge(0x33, 0x32, status); // 发送确认帧，回复命令码和状态
        }
        else {
            Send_Acknowledge(0x33, 0x32, 0xFF); // 数据长度不足，回复错误状态
        }
    }
    else if (cmd == 0x34)
    {
        uint8_t buf[16];
        Flash_ReadCfg(FLASH_ADDR_CFG1, buf);
        Send_FlashData_Frame(0x35, buf); 
    }
    else if (cmd == 0x36)
    {
        uint8_t buf[16];
        Flash_ReadCfg(FLASH_ADDR_CFG2, buf);
        Send_FlashData_Frame(0x37, buf);
    }
    else {
        Send_Acknowledge(cmd, cmd, 1); // 未知命令，回复原命令码和错误状态
    }

}

extern unsigned char Cmd_GetPkt(unsigned char byte);

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) // UART 接收完成中断回调
{
    if (huart->Instance == USART1) 
    {
        Fifo_in(rx_byte_im948);
        // 重新启用接收中断，以便继续接收数据
        HAL_UART_Receive_IT(huart, &rx_byte_im948, 1);
    }
    if (huart->Instance == USART2) {             // 确认是 USART2
        static uint32_t rx_tick = 0;
        //非状态0时，检查超时10ms
        if (rx_state != 0 && (HAL_GetTick()- rx_tick > 10))
        {
            rx_state = 0;
        }
switch (rx_state) {
    case 0: // 等待帧头1
        if (rx_byte == 0xFF) {
            rx_buf[0] = rx_byte;
            rx_state = 1;
            rx_tick = HAL_GetTick();
        } else {
            im948_ctl = rx_byte; // 兼容单字符调试
        }
        break;

    case 1: // 等待帧头2
        if (rx_byte == 0xAA || rx_byte == 0xAB)
        {
            rx_buf[1] = rx_byte;
            rx_state = 2;
        } else {
            rx_state = 0;
        }
        break;

    case 2: // 接收长度
        rx_buf[2] = rx_byte;
        rx_len = rx_byte;
        rx_cnt = 0;
        if (rx_len > 64) {
            rx_state = 0;
        } else {
            rx_state = 3;
            rx_tick = HAL_GetTick();
        }
        break;

    case 3: // 接收数据（指令码 + 参数）
        rx_buf[3 + rx_cnt] = rx_byte;
        rx_cnt++;
        if (rx_cnt >= rx_len) {
            rx_state = 4; // 切换到校验和状态
        }
        else 
        {
                        rx_tick = HAL_GetTick();

        }
        break;

case 4: // 接收校验和
{
    uint8_t calc_cs = 0;
    for (int i = 2; i <= (2 + rx_len); i++) {
        calc_cs += rx_buf[i];
    }
    if (calc_cs == rx_byte) {
        // 缓存帧，等待主循环处理（避免中断阻塞）
        if (cmd_ready == 0) {   // 上一帧还未处理，直接丢弃（或改用队列）
            memcpy(cmd_frame_buf, rx_buf, rx_len + 4); // 拷贝帧头+长度+数据+校验
            cmd_frame_len = rx_len;
            cmd_frame_type = (rx_buf[1] == 0xAA) ? 0 : 1;
            cmd_ready = 1;
        }
    }
    rx_state = 0;
    break;
}
    default:
        rx_state = 0;
        break;
}

        /* 重新使能接收中断 */ 
        if (__HAL_UART_GET_FLAG(&huart2, UART_FLAG_ORE)) { 
            volatile uint32_t tmp = huart2.Instance->SR; 
            tmp = huart2.Instance->DR;           
            (void)tmp;
        }
        HAL_UART_Receive_IT(&huart2, &rx_byte, 1); 
    }
    
    // 处理串口3 (伽马探测器) 保持不变
    if (huart->Instance == USART3) 
    {
        Gamma_ParseByte(&hGamma, rx3_byte);
        HAL_UART_Receive_IT(&huart3, &rx3_byte, 1);
    }
}

void Send_IM948_Response(uint8_t orig_cmd, uint8_t status)
{
     uint8_t resp[6]; // 静态数组
    
    // 如果发送过快，等待上一个包发完

    resp[0] = 0xFF;
    resp[1] = 0xAB;
    resp[2] = 0x03;          
    resp[3] = orig_cmd;
    resp[4] = status;
    resp[5] = resp[2] + resp[3] + resp[4]; 
    
    UART_SafeTransmit_DMA(resp, 6);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) // UART 错误回调
{
    if (huart->Instance == USART2) {             // 确认是 USART2
        /* 标准清除 ORE 的方法：先读 SR，再读 DR */ // 注释
        volatile uint32_t tmp = huart2.Instance->SR; // 读取状态寄存器

        tmp = huart2.Instance->DR;               // 读取数据寄存器
        (void)tmp;

        huart->ErrorCode = HAL_UART_ERROR_NONE;  // 清除错误标志
        /* 不要在此处调用 HAL_UART_Receive_IT，因为 HAL 的中断处理链会随后调用 */ // 注释
        /* 但是如果 HAL 没帮我们重启，可在此处安全重启 */ // 注释
        HAL_UART_Receive_IT(&huart2, &rx_byte, 1); // 再次尝试重启接收中断
    }
}


#include "stm32f1xx_hal_flash_ex.h"
/**
 * @brief  将数据写入 Flash 的指定地址 (改为大端模式)
 * @param  address: Flash 存储地址，必须是页起始地址
 * @param  data  : 16字节数据指针
 * @retval 0: 成功，1: 失败, 2: 写入失败
 */
static uint8_t Flash_Write(uint32_t address, uint8_t *data)
{
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t PageError = 0;
    HAL_StatusTypeDef status;
    
    // 配置擦除初始化结构
    EraseInitStruct.TypeErase = FLASH_TYPEERASE_PAGES;
    EraseInitStruct.PageAddress = address;
    EraseInitStruct.NbPages = 1;
    
    __disable_irq();
    HAL_FLASH_Unlock(); // 解锁 Flash 以允许写入
    
    // 擦除目标页
    status = HAL_FLASHEx_Erase(&EraseInitStruct, &PageError);
    if (status != HAL_OK) {
        HAL_FLASH_Lock(); // 锁定 Flash
        __enable_irq();
        return 1; // 擦除失败
    }
    
    // 大端模式写入 16 字节数据 (高字节在前，低字节在后)
    for (uint8_t i = 0; i < 16; i += 2)
    {
        // 组合成 16 位半字，data[i] 做高 8 位，data[i+1] 做低 8 位
        uint16_t halfword = (data[i] << 8) | data[i+1]; 
        
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, address + i, halfword) != HAL_OK) {
            HAL_FLASH_Lock(); // 锁定 Flash
            __enable_irq();
            return 2; // 写入失败
        }
    }
    
    HAL_FLASH_Lock(); 
    __enable_irq();
    return 0; // 成功
}
// 大端模式读取 16 字节数据
static void Flash_ReadCfg(uint32_t address, uint8_t *data)
{
    for (uint8_t i = 0; i < 16; i += 2) {
        // 每次读取一个 16 位半字
        uint16_t halfword = *(__IO uint16_t *)(address + i); 
        
        // 按照大端模式拆分：高 8 位给前一个字节，低 8 位给后一个字节
        data[i]     = (halfword >> 8) & 0xFF; 
        data[i+1]   = halfword & 0xFF;
    }
}

/**
  * @brief  发送写操作确认帧（7字节，无多余尾字节）
  * @param  reply_cmd : 回复指令码 0x33
  * @param  orig_cmd  : 原始写命令 0x31 或 0x32
  * @param  status    : 0=成功，0xFF=长度错误，1/2=Flash操作失败
  */
void Send_Acknowledge(uint8_t reply_cmd, uint8_t orig_cmd, uint8_t Status)
{
     uint8_t ack[7]; // 静态数组
    
    ack[0] = 0xFF;
    ack[1] = 0xAA;
    ack[2] = 0x04;
    ack[3] = reply_cmd;
    ack[4] = orig_cmd;
    ack[5] = Status;
    ack[6] = (ack[2] + ack[3] + ack[4] + ack[5]);
    
    UART_SafeTransmit_DMA(ack, 7);
}
/**
  * @brief  发送读取回复帧（21字节，携带16字节数据）
  * @param  cmd  : 0x35 或 0x37
  * @param  data : 16字节数据
  */
 void Send_FlashData_Frame(uint8_t cmd, uint8_t *data)
{
     uint8_t frame[21]; // 静态数组
    
    frame[0] = 0xFF;
    frame[1] = 0xAA;
    frame[2] = 0x12;
    frame[3] = cmd;
    for (uint8_t i = 0; i < 16; i++) {
        frame[4 + i] = data[i];
    }

    uint8_t checksum = 0;
    for (int i = 2; i < 20; i++) {
        checksum += frame[i];
    }
    frame[20] = checksum;
        UART_SafeTransmit_DMA(frame, 21);
}

//DMA发送完成中断回调
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart -> Instance == USART2)
    {
        tx2_dma_busy = 0;//清楚标志位 ,允许下次发送
    }
}
 /**
  * @brief 向伽马计数器发送读取计数率请求 (9字节, 指令: 0x54)
  */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
