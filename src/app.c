#include "business_layer/app.h"

#include "stm32f4xx_hal.h"
#include "drivers/d_timer.h"
#include "drivers/d_gpio.h"
#include "drivers/d_adc.h"
#include "drivers/d_servo.h"
#include "drivers/d_encoder.h"
#include "drivers/d_motor.h"
#include "components/c_pot.h"
#include "components/c_motor.h"
#include "components/c_encoder.h"
#include "components/c_servo.h"
#include "components/c_led.h"
#include "components/c_button.h"
#include "components/c_ldr.h"
#include "components/c_relay.h"
#include "components/c_rtc.h"
#include "components/logger.h"
#include "config.h"

/* ---------- ПАРАМЕТРИ БІЗНЕС-ЛОГІКИ ---------- */
#define LDR_AIMING_TIME_MS     1000U   /* засвітка >= цього: жовтий горить */
#define LDR_ALARM_TIME_MS      2000U   /* засвітка >= цього: тривога, жовтий блимає */

/* ---------- АВТОМАТ ЗАГРОЗИ (приватний тип BL) ---------- */
typedef enum
{
    THREAT_NONE,        /* спокій */
    THREAT_PENDING,     /* засвітка почалась, чекаємо 1000 мс; LED вимкнений */
    THREAT_AIMED,       /* 1000 мс: LED горить постійно, чекаємо 2000 мс */
    THREAT_ALARM        /* 2000 мс: LED блимає, вихід лише через пастки */
} Threat_State_t;

/* ---------- КОМПОНЕНТИ ---------- */
static C_Button_t btn_flare;     /* кнопка пасток (PB12) */
static C_Button_t btn_combat;    /* кнопка бойового режиму (PB13) */
static C_LED_t    green_led;
static C_LED_t    yellow_led;
static C_LDR_t    ldr;
static C_Relay_t  relay;
static C_Encoder_t encoder;
static C_Servo_t   servo;
static C_POT_t pot;

/* ---------- СТАНИ ---------- */
static App_State_t    app_state_combat = STATE_NONE;
static Threat_State_t threat_state     = THREAT_NONE;

/* Таймери відліку засвітки; -1 = не запущені */
static D_Timer_Handle_t aim_timer   = -1;
static D_Timer_Handle_t alarm_timer = -1;

/* ====================================================================
   ДОПОМІЖНІ ФУНКЦІЇ АВТОМАТА ЗАГРОЗИ
   ==================================================================== */

static void Threat_StopTimers(void)
{
    D_Timer_Stop(aim_timer);    aim_timer   = -1;
    D_Timer_Stop(alarm_timer);  alarm_timer = -1;
}

/* Початок засвітки: обидва відліки стартують від одного моменту,
   тому 2000 мс рахується від початку засвітки. */
static void Threat_Begin(void)
{
    threat_state = THREAT_PENDING;
    aim_timer   = D_Timer_Start(EVT_THREAT_AIM_TMO,   SRC_APP, LDR_AIMING_TIME_MS, false);
    alarm_timer = D_Timer_Start(EVT_THREAT_ALARM_TMO, SRC_APP, LDR_ALARM_TIME_MS,  false);
}

/* Повне скидання: таймери, блимання, LED, стан */
static void Threat_Reset(void)
{
    Threat_StopTimers();
    C_LED_StopBlink(&yellow_led);   /* зупиняє таймер блимання і гасить LED */
    threat_state = THREAT_NONE;
}

static void Threat_OnEvent(const event_t *e)
{
    switch (e->type)
    {
    case EVT_LDR_HIGH:
        if (threat_state == THREAT_NONE)
        {
            Threat_Begin();
        }
        break;

    case EVT_LDR_LOW:
        /* Засвітка зникла до тривоги: скасовуємо. В ALARM не реагуємо. */
        if (threat_state == THREAT_PENDING || threat_state == THREAT_AIMED)
        {
            Threat_Reset();
        }
        break;

    case EVT_THREAT_AIM_TMO:                    /* минуло 1000 мс */
        aim_timer = -1;                         /* одноразовий, сам звільнився */
        if (threat_state == THREAT_PENDING)
        {
            C_LED_On(&yellow_led);              /* "пробують націлитись" */
            threat_state = THREAT_AIMED;
        }
        break;

    case EVT_THREAT_ALARM_TMO:                  /* минуло 2000 мс */
        alarm_timer = -1;
        if (threat_state == THREAT_AIMED)
        {
            C_LED_StartBlink(&yellow_led, LED_BLINK_FOREVER);   /* тривога */
            threat_state = THREAT_ALARM;
        }
        break;

    default:
        break;
    }
}

/* ====================================================================
   ІНІЦІАЛІЗАЦІЯ
   ==================================================================== */
void App_Init(void)
{
    /* Драйвери (DL). Таймер першим: від нього залежать тіки та події. */
    TIM2_Init();
    D_GPIO_Init();
    D_ADC_Init();
    D_UART_Init();
    D_I2C_Init();
    D_Servo_Init();
    D_Encoder_Init();


    /* Компоненти (CL). Другий параметр це id для подій (event.source). */
    C_RTC_Init();
    C_LDR_Init(&ldr, SRC_LDR, LDR_ADC_CHANNEL);
    C_LED_Init(&green_led,  SRC_LED_GREEN,  GREEN_LED_PORT,  GREEN_LED_PIN);
    C_LED_Init(&yellow_led, SRC_LED_YELLOW, YELLOW_LED_PORT, YELLOW_LED_PIN);
    C_Button_Init(&btn_flare,  SRC_BUTTON_FLARE,  BUTTON1_PORT, BUTTON1_PIN);
    C_Button_Init(&btn_combat, SRC_BUTTON_COMBAT, BUTTON2_PORT, BUTTON2_PIN);
    C_Servo_Init(&servo);
    C_Encoder_Init(&encoder, SRC_ENCODER);
    

    /* Реле вмикається високим рівнем (перевірено на залізі) */
    C_Relay_Init(&relay, SRC_RELAY, RELAY_PORT, RELAY_PIN, GPIO_PIN_SET);
    D_Motor_Init();
    C_Motor_Init();
    C_POT_Init(&pot, SRC_POT, POT_ADC_CHANNEL);
}

/* ====================================================================
   ДИСПЕТЧЕР ПОДІЙ
   Викликається з main для кожної події з черги.
   ==================================================================== */
void App_OnEvent(const event_t *e)
{
    
    C_Logger_OnEvent(e);

    /* 1. Компоненти опрацьовують свої події (кожен сам відсіює чужі) */
    C_Button_OnEvent(&btn_flare,  e);
    C_Button_OnEvent(&btn_combat, e);
    C_LDR_OnEvent(&ldr, e);
    C_Relay_OnEvent(&relay, e);
    C_LED_OnEvent(&green_led, e);
    C_LED_OnEvent(&yellow_led, e);
    C_Encoder_OnEvent(&encoder, e);
    /* 2. Автомат загрози (LDR + таймери BL) */
    Threat_OnEvent(e);

    C_POT_OnEvent(&pot, e);

    if (e->type == EVT_POT_CHANGED && e->source == SRC_POT)
    {
        C_Motor_SetSpeed((uint8_t)e->value);
    }

    /* 3. Кнопка пасток: реле + скидання тривоги */
    if (e->type == EVT_BTN_LONG && e->source == SRC_BUTTON_FLARE)
    {
        C_Relay_StartSequence(&relay);          /* 3 імпульси */
        Threat_Reset();

        /* Якщо засвітка ще триває, нового EVT_LDR_HIGH не буде (рівень
           не змінювався), тож перезапускаємо відлік вручну. Приберіть
           цей if, якщо після пасток тривога має чекати нової засвітки. */
        if (C_LDR_GetLevel(&ldr) == LDR_LEVEL_HIGH)
        {
            Threat_Begin();
        }
    }
    /* Гармата: енкодер крутить серво, поки ціль НЕ зафіксована */
     if (e->type == EVT_ENC_DELTA && e->source == SRC_ENCODER)
    {
        if (app_state_combat == STATE_NONE)
        {
            int32_t before = C_Servo_GetAngle(&servo);
            C_Servo_Move(&servo, (int32_t)e->value);
            int32_t after = C_Servo_GetAngle(&servo);

            if (after != before)
            {
                event_post(EVT_SERVO_ANGLE, SRC_APP, (uint32_t)after);
            }
        }
        /* TARGET_FIX / TARGET_DESTROY: регулювання заблоковане до пуску */
    }

    /* 4. Бойовий режим (кнопка PB13) */
    else if (e->type == EVT_BTN_LONG && e->source == SRC_BUTTON_COMBAT &&
             app_state_combat == STATE_NONE)
    {
        app_state_combat = TARGET_FIX;          /* ціль зафіксована */
        C_LED_On(&green_led);
    }
    else if (e->type == EVT_BTN_SHORT && e->source == SRC_BUTTON_COMBAT &&
             app_state_combat == TARGET_FIX)
    {
        app_state_combat = TARGET_DESTROY;      /* "пуск": 3 спалахи */
        C_LED_Off(&green_led);
        C_LED_StartBlink(&green_led, GREEN_BLINK_COUNT);
    }

    /* Кінець блимання зеленого. ТИМЧАСОВО: правильніше EVT_LED_DONE. */
    if (app_state_combat == TARGET_DESTROY && !C_LED_IsBlinking(&green_led))
    {
        app_state_combat = STATE_NONE;
    }
}