extern "C" {
#include "paradime/hardware/adc.h"
#include "paradime/hardware/flash.h"
#include "paradime/hardware/gpio.h"
#include "paradime/hardware/pwm.h"
#include "paradime/hardware/uart.h"
}

#include <gtest/gtest.h>

#include <vector>

namespace
{

struct GpioRecorder {
    bool level = false;
    unsigned int toggles = 0U;
};

void gpioWrite(void *context, bool level)
{
    static_cast<GpioRecorder *>(context)->level = level;
}
bool gpioRead(void *context)
{
    return static_cast<GpioRecorder *>(context)->level;
}
void gpioToggle(void *context)
{
    static_cast<GpioRecorder *>(context)->toggles += 1U;
}

const paradime_gpio_operations_t kGpioOperations = {&gpioWrite, &gpioRead, &gpioToggle};

struct UartRecorder {
    std::vector<paradime_octet_t> written;
};

paradime_error_t uartWrite(void *context, const paradime_octet_t *data, size_t length,
                           size_t *written_count)
{
    auto *recorder = static_cast<UartRecorder *>(context);
    recorder->written.insert(recorder->written.end(), data, data + length);
    *written_count = length;
    return PARADIME_OK;
}

paradime_error_t uartRead(void *context, paradime_octet_t *data, size_t capacity,
                          size_t *read_count)
{
    (void)context;
    (void)data;
    (void)capacity;
    *read_count = 0U;
    return PARADIME_OK;
}

const paradime_uart_operations_t kUartOperations = {&uartWrite, &uartRead};

struct PwmRecorder {
    bool running = false;
    uint16_t duty = 0U;
};

paradime_error_t pwmStart(void *context)
{
    static_cast<PwmRecorder *>(context)->running = true;
    return PARADIME_OK;
}
paradime_error_t pwmStop(void *context)
{
    static_cast<PwmRecorder *>(context)->running = false;
    return PARADIME_OK;
}
paradime_error_t pwmSetDuty(void *context, uint16_t duty_normalized)
{
    static_cast<PwmRecorder *>(context)->duty = duty_normalized;
    return PARADIME_OK;
}

const paradime_pwm_operations_t kPwmOperations = {&pwmStart, &pwmStop, &pwmSetDuty};

paradime_error_t adcRead(void *context, uint16_t *counts)
{
    (void)context;
    *counts = 2048U;
    return PARADIME_OK;
}
uint16_t adcFullScale(void *context)
{
    (void)context;
    return 4095U;
}

const paradime_adc_operations_t kAdcOperations = {&adcRead, &adcFullScale};

struct FlashRecorder {
    uint32_t erased_address = 0U;
    size_t erased_length = 0U;
};

paradime_error_t flashErase(void *context, uint32_t address, size_t length)
{
    auto *recorder = static_cast<FlashRecorder *>(context);
    recorder->erased_address = address;
    recorder->erased_length = length;
    return PARADIME_OK;
}
paradime_error_t flashWrite(void *context, uint32_t address, const paradime_octet_t *data,
                            size_t length)
{
    (void)context;
    (void)address;
    (void)data;
    (void)length;
    return PARADIME_OK;
}
paradime_error_t flashRead(void *context, uint32_t address, paradime_octet_t *data, size_t length)
{
    (void)context;
    (void)address;
    (void)data;
    (void)length;
    return PARADIME_OK;
}
size_t flashEraseUnit(void *context)
{
    (void)context;
    return 2048U;
}
size_t flashWriteUnit(void *context)
{
    (void)context;
    return 8U;
}
uint32_t flashRegionBase(void *context)
{
    (void)context;
    return 0x8000U;
}
size_t flashRegionLength(void *context)
{
    (void)context;
    return 65536U;
}

const paradime_flash_operations_t kFlashOperations = {
    &flashErase,     &flashWrite,      &flashRead,        &flashEraseUnit,
    &flashWriteUnit, &flashRegionBase, &flashRegionLength};

} // namespace

TEST(HardwareInterfaceTest, GpioDispatchesThroughTheOperationsTable)
{
    GpioRecorder recorder;
    paradime_gpio_t gpio = {&recorder, &kGpioOperations};
    paradime_gpio_write(&gpio, true);
    EXPECT_TRUE(paradime_gpio_read(&gpio));
    paradime_gpio_toggle(&gpio);
    EXPECT_EQ(recorder.toggles, 1U);
}

TEST(HardwareInterfaceTest, UartDispatchesAndReportsCounts)
{
    UartRecorder recorder;
    paradime_uart_t uart = {&recorder, &kUartOperations};
    paradime_octet_t data[3] = {0x01, 0x02, 0x03};
    size_t written_count = 0U;
    ASSERT_EQ(paradime_uart_write(&uart, data, 3U, &written_count), PARADIME_OK);
    EXPECT_EQ(written_count, 3U);
    EXPECT_EQ(recorder.written.size(), 3U);
}

TEST(HardwareInterfaceTest, PwmDispatchesStartStopAndDuty)
{
    PwmRecorder recorder;
    paradime_pwm_t pwm = {&recorder, &kPwmOperations};
    ASSERT_EQ(paradime_pwm_start(&pwm), PARADIME_OK);
    ASSERT_EQ(paradime_pwm_set_duty(&pwm, 0x8000U), PARADIME_OK);
    ASSERT_EQ(paradime_pwm_stop(&pwm), PARADIME_OK);
    EXPECT_FALSE(recorder.running);
    EXPECT_EQ(recorder.duty, 0x8000U);
}

TEST(HardwareInterfaceTest, AdcDispatchesReadAndFullScale)
{
    paradime_adc_t adc = {nullptr, &kAdcOperations};
    uint16_t counts = 0U;
    ASSERT_EQ(paradime_adc_read(&adc, &counts), PARADIME_OK);
    EXPECT_EQ(counts, 2048U);
    EXPECT_EQ(paradime_adc_full_scale_counts(&adc), 4095U);
}

TEST(HardwareInterfaceTest, FlashDispatchesAndReportsGeometry)
{
    FlashRecorder recorder;
    paradime_flash_t flash = {&recorder, &kFlashOperations};
    ASSERT_EQ(paradime_flash_erase(&flash, 0x1000U, 2048U), PARADIME_OK);
    EXPECT_EQ(recorder.erased_address, 0x1000U);
    EXPECT_EQ(paradime_flash_erase_unit_octets(&flash), 2048U);
    EXPECT_EQ(paradime_flash_write_unit_octets(&flash), 8U);
    EXPECT_EQ(paradime_flash_region_base_octets(&flash), 0x8000U);
    EXPECT_EQ(paradime_flash_region_length_octets(&flash), 65536U);
}
