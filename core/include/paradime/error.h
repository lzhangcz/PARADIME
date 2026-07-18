#ifndef PARADIME_ERROR_H
#define PARADIME_ERROR_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The one error enum for the whole library. Functions that can fail return
 * paradime_error_t; output values go through pointer parameters.
 */
typedef enum {
    PARADIME_OK = 0,
    PARADIME_ERROR_INVALID_ARGUMENT,
    PARADIME_ERROR_TIMEOUT,
    PARADIME_ERROR_BUSY,
    PARADIME_ERROR_FULL,
    PARADIME_ERROR_EMPTY,
    PARADIME_ERROR_INPUT_OUTPUT,
    PARADIME_ERROR_NOT_SUPPORTED,
    PARADIME_ERROR_CRC,
    PARADIME_ERROR_STATE
} paradime_error_t;

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_ERROR_H */
