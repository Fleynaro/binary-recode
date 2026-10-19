// Fixture purpose: reproduces table boundaries from CTA-created data references and direct memory reads in code
// reached through an earlier table. This checks that disassembly-derived references are available during CTA scanning.

using reference_boundary_target = void (*)();

extern "C" volatile unsigned long long reference_boundary_fixture_sink = 0;
extern "C" volatile reference_boundary_target reference_boundary_function_sink = nullptr;

#pragma section(".rdata$A", read)
#pragma section(".rdata$AA", read)
#pragma section(".rdata$AB", read)
#pragma section(".rdata$B", read)
#pragma section(".rdata$C", read)

// Provides the first distinct executable target for both pointer-run candidates.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_boundary_target_one() {
    reference_boundary_fixture_sink = 0x11111111ULL;
}

// Provides the second executable target needed to reach Ghidra's two-entry table floor.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_boundary_target_two() {
    reference_boundary_fixture_sink = 0x22222222ULL;
}

// Provides the first target after each candidate table's referenced interior cell.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_boundary_target_three() {
    reference_boundary_fixture_sink = 0x33333333ULL;
}

// Provides the second target after each candidate table's referenced interior cell.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_boundary_target_four() {
    reference_boundary_fixture_sink = 0x44444444ULL;
}

// Supplies four valid pointer cells; a data-table or instruction reference to cell two must split this run.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$B")) const reference_boundary_target
    fixture_candidate_table[] = {
        reference_boundary_target_one,
        reference_boundary_target_two,
        reference_boundary_target_three,
        reference_boundary_target_four,
    };

// Supplies a separate four-entry table so its code-reference boundary can be asserted independently.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$C")) volatile const reference_boundary_target
    fixture_instruction_candidate_table[] = {
        reference_boundary_target_one,
        reference_boundary_target_two,
        reference_boundary_target_three,
        reference_boundary_target_four,
    };

// Reads candidate cell two directly, causing Ghidra disassembly to create an incoming READ reference to that cell.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_boundary_read_interior_cell() {
    reference_boundary_function_sink = fixture_instruction_candidate_table[2];
}

// Materializing this table creates a data reference to candidate_table[2] before CTA scans that later pointer run.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$A")) const reference_boundary_target
    fixture_source_table[] = {
        reference_boundary_target_one,
        reference_boundary_target_two,
        reinterpret_cast<reference_boundary_target>(&fixture_candidate_table[2]),
    };

// Makes CTA reach and disassemble the reader before it scans the later instruction-referenced pointer run.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$AA")) const reference_boundary_target
    fixture_instruction_source_table[] = {
        reference_boundary_read_interior_cell,
        reference_boundary_target_one,
    };

// Separates the source pointer table from the later candidate run.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$A")) const reference_boundary_target
    fixture_table_separator = nullptr;

// Separates the instruction source table from the instruction-referenced candidate run.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$AB")) const reference_boundary_target
    fixture_instruction_table_separator = nullptr;

// Keeps the fixture entry deterministic without executing either diagnostic pointer-table reference.
extern "C" __declspec(noinline) void reference_boundary_fixture_entry() {
    reference_boundary_fixture_sink ^= static_cast<unsigned long long>(fixture_source_table[0] != nullptr);
}
