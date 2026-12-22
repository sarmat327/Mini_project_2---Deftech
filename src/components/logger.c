#include "config.h"
#include "components/logger.h"
#include "components/c_rtc.h"
#include "drivers/d_uart.h"
#include <stdio.h>

#define LOGGER_BUFFER_SIZE      128U    /* розмір одного готового повідомлення */
#define LOGGER_EVENT_BUF_SIZE   32U     /* кількість слотів, степінь двійки */
#define LOGGER_EVENT_BUF_MASK   (LOGGER_EVENT_BUF_SIZE - 1U)

//_Static_assert((LOGGER_EVENT_BUF_SIZE & (LOGGER_EVENT_BUF_SIZE - 1U)) == 0U,
//               "LOGGER_EVENT_BUF_SIZE must be a power of two");

typedef struct
{
    char     buf[LOGGER_BUFFER_SIZE];
    uint16_t buf_len;
} logger_event_t;

/* Пише (OnEvent) і читає (Process) лише main-контекст: volatile і блокування
   переривань не потрібні. head і tail вільнобіжні (не обнуляються), тому
   кількість повідомлень у черзі = head - tail. */
static logger_event_t event_log_buf[LOGGER_EVENT_BUF_SIZE];
static uint32_t head    = 0;
static uint32_t tail    = 0;
static uint32_t dropped = 0;    /* скільки повідомлень не влізло в чергу */

/* Перетворення джерела події у текст */
static const char* Logger_GetSourceName(event_source_t source)
{
    switch(source)
    {
        case SRC_APP:           return "APP";
        case SRC_RELAY:         return "RELAY";
        case SRC_LED_GREEN:     return "LED_GREEN";
        case SRC_LED_YELLOW:    return "LED_YELLOW";
        case SRC_BUTTON_FLARE:  return "BUTTON_FLARE";
        case SRC_BUTTON_COMBAT: return "BUTTON_COMBAT";
        case SRC_LDR:           return "LDR";
        case SRC_POT:           return "POT";
        case SRC_ENCODER:       return "ENCODER";

        default:                return "UNKNOWN";
    }
}


/* Перетворення типу події у текст */
static const char* Logger_GetEventName(event_type_t type)
{
    switch(type)
    {
        case EVT_RELAY_PHASE:       return "RELAY_PHASE";
        case EVT_LED_BLINK:         return "LED_BLINK";
        case EVT_LED_ON:            return "LED ON";
        case EVT_LED_OFF:           return "LED OFF";

        case EVT_BTN_EDGE:          return "BTN_EDGE";
        case EVT_BTN_DEBOUNCE:      return "BTN_DEBOUNCE";
        case EVT_BTN_LONG_TMO:      return "BTN_LONG_TMO";
        case EVT_BTN_SHORT:         return "BTN_SHORT";
        case EVT_BTN_LONG:          return "BTN_LONG";

        case EVT_LDR_UPDATE:        return "LDR_UPDATE";
        case EVT_LDR_HIGH:          return "LDR_HIGH";
        case EVT_LDR_LOW:           return "LDR_LOW";

        case EVT_POT_UPDATE:        return "POT_UPDATE";
        case EVT_POT_CHANGED:       return "POT_CHANGED";

        case EVT_THREAT_AIM_TMO:    return "THREAT_AIM_TMO";
        case EVT_THREAT_ALARM_TMO:  return "THREAT_ALARM_TMO";

        case EVT_ENC_UPDATE:        return "ENC_UPDATE";
        case EVT_ENC_DELTA:         return "ENC_DELTA";
        case EVT_SERVO_ANGLE:       return "SERVO_ANGLE";

        default:                    return "UNKNOWN";
    }
}

static bool Logger_IsPeriodic(event_type_t type)
{
    return (type == EVT_LDR_UPDATE) ||
           (type == EVT_POT_UPDATE) ||
           (type == EVT_ENC_UPDATE);
}

/* Викликається з App_OnEvent: лише кладе подію в чергу, нічого не друкує.
   Час RTC зчитується тут, тож він відповідає моменту події, навіть якщо
   рядок піде в UART із запізненням. */
/* Викликається з App_OnEvent: форматує повідомлення прямо в слот черги.
   Нічого не відправляє. Час RTC береться тут, тож він відповідає моменту
   події, навіть якщо рядок піде в UART із запізненням. */
void C_Logger_OnEvent(const event_t *e)
{
    if (e == NULL) return;
    if (!LOG_SHOW_PERIODIC && Logger_IsPeriodic(e->type)) return;

    /* Черга повна: рахуємо втрату, I2C для RTC не чіпаємо */
    if ((head - tail) >= LOGGER_EVENT_BUF_SIZE)
    {
        dropped++;
        return;
    }

    const char *source = Logger_GetSourceName(e->source);
    const char *event  = Logger_GetEventName(e->type);

    /* Час з RTC: DD:MM:YYYY HH:MM:SS. Якщо RTC не відповів, прочерки. */
    char when[24];
    C_RTC_Time_t now;

    if (C_RTC_Get(&now))
    {
        snprintf(when, sizeof(when), "%02u:%02u:%04u %02u:%02u:%02u",
                 (unsigned)now.day, (unsigned)now.month, (unsigned)now.year,
                 (unsigned)now.hour, (unsigned)now.min, (unsigned)now.sec);
    }
    else
    {
        snprintf(when, sizeof(when), "--:--:---- --:--:--");
    }

    logger_event_t *slot = &event_log_buf[head & LOGGER_EVENT_BUF_MASK];
    int len;

    if (e->type == EVT_ENC_DELTA)
    {
        len = snprintf(slot->buf, sizeof(slot->buf),
                       "[%s] %s => %s | value=%ld\r\n",
                       when, source, event, (long)(int32_t)e->value);
    }
    else
    {
        len = snprintf(slot->buf, sizeof(slot->buf),
                       "[%s] %s => %s | value=%lu\r\n",
                       when, source, event, (unsigned long)e->value);
    }

    /* Поганий або обрізаний рядок: слот не публікуємо, head не рухаємо */
    if (len <= 0 || (size_t)len >= sizeof(slot->buf))
    {
        dropped++;
        return;
    }

    slot->buf_len = (uint16_t)len;
    head++;                         /* публікуємо слот */
}

/* Викликається з main-циклу на кожному проході: якщо UART вільний,
   відправляє наступне повідомлення з черги. */
void C_Logger_Process(void)
{
    if (D_UART_IsBusy()) return;

    
    if (dropped != 0U)
    {
        char msg[32];
        int  n = snprintf(msg, sizeof(msg), "[LOG] dropped %lu\r\n", (unsigned long)dropped);
        if (n > 0 && D_UART_Send(msg, (uint16_t)n) == 0)    /* драйвер копіює msg у свій буфер */
        {
            dropped = 0U;
        }
        return;
    }

    if (head == tail) return;       /* черга порожня */
    
    const logger_event_t *slot = &event_log_buf[tail & LOGGER_EVENT_BUF_MASK];

    /* tail рухаємо лише коли драйвер справді прийняв дані */
    if (D_UART_Send(slot->buf, slot->buf_len) == 0)
    {
        tail++;
    }
}
