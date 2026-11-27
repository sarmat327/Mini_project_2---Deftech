#pragma once
#include "components/c_led.h"
#include "queue.h"

typedef enum
{
    STATE_NONE = 0,
    TARGET_FIX,
    TARGET_DESTROY
} App_State_t;

void App_Init(void);
void App_OnEvent(const event_t *e);