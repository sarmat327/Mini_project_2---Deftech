#pragma once

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>
#include "queue.h"
#include "drivers/d_timer.h"

typedef enum
{
    BUTTON_IDLE,
    BUTTON_DEBOUNCE_PRESS,
    BUTTON_PRESSED,
    BUTTON_LONG_PRESSED,
    BUTTON_DEBOUNCE_RELEASE
} C_Button_State_t;

typedef struct
{
    GPIO_TypeDef    *port;
    uint16_t         pin;
    event_source_t   id;            /* SRC_BUTTON_* */

    C_Button_State_t state;
    D_Timer_Handle_t timer;         /* поточний таймер (дебаунс або довгий), -1 = немає */
    bool             long_reported; /* чи вже видали LONG за це натискання */
} C_Button_t;

void C_Button_Init(C_Button_t *button, event_source_t id,
                   GPIO_TypeDef *port, uint16_t pin);

/* Викликається з App_OnEvent для кожної події */
void C_Button_OnEvent(C_Button_t *button, const event_t *e);