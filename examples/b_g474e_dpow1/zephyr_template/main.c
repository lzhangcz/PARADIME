/*
 * Zephyr template for the B-G474E-DPOW1.
 *
 * The same app as freertos_template/main.c. Two threads share the board's
 * console UART (the ST-LINK virtual COM port, 115200 baud, 8 data bits, no
 * parity, one stop bit):
 *   - the LED thread toggles the blue LED LD2 every 500 ms and, every tenth
 *     toggle, prints "blink <toggle count>".
 *   - the echo thread sends back whatever arrives.
 * A paradime mutex (backed by a Zephyr k_mutex) guards the UART
 * transmitter, so a heartbeat line never lands in the middle of an echoed
 * chunk, and the reverse.
 *
 * The big difference from the FreeRTOS template: this file never names a
 * pin, a port address or a peripheral. The LED and the UART come from the
 * device tree (the board's .dts plus app.overlay), and Zephyr's drivers
 * handle the hardware.
 *
 * Everything is allocated statically (CONSTITUTION.md rule 1).
 * K_THREAD_DEFINE reserves each thread's stack and control block at build
 * time; nothing comes from a heap.
 *
 * Side by side with freertos_template/main.c:
 *   FreeRTOS                          Zephyr
 *   xTaskCreateStatic + stack array   K_THREAD_DEFINE (stack included)
 *   vTaskStartScheduler()             the kernel is already running at main
 *   vTaskDelay(pdMS_TO_TICKS(500))    k_msleep(500)
 *   priority 2 above 1 (higher wins)  priority 5 above 6 (lower wins)
 *   LED and UART from paradime port   LED and UART from the device tree
 */
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include "paradime/assert.h"
#include "paradime_zephyr/mutex.h"

#define BLINK_PERIOD_MILLISECONDS 500
#define TOGGLES_PER_HEARTBEAT     10U
#define ECHO_CHUNK_CAPACITY       16U
#define HEARTBEAT_LINE_CAPACITY   24U

/*
 * Stack sizes are in bytes (FreeRTOS counts words). Zephyr reserves a bit
 * more than asked when the architecture needs alignment or guard space.
 */
#define LED_THREAD_STACK_SIZE  1024
#define ECHO_THREAD_STACK_SIZE 1024

/*
 * Lower number, higher priority (the opposite of FreeRTOS). Non-negative
 * priorities are preemptive; negative ones are cooperative. The echo thread
 * outranks the LED thread so incoming characters are picked up promptly.
 * https://docs.zephyrproject.org/latest/kernel/services/threads/index.html#thread-priorities
 */
#define LED_THREAD_PRIORITY  6
#define ECHO_THREAD_PRIORITY 5

/*
 * The LED, taken from the device tree. DT_ALIAS(heartbeat_led) is the node
 * that the "heartbeat-led" alias in app.overlay points to (the dash becomes
 * an underscore in C). GPIO_DT_SPEC_GET reads that node's "gpios" property
 * (port A, pin 15, active high) into a struct the GPIO API understands.
 * This is resolved at compile time: a missing alias is a build error.
 */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(heartbeat_led), gpios);

/*
 * The UART, taken from the device tree: whichever node /chosen names as
 * zephyr,console (USART3 on this board). DEVICE_DT_GET gives the driver
 * instance Zephyr created for that node at boot.
 */
static const struct device *const uart = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));

static paradime_mutex_t uart_mutex;

/*
 * Stop on any error. Calls paradime_assert_fail directly rather than going
 * through PARADIME_ASSERT, because PARADIME_ASSERT compiles to nothing when
 * PARADIME_ASSERT_ENABLED is 0, and the calls wrapped here must always run.
 */
static void require_ok(paradime_error_t result)
{
    if (result != PARADIME_OK) {
        paradime_assert_fail(__FILE__, __LINE__);
    }
}

/* Polling output: uart_poll_out waits until the transmitter takes each
 * character. Call with uart_mutex held. */
static void write_all(const unsigned char *data, size_t length)
{
    for (size_t index = 0U; index < length; ++index) {
        uart_poll_out(uart, data[index]);
    }
}

static void led_thread_entry(void *first, void *second, void *third)
{
    (void)first;
    (void)second;
    (void)third;
    uint32_t toggle_count = 0U;

    for (;;) {
        (void)gpio_pin_toggle_dt(&led);
        toggle_count += 1U;

        if ((toggle_count % TOGGLES_PER_HEARTBEAT) == 0U) {
            /* snprintk is Zephyr's small formatter: it writes into the
             * caller's buffer and never allocates. */
            char line[HEARTBEAT_LINE_CAPACITY];
            int length = snprintk(line, sizeof(line), "blink %u\r\n", (unsigned int)toggle_count);
            require_ok(paradime_mutex_lock(&uart_mutex));
            write_all((const unsigned char *)line, (size_t)length);
            require_ok(paradime_mutex_unlock(&uart_mutex));
        }

        /* Block for 500 ms; other threads run meanwhile. */
        k_msleep(BLINK_PERIOD_MILLISECONDS);
    }
}

static void echo_thread_entry(void *first, void *second, void *third)
{
    (void)first;
    (void)second;
    (void)third;

    for (;;) {
        unsigned char chunk[ECHO_CHUNK_CAPACITY];
        size_t received = 0U;
        /* uart_poll_in returns 0 with a character, -1 when none is waiting
         * (not an error). Take whatever is already there, up to a chunk. */
        while ((received < ECHO_CHUNK_CAPACITY) && (uart_poll_in(uart, &chunk[received]) == 0)) {
            received += 1U;
        }

        if (received == 0U) {
            /*
             * Nothing arrived. Polling, like the FreeRTOS template: sleep a
             * millisecond so lower-priority threads run. A fast burst (a
             * paste) can overrun the receiver while this thread sleeps;
             * Zephyr's interrupt-driven or asynchronous UART APIs would
             * remove that limit.
             */
            k_msleep(1);
            continue;
        }

        require_ok(paradime_mutex_lock(&uart_mutex));
        write_all(chunk, received);
        require_ok(paradime_mutex_unlock(&uart_mutex));
    }
}

/*
 * Each K_THREAD_DEFINE reserves, at build time, a stack of the given size
 * and a thread control block, and registers the thread with the kernel. The
 * last argument is the start delay in milliseconds; SYS_FOREVER_MS means
 * "do not start", so main() can finish setting up first and then start
 * them with k_thread_start(). With a delay of 0 they would start at boot,
 * before main() runs.
 * https://docs.zephyrproject.org/latest/kernel/services/threads/index.html
 */
K_THREAD_DEFINE(led_thread, LED_THREAD_STACK_SIZE, led_thread_entry, NULL, NULL, NULL,
                LED_THREAD_PRIORITY, 0, SYS_FOREVER_MS);
K_THREAD_DEFINE(echo_thread, ECHO_THREAD_STACK_SIZE, echo_thread_entry, NULL, NULL, NULL,
                ECHO_THREAD_PRIORITY, 0, SYS_FOREVER_MS);

/*
 * Unlike FreeRTOS, the kernel is already running when main() is called:
 * main() is itself a thread (priority CONFIG_MAIN_THREAD_PRIORITY, 0 by
 * default), started after every driver initialized. Returning from main()
 * just ends that thread; the others keep running.
 */
int main(void)
{
    static paradime_zephyr_mutex_t uart_mutex_storage;

    /* Drivers initialize at boot; these confirm they succeeded. */
    if (!gpio_is_ready_dt(&led) || !device_is_ready(uart)) {
        paradime_assert_fail(__FILE__, __LINE__);
    }
    if (gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE) != 0) {
        paradime_assert_fail(__FILE__, __LINE__);
    }
    require_ok(paradime_zephyr_mutex_init(&uart_mutex_storage, &uart_mutex));

    k_thread_start(led_thread);
    k_thread_start(echo_thread);
    return 0;
}
