#include "stm32f4xx_hal.h"
#include "exampleSpi.h"
#include <stdint.h>

/* Pinbelegung */
#define SPI_CLK_PORT   GPIOA
#define SPI_CLK_PIN    GPIO_PIN_5

#define SPI_MOSI_PORT  GPIOA
#define SPI_MOSI_PIN   GPIO_PIN_7

#define SPI_CS_PORT    GPIOA
#define SPI_CS_PIN     GPIO_PIN_4


/* -------------------------------------------------------
   GPIO-Hilfsfunktionen
   -------------------------------------------------------*/
void pin_set_high(GPIO_TypeDef *port, uint16_t pin)
{
    HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);
}

void pin_set_low(GPIO_TypeDef *port, uint16_t pin)
{
    HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET);
}


/* -------------------------------------------------------
   SPI Bit-Banging
   -------------------------------------------------------*/
void send_spi(uint8_t address, uint8_t data)
{
    /* Übertragung starten */
    pin_set_low(SPI_CS_PORT, SPI_CS_PIN);

    /* Adresse senden (MSB zuerst) */
    for(int i = 7; i >= 0; i--)
    {
        pin_set_low(SPI_CLK_PORT, SPI_CLK_PIN);

        if(address & (1 << i))
            pin_set_high(SPI_MOSI_PORT, SPI_MOSI_PIN);
        else
            pin_set_low(SPI_MOSI_PORT, SPI_MOSI_PIN);

        HAL_Delay(1);

        pin_set_high(SPI_CLK_PORT, SPI_CLK_PIN);

        HAL_Delay(1);
    }

    /* Daten senden (MSB zuerst) */
    for(int i = 7; i >= 0; i--)
    {
        pin_set_low(SPI_CLK_PORT, SPI_CLK_PIN);

        if(data & (1 << i))
            pin_set_high(SPI_MOSI_PORT, SPI_MOSI_PIN);
        else
            pin_set_low(SPI_MOSI_PORT, SPI_MOSI_PIN);

        HAL_Delay(1);

        pin_set_high(SPI_CLK_PORT, SPI_CLK_PIN);

        HAL_Delay(1);
    }

    /* Takt auf LOW */
    pin_set_low(SPI_CLK_PORT, SPI_CLK_PIN);

    /* Daten übernehmen */
    pin_set_high(SPI_CS_PORT, SPI_CS_PIN);
}


/* -------------------------------------------------------
   GPIO Initialisierung
   -------------------------------------------------------*/
static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin =
        SPI_CLK_PIN |
        SPI_MOSI_PIN |
        SPI_CS_PIN;

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* Ruhezustand */
    pin_set_low(SPI_CLK_PORT, SPI_CLK_PIN);
    pin_set_low(SPI_MOSI_PORT, SPI_MOSI_PIN);
    pin_set_high(SPI_CS_PORT, SPI_CS_PIN);
}