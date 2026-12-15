/*******************************************************************
* @Company:	WuHan OD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	macro.h
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2016-07-05:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/
#ifndef MACRO_H
#define MACRO_H

#include "includes.h"

// 应用程序名称
#define PROJECT_NAME                "HTV-wireless"

// 喂狗
#define FEED_DOG()                  IWDG_ReloadCounter()

// 系统时钟
#define SYS_CLOCK                   72000000
						
// 空指针
#ifndef NULL
#define NULL                        0
#endif

// 内存管理块大小为32字节
#define MEM_BLOCK_SIZE              32

// 最大管理内存 96K
#define MEM_MAX_SIZE                32 * 1024

// 内存表大小
#define MEM_ALLOC_TABLE_SIZE        MEM_MAX_SIZE / MEM_BLOCK_SIZE

// 帧头
#define FRAME_HEAD_LOW              0xFF
#define FRAME_HEAD_HIGH             0xAA

// 串口接收最大缓存
#define  COMM_RX_BUF_SIZE           4096

// 串口发送最大缓存
#define  COMM_TX_BUF_SIZE           1024

// 打印串口
#define PRINT_UART                  USART1

// 串口1引脚
#define UART1_RX_PORT               GPIOA
#define UART1_RX_PIN                GPIO_Pin_10

#define UART1_TX_PORT               GPIOA
#define UART1_TX_PIN                GPIO_Pin_9

// 串口2引脚
#define UART2_RX_PORT               GPIOA
#define UART2_RX_PIN                GPIO_Pin_3

#define UART2_TX_PORT               GPIOA
#define UART2_TX_PIN                GPIO_Pin_2

// 串口3引脚
#define UART3_RX_PORT               GPIOC
#define UART3_RX_PIN                GPIO_Pin_11

#define UART3_TX_PORT               GPIOC
#define UART3_TX_PIN                GPIO_Pin_10

// 串口5引脚
#define UART5_RX_PORT               GPIOD
#define UART5_RX_PIN                GPIO_Pin_2

#define UART5_TX_PORT               GPIOC
#define UART5_TX_PIN                GPIO_Pin_12

// 心跳灯的PWM引脚
#define HEART_LED_PORT              GPIOC
#define HEART_LED_PIN               GPIO_Pin_9

// 深度编码器定时器
#define DEPTH_ENCODER_TIMER         TIM2

// 深度编码器AB脚
#define DEPTH_ENCODER_A_PORT        GPIOA
#define DEPTH_ENCODER_A_PIN         GPIO_Pin_0

#define DEPTH_ENCODER_B_PORT        GPIOA
#define DEPTH_ENCODER_B_PIN         GPIO_Pin_1

// 深度编码器线数
#define DEPTH_ENCODER_PPR           (u16)2500

// 获取编码器值定时器
#define GET_ENCODER_TIMER           TIM6

// 软中断线
#define SOFTWARE_INTERRUPT_PORT     GPIOC
#define SOFTWARE_INTERRUPT_PIN      GPIO_Pin_5
#endif // MACRO_H
