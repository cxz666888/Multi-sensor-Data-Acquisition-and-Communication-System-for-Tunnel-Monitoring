#include "uartctrl.h"
#include "cmdctrl.h"

///
/// \brief uartCtrlInit
/// 串口控制器初始化
///
void uartCtrlInit(void)
{
    uart1Init();

    uart2Init();

    uart3Init();

    uart4Init();

    uart5Init();
}

///
/// \brief uart1Init
/// 串口1初始化
///
static void uart1Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    USART_DeInit(USART1);

    GPIO_InitStruct.GPIO_Pin = UART1_TX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(UART1_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = UART1_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(UART1_RX_PORT, &GPIO_InitStruct);

    RCC_APB1PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);

    GPIO_PinRemapConfig(GPIO_Remap_USART1, ENABLE);

    USART_InitStruct.USART_BaudRate = 9600;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStruct);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART1, ENABLE);
}

///
/// \brief uart2Init
/// 串口2初始化
///
static void uart2Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStructure;
    USART_DeInit(USART2);

    GPIO_InitStruct.GPIO_Pin = UART2_TX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(UART2_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = UART2_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(UART2_RX_PORT, &GPIO_InitStruct);

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    // 串口参数设置
    USART_InitStruct.USART_BaudRate = 9600;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART2, &USART_InitStruct);

    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);

    USART_ClearITPendingBit(USART2, USART_IT_TC);

    USART_Cmd(USART2, ENABLE);
}

///
/// \brief uart3Init
/// 串口3初始化
///
static void uart3Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
	  NVIC_InitTypeDef NVIC_InitStructure;
    USART_DeInit(USART3);

    GPIO_InitStruct.GPIO_Pin = UART3_TX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(UART3_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = UART3_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(UART3_RX_PORT, &GPIO_InitStruct);

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

    GPIO_PinRemapConfig(GPIO_PartialRemap_USART3, ENABLE);

    USART_InitStruct.USART_BaudRate = 9600;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART3, &USART_InitStruct);

    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
		USART_ClearITPendingBit(USART2, USART_IT_TC);
    USART_Cmd(USART3, ENABLE);
		
		NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

///
/// \brief uart4Init
/// 串口4初始化
///
static void uart4Init(void)
{

}

///
/// \brief uart5Init
/// 串口5初始化
///
static void uart5Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    USART_DeInit(UART5);

    GPIO_InitStruct.GPIO_Pin = UART5_TX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(UART5_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = UART5_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(UART5_RX_PORT, &GPIO_InitStruct);

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART5, ENABLE);

    USART_InitStruct.USART_BaudRate = 9600;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(UART5, &USART_InitStruct);

    USART_ITConfig(UART5, USART_IT_RXNE, ENABLE);
    USART_Cmd(UART5, ENABLE);
}

///
/// \brief uart1Send
/// 串口1发送数据
///
/// \param buf
/// 数据缓存
///
/// \param bufsize
/// 数据长度
///
/// \return
/// 发送的字节数
///
int uart1Send(u8* buf, s32 bufsize)
{
    return uartSend(USART1, buf, bufsize);
}

///
/// \brief uart2Send
/// 串口2发送数据
///
/// \param buf
/// 数据缓存
///
/// \param bufsize
/// 数据长度
///
/// \return
/// 发送的字节数
///
int uart2Send(u8* buf, s32 bufsize)
{
    return uartSend(USART2, buf, bufsize);
}

///
/// \brief uart3Send
/// 串口3发送数据
///
/// \param buf
/// 数据缓存
///
/// \param bufsize
/// 数据长度
///
/// \return
/// 发送的字节数
///
int uart3Send(u8* buf, s32 bufsize)
{
    return uartSend(USART3, buf, bufsize);       
}

///
/// \brief uart4Send
/// 串口4发送数据
///
/// \param buf
/// 数据缓存
///
/// \param bufsize
/// 数据长度
///
/// \return
/// 发送的字节数
///
int uart4Send(u8* buf, s32 bufsize)
{
    return uartSend(UART4, buf, bufsize);
}

///
/// \brief uart5Send
/// 串口5发送数据
///
/// \param buf
/// 数据缓存
///
/// \param bufsize
/// 数据长度
///
/// \return
/// 发送的字节数
///
int uart5Send(u8* buf, s32 bufsize)    
{
    return uartSend(UART5, buf, bufsize);
}

///
/// \brief uartSend
/// 串口发送数据
///
/// \param USARTx
/// 串口结构
///
/// \param buf
/// 数据缓存
///
/// \param bufsize
/// 数据长度
///
/// \return
/// 发送的字节数
///
static int uartSend(USART_TypeDef *USARTx, u8* buf, s32 bufsize)
{
    for (int i = 0 ; i < bufsize; i ++)
    {
        while (USART_GetFlagStatus(USARTx, USART_FLAG_TC) == RESET)
        {

        }
        USART_SendData(USARTx, buf[i]);
    }
    while (USART_GetFlagStatus(USARTx, USART_FLAG_TC) == RESET);
    return bufsize;
}

///
/// \brief USART1_IRQHandler
/// 串口1中断
///
void USART1_IRQHandler(void)
{

}

///
/// \brief USART2_IRQHandler
/// 串口2中断
///
void USART2_IRQHandler(void)
{

}

///
/// \brief USART3_IRQHandler
/// 串口3中断
///
void USART3_IRQHandler(void)
{
    if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)
    {
        u8 Res =USART_ReceiveData(USART3);
        uartPutRxData(USART3, Res);
    }
    if(USART_GetITStatus(USART3, USART_IT_ORE) != RESET)
    {
        USART_ClearITPendingBit(USART3,USART_IT_ORE);
        USART_ReceiveData( USART3 );
    }
}

///
/// \brief USART4_IRQHandler
/// 串口4中断
///
void UART4_IRQHandler(void)
{

}

///
/// \brief USART5_IRQHandler
/// 串口5中断
///
void UART5_IRQHandler(void)
{

}

///
/// \brief uartPutRxData
/// 串口接收到一个字节
///
/// \param USARTx
/// 串口结构
///
/// \param Res
/// 接收的字节
///
static void uartPutRxData(USART_TypeDef *USARTx, u8 Res)
{
    uartContextDs *pUart;
    if (gCmdUartContext[eCmdUartNOSensor].dev == USARTx)
    {
        pUart = &(gCmdUartContext[eCmdUartNOSensor]);
        uartPutRxChar(pUart, Res);
        if (pUart->recvPackage == FALSE)
        {
            return;
        }
        cmdTask(pUart);
    }
}

///
/// \brief fputc
/// 重定义putc函数，这样可以使用printf函数从串口1打印输出
///
/// \param ch
/// 打印内容
///
/// \param f
/// 文件指针
///
/// \return
/// 打印字节数
///
int fputc(int ch, FILE *f)
{
    while (USART_GetFlagStatus(PRINT_UART, USART_FLAG_TC) == RESET)
    {
    }
    USART_SendData(PRINT_UART, (u8)ch);
    while (USART_GetFlagStatus(PRINT_UART, USART_FLAG_TC) == RESET)
    {
    }
    return ch;
}

///
/// \brief fgetc
/// 重定义getc函数，这样可以使用scanf函数从串口1输入数据
///
/// \param f
/// 文件指针
///
/// \return
/// 读出的字节数
///
int fgetc(FILE *f)
{
    while (USART_GetFlagStatus(PRINT_UART, USART_FLAG_RXNE) == RESET)
    {

    }
    return (int)USART_ReceiveData(PRINT_UART);
}
