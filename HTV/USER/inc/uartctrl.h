/*******************************************************************
* @Company:	WuHan GOOD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	uartctrl.h
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2016-07-05:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/

#ifndef UARTCTRL_H
#define UARTCTRL_H

#include "packoperate.h"
#include "global.h"

void uartCtrlInit(void);

void USART1_IRQHandler(void);

void USART2_IRQHandler(void);

void USART3_IRQHandler(void);

void UART4_IRQHand(void);

void UART5_IRQHand(void);

int uart1Send(u8* buf, s32 bufsize);

int uart2Send(u8* buf, s32 bufsize);

int uart3Send(u8* buf, s32 bufsize);

int uart4Send(u8* buf, s32 bufsize);

int uart5Send(u8* buf, s32 bufsize);

static int uartSend(USART_TypeDef *USARTx, u8* buf, s32 bufsize);

static void uart1Init(void);

static void uart2Init(void);

static void uart3Init(void);

static void uart4Init(void);

static void uart5Init(void);

static void uartPutRxData(USART_TypeDef *USARTx, u8 Res);

#endif // UARTCTRL_H
