inline int u64_compare(u64 const& lhs, u64 const& rhs) { return (lhs > rhs) - (lhs < rhs); }
inline int u32_compare(u32 const& lhs, u32 const& rhs) { return (lhs > rhs) - (lhs < rhs); }
inline int u16_compare(u16 const& lhs, u16 const& rhs) { return (lhs > rhs) - (lhs < rhs); }
inline int u8_compare(u8 const& lhs, u8 const& rhs) { return (lhs > rhs) - (lhs < rhs); }
inline int i64_compare(i64 const& lhs, i64 const& rhs) { return (lhs > rhs) - (lhs < rhs); }
inline int i32_compare(i32 const& lhs, i32 const& rhs) { return (lhs > rhs) - (lhs < rhs); }
inline int i16_compare(i16 const& lhs, i16 const& rhs) { return (lhs > rhs) - (lhs < rhs); }
inline int i8_compare(i8 const& lhs, i8 const& rhs) { return (lhs > rhs) - (lhs < rhs); }

// NOTE - does not correctly handle NAN
inline int f32_compare(f32 const& lhs, f32 const& rhs) { return (lhs > rhs) - (lhs < rhs); }
inline int f64_compare(f64 const& lhs, f64 const& rhs) { return (lhs > rhs) - (lhs < rhs); }

// NOTE - If not found, returns a negative value that can be bit-flipped with ~
//    to find the index that the item *should* go into to keep the list sorted
template <typename T, typename FN_COMPARATOR>
function int
binary_search(Slice<T> sorted, T const& item, int i_low, int i_high, FN_COMPARATOR compare)
{
    if (sorted.count <= 0)
        return ~0;

    i_low = clamp(i_low, 0, sorted.count - 1);
    i_high = clamp(i_high, 0, sorted.count - 1); // NOTE - i_high is inclusive! Hmm should it be?

    while (i_high >= i_low)
    {
        int i_candidate = (i_low + i_high) / 2;
        T* candidate = sorted.items + i_candidate;

        int compare_result = compare(item, *candidate);
        if (compare_result == 0)
            return i_candidate;

        if (compare_result > 0)
        {
            i_low = i_candidate + 1;
        }
        else if (compare_result < 0)
        {
            i_high = i_candidate - 1;
        }
    }

    int result = ~i_low;
    ASSERT(result < 0);
    return result;
}

template <typename T, typename FN_COMPARATOR>
function int
binary_search(Slice<T> sorted, T const& item, FN_COMPARATOR compare)
{
    int result = binary_search(sorted, item, 0, sorted.count - 1, compare);
    return result;
}

template <typename T, typename FN_COMPARATOR>
function void
array_insert_sorted(Dyn_Array<T>* array, T const& item, FN_COMPARATOR compare)
{
    int index = binary_search(slice_create(*array), item, compare);
    if (index < 0)
    {
        index = ~index;
    }

    array_insert(array, item, index);
}

template <typename T, typename FN_COMPARATOR>
function void
bubble_sort(Slice<T> slice, FN_COMPARATOR compare)
{
    for (int i = 0; i < slice.count - 1; i++)
    {
        bool any_swapped = false;
        for (int j = 0; j < slice.count - 1 - i; j++)
        {
            T* t0 = slice + j;
            T* t1 = slice + j + 1;

            if (compare(*t0, *t1) > 0)
            {
                T temp = *t0;
                *t0 = *t1;
                *t1 = temp;
                any_swapped = true;
            }
        }

        // Early-out if we detect already sorted. Advantage of bubble sort! :)
        if (!any_swapped)
            return;
    }
}

template <typename T, typename FN_COMPARATOR, typename CONTEXT>
function void
bubble_sort(Slice<T> slice, FN_COMPARATOR compare, CONTEXT const& context)
{
    for (int i = 0; i < slice.count - 1; i++)
    {
        bool any_swapped = false;
        for (int j = 0; j < slice.count - 1 - i; j++)
        {
            T* t0 = slice + j;
            T* t1 = slice + j + 1;

            if (compare(context, *t0, *t1) > 0)
            {
                T temp = *t0;
                *t0 = *t1;
                *t1 = temp;
                any_swapped = true;
            }
        }

        // Early-out if we detect already sorted. Advantage of bubble sort! :)
        if (!any_swapped)
            return;
    }
}

// User-provided swap function, so the context can sort parallel arrays in 1 sort call
template <typename T, typename FN_COMPARATOR, typename CONTEXT, typename FN_SWAP>
function void
bubble_sort(Slice<T> slice, FN_COMPARATOR compare, FN_SWAP swap, CONTEXT const& context)
{
    for (int i = 0; i < slice.count - 1; i++)
    {
        bool any_swapped = false;
        for (int j = 0; j < slice.count - 1 - i; j++)
        {
            T* t0 = slice + j;
            T* t1 = slice + j + 1;

            if (compare(context, *t0, *t1) > 0)
            {
                swap(context, j, j + 1);
                any_swapped = true;
            }
        }

        // Early-out if we detect already sorted. Advantage of bubble sort! :)
        if (!any_swapped)
            return;
    }
}

template <typename T, typename FN_COMPARATOR>
function void
bubble_sort(Dyn_Array<T>* array, FN_COMPARATOR compare)
{
    bubble_sort(slice_create(*array), compare);
}

template <typename T, typename FN_COMPARATOR>
function void
bubble_sort(T* items, int count, FN_COMPARATOR compare)
{
    bubble_sort(slice_create(items, count), compare);
}

template <typename T, typename FN_COMPARATOR>
function void
bubble_sort_by_ptr(Slice<T> slice, FN_COMPARATOR compare)
{
    for (int i = 0; i < slice.count - 1; i++)
    {
        bool any_swapped = false;
        for (int j = 0; j < slice.count - 1 - i; j++)
        {
            T* t0 = slice + j;
            T* t1 = slice + j + 1;

            if (compare(t0, t1) > 0)
            {
                T temp = *t0;
                *t0 = *t1;
                *t1 = temp;
                any_swapped = true;
            }
        }

        // Early-out if we detect already sorted. Advantage of bubble sort! :)
        if (!any_swapped)
            return;
    }
}

template <typename T, typename FN_COMPARATOR>
function void
bubble_sort_by_ptr(Dyn_Array<T>* array, FN_COMPARATOR compare)
{
    // NOTE - The array param technically doesn't need to be a pointer, but since
    //  we are potentially modifying the items array, a pointer communicates the intent better.

    bubble_sort_by_ptr(slice_create(*array), compare);
}

template <typename T, typename FN_COMPARATOR>
function void
bubble_sort_by_ptr(T* items, int count, FN_COMPARATOR compare)
{
    bubble_sort_by_ptr(slice_create(items, count), compare);
}
