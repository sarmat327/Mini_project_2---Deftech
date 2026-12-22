#include "stm32f4xx_hal.h"
#include "business_layer/app.h"
#include "config.h"
#include "drivers/d_gpio.h"
#include "queue.h"
#include "components/logger.h"
#include "drivers/d_uart.h"


int main(void)
{
    HAL_Init();
    App_Init();

    while (1)
    {
        /* 1. Розібрати ВСІ накопичені події.
              Внутрішній while, а не if: за один прохід у черзі
              може бути кілька подій, і їх треба обробити одразу. */
        event_t e;
        while (event_get(&e) == 0)
        {
            App_OnEvent(&e);
        }
    

        /* 2. Обробляємо чергу Logger */
        C_Logger_Process();
        
        /* 3. Сон до наступного переривання.
              Перевірку черги і WFI робимо при вимкнених перериваннях,
              щоб подія, яка прийде між перевіркою і засинанням, не
              загубилась: переривання все одно розбудить ядро, а
              обробиться воно одразу після __enable_irq(). */
        __disable_irq();
        if (event_is_empty())
        {
            __WFI();
        }
        __enable_irq();
    }
}

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}