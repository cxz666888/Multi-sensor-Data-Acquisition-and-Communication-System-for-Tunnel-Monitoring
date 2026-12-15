/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  */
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
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ATTITUDE_REPORT_PERIOD_MS   100     /* 姿态帧上报周期 */
#define ENV_REPORT_PERIOD_MS        1000    /* 环境帧上报周期 */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* 串口中断接收单字节缓存 */
uint8_t rx_byte_im948;                  /* USART1: IM948 惯导模块 */
uint8_t rx_byte;                        /* USART2: 上位机协议     */
uint8_t rx3_byte;                       /* USART3: 伽马探测器     */

/* 周期上报计时基准 */
static uint32_t last_attitude_tick = 0; /* 上次发送姿态帧的时刻 */
static uint32_t last_env_tick = 0;      /* 上次发送环境帧的时刻 */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  /* USART1: 启动 IM948 数据接收 */
  HAL_UART_Receive_IT(&huart1, &rx_byte_im948, 1);
  Dbp("--- IM948 HAL test start FirmwareVer:%s ---\r\n", "V1.05");

  /* IM948 初始化: 上电延时 -> 唤醒 -> 参数配置 -> 开启主动上报 */
  HAL_Delay(1500);                                  /* 传感器上电延时 */
  Cmd_03();                                         /* 唤醒传感器 */
  HAL_Delay(50);
  Cmd_12(8, 0, 0, 1, 2, 10, 1, 2, 5, 0x00D0);       /* 设置设备参数 */
  Cmd_19();                                         /* 开启数据主动上报 */
  HAL_Delay(50);

  /* MAX31865 高精度温度传感器初始化 */
  TempSensor_Init();

  /* 定时器: TIM1 脉冲计数, TIM2 LED 调光 PWM, TIM3 电机 PWM */
  HAL_TIM_Base_Start(&htim1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
  Led_SetBrightness(1);                             /* LED 初始几乎熄灭 */
  Motor_SetSpeed(0);                                /* 电机初始停止 */

  /* USART2: 清除可能的溢出错误后启动上位机协议接收 */
  __HAL_UART_CLEAR_OREFLAG(&huart2);
  HAL_UART_Receive_IT(&huart2, &rx_byte, 1);

  /* USART3: 初始化伽马探测器并启动接收 */
  GammaSensor_Init();
  HAL_UART_Receive_IT(&huart3, &rx3_byte, 1);

  last_env_tick = HAL_GetTick();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    uint32_t now = HAL_GetTick();

    /* IM948 调试指令处理 */
    im948_test();

    /* 将 IM948 FIFO 中的数据送入协议解析器(持续处理, 不丢数据) */
    while (UartFifo.Cnt > 0)
    {
        U8 rxByte = UartFifo.RxBuf[UartFifo.Out];
        if (++UartFifo.Out >= FifoSize) UartFifo.Out = 0;
        __disable_irq();
        UartFifo.Cnt--;
        __enable_irq();
        Cmd_GetPkt(rxByte);
    }

    /* 姿态帧: 收到新数据后按周期上报 */
    if ((now - last_attitude_tick >= ATTITUDE_REPORT_PERIOD_MS) && isNewData)
    {
        last_attitude_tick = now;
        Send_Attitude_Frame(AngleX, AngleY, AngleZ, offsetX_m, offsetY_m, offsetZ_m);

        /* 地质产状解算(结果暂不上报, 供后续扩展) */
        GeologicalAttitude geo = convertFullRangeEulerToGeological(AngleZ, AngleY, AngleX);
        (void)geo;

        isNewData = 0;
    }

    /* 环境帧(温度/气压/高度): 周期上报 */
    if (now - last_env_tick >= ENV_REPORT_PERIOD_MS)
    {
        last_env_tick = now;
        Send_Environment_Frame(temperature, airPressure, height_mm);
    }

    /* 伽马探测器: 超时守护 + 周期请求 + 数据转发 */
    GammaSensor_Task(now);

    /* 温度采集状态机: 启动转换 -> 等待 -> 读取上报 */
    TempSensor_Task();

    /* 电机定时停机检查 */
    Motor_TimedStopTask();

    /* 处理缓存的协议命令帧(非中断上下文, 可安全执行耗时操作) */
    Protocol_ProcessCmd();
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
/**
  * @brief  UART 接收完成回调: 按串口实例分发到各模块
  */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {            /* IM948 -> FIFO 缓存 */
        Fifo_in(rx_byte_im948);
        HAL_UART_Receive_IT(huart, &rx_byte_im948, 1);
    }
    else if (huart->Instance == USART2) {       /* 上位机协议 */
        Protocol_RxByte(rx_byte);
        HAL_UART_Receive_IT(huart, &rx_byte, 1);
    }
    else if (huart->Instance == USART3) {       /* 伽马探测器 */
        GammaSensor_RxByte(rx3_byte);
        HAL_UART_Receive_IT(huart, &rx3_byte, 1);
    }
}

/**
  * @brief  UART 错误回调: 清除溢出错误并重启 USART2 接收
  */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        /* 清除 ORE 的标准方法: 先读 SR, 再读 DR */
        volatile uint32_t tmp = huart2.Instance->SR;
        tmp = huart2.Instance->DR;
        (void)tmp;

        huart->ErrorCode = HAL_UART_ERROR_NONE;
        HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
    }
}

/**
  * @brief  UART 发送完成回调: 释放协议层 DMA 忙标志
  */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        Protocol_TxCpltISR();
    }
}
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
