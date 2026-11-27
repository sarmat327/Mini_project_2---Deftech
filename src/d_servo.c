#include "drivers/d_servo.h"
#include "stm32f4xx_hal.h"
#include "config.h"

static TIM_HandleTypeDef htim5;

void D_Servo_Init(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM5_CLK_ENABLE();

    g.Pin       = SERVO_PIN;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_NOPULL;
    g.Speed     = GPIO_SPEED_FREQ_LOW;
    g.Alternate = GPIO_AF2_TIM5;
    HAL_GPIO_Init(SERVO_PORT, &g);

    htim5.Instance               = TIM5;
    htim5.Init.Prescaler         = 16 - 1;       /* 1 МГц: 1 тік = 1 мкс */
    htim5.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim5.Init.Period            = 20000 - 1;    /* 20 мс = 50 Гц */
    htim5.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim5.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_PWM_Init(&htim5) != HAL_OK) { Error_Handler(); }

    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = (SERVO_MIN_US + SERVO_MAX_US) / 2U;   /* центр */
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    if (HAL_TIM_PWM_ConfigChannel(&htim5, &oc, TIM_CHANNEL_2) != HAL_OK) { Error_Handler(); }

    if (HAL_TIM_PWM_Start(&htim5, TIM_CHANNEL_2) != HAL_OK) { Error_Handler(); }
}

void D_Servo_SetPulseUs(uint32_t us)
{
    __HAL_TIM_SET_COMPARE(&htim5, TIM_CHANNEL_2, us);
}