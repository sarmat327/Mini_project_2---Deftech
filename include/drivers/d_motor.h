#pragma once
#include <stdint.h>

void C_Motor_Init(void);
void C_Motor_SetSpeed(uint8_t percent);   /* 0..100 */