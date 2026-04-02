/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Blink an LED connected to Arduino D15 every 200 ms
 ******************************************************************************
 */

#include <stdint.h>
#include <stdio.h>

/* Base addresses for the peripherals touched by this demo. */
#define RCC_BASE            (0x40023800UL)
#define GPIOA_BASE          (0x40020000UL)
#define GPIOB_BASE          (0x40020400UL)
#define SYSTICK_BASE        (0xE000E010UL)
#define USART2_BASE         (0x40004400UL)

/* Direct register aliases used for bare-metal peripheral access. */
#define RCC_AHB1ENR         (*(volatile uint32_t *)(RCC_BASE + 0x30UL))
#define RCC_APB1ENR         (*(volatile uint32_t *)(RCC_BASE + 0x40UL))

#define GPIOA_MODER         (*(volatile uint32_t *)(GPIOA_BASE + 0x00UL))
#define GPIOA_AFRL          (*(volatile uint32_t *)(GPIOA_BASE + 0x20UL))
#define GPIOB_MODER         (*(volatile uint32_t *)(GPIOB_BASE + 0x00UL))
#define GPIOB_OTYPER        (*(volatile uint32_t *)(GPIOB_BASE + 0x04UL))
#define GPIOB_OSPEEDR       (*(volatile uint32_t *)(GPIOB_BASE + 0x08UL))
#define GPIOB_PUPDR         (*(volatile uint32_t *)(GPIOB_BASE + 0x0CUL))
#define GPIOB_BSRR          (*(volatile uint32_t *)(GPIOB_BASE + 0x18UL))

#define SYST_CSR            (*(volatile uint32_t *)(SYSTICK_BASE + 0x00UL))
#define SYST_RVR            (*(volatile uint32_t *)(SYSTICK_BASE + 0x04UL))
#define SYST_CVR            (*(volatile uint32_t *)(SYSTICK_BASE + 0x08UL))

#define USART2_SR           (*(volatile uint32_t *)(USART2_BASE + 0x00UL))
#define USART2_DR           (*(volatile uint32_t *)(USART2_BASE + 0x04UL))
#define USART2_BRR          (*(volatile uint32_t *)(USART2_BASE + 0x08UL))
#define USART2_CR1          (*(volatile uint32_t *)(USART2_BASE + 0x0CUL))

#define RCC_AHB1ENR_GPIOAEN (1UL << 0)
#define RCC_AHB1ENR_GPIOBEN (1UL << 1)
#define RCC_APB1ENR_USART2EN (1UL << 17)

#define GPIO_PIN_8          (8U)
#define GPIO_MODE_OUTPUT    (1UL)
#define GPIO_MODE_AF        (2UL)
#define GPIO_AF7_USART      (7UL)

#define SYST_CSR_ENABLE     (1UL << 0)
#define SYST_CSR_CLKSOURCE  (1UL << 2)
#define SYST_CSR_COUNTFLAG  (1UL << 16)

#define USART_CR1_UE        (1UL << 13)
#define USART_CR1_TE        (1UL << 3)
#define USART_SR_TXE        (1UL << 7)

static void gpio_init_for_d15(void)
{
    /* GPIOB must be clocked before any of its configuration registers respond. */
    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    (void)RCC_AHB1ENR;

    /*
     * Configure PB8, which is routed to Arduino D15 on this board, as a
     * normal digital output so software can drive the LED state directly.
     */
    GPIOB_MODER &= ~(3UL << (GPIO_PIN_8 * 2U));
    GPIOB_MODER |= (GPIO_MODE_OUTPUT << (GPIO_PIN_8 * 2U));

    /* Use push-pull output, low speed, and no pull resistors for the LED pin. */
    GPIOB_OTYPER &= ~(1UL << GPIO_PIN_8);
    GPIOB_OSPEEDR &= ~(3UL << (GPIO_PIN_8 * 2U));
    GPIOB_PUPDR &= ~(3UL << (GPIO_PIN_8 * 2U));
}

static void uart2_init_115200(void)
{
    /* NUCLEO-F446RE ST-LINK VCP uses USART2 on PA2 (TX) and PA3 (RX). */
    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC_APB1ENR |= RCC_APB1ENR_USART2EN;
    (void)RCC_APB1ENR;

    /* Switch PA2/PA3 from GPIO mode into alternate-function mode for USART2. */
    GPIOA_MODER &= ~((3UL << (2U * 2U)) | (3UL << (3U * 2U)));
    GPIOA_MODER |= ((GPIO_MODE_AF << (2U * 2U)) | (GPIO_MODE_AF << (3U * 2U)));

    /* Select AF7, the STM32 alternate-function mapping for USART2 on these pins. */
    GPIOA_AFRL &= ~((0xFUL << (2U * 4U)) | (0xFUL << (3U * 4U)));
    GPIOA_AFRL |= ((GPIO_AF7_USART << (2U * 4U)) | (GPIO_AF7_USART << (3U * 4U)));

    /* HSI defaults to 16 MHz after reset, so BRR=139 gives about 115200 baud. */
    USART2_BRR = 139UL;

    /* Only the transmitter is needed for printf output in this example. */
    USART2_CR1 = USART_CR1_TE | USART_CR1_UE;
}

static void systick_init_1ms(void)
{
    /* With the default 16 MHz HSI clock, 16000 ticks correspond to 1 ms. */
    SYST_RVR = 16000UL - 1UL;
    SYST_CVR = 0UL;

    /* Run SysTick from the processor clock and start the counter. */
    SYST_CSR = SYST_CSR_CLKSOURCE | SYST_CSR_ENABLE;
}

static void delay_ms(uint32_t ms)
{
    while (ms-- > 0UL)
    {
        /* Wait for one full SysTick wrap, which represents 1 ms. */
        while ((SYST_CSR & SYST_CSR_COUNTFLAG) == 0UL)
        {
        }
    }
}

int __io_putchar(int ch)
{
    /* Block until the transmit data register is ready for the next byte. */
    while ((USART2_SR & USART_SR_TXE) == 0UL)
    {
    }

    /* Writing DR starts transmission of the outgoing character. */
    USART2_DR = (uint8_t)ch;
    return ch;
}

int main(void)
{
    /* Bring up the LED GPIO, the millisecond timebase, and the UART console. */
    gpio_init_for_d15();
    systick_init_1ms();
    uart2_init_115200();

    /* Send a startup banner so the serial terminal shows the firmware is alive. */
    printf("Hello World\r\n");

    for (;;)
    {
        /* Drive PB8 high to energize the LED/load connected to Arduino D15. */
        GPIOB_BSRR = (1UL << GPIO_PIN_8);
        delay_ms(200U);

        /* Drive PB8 low using the reset half of BSRR, then wait again. */
        GPIOB_BSRR = (1UL << (GPIO_PIN_8 + 16U));
        delay_ms(200U);
    }
}
