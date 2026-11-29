#include "components/c_button.h"
#include "drivers/d_gpio.h"
#include "config.h"

#define BTN_ACTIVE_LEVEL   GPIO_PIN_SET     /* кнопка на 3.3 В, PULLDOWN */

static void stop_timer(C_Button_t *b)
{
    D_Timer_Stop(b->timer);
    b->timer = -1;
}

static void start_debounce(C_Button_t *b)
{
    b->timer = D_Timer_Start(EVT_BTN_DEBOUNCE, b->id, BUTTON_DEBOUNCE_MS, false);
}

void C_Button_Init(C_Button_t *button, event_source_t id,
                   GPIO_TypeDef *port, uint16_t pin)
{
    if (button == NULL) return;

    button->id            = id;
    button->port          = port;
    button->pin           = pin;
    button->state         = BUTTON_IDLE;
    button->timer         = -1;
    button->long_reported = false;
}

void C_Button_OnEvent(C_Button_t *b, const event_t *e)
{
    if (b == NULL || e == NULL || e->source != b->id) return;

    switch (b->state)
    {
    case BUTTON_IDLE:
        /* перший фронт вгору: починаємо дебаунс */
        if (e->type == EVT_BTN_EDGE && e->value == BTN_ACTIVE_LEVEL)
        {
            b->state = BUTTON_DEBOUNCE_PRESS;
            start_debounce(b);
        }
        break;

    case BUTTON_DEBOUNCE_PRESS:
        if (e->type == EVT_BTN_DEBOUNCE)
        {
            b->timer = -1;      /* таймер спрацював і сам звільнився */
            if (D_GPIO_Read(b->port, b->pin) == BTN_ACTIVE_LEVEL)
            {
                b->state = BUTTON_PRESSED;
                b->long_reported = false;
                b->timer = D_Timer_Start(EVT_BTN_LONG_TMO, b->id,
                                         BUTTON_LONG_PRESS_MS, false);
            }
            else
            {
                b->state = BUTTON_IDLE;     /* це було дрібне
                                               дрижання */
            }
        }
        /* EDGE під час дебаунсу ігноруємо: це і є дрижання */
        break;

    case BUTTON_PRESSED:
        if (e->type == EVT_BTN_LONG_TMO)
        {
            b->timer = -1;
            b->long_reported = true;
            b->state = BUTTON_LONG_PRESSED;
            event_post(EVT_BTN_LONG, b->id, 0);          /* РЕЗУЛЬТАТ для BL */
        }
        else if (e->type == EVT_BTN_EDGE && e->value != BTN_ACTIVE_LEVEL)
        {
            stop_timer(b);                                /* скасувати довгий */
            b->state = BUTTON_DEBOUNCE_RELEASE;
            start_debounce(b);
        }
        break;

    case BUTTON_LONG_PRESSED:
        if (e->type == EVT_BTN_EDGE && e->value != BTN_ACTIVE_LEVEL)
        {
            b->state = BUTTON_DEBOUNCE_RELEASE;
            start_debounce(b);
        }
        break;

    case BUTTON_DEBOUNCE_RELEASE:
        if (e->type == EVT_BTN_DEBOUNCE)
        {
            b->timer = -1;
            if (D_GPIO_Read(b->port, b->pin) != BTN_ACTIVE_LEVEL)
            {
                if (!b->long_reported)
                {
                    event_post(EVT_BTN_SHORT, b->id, 0);  /* РЕЗУЛЬТАТ для BL */
                }
                b->long_reported = false;
                b->state = BUTTON_IDLE;
            }
            else
            {
                /* відпускання виявилось дрижанням: кнопка досі натиснута */
                b->state = b->long_reported ? BUTTON_LONG_PRESSED
                                            : BUTTON_PRESSED;
                if (!b->long_reported)
                {
                    /* довгий таймер було скасовано, запускаємо знову */
                    b->timer = D_Timer_Start(EVT_BTN_LONG_TMO, b->id,
                                             BUTTON_LONG_PRESS_MS, false);
                }
            }
        }
        break;

    default:
        b->state = BUTTON_IDLE;
        break;
    }
}