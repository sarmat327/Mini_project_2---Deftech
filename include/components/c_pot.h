#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "queue.h"              /* event_t, event_source_t */
#include "drivers/d_timer.h"    /* D_Timer_Handle_t */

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
    bool             first_update;      //цікавий момент з віднаманнями в умові функц C_POT_OnEvent
} C_POT_t;

void C_POT_Init(C_POT_t *pot, event_source_t id, uint32_t channel);

/* Викликається з App_OnEvent для кожної події */
void C_POT_OnEvent(C_POT_t *pot, const event_t *e);

uint8_t C_POT_GetPercent(const C_POT_t *pot);