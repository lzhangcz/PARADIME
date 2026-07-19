#include "paradime/utility/crc.h"

#include "paradime/assert.h"

uint16_t paradime_crc16_ccitt_update(uint16_t crc, const paradime_octet_t *data, size_t length)
{
    PARADIME_ASSERT((data != NULL) || (length == 0U));

    for (size_t index = 0U; index < length; ++index) {
        crc = (uint16_t)(crc ^ (uint16_t)((unsigned int)(data[index] & 0xFFU) << 8));
        for (unsigned int bit = 0U; bit < 8U; ++bit) {
            if ((crc & 0x8000U) != 0U) {
                crc = (uint16_t)((unsigned int)(crc << 1) ^ 0x1021U);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

uint16_t paradime_crc16_ccitt_compute(const paradime_octet_t *data, size_t length)
{
    return paradime_crc16_ccitt_update(PARADIME_CRC16_CCITT_INITIAL, data, length);
}

static const uint32_t crc32_reflected_polynomial = (uint32_t)0xEDB88320UL;

uint32_t paradime_crc32_update(uint32_t crc, const paradime_octet_t *data, size_t length)
{
    PARADIME_ASSERT((data != NULL) || (length == 0U));

    for (size_t index = 0U; index < length; ++index) {
        crc ^= (uint32_t)(data[index] & 0xFFU);
        for (unsigned int bit = 0U; bit < 8U; ++bit) {
            if ((crc & 1U) != 0U) {
                crc = (crc >> 1) ^ crc32_reflected_polynomial;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

uint32_t paradime_crc32_finish(uint32_t crc)
{
    return crc ^ PARADIME_CRC32_INITIAL;
}

uint32_t paradime_crc32_compute(const paradime_octet_t *data, size_t length)
{
    return paradime_crc32_finish(paradime_crc32_update(PARADIME_CRC32_INITIAL, data, length));
}
