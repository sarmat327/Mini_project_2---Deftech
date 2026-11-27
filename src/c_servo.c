#include "components/c_servo.h"
#include "drivers/d_servo.h"
#include "config.h"

static void apply(C_Servo_t *s)
{
    s->angle = (s->pos * ENC_DEG_PER_DETENT) / ENC_COUNTS_PER_DETENT;

    uint32_t pulse = SERVO_MIN_US +
        ((SERVO_MAX_US - SERVO_MIN_US) * (uint32_t)s->angle) / SERVO_MAX_ANGLE;

    D_Servo_SetPulseUs(pulse);
}

void C_Servo_Init(C_Servo_t *servo)
{
    if (servo == NULL) return;
    servo->pos = ENC_MAX_COUNTS / 2;      /* центр */
    apply(servo);
}

void C_Servo_Move(C_Servo_t *servo, int32_t delta_counts)
{
    if (servo == NULL) return;

    servo->pos += delta_counts;
    if (servo->pos < 0)               servo->pos = 0;
    if (servo->pos > ENC_MAX_COUNTS)  servo->pos = ENC_MAX_COUNTS;

    apply(servo);
}

int32_t C_Servo_GetAngle(const C_Servo_t *servo)
{
    return (servo != NULL) ? servo->angle : 0;
}