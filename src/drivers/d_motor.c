#include "drivers/d_motor.h"
#include "queue.h"              /* event_t, event_source_t */
#include "drivers/d_timer.h"    /* D_Timer_Handle_t */
#include "config.h"   


static TIM_HandleTypeDef htim3;

void D_Motor_Init(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_TIM3_CLK_ENABLE();
    
    g.Pin =     MOTOR_PIN;
    g.Mode =    GPIO_MODE_AF_PP;
    g.Pull =    GPIO_NOPULL;
    g.Speed =   GPIO_SPEED_FREQ_MEDIUM;
    g.Alternate = MOTOR_AF;                 //в конфізі GPIO_AF2_TIM3;

    HAL_GPIO_Init(MOTOR_PORT,&g);

    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 0;
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.Period            = MOTOR_PWM_STEPS  - 1;  
    htim3.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    
    if (HAL_TIM_PWM_Init(&htim3) != HAL_OK) { Error_Handler(); }

    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = 0;   
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    if (HAL_TIM_PWM_ConfigChannel(&htim3, &oc, TIM_CHANNEL_1) != HAL_OK) { Error_Handler(); }

    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK) { Error_Handler(); }
}

void D_Motor_SetDuty(uint16_t duty)   /* 0..MOTOR_PWM_STEPS */
{
     if (duty > MOTOR_PWM_STEPS)
    {
        duty = MOTOR_PWM_STEPS;
    }
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, duty);
}