#include "components/c_rtc.h"
#include "drivers/d_i2c.h"
#include "config.h"
#include <string.h>

/* Регістри DS1307 (значення у форматі BCD):
   0x00 секунди (біт 7 = CH: 1 = годинник зупинений)
   0x01 хвилини
   0x02 години (біт 6 = 0: 24-годинний режим)
   0x03 день тижня (1..7, ми не використовуємо)
   0x04 число   0x05 місяць   0x06 рік (00..99)
   0x07 керування виходом SQW (0 = вимкнено) */
#define REG_SEC     0x00U
#define CH_BIT      0x80U

static uint8_t bcd2bin(uint8_t v)
{
    return (uint8_t)((v >> 4) * 10U + (v & 0x0FU));
}

static uint8_t bin2bcd(uint8_t v)
{
    return (uint8_t)(((v / 10U) << 4) | (v % 10U));
}

static bool time_is_valid(const C_RTC_Time_t *t)
{
    return t->year >= 2000U && t->year <= 2099U &&
           t->month >= 1U && t->month <= 12U &&
           t->day >= 1U && t->day <= 31U &&
           t->hour <= 23U && t->min <= 59U && t->sec <= 59U;
}

/* Розбирає __DATE__ ("Dec 22 2026") і __TIME__ ("14:30:05") */
static bool build_time(C_RTC_Time_t *t)
{
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char *d = __DATE__;
    const char *tm = __TIME__;

    t->month = 0;
    for (uint8_t m = 0; m < 12U; m++)
    {
        if (strncmp(d, &months[m * 3U], 3U) == 0) { t->month = (uint8_t)(m + 1U); break; }
    }

    t->day  = (uint8_t)(((d[4] == ' ') ? 0 : (d[4] - '0')) * 10 + (d[5] - '0'));
    t->year = (uint16_t)((d[7] - '0') * 1000 + (d[8] - '0') * 100 +
                         (d[9] - '0') * 10 + (d[10] - '0'));
    t->hour = (uint8_t)((tm[0] - '0') * 10 + (tm[1] - '0'));
    t->min  = (uint8_t)((tm[3] - '0') * 10 + (tm[4] - '0'));
    t->sec  = (uint8_t)((tm[6] - '0') * 10 + (tm[7] - '0'));

    return time_is_valid(t);
}

bool C_RTC_Set(const C_RTC_Time_t *t)
{
    if (t == NULL || !time_is_valid(t)) return false;

    uint8_t r[8];
    r[0] = bin2bcd(t->sec);                 /* біт CH = 0: годинник іде */
    r[1] = bin2bcd(t->min);
    r[2] = bin2bcd(t->hour);                /* біт 6 = 0: 24-годинний режим */
    r[3] = 1;                               /* день тижня не використовуємо */
    r[4] = bin2bcd(t->day);
    r[5] = bin2bcd(t->month);
    r[6] = bin2bcd((uint8_t)(t->year - 2000U));
    r[7] = 0x00;                            /* SQW вимкнено */

    return D_I2C_MemWrite(RTC_I2C_ADDR, REG_SEC, r, sizeof r);
}

bool C_RTC_Get(C_RTC_Time_t *t)
{
    if (t == NULL) return false;

    /* Усі 7 регістрів одним запитом, щоб значення були з одного моменту */
    uint8_t r[7];
    if (!D_I2C_MemRead(RTC_I2C_ADDR, REG_SEC, r, sizeof r)) return false;

    if (r[0] & CH_BIT) return false;        /* годинник зупинений */

    t->sec   = bcd2bin(r[0] & 0x7FU);
    t->min   = bcd2bin(r[1] & 0x7FU);
    t->hour  = bcd2bin(r[2] & 0x3FU);
    t->day   = bcd2bin(r[4] & 0x3FU);
    t->month = bcd2bin(r[5] & 0x1FU);
    t->year  = (uint16_t)(2000U + bcd2bin(r[6]));

    return time_is_valid(t);
}

bool C_RTC_Init(void)
{
    uint8_t sec;
    if (!D_I2C_MemRead(RTC_I2C_ADDR, REG_SEC, &sec, 1U)) return false;

    C_RTC_Time_t t;

    if (!build_time(&t))
        return false;

    return C_RTC_Set(&t);

    // if (sec & CH_BIT)                       /* зупинений: час недостовірний */
    // {
    //     C_RTC_Time_t t;
    //     if (!build_time(&t)) return false;
    //     return C_RTC_Set(&t);
    // }
    // return true;
    
}
