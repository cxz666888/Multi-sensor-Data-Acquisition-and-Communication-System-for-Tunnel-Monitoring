

#include "global.h"

// 软件版本号
u32 gSoftMajorVersion = 0x02;
u32 gSoftMinorVersion = 0x00;
u32 gSoftRevisionVersion = 0x00;
u32 gSoftBuildVersion = 0x01;

// 硬件版本号
u32 gHardMajorVersion = 0x01;
u32 gHardMinorVersion = 0x00;
u32 gHardRevisionVersion = 0x00;
u32 gHardBuildVersion = 0x00;

///
/// \brief debugPrintEnable
/// 开启打印
///
BOOL debugPrintEnable = TRUE;

///
/// \brief gSysMsTick
/// 系统滴答时钟
///
u32 gSysMsTick = 0;

///
/// \brief gSystemCfg
/// 系统配置
///
systemCfgDs gSystemCfg;

///
/// \brief gPSensorCmdListItem
/// 命令节点
///
cmdListItemDs *gPSensorCmdListItem;

///
/// \brief Delay_US
/// 延时若干us
///
/// \param nCount
/// 延时时间 单位us
///
void Delay_US(u16 nCount)
{
    nCount = 72 * nCount;
    while (nCount != 0)
    {
        nCount--;
    }
}

///
/// \brief Delay_MS
/// 延时若干ms
///
/// \param nCount
/// 延时时间 单位ms
///
void Delay_MS(u16 nCount)
{
    while (nCount > 0)
    {
        Delay_US(1000);
        nCount --;
    }
}

///
/// \brief myDelay_MS
/// 毫秒的延时
/// 不可在中断中使用
///
/// \param time
/// 延时时间 单位ms
///
void myDelay_MS(int time)
{
    int timeOut = gSysMsTick + time;
    while(timeOut > gSysMsTick)
    {
        FEED_DOG();
        continue;
    }
}

///
/// \brief debugMsgAct
/// 用进制的数 打印一段空间内的数据
///
/// \param msgBuf
/// 待输出的内容
///
/// \param msgLen
///  待输出内容的长度
///
void inline debugMsgAct(void* msgBuf, int msgLen)
{
    u8* pSourBuf = msgBuf;
    int i = 0;
    for (i = 0; i < msgLen; i++)
    {
        if (i % 16 == 0)
        {
            printf("\r\n");
        }
        printf("0x%02x ", pSourBuf[i]);
    }
    printf("\r\n");
}

///
/// \brief debugPrintAct
/// 打印函数 用法通printf 只是替换函数名
///
/// \param format
/// 待输出的格式化字符串
///
/// \return
/// 输出的长度
///
int inline debugPrintAct(const char * format, ...)
{
    va_list arg_ptr;
    va_start(arg_ptr, format);
    int nBytes = vprintf(format, arg_ptr);
    va_end(arg_ptr);
    return nBytes;
}

