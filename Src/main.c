/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Blink an LED connected to Arduino D15 every 200 ms
 ******************************************************************************
 */

#include <stdint.h>

/* Base addresses for the peripherals we use. */
#define RCC_BASE            (0x40023800UL)
#define GPIOB_BASE          (0x40020400UL)
#define SYSTICK_BASE        (0xE000E010UL)

/* Memory-mapped peripheral registers. */
#define RCC_AHB1ENR         (*(volatile uint32_t *)(RCC_BASE + 0x30UL))

#define GPIOB_MODER         (*(volatile uint32_t *)(GPIOB_BASE + 0x00UL))
#define GPIOB_OTYPER        (*(volatile uint32_t *)(GPIOB_BASE + 0x04UL))
#define GPIOB_OSPEEDR       (*(volatile uint32_t *)(GPIOB_BASE + 0x08UL))
#define GPIOB_PUPDR         (*(volatile uint32_t *)(GPIOB_BASE + 0x0CUL))
#define GPIOB_BSRR          (*(volatile uint32_t *)(GPIOB_BASE + 0x18UL))

#define SYST_CSR            (*(volatile uint32_t *)(SYSTICK_BASE + 0x00UL))
#define SYST_RVR            (*(volatile uint32_t *)(SYSTICK_BASE + 0x04UL))
#define SYST_CVR            (*(volatile uint32_t *)(SYSTICK_BASE + 0x08UL))

#define RCC_AHB1ENR_GPIOBEN (1UL << 1)

#define GPIO_PIN_8          (8U)
#define GPIO_MODE_OUTPUT    (1UL)

#define SYST_CSR_ENABLE     (1UL << 0)
#define SYST_CSR_CLKSOURCE  (1UL << 2)
#define SYST_CSR_COUNTFLAG  (1UL << 16)

static void gpio_init_for_d15(void)
{
    /* Enable the peripheral clock before accessing GPIOB registers. */
    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    (void)RCC_AHB1ENR;

    /* Configure PB8 as a standard push-pull output for the LED. */
    GPIOB_MODER &= ~(3UL << (GPIO_PIN_8 * 2U));
    GPIOB_MODER |= (GPIO_MODE_OUTPUT << (GPIO_PIN_8 * 2U));
    GPIOB_OTYPER &= ~(1UL << GPIO_PIN_8);
    GPIOB_OSPEEDR &= ~(3UL << (GPIO_PIN_8 * 2U));
    GPIOB_PUPDR &= ~(3UL << (GPIO_PIN_8 * 2U));
}

static void systick_init_1ms(void)
{
    /* Reset clock is HSI = 16 MHz, so 16000 ticks gives a 1 ms interval. */
    SYST_RVR = 16000UL - 1UL;
    SYST_CVR = 0UL;
    SYST_CSR = SYST_CSR_CLKSOURCE | SYST_CSR_ENABLE;
}

static void delay_ms(uint32_t ms)
{
    while (ms-- > 0UL)
    {
        /* COUNTFLAG is set each time SysTick reaches zero. */
        while ((SYST_CSR & SYST_CSR_COUNTFLAG) == 0UL)
        {
        }
    }
}

int main(void)
{
    gpio_init_for_d15();
    systick_init_1ms();

    for (;;)
    {
        /* Set PB8 high to turn the LED on. */
        GPIOB_BSRR = (1UL << GPIO_PIN_8);
        delay_ms(200U);

        /* Write to the upper half of BSRR to drive PB8 low. */
        GPIOB_BSRR = (1UL << (GPIO_PIN_8 + 16U));
        delay_ms(200U);
    }
}
