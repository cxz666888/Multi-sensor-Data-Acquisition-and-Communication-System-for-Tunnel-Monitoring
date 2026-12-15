// geo_transform.h
#ifndef __GEO_TRANSFORM_H   // 防止头文件被重复包含的预处理指令
#define __GEO_TRANSFORM_H   // 定义宏，标识头文件已包含

#ifdef __cplusplus          // 如果是 C++ 编译器
extern "C" {                // 使用 C 链接方式，避免名称修饰
#endif

// --- 包含需要的标准库 ---
#include <stdint.h>         // 包含标准整数类型定义（虽然本示例未使用，但为扩展保留）

// --- 数据结构定义 ---
/**
 * @brief 地质产状结构体
 */
typedef struct {            // 定义结构体类型 GeologicalAttitude
    double strike;          // 走向 (0~360°)，地层层面与水平面交线的方向
    double dipDirection;    // 倾向 (0~360°)，层面下坡方向在水平面上的投影方向
    double dipAngle;        // 倾角 (0~90°)，层面与水平面的最大夹角
} GeologicalAttitude;       // 类型名

// --- 核心算法接口声明 ---
/**
 * @brief  将全范围欧拉角转换为地质产状 (ENU导航坐标系, ZYX旋转顺序)
 * @param  sensor_yaw    传感器偏航角 (-180~180°) 0°=北, 顺时针为正
 * @param  sensor_pitch  传感器俯仰角 (-180~180°)
 * @param  sensor_roll   传感器横滚角 (-90~90°)
 * @return GeologicalAttitude 包含走向、倾向、倾角的结构体
 */
GeologicalAttitude convertFullRangeEulerToGeological(double sensor_yaw, double sensor_pitch, double sensor_roll);
// 函数声明，参数和返回值如上所述

#ifdef __cplusplus          // 如果是 C++ 环境
}                           // 结束 extern "C" 块
#endif

#endif /* __GEO_TRANSFORM_H */  // 结束头文件包含保护
