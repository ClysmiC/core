DEBUG_OPTIMIZE_ON

//
// TODO - Convert all of these to platform-efficient intrinsic versions instead of using <math.h>
//

#include <math.h>

#include <immintrin.h>

TODO_MATH_CONSTEXPR f32
abs_of(f32 value)
{
#if CRT_DISABLED
    f32 result = (value < 0) ? -value : value;
#else
    f32 result = fabsf(value);
#endif

    return result;
}

TODO_MATH_CONSTEXPR f64
abs_of(f64 value)
{
#if CRT_DISABLED
    f64 result = (value < 0) ? -value : value;
#else
    f64 result = fabs(value);
#endif

    return result;
}

TODO_MATH_CONSTEXPR i32
abs_of(i32 value)
{
#if CRT_DISABLED
    i32 result = (value < 0) ? -value : value;
#else
    i32 result = abs(value);
#endif

    return result;
}

TODO_MATH_CONSTEXPR i64
abs_of(i64 value)
{
#if CRT_DISABLED
    i64 result = (value < 0) ? -value : value;
#else
    i64 result = llabs(value);
#endif

    return result;
}

template <typename T>
constexpr T
sign_of(T value)
{
    // TODO - decide if I prefer template or overloads for abs_of and sign_of and be
    //  consistent.
    // Templates
    //  +would let me use them on fixed math values
    //  -would let me use them on unsigned ints, which makes no sense
    T result = (value >= T(0)) ? T(1) : T(-1);
    return result;
}

TODO_MATH_CONSTEXPR f32
sqrt(f32 value)
{
    // @SSE
    f32 result = _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(value)));
    return result;
}

function f32
f32_round(f32 value)
{
    // @SSE 4.1
    f32 result = _mm_cvtss_f32(
                    _mm_round_ss(
                        _mm_setzero_ps(),
                        _mm_set_ss(value),
                        _MM_FROUND_TO_NEAREST_INT));
    return result;
}

function i32
i32_from_f32_round(f32 value)
{
    // @SSE 4.1
    i32 result = _mm_cvtss_si32(
                    _mm_round_ss(
                        _mm_setzero_ps(),
                        _mm_set_ss(value),
                        _MM_FROUND_TO_NEAREST_INT));
    return result;
}

function f32
f32_floor(f32 value)
{
    // @SSE 4.1
    f32 result = _mm_cvtss_f32(
                    _mm_floor_ss(
                        _mm_setzero_ps(),
                        _mm_set_ss(value)));
    return result;
}

function i32
i32_from_f32_floor(f32 value)
{
    // @SSE 4.1
    i32 result = _mm_cvtss_si32(
                    _mm_floor_ss(
                        _mm_setzero_ps(),
                        _mm_set_ss(value)));
    return result;
}

function f32
f32_ceil(f32 value)
{
    // @SSE 4.1
    f32 result = _mm_cvtss_f32(
                    _mm_ceil_ss(
                        _mm_setzero_ps(),
                        _mm_set_ss(value)));
    return result;
}

function i32
i32_from_f32_ceil(f32 value)
{
    // @SSE 4.1
    i32 result = _mm_cvtss_si32(
                    _mm_ceil_ss(
                        _mm_setzero_ps(),
                        _mm_set_ss(value)));
    return result;
}

#if !CRT_DISABLED
function f32
f32_sin(f32 radians)
{
    return sinf(radians);
}

function f32
f32_cos(f32 radians)
{
    return cosf(radians);
}

function f32
f32_tan(f32 radians)
{
    return tanf(radians);
}

function f32
f32_asin(f32 val)
{
    return asinf(val);
}

function f32
f32_acos(f32 val)
{
    return acosf(val);
}

function f32
f32_atan2(f32 y, f32 x)
{
    return atan2f(y, x);
}
#endif

// Credit: Hacker's Delight, Chapter 3 Section 2 - Rounding Up/Down to the Next Power of 2
// https://github.com/hcs0/Hackers-Delight/blob/master/clp2.c.txt
inline u32
u32_ceil_power_of_2(u32 x)
{
    x--;
    x |= (x >> 1);
    x |= (x >> 2);
    x |= (x >> 4);
    x |= (x >> 8);
    x |= (x >> 16);
    x++;
    return x;
}

inline u64
u64_ceil_power_of_2(u64 x)
{
    x--;
    x |= (x >> 1);
    x |= (x >> 2);
    x |= (x >> 4);
    x |= (x >> 8);
    x |= (x >> 16);
    x |= (x >> 32);
    x++;
    return x;
}

// https://github.com/hcs0/Hackers-Delight/blob/master/flp2.c.txt
inline u32
u32_floor_power_of_2(u32 x)
{
   x |= (x >> 1);
   x |= (x >> 2);
   x |= (x >> 4);
   x |= (x >> 8);
   x |= (x >> 16);
   x -= (x >> 1);
   return x;
}

inline u64
u64_floor_power_of_2(u64 x)
{
   x |= (x >> 1);
   x |= (x >> 2);
   x |= (x >> 4);
   x |= (x >> 8);
   x |= (x >> 16);
   x |= (x >> 32);
   x -= (x >> 1);
   return x;
}

#if COMPILER_MSVC
#pragma intrinsic(_BitScanReverse)
#pragma intrinsic(_BitScanReverse64)
#endif

inline bool
bitscan_msb_index(u32 value, int* out)
{
#if COMPILER_MSVC
    unsigned long result;
    if (_BitScanReverse(&result, value))
    {
        *out = (int)result;
        return true;
    }

    return false;
#else
    ASSERT_TODO;
    return false;
#endif
}

inline bool
bitscan_msb_index(u64 value, int* out)
{
#if COMPILER_MSVC
    unsigned long result;
    if (_BitScanReverse64(&result, value))
    {
        *out = (int)result;
        return true;
    }

    return false;
#else
    ASSERT_TODO;
    return false;
#endif
}

DEBUG_OPTIMIZE_OFF
