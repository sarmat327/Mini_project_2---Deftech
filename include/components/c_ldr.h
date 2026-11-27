#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "queue.h"              /* event_t, event_source_t */
#include "drivers/d_timer.h"    /* D_Timer_Handle_t */

/* ---------- НАЛАШТУВАННЯ ---------- */
#define LDR_SAMPLE_PERIOD_MS    100U    /* як часто міряємо */
#define LDR_FILTER_ALPHA        0.4f    /* коефіцієнт EMA-фільтра */

/* Стан з гістерезисом: "зараз засвітка є чи ні".
   Це НЕ пороги (вони в config.h), а результат їх застосування. */
typedef enum
{
    LDR_LEVEL_LOW,      /* темно */
    LDR_LEVEL_HIGH      /* засвітка */
} C_LDR_Level_t;

typedef struct
{
    uint32_t         channel;         /* канал АЦП */
    event_source_t   id;              /* "ім'я" у подіях (SRC_LDR) */

    uint16_t         raw_value;       /* останнє сире значення */
    float            filtered_value;  /* після EMA-фільтра */
    C_LDR_Level_t    level;           /* поточний рівень з гістерезисом */

    D_Timer_Handle_t timer;           /* періодичний таймер вимірювання */
    bool             initialized;
} C_LDR_t;

void C_LDR_Init(C_LDR_t *ldr, event_source_t id, uint32_t channel);

/* Викликається з App_OnEvent для кожної події */
void C_LDR_OnEvent(C_LDR_t *ldr, const event_t *e);

/* Чисті геттери: повертають збережене, АЦП не читають */
uint16_t      C_LDR_GetRaw(const C_LDR_t *ldr);
float         C_LDR_GetFiltered(const C_LDR_t *ldr);
C_LDR_Level_t C_LDR_GetLevel(const C_LDR_t *ldr);