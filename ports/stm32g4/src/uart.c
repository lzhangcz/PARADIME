#include "paradime_stm32g4/uart.h"

#include "paradime/assert.h"

#include "registers.h"

static paradime_error_t stm32g4_uart_write(void *context, const paradime_octet_t *data,
                                           size_t length, size_t *written_count)
{
    (void)context;
    PARADIME_ASSERT((data != NULL) || (length == 0U));
    PARADIME_ASSERT(written_count != NULL);

    size_t count = 0U;
    while ((count < length) && ((STM32G4_LPUART1_ISR & STM32G4_LPUART_ISR_TXE) != 0U)) {
        STM32G4_LPUART1_TDR = (uint32_t)(data[count] & 0xFFU);
        count += 1U;
    }
    *written_count = count;
    return PARADIME_OK;
}

static paradime_error_t stm32g4_uart_read(void *context, paradime_octet_t *data, size_t capacity,
                                          size_t *read_count)
{
    (void)context;
    PARADIME_ASSERT((data != NULL) || (capacity == 0U));
    PARADIME_ASSERT(read_count != NULL);

    /* A receiver overrun means octets were lost while nobody was reading;
     * clear the flag so reception continues, and let the framing layer's
     * checksum catch the damage. */
    if ((STM32G4_LPUART1_ISR & STM32G4_LPUART_ISR_ORE) != 0U) {
        STM32G4_LPUART1_ICR = STM32G4_LPUART_ICR_ORECF;
    }

    size_t count = 0U;
    while ((count < capacity) && ((STM32G4_LPUART1_ISR & STM32G4_LPUART_ISR_RXNE) != 0U)) {
        data[count] = (paradime_octet_t)(STM32G4_LPUART1_RDR & 0xFFU);
        count += 1U;
    }
    *read_count = count;
    return PARADIME_OK;
}

static const paradime_uart_operations_t stm32g4_uart_operations = {
    &stm32g4_uart_write,
    &stm32g4_uart_read,
};

paradime_error_t paradime_stm32g4_uart_init_lpuart1(paradime_uart_t *uart, uint32_t baud)
{
    PARADIME_ASSERT(uart != NULL);

    if ((baud == 0U) || (((uint64_t)3U * baud) > STM32G4_RESET_CLOCK_HERTZ)) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    /* The low-power peripheral's baud register scales the clock by 256. */
    uint64_t baud_register = ((uint64_t)STM32G4_RESET_CLOCK_HERTZ * 256U + (baud / 2U)) / baud;
    if (baud_register > 0xFFFFFULL) {
        return PARADIME_ERROR_INVALID_ARGUMENT; /* slower than the register can express */
    }

    STM32G4_RCC_AHB2ENR |= STM32G4_RCC_AHB2ENR_GPIOAEN;
    STM32G4_RCC_APB1ENR2 |= STM32G4_RCC_APB1ENR2_LPUART1EN;
    /* Read the enable registers back: the reference manual requires a
     * delay after enabling a peripheral clock before touching the
     * peripheral, and the read-backs provide it. */
    (void)STM32G4_RCC_AHB2ENR;
    (void)STM32G4_RCC_APB1ENR2;

    /* PA2 and PA3 to alternate function 12 (LPUART1), mode 10. */
    uint32_t moder = STM32G4_GPIO_MODER(STM32G4_GPIOA_BASE);
    moder &= ~((3UL << (2U * 2U)) | (3UL << (3U * 2U)));
    moder |= (2UL << (2U * 2U)) | (2UL << (3U * 2U));
    STM32G4_GPIO_MODER(STM32G4_GPIOA_BASE) = moder;

    uint32_t alternate = STM32G4_GPIO_AFRL(STM32G4_GPIOA_BASE);
    alternate &= ~((0xFUL << (2U * 4U)) | (0xFUL << (3U * 4U)));
    alternate |= (12UL << (2U * 4U)) | (12UL << (3U * 4U));
    STM32G4_GPIO_AFRL(STM32G4_GPIOA_BASE) = alternate;

    STM32G4_LPUART1_BRR = (uint32_t)baud_register;

    STM32G4_LPUART1_CR1 = STM32G4_LPUART_CR1_UE | STM32G4_LPUART_CR1_TE | STM32G4_LPUART_CR1_RE;

    uart->context = NULL;
    uart->operations = &stm32g4_uart_operations;
    return PARADIME_OK;
}
