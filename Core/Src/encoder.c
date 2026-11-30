/**
  ******************************************************************************
  * @file    encoder.c
  * @brief   MG513 霍尔编码器驱动（TIM3 = 左轮，TIM4 = 右轮）
  ******************************************************************************
  */
#include "encoder.h"
#include "tim.h"

/* 实测：TIM4 接左轮，TIM3 接右轮（左 = 从车尾看车头的左边） */
#define ENC_LEFT_TIM      (&htim4)
#define ENC_RIGHT_TIM     (&htim3)

#define ENCODER_PERIOD_S     0.020f    /* 采样周期 20ms */
#define ENCODER_HZ           (1.0f / ENCODER_PERIOD_S)   /* 50Hz */

static int16_t s_last_l;                /* 上次读到的 CNT */
static int16_t s_last_r;

static volatile int16_t s_delta_l;      /* 本周期增量 */
static volatile int16_t s_delta_r;
static volatile int32_t s_total_l;      /* 累计 */
static volatile int32_t s_total_r;
static volatile float   s_speed_l;      /* mm/s */
static volatile float   s_speed_r;

/* 读一个定时器当前的计数值，转成 int16（自动处理 65535 环绕） */
static int16_t read_cnt(TIM_HandleTypeDef *htim)
{
    return (int16_t)(uint16_t)__HAL_TIM_GET_COUNTER(htim);
}

void Encoder_Init(void)
{
    HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);

    /* 记录初值，避免第一次 Update 算出巨大的假增量 */
    s_last_l = read_cnt(ENC_LEFT_TIM);
    s_last_r = read_cnt(ENC_RIGHT_TIM);

    s_delta_l = 0;
    s_delta_r = 0;
    s_total_l = 0;
    s_total_r = 0;
    s_speed_l = 0.0f;
    s_speed_r = 0.0f;
}

/* 每 20ms 调用一次 */
void Encoder_Update(void)
{
    int16_t now_l = read_cnt(ENC_LEFT_TIM);
    int16_t now_r = read_cnt(ENC_RIGHT_TIM);

    /* int16 相减：计数溢出（65535 -> 0）在这里被自动抹平 */
    s_delta_l = (int16_t)((now_l - s_last_l) * ENCODER_LEFT_SIGN);
    s_delta_r = (int16_t)((now_r - s_last_r) * ENCODER_RIGHT_SIGN);

    s_last_l = now_l;
    s_last_r = now_r;

    s_total_l += s_delta_l;
    s_total_r += s_delta_r;

    s_speed_l = (float)s_delta_l * ENCODER_MM_PER_COUNT * ENCODER_HZ;
    s_speed_r = (float)s_delta_r * ENCODER_MM_PER_COUNT * ENCODER_HZ;
}

int16_t Encoder_GetDeltaL(void) { return s_delta_l; }
int16_t Encoder_GetDeltaR(void) { return s_delta_r; }

float Encoder_GetSpeedL(void) { return s_speed_l; }
float Encoder_GetSpeedR(void) { return s_speed_r; }

int32_t Encoder_GetTotalL(void) { return s_total_l; }
int32_t Encoder_GetTotalR(void) { return s_total_r; }

void Encoder_Reset(void)
{
    s_total_l = 0;
    s_total_r = 0;
}