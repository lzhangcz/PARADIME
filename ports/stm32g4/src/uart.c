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
    while ((count < length) && ((STM32G4_USART3_ISR & STM32G4_USART_ISR_TXE) != 0U)) {
        STM32G4_USART3_TDR = (uint32_t)(data[count] & 0xFFU);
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
    if ((STM32G4_USART3_ISR & STM32G4_USART_ISR_ORE) != 0U) {
        STM32G4_USART3_ICR = STM32G4_USART_ICR_ORECF;
    }

    size_t count = 0U;
    while ((count < capacity) && ((STM32G4_USART3_ISR & STM32G4_USART_ISR_RXNE) != 0U)) {
        data[count] = (paradime_octet_t)(STM32G4_USART3_RDR & 0xFFU);
        count += 1U;
    }
    *read_count = count;
    return PARADIME_OK;
}

static const paradime_uart_operations_t stm32g4_uart_operations = {
    &stm32g4_uart_write,
    &stm32g4_uart_read,
};

paradime_error_t paradime_stm32g4_uart_init_usart3(paradime_uart_t *uart, uint32_t baud)
{
    PARADIME_ASSERT(uart != NULL);

    /* Oversampling by 16 (OVER8 = 0): the value written to BRR is the whole
     * divisor, USARTDIV = clock / baud, so the clock must be at least
     * 16 x baud and the divisor must fit sixteen bits (115200 does, easily). */
    if ((baud == 0U) || (((uint64_t)16U * baud) > STM32G4_RESET_CLOCK_HERTZ)) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    uint64_t baud_register = ((uint64_t)STM32G4_RESET_CLOCK_HERTZ + (baud / 2U)) / baud;
    if ((baud_register < 16U) || (baud_register > 0xFFFFU)) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    STM32G4_RCC_AHB2ENR |= STM32G4_RCC_AHB2ENR_GPIOCEN;
    STM32G4_RCC_APB1ENR1 |= STM32G4_RCC_APB1ENR1_USART3EN;
    /* Read the enable registers back: the reference manual requires a
     * delay after enabling a peripheral clock before touching the
     * peripheral, and the read-backs provide it. */
    (void)STM32G4_RCC_AHB2ENR;
    (void)STM32G4_RCC_APB1ENR1;

    /* PC10 (transmit) and PC11 (receive) to alternate function 7 (USART3),
     * mode 10. Both pins live in the high alternate-function register, whose
     * nibble for pin N sits at bit (N - 8) x 4. */
    uint32_t moder = STM32G4_GPIO_MODER(STM32G4_GPIOC_BASE);
    moder &= ~((3UL << (10U * 2U)) | (3UL << (11U * 2U)));
    moder |= (2UL << (10U * 2U)) | (2UL << (11U * 2U));
    STM32G4_GPIO_MODER(STM32G4_GPIOC_BASE) = moder;

    uint32_t alternate = STM32G4_GPIO_AFRH(STM32G4_GPIOC_BASE);
    alternate &= ~((0xFUL << ((10U - 8U) * 4U)) | (0xFUL << ((11U - 8U) * 4U)));
    alternate |= (7UL << ((10U - 8U) * 4U)) | (7UL << ((11U - 8U) * 4U));
    STM32G4_GPIO_AFRH(STM32G4_GPIOC_BASE) = alternate;

    STM32G4_USART3_BRR = (uint32_t)baud_register;

    STM32G4_USART3_CR1 = STM32G4_USART_CR1_UE | STM32G4_USART_CR1_TE | STM32G4_USART_CR1_RE;

    uart->context = NULL;
    uart->operations = &stm32g4_uart_operations;
    return PARADIME_OK;
}
