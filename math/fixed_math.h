namespace fxp
{

struct fix32
{
    static i32 constexpr DBITS = 10;
    static i32 constexpr D = (1 << DBITS);
    i32 n;

    // --- Implicitly convert from...

    constexpr fix32() = default;
    constexpr fix32(i8 v)   : n((i32)(v * D)) {}
    constexpr fix32(i16 v)  : n((i32)(v * D)) {}
    constexpr fix32(i32 v)  : n((i32)(v * D)) {}
    constexpr fix32(i64 v)  : n((i32)(v * D)) {}
    constexpr fix32(u8 v)   : n((i32)(v * D)) {}
    constexpr fix32(u16 v)  : n((i32)(v * D)) {}
    constexpr fix32(u32 v)  : n((i32)(v * D)) {}
    constexpr fix32(u64 v)  : n((i32)(v * D)) {}

    CONST_FN fix32(f32 v)   : n((i32)(v * D)) {}
    CONST_FN fix32(f64 v)   : n((i32)(v * D)) {}

    // --- Explicitly convert to...

    explicit constexpr operator i8()  const { return i8 (n / D); }
    explicit constexpr operator i16() const { return i16(n / D); }
    explicit constexpr operator i32() const { return i32(n / D); }
    explicit constexpr operator i64() const { return i64(n / D); }
    explicit constexpr operator u8()  const { return u8 (n / D); }
    explicit constexpr operator u16() const { return u16(n / D); }
    explicit constexpr operator u32() const { return u32(n / D); }
    explicit constexpr operator u64() const { return u64(n / D); }
    explicit constexpr operator f32() const { return f32(n / (f32)D); }
    explicit constexpr operator f64() const { return f64(n / (f64)D); }
};

struct fix64
{
    static i32 constexpr DBITS = 2 * fix32::DBITS;
    static i32 constexpr D = (1 << DBITS);
    i64 n;

    // --- Implicitly convert from...

    constexpr fix64() = default;
    constexpr fix64(fix32 const& v) : n((i64)(v.n * (1 << (DBITS - fix32::DBITS)))) {}
    constexpr fix64(i8 v)   : n((i64)(v * D)) {}
    constexpr fix64(i16 v)  : n((i64)(v * D)) {}
    constexpr fix64(i32 v)  : n((i64)(v * D)) {}
    constexpr fix64(i64 v)  : n((i64)(v * D)) {}
    constexpr fix64(u8 v)   : n((i64)(v * D)) {}
    constexpr fix64(u16 v)  : n((i64)(v * D)) {}
    constexpr fix64(u32 v)  : n((i64)(v * D)) {}
    constexpr fix64(u64 v)  : n((i64)(v * D)) {}

    CONST_FN fix64(f32 v)   : n((i64)(v * D)) {}
    CONST_FN fix64(f64 v)   : n((i64)(v * D)) {}

    // --- Explicitly convert to...
    explicit constexpr operator i8()  const { return i8 (n / D); }
    explicit constexpr operator i16() const { return i16(n / D); }
    explicit constexpr operator i32() const { return i32(n / D); }
    explicit constexpr operator i64() const { return i64(n / D); }
    explicit constexpr operator u8()  const { return u8 (n / D); }
    explicit constexpr operator u16() const { return u16(n / D); }
    explicit constexpr operator u32() const { return u32(n / D); }
    explicit constexpr operator u64() const { return u64(n / D); }
    explicit constexpr operator f32() const { return f32(n / (f32)D); }
    explicit constexpr operator f64() const { return f64(n / (f64)D); }
    explicit constexpr operator fix32() const
    {
        fix32 result;
        result.n = (i32)(n >> (DBITS - fix32::DBITS));
        return result;
    }
};

// --- fix32 math operations

function fix32 constexpr
operator-(fix32 v)
{
    fix32 result;
    result.n = -v.n;
    return result;
}

function fix32 constexpr
operator+(fix32 v0, fix32 v1)
{
    fix32 result;
    result.n = v0.n + v1.n;
    return result;
}

function fix32 constexpr&
operator+=(fix32& v0, fix32 v1)
{
    v0 = v0 + v1;
    return v0;
}

function fix32 constexpr
operator-(fix32 v0, fix32 v1)
{
    fix32 result;
    result.n = v0.n - v1.n;
    return result;
}

function fix32 constexpr&
operator-=(fix32& v0, fix32 v1)
{
    v0 = v0 - v1;
    return v0;
}

function fix64 constexpr
operator*(fix32 v0, fix32 v1)
{
    fix64 result;
    result.n = (i64)v0.n * (i64)v1.n;
    return result;
}

function fix32 constexpr
operator/(fix32 v0, fix32 v1)
{
    fix32 result;
    result.n = (i32)(((1 << fix32::DBITS) * (i64)v0.n) / v1.n);
    return result;
}

function fix32 constexpr&
operator/=(fix32& v0, fix32 v1)
{
    v0 = v0 / v1;
    return v0;
}

bool constexpr
operator==(fix32 v0, fix32 v1)
{
    bool result = (v0.n == v1.n);
    return result;
}

bool constexpr
operator!=(fix32 v0, fix32 v1)
{
    bool result = (v0.n != v1.n);
    return result;
}

bool constexpr
operator>(fix32 v0, fix32 v1)
{
    bool result = (v0.n > v1.n);
    return result;
}

bool constexpr
operator>=(fix32 v0, fix32 v1)
{
    bool result = (v0.n >= v1.n);
    return result;
}

bool constexpr
operator<(fix32 v0, fix32 v1)
{
    bool result = (v0.n < v1.n);
    return result;
}

bool constexpr
operator<=(fix32 v0, fix32 v1)
{
    bool result = (v0.n <= v1.n);
    return result;
}


// --- fix64 math operations

function fix64 constexpr
operator-(fix64 v)
{
    fix64 result;
    result.n = -v.n;
    return result;
}

function fix64 constexpr
operator+(fix64 v0, fix64 v1)
{
    fix64 result;
    result.n = v0.n + v1.n;
    return result;
}

function fix64 constexpr&
operator+=(fix64& v0, fix64 v1)
{
    v0 = v0 + v1;
    return v0;
}

function fix64 constexpr
operator-(fix64 v0, fix64 v1)
{
    fix64 result;
    result.n = v0.n - v1.n;
    return result;
}

function fix64 constexpr&
operator-=(fix64& v0, fix64 v1)
{
    v0 = v0 - v1;
    return v0;
}

function fix64 constexpr
operator*(fix64 v0, fix64 v1)
{
    fix64 result;
    i64 n = v0.n * v1.n;
    n /= (1 << fix64::DBITS);
    result.n = n;
    return result;
}

function fix64 constexpr&
operator*=(fix64& v0, fix64 v1)
{
    v0 = v0 * v1;
    return v0;
}

function fix64 constexpr
operator/(fix64 v0, fix64 v1)
{
    fix64 result;
    result.n = (((1 << fix64::DBITS) * v0.n) / v1.n);
    return result;
}

function fix64 constexpr&
operator/=(fix64& v0, fix64 v1)
{
    v0 = v0 / v1;
    return v0;
}

bool constexpr
operator==(fix64 v0, fix64 v1)
{
    bool result = (v0.n == v1.n);
    return result;
}

bool constexpr
operator!=(fix64 v0, fix64 v1)
{
    bool result = (v0.n != v1.n);
    return result;
}

bool constexpr
operator>(fix64 v0, fix64 v1)
{
    bool result = (v0.n > v1.n);
    return result;
}

bool constexpr
operator>=(fix64 v0, fix64 v1)
{
    bool result = (v0.n >= v1.n);
    return result;
}

bool constexpr
operator<(fix64 v0, fix64 v1)
{
    bool result = (v0.n < v1.n);
    return result;
}

bool constexpr
operator<=(fix64 v0, fix64 v1)
{
    bool result = (v0.n <= v1.n);
    return result;
}

using Vec2x = Vec<fix32, 2>;

// Exact, deterministic length for the fixed-point 2D vector.
//
// v.x.n is x scaled by 2^10, so v.x.n*v.x.n is x*x scaled by 2^20, and the
// sum is (x*x + y*y) scaled by 2^20. sqrt of that is length scaled by 2^10 -
// which IS the fix32.n representation, so no rescale is needed.
//
// The i64 -> double conversion is exact while x*x + y*y < 2^33 (components
// under ~92000 units); past that it stays deterministic but rounds. IEEE
// sqrt is the one FP op mandated correctly-rounded, so this is bit-identical
// across hardware. Unaffected by CRT_DISABLED, since it touches no <math.h>.
function fix32
vec_length(Vec2x v)
{
    i64 len_sq = (i64)v.x.n * v.x.n + (i64)v.y.n * v.y.n;
    __m128d r  = _mm_sqrt_sd(_mm_setzero_pd(),
                             _mm_cvtsi64_sd(_mm_setzero_pd(), len_sq));
    fix32 result;
    // Truncate-of-(+0.5) rounds to nearest without depending on the MXCSR
    // rounding mode the way _mm_cvtsd_si32 would.
    result.n = _mm_cvttsd_si32(_mm_add_sd(r, _mm_set_sd(0.5)));
    return result;
}

function Vec2x
vec_normalize(Vec2x v)
{
    fix32 length = vec_length(v);
    Vec2x result =  v / length;
    return result;
}

function Vec2x
vec_normalize_safe0(Vec2x v)
{
    Vec2x result = {};
    fix32 length = vec_length(v);
    if (length <= 0)
        return result;

    result =  v / length;
    return result;
}

// TODO - vec_scale_to / vec_scale_past deliver a directional boundary
// guarantee (the result lands strictly inside / outside radius r), which is
// what collision resolution depends on - the binary search is how that is
// made exact. A caller that only wants a plain rescale does not need the
// search: consider adding a fast vec_scale(v, r) = v * (r / vec_length(v)) -
// one hardware sqrt vs ~31 iterations (compute the ratio in fix64 so a
// far-from-1 ratio keeps its precision).
function Vec2x
vec_scale_to_sq(Vec2x const& v, fix64 r_sq)
{
    fix64 length_sq = vec_length_sq(v);
    if (length_sq == 0)
        return {};

    Vec2x lo = {};
    Vec2x hi = v;

    while (length_sq < r_sq)
    {
        lo = hi;
        hi = hi + hi;
        length_sq *= 4;
    }

    while (true)
    {
        Vec2x mid = lo + (hi - lo) / 2;
        if (mid == lo) break;

        if (vec_length_sq(mid) < r_sq)
        {
            lo = mid;
        }
        else
        {
            hi = mid;
        }
    }

    return lo;
}

function Vec2x
vec_scale_to(Vec2x const& v, fix32 r)
{
    return vec_scale_to_sq(v, r * r);
}

function Vec2x
vec_scale_past_sq(Vec2x const& v, fix64 r_sq)
{
    fix64 length_sq = vec_length_sq(v);
    if (length_sq == 0)
        return {};

    Vec2x lo = {};
    Vec2x hi = v;

    while (length_sq < r_sq)
    {
        lo = hi;
        hi = hi + hi;
        length_sq *= 4;
    }

    while (true)
    {
        Vec2x mid = lo + (hi - lo) / 2;
        if (mid == lo) break;

        if (vec_length_sq(mid) < r_sq)
        {
            lo = mid;
        }
        else
        {
            hi = mid;
        }
    }

    return hi;
}

function Vec2x
vec_scale_past(Vec2x const& v, fix32 r)
{
    return vec_scale_past_sq(v, r * r);
}


// Fixed point.
//  Domain (in Tau) can be interpreted 2 ways:
//   as u32: [0, 1)
//   as i32: [-0.5, 0.5)
// Positive Direction = CCW rotation in Y-up screen space
enum class anglex : u32
{
    _0 = 0,
    _45 = 0x20000000,
    _90 = 0x40000000,
    _135 = 0x60000000,
    _180 = 0x80000000,
    _225 = 0xA0000000,
    _270 = 0xC0000000,
    _315 = 0xE0000000,

    // 360 wraps around
    _360 = _0,
};
DefineIdOps(anglex, u32);
DefineFlagOps(anglex, u32);


inline anglex
anglex_clamp_to_target(anglex input, anglex target, anglex half_range)
{
    half_range = min(half_range, anglex::_180);

    i32 delta = (i32)(input - target);
    anglex result = target + clamp(delta, (i32)(-half_range), (i32)half_range);
    return result;
}

// CORDIC rotation
// https://github.com/francisrstokes/githublog/blob/main/2024/5/10/cordic.md
function Vec2x
vec_rotate(Vec2x v, anglex a)
{
    // CORDIC is an iterative algorithm for rotating around an angle in the domain [0, pi/2).
    //  It converges on the correct answer by rotating the vector by successively smaller angles,
    //  and choosing to rotate CW or CCW on each iteration.

    // Each iteration:
    // [x'] = [ cos(theta)  -sin(theta) ]   [x]
    // [y'] = [ sin(theta)  cos(theta)  ]   [y]

    // x' = x * cos(theta) - y * sin(theta)
    // y' = x * sin(theta) + y * cos(theta)

    // Replace sin(theta) with cos(theta) * tan(theta), then factor out the cos(theta)
    // x' = cos(theta) * (x - y * tan(theta))
    // y' = cos(theta) * (x * tan(theta) + y)

    // Precalculate the product of the cosine of all iterations' thetas in 1.1.62 space and apply that term up front
    i64 constexpr cosine_product = (int64_t)(0.6072529350088812561694 * (1ll << 32));
    i64 x = v.x.n * cosine_product;
    i64 y = v.y.n * cosine_product;

    // Now that the inputs are pre-scaled by cosine_product, the iteration becomes
    // x' = x - y * tan(theta)
    // y' = y + x * tan(theta)

    // We pick our theta each iteration such that tan(theta_i) = 2**-i, so multiplying by tan(theta_i) is just a bitshift.
    // x' = x - y * (2**-i)
    // y' = y + x * (2**-i)

    // Thus, theta_table[i] is defined to be atan(2**-i) in 1.1.62 space
    // I.e., Each entry is the chosen theta we can rotate by so that multiplying by tan(theta) is just a bit shift.
    i64 constexpr theta_table[32] = {
        1152921504606846976ll,
        680609306067436544ll,
        359615265290440512ll,
        182546323762760992ll,
        91627395746647424ll,
        45858365146018112ll,
        22934778241356568ll,
        11468088963375448ll,
        5734131974037916ll,
        2867076923938204ll,
        1433539829095742ll,
        716770085439068ll,
        358385064080945ll,
        179192534710649ll,
        89596267689097ll,
        44798133886270ll,
        22399066948350ll,
        11199533474827ll,
        5599766737495ll,
        2799883368758ll,
        1399941684380ll,
        699970842190ll,
        349985421095ll,
        174992710548ll,
        87496355274ll,
        43748177637ll,
        21874088818ll,
        10937044409ll,
        5468522205ll,
        2734261102ll,
        1367130551ll,
        683565276ll,
#if 0
        // Calculated using this snippet
        for (int i = 0; i < 32; i++)
        {
            f64 tan_theta = pow(2, -i);
            f64 theta = atan(tan_theta);
            theta /= 6.283185307179586476925;
            i64 value = (i64)(theta * double(1ull << 63) + 0.5);
        }
#endif
    };

    // int constexpr iter_count = 16;   // lower precision, but maybe good enough?
    int constexpr iter_count = 32;
    STATIC_ASSERT(ARRAY_LEN(theta_table) == iter_count);

    // normalize the angle to [anglex::_0, anglex::_90) shifted into 1.1.62 space
    u32 quadrant = (u32)(a & anglex::_270);
    i64 angle = (i64)(a & ~anglex::_270) << 31;
    STATIC_ASSERT(sizeof(anglex) == sizeof(i32));

    for (int i = 0; i < iter_count; i++)
    {
        // 0 (for positive) or -1 (for negative)
        i64 zero_or_minus_one = angle >> 63;

        // Negate result of this iteration if angle is negative
        i64 dx = (y ^ zero_or_minus_one) - zero_or_minus_one;
        i64 dy = (x ^ zero_or_minus_one) - zero_or_minus_one;

        // Multiply by tan(theta_i)
        x -= (dx >> i);
        y += (dy >> i);

        // TODO - verify that compiler unrolls this loop and uses a constant instead of the lookup table...
        //  or manually force it, possibly using templates =/
        i64 delta_angle = (theta_table[i] ^ zero_or_minus_one) - zero_or_minus_one;
        angle -= delta_angle;
    }

    // Shift the rotated CORDIC accumulators back down into fix32 mantissas,
    // with rounding. NOTE: assign .n directly. Assigning an i32 to a fix32
    // would run the fix32(i32) value constructor, which rescales by D.
    Vec2x result = {};
    result.x.n = i32((x + 0x0000000080000000ll) >> 32);
    result.y.n = i32((y + 0x0000000080000000ll) >> 32);

    // Rotate the result back into the correct quadrant
    switch (quadrant)
    {
        case 0:             result = Vec2x(result.x, result.y);     break;
        case 0x40000000:    result = Vec2x(-result.y, result.x);    break;
        case 0x80000000:    result = Vec2x(-result.x, -result.y);   break;
        case 0xC0000000:    result = Vec2x(result.y, -result.x);    break;
        DefaultInvalid;
    }

    return result;
}

// CORDIC vectoring mode to compute the polar angle of a 2D vector.
function anglex
anglex_from_vec(Vec2x v)
{
    // CORDIC vectoring drives y toward zero by choosing CCW or CW rotations at each
    // iteration, accumulating the total rotation as the angle of the input vector.
    if (v.x.n == 0 && v.y.n == 0)
        return anglex::_0;

    // Fold into the right half-plane (x >= 0) by rotating input 180 degrees.
    //  We'll add 180 degrees back into the result at the end.
    bool flip = v.x.n < 0;
    if (flip)
    {
        v.x.n = -v.x.n;
        v.y.n = -v.y.n;
    }

    // CORDIC vectoring requires x > 0 to converge; handle pure vertical explicitly.
    if (v.x.n == 0)
        return (v.y.n > 0) ? anglex::_90 : anglex::_270;

    // theta_table[i] = atan(2**-i) in anglex space, where 2**32 = 1 TAU
    u32 constexpr theta_table[32] = {
        0x20000000, 0x12e4051e, 0x09fb385b, 0x051111d4,
        0x028b0d43, 0x0145d7e1, 0x00a2f61e, 0x00517c55,
        0x0028be53, 0x00145f2f, 0x000a2f98, 0x000517cc,
        0x00028be6, 0x000145f3, 0x0000a2fa, 0x0000517d,
        0x000028be, 0x0000145f, 0x00000a30, 0x00000518,
        0x0000028c, 0x00000146, 0x000000a3, 0x00000051,
        0x00000029, 0x00000014, 0x0000000a, 0x00000005,
        0x00000003, 0x00000001, 0x00000001, 0x00000000,
#if 0
        // Calculated using this snippet
        for (int i = 0; i < 32; i++)
        {
            f64 tan_theta = pow(2, -i);
            f64 theta = atan(tan_theta);
            theta /= 6.283185307179586476925;
            u32 value = (u32)(theta * double(1ull << 32) + 0.5);
        }
#endif
    };
    int constexpr iter_count = 32;
    STATIC_ASSERT(ARRAY_LEN(theta_table) == iter_count);

    i64 x = v.x.n;
    i64 y = v.y.n;
    u32 angle = 0;

    for (int i = 0; i < iter_count; i++)
    {
        // sigma_v: -1 if y >= 0 (rotate CW to drive y toward zero),
        //           0 if y <  0 (rotate CCW to drive y toward zero)
        i64 sigma_v = ~(y >> 63);

        i64 dx = (y ^ sigma_v) - sigma_v;   // +/- y
        i64 dy = (x ^ sigma_v) - sigma_v;   // +/- x

        x -= (dx >> i);
        y += (dy >> i);

        // sigma_v truncated to 32 bits is 0xFFFFFFFF or 0; same XOR-then-subtract
        // pattern conditionally negates theta_table[i] in u32. The accumulator
        // wraps modulo 2^32 = 1 TAU on its own, so no explicit normalize.
        u32 sigma_v32 = (u32)sigma_v;
        u32 delta_z = (theta_table[i] ^ sigma_v32) - sigma_v32;
        angle -= delta_z;
    }

    if (flip)
    {
        angle += (u32)anglex::_180;
    }

    return anglex(angle);
}

} // namespace fxp

