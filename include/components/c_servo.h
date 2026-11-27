#pragma once
#include <stdint.h>

typedef struct
{
    int32_t pos;      /* відліки енкодера, 0..ENC_MAX_COUNTS */
    int32_t angle;    /* градуси, 0..SERVO_MAX_ANGLE */
} C_Servo_t;

void    C_Servo_Init(C_Servo_t *servo);
void    C_Servo_Move(C_Servo_t *servo, int32_t delta_counts);
int32_t C_Servo_GetAngle(const C_Servo_t *servo);