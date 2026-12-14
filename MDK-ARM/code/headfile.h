#ifndef HEADFILE_H
#define HEADFILE_H

#include "stm32f1xx.h"
#include "stdint.h"
#include <stdio.h>
#include <string.h>
#include "math.h"
#include "main.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"
/* 驱动层 */
#include "max31865.h"
#include "im948_CMD.h"
#include "bsp_usart.h"
#include "geo_transform.h"
#include "gamma.h"
/* 应用层模块 */
#include "app_protocol.h"
#include "app_flash.h"
#include "app_motor.h"
#include "app_temp.h"
#include "app_gamma.h"
#endif
