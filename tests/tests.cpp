// TODO
// - Add meaningful error codes to the OpenDdl lib (basically each goto LError should have its own code)
// - Add tests with malformed input and test that we get the error code we'd expect
// - Add test

#include <cstdio>
#include <cstdlib>

#include "../common.h"


//
// Convenience utilities for tests
//

#define DoTest(EXPRESSION)                                              \
    do {                                                                \
        if (!(EXPRESSION)) {                                            \
            fprintf(stderr, "FAILED: %s(%d): %s\n", __FILE__, __LINE__, #EXPRESSION); \
            return false;                                               \
        }                                                               \
    } while (0)

#define AllTestsPass() printf("PASSED: %s\n", __FILE__); return true;

//
// Test runner
//

int g_new_count;
int g_delete_count;

void* operator new[](std::size_t byte_count)
{
    g_new_count++;
    return malloc(byte_count);
}

void operator delete[](void* ptr)
{
    g_delete_count++;
    return free(ptr);
}

#define DoTestAuditLeaks() do { DoTest(g_new_count == g_delete_count); } while(0)

#include "mem.cpp"
#include "array.cpp"

int main()
{
    printf("\n");
    fflush(stdout);

    int test_count = 0;
    int pass_count = 0;

#define RunTest(TEST) pass_count += TEST(); test_count++;

    RunTest(test_memory);
    RunTest(test_dyn_array);

#undef RunTest

    fflush(stderr);

    printf("\n");

    if (pass_count == test_count)
    {
        printf("All tests PASSED\n");
    }
    else
    {
        printf("!! Some tests FAILED !!\n");
    }

    int fail_count = test_count - pass_count;
    printf("(%d passed, %d failed, %d total)\n", pass_count, fail_count, test_count);


    return 0;
}
