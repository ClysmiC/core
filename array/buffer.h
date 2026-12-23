//  --- Dynamic array

template <typename T>
struct Dyn_Array
{
    T* items;
    i32 count;
    i32 capacity;
    Memory_Region memory;

    Dyn_Array() = default;
    explicit Dyn_Array(Memory_Region memory) { *this = {}; this->memory = memory; }

    T* begin() const { return items; }
    T* end() const { return items + count; }
    T& operator[](int i_item) const { return items[i_item]; }

    // HMM - This isn't an obvious overload, but it makes it work the same way as a raw ptr, which I like
    T* operator+(int i_item) const { return items + i_item; }
};

template <typename T>
function Iter_By_Ptr<T>
iter_by_ptr(Dyn_Array<T> array)
{
    Iter_By_Ptr<T> result = Iter_By_Ptr<T>(array.items, array.count);
    return result;
}

template <typename T>
function Slice<T>
slice_create(Dyn_Array<T> array)
{
    Slice<T> result;
    result.items = array.items;
    result.count = array.count;
    return result;
}

template <typename T>
function void
array_capacity_ensure(Dyn_Array<T>* array, int capacity)
{
    if (array->capacity < capacity)
    {
        int new_capacity = max(array->capacity, 1);
        while (new_capacity < capacity)
        {
            // Always grow by doubling in size
            // HMM - Overflow/infinite loop check?
            // HMM - Maybe we should reserve more initial capacity then 1 item?

            new_capacity *= 2;
        }

        array->items = (T*)reallocate_tracked(array->memory, array->items, sizeof(T) * new_capacity);
        array->capacity = new_capacity;
    }
}

template <typename T>
function void
array_append(Dyn_Array<T>* array, T const& item)
{
    array_capacity_ensure(array, array->count + 1);
    array->items[array->count] = item;
    array->count++;
}

template <typename T>
function u32
array_append_and_id(Dyn_Array<T>* array, T const& item)
{
    u32 result = array->count;
    array_capacity_ensure(array, array->count + 1);
    array->items[array->count] = item;
    array->count++;
    return result;
}

template <typename T>
function T*
array_append_new(Dyn_Array<T>* array)
{
    array_capacity_ensure(array, array->count + 1);
    T* result = array->items + array->count;
    array->count++;
    return result;
}

template <typename T>
function void
array_insert(Dyn_Array<T>* array, T const& item, int i_item)
{
    array_capacity_ensure(array, array->count + 1);

    int item_count_to_shift = array->count - i_item;
    T* dst = array->items + i_item + 1;
    T* src = array->items + i_item;
    mem_move(dst, src, sizeof(T) * item_count_to_shift);

    array->items[i_item] = item;
    array->count++;
}

template <typename T>
function void
array_prepend(Dyn_Array<T>* array, T const& item)
{
    array_insert(array, item, 0);
}

// @Slow - Prefer array_remove_unordered when possible
template <typename T>
function T
array_remove_at(Dyn_Array<T>* array, int i_item)
{
    if (i_item < 0 || i_item >= array->count)
    {
        ASSERT_FALSE;
        return T{};
    }

    T result = array->items[i_item];

    int item_count_to_shift = array->count - i_item - 1;
    T* dst = array->items + i_item;
    T* src = dst + 1;
    mem_move(dst, src, sizeof(T) * item_count_to_shift);

    array->count--;

    return result;
}

template <typename T>
function T
array_remove_unordered_at(Dyn_Array<T>* array, int i_item)
{
    if (i_item < 0 || i_item >= array->count)
    {
        ASSERT_FALSE;
        return T{};
    }

    T result = array->items[i_item];
    array->items[i_item] = array->items[array->count - 1];
    array->count--;
    return result;
}

template <typename T>
function T
array_remove_last(Dyn_Array<T>* array)
{
    if (array->count <= 0)
    {
        ASSERT_FALSE;
        return T{};
    }

    T result = array->items[array->count - 1];
    array->count--;

    return result;
}

template <typename T>
function T*
array_peek_last(Dyn_Array<T>* array)
{
    if (array->count <= 0)
    {
        ASSERT_FALSE;
        return nullptr;
    }

    T* result = array->items + array->count - 1;
    return result;
}

template <typename T>
function bool
array_remove(Dyn_Array<T>* array, T item)
{
    // @Slow - Prefer array_remove_unordered when possible
    for (int i = 0; i < array->count; i++)
    {
        // TODO - version that accepts an equality function param
        if (array->items[i] == item)
        {
            array_remove_at(array, i);
            return true;
        }
    }

    return false;
}

template <typename T>
function bool
array_remove_unordered(Dyn_Array<T>* array, T item)
{
    for (int i = 0; i < array->count; i++)
    {
        if (array->items[i] == item)
        {
            array_remove_unordered_at(array, i);
            return true;
        }
    }

    return false;
}

template <typename T>
function bool
array_is_empty(Dyn_Array<T> array)
{
    bool result = (array.count == 0);
    return result;
}

template <typename T>
function void
array_clear(Dyn_Array<T>* array, bool should_free_memory=false)
{
    array->count = 0;
    if (should_free_memory)
    {
        free_tracked_allocation(array->memory, array->items);

        Memory_Region memory_copy = array->memory;
        *array = {};
        array->memory = memory_copy;
    }
}

template <typename T>
function T*
array_raw_ptr(Dyn_Array<T>* array)
{
    T* result = array->items;
    return result;
}



// --- Buffer_Builder
//  Convenience wrapper for dynamic array of bytes.

struct Buffer_Builder
{
    Dyn_Array<u8> bytes;

    Buffer_Builder() = default;
    explicit Buffer_Builder(Memory_Region memory) { *this = {}; bytes = Dyn_Array<u8>(memory); }
};

function Slice<u8>
slice_create(Buffer_Builder builder)
{
    Slice<u8> result = slice_create(builder.bytes);
    return result;
}

function void
buffer_clear(Buffer_Builder* builder, bool should_free_memory=false)
{
    array_clear(&builder->bytes, should_free_memory);
}

function bool
buffer_is_empty(Buffer_Builder* builder)
{
    bool result = (builder->bytes.count == 0);
    return result;
}

function u8*
buffer_append_new_bytes(Buffer_Builder* builder, int length)
{
    int length_old = builder->bytes.count;
    int length_new = length_old + length;

    array_capacity_ensure(&builder->bytes, length_new);
    builder->bytes.count = length_new;

    return builder->bytes + length_old;
}

function void
buffer_append(Buffer_Builder* builder, u8 value)
{
    u8* ptr = buffer_append_new_bytes(builder, 1);
    *ptr = value;
}

function void
buffer_append(Buffer_Builder* builder, u16 value)
{
    u16* ptr = (u16*)buffer_append_new_bytes(builder, 2);
    *ptr = value;
}

function void
buffer_append(Buffer_Builder* builder, u32 value)
{
    u32* ptr = (u32*)buffer_append_new_bytes(builder, 4);
    *ptr = value;
}

function void
buffer_append_string(Buffer_Builder* builder, String string)
{
    if (string_is_empty(string))
        return;

    u8* ptr = (u8*)buffer_append_new_bytes(builder, string.length);
    string_copy(string, ptr, string.length, Null_Terminate::NO);
}

function u8*
buffer_raw_ptr(Buffer_Builder* builder)
{
    u8* result = builder->bytes.items;
    return result;
}



// --- Push_Buffer
//  Simple paged linear allocator.
//  Can push heterogeneous (mixed-size) items indefinitely, then read them back in sequence.
//  Memory address of pushed items is stable, as the buffer grows via a linked-list of chunks ("pages").
//  Doesn't remember types. User is responsible for reading the same types out in the order they were pushed in.

struct Push_Buffer
{
    struct Page_Header
    {
        int allocated_b; // Includes header
        int capacity_b;  // ...
        Page_Header* next;
    };

    Memory_Region memory;
    Page_Header* pages;
    Page_Header* page_tail;
    u64 length_pushed;

    Push_Buffer() = default;
    Push_Buffer(Memory_Region memory, int length_per_page)
    {
        *this = {};
        this->memory = memory;

        length_per_page += sizeof(Page_Header);

        Page_Header* page = (Page_Header*)allocate(this->memory, length_per_page);
        page->allocated_b = sizeof(Page_Header);
        page->capacity_b = length_per_page;
        page->next = nullptr;

        this->pages = page;
        this->page_tail = page;
    }
};

function void*
push_buffer_append_new_bytes(Push_Buffer* buffer, int length)
{
    length = max(0, length);

    Push_Buffer::Page_Header* page = buffer->page_tail;

    int length_free = page->capacity_b - page->allocated_b;
    if (length_free < length)
    {
        int length_new_page = max(page->capacity_b, length + (int)sizeof(Push_Buffer::Page_Header));

        page = (Push_Buffer::Page_Header*)allocate(buffer->memory, length_new_page);
        page->allocated_b = sizeof(Push_Buffer::Page_Header);
        page->capacity_b = length_new_page;
        page->next = nullptr;

        buffer->page_tail->next = page;
        buffer->page_tail = page;
    }

    void* result = (u8*)page + page->allocated_b;

    page->allocated_b += length;
    buffer->length_pushed += length;
    ASSERT(page->allocated_b <= page->capacity_b);

    return result;
}

template <typename T>
function T*
push_buffer_append_new(Push_Buffer* buffer)
{
    T* result = (T*)push_buffer_append_new_bytes(buffer, sizeof(T));
    return result;
}

template <typename T>
function T*
push_buffer_append_new_array(Push_Buffer* buffer, int count)
{
    T* result = (T*)push_buffer_append_new_bytes(buffer, sizeof(T) * count);
    return result;
}

template <typename T>
function void
push_buffer_append(Push_Buffer* buffer, T const& t)
{
    T* new_t = push_buffer_append_new<T>(buffer);
    *new_t = t;
}

template <>
inline void
push_buffer_append(Push_Buffer* buffer, String const& string)
{
    int length_needed = sizeof(i32) + string.length;
    u8* bytes = (u8*)push_buffer_append_new_bytes(buffer, length_needed);

    // Write the string length
    *((i32*)bytes) = string.length;

    // Then, write the payload
    mem_copy(bytes + sizeof(i32), string.data, string.length);
}

function void push_slice_reader_advance(struct Push_Slice_Reader* reader, int advance); // @Hgen - Need to support core module...

struct Push_Slice_Reader
{
    Push_Buffer::Page_Header* page;
    int i_byte_in_page;

    Push_Slice_Reader() = default;
    Push_Slice_Reader(Push_Buffer* push_buffer)
    {
        this->page = push_buffer->pages;
        this->i_byte_in_page = 0;
        push_slice_reader_advance(this, sizeof(Push_Buffer::Page_Header));
    }
};

function bool
push_slice_reader_is_finished(Push_Slice_Reader const& reader)
{
    bool result = (reader.page == nullptr);
    return result;
}

template <typename T>
function T*
push_buffer_read(Push_Slice_Reader* reader)
{
    // NOTE - Reads by pointer... consider if I want to expose separate by-ptr and by-value versions

    // NOTE - We rely on the user reading the exact same stream of values that they wrote. Asserts below
    //  can usually detect if that assumption breaks.

    ASSERT(!push_slice_reader_is_finished(*reader));
    ASSERT(reader->page->allocated_b - reader->i_byte_in_page >= sizeof(T));

    // TODO - endianness?
    T* result = (T*)((u8*)reader->page + reader->i_byte_in_page);
    push_slice_reader_advance(reader, sizeof(T));

    return result;
}

function String
push_buffer_read_string_and_create(Push_Slice_Reader* reader, Memory_Region memory)
{
    // NOTE - This reads by "copy", which is different than reading by pointer above...

    ASSERT(!push_slice_reader_is_finished(*reader));

    i32 length = *push_buffer_read<i32>(reader);

    ASSERT(!push_slice_reader_is_finished(*reader));
    ASSERT(reader->page->allocated_b - reader->i_byte_in_page >= length);

    String result;
    result.length = length;
    result.data = (u8*)allocate(memory, length);
    mem_copy(result.data, reader->page + reader->i_byte_in_page, length);
    push_slice_reader_advance(reader, length);

    return result;
}

function void
push_slice_reader_advance(Push_Slice_Reader* reader, int advance)
{
    reader->i_byte_in_page += advance;

    if (reader->i_byte_in_page >= reader->page->allocated_b)
    {
        ASSERT(reader->i_byte_in_page == reader->page->allocated_b); // Should end exactly on the boundary, not past it...
        reader->page = reader->page->next;
        reader->i_byte_in_page = sizeof(Push_Buffer::Page_Header);
    }
}
