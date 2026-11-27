#pragma once
 
#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>
#include "queue.h"
 
#define D_TIMER_COUNT    16U

typedef int8_t D_Timer_Handle_t;
 
/* Ініціалізація TIM2 як системного таймера з тіком 1 мс */
void TIM2_Init(void);


 
/* Час у мілісекундах від старту TIM2 */
uint32_t D_Timer_GetTick(void);

/*Запуск програмного таймера SW_TIMER - software timer*/
D_Timer_Handle_t D_Timer_Start(event_type_t type, event_source_t source, uint32_t ms, bool periodic);

void D_Timer_Stop(D_Timer_Handle_t handle);

static void D_Timer_Tick();
 
/* Обробник фатальної помилки */
void Error_Handler(void);