#pragma once

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>
#include "queue.h"
#include "drivers/d_uart.h"

void C_Logger_OnEvent(const event_t *e);

/*Перетворимо події в назву*/
static const char* Logger_GetSourceName(event_source_t source);
static const char* Logger_GetEventName(event_type_t type);
static bool Logger_IsPeriodic(event_type_t type);
void C_Logger_OnEvent(const event_t *e);
