#include "config.h"
#include "components/c_led.h"
#include "drivers/d_gpio.h"

void C_LED_Init(C_LED_t *led, event_source_t id, GPIO_TypeDef *port, uint16_t pin)
{
    if (led == NULL)
    {
        return;
    }

    led->id          = id;
    led->port        = port;
    led->pin         = pin;
    led->state       = LED_OFF;
    led->timer       = -1;          /* таймера немає */
    led->blinks_count = 0;
}

void C_LED_On(C_LED_t *led)
{
    if (led == NULL)
    {
        return;
    }

    D_GPIO_Write(led->port, led->pin, GPIO_PIN_SET);
    led->state = LED_ON;                                // LED_ON = GPIO_PIN_SET
    event_post(EVT_LED_ON, led->id, 0);
}

void C_LED_Off(C_LED_t *led)
{
    if (led == NULL)
    {
        return;
    }

    D_GPIO_Write(led->port, led->pin, GPIO_PIN_RESET);
    led->state = LED_OFF;                                // LED_OFF = GPIO_PIN_RESET
    event_post(EVT_LED_OFF, led->id, 0);
}

void C_LED_Toggle(C_LED_t *led)
{
    if (led == NULL)
    {
        return;
    }

    D_GPIO_Toggle(led->port, led->pin);

    if (led->state == LED_ON)
    {
        led->state = LED_OFF;
    }
    else
    {
        led->state = LED_ON;
    }
}

void C_LED_SetState(C_LED_t *led, C_LED_State_t state)
{
    if (led == NULL)
    {
        return;
    }

    switch (state)
    {
        case LED_ON:
            D_GPIO_Write(led->port, led->pin, GPIO_PIN_SET);
            led->state = LED_ON;
            break;

        case LED_OFF:
            D_GPIO_Write(led->port, led->pin, GPIO_PIN_RESET);
            led->state = LED_OFF;
            break;
    }
}

C_LED_State_t C_LED_GetState(const C_LED_t *led) // const - захист від помилок програміста
{
     if (led == NULL)
    {
        return LED_OFF;
    }
    return led->state;
}

void C_LED_StartBlink(C_LED_t *led, uint8_t count)
{
     if (led == NULL || led->timer >= 0 || count == 0)
        return;

    led->blinks_count = count;

    led->timer = D_Timer_Start(
        EVT_LED_BLINK,
        led->id,
        LED_BLINK_PERIOD_MS,
        true
    );

    if (led->timer < 0)
    {
        led->blinks_count = 0;
        return;
    }

    C_LED_On(led);
}

void C_LED_StopBlink(C_LED_t *led)
{
    if (led == NULL)
    {
        return;
    }

    D_Timer_Stop(led->timer);       /* безпечно і для -1 */
    led->timer       = -1;
    led->blinks_count = 0;
    C_LED_Off(led);
}

bool C_LED_IsBlinking(const C_LED_t *led)
{
    return (led != NULL) && (led->timer >= 0);
}

void C_LED_OnEvent(C_LED_t *led, const event_t *e)
{
    /* Фільтр: лише своя подія блимання */
    if (led == NULL || e == NULL ||
        e->type != EVT_LED_BLINK || e->source != led->id)
    {
        return;
    }

    if (led->state == LED_ON)
    {
        C_LED_Off(led);             /* кінець спалаху */

        if (led->blinks_count != LED_BLINK_FOREVER)
        {
            
            if (led->blinks_count == 0)
            {
                D_Timer_Stop(led->timer);   /* серію завершено */
                led->timer = -1;
            }
            led->blinks_count--;
        }
    }
    else
    {
        C_LED_On(led);              /* початок наступного спалаху */
    }
}