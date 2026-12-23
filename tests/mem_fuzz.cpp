// mem_fuzz.cpp -- fuzz harness for mem_alloc.h
//
// Runs a deterministic random sequence of tracked/untracked allocations, frees, reallocs,
// and child region begin/end/reset, with:
//  - mem_region_validate(..) after every operation (whole-region invariant audit)
//  - fill-pattern verification to catch overlapping or clobbered allocations
//  - MIN_ALIGN alignment checks on every returned pointer
//  - system allocate/free balance check at the end (leak check)
//
// Build (the second /I must point at any project root containing lib\stb, for string.h):
//   cl /nologo /std:c++20 /O2 /W3 /Zi /I .. /I W:\detective mem_fuzz.cpp
//
// Usage:
//   mem_fuzz [seed] [op_count]
//
// On failure, prints the seed and op index. To debug: rebuild with /DENABLE_ASSERT=1 and
// re-run the failing seed under a debugger; execution breaks at the exact violated
// invariant inside mem_region_validate.

#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifndef BUILD_DEBUG
 #define BUILD_DEBUG 1
#endif
#ifndef ENABLE_ASSERT
 #define ENABLE_ASSERT 0    // Off by default so invariant violations report seed/op instead of __debugbreak
#endif

#include "../core.h"

// --- Failure reporting

static u64 g_seed;
static i64 g_iop = -1;

#define FUZZ_CHECK(EXPRESSION) \
    do { if (!(EXPRESSION)) { \
        fprintf(stderr, "mem_fuzz FAILED (seed=%llu, op=%lld): %s\n    at %s:%d\n", \
            (unsigned long long)g_seed, (long long)g_iop, #EXPRESSION, __FILE__, __LINE__); \
        exit(1); \
    } } while (0)

// --- System allocator wrappers (counted, for the end-of-run leak check)

static int g_system_allocate_count;
static int g_system_free_count;

static void* fuzz_system_allocate(uintptr byte_count) { g_system_allocate_count++; return malloc(byte_count); }
static void* fuzz_system_reallocate(void* p, uintptr byte_count) { return realloc(p, byte_count); }
static void fuzz_system_free(void* p) { g_system_free_count++; free(p); }

// --- Deterministic PRNG (xorshift64)

static u64 g_rng;

static u64
rng_u64()
{
    u64 x = g_rng;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    g_rng = x;
    return x;
}

static u32
rng_range(u32 count) // [0, count)
{
    return (u32)(rng_u64() % count);
}

// --- Model of what we expect the allocator to hold

struct Fuzz_Alloc
{
    void* ptr;
    uintptr byte_count;     // As requested (allocator may hold more)
    u8 fill;
    bool tracked;
};

static int constexpr MAX_REGIONS = 8;
static int constexpr MAX_ALLOCS = 1024;

struct Fuzz_Region
{
    Memory_Region region;
    int parent;             // Index into g_regions; -1 for root
    bool live;
    int alloc_count;
    Fuzz_Alloc allocs[MAX_ALLOCS];
};

static Fuzz_Region g_regions[MAX_REGIONS];

// Allocations made with a null region (routed straight to the system allocator)
static int constexpr MAX_RAW_ALLOCS = 256;
static Fuzz_Alloc g_raw_allocs[MAX_RAW_ALLOCS];
static int g_raw_alloc_count;

static bool
check_pattern(void const* ptr, uintptr byte_count, u8 expected)
{
    u8 const* bytes = (u8 const*)ptr;
    for (uintptr i = 0; i < byte_count; i++)
    {
        if (bytes[i] != expected)
            return false;
    }
    return true;
}

// Drop a region and all of its descendants from the model (their memory is gone)
static void
drop_region_records(int iregion)
{
    g_regions[iregion].live = false;
    g_regions[iregion].region = nullptr;
    g_regions[iregion].alloc_count = 0;

    for (int i = 0; i < MAX_REGIONS; i++)
    {
        if (g_regions[i].live && g_regions[i].parent == iregion)
        {
            drop_region_records(i);
        }
    }
}

// After mem_region_reset: the region survives, its allocations and children do not
static void
drop_region_contents(int iregion)
{
    g_regions[iregion].alloc_count = 0;

    for (int i = 0; i < MAX_REGIONS; i++)
    {
        if (g_regions[i].live && g_regions[i].parent == iregion)
        {
            drop_region_records(i);
        }
    }
}

static int
pick_live_region()
{
    int candidates[MAX_REGIONS];
    int count = 0;
    for (int i = 0; i < MAX_REGIONS; i++)
    {
        if (g_regions[i].live)
        {
            candidates[count++] = i;
        }
    }
    return candidates[rng_range(count)];    // Root is always live, so count >= 1
}

// Random tracked allocation in the region, or -1
static int
pick_tracked_alloc(Fuzz_Region* fuzz_region)
{
    if (fuzz_region->alloc_count == 0)
        return -1;

    int start = rng_range(fuzz_region->alloc_count);
    for (int i = 0; i < fuzz_region->alloc_count; i++)
    {
        int candidate = (start + i) % fuzz_region->alloc_count;
        if (fuzz_region->allocs[candidate].tracked)
            return candidate;
    }
    return -1;
}

static void
verify_all_patterns()
{
    for (int i = 0; i < MAX_REGIONS; i++)
    {
        if (!g_regions[i].live)
            continue;

        for (int j = 0; j < g_regions[i].alloc_count; j++)
        {
            Fuzz_Alloc* alloc = &g_regions[i].allocs[j];
            FUZZ_CHECK(check_pattern(alloc->ptr, alloc->byte_count, alloc->fill));
        }
    }

    for (int i = 0; i < g_raw_alloc_count; i++)
    {
        FUZZ_CHECK(check_pattern(g_raw_allocs[i].ptr, g_raw_allocs[i].byte_count, g_raw_allocs[i].fill));
    }
}

static uintptr
random_alloc_size()
{
    if (rng_range(100) < 5)
        return rng_range((u32)KILOBYTES(64));   // Occasionally big, to force overflow chunks
    return rng_range(1000);
}

int
main(int argc, char** argv)
{
    g_seed = (argc > 1) ? strtoull(argv[1], nullptr, 10) : 1234;
    i64 op_count = (argc > 2) ? atoll(argv[2]) : 100000;

    MEM::system_allocate = fuzz_system_allocate;
    MEM::system_reallocate = fuzz_system_reallocate;
    MEM::system_free = fuzz_system_free;

    g_rng = g_seed ? g_seed : 1;

    printf("mem_fuzz: seed=%llu ops=%lld\n", (unsigned long long)g_seed, (long long)op_count);

    // --- Root region on a system-allocated buffer

    uintptr root_byte_count = KILOBYTES(64);
    u8* root_buffer = (u8*)fuzz_system_allocate(root_byte_count);
    g_regions[0].region = mem_region_init(root_buffer, root_byte_count, nullptr, "root");
    g_regions[0].parent = -1;
    g_regions[0].live = true;
    FUZZ_CHECK(mem_region_validate(g_regions[0].region));

    i64 stat_allocs = 0;
    i64 stat_frees = 0;
    i64 stat_reallocs = 0;
    i64 stat_grows_in_place = 0;
    i64 stat_regions = 0;

    for (g_iop = 0; g_iop < op_count; g_iop++)
    {
        u32 op = rng_range(100);
        int iregion = pick_live_region();
        Fuzz_Region* fuzz_region = &g_regions[iregion];

        if (op < 42)
        {
            // --- Allocate (tracked if op < 28, untracked otherwise)

            if (fuzz_region->alloc_count < MAX_ALLOCS)
            {
                bool tracked = (op < 28);
                uintptr byte_count = random_alloc_size();
                if (!tracked && byte_count == 0)
                {
                    byte_count = 1;
                }

                CTZ ctz = (rng_range(4) == 0) ? CTZ::YES : CTZ::NO;

                void* ptr = tracked ?
                    allocate_tracked(fuzz_region->region, byte_count, ctz) :
                    allocate(fuzz_region->region, byte_count, ctz);

                FUZZ_CHECK(ptr != nullptr);
                FUZZ_CHECK(((uintptr)ptr & (MEM::BYTE_COUNT::MIN_ALIGN - 1)) == 0);
                if ((bool)ctz)
                {
                    FUZZ_CHECK(check_pattern(ptr, byte_count, 0));
                }

                u8 fill = (u8)rng_u64();
                memset(ptr, fill, byte_count);

                Fuzz_Alloc* alloc = &fuzz_region->allocs[fuzz_region->alloc_count++];
                *alloc = { ptr, byte_count, fill, tracked };
                stat_allocs++;
            }
        }
        else if (op < 62)
        {
            // --- Free a tracked allocation

            int ialloc = pick_tracked_alloc(fuzz_region);
            if (ialloc >= 0)
            {
                Fuzz_Alloc* alloc = &fuzz_region->allocs[ialloc];
                FUZZ_CHECK(check_pattern(alloc->ptr, alloc->byte_count, alloc->fill));

                free_tracked_allocation(fuzz_region->region, alloc->ptr);

                *alloc = fuzz_region->allocs[--fuzz_region->alloc_count];
                stat_frees++;
            }
        }
        else if (op < 76)
        {
            // --- Reallocate a tracked allocation

            int ialloc = pick_tracked_alloc(fuzz_region);
            if (ialloc >= 0)
            {
                Fuzz_Alloc* alloc = &fuzz_region->allocs[ialloc];
                FUZZ_CHECK(check_pattern(alloc->ptr, alloc->byte_count, alloc->fill));

                uintptr byte_count_new = random_alloc_size();
                void* ptr_new = reallocate_tracked(fuzz_region->region, alloc->ptr, byte_count_new);

                FUZZ_CHECK(ptr_new != nullptr);
                FUZZ_CHECK(((uintptr)ptr_new & (MEM::BYTE_COUNT::MIN_ALIGN - 1)) == 0);

                // Old contents must survive up to min(old, new) size
                uintptr byte_count_surviving = min(alloc->byte_count, byte_count_new);
                FUZZ_CHECK(check_pattern(ptr_new, byte_count_surviving, alloc->fill));

                if (ptr_new == alloc->ptr && byte_count_new > alloc->byte_count)
                {
                    stat_grows_in_place++;      // Includes grows covered by lump slack
                }

                u8 fill = (u8)rng_u64();
                memset(ptr_new, fill, byte_count_new);

                *alloc = { ptr_new, byte_count_new, fill, true };
                stat_reallocs++;
            }
        }
        else if (op < 82)
        {
            // --- Begin a child region

            int islot = -1;
            for (int i = 0; i < MAX_REGIONS; i++)
            {
                if (!g_regions[i].live) { islot = i; break; }
            }

            if (islot >= 0)
            {
                uintptr byte_budget = 512 + rng_range((u32)KILOBYTES(8));
                Memory_Region child = mem_region_begin(fuzz_region->region, byte_budget, "child");

                FUZZ_CHECK(child != nullptr);
                FUZZ_CHECK(((uintptr)child & (MEM::BYTE_COUNT::MIN_ALIGN - 1)) == 0);

                g_regions[islot].region = child;
                g_regions[islot].parent = iregion;
                g_regions[islot].live = true;
                g_regions[islot].alloc_count = 0;
                stat_regions++;
            }
        }
        else if (op < 88)
        {
            // --- End a random child region (never the root)

            int candidates[MAX_REGIONS];
            int count = 0;
            for (int i = 0; i < MAX_REGIONS; i++)
            {
                if (g_regions[i].live && g_regions[i].parent >= 0)
                {
                    candidates[count++] = i;
                }
            }

            if (count > 0)
            {
                int iend = candidates[rng_range(count)];
                FUZZ_CHECK(mem_region_end(g_regions[iend].region));
                drop_region_records(iend);
            }
        }
        else if (op < 92)
        {
            // --- Reset a region (keeps the region, kills its contents and children)

            FUZZ_CHECK(mem_region_reset(fuzz_region->region));
            drop_region_contents(iregion);
        }
        else if (op < 95)
        {
            // --- Null-region tracked alloc (routes to the system allocator)

            if (g_raw_alloc_count < MAX_RAW_ALLOCS)
            {
                uintptr byte_count = random_alloc_size();
                CTZ ctz = (rng_range(4) == 0) ? CTZ::YES : CTZ::NO;

                void* ptr = allocate_tracked(nullptr, byte_count, ctz);

                FUZZ_CHECK(ptr != nullptr);
                FUZZ_CHECK(((uintptr)ptr & (MEM::BYTE_COUNT::MIN_ALIGN - 1)) == 0);
                if ((bool)ctz)
                {
                    FUZZ_CHECK(check_pattern(ptr, byte_count, 0));
                }

                u8 fill = (u8)rng_u64();
                memset(ptr, fill, byte_count);

                g_raw_allocs[g_raw_alloc_count++] = { ptr, byte_count, fill, true };
                stat_allocs++;
            }
        }
        else if (op < 97)
        {
            // --- Null-region free

            if (g_raw_alloc_count > 0)
            {
                int ialloc = rng_range(g_raw_alloc_count);
                Fuzz_Alloc* alloc = &g_raw_allocs[ialloc];
                FUZZ_CHECK(check_pattern(alloc->ptr, alloc->byte_count, alloc->fill));

                free_tracked_allocation(nullptr, alloc->ptr);

                *alloc = g_raw_allocs[--g_raw_alloc_count];
                stat_frees++;
            }
        }
        else if (op < 98)
        {
            // --- Null-region realloc

            if (g_raw_alloc_count > 0)
            {
                int ialloc = rng_range(g_raw_alloc_count);
                Fuzz_Alloc* alloc = &g_raw_allocs[ialloc];
                FUZZ_CHECK(check_pattern(alloc->ptr, alloc->byte_count, alloc->fill));

                uintptr byte_count_new = random_alloc_size();
                if (byte_count_new == 0)
                {
                    byte_count_new = 1;     // realloc(p, 0) semantics are murky; don't fuzz that
                }
                void* ptr_new = reallocate_tracked(nullptr, alloc->ptr, byte_count_new);

                FUZZ_CHECK(ptr_new != nullptr);
                FUZZ_CHECK(((uintptr)ptr_new & (MEM::BYTE_COUNT::MIN_ALIGN - 1)) == 0);

                uintptr byte_count_surviving = min(alloc->byte_count, byte_count_new);
                FUZZ_CHECK(check_pattern(ptr_new, byte_count_surviving, alloc->fill));

                u8 fill = (u8)rng_u64();
                memset(ptr_new, fill, byte_count_new);

                *alloc = { ptr_new, byte_count_new, fill, true };
                stat_reallocs++;
            }
        }
        else
        {
            // --- Verify every live allocation's fill pattern

            verify_all_patterns();
        }

        FUZZ_CHECK(mem_region_validate(g_regions[0].region));
    }

    // --- Final sweep, teardown, leak check

    verify_all_patterns();

    for (int i = 0; i < g_raw_alloc_count; i++)
    {
        free_tracked_allocation(nullptr, g_raw_allocs[i].ptr);
    }
    g_raw_alloc_count = 0;

    FUZZ_CHECK(mem_region_end(g_regions[0].region));
    FUZZ_CHECK(g_system_allocate_count == g_system_free_count);

    printf("mem_fuzz PASSED: %lld allocs, %lld frees, %lld reallocs (%lld grew in place), %lld child regions, %d system allocs (all freed)\n",
        (long long)stat_allocs, (long long)stat_frees, (long long)stat_reallocs, (long long)stat_grows_in_place,
        (long long)stat_regions, g_system_allocate_count);

    return 0;
}
