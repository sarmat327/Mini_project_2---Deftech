#include "components/c_pot.h"
#include "drivers/d_adc.h"
#include "config.h"           

void C_POT_Init(C_POT_t *pot, event_source_t id, uint32_t channel)
{
    if (pot == NULL)
    {
        return;
    }

    pot->id             = id;
    pot->channel        = channel;

    /* Стартове значення фільтра, щоб він не розгонявся з нуля */
    pot->raw_value      = D_ADC_read_compensated(channel);
    pot->filtered_value = (float)pot->raw_value;
    pot->initialized    = true;
    pot->percent        = 0;
    pot->last_sent_pct  = 0xFF; //недосяжне значення для діапазону 0-100% - ПЕРЕВІРИТИ чи можна лишити 0
    pot->first_update   = true;

    /* Періодичний таймер: кожні POT_SAMPLE_PERIOD_MS  мс подія EVT_POT_UPDATE.
       Використовуємо pot->id, а не жорстке SRC_POT. */
    pot->timer = D_Timer_Start(EVT_POT_UPDATE, pot->id,
                               POT_SAMPLE_PERIOD_MS, true);
}

void C_POT_OnEvent(C_POT_t *pot, const event_t *e)
{
    if (pot == NULL || e == NULL || !pot->initialized)
    {
        return;
    }

    /* Фільтр: лише своя подія вимірювання */
    if (e->type != EVT_POT_UPDATE || e->source != pot->id)
    {
        return;
    }

    /* 1. Вимірювання і EMA-фільтр: рівно раз на  POT_SAMPLE_PERIOD_MS мс */
    pot->raw_value = D_ADC_read_compensated(pot->channel);
    pot->filtered_value += POT_FILTER_ALPHA *
                           ((float)pot->raw_value - pot->filtered_value);

    
   
    if (pot->filtered_value <= POT_DEADZONE_RAW) {
        pot->percent = 0;

    } else if (pot->filtered_value >= (POT_ADC_MAX - POT_DEADZONE_RAW)){
        pot->percent = 100;

    } else 
    {
        pot->percent = (pot->filtered_value - POT_DEADZONE_RAW) * 100 / POT_SPAN;
    }

    uint8_t delta = (pot->percent >= pot->last_sent_pct)  /*Тут ми вирішили проблему від'ємних значень*/
              ? (pot->percent - pot->last_sent_pct)
              : (pot->last_sent_pct - pot->percent);

    if(pot->first_update ||
        ((delta) >= POT_CHANGE_MIN_PCT))
    {
        event_post(EVT_POT_CHANGED, pot->id, pot->percent);
        pot->last_sent_pct = pot->percent;
        pot->first_update = false;
    }
}

