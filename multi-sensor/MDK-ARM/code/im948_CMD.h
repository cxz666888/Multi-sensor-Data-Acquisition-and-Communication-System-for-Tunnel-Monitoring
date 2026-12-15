
/******************************************************************************
                        设备与IM948模块之间的串口通信库
版本: V1.05
记录: 1、增加 加速计和陀螺仪量程可设置
      2、增加 磁场校准开始命令
      3、增加 设置陀螺仪自动校正标识命令
      4、增加 设置静止节能模式的触发时长
      5、增加 设置上传圈数和支持数据透传
      6、增加 设置z角度为指定值
*******************************************************************************/
// 头文件保护宏：防止头文件被重复包含，编译报错
#ifndef _im948_CMD_h
#define _im948_CMD_h

// 标准输入输出头：用于printf调试打印
#include <stdio.h>
// 数学库头：用于开方、平方计算（解析传感器数据用）
#include <math.h>

// *************************** 1. 自定义数据类型（嵌入式通用简化写法） ***************************
// 重定义有/无符号字符型，占用1字节
typedef signed char            S8;
typedef unsigned char          U8;
// 重定义有/无符号短整型，占用2字节
typedef signed short           S16;
typedef unsigned short         U16;
// 重定义有/无符号长整型，占用4字节
typedef signed long            S32;
typedef unsigned long          U32;
// 重定义单精度浮点型
typedef float                  F32;

// 平方计算宏：快速计算变量的平方，替代pow函数，效率更高
#define pow2(x) ((x)*(x))

// *************************** 2. 传感器数据换算系数（核心！原始值→实际物理量） ***************************
// 传感器输出的是整型原始数据，通过以下系数转换为真实物理值（加速度/角度/磁场等）
#define scaleAccel       0.00478515625f    // 加速度换算系数 [-16g~+16g]
#define scaleQuat        0.000030517578125f// 四元数换算系数 [-1~+1]
#define scaleAngle       0.0054931640625f  // 欧拉角换算系数 [-180°~+180°]
#define scaleAngleSpeed  0.06103515625f   // 角速度换算系数 [-2000°/s~+2000°/s]
#define scaleMag         0.15106201171875f // 磁场强度换算系数 [-4950~+4950]
#define scaleTemperature 0.01f             // 温度换算系数 (℃)
#define scaleAirPressure 0.0002384185791f  // 气压换算系数
#define scaleHeight      0.0010728836f     // 高度换算系数 (mm)

// *************************** 3. 串口通信帧协议定义 ***************************
#define CmdPacket_Begin  0x49   // 帧起始码（固定值：I），标记一帧数据开始
#define CmdPacket_End    0x4D   // 帧结束码（固定值：M），标记一帧数据结束
#define CmdPacketMaxDatSizeRx 73  // 模块→主机：接收数据包的最大数据长度
#define CmdPacketMaxDatSizeTx 31  // 主机→模块：发送数据包的最大数据长度

// *************************** 4. 串口FIFO环形缓冲区定义 ***************************
#define FifoSize 200   // FIFO缓冲区大小：200字节（缓存串口中断接收的数据）

// 环形FIFO结构体：解决串口高速数据接收丢失问题（中断缓存+主循环读取）
typedef struct
{
    U8 RxBuf[FifoSize];     // 数据存储数组
    volatile U8 In;         // 数据入队索引（写指针）
    volatile U8 Out;        // 数据出队索引（读指针）
    volatile U8 Cnt;        // 缓冲区当前数据个数
}struct_UartFifo;

// 声明全局FIFO变量：在.c文件中定义，头文件外部调用
extern struct_UartFifo UartFifo;

// FIFO入队宏：串口中断中调用，将收到的1字节数据存入缓冲区
// 功能：判断缓冲区未满 → 存数据 → 索引自增（循环）→ 计数+1
#define Fifo_in(RxByte) if (FifoSize > UartFifo.Cnt)\
                        {\
                            UartFifo.RxBuf[UartFifo.In] = (RxByte);\
                            if(++UartFifo.In >= FifoSize)\
                            {\
                                UartFifo.In = 0;\
                            }\
                            ++UartFifo.Cnt;\
                        }

// *************************** 5. 调试信息开关 ***************************
//#define __Debug  // 调试开关：开启则打印日志，屏蔽则关闭所有打印（节省资源）

#ifdef __Debug
    // 调试打印宏：重定向printf，方便后续修改打印端口
    #define Dbp(fmt, args...)  printf(fmt, ##args)
    // 声明：十六进制缓冲区打印函数（调试用）
    extern void Dbp_U8_buf(char *sBeginInfo, char *sEndInfo, char *sFormat, const U8 *Buf, U32 Len);
#else
    // 关闭调试：所有打印宏为空，不占用程序空间
    #define Dbp(fmt, args...)
    #define Dbp_U8_buf(sBeginInfo, sEndInfo, sFormat, Buf, Len)
#endif

// *************************** 6. 驱动移植接口（用户必须对接） ***************************
/**
 * @brief  数据解析入口：用户将串口收到的每1字节数据传入此函数
 * @param  byte: 串口接收到的单字节数据
 * @return 1=接收到完整有效帧  0=未接收完/无效帧
 */
extern U8 Cmd_GetPkt(U8 byte);

// 全局变量：存储解析后的欧拉角（X/Y/Z轴角度），用户业务逻辑直接读取
extern F32 AngleX,AngleY,AngleZ;
extern F32 offsetX_m, offsetY_m, offsetZ_m;

// 新数据标志：1=传感器发送了新数据 0=无新数据
extern U8 isNewData;

// 测试函数：循环调用，可通过调试指令控制传感器（示例用）
extern void im948_test(void);

// *************************** 7. 传感器控制命令函数声明 ***************************
// 设备通信地址：0-254=指定设备  255=广播地址（串口一对一默认用255）
extern U8 targetDeviceAddress;

// 基础控制指令
extern void Cmd_02(void);// 睡眠传感器
extern void Cmd_03(void);// 唤醒传感器
extern void Cmd_18(void);// 关闭数据主动上报
extern void Cmd_19(void);// 开启数据主动上报
extern void Cmd_11(void);// 获取1次订阅的功能数据
extern void Cmd_10(void);// 获取设备属性和状态（版本/电量/地址等）

/**
 * @brief  核心配置命令：设置传感器所有工作参数
 * @param  accStill: 静止状态加速度阈值
 * @param  stillToZero: 静止归零速度 0=不归零 255=立即归零
 * @param  moveToZero: 动态归零速度 0=不归零
 * @param  isCompassOn: 磁力计开关 1=开启 0=关闭
 * @param  barometerFilter: 气压计滤波等级[0-3]，越大越平稳
 * @param  reportHz: 数据上报帧率[0-250HZ]
 * @param  gyroFilter: 陀螺仪滤波系数[0-2]
 * @param  accFilter: 加速度计滤波系数[0-4]
 * @param  compassFilter: 磁力计滤波系数[0-9]
 * @param  Cmd_ReportTag: 数据订阅标识（选择上报哪些数据）
 */
extern void Cmd_12(U8 accStill, U8 stillToZero, U8 moveToZero,  U8 isCompassOn, U8 barometerFilter, U8 reportHz, U8 gyroFilter, U8 accFilter, U8 compassFilter, U16 Cmd_ReportTag);

// 清零/校准指令
extern void Cmd_13(void);// 惯导三维空间位置清零
extern void Cmd_16(void);// 计步数清零
extern void Cmd_14(void);// 恢复出厂校准参数
extern void Cmd_15(void);// 保存当前校准参数为出厂参数
extern void Cmd_07(void);// 加速度计简易校准
/**
 * @brief  加速度计高精度校准
 * @param  flag: 0=开始校准 1=采集下一个点 255=结束校准/查询状态
 */
extern void Cmd_17(U8 flag);

// 磁力计校准指令
extern void Cmd_32(void);// 开始磁力计校准
extern void Cmd_04(void);// 结束磁力计校准

// 角度/坐标系指令
extern void Cmd_05(void);// Z轴角度归零
/**
 * @brief  设置Z轴角度为指定值
 * @param  val: 角度值(单位0.001°)，32位有符号数
 */
extern void Cmd_28(S32 val);
extern void Cmd_06(void);// XYZ世界坐标系清零
extern void Cmd_08(void);// 恢复默认坐标系

// 安装方向指令
extern void Cmd_20(S8 *accMatrix, S8 *comMatrix);// 设置PCB安装方向矩阵
extern void Cmd_21(void);// 读取PCB安装方向矩阵

// 蓝牙指令
extern void Cmd_22(U8 *bleName);// 设置蓝牙广播名称
extern void Cmd_23(void);// 读取蓝牙广播名称
extern void Cmd_26(void);// 断开蓝牙连接

// 电源/充电指令
/**
 * @brief  设置关机电压+充电参数
 */
extern void Cmd_24(U8 PowerDownVoltageFlag, U8 charge_full_mV, U8 charge_full_mA, U8 charge_mA);
extern void Cmd_25(void);// 读取充电/关机参数

// GPIO/系统指令
extern void Cmd_27(U8 M);// 设置GPIO模式
extern void Cmd_2A(void);// 设备重启
extern void Cmd_2B(void);// 设备关机
extern void Cmd_2C(U8 idleToPowerOffTime);// 设置空闲自动关机时长
extern void Cmd_2D(void);// 读取空闲关机时长
extern void Cmd_2E(U8 DisableBleSetNameAndCahrge);// 设置蓝牙修改权限
extern void Cmd_2F(void);// 读取蓝牙修改权限

// 设备地址指令
extern void Cmd_30(U8 address);// 设置串口通信地址
extern void Cmd_31(void);// 读取串口通信地址

// 传感器量程指令
/**
 * @brief  设置加速度+陀螺仪量程
 */
extern void Cmd_33(U8 AccRange, U8 GyroRange);
extern void Cmd_34(void);// 读取传感器量程

// 陀螺仪校正指令
extern void Cmd_35(U8 GyroAutoFlag);// 设置陀螺仪自动校正开关
extern void Cmd_36(void);// 读取陀螺仪校正开关

// 节能模式指令
extern void Cmd_37(U8 EcoTime_10s);// 设置静止节能触发时长
extern void Cmd_38(void);// 读取节能模式参数

// 工作模式/高度指令
extern void Cmd_40(U8 Flag);// 设置开机工作模式
extern void Cmd_41(void);// 读取开机模式
extern void Cmd_42(S32 val);// 设置当前高度
extern void Cmd_43(U8 OnOff);// 设置高度自动补偿
extern void Cmd_44(void);// 读取高度补偿开关

// 串口波特率指令
extern void Cmd_47(U8 BaudRate);// 设置串口波特率
extern void Cmd_48(void);// 读取波特率

// 其他功能指令
extern void Cmd_49(void);// LED指示灯闪烁
extern void Cmd_50(U8 *TxBuf, U8 TxLen);// 数据透传
extern void Cmd_51(U8 isReportCycle);// 设置圈数/欧拉角上报切换

extern F32 temperature;      // 温度 (℃)
extern F32 airPressure;      // 气压 (hPa)
extern F32 height_mm;        // 高度 (mm)
extern F32 offsetX_m;        // 空间位移 X (m)
extern F32 offsetY_m;        // 空间位移 Y (m)
extern F32 offsetZ_m;        // 空间位移 Z (m)

#endif
