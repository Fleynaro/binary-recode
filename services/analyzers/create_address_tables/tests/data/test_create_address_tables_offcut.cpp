// Purpose: Builds a minimal PE32+ pointer table with a deliberate pointer into the middle of a defined data unit.
// Ghidra's AddressTableAnalyzer must stop the table before that offcut target, giving the native analyzer a small
// executable fixture for the target-CodeUnit boundary rule that GTA5's reference-table diagnostics implicated.

// The first two destinations are valid executable table elements and the fourth keeps the run long enough to make
// truncation observable. The third destination points one byte into fixture_offcut_target_data.

extern "C" volatile unsigned long long offcut_fixture_sink = 0;

#pragma section(".rdata$a_data", read)
#pragma section(".rdata$b_table", read)

// Provides the first valid executable address stored in the offcut fixture table.
extern "C" __declspec(dllexport) __declspec(noinline) void offcut_target_one() {
    offcut_fixture_sink = 0x11111111ULL;
}

// Provides the second valid executable address stored in the offcut fixture table.
extern "C" __declspec(dllexport) __declspec(noinline) void offcut_target_two() {
    offcut_fixture_sink = 0x22222222ULL;
}

// Provides a final valid executable address after the deliberately invalid data offcut.
extern "C" __declspec(dllexport) __declspec(noinline) void offcut_target_four() {
    offcut_fixture_sink = 0x44444444ULL;
}

// Supplies a stable, exported data unit so the Ghidra probe can define one Listing object before CTA runs.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$a_data")) const char
    fixture_offcut_target_data[] = "offcut-target";

using offcut_table_target = void (*)();

// Keeps four relocation-backed pointer cells contiguous while the third resolves inside the data array above.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$b_table")) const offcut_table_target
    fixture_offcut_table[] = {
        offcut_target_one,
        offcut_target_two,
        reinterpret_cast<offcut_table_target>(fixture_offcut_target_data + 1),
        offcut_target_four,
    };

// Supplies the linker entry point without executing the intentionally invalid table destination.
extern "C" __declspec(noinline) void offcut_fixture_entry() {
    offcut_fixture_sink ^= static_cast<unsigned char>(fixture_offcut_target_data[0]);
}
