#include "components/c_motor.h"
#include "drivers/d_motor.h"
#include "config.h"

void C_Motor_Init(void)
{
    D_Motor_SetDuty(0);                    /* мотор стоїть */
}

void C_Motor_SetSpeed(uint8_t percent)
{
    if (percent > 100U)
    {
        percent = 100U;
    }

    if (percent == 0U)
    {
        D_Motor_SetDuty(0);                /* повна зупинка */
        return;
    }

    /* 1..100 % → MOTOR_MIN_START_PCT..100 %, щоб мотор cтартував */
    uint32_t eff = MOTOR_MIN_START_PCT +
                   ((100U - MOTOR_MIN_START_PCT) * (percent - 1U)) / 99U;

    D_Motor_SetDuty((uint16_t)(eff * MOTOR_PWM_STEPS / 100U));
}