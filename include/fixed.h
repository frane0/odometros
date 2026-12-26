#ifndef ODOMETROS_FIXED_H
#define ODOMETROS_FIXED_H

#include <stdint.h>

/** Q16.16 fixed-point value. 1.0 is 65536. */
typedef int32_t q16_t;

/** Q16.16 representation of 1.0. */
#define Q16_ONE 65536

/**
 * @brief Convert a signed integer to Q16.16.
 *
 * @param value Integer value.
 * @return value << 16.
 */
q16_t q16_from_int(int32_t value);

/**
 * @brief Convert Q16.16 to a signed integer by truncating toward zero.
 *
 * @param value Fixed-point value.
 * @return Integer part of value.
 */
int32_t q16_to_int(q16_t value);

/**
 * @brief Multiply two Q16.16 values.
 *
 * @param a Left operand.
 * @param b Right operand.
 * @return (a * b) >> 16.
 */
q16_t q16_mul(q16_t a, q16_t b);

/**
 * @brief Divide two Q16.16 values.
 *
 * @param a Dividend.
 * @param b Divisor. Must not be zero.
 * @return (a << 16) / b.
 */
q16_t q16_div(q16_t a, q16_t b);

/**
 * @brief Wrap an angle into [-pi, pi].
 *
 * @param angle Angle in radians, Q16.16.
 * @return Wrapped angle.
 */
q16_t q16_wrap_pi(q16_t angle);

/**
 * @brief Sine of a Q16.16 angle in radians.
 *
 * @param angle Angle in radians.
 * @return sin(angle) in Q16.16.
 */
q16_t q16_sin(q16_t angle);

/**
 * @brief Cosine of a Q16.16 angle in radians.
 *
 * @param angle Angle in radians.
 * @return cos(angle) in Q16.16.
 */
q16_t q16_cos(q16_t angle);

#endif
