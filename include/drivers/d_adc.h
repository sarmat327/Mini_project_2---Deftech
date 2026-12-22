#pragma once

#include "stm32f4xx_hal.h"
#include <stdint.h>

/* PUBLIC FUNCTIONS */

void D_ADC_Init(void);

uint16_t D_ADC_Read(uint32_t channel);

/* Фактичне VDDA в мВ (з VREFINT). Не блокує. */
uint16_t D_ADC_GetVddaMv(void);

uint16_t D_ADC_read_compensated(uint32_t channel);
