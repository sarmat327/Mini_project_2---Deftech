#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef struct
{
    uint16_t year;      /* 2000..2099 */
    uint8_t  month;     /* 1..12 */
    uint8_t  day;       /* 1..31 */
    uint8_t  hour;      /* 0..23 */
    uint8_t  min;       /* 0..59 */
    uint8_t  sec;       /* 0..59 */
} C_RTC_Time_t;

/* Перевіряє DS1307. Якщо годинник зупинений (біт CH, наприклад після втрати
   батарейки), виставляє час компіляції і запускає його.
   Потребує попереднього D_I2C_Init(). false = DS1307 не відповідає. */
bool C_RTC_Init(void);

/* false = немає зв'язку або годинник зупинений (час недостовірний) */
bool C_RTC_Get(C_RTC_Time_t *t);

/* Записує час і запускає годинник. false = помилка запису або поганий час. */
bool C_RTC_Set(const C_RTC_Time_t *t);
