#ifndef PARADIME_HARDWARE_UART_H
#define PARADIME_HARDWARE_UART_H

#include "paradime/assert.h"
#include "paradime/error.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Serial port, non-blocking on both sides. write transfers as many octets
 * as the transmit path accepts right now and reports how many through
 * written_count, which may be zero. read drains whatever has already
 * arrived and reports how many octets it took through read_count, which
 * may also be zero. PARADIME_ERROR_INPUT_OUTPUT is reserved for actual
 * hardware faults; it must never be returned merely because nothing was
 * available to send or receive. This maps directly onto FIFO fill-level
 * registers: the F28P65x SCI TXFFST/RXFFST fields, or the STM32 USART FIFO
 * and ISR status flags.
 */
typedef struct {
    paradime_error_t (*write)(void *context, const paradime_octet_t *data, size_t length,
                              size_t *written_count);
    paradime_error_t (*read)(void *context, paradime_octet_t *data, size_t capacity,
                             size_t *read_count);
} paradime_uart_operations_t;

typedef struct {
    void *context;
    const paradime_uart_operations_t *operations;
} paradime_uart_t;

static inline paradime_error_t paradime_uart_write(const paradime_uart_t *uart,
                                                   const paradime_octet_t *data, size_t length,
                                                   size_t *written_count)
{
    PARADIME_ASSERT(uart != NULL);
    PARADIME_ASSERT(uart->operations != NULL);

    return uart->operations->write(uart->context, data, length, written_count);
}

static inline paradime_error_t paradime_uart_read(const paradime_uart_t *uart,
                                                  paradime_octet_t *data, size_t capacity,
                                                  size_t *read_count)
{
    PARADIME_ASSERT(uart != NULL);
    PARADIME_ASSERT(uart->operations != NULL);

    return uart->operations->read(uart->context, data, capacity, read_count);
}

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_HARDWARE_UART_H */
