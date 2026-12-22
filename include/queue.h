#pragma once
#include <stdint.h>


typedef enum
{
    EVT_NONE = 0,
    EVT_RELAY_PHASE, //спливла фаза реле
    EVT_LED_BLINK,   //час перемкнути LED (source = id світлодіода)
    EVT_LED_ON,
    EVT_LED_OFF,

    EVT_BTN_EDGE,        /* фронт на піні (від EXTI), value = рівень */
    EVT_BTN_DEBOUNCE,    /* спливли 50 мс */
    EVT_BTN_LONG_TMO,    /* спливли 2000 мс утримання (внутрішня) */
    EVT_BTN_SHORT,       /* РЕЗУЛЬТАТ: коротке натискання */
    EVT_BTN_LONG,        /* РЕЗУЛЬТАТ: довге натискання */
    
    EVT_LDR_UPDATE,  /*LDR присилає фільтровані дані*/
    EVT_LDR_HIGH,
    EVT_LDR_LOW,

    EVT_POT_UPDATE,  /*POT (Потенціометр) присилає фільтровані дані*/
    EVT_POT_CHANGED,

    EVT_THREAT_AIM_TMO,
    EVT_THREAT_ALARM_TMO,

    EVT_ENC_UPDATE,    /* таймер 20 мс: час прочитати енкодер (внутрішня) */
    EVT_ENC_DELTA,     /* РЕЗУЛЬТАТ: приріст, value = (int32_t) у відліках */
    EVT_SERVO_ANGLE,   /* РЕЗУЛЬТАТ: кут серво, value = градуси */


} event_type_t;

typedef enum  //Джерела подій
{
    SRC_NONE = 0,
    SRC_APP,
    SRC_RELAY,
    SRC_LED_GREEN,
    SRC_LED_YELLOW,
    SRC_BUTTON_FLARE,
    SRC_BUTTON_COMBAT,
    SRC_LDR,
    SRC_POT,
    SRC_ENCODER,
    SRC_COUNT
} event_source_t;


typedef struct 
{
    /* data */
    event_type_t type;
    event_source_t source;
    uint32_t   value;
    uint32_t ts;

} event_t;

int event_post(event_type_t type, event_source_t source, uint32_t value);

int event_get(event_t *out);

int event_is_empty(void);

uint32_t event_dropped(void);
