#ifndef PARADIME_HARDWARE_FLASH_H
#define PARADIME_HARDWARE_FLASH_H

#include "paradime/assert.h"
#include "paradime/error.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * On-chip flash memory, bootloader-ready. All addresses and lengths are
 * denominated in octets, even on platforms whose smallest addressable
 * unit is a 16-bit word: the C2000 port maps two octets per word, which
 * is why the F28P65x datasheet expresses its flash sizes as "1K x 16"
 * rather than in octets directly. erase requires both address and length
 * to be aligned to erase_unit_octets, which is 2048 on both initial
 * target platforms. write requires alignment to write_unit_octets, which
 * is 8 on both initial target platforms (64-bit programming), and each
 * write unit may be programmed at most once per erase cycle; this is a
 * hard rule on the F28P65x and is treated here as the portable contract
 * for every port. Misaligned addresses or lengths return
 * PARADIME_ERROR_INVALID_ARGUMENT; failures reported by the underlying
 * hardware return PARADIME_ERROR_INPUT_OUTPUT. A flash instance describes
 * one contiguous writable region (for example an application slot); the
 * region queries return its base address and length in octets so callers
 * can validate that data fits before erasing.
 */
typedef struct {
    paradime_error_t (*erase)(void *context, uint32_t address, size_t length);
    paradime_error_t (*write)(void *context, uint32_t address, const paradime_octet_t *data,
                              size_t length);
    paradime_error_t (*read)(void *context, uint32_t address, paradime_octet_t *data,
                             size_t length);
    size_t (*erase_unit_octets)(void *context);
    size_t (*write_unit_octets)(void *context);
    uint32_t (*region_base_octets)(void *context);
    size_t (*region_length_octets)(void *context);
} paradime_flash_operations_t;

typedef struct {
    void *context;
    const paradime_flash_operations_t *operations;
} paradime_flash_t;

static inline paradime_error_t paradime_flash_erase(const paradime_flash_t *flash, uint32_t address,
                                                    size_t length)
{
    PARADIME_ASSERT(flash != NULL);
    PARADIME_ASSERT(flash->operations != NULL);

    return flash->operations->erase(flash->context, address, length);
}

static inline paradime_error_t paradime_flash_write(const paradime_flash_t *flash, uint32_t address,
                                                    const paradime_octet_t *data, size_t length)
{
    PARADIME_ASSERT(flash != NULL);
    PARADIME_ASSERT(flash->operations != NULL);

    return flash->operations->write(flash->context, address, data, length);
}

static inline paradime_error_t paradime_flash_read(const paradime_flash_t *flash, uint32_t address,
                                                   paradime_octet_t *data, size_t length)
{
    PARADIME_ASSERT(flash != NULL);
    PARADIME_ASSERT(flash->operations != NULL);

    return flash->operations->read(flash->context, address, data, length);
}

static inline size_t paradime_flash_erase_unit_octets(const paradime_flash_t *flash)
{
    PARADIME_ASSERT(flash != NULL);
    PARADIME_ASSERT(flash->operations != NULL);

    return flash->operations->erase_unit_octets(flash->context);
}

static inline size_t paradime_flash_write_unit_octets(const paradime_flash_t *flash)
{
    PARADIME_ASSERT(flash != NULL);
    PARADIME_ASSERT(flash->operations != NULL);

    return flash->operations->write_unit_octets(flash->context);
}

static inline uint32_t paradime_flash_region_base_octets(const paradime_flash_t *flash)
{
    PARADIME_ASSERT(flash != NULL);
    PARADIME_ASSERT(flash->operations != NULL);

    return flash->operations->region_base_octets(flash->context);
}

static inline size_t paradime_flash_region_length_octets(const paradime_flash_t *flash)
{
    PARADIME_ASSERT(flash != NULL);
    PARADIME_ASSERT(flash->operations != NULL);

    return flash->operations->region_length_octets(flash->context);
}

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_HARDWARE_FLASH_H */
