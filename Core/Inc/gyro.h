/**
  ******************************************************************************
  * @file    gyro.h
  * @brief   JY61P 六轴姿态传感器驱动（USART6 @ 115200，DMA + IDLE 接收）
  *
  *  接线：JY61P TX  -> PC7 (USART6_RX)
  *        JY61P RX  -> PC6 (USART6_TX)   只收不发，可以不接
  *        JY61P VCC -> 3.3~5V（工作电流仅 8mA）
  *        JY61P GND -> GND
  *
  *  协议：帧头 0x55 + 类型(0x51/0x52/0x53) + 4x int16(小端) + 校验和，共 11 字节
  *        校验和 = 前 10 字节累加的低 8 位
  ******************************************************************************
  */
#ifndef __GYRO_H
#define __GYRO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

typedef struct
{
    float    roll;      /* 横滚角，度，-180 ~ +180 */
    float    pitch;     /* 俯仰角，度，-180 ~ +180 */
    float    yaw;       /* 航向角，度，-180 ~ +180（已扣除 ZeroYaw 偏移）*/
    float    wx;        /* 角速度 X，度/秒 */
    float    wy;        /* 角速度 Y，度/秒 */
    float    wz;        /* 角速度 Z，度/秒 */
    float    ax;        /* 加速度 X，g */
    float    ay;        /* 加速度 Y，g */
    float    az;        /* 加速度 Z，g */
    float    temp;      /* 芯片温度，摄氏度 */
    uint32_t last_ms;   /* 最近一帧角度的时间戳 */
    uint32_t frames;    /* 累计收到的有效角度帧数 */
} GYRO_Data;

/* 启动 USART6 的 DMA + IDLE 接收。必须在 MX_DMA_Init() 和 MX_USART6_UART_Init() 之后调用 */
void GYRO_Init(void);

/* 由 main.c 的 HAL_UARTEx_RxEventCallback 调用（Size = 本次收到的字节数）*/
void GYRO_RxCallback(uint16_t Size);

/* 接收看门狗：串口出错后重新挂上 DMA 接收 */
void GYRO_RxWatchdog(void);

/* 取一份完整数据快照 */
void GYRO_Get(GYRO_Data *out);

/* 当前航向角（度，已扣除 ZeroYaw 偏移）*/ 
float GYRO_GetYaw(void);

/* 当前 Z 轴角速度（度/秒），用于转向阻尼 */
float GYRO_GetWz(void);

/* 把当前航向记为 0 度，之后 GYRO_GetYaw() 返回相对角度 */
void GYRO_ZeroYaw(void);

/* 累计收到的有效角度帧数，用来判断串口是否真的在收数据 */
uint32_t GYRO_GetFrames(void);

/* 最近 200 ms 内有没有收到过角度帧 */
bool GYRO_IsOnline(void);

#ifdef __cplusplus
}
#endif

#endif /* __GYRO_H */