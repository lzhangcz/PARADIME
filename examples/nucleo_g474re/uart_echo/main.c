/*
 * Echo firmware: whatever arrives on the board's virtual COM port
 * (115200, 8 data bits, no parity, one stop bit) is sent straight back.
 * Connect with any serial terminal and type.
 */
#include "paradime_stm32g4/uart.h"

#define ECHO_BAUD      115200U
#define CHUNK_CAPACITY 16U

int main(void)
{
    paradime_uart_t uart;
    if (paradime_stm32g4_uart_init_lpuart1(&uart, ECHO_BAUD) != PARADIME_OK) {
        return 1;
    }

    paradime_octet_t chunk[CHUNK_CAPACITY];
    for (;;) {
        size_t received = 0U;
        if (paradime_uart_read(&uart, chunk, CHUNK_CAPACITY, &received) != PARADIME_OK) {
            continue;
        }

        size_t sent = 0U;
        while (sent < received) {
            size_t written = 0U;
            if (paradime_uart_write(&uart, &chunk[sent], received - sent, &written) !=
                PARADIME_OK) {
                break;
            }
            sent += written;
        }
    }
}
