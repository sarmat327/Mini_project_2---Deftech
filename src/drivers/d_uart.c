#include "drivers/d_uart.h"
#include <string.h>

static UART_HandleTypeDef huart1;
static DMA_HandleTypeDef hdma_usart1_tx;

static uint8_t tx_buf[LOG_BUF_SIZE];

void D_UART_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_DMA2_CLK_ENABLE();

    GPIO_InitTypeDef g = {0};

     /* PA9: USART1 TX */
    g.Pin       = LOG_UART_TX_PIN;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Speed     = GPIO_SPEED_FREQ_MEDIUM;
    g.Alternate = GPIO_AF7_USART1;
    g.Pull      = GPIO_PULLUP;
    HAL_GPIO_Init(LOG_UART_PORT, &g);

     /* DMA2 Stream7 Channel4: пам'ять -> USART1 */
    hdma_usart1_tx.Instance                 = DMA2_Stream7;
    hdma_usart1_tx.Init.Channel             = DMA_CHANNEL_4;
    hdma_usart1_tx.Init.Direction           = DMA_MEMORY_TO_PERIPH;
    hdma_usart1_tx.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_usart1_tx.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_usart1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart1_tx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
    hdma_usart1_tx.Init.Mode                = DMA_NORMAL;
    hdma_usart1_tx.Init.Priority            = DMA_PRIORITY_LOW;
    hdma_usart1_tx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;
    if (HAL_DMA_Init(&hdma_usart1_tx) != HAL_OK) { Error_Handler(); }
    __HAL_LINKDMA(&huart1, hdmatx, hdma_usart1_tx);

    huart1.Instance          = USART1;
    huart1.Init.BaudRate     = LOG_UART_BAUD;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX;
    huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK) { Error_Handler(); }

    HAL_NVIC_SetPriority(DMA2_Stream7_IRQn, LOG_UART_IRQ_PRIORITY, 0);
    HAL_NVIC_EnableIRQ(DMA2_Stream7_IRQn);
    HAL_NVIC_SetPriority(USART1_IRQn, LOG_UART_IRQ_PRIORITY, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);

}

bool D_UART_IsBusy(void)
{
    return huart1.gState != HAL_UART_STATE_READY;
}

int D_UART_Send(const char *data, uint16_t len)
{
    if (data == NULL || len == 0U || len > sizeof tx_buf) return -1;
    if (D_UART_IsBusy()) return -1;

    memcpy(tx_buf, data, len);
    return (HAL_UART_Transmit_DMA(&huart1, tx_buf, len) == HAL_OK) ? 0 : -1;
}

/* ---------- обробники переривань ---------- */

void DMA2_Stream7_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_usart1_tx);
}

void USART1_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart1);
}