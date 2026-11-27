#include "queue.h"
#include "drivers/d_timer.h"
#include "stm32f4xx_hal.h"

#define QUEUE_SIZE 32U
#define QUEUE_MASK (QUEUE_SIZE - 1U)

static event_t queue[QUEUE_SIZE];
static volatile uint32_t head = 0;
static volatile uint32_t tail = 0;
static volatile uint32_t dropped = 0;

int event_post(event_type_t type, event_source_t source, uint32_t value)
{
    int result = -1;  // sentinel value - фічя, коли ініціалізується змінна одразу з кодом помилки
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if((head - tail) < QUEUE_SIZE)
    {
        event_t *e = &queue[head & QUEUE_MASK];
        e->type = type;
        e->source = source;
        e->value = value;
        e->ts = D_Timer_GetTick();
        head++;
        result = 0;
    } 
    else 
    {
        dropped++;
    }

    __set_PRIMASK(primask);

}

int event_get(event_t *out)
{
    int result = -1; // знову sentinel value
    
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if(head != tail)
    {
        *out = queue[tail & QUEUE_MASK];
        tail++;
        result = 0;
    }

    __set_PRIMASK(primask);
    return result;

}

int event_is_empty(void)
{
    return head == tail;
}

uint32_t event_dropped(void)
{
    return dropped;
}