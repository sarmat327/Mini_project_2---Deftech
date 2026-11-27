#include "components/c_encoder.h"
#include "drivers/d_encoder.h"
#include "config.h"

void C_Encoder_Init(C_Encoder_t *enc, event_source_t id)
{
    if (enc == NULL) return;

    enc->id       = id;
    enc->last_cnt = D_Encoder_GetCount();
    enc->timer    = D_Timer_Start(EVT_ENC_UPDATE, id, ENC_SAMPLE_PERIOD_MS, true);
}

void C_Encoder_OnEvent(C_Encoder_t *enc, const event_t *e)
{
    if (enc == NULL || e == NULL ||
        e->type != EVT_ENC_UPDATE || e->source != enc->id)
        return;

    uint16_t cnt   = D_Encoder_GetCount();
    int16_t  delta = (int16_t)(uint16_t)(cnt - enc->last_cnt);  /* коректно при переповненні 16 біт */
    enc->last_cnt  = cnt;

    if (delta != 0)
    {
        event_post(EVT_ENC_DELTA, enc->id, (uint32_t)(int32_t)delta);
    }
}