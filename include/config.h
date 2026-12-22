#pragma once
 
#include "stm32f4xx_hal.h"
#include <stdint.h>



/* TIMER */
#define D_TIMER_IRQ_PRIORITY   1

/* GPIO */
#define RELAY_PORT             GPIOC            //СИСТЕМА "ПАСТОК"
#define RELAY_PIN              GPIO_PIN_13

#define BUTTON1_PORT           GPIOB            //КНОПКА ЯКА ЗАПУСКАЄ РЕЛЕ
#define BUTTON1_PIN            GPIO_PIN_12

#define BUTTON2_PORT           GPIOB            // КНОПКА "БОЙОВОГО" РЕЖИМУ
#define BUTTON2_PIN            GPIO_PIN_13

#define GREEN_LED_PORT         GPIOB            // ЛЕД ІНДИКАЦІЇ "БОЙОВОГО" РЕЖИМУ
#define GREEN_LED_PIN          GPIO_PIN_0

#define YELLOW_LED_PORT        GPIOB            // ІНДИКАТОР ОПРОМІНЕННЯ
#define YELLOW_LED_PIN         GPIO_PIN_1

/* НАЛАШТУВАННЯ UART LOGGER*/

#define LOG_UART_BAUD         115200U
#define LOG_UART_PORT         GPIOA
#define LOG_UART_TX_PIN       GPIO_PIN_9
#define LOG_UART_IRQ_PRIORITY 3U
#define LOG_BUF_SIZE          256U
#define LOG_SHOW_PERIODIC   0   /* 1 = показувати (для дебагу) */

/* I2C1 (RTC DS1307): PB8 = SCL, PB9 = SDA */
#define I2C_PORT        GPIOB
#define I2C_SCL_PIN     GPIO_PIN_8
#define I2C_SDA_PIN     GPIO_PIN_9
#define I2C_AF          GPIO_AF4_I2C1
#define I2C_SPEED_HZ    100000U     /* DS1307 не підтримує більше 100 кГц */
#define I2C_TIMEOUT_MS  10U
#define RTC_I2C_ADDR    0x68        /* 7-бітна адреса DS1307 */

/* ADC LDR */

#define LDR_PORT               GPIOA
#define LDR_PIN                GPIO_PIN_0
#define LDR_ADC_CHANNEL        ADC_CHANNEL_0
#define LDR_THRESHOLD_MAX      3800U
#define LDR_THRESHOLD_MIN      3600U

/*Напруга VREFINT*/
#define ADC_VREF_NOMINAL_MV   3300U

/* ADC POTENTIOMETER */

#define POT_PORT               GPIOA
#define POT_PIN                GPIO_PIN_3
#define POT_ADC_CHANNEL        ADC_CHANNEL_3 
#define POT_ADC_MAX            4095U
#define POT_SAMPLE_PERIOD_MS   50U    /* як часто міряємо */
#define POT_FILTER_ALPHA       0.4f    /* коефіцієнт EMA-фільтра */
#define POT_DEADZONE_RAW       40U    /* краї шкали АЦП (0..4095), де значення вважаємо 0 % або 100 % */
#define POT_CHANGE_MIN_PCT     1U     /* мінімальна зміна у %, при якій постимо EVT_POT_CHANGED */
#define POT_SPAN               (POT_ADC_MAX - 2 * POT_DEADZONE_RAW)

/*  MOTOR (TIM3 CH1, PWM через 2N2222A)  */
#define MOTOR_PORT              GPIOA
#define MOTOR_PIN               GPIO_PIN_6          /* TIM3_CH1 */
#define MOTOR_AF                GPIO_AF2_TIM3       

#define MOTOR_TIMER_CLK_HZ      16000000U           /* тактування TIM3 (прескалер 0) */
#define MOTOR_PWM_FREQ_HZ       20000U              /* вище чутного діапазону */
#define MOTOR_PWM_STEPS         (MOTOR_TIMER_CLK_HZ / MOTOR_PWM_FREQ_HZ)   /* 800 кроків */

/* Мертва зона знизу: нижче цього % мотор не спрацьовує. Підбирається дослідно. */
#define MOTOR_MIN_START_PCT     10U

    /* BUTTON */
#define BUTTON_DEBOUNCE_MS       50U
#define BUTTON_LONG_PRESS_MS     2000U

    /*LED*/
#define LED_BLINK_PERIOD_MS     250U
#define LED_BLINK_FOREVER       0xFF  //умовність 255 сприймати як режим нескінченного блимання а не кількості
#define GREEN_BLINK_COUNT       3U      /* скільки разів блимає зелений після "пуску" */

/*  SERVO  */
#define SERVO_PORT             GPIOA
#define SERVO_PIN              GPIO_PIN_1     /* TIM5_CH2 */
#define SERVO_AF               GPIO_AF2_TIM5
#define SERVO_MIN_US            500U
#define SERVO_MAX_US            2400U
#define SERVO_MAX_ANGLE         180U

    /* ENCODER */
#define ENC_PORT               GPIOB
#define ENC_A_PIN              GPIO_PIN_6     /* TIM4_CH1 */
#define ENC_B_PIN              GPIO_PIN_7     /* TIM4_CH2 */
#define ENC_AF                 GPIO_AF2_TIM4
#define ENC_SAMPLE_PERIOD_MS    20U
#define ENC_COUNTS_PER_DETENT   4
#define ENC_DEG_PER_DETENT      5
#define ENC_MAX_COUNTS          ((SERVO_MAX_ANGLE / ENC_DEG_PER_DETENT) * ENC_COUNTS_PER_DETENT)



void Error_Handler(void);



