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
    pot->raw_value      = D_ADC_Read(channel);
    pot->filtered_value = (float)pot->raw_value;
    pot->initialized    = true;

    /* Періодичний таймер: кожні 100 мс подія EVT_LDR_UPDATE.
       Використовуємо ldr->id, а не жорстке SRC_LDR. */
    pot->timer = D_Timer_Start(EVT_LDR_UPDATE, pot->id,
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

    /* 1. Вимірювання і EMA-фільтр: рівно раз на 100 мс */
    pot->raw_value = D_ADC_Read(pot->channel);
    pot->filtered_value += POT_FILTER_ALPHA *
                           ((float)pot->raw_value - pot->filtered_value);


                           


    /* 2. Гістерезис: подія лише при ПЕРЕТИНІ порога */
    if (ldr->level == LDR_LEVEL_LOW &&
        ldr->filtered_value >= LDR_THRESHOLD_MAX)
    {
        ldr->level = LDR_LEVEL_HIGH;
        event_post(EVT_LDR_HIGH, ldr->id, (uint32_t)ldr->filtered_value);
    }
    else if (ldr->level == LDR_LEVEL_HIGH &&
             ldr->filtered_value <= LDR_THRESHOLD_MIN)
    {
        ldr->level = LDR_LEVEL_LOW;
        event_post(EVT_LDR_LOW, ldr->id, (uint32_t)ldr->filtered_value);
    }
}

uint16_t C_LDR_GetRaw(const C_LDR_t *ldr)
{
    return (ldr != NULL && ldr->initialized) ? ldr->raw_value : 0;
}

float C_LDR_GetFiltered(const C_LDR_t *ldr)
{
    return (ldr != NULL && ldr->initialized) ? ldr->filtered_value : 0.0f;
}

C_LDR_Level_t C_LDR_GetLevel(const C_LDR_t *ldr)
{
    return (ldr != NULL) ? ldr->level : LDR_LEVEL_LOW;
}