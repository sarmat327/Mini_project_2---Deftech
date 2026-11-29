#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "queue.h"              /* event_t, event_source_t */
#include "drivers/d_timer.h"    /* D_Timer_Handle_t */

/* ---------- НАЛАШТУВАННЯ ---------- */
#define POT_ADC_MAX             4095U
#define POT_SAMPLE_PERIOD_MS    50U    /* як часто міряємо */
#define POT_FILTER_ALPHA        0.4f    /* коефіцієнт EMA-фільтра */
#define POT_DEADZONE_RAW        40U    /* краї шкали АЦП (0..4095), де значення вважаємо 0 % або 100 % */
#define POT_CHANGE_MIN_PCT      1U     /* мінімальна зміна у %, при якій постимо EVT_POT_CHANGED */

typedef struct
{
    uint32_t         channel;         /* канал АЦП */
    event_source_t   id;              /* "ім'я" у подіях (SRC_LDR) */
    uint16_t         raw_value;       /* останнє сире значення */
    float            filtered_value;  /* після EMA-фільтра */
    D_Timer_Handle_t timer;           /* періодичний таймер вимірювання */
    uint8_t          percent;         /* поточний, 0..100 */
    uint8_t          last_sent_pct;   /* останній відправлений у подію */
    bool             initialized;
} C_POT_t;

void C_POT_Init(C_POT_t *pot, event_source_t id, uint32_t channel);

/* Викликається з App_OnEvent для кожної події */
void C_POT_OnEvent(C_POT_t *pot, const event_t *e);

/* Чисті геттери: повертають збережене, АЦП не читають */
uint16_t      C_POT_GetRaw(const C_POT_t *pot);
float         C_POT_GetFiltered(const C_POT_t *pot);
C_LDR_Level_t C_POT_GetLevel(const C_POT_t *pot);