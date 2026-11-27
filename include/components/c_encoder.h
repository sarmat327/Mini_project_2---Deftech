#pragma once
#include <stdint.h>
#include "queue.h"
#include "drivers/d_timer.h"

typedef struct
{
    event_source_t   id;
    uint16_t         last_cnt;
    D_Timer_Handle_t timer;
} C_Encoder_t;

void C_Encoder_Init(C_Encoder_t *enc, event_source_t id);
void C_Encoder_OnEvent(C_Encoder_t *enc, const event_t *e);