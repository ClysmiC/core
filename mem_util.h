// !SkipFile

// TODO - figure out why mem_util.h complains if I don't have this macro,
//  but other code complains about redifinition if I do...
//  I don't think I'm #including anything that should give us the CRT offsetof..
//  May /NODEFAULTLIB would help, but I think that is only a linker option?

// Using _ for now as a hack workaround
#define offsetof_(type, member) ((uintptr)&(((type*)0)->member))

#define KILOBYTES(value) ((value) * 1024LL)
#define MEGABYTES(value) (KILOBYTES(value) * 1024LL)
#define GIGABYTES(value) (MEGABYTES(value) * 1024LL)
#define TERABYTES(value) (GIGABYTES(value) * 1024LL)

enum class Endianness : u8
{
    LITTLE = 0,
    NIL = 0,

    BIG
};

function uintptr
mem_align_offset(uintptr value, uintptr alignment)
{
    // NOTE - Alignment is required to be power of 2
    // TODO - runtime assert?

    uintptr align_mask = alignment - 1;
    uintptr align_offset = (alignment - (value & align_mask)) & align_mask;
    return align_offset;
}

function uintptr
mem_align_up(uintptr value, uintptr alignment)
{
    // NOTE - Alignment is required to be power of 2

    return value + mem_align_offset(value, alignment);
}

function uintptr
mem_align_down(uintptr value, uintptr alignment)
{
    // NOTE - Alignment is required to be power of 2

    return value & ~(alignment - 1);
}

function void
mem_zero(void* memory, uintptr byte_count)
{
    bool is_memory_8_byte_aligned = (((uintptr)memory & 0x7) == 0);
    bool is_count_8_byte_multiple = ((byte_count & 0x7) == 0);

    if (is_memory_8_byte_aligned && is_count_8_byte_multiple)
    {
        // Faster. Clears 8 bytes at a time.

        u64* u64_cursor = (u64*)memory;
        uintptr u64_count = byte_count / 8;
        for (uintptr i_u64 = 0; i_u64 < u64_count; i_u64++)
        {
            *u64_cursor = 0;
            u64_cursor++;
        }
    }
    else
    {
        // Slower. Clears 1 byte at a time.

        u8* byte_cursor = (u8*)memory;
        for (uintptr i_byte = 0; i_byte < byte_count; i_byte++)
        {
            *byte_cursor = 0;
            byte_cursor++;
        }
    }
}

#define ZeroArray(array) do { mem_zero((array), ARRAY_LEN(array) * sizeof((array)[0])); } while (0)
#define FillArray(array, value) for (int i = 0; i < ARRAY_LEN(array); i++) { (array)[i] = value; }

function void
mem_copy(void* dst, void const* src, uintptr bytes)
{
    // NOTE - Does not try to handle overlapping src / dst
    // TODO - Copy multi-byte chunks for performance (like mem_zero does...)

    u8* s = (u8*)src;
    u8* d = (u8*)dst;
    for (uintptr i = 0; i < bytes; i++)
    {
        *d = *s;
        d++;
        s++;
    }
}

template <typename T>
function void
mem_copy_array(T* dst, T const* src, uintptr count)
{
    mem_copy((void*)dst, (void*)src, sizeof(T) * count);
}

function void
mem_move(void* dst, void* src, uintptr bytes)
{
    // NOTE - Like CopyMemory, but handles overlapping src/dst
    // TODO - Copy multi-byte chunks for performance (like mem_zero does...)

    if (src >= dst)
    {
        mem_copy(dst, src, bytes);
    }
    else
    {
        u8* s = (u8*)src + bytes - 1;
        u8* d = (u8*)dst + bytes - 1;
        for (intptr i = bytes - 1; i >= 0; i--)
        {
            *d = *s;
            d--;
            s--;
        }
    }
}

function void
mem_set(void* dst, u8 value, uintptr bytes)
{
    // TODO - Copy multi-byte chunks for performance (like mem_zero does...)

    u8* cursor = (u8*)dst;
    while (bytes--)
    {
        *cursor = value;
        cursor++;
    }
}

template <typename T>
function void
mem_swap(T* m0, T* m1)
{
    T temp = *m0;
    *m0 = *m1;
    *m1 = temp;
}
