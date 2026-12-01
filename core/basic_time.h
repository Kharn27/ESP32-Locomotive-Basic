#ifndef BASIC_TIME_H
#define BASIC_TIME_H

#include <stddef.h>
#include <stdint.h>

/* B0 private API status, NOT an Amstrad BASIC error code. */
typedef enum {
    BASIC_TIME_OK = 0,
    BASIC_TIME_UNSUPPORTED,
    BASIC_TIME_INVALID
} BasicTimeStatus;

#define BASIC_TIME_REAL5_BYTES 5u

/* Encode ONE caller-sampled, nonnegative uint32_t tick value as a candidate
 * positive integral CPC REAL5. The caller owns the clock and its units.
 *
 * This is a C99 arithmetic model, NOT a universal CPC REAL5 codec and NOT
 * proof that the CPC TIME register has uint32_t wrap/reset semantics.
 * The input and full output-capacity spans must be disjoint, accessible
 * objects. No clock read, heap, global state, BASIC side effects or floats.
 *
 * On OK exactly five bytes are written; any trailing capacity is untouched.
 * On INVALID/UNSUPPORTED no caller memory is modified. INVALID includes
 * null arguments, capacity < 5 and overlapping/invalid span extents.
 * All uint32_t inputs are exactly representable in this bounded model, so
 * UNSUPPORTED is reserved for a future, explicitly narrower numeric model;
 * it is not emitted for any valid uint32_t sample by this B0 function.
 */
BasicTimeStatus basic_time_real5_from_ticks(const uint32_t *ticks,
                                              uint8_t *real5,
                                              size_t real5_capacity);

#endif
