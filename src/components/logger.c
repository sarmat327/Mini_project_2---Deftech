#include "config.h"
#include "components/logger.h"
#include "components/c_rtc.h"
#include <stdio.h>


#define LOGGER_BUFFER_SIZE  128U

static char log_buf[LOGGER_BUFFER_SIZE];

typedef struct
{
    char buf[LOGGER_BUFFER_SIZE];
    uint16_t buf_len;
    
} logger_event_t;

#define LOGGER_EVENT_BUF_SIZE 32U

static logger_event_t event_log_buf[LOGGER_EVENT_BUF_SIZE];
static  uint32_t head = 0;
static  uint32_t tail = 0;
static  uint32_t dropped = 0;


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

void C_Logger_OnEvent(const event_t *e)
{
    if (e == NULL) return;
    if (!LOG_SHOW_PERIODIC && Logger_IsPeriodic(e->type)) return;
    if (D_UART_IsBusy()) return;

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

    

    if (e->type == EVT_ENC_DELTA)
    {
        event_log_buf[head].buf_len = snprintf(event_log_buf[head].buf, sizeof(event_log_buf[head].buf),
                       "[%s] %s => %s | value=%ld\r\n",
                       when,
                       source,
                       event,
                       (long)(int32_t)e->value);
    }
    else
    {
        event_log_buf[head].buf_len = snprintf(event_log_buf[head].buf, sizeof(event_log_buf[head].buf),
                       "[%s] %s => %s | value=%lu\r\n",
                       when,
                       source,
                       event,
                       (unsigned long)e->value);
    }

    if (event_log_buf[head].buf_len <= 0 || 
        (size_t)event_log_buf[head].buf_len >= sizeof(event_log_buf[head].buf))
        return;
     

    Logger_Send();
    
}

void Logger_Send()
{

    D_UART_Send(event_log_buf[tail].buf, (uint16_t)event_log_buf[tail].buf_len);
    tail++;
}