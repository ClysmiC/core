// --- zstr (Zero terminated STRing, a.k.a. "c-string")

function int
zstr_length(char const* zstr)
{
    int result = 0;
    char const* cursor = zstr;
    while (*cursor)
    {
        result++;
        cursor++;
    }

    return result;
}

function int
zstr_length(char* zstr)
{
    int result = zstr_length((char const*)zstr);
    return result;
}

function bool string_eq(struct String const& str0, struct String const& str1);

struct String
{
    u8* data;
    int length;     // count of bytes

    // TODO - Capacity? String "building" capabilities?
    String() = default;

    u8* begin() { return data; }
    u8* end()   { return data + length; }
    u8 const* begin() const { return data; }
    u8 const* end() const { return data + length; }

    explicit String(char* zstr) { this->data = (u8*)zstr; this->length = zstr_length(zstr); }
    explicit String(char const* zstr) { this->data = (u8*)zstr; this->length = zstr_length(zstr); }

    String(char* zstr, uint byte_count) { this->data = (u8*)zstr; this->length = byte_count; }
    String(char const* zstr, uint byte_count) { this->data = (u8*)zstr; this->length = byte_count; }

    u8 & operator[](int i) const { return data[i]; }
    bool operator==(String const& other) { return string_eq(*this, other); }
};

inline String
string_create(u8* data, int length)
{
    String result;
    result.data = data;
    result.length = max(0, length);
    return result;
}

inline String
string_create_empty()
{
    String result;
    result.data = nullptr;
    result.length = 0;
    return result;
}

// NOTE - ArrayLen runs at compile time for string literals, which is why this
//  macro is better than the ctor if you know the string at comp-time
#define STR(zstr_literal) String(zstr_literal, ARRAY_LEN(zstr_literal) - 1)

enum class Null_Terminate : u8
{
    NO = 0,
    NIL = 0,

    YES
};

function void
zstr_copy(char const* src, char* dst, int dst_length, Null_Terminate null_terminate=Null_Terminate::YES)
{
    if (dst_length == 0) return;

    int dst_length_to_copy = ((bool)null_terminate) ? dst_length - 1 : dst_length;

    int i = 0;
    while (*src && i < dst_length_to_copy)
    {
        *dst = *src;

        // @Slow
        i++;
        src++;
        dst++;
    }

    if ((bool)null_terminate)
    {
        *dst = '\0';
    }
}

function void
zstr_copy(char* src, char* dst, int dst_length, Null_Terminate null_terminate=Null_Terminate::YES)
{
    zstr_copy((char const*)src, dst, dst_length, null_terminate);
}

// HMM - Should a String carry around if it is null-terminated or not? Need a convenient way to print strings...
//  Or maybe look into using printf("%.*s", length, string); ???

function void
string_copy(String src, u8* dst, int dst_length, Null_Terminate null_terminate=Null_Terminate::YES)
{
    if (dst_length == 0) return;

    u8* src_cursor = src.data;
    int dst_length_to_copy = ((bool)null_terminate) ? dst_length - 1 : dst_length;

    int i_dst_byte = 0;
    while (i_dst_byte < src.length && i_dst_byte < dst_length_to_copy)
    {
        *dst = *src_cursor;

        i_dst_byte++;
        src_cursor++;
        dst++;
    }

    if ((bool)null_terminate)
    {
        *dst = '\0';
    }
}

function char*
zstr_create(char const* src, Memory_Region memory)
{
    int length_src = zstr_length(src);
    int dst_length = length_src + 1;

    char* dst = (char*)allocate(memory, dst_length);
    zstr_copy(src, dst, dst_length);
    return dst;
}

function char*
zstr_create(char* src, Memory_Region memory)
{
    char* result = zstr_create((char const*)src, memory);
    return result;
}

// HMM - rename these to string_copy?
function String
string_create(char const* src, Memory_Region memory)
{
    String dst;
    dst.length = zstr_length(src);
    dst.data = (u8*)allocate(memory, dst.length);
    zstr_copy(src, (char*)dst.data, dst.length, Null_Terminate::NO);
    return dst;
}

function String
string_create(String src, Memory_Region memory)
{
    String result;
    result.length = src.length;
    if (result.length > 0)
    {
        result.data = (u8*)allocate(memory, result.length + 1);
        string_copy(src, result.data, result.length + 1);
    }
    else
    {
        result.data = nullptr;
    }
    return result;
}

function String
string_create_from_escaped(String src, Memory_Region memory)
{
    String result = {};
    if (src.length > 0)
    {
        result.data = (u8*)allocate(memory, src.length + 1);

        bool escaped_prev = false;
        for (int i = 0; i < src.length; i++)
        {
            char c = src[i];
            if (escaped_prev)
            {
                switch (c)
                {
                    case 'n': c = '\n'; break;
                    case 't': c = '\t'; break;
                    case 'r': c = '\r'; break;
                    case 'b': c = '\b'; break;
                    case 'f': c = '\f'; break;
                }

                escaped_prev = false;
            }
            else if (src[i] == '\\')
            {
                escaped_prev = true;
                continue;
            }

            result.data[result.length] = c;
            result.length++;
        }

        ASSERT(result.length <= src.length);
    }
    else
    {
        result.data = nullptr;
    }
    return result;
}

function void
string_replace_char(String* string, char from, char to)
{
    for (u8& c: *string)
    {
        if (c == from)
        {
            c = to;
        }
    }
}

function char*
zstr_create(String src, Memory_Region memory)
{
    uint dst_length = src.length + 1;
    char* dst = (char*)allocate(memory, dst_length);
    string_copy(src, (u8*)dst, dst_length, Null_Terminate::YES);
    return dst;
}

// @Cleanup - Passing the dest buffers deep in the parameter list make it kinda hard to grep for places where
//  I am initializing string buffers. Any string/stringview abstraction I may write in the future
//  should try to alleviate this

function void
zstr_copy_substring(
    char* src,
    int i_src_start,
    int src_char_count_to_copy, // NOTE - This is a count, not an end index!
    char* dst,
    int dst_length)
{
    if (dst_length <= 0)
        return;

    int dst_char_count = dst_length - 1; // Leave 1 byte for null terminator
    int i_dst_char = 0;

    int char_count_to_copy = min(dst_char_count, src_char_count_to_copy);

    char* cursor = src + i_src_start;
    while (*cursor && i_dst_char < char_count_to_copy)
    {
        *dst = *cursor;

        i_dst_char++;
        cursor++;
        dst++;
    }

    ASSERT(i_dst_char < dst_length);
    *dst = '\0';
}

function void
string_concat(
    char const* src_a,
    char const* src_b,
    char* dst,
    int dst_length)
{
    if (dst_length <= 0)
        return;

    int dst_char_count = dst_length - 1; // Leave 1 byte for null terminator
    int i_dst_char = 0;

    while (*src_a && i_dst_char < dst_char_count)
    {
        *dst = *src_a;

        i_dst_char++;
        src_a++;
        dst++;
    }

    while (*src_b && i_dst_char < dst_char_count)
    {
        *dst = *src_b;

        i_dst_char++;
        src_b++;
        dst++;
    }

    ASSERT(i_dst_char < dst_length);
    ASSERT_WARN(*src_a == '\0');
    ASSERT_WARN(*src_b == '\0');

    *dst = '\0';
}

function String
string_insert(
    String src_a,
    int i_insert,
    String src_b,
    Memory_Region memory)
{
    if (i_insert < 0)
    {
        ASSERT_FALSE_WARN;
        i_insert = 0;
    }
    else if (i_insert > src_a.length)
    {
        ASSERT_FALSE_WARN;
        i_insert = src_a.length;
    }

    String result;
    result.length = src_a.length + src_b.length;
    result.data = (u8*)allocate(memory, result.length);
    mem_copy(result.data, src_a.data, i_insert);
    mem_copy(result.data + i_insert, src_b.data, src_b.length);
    mem_copy(result.data + i_insert + src_b.length, src_a.data + i_insert, src_a.length - i_insert);
    return result;
}

function String
string_concat(String src_a, String src_b, Memory_Region memory)
{
    String result;
    result.length = src_a.length + src_b.length;
    result.data = (u8*)allocate(memory, result.length);
    mem_copy(result.data, src_a.data, src_a.length);
    mem_copy(result.data + src_a.length, src_b.data, src_b.length);
    return result;
}

function bool
zstr_eq(char* str0, char* str1)
{
    ASSERT(str0);
    ASSERT(str1);

    char* cursor0 = str0;
    char* cursor1 = str1;

    while (*cursor0 && *cursor1)
    {
        if (*cursor0 != *cursor1)
            return false;

        *cursor0++;
        *cursor1++;
    }

    return (*cursor0 == '\0' && *cursor1 == '\0');
}

function bool
string_eq(String str0, char* str1)
{
    u8* cursor0 = str0.data;
    u8* end_cursor0 = str0.data + str0.length;

    u8* cursor1 = (u8*)str1;

    while ((cursor0 < end_cursor0) && *cursor1)
    {
        if (*cursor0 != *cursor1)
            return false;

        *cursor0++;
        *cursor1++;
    }

    return (cursor0 == end_cursor0) && (*cursor1 == '\0');
}

function bool
string_eq(char* str0, String str1)
{
    bool result = string_eq(str1, str0);
    return result;
}

function bool
string_eq(String const& str0, String const& str1)
{
    if (str0.length != str1.length) return false;
    if (str0.data == str1.data) return true;

    u8* cursor0 = str0.data;
    u8* end_cursor0 = str0.data + str0.length;

    u8* cursor1 = str1.data;
    u8* end_cursor1 = str1.data + str1.length;

    while ((cursor0 < end_cursor0) && (cursor1 < end_cursor1))
    {
        if (*cursor0 != *cursor1)
            return false;

        cursor0++;
        cursor1++;
    }

    return true;
}

function char
ascii_lower_case(char ascii)
{
    char result = ascii;
    if (ascii >= 'A' && ascii <= 'Z')
    {
        result -= ('A' - 'a');
    }

    return result;
}

function char
ascii_upper_case(char ascii)
{
    char result = ascii;
    if (ascii >= 'a' && ascii <= 'z')
    {
        result += ('A' - 'a');
    }

    return result;
}

function bool
zstr_eq_lowercase(char* str0, char* str1)
{
    ASSERT(str0);
    ASSERT(str1);

    char* cursor0 = str0;
    char* cursor1 = str1;

    while (*cursor0 && *cursor1)
    {
        // @Punt - Doesn't support unicode strings
        if (ascii_lower_case(*cursor0) != ascii_lower_case(*cursor1))
            return false;

        *cursor0++;
        *cursor1++;
    }

    return (*cursor0 == '\0' && *cursor1 == '\0');
}

function bool
string_eq_lowercase(String const& str0, char const* str1)
{
    u8* cursor0 = str0.data;
    u8* end_cursor0 = str0.data + str0.length;

    u8* cursor1 = (u8*)str1;

    while ((cursor0 < end_cursor0) && *cursor1)
    {
        // @Punt - Doesn't support unicode strings
        if (ascii_lower_case(*cursor0) != ascii_lower_case(*cursor1))
            return false;

        *cursor0++;
        *cursor1++;
    }

    return (cursor0 == end_cursor0) && (*cursor1 == '\0');
}

function bool
string_eq_lowercase(char* str0, String const& str1)
{
    bool result = string_eq_lowercase(str1, str0);
    return result;
}

function bool
string_eq_lowercase(String const& str0, String const& str1)
{
    if (str0.length != str1.length) return false;
    if (str0.data == str1.data) return true;

    u8* cursor0 = str0.data;
    u8* end_cursor0 = str0.data + str0.length;

    u8* cursor1 = str1.data;
    u8* end_cursor1 = str1.data + str1.length;

    while ((cursor0 < end_cursor0) && (cursor1 < end_cursor1))
    {
        // @Punt - Doesn't support unicode strings
        if (ascii_lower_case(*cursor0) != ascii_lower_case(*cursor1))
            return false;

        *cursor0++;
        *cursor1++;
    }

    return (cursor0 == end_cursor0) && (cursor1 == end_cursor1);
}

function bool
string_ends_with(String const& str, String const& suffix)
{
    if (str.length < suffix.length)
        return false;

    int prefix_length = str.length - suffix.length;
    String end = string_create(str.data + prefix_length, suffix.length);

    bool result = string_eq(end, suffix);
    return result;
}

function bool
string_ends_with_ignore_case(String const& str, String const& suffix)
{
    if (str.length < suffix.length)
        return false;

    int prefix_length = str.length - suffix.length;
    String end = string_create(str.data + prefix_length, suffix.length);

    bool result = string_eq_lowercase(end, suffix);
    return result;
}

// TODO - get rid of core dependency on stb_sprintf?
#include "lib/stb/stb_sprintf.h"

function int
zstr_from_printf_v(char* buffer, int length_buffer, char const* fmt, va_list varargs)
{
    int result = stbsp_vsnprintf(buffer, length_buffer, fmt, varargs);
    return result;
}

function int
zstr_from_printf(char* buffer, int length_buffer, char const* fmt, ...)
{
    va_list varargs;
    va_start(varargs, fmt);
    int result = zstr_from_printf_v(buffer, length_buffer, fmt, varargs);
    va_end(varargs);
    return result;
}

function String
string_from_printf_v(Memory_Region memory, int length_buffer, char const* fmt, va_list varargs)
{
    // TODO - I don't like having a length_buffer param...
    //  but this requires some sort of re-allocing string builder (which we don't yet have)
    //  to work on arbitrarily sized strings...

    String result;
    result.data = (u8*)allocate(memory, length_buffer);  // @LEAK
    result.length = stbsp_vsnprintf((char*)result.data, length_buffer, fmt, varargs);
    return result;
}

function String
string_from_printf(Memory_Region memory, int length_buffer, char const* fmt, ...)
{
    // TODO - I don't like having a length_buffer param...
    //  but this requires some sort of re-allocing string builder (which we don't yet have)
    //  to work on arbitrarily sized strings...

    va_list varargs;
    va_start(varargs, fmt);
    String result = string_from_printf_v(memory, length_buffer, fmt, varargs);
    va_end(varargs);
    return result;
}

function int
string_index_of_first(String string, char c)
{
    for (int i_byte = 0; i_byte < string.length; i_byte++)
    {
        if (string[i_byte] == c)
            return i_byte;
    }

    return -1;
}

function int
string_index_of_last(String string, char c)
{
    for (int i_byte = string.length - 1; i_byte >= 0; i_byte--)
    {
        if (string[i_byte] == c)
            return i_byte;
    }

    return -1;
}

function bool
string_is_empty(String string)
{
    return (string.length == 0);
}

// @Cleanup - move to platform ?
function String
directory_from_full_filename(String full_filename)
{
    String result = {};

    int i_last_slash = max(string_index_of_last(full_filename, '\\'), string_index_of_last(full_filename, '/'));

    if (i_last_slash < 0) return result;

    result.data = full_filename.data;
    result.length = i_last_slash + 1;
    return result;
}

function bool
char_is_decimal(char c)
{
    bool result = (c >= '0' && c <= '9');
    return result;
}


function bool
char_is_whitespace(char c)
{
    // TODO - support unicode
    // https://learn.microsoft.com/en-us/dotnet/api/system.char.iswhitespace?view=net-8.0

    bool result =
        (c == ' ') ||
        (c == '\n') ||
        (c == '\r') ||
        (c == '\t') ||
        (c == '\v') ||
        (c == '\f');

    return result;
}
