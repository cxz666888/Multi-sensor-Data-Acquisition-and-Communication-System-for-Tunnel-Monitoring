#include "bspinit.h"

///
/// \brief bspInit
/// 板卡初始化
///
void bspInit(void)
{
    // 中断控制器初始化
    NVIC_Configuration();

    // 时钟初始化
    RCC_Configuration();

    // 看门狗初始化
    //IWDG_Configuration();

    // 系统滴答时钟初始化
    SysTick_Configuration();
}

///
/// \brief RCC_Configuration
/// 时钟初始化
///
static void RCC_Configuration(void)
{
    ErrorStatus HSEStartUpStatus = ERROR;
    // 将外设RCC寄存器重设为缺省值
    RCC_DeInit();

    // 设置外部高速晶振（HSE）
    RCC_HSEConfig(RCC_HSE_ON);

    // 等待HSE起振
    HSEStartUpStatus = RCC_WaitForHSEStartUp();
    if(HSEStartUpStatus == SUCCESS)
    {
        // 设置AHB时钟（HCLK）
        RCC_HCLKConfig(RCC_SYSCLK_Div1);
        // 设置高速AHB时钟（PCLK2）
        RCC_PCLK2Config(RCC_HCLK_Div2);
        // 设置低速AHB时钟（PCLK1）
        RCC_PCLK1Config(RCC_HCLK_Div2);
        // 设置FLASH存储器延时时钟周期数
        FLASH_SetLatency(FLASH_Latency_2);
        // 选择FLASH预取指缓存的模式
        FLASH_PrefetchBufferCmd(FLASH_PrefetchBuffer_Enable);
        // 设置PLL时钟源及倍频系数
        // PLL2 配置信息: PLLCLK = (HSE / 5) * 8 = 40 MHz
        RCC_PREDIV2Config(RCC_PREDIV2_Div5);
        RCC_PLL2Config(RCC_PLL2Mul_8);
        // 使能PLL2
        RCC_PLL2Cmd(ENABLE);
        // 等待PLL2起震
        while (RCC_GetFlagStatus(RCC_FLAG_PLL2RDY) == RESET)
        {
        }

        RCC_PREDIV1Config(RCC_PREDIV1_Source_PLL2, RCC_PREDIV1_Div5);
        RCC_PLLConfig(RCC_PLLSource_PREDIV1, RCC_PLLMul_9);
        // 使能PLL
        RCC_PLLCmd(ENABLE);
        // 等待PLL起震
        while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET)
        {
        }
        // 设置系统时钟（SYSCLK）选择PLL作为系统时钟
        RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
        // PLL返回用作系统时钟的时钟源
        while(RCC_GetSYSCLKSource() != 0x08)
        {
        }
    }
    // 使能GPIO时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_GPIOB |
                           RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_GPIOD |
                           RCC_APB2Periph_GPIOE |
                           RCC_APB2Periph_GPIOF |
                           RCC_APB2Periph_AFIO, ENABLE);
}

///
/// \brief NVIC_Configuration
/// 中断配置初始化
///
static void NVIC_Configuration(void)
{
#ifdef  VECT_TAB_RAM  
  NVIC_SetVectorTable(NVIC_VectTab_RAM, 0x0);
#else
  NVIC_SetVectorTable(NVIC_VectTab_FLASH, 0x0000);
#endif
  // 8个抢占优先级 2个响应优先级
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_3);
}

///
/// \brief SysTick_Configuration
/// 系统滴答时钟初始化
///
static void SysTick_Configuration(void)
{
    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK);
    if(SysTick_Config(SYS_CLOCK / 1000))
    {
        while(1);
    }
    NVIC_SetPriority(SysTick_IRQn, 0);
}

///
/// \brief IWDG_Configuration
/// 看门狗初始化
///
static void IWDG_Configuration(void)
{
    //RCC_APB1PeriphClockCmd(RCC_APB1Periph_WWDG, ENABLE);
    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);

    //设置分频系数40k/16 = 2500Hz
    IWDG_SetPrescaler(IWDG_Prescaler_16);

    //设置重新装载值，当喂狗后，看门狗从这个值开始递减，
    //那么触发看门狗的时间就是5000/2500 = 2s
    IWDG_SetReload(5000);

    IWDG_Enable();

    FEED_DOG();
}
