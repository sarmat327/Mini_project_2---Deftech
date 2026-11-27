#pragma once

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>
#include "queue.h"              /* event_t, event_source_t */
#include "drivers/d_timer.h"    /* D_Timer_Handle_t */

typedef enum
{
    LED_OFF,
    LED_ON
} C_LED_State_t;

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin;
    C_LED_State_t state;

    event_source_t   id;           /* "ім'я" LED у подіях (source) */
    D_Timer_Handle_t timer;        /* таймер блимання; -1 = не блимає */
    uint8_t          blinks_count;  /* скільки спалахів лишилось; LED_BLINK_FOREVER = безкінечно */

} C_LED_t;

/* Ініціалізація: id, порт, пін. LED одразу вимкнений у структурі. */
void C_LED_Init(C_LED_t *led, event_source_t id, GPIO_TypeDef *port, uint16_t pin);

/* Пряме керування */
void C_LED_On(C_LED_t *led);
void C_LED_Off(C_LED_t *led);
void C_LED_Toggle(C_LED_t *led);
void C_LED_SetState(C_LED_t *led, C_LED_State_t state);
C_LED_State_t C_LED_GetState(const C_LED_t *led);

/* Блимання через програмний таймер.
   count = кількість спалахів, або LED_BLINK_FOREVER. */
void C_LED_StartBlink(C_LED_t *led, uint8_t count);
void C_LED_StopBlink(C_LED_t *led);
bool C_LED_IsBlinking(const C_LED_t *led);

/* Обробка подій; викликається з App_OnEvent для кожної події. */
void C_LED_OnEvent(C_LED_t *led, const event_t *e);