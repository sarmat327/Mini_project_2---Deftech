#pragma once
#include <stdint.h>
#include "queue.h" 

typedef struct 
{
    /* data */
}C_Motor_t;

void    C_Motor_Init(void);
void    C_Motor_Move(uint8_t percent);
void    C_Motor_OnEvent(C_Motor_t *motor, const event_t *e);
