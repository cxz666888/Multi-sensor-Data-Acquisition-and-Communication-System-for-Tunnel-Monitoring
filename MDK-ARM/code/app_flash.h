/**
  ******************************************************************************
  * @file    app_flash.h
  * @brief   出厂参数 Flash 存储接口
  ******************************************************************************
  */

#ifndef __APP_FLASH_H
#define __APP_FLASH_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* 使用芯片最后两个 1KB 页, 每页只使用前 16 字节 */
#define APP_FLASH_CFG1_ADDR     0x0800F800U     /* 参数组 1 (倒数第二页) */
#define APP_FLASH_CFG2_ADDR     0x0800FC00U     /* 参数组 2 (最后一页)   */
#define APP_FLASH_CFG_SIZE      16U             /* 每组参数长度, 大端存储 */

uint8_t AppFlash_Write(uint32_t address, const uint8_t *data);  /* 0=成功 1=擦除失败 2=编程失败 */
void   AppFlash_Read(uint32_t address, uint8_t *data);

#ifdef __cplusplus
}
#endif

#endif /* __APP_FLASH_H */
