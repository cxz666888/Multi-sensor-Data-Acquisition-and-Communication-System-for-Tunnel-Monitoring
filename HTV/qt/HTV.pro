#-------------------------------------------------
#
# Project created by QtCreator 2016-08-03T11:09:41
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = HTV-wireless
TEMPLATE = app
INCLUDEPATH += ../Libraries/STM32F10x_StdPeriph_Driver/inc
INCLUDEPATH += ../LIBRARIES/CMSIS/CM3/DeviceSupport/ST/STM32F10x/
INCLUDEPATH += ../LIBRARIES/CMSIS/CM3/CoreSupport/
INCLUDEPATH += ../USER/inc/

SOURCES += \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/misc.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_adc.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_bkp.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_can.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_cec.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_crc.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_dac.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_dbgmcu.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_dma.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_exti.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_flash.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_fsmc.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_gpio.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_i2c.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_iwdg.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_pwr.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_rcc.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_rtc.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_sdio.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_spi.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_tim.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_usart.c \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/src/stm32f10x_wwdg.c \
    ../USER/src/bspinit.c \
    ../USER/src/global.c \
    ../USER/src/main.c \
    ../USER/src/stm32f10x_it.c \
    ../USER/src/ledctrl.c \
    ../USER/src/encoderctrl.c \
    ../USER/src/memerymanage.c \
    ../USER/src/packoperate.c \
    ../USER/src/uartctrl.c \
    ../USER/src/cmdctrl.c

HEADERS  += \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/misc.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_adc.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_bkp.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_can.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_cec.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_crc.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_dac.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_dbgmcu.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_dma.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_exti.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_flash.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_fsmc.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_gpio.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_i2c.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_iwdg.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_pwr.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_rcc.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_rtc.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_sdio.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_spi.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_tim.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_usart.h \
    ../LIBRARIES/STM32F10x_StdPeriph_Driver/inc/stm32f10x_wwdg.h \
    ../USER/inc/bspinit.h \
    ../USER/inc/cmddatastruct.h \
    ../USER/inc/datastruct.h \
    ../USER/inc/global.h \
    ../USER/inc/includes.h \
    ../USER/inc/macro.h \
    ../USER/inc/main.h \
    ../USER/inc/stm32f10x_conf.h \
    ../USER/inc/stm32f10x_it.h \
    ../USER/inc/ledctrl.h \
    ../USER/inc/encoderctrl.h \
    ../USER/inc/memerymanage.h \
    ../USER/inc/packoperate.h \
    ../USER/inc/uartctrl.h \
    ../USER/inc/cmdctrl.h
