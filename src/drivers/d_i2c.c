#include "drivers/d_i2c.h"
#include "config.h"

static I2C_HandleTypeDef hi2c1;

void D_I2C_Init(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();

    /* Open-drain обов'язковий для I2C: лінію можна лише притиснути до землі,
       а високий рівень дають підтягувальні резистори (на модулі RTC вони є). */
    g.Pin       = I2C_SCL_PIN | I2C_SDA_PIN;
    g.Mode      = GPIO_MODE_AF_OD;
    g.Pull      = GPIO_PULLUP;
    g.Speed     = GPIO_SPEED_FREQ_HIGH;
    g.Alternate = I2C_AF;
    HAL_GPIO_Init(I2C_PORT, &g);

    hi2c1.Instance             = I2C1;
    hi2c1.Init.ClockSpeed      = I2C_SPEED_HZ;
    hi2c1.Init.DutyCycle       = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1     = 0;                 /* ми лише master */
    hi2c1.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2     = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) { Error_Handler(); }
}

/* Перезапуск периферії, якщо шина зависла (наприклад, SDA тримає пристрій) */
static void i2c_reset(void)
{
    HAL_I2C_DeInit(&hi2c1);
    HAL_I2C_Init(&hi2c1);
}

bool D_I2C_MemRead(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len)
{
    if (buf == NULL || len == 0U) return false;

    /* HAL чекає адресу, зсунуту на 1 біт вліво (молодший біт це R/W) */
    if (HAL_I2C_Mem_Read(&hi2c1, (uint16_t)(addr << 1), reg,
                         I2C_MEMADD_SIZE_8BIT, buf, len, I2C_TIMEOUT_MS) != HAL_OK)
    {
        i2c_reset();
        return false;
    }
    return true;
}

bool D_I2C_MemWrite(uint8_t addr, uint8_t reg, const uint8_t *buf, uint16_t len)
{
    if (buf == NULL || len == 0U) return false;

    if (HAL_I2C_Mem_Write(&hi2c1, (uint16_t)(addr << 1), reg,
                          I2C_MEMADD_SIZE_8BIT, (uint8_t *)buf, len, I2C_TIMEOUT_MS) != HAL_OK)
    {
        i2c_reset();
        return false;
    }
    return true;
}
