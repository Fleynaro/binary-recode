// Module purpose: Builds a CRT-free PE with two independent pointer tables that reveal hidden jump sources in separate reference batches.
// The tables divide the known-target jump from the unowned-target jump so native inline disassembly and Ghidra deferred commands
// can be compared for event-scope differences in Shared Return Calls.

extern "C" volatile unsigned long long reference_split_tables_shared_return_sink = 0ULL;
extern "C" void reference_late_shared_return_known_source() noexcept;
extern "C" void reference_late_shared_return_gap_source() noexcept;
extern "C" void reference_late_shared_return_known_target() noexcept;
extern "C" void reference_late_shared_return_next_boundary() noexcept;

extern "C" __declspec(dllexport) const char reference_split_tables_shared_return_marker_a[] =
    "split-reference-table-a";
extern "C" __declspec(dllexport) const char reference_split_tables_shared_return_marker_b[] =
    "split-reference-table-b";

#pragma section(".rdata$tabA", read)
#pragma section(".rdata$tabB", read)

/// Keeps the first independent relocation table recognizable with two code pointers and a terminating string marker.
/// @return No value; the exported table remains initialized read-only image data.
/// @pre The MASM companion defines the hidden source and known destination labels.
/// @post Create Address Tables and Reference can identify the table-A callback independently from table B.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$tabA")) const void*
    reference_split_tables_shared_return_table_a[] = {
        reinterpret_cast<const void*>(&reference_late_shared_return_known_source),
        reinterpret_cast<const void*>(&reference_late_shared_return_known_target),
        static_cast<const void*>(reference_split_tables_shared_return_marker_a),
    };

/// Keeps the second independent relocation table recognizable with a separate hidden source and boundary entry.
/// @return No value; the exported table remains initialized read-only image data.
/// @pre The MASM companion defines the hidden source and next scan boundary labels.
/// @post Reference can schedule table B after table A without merging their source-address sets.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$tabB")) const void*
    reference_split_tables_shared_return_table_b[] = {
        reinterpret_cast<const void*>(&reference_late_shared_return_gap_source),
        reinterpret_cast<const void*>(&reference_late_shared_return_next_boundary),
        static_cast<const void*>(reference_split_tables_shared_return_marker_b),
    };

/// Retains both independent pointer tables while keeping the PE entry point disconnected from their hidden jump sources.
/// @return No value; the volatile sink records stable reads from each exported table.
/// @pre Both tables contain at least two initialized code pointers and a string terminator entry.
/// @post Initial entry-point disassembly cannot discover either hidden jump source by control flow.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_split_tables_shared_return_entry() noexcept {
    const auto index = reference_split_tables_shared_return_sink & 1ULL;
    const auto* selected_a = reference_split_tables_shared_return_table_a[index];
    const auto* selected_b = reference_split_tables_shared_return_table_b[index];
    reference_split_tables_shared_return_sink = selected_a != nullptr && selected_b != nullptr
                                                   ? reference_split_tables_shared_return_sink + 1ULL
                                                   : 0ULL;
}
