// geo_transform.c
#include "geo_transform.h"   // 包含本模块对应的头文件，声明了结构体和函数
#include <math.h>            // 包含数学库，用于 sin、cos、acos、atan2、fmod 等函数

#ifndef PI                  // 如果没有定义 PI 宏
#define PI 3.14159265358979323846  // 定义圆周率常量，用于角度弧度转换
#endif

/**
 * @brief 内部私有函数：将角度规范到 0 ~ 360 度范围内
 */
static double normalizeAngle360(double angle) {   // 定义静态函数，仅本文件可见
    double result = fmod(angle, 360.0);          // 用 fmod 取余数，得到 [0,360) 或 (-360,0] 之间的值
    if (result < 0.0) {                          // 如果余数为负数
        result += 360.0;                         // 加上 360 度，变为正数
    }
    return result;                               // 返回规范后的角度 (0~360)
}

GeologicalAttitude convertFullRangeEulerToGeological(double sensor_yaw, double sensor_pitch, double sensor_roll) {
    // 函数功能：将传感器输出的全范围欧拉角（ZYX 顺序，ENU 导航坐标系）转换为地质产状（走向、倾向、倾角）
    GeologicalAttitude result;   // 定义结果结构体变量，用于存储转换后的走向、倾向、倾角

    // 1. 坐标系转换：将传感器偏航角（北偏东为正，顺时针）转换为数学坐标系中的方位角（东偏北为正，逆时针）
    double math_yaw_deg = normalizeAngle360(90.0 - sensor_yaw);   // 公式：数学方位角 = 90° - 传感器偏航角，并规范到 0~360°

    // 2. 将角度转换为弧度，以便调用三角函数
    double yaw   = math_yaw_deg * PI / 180.0;   // 偏航角弧度值
    double pitch = sensor_pitch * PI / 180.0;   // 俯仰角弧度值
    double roll  = sensor_roll * PI / 180.0;    // 横滚角弧度值

    // 3. 计算 ENU 坐标系下的法向量分量（指向地层上盘方向的单位向量）
    double n_E = cos(yaw) * sin(pitch) * cos(roll) + sin(yaw) * sin(roll);   // 东向分量
    double n_N = sin(yaw) * sin(pitch) * cos(roll) - cos(yaw) * sin(roll);   // 北向分量
    double n_U = cos(pitch) * cos(roll);                                     // 天向分量

    // 4. 如果需要，将法向量翻转至向上方向（约定倾角 ≤ 90°，即法向量天向分量为正）
    if (n_U < 0.0) {            // 如果天向分量为负，表示法向量指向下方
        n_E = -n_E;             // 翻转东向分量
        n_N = -n_N;             // 翻转北向分量
        n_U = -n_U;             // 翻转天向分量，使其为正
    }

    // 边界安全处理：防止因浮点误差导致 acos 的参数超出 [-1, 1] 范围而产生 NaN
    if (n_U > 1.0)  n_U = 1.0;  // 上限截断
    if (n_U < -1.0) n_U = -1.0; // 下限截断

    // 5. 计算倾角：法向量与垂直向上方向的夹角（0~90°）
    result.dipAngle = acos(n_U) * 180.0 / PI;   // 反余弦得到弧度，再转为度数

    // 6. 计算倾向：法向量在水平面上的投影指向（0~360°）
    double dip_dir_rad = atan2(-n_E, -n_N);     // 使用 atan2(-E, -N) 得到从北顺时针的倾向角（弧度）
    result.dipDirection = normalizeAngle360(dip_dir_rad * 180.0 / PI);   // 弧度转度并规范到 0~360°

    // 7. 计算走向：倾向减去 90°（逆时针旋转90°得到走向线方向），并规范到 0~360°
    result.strike = normalizeAngle360(result.dipDirection - 90.0);   // 走向与倾向垂直

    return result;   // 返回填充好的地质产状结构体
}
