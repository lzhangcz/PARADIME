#ifndef PARADIME_STM32G4_UART_H
#define PARADIME_STM32G4_UART_H

#include "paradime/error.h"
#include "paradime/hardware/uart.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * LPUART1 on pins PA2 (transmit) and PA3 (receive) — the Nucleo board's
 * ST-LINK virtual COM port — behind the frozen uart interface. Polled,
 * non-blocking, 8 data bits, no parity, one stop bit. The peripheral runs
 * from the 16 MHz reset clock; the baud rate must satisfy the LPUART
 * constraint clock >= 3 x baud (115200 does, comfortably).
 */
paradime_error_t paradime_stm32g4_uart_init_lpuart1(paradime_uart_t *uart, uint32_t baud);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_STM32G4_UART_H */
