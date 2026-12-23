// Resources
// https://utf8everywhere.org/
// https://en.wikipedia.org/wiki/UTF-8
// https://en.wikipedia.org/wiki/UTF-16

namespace UTF
{
    // HMM - Should this be an error enum? Idk.
    static u32 constexpr INVALID_CODE_POINT = 0xFFFFFFFF;
}

// --- UTF-8

namespace UTF8
{

struct Code_Unit_Metadata
{
    u8 marker_mask;
    u8 marker_value;
    u8 marker_bit_count;
    u8 code_point_mask;
    u8 code_point_bit_count;
    u32 max_code_point; // Used to test for "overlong" encoding. Only valid for leading byte metadata.
};

enum class Code_Unit_Type : u8
{
    CONTINUATION = 0,
    NIL = 0,

    LEAD_LEN_1,
    LEAD_LEN_2,
    LEAD_LEN_3,
    LEAD_LEN_4,

    ENUM_COUNT
};

// Leading byte
static Code_Unit_Metadata code_unit_metadata[] =
{
    { 0b11000000, 0b10000000, 2, 0b00111111, 6, 0 /*unused*/ },                // CONTINUATION
    { 0b10000000, 0b00000000, 1, 0b01111111, 7, 0b1111111 },                // LEAD_LEN_1
    { 0b11100000, 0b11000000, 3, 0b00011111, 5, 0b11111111111 },            // LEAD_LEN_2
    { 0b11110000, 0b11100000, 4, 0b00001111, 4, 0b1111111111111111 },        // LEAD_LEN_3
    { 0b11111000, 0b11110000, 5, 0b00000111, 3, 0b111111111111111111111 },    // LEAD_LEN_4
};

} // namespace UTF8

inline bool
code_unit_is_type(u8 code_unit, UTF8::Code_Unit_Type type)
{
    UTF8::Code_Unit_Metadata* meta = UTF8::code_unit_metadata + (int)type;
    bool result = (code_unit & meta->marker_mask) == meta->marker_value;
    return result;
}

function u32
utf8_next_code_point_(u8* bytes_utf8, int byte_count_utf8, int* in_out_i)
{
    int i = *in_out_i;

    if (i < 0 || i >= byte_count_utf8)
        return UTF::INVALID_CODE_POINT;

    u32 result = UTF::INVALID_CODE_POINT;

    // NOTE - Immediately cast up to u32 to avoid any surprises when bit-twiddling
    u32 b0 = (u32)bytes_utf8[i++];
    if (code_unit_is_type((u8)b0, UTF8::Code_Unit_Type::LEAD_LEN_1))
    {
        result = (u32)b0;
    }
    else if (code_unit_is_type((u8)b0, UTF8::Code_Unit_Type::LEAD_LEN_2))
    {
        if (i >= byte_count_utf8)
            return UTF::INVALID_CODE_POINT;

        u32 b1 = (u32)bytes_utf8[i++];
        if (!code_unit_is_type((u8)b1, UTF8::Code_Unit_Type::CONTINUATION))
            return UTF::INVALID_CODE_POINT;

        UTF8::Code_Unit_Metadata* lead_byte_meta = UTF8::code_unit_metadata + (int)UTF8::Code_Unit_Type::LEAD_LEN_2;
        UTF8::Code_Unit_Metadata* cont_byte_meta = UTF8::code_unit_metadata + (int)UTF8::Code_Unit_Type::CONTINUATION;
        u32 code_point =
            ((u32)(b0 & lead_byte_meta->code_point_mask) << (1 * cont_byte_meta->code_point_bit_count)) |
            ((u32)(b1 & cont_byte_meta->code_point_mask));

        // "overlong" encoding
        if (code_point <= UTF8::code_unit_metadata[(int)UTF8::Code_Unit_Type::LEAD_LEN_1].max_code_point)
            return UTF::INVALID_CODE_POINT;

        result = code_point;
    }
    else if (code_unit_is_type((u8)b0, UTF8::Code_Unit_Type::LEAD_LEN_3))
    {
        if (i >= byte_count_utf8 - 1)
            return UTF::INVALID_CODE_POINT;

        u32 b1 = (u32)bytes_utf8[i++];
        u32 b2 = (u32)bytes_utf8[i++];
        if (!code_unit_is_type((u8)b1, UTF8::Code_Unit_Type::CONTINUATION) ||
            !code_unit_is_type((u8)b2, UTF8::Code_Unit_Type::CONTINUATION))
            return UTF::INVALID_CODE_POINT;

        UTF8::Code_Unit_Metadata* lead_byte_meta = UTF8::code_unit_metadata + (int)UTF8::Code_Unit_Type::LEAD_LEN_3;
        UTF8::Code_Unit_Metadata* cont_byte_meta = UTF8::code_unit_metadata + (int)UTF8::Code_Unit_Type::CONTINUATION;
        u32 code_point =
            ((u32)(b0 & lead_byte_meta->code_point_mask) << (2 * cont_byte_meta->code_point_bit_count)) |
            ((u32)(b1 & cont_byte_meta->code_point_mask) << (1 * cont_byte_meta->code_point_bit_count)) |
            ((u32)(b2 & cont_byte_meta->code_point_mask));

        // "overlong" encoding
        if (code_point <= UTF8::code_unit_metadata[(int)UTF8::Code_Unit_Type::LEAD_LEN_2].max_code_point)
            return UTF::INVALID_CODE_POINT;

        result = code_point;
    }
    else if (code_unit_is_type((u8)b0, UTF8::Code_Unit_Type::LEAD_LEN_4))
    {
        if (i >= byte_count_utf8 - 2)
            return UTF::INVALID_CODE_POINT;

        u32 b1 = (u32)bytes_utf8[i++];
        u32 b2 = (u32)bytes_utf8[i++];
        u32 b3 = (u32)bytes_utf8[i++];
        if (!code_unit_is_type((u8)b1, UTF8::Code_Unit_Type::CONTINUATION) ||
            !code_unit_is_type((u8)b2, UTF8::Code_Unit_Type::CONTINUATION) ||
            !code_unit_is_type((u8)b3, UTF8::Code_Unit_Type::CONTINUATION))
            return UTF::INVALID_CODE_POINT;

        UTF8::Code_Unit_Metadata* lead_byte_meta = UTF8::code_unit_metadata + (int)UTF8::Code_Unit_Type::LEAD_LEN_4;
        UTF8::Code_Unit_Metadata* cont_byte_meta = UTF8::code_unit_metadata + (int)UTF8::Code_Unit_Type::CONTINUATION;
        u32 code_point =
            ((u32)(b0 & lead_byte_meta->code_point_mask) << (3 * cont_byte_meta->code_point_bit_count)) |
            ((u32)(b1 & cont_byte_meta->code_point_mask) << (2 * cont_byte_meta->code_point_bit_count)) |
            ((u32)(b2 & cont_byte_meta->code_point_mask) << (1 * cont_byte_meta->code_point_bit_count)) |
            ((u32)(b3 & cont_byte_meta->code_point_mask));

        // "overlong" encoding
        if (code_point <= UTF8::code_unit_metadata[(int)UTF8::Code_Unit_Type::LEAD_LEN_3].max_code_point)
            return UTF::INVALID_CODE_POINT;

        result = code_point;
    }
    else
    {
        return UTF::INVALID_CODE_POINT;
    }

    *in_out_i = i;
    return result;
}

// --- UTF-16

function u32
utf16_next_code_point_(u8* bytes_utf16, int byte_count_utf16, int* in_out_i, Endianness endianness=Endianness::LITTLE)
{
    int i = *in_out_i;

    if (i < 0 || i >= byte_count_utf16 - 1)
        return UTF::INVALID_CODE_POINT;

    // NOTE - Immediately cast up to u32 to avoid any surprises when bit-twiddling
    u32 b0 = (u32)bytes_utf16[i++];
    u32 b1 = (u32)bytes_utf16[i++];

    u32* low_byte =  (endianness == Endianness::LITTLE) ? &b0 : &b1;
    u32* high_byte = (endianness == Endianness::LITTLE) ? &b1 : &b0;

    u32 result = UTF::INVALID_CODE_POINT;
    u32 code_unit0 = (*high_byte << 8) | *low_byte;
    if (code_unit0 <= 0xD7FF || (code_unit0 >= 0xE000 && code_unit0 <= 0xFFFF))
    {
        result = code_unit0;
    }
    else if (code_unit0 >= 0xD800 && code_unit0 <= 0xDBFF)
    {
        if (i >= byte_count_utf16 - 1)
            return UTF::INVALID_CODE_POINT;

        u32 b2 = (u32)bytes_utf16[i++];
        u32 b3 = (u32)bytes_utf16[i++];

        u32* low_byte =  (endianness == Endianness::LITTLE) ? &b2 : &b3;
        u32* high_byte = (endianness == Endianness::LITTLE) ? &b3 : &b2;

        u32 code_unit1 = (*high_byte << 8) | *low_byte;

        u32 high_surrogate_intermediate = (code_unit0 - 0xD800) << 10;
        u32 low_surrogate_intermediate = (code_unit1 - 0xDC00);
        result = high_surrogate_intermediate + low_surrogate_intermediate + 0x10000;
    }

    // TODO - some kind of final validation to make sure the code point we generated is legal?

    *in_out_i = i;
    return result;
}

// --- Conversion

inline u8
utf8_code_unit_create_fast(u32 code_point, UTF8::Code_Unit_Type code_unit_type, int following_continuation_count)
{
    using namespace UTF8;

    Code_Unit_Metadata* meta = code_unit_metadata + (int)code_unit_type;
    Code_Unit_Metadata* cont_meta = code_unit_metadata + (int)Code_Unit_Type::CONTINUATION;
    u8 result = (u8)(((code_point >> (following_continuation_count * cont_meta->code_point_bit_count)) & meta->code_point_mask) | meta->marker_value);
    return result;
}

function String
utf8_from_utf16(u8* bytes_utf16, int byte_count_utf16, Memory_Region memory, Endianness endianness=Endianness::LITTLE)
{
    String result = {};

    if (byte_count_utf16 & 1)
    {
        result = {};
        return result;
    }

    int byte_count_required = 0;
    {
        int i_byte_scan = 0;
        while (i_byte_scan < byte_count_utf16)
        {
            u32 code_point = utf16_next_code_point_(bytes_utf16, byte_count_utf16, &i_byte_scan, endianness);
            if (code_point == UTF::INVALID_CODE_POINT)
            {
                result = {};
                return result;
            }

            if (code_point <= 0x7F)
            {
                byte_count_required += 1;
            }
            else if (code_point <= 0x7FF)
            {
                byte_count_required += 2;
            }
            else if (code_point <= 0xFFFF)
            {
                byte_count_required += 3;
            }
            else
            {
                byte_count_required += 4;
            }
        }
    }

    result.data = (u8*)allocate(memory, byte_count_required);
    result.length = byte_count_required;

    int i_byte_write = 0;
    {
        int i_byte_scan = 0;
        while (i_byte_scan < byte_count_utf16)
        {
            using namespace UTF8;

            u32 code_point = utf16_next_code_point_(bytes_utf16, byte_count_utf16, &i_byte_scan, endianness);
            ASSERT(code_point != UTF::INVALID_CODE_POINT);    // Was already validated when we were counting bytes

            if (code_point <= 0x7F)
            {
                result.data[i_byte_write++] = utf8_code_unit_create_fast(code_point, Code_Unit_Type::LEAD_LEN_1, 0);
            }
            else if (code_point <= 0x7FF)
            {
                result.data[i_byte_write++] = utf8_code_unit_create_fast(code_point, Code_Unit_Type::LEAD_LEN_2, 1);
                result.data[i_byte_write++] = utf8_code_unit_create_fast(code_point, Code_Unit_Type::CONTINUATION, 0);
            }
            else if (code_point <= 0xFFFF)
            {
                result.data[i_byte_write++] = utf8_code_unit_create_fast(code_point, Code_Unit_Type::LEAD_LEN_3, 2);
                result.data[i_byte_write++] = utf8_code_unit_create_fast(code_point, Code_Unit_Type::CONTINUATION, 1);
                result.data[i_byte_write++] = utf8_code_unit_create_fast(code_point, Code_Unit_Type::CONTINUATION, 0);
            }
            else
            {
                result.data[i_byte_write++] = utf8_code_unit_create_fast(code_point, Code_Unit_Type::LEAD_LEN_4, 3);
                result.data[i_byte_write++] = utf8_code_unit_create_fast(code_point, Code_Unit_Type::CONTINUATION, 2);
                result.data[i_byte_write++] = utf8_code_unit_create_fast(code_point, Code_Unit_Type::CONTINUATION, 1);
                result.data[i_byte_write++] = utf8_code_unit_create_fast(code_point, Code_Unit_Type::CONTINUATION, 0);
            }
        }
    }

    ASSERT(i_byte_write == byte_count_required);
    return result;
}
