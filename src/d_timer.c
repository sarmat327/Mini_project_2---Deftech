#include "drivers/d_timer.h"
#include "config.h"

typedef struct
{
    bool         active;      /* слот зайнятий? */
    bool         periodic;    /* перезапускатись після спрацювання? */
    uint32_t     period_ms;   /* період для перезапуску */
    uint32_t     remaining;   /* скільки мс лишилось до спрацювання */
    event_type_t type;        /* яку подію покласти в чергу */
    event_source_t      source;      /* від кого подія (id екземпляра) enum у queue.h */
} sw_timer_t;


static TIM_HandleTypeDef htim2;
volatile uint32_t system_tick = 0;
static sw_timer_t timers[D_TIMER_COUNT]; /* 16 програмних таймерів */


/* Timer initialization */
void TIM2_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    htim2.Instance               = TIM2;
    htim2.Init.Prescaler         = 16 - 1;      /* 16 MHz / 16 = 1 MHz (1 us per count) */
    htim2.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim2.Init.Period            = 1000 - 1;    /* 1000 counts * 1 us = 1 ms */
    htim2.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    HAL_TIM_Base_Init(&htim2);
    HAL_TIM_Base_Start_IT(&htim2);
    HAL_NVIC_SetPriority(TIM2_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);
}

D_Timer_Handle_t D_Timer_Start(event_type_t type, event_source_t source, uint32_t ms, bool periodic)
{
    D_Timer_Handle_t handle = -1;
    if (ms == 0U) ms = 1U;

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    for(uint8_t i = 0; i < D_TIMER_COUNT; i++)
    {
        if(!timers[i].active)
        {
            timers[i].active = true;
            timers[i].periodic = periodic;
            timers[i].period_ms = ms;
            timers[i].remaining = ms;
            timers[i].type = type;
            timers[i].source = source;
            handle = (D_Timer_Handle_t)i;
            break;
        }
    }
    __set_PRIMASK(primask);
    return handle;
}

void D_Timer_Stop(D_Timer_Handle_t handle)
{
    if (handle < 0 || handle >= (D_Timer_Handle_t)D_TIMER_COUNT) return;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    timers[handle].active = false;

     __set_PRIMASK(primask);
}

static void D_Timer_Tick()
{
    for(uint8_t i = 0; i < D_TIMER_COUNT; i++)
    {
        if (!timers[i].active) continue;

        if (timers[i].remaining > 0U)
        {

            timers[i].remaining--;
        
            if (timers[i].remaining == 0U) //САМЕ ТУТ ЙДЕ ЗВОРОТНІЙ ВІДЛІК УСІХ ТАЙМЕРІВ
            {
                event_post(timers[i].type, timers[i].source, 0);

                if (timers[i].periodic)
                {
                    timers[i].remaining = timers[i].period_ms;
                }
                else
                {
                    timers[i].active = false;
                }
            }
        }
    }
}



void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim2)
{
    if (htim2->Instance == TIM2)
    {
        system_tick++;
        D_Timer_Tick();
    }
}

uint32_t D_Timer_GetTick(void)
{
    return system_tick;
}

void SysTick_Handler(void)
{
    HAL_IncTick();
}

void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim2);
}