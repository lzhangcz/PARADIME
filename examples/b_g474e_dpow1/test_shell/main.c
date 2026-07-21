/*
 * Test-shell firmware: a framed command server over the board's virtual
 * COM port. The host test rig sends command frames (COBS plus a 16-bit
 * checksum, delimited by zero octets) and asserts on the responses. Every
 * command is a one-octet identifier followed by arguments; every response
 * repeats the identifier, adds a status octet, then any data.
 */
#include "paradime/communication/frame.h"
#include "paradime/utility/crc.h"
#include "paradime/utility/timer.h"
#include "paradime/version.h"
#include "paradime_stm32g4/gpio.h"
#include "paradime_stm32g4/tick.h"
#include "paradime_stm32g4/uart.h"

#define SHELL_BAUD             115200U
#define LED_PORT_BASE          0x48000000U /* port A */
#define LED_PIN_INDEX          15U         /* LD2, the blue user LED (PA15) */

#define COMMAND_PING           0x01U
#define COMMAND_VERSION        0x02U
#define COMMAND_GPIO_SET       0x03U
#define COMMAND_GPIO_GET       0x04U
#define COMMAND_ECHO           0x05U
#define COMMAND_TIMER_WAIT     0x06U
#define COMMAND_CRC32_COMPUTE  0x07U

#define STATUS_OK              0x00U
#define STATUS_UNKNOWN_COMMAND 0x01U
#define STATUS_BAD_ARGUMENTS   0x02U

#define PAYLOAD_CAPACITY       256U

static paradime_uart_t uart;
static paradime_tick_t tick;
static paradime_gpio_t led;

/*
 * Response staging. The largest admitted command is PAYLOAD_CAPACITY (256)
 * octets: one command octet plus up to 255 argument octets. Echo and ping
 * answer with the command octet, the status octet, and every argument octet
 * echoed back, so the largest response payload is 2 + 255 = 257 octets
 * (PAYLOAD_CAPACITY + 1). paradime_frame_encode appends a two-octet checksum
 * into this same buffer past the payload, so it must hold at least
 * PAYLOAD_CAPACITY + 1 + 2 = PAYLOAD_CAPACITY + 3 octets. encoded is sized
 * from the same 257-octet bound, since that is the largest payload_length
 * ever passed to paradime_frame_encode.
 */
static paradime_octet_t response[PAYLOAD_CAPACITY + 1U + 2U];
static paradime_octet_t encoded[PARADIME_FRAME_ENCODED_BOUND(PAYLOAD_CAPACITY + 1U)];

static void send_response(size_t payload_length)
{
    size_t encoded_length = 0U;
    if (paradime_frame_encode(response, payload_length, sizeof(response), encoded, sizeof(encoded),
                              &encoded_length) != PARADIME_OK) {
        return; /* nothing sensible to do; the host will time out */
    }
    size_t sent = 0U;
    while (sent < encoded_length) {
        size_t written = 0U;
        if (paradime_uart_write(&uart, &encoded[sent], encoded_length - sent, &written) !=
            PARADIME_OK) {
            return;
        }
        sent += written;
    }
}

static void handle_command(const paradime_octet_t *payload, size_t length)
{
    if ((length == 0U) || (length > PAYLOAD_CAPACITY)) {
        /* An empty command is not answerable, and a payload beyond the
         * staging capacity must never reach the copy loops below: the
         * decoder storage is sized by the encoded bound, so a legal frame
         * can decode to slightly more than PAYLOAD_CAPACITY octets. */
        return;
    }

    paradime_octet_t command = payload[0];
    const paradime_octet_t *arguments = &payload[1];
    size_t argument_length = length - 1U;

    response[0] = command;
    response[1] = STATUS_OK;
    size_t response_length = 2U;

    switch (command) {
    case COMMAND_PING:
        for (size_t index = 0U; index < argument_length; ++index) {
            response[response_length] = arguments[index];
            response_length += 1U;
        }
        break;

    case COMMAND_VERSION:
        response[response_length] = PARADIME_VERSION_MAJOR;
        response[response_length + 1U] = PARADIME_VERSION_MINOR;
        response[response_length + 2U] = PARADIME_VERSION_PATCH;
        response_length += 3U;
        break;

    case COMMAND_GPIO_SET:
        if (argument_length != 1U) {
            response[1] = STATUS_BAD_ARGUMENTS;
            break;
        }
        paradime_gpio_write(&led, arguments[0] != 0U);
        break;

    case COMMAND_GPIO_GET:
        response[response_length] = paradime_gpio_read(&led) ? 1U : 0U;
        response_length += 1U;
        break;

    case COMMAND_ECHO:
        for (size_t index = 0U; index < argument_length; ++index) {
            response[response_length] = arguments[index];
            response_length += 1U;
        }
        break;

    case COMMAND_TIMER_WAIT: {
        if (argument_length != 2U) {
            response[1] = STATUS_BAD_ARGUMENTS;
            break;
        }
        uint32_t wait_ticks =
            ((uint32_t)(arguments[0] & 0xFFU) << 8) | (uint32_t)(arguments[1] & 0xFFU);
        paradime_elapsed_timer_t stopwatch;
        (void)paradime_elapsed_timer_init(&stopwatch, &tick);
        paradime_countdown_timer_t countdown;
        (void)paradime_countdown_timer_init(&countdown, &tick);
        paradime_countdown_timer_start(&countdown, wait_ticks);
        while (!paradime_countdown_timer_is_expired(&countdown)) {
        }
        uint32_t elapsed = paradime_elapsed_timer_elapsed_ticks(&stopwatch);
        response[response_length] = (paradime_octet_t)((elapsed >> 24) & 0xFFU);
        response[response_length + 1U] = (paradime_octet_t)((elapsed >> 16) & 0xFFU);
        response[response_length + 2U] = (paradime_octet_t)((elapsed >> 8) & 0xFFU);
        response[response_length + 3U] = (paradime_octet_t)(elapsed & 0xFFU);
        response_length += 4U;
        break;
    }

    case COMMAND_CRC32_COMPUTE: {
        uint32_t checksum = paradime_crc32_compute(arguments, argument_length);
        response[response_length] = (paradime_octet_t)((checksum >> 24) & 0xFFU);
        response[response_length + 1U] = (paradime_octet_t)((checksum >> 16) & 0xFFU);
        response[response_length + 2U] = (paradime_octet_t)((checksum >> 8) & 0xFFU);
        response[response_length + 3U] = (paradime_octet_t)(checksum & 0xFFU);
        response_length += 4U;
        break;
    }

    default:
        response[1] = STATUS_UNKNOWN_COMMAND;
        break;
    }

    send_response(response_length);
}

int main(void)
{
    if (paradime_stm32g4_tick_init(&tick) != PARADIME_OK) {
        return 1;
    }
    if (paradime_stm32g4_uart_init_usart3(&uart, SHELL_BAUD) != PARADIME_OK) {
        return 1;
    }
    static paradime_stm32g4_gpio_t led_pin;
    if (paradime_stm32g4_gpio_init_output(&led_pin, &led, LED_PORT_BASE, LED_PIN_INDEX) !=
        PARADIME_OK) {
        return 1;
    }

    static paradime_octet_t decoder_storage[PARADIME_FRAME_ENCODED_BOUND(PAYLOAD_CAPACITY)];
    paradime_frame_decoder_t decoder;
    if (paradime_frame_decoder_init(&decoder, decoder_storage, sizeof(decoder_storage)) !=
        PARADIME_OK) {
        return 1;
    }

    for (;;) {
        paradime_octet_t chunk[16];
        size_t received = 0U;
        if (paradime_uart_read(&uart, chunk, sizeof(chunk) / sizeof(chunk[0]), &received) !=
            PARADIME_OK) {
            continue;
        }
        for (size_t index = 0U; index < received; ++index) {
            paradime_frame_event_t event = paradime_frame_decoder_feed(&decoder, chunk[index]);
            if (event == PARADIME_FRAME_READY) {
                handle_command(paradime_frame_decoder_payload(&decoder),
                               paradime_frame_decoder_payload_length(&decoder));
            }
            /* Checksum or framing errors are deliberately silent: the host
             * counts missing responses, and a resend is its decision. */
        }
    }
}
