#include "basic_time.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

/* A CPC byte is an octet. Both supported B0 platforms have uintptr_t,
 * which permits overlap checks without undefined comparisons of pointers
 * to unrelated C99 objects. Fail at compile time on unsupported ABIs. */
#if CHAR_BIT != 8 || !defined(UINTPTR_MAX)
#error "basic_time B0 requires 8-bit bytes and uintptr_t for span checks"
#endif

typedef char BasicTimeUint32IsFourOctets[(sizeof(uint32_t) == 4u) ? 1 : -1];

static int span_valid(uintptr_t start, size_t count)
{
    return count <= (size_t)(UINTPTR_MAX - start);
}

static int spans_overlap(uintptr_t first, size_t first_len,
                         uintptr_t second, size_t second_len)
{
    /* Both end additions have been prechecked against UINTPTR_MAX. */
    return first < second + second_len && second < first + first_len;
}

BasicTimeStatus basic_time_real5_from_ticks(const uint32_t *ticks,
                                              uint8_t *real5,
                                              size_t real5_capacity)
{
    uint32_t value, bits, mantissa;
    unsigned int highest = 0u;
    uint8_t bytes[BASIC_TIME_REAL5_BYTES];
    uintptr_t source, destination;

    if (ticks == NULL || real5 == NULL ||
        real5_capacity < BASIC_TIME_REAL5_BYTES)
        return BASIC_TIME_INVALID;

    source = (uintptr_t)(const void *)ticks;
    destination = (uintptr_t)(void *)real5;
    if (!span_valid(source, sizeof(*ticks)) ||
        !span_valid(destination, real5_capacity) ||
        spans_overlap(source, sizeof(*ticks), destination, real5_capacity))
        return BASIC_TIME_INVALID;

    /* Exactly one snapshot: no second clock read across preview/commit. */
    value = *ticks;
    if (value == UINT32_C(0)) {
        memset(bytes, 0, sizeof(bytes));
    } else {
        bits = value;
        while (bits > UINT32_C(1)) {
            bits >>= 1u;
            ++highest;
        }
        /* 0 <= highest <= 31. Unsigned arithmetic is exact, with no
         * overflow: value * 2^(31-highest) lies in [2^31, 2^32-1]. */
        mantissa = (uint32_t)((value << (31u - highest)) - UINT32_C(0x80000000));
        bytes[0] = (uint8_t)(mantissa & UINT32_C(0xff));
        bytes[1] = (uint8_t)((mantissa >> 8u) & UINT32_C(0xff));
        bytes[2] = (uint8_t)((mantissa >> 16u) & UINT32_C(0xff));
        bytes[3] = (uint8_t)((mantissa >> 24u) & UINT32_C(0x7f));
        bytes[4] = (uint8_t)(0x81u + highest);
    }

    memcpy(real5, bytes, sizeof(bytes));
    return BASIC_TIME_OK;
}
