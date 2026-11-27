#include "components/c_relay.h"

#include "drivers/d_gpio.h"
#include "drivers/d_timer.h"

//#include <stddef.h>


/* PRIVATE FUNCTIONS */

static void C_Relay_SetOutput(C_Relay_t *relay, bool active) /*Вмикає або вимикає реле з урахуванням active_level.*/
{
    if (relay == NULL)
        return;

    GPIO_PinState output_state;

    if (active)
    {
        output_state = relay->active_level;
    }
    else
    {
        output_state = (relay->active_level == GPIO_PIN_SET)
                       ? GPIO_PIN_RESET
                       : GPIO_PIN_SET;
    }

    D_GPIO_Write(relay->port, relay->pin, output_state);
}


/* PUBLIC FUNCTIONS */

void C_Relay_Init(C_Relay_t *relay,
                  event_source_t id,
                  GPIO_TypeDef *port,
                  uint16_t pin,
                  GPIO_PinState active_level)
{
    if (relay == NULL || port == NULL)
        return;

    relay->id = id; 
    relay->port = port;
    relay->pin = pin;
    relay->active_level = active_level;
    relay->state = RELAY_IDLE;
    relay->timer = -1;
    relay->pulse_count = 0;

    /* перше значення RELAY OFF */
    C_Relay_SetOutput(relay, false);
    
}


void C_Relay_StartSequence(C_Relay_t *relay)
{
    if (relay == NULL || relay->state != RELAY_IDLE)
        return;

    relay->pulse_count = 0;
    relay->state = RELAY_PULSE_ON;
 
    C_Relay_SetOutput(relay, true);

    /* Просимо драйвер: "через RELAY_ON_TIME_MS поклади в чергу подію
       EVT_RELAY_PHASE з source = relay->id".
       false = одноразовий таймер (наступну фазу запустимо вручну,
       бо її тривалість інша).
       Handle зберігаємо, щоб за потреби скасувати таймер. */
    relay->timer = D_Timer_Start(EVT_RELAY_PHASE,
                                 relay->id,
                                 RELAY_ON_TIME_MS,
                                 false);
}


void C_Relay_OnEvent(C_Relay_t *relay, const event_t *e)
{
    if (relay == NULL || e == NULL)
        return;

    /* Фільтр: реагуємо лише на подію фази реле, і лише від САМЕ цього
       екземпляра (якщо реле буде кілька, їхні події не змішаються). */
    if (e->type != EVT_RELAY_PHASE || e->source != relay->id)
        return;

    switch (relay->state)
    {
        /* --- Спливли 100 мс: імпульс закінчився --- */
        case RELAY_PULSE_ON:

            C_Relay_SetOutput(relay, false);    /* вимикаємо реле        */
            relay->pulse_count++;               /* ще один імпульс готовий */
            relay->state = RELAY_PULSE_OFF;     /* починається пауза     */

            /* Запускаємо таймер паузи (250 мс). Попередній таймер уже
               спрацював і сам звільнив слот, тому його не зупиняємо. */
            relay->timer = D_Timer_Start(EVT_RELAY_PHASE,
                                         relay->id,
                                         RELAY_OFF_TIME_MS,
                                         false);
            break;

        /* --- Спливли 250 мс: пауза закінчилась --- */
        case RELAY_PULSE_OFF:

            if (relay->pulse_count >= RELAY_PULSE_COUNT)
            {
                /* Усі 3 імпульси відпрацьовано: серія завершена. */
                relay->state = RELAY_IDLE;
                relay->timer = -1;              /* таймерів немає */
            }
            else
            {
                /* Ще не всі імпульси: вмикаємо реле для наступного. */
                C_Relay_SetOutput(relay, true);
                relay->state = RELAY_PULSE_ON;
                relay->timer = D_Timer_Start(EVT_RELAY_PHASE,
                                             relay->id,
                                             RELAY_ON_TIME_MS,
                                             false);
            }
            break;

        /* --- IDLE: подія не очікується (наприклад, запізніла) --- */
        case RELAY_IDLE:
        default:
            break;
    }
}


bool C_Relay_IsBusy(const C_Relay_t *relay)
{
    if (relay == NULL)
        return false;

    return (relay->state != RELAY_IDLE);
}