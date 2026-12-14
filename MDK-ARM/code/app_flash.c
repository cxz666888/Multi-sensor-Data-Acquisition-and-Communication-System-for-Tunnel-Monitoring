/**
  ******************************************************************************
  * @file    app_flash.c
  * @brief   出厂参数 Flash 存储: 整页擦除 + 半字编程, 16 字节大端存取
  * @note    写入期间关闭总中断, 避免 Flash 操作被打断导致总线阻塞
  ******************************************************************************
  */
#include "app_flash.h"
#include "stm32f1xx_hal_flash_ex.h"

/**
  * @brief  将 16 字节数据写入 Flash 指定页 (大端模式)
  * @param  address 页起始地址 (APP_FLASH_CFGx_ADDR)
  * @param  data    16 字节数据指针
  * @retval 0=成功 1=擦除失败 2=编程失败
  */
uint8_t AppFlash_Write(uint32_t address, const uint8_t *data)
{
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t PageError = 0;
    HAL_StatusTypeDef status;

    EraseInitStruct.TypeErase  = FLASH_TYPEERASE_PAGES;
    EraseInitStruct.PageAddress = address;
    EraseInitStruct.NbPages    = 1;

    __disable_irq();
    HAL_FLASH_Unlock();

    /* 擦除目标页 */
    status = HAL_FLASHEx_Erase(&EraseInitStruct, &PageError);
    if (status != HAL_OK) {
        HAL_FLASH_Lock();
        __enable_irq();
        return 1;
    }

    /* 大端模式按半字编程 16 字节: data[i] 为高 8 位, data[i+1] 为低 8 位 */
    for (uint8_t i = 0; i < APP_FLASH_CFG_SIZE; i += 2) {
        uint16_t halfword = (uint16_t)((data[i] << 8) | data[i + 1]);

        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, address + i, halfword) != HAL_OK) {
            HAL_FLASH_Lock();
            __enable_irq();
            return 2;
        }
    }

    HAL_FLASH_Lock();
    __enable_irq();
    return 0;
}

/**
  * @brief  从 Flash 读取 16 字节数据 (大端模式)
  */
void AppFlash_Read(uint32_t address, uint8_t *data)
{
    for (uint8_t i = 0; i < APP_FLASH_CFG_SIZE; i += 2) {
        uint16_t halfword = *(__IO uint16_t *)(address + i);

        data[i]     = (uint8_t)((halfword >> 8) & 0xFF);
        data[i + 1] = (uint8_t)(halfword & 0xFF);
    }
}
