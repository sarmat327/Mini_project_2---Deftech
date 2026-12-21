#pragma once

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include "config.h"
#include <stdbool.h>


/* USART1 TX (PA9) + DMA2 Stream7 Channel4. Лише передача. */
void D_UART_Init(void);

/* true, поки DMA ще передає попередні дані */
bool D_UART_IsBusy(void);

/* Копіює len байт у внутрішній буфер і запускає DMA.
   0 = передачу запущено, -1 = UART зайнятий або len завелике (дані відкинуто).
   Не блокує. */
int D_UART_Send(const char *data, uint16_t len);


