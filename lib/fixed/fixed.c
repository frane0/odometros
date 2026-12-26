#include "fixed.h"

/** pi in Q16.16. */
#define Q16_PI 205887
/** 2*pi in Q16.16. */
#define Q16_TWO_PI 411775
/** pi/2 in Q16.16. */
#define Q16_HALF_PI 102944

/**
 * Quarter-wave sine table. Index 0 is 0, index 64 is pi/2.
 * Values are Q16.16.
 */
static const q16_t sin_quarter[65] = {
    0, 1608, 3216, 4821, 6424, 8022, 9616, 11204,
    12785, 14359, 15924, 17479, 19024, 20557, 22078, 23586,
    25080, 26558, 28020, 29466, 30893, 32303, 33692, 35062,
    36410, 37736, 39040, 40320, 41576, 42806, 44011, 45190,
    46341, 47464, 48559, 49624, 50660, 51665, 52639, 53581,
    54491, 55368, 56212, 57022, 57798, 58538, 59244, 59914,
    60547, 61145, 61705, 62228, 62714, 63162, 63572, 63944,
    64277, 64571, 64827, 65043, 65220, 65358, 65457, 65516,
    65536
};

/**
 * @brief Convert a signed integer to Q16.16.
 *
 * @param value Integer value.
 * @return value << 16.
 */
q16_t q16_from_int(int32_t value)
{
    return value << 16;
}

/**
 * @brief Convert Q16.16 to a signed integer by truncating toward zero.
 *
 * @param value Fixed-point value.
 * @return Integer part of value.
 */
int32_t q16_to_int(q16_t value)
{
    return value / Q16_ONE;
}

/**
 * @brief Multiply two Q16.16 values.
 *
 * @param a Left operand.
 * @param b Right operand.
 * @return (a * b) >> 16.
 */
q16_t q16_mul(q16_t a, q16_t b)
{
    return (q16_t)(((int64_t)a * (int64_t)b) >> 16);
}

/**
 * @brief Divide two Q16.16 values.
 *
 * @param a Dividend.
 * @param b Divisor. Must not be zero.
 * @return (a << 16) / b.
 */
q16_t q16_div(q16_t a, q16_t b)
{
    return (q16_t)(((int64_t)a << 16) / (int64_t)b);
}

/**
 * @brief Wrap an angle into [-pi, pi].
 *
 * @param angle Angle in radians, Q16.16.
 * @return Wrapped angle.
 */
q16_t q16_wrap_pi(q16_t angle)
{
    while (angle > Q16_PI) {
        angle -= Q16_TWO_PI;
    }
    while (angle < -Q16_PI) {
        angle += Q16_TWO_PI;
    }
    return angle;
}

/**
 * @brief Look up sine for an angle in [0, pi/2].
 *
 * @param angle Angle in Q16.16, clamped by the caller to [0, pi/2].
 * @return sin(angle) in Q16.16.
 */
static q16_t sin_first_quadrant(q16_t angle)
{
    uint32_t index;
    uint32_t frac;
    q16_t a;
    q16_t b;

    if (angle >= Q16_HALF_PI) {
        return Q16_ONE;
    }
    index = ((uint32_t)angle * 64u) / (uint32_t)Q16_HALF_PI;
    frac = ((uint32_t)angle * 64u) % (uint32_t)Q16_HALF_PI;
    a = sin_quarter[index];
    b = sin_quarter[index + 1u];
    return a + (q16_t)(((int64_t)(b - a) * (int64_t)frac) / (int64_t)Q16_HALF_PI);
}

/**
 * @brief Sine of a Q16.16 angle in radians.
 *
 * @param angle Angle in radians.
 * @return sin(angle) in Q16.16.
 */
q16_t q16_sin(q16_t angle)
{
    q16_t wrapped = q16_wrap_pi(angle);
    int sign = 1;

    if (wrapped < 0) {
        wrapped = -wrapped;
        sign = -1;
    }
    if (wrapped > Q16_HALF_PI) {
        wrapped = Q16_PI - wrapped;
    }
    return (q16_t)(sign * sin_first_quadrant(wrapped));
}

/**
 * @brief Cosine of a Q16.16 angle in radians.
 *
 * @param angle Angle in radians.
 * @return cos(angle) in Q16.16.
 */
q16_t q16_cos(q16_t angle)
{
    return q16_sin(angle + Q16_HALF_PI);
}
