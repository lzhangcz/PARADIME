/*
 * FreeRTOS template for the B-G474E-DPOW1.
 *
 * Two tasks share the board's virtual COM port (USART3 through the
 * ST-LINK, 115200 baud, 8 data bits, no parity, one stop bit):
 *   - led_task toggles the blue LED LD2 every 500 ms and, every tenth
 *     toggle, prints "blink <toggle count>".
 *   - echo_task sends back whatever arrives.
 * A paradime mutex guards the UART transmitter, so a heartbeat line never
 * lands in the middle of an echoed chunk, and the reverse.
 *
 * Everything is allocated statically (CONSTITUTION.md rule 1): task stacks
 * and control blocks are arrays and structs in this file.
 *
 * Side by side with zephyr_template/main.c:
 *   FreeRTOS                          Zephyr
 *   xTaskCreateStatic + stack array   K_THREAD_DEFINE (stack included)
 *   vTaskStartScheduler()             the kernel is already running at main
 *   vTaskDelay(pdMS_TO_TICKS(500))    k_msleep(500)
 *   priority 2 above 1 (higher wins)  priority 5 above 6 (lower wins)
 *   LED and UART from paradime port   LED and UART from the device tree
 */
#include "FreeRTOS.h"
#include "task.h"

#include "paradime/assert.h"
#include "paradime_freertos/mutex.h"
#include "paradime_stm32g4/gpio.h"
#include "paradime_stm32g4/uart.h"

/*
 * LD2 (blue) is on PA15: board user manual UM2577, section 12.9 "Buttons
 * and LEDs function" (p. 31). The ST-LINK virtual COM port is wired to
 * PC10 (TX) and PC11 (RX) (UM2577 section 8.4, p. 16); the paradime port
 * drives those pins as USART3, their alternate function 7 in the
 * STM32G474RE datasheet's alternate-function table (p. 75).
 */
#define STM32G4_GPIOA_BASE_ADDRESS 0x48000000U
#define LED_PIN_INDEX              15U

#define UART_BAUD                  115200U
#define BLINK_PERIOD_MILLISECONDS  500U
#define TOGGLES_PER_HEARTBEAT      10U
#define ECHO_CHUNK_CAPACITY        16U
#define HEARTBEAT_LINE_CAPACITY    24U

/*
 * Stack depths are in words (4 bytes), not bytes. 256 words leaves plenty
 * of room for these small tasks; configCHECK_FOR_STACK_OVERFLOW catches it
 * if not.
 */
#define LED_TASK_STACK_DEPTH  256U
#define ECHO_TASK_STACK_DEPTH 256U

/*
 * Higher number, higher priority (the opposite of Zephyr). The echo task
 * outranks the LED task so incoming characters are picked up promptly.
 */
#define LED_TASK_PRIORITY  1U
#define ECHO_TASK_PRIORITY 2U

static paradime_gpio_t led;
static paradime_uart_t uart;
static paradime_mutex_t uart_mutex;

static StackType_t led_task_stack[LED_TASK_STACK_DEPTH];
static StaticTask_t led_task_control_block;
static StackType_t echo_task_stack[ECHO_TASK_STACK_DEPTH];
static StaticTask_t echo_task_control_block;
static StackType_t idle_task_stack[configMINIMAL_STACK_SIZE];
static StaticTask_t idle_task_control_block;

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

/* The paradime UART write is non-blocking: it sends what fits. Keep going
 * until every octet is out. Call with uart_mutex held. */
static void write_all(const paradime_octet_t *data, size_t length)
{
    size_t sent = 0U;
    while (sent < length) {
        size_t written = 0U;
        require_ok(paradime_uart_write(&uart, &data[sent], length - sent, &written));
        sent += written;
    }
}

/* Build "blink <count>\r\n" without the C library's printf family, which
 * can allocate (CONSTITUTION.md rule 1). Returns the line length. */
static size_t format_heartbeat(paradime_octet_t *line, uint32_t count)
{
    static const char prefix[] = "blink ";
    size_t length = 0U;
    for (size_t index = 0U; prefix[index] != '\0'; ++index) {
        line[length] = (paradime_octet_t)prefix[index];
        length += 1U;
    }

    paradime_octet_t digits[10];
    size_t digit_count = 0U;
    do {
        digits[digit_count] = (paradime_octet_t)('0' + (count % 10U));
        digit_count += 1U;
        count /= 10U;
    } while (count != 0U);
    while (digit_count > 0U) {
        digit_count -= 1U;
        line[length] = digits[digit_count];
        length += 1U;
    }

    line[length] = (paradime_octet_t)'\r';
    line[length + 1U] = (paradime_octet_t)'\n';
    return length + 2U;
}

static void led_task(void *parameters)
{
    (void)parameters;
    uint32_t toggle_count = 0U;

    for (;;) {
        paradime_gpio_toggle(&led);
        toggle_count += 1U;

        if ((toggle_count % TOGGLES_PER_HEARTBEAT) == 0U) {
            paradime_octet_t line[HEARTBEAT_LINE_CAPACITY];
            size_t length = format_heartbeat(line, toggle_count);
            require_ok(paradime_mutex_lock(&uart_mutex));
            write_all(line, length);
            require_ok(paradime_mutex_unlock(&uart_mutex));
        }

        /* Block for 500 ms; other tasks run meanwhile. pdMS_TO_TICKS turns
         * milliseconds into ticks using configTICK_RATE_HZ. */
        vTaskDelay(pdMS_TO_TICKS(BLINK_PERIOD_MILLISECONDS));
    }
}

static void echo_task(void *parameters)
{
    (void)parameters;

    for (;;) {
        paradime_octet_t chunk[ECHO_CHUNK_CAPACITY];
        size_t received = 0U;
        require_ok(paradime_uart_read(&uart, chunk, ECHO_CHUNK_CAPACITY, &received));

        if (received == 0U) {
            /*
             * Nothing arrived. The UART is polled, so sleep one tick to let
             * lower-priority tasks run. At 115200 baud an octet arrives
             * about every 87 microseconds, so a fast burst (a paste) can
             * overrun the single-octet receive register while this task
             * sleeps; the port clears the overrun and typing keeps working.
             * An interrupt-driven UART would remove this limit.
             */
            vTaskDelay(1U);
            continue;
        }

        require_ok(paradime_mutex_lock(&uart_mutex));
        write_all(chunk, received);
        require_ok(paradime_mutex_unlock(&uart_mutex));
    }
}

/*
 * With configSUPPORT_STATIC_ALLOCATION 1 the kernel asks the application
 * for the idle task's memory when the scheduler starts.
 */
void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   configSTACK_DEPTH_TYPE *puxIdleTaskStackSize)
{
    *ppxIdleTaskTCBBuffer = &idle_task_control_block;
    *ppxIdleTaskStackBuffer = idle_task_stack;
    *puxIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

/* Called by the kernel when configCHECK_FOR_STACK_OVERFLOW detects one. */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    paradime_assert_fail(__FILE__, __LINE__);
}

int main(void)
{
    static paradime_stm32g4_gpio_t led_pin;
    static paradime_freertos_mutex_t uart_mutex_storage;

    require_ok(paradime_stm32g4_uart_init_usart3(&uart, UART_BAUD));
    require_ok(paradime_stm32g4_gpio_init_output(&led_pin, &led, STM32G4_GPIOA_BASE_ADDRESS,
                                                 LED_PIN_INDEX));
    require_ok(paradime_freertos_mutex_init(&uart_mutex_storage, &uart_mutex));

    TaskHandle_t led_handle =
        xTaskCreateStatic(&led_task, "led", LED_TASK_STACK_DEPTH, NULL, LED_TASK_PRIORITY,
                          led_task_stack, &led_task_control_block);
    TaskHandle_t echo_handle =
        xTaskCreateStatic(&echo_task, "echo", ECHO_TASK_STACK_DEPTH, NULL, ECHO_TASK_PRIORITY,
                          echo_task_stack, &echo_task_control_block);
    if ((led_handle == NULL) || (echo_handle == NULL)) {
        paradime_assert_fail(__FILE__, __LINE__);
    }

    /* Starts the tasks and never returns while the kernel runs. */
    vTaskStartScheduler();

    paradime_assert_fail(__FILE__, __LINE__);
}
