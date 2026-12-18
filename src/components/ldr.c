#include "components/c_ldr.h"
#include "drivers/d_adc.h"
#include "config.h"             /* LDR_THRESHOLD_MAX / MIN */

/* Читає канал і приводить до шкали 3.3 В: raw * VDDA / 3300.
   Тоді пороги в config.h лишаються в тих самих одиницях,
   а просідання живлення не зсуває рівень. */
static uint16_t read_compensated(uint32_t channel)
{
    uint32_t v = (uint32_t)D_ADC_Read(channel) * D_ADC_GetVddaMv() / ADC_VREF_NOMINAL_MV;
    return (v > 4095U) ? 4095U : (uint16_t)v;
}

void C_LDR_Init(C_LDR_t *ldr, event_source_t id, uint32_t channel)
{
    if (ldr == NULL)
    {
        return;
    }

    ldr->id             = id;
    ldr->channel        = channel;

    /* Стартове значення фільтра, щоб він не розгонявся з нуля */
    ldr->raw_value      = read_compensated(channel);
    ldr->filtered_value = (float)ldr->raw_value;

    /* Завжди стартуємо з LOW: якщо вже яскраво, перше ж вимірювання
       видасть EVT_LDR_HIGH. */
    ldr->level          = LDR_LEVEL_LOW;
    ldr->initialized    = true;

    /* Періодичний таймер: кожні 100 мс подія EVT_LDR_UPDATE.
       Використовуємо ldr->id, а не жорстке SRC_LDR. */
    ldr->timer = D_Timer_Start(EVT_LDR_UPDATE, ldr->id,
                               LDR_SAMPLE_PERIOD_MS, true);
}

void C_LDR_OnEvent(C_LDR_t *ldr, const event_t *e)
{
    if (ldr == NULL || e == NULL || !ldr->initialized)
    {
        return;
    }

    /* Фільтр: лише своя подія вимірювання */
    if (e->type != EVT_LDR_UPDATE || e->source != ldr->id)
    {
        return;
    }

    /* 1. Вимірювання і EMA-фільтр: рівно раз на 100 мс */
    ldr->raw_value = read_compensated(ldr->channel);
    ldr->filtered_value += LDR_FILTER_ALPHA *
                           ((float)ldr->raw_value - ldr->filtered_value);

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