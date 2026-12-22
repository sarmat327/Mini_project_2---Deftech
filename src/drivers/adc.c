#include "drivers/d_adc.h"
#include "config.h"
#include <stdbool.h>

/* Заводське значення VREFINT, виміряне при VDDA = 3.3 В (STM32F411) */
#define VREFINT_CAL   (*(const uint16_t *)0x1FFF7A2A)

/* Канали в порядку рангів: 1 = LDR, 2 = POT, 3 = VREFINT.
   Індекс у цьому масиві = індекс у adc_buf. */
static const uint32_t channel_map[] = { LDR_ADC_CHANNEL, POT_ADC_CHANNEL, ADC_CHANNEL_VREFINT };
#define VREF_IDX       2U
#define ADC_CH_COUNT   (sizeof(channel_map) / sizeof(channel_map[0]))

#define ADC_NOT_READY  0xFFFFU      /* недосяжне для 12 біт */

static ADC_HandleTypeDef hadc1;
static DMA_HandleTypeDef hdma_adc1;

/* DMA пише сюди циклічно; читання uint16_t атомарне на Cortex-M4 */
static volatile uint16_t adc_buf[ADC_CH_COUNT];

void D_ADC_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();
    __HAL_RCC_DMA2_CLK_ENABLE();

    /* GPIO: LDR */
    gpio.Pin  = LDR_PIN;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(LDR_PORT, &gpio);

    /* GPIO: потенціометр */
    gpio.Pin  = POT_PIN;
    HAL_GPIO_Init(POT_PORT, &gpio);

    /* DMA2 Stream0 Channel0: ADC1 -> adc_buf, циркулярно */
    hdma_adc1.Instance                 = DMA2_Stream0;
    hdma_adc1.Init.Channel             = DMA_CHANNEL_0;
    hdma_adc1.Init.Direction           = DMA_PERIPH_TO_MEMORY;
    hdma_adc1.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_adc1.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_adc1.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma_adc1.Init.MemDataAlignment    = DMA_MDATAALIGN_HALFWORD;
    hdma_adc1.Init.Mode                = DMA_CIRCULAR;
    hdma_adc1.Init.Priority            = DMA_PRIORITY_LOW;
    hdma_adc1.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;
    if (HAL_DMA_Init(&hdma_adc1) != HAL_OK) { Error_Handler(); }
    __HAL_LINKDMA(&hadc1, DMA_Handle, hdma_adc1);

    /* ADC1: scan + безперервно + DMA */
    hadc1.Instance                   = ADC1;
    hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;   /* 16 МГц / 4 = 4 МГц */
    hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode          = ENABLE;
    hadc1.Init.ContinuousConvMode    = ENABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion       = (uint32_t)ADC_CH_COUNT;
    hadc1.Init.DMAContinuousRequests = ENABLE;
    hadc1.Init.EOCSelection          = ADC_EOC_SEQ_CONV;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) { Error_Handler(); }

    /* Послідовність: rank = індекс + 1 */
    for (uint32_t i = 0; i < ADC_CH_COUNT; i++)
    {
        ADC_ChannelConfTypeDef cfg = {0};
        cfg.Channel      = channel_map[i];
        cfg.Rank         = i + 1U;
        cfg.SamplingTime = ADC_SAMPLETIME_480CYCLES;   /* VREFINT потребує >= 10 мкс */
        if (HAL_ADC_ConfigChannel(&hadc1, &cfg) != HAL_OK) { Error_Handler(); }

        adc_buf[i] = ADC_NOT_READY;
    }

    /* NVIC для DMA2_Stream0 НЕ вмикаємо навмисно: HAL_ADC_Start_DMA вмикає
       TC/HT-переривання на рівні DMA, а в циркулярному режимі вони йшли б
       кожні ~24 мкс. Без NVIC вони просто не викликаються. */
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)(void *)adc_buf,
                          (uint32_t)ADC_CH_COUNT) != HAL_OK)
    {
        Error_Handler();
    }

    /* Чекаємо першу повну послідовність (~0.4 мс), щоб C_LDR_Init і C_POT_Init
       одразу отримали справжні значення для старту EMA-фільтра. */
    uint32_t t0 = HAL_GetTick();
    for (;;)
    {
        bool ready = true;
        for (uint32_t i = 0; i < ADC_CH_COUNT; i++)
        {
            if (adc_buf[i] == ADC_NOT_READY) { ready = false; }
        }
        if (ready) break;
        if ((HAL_GetTick() - t0) > 10U) { Error_Handler(); }
    }
}

/* Повертає останнє значення каналу з DMA-буфера. Не блокує, АЦП не чіпає. */
uint16_t D_ADC_Read(uint32_t channel)
{
    for (uint32_t i = 0; i < ADC_CH_COUNT; i++)
    {
        if (channel_map[i] == channel)
        {
            return adc_buf[i];
        }
    }
    return 0;   /* канал не входить у послідовність */
}

/* Справжня напруга живлення VDDA (мВ), порахована з внутрішнього опорного. */
uint16_t D_ADC_GetVddaMv(void)
{
    uint16_t vref = adc_buf[VREF_IDX];
    if (vref == 0U)
    {
        return ADC_VREF_NOMINAL_MV;     /* захист від ділення на 0 */
    }
    return (uint16_t)((uint32_t)ADC_VREF_NOMINAL_MV * VREFINT_CAL / vref);
}

uint16_t D_ADC_read_compensated(uint32_t channel)
{
    uint32_t v = (uint32_t)D_ADC_Read(channel) * D_ADC_GetVddaMv() / ADC_VREF_NOMINAL_MV;
    return (v > 4095U) ? 4095U : (uint16_t)v;
}