#ifndef PARADIME_STM32G4_UART_H
#define PARADIME_STM32G4_UART_H

#include "paradime/error.h"
#include "paradime/hardware/uart.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * USART3 on pins PC10 (transmit) and PC11 (receive) — the B-G474E-DPOW1
 * Discovery kit's ST-LINK virtual COM port — behind the frozen uart
 * interface. Polled, non-blocking, 8 data bits, no parity, one stop bit.
 * The peripheral runs from the 16 MHz reset clock (PCLK1) with oversampling
 * by 16, so the baud rate must satisfy clock >= 16 x baud (115200 does,
 * comfortably).
 */
paradime_error_t paradime_stm32g4_uart_init_usart3(paradime_uart_t *uart, uint32_t baud);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_STM32G4_UART_H */
