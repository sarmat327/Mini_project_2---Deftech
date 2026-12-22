#pragma once

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

/* I2C1 master: PB8 = SCL, PB9 = SDA (AF4). Параметри в config.h. */
void D_I2C_Init(void);

/* Читання/запис len байтів починаючи з регістра reg пристрою з 7-бітною
   адресою addr. true = успіх. Блокують до I2C_TIMEOUT_MS; після помилки
   шина перезапускається. */
bool D_I2C_MemRead(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len);
bool D_I2C_MemWrite(uint8_t addr, uint8_t reg, const uint8_t *buf, uint16_t len);