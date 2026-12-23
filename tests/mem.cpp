bool
test_memory()
{
    uint byte_count = Max(KILOBYTES(16), CONST::cBytesMinimumRegion);
    u8* buffer = new u8[byte_count];

    Memory_Region program_memory = BeginRootMemory_Region(buffer, byte_count);
    DoTest(program_memory);

    u8* memory0 = (u8*)allocate(program_memory, 135);
    u8* memory1 = (u8*)allocate(program_memory, 206);
    u8* memory2 = (u8*)allocate(program_memory, 112);

    // NOTE - These tests will change once alignment is implemented!

    DoTest(memory0 == (u8*)program_memory + sizeof(Memory_Region_Header));
    DoTest(memory1 - memory0 == 135);
    DoTest(memory2 - memory1 == 206);

    DoTest(g_new_count == 1);

    u8* memory_overflow = (u8*)allocate(program_memory, (uint)KILOBYTES(32));
    DoTest(g_new_count == 2);

    DoTest(mem_region_end(program_memory));
    DoTestAuditLeaks();
    AllTestsPass();
}
