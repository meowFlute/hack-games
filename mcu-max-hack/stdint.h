/* For mcu-max alone: it wants types of 8 bits, which this machine does not have. They are
 * int, as that is what they are promoted to in expressions: with unsigned int it compiles,
 * but plays other moves. */
#ifndef MCU_MAX_HACK_STDINT_H
#define MCU_MAX_HACK_STDINT_H
#include_next <stdint.h>

typedef int int8_t;
typedef int uint8_t;
#define UINT8_MAX 255

#endif
