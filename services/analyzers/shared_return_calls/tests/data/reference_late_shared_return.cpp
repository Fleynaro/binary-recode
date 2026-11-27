// Module purpose: Builds a CRT-free PE whose mixed pointer table exposes two hidden jump sources late in analysis.
// One source targets an existing function and selects its Shared Return scan interval; the other jumps backward into
// unowned code inside that same interval, isolating whether Reference's deferred disassembly changes event scope.

extern "C" volatile unsigned long long reference_late_shared_return_sink = 0ULL;
extern "C" void reference_late_shared_return_known_source() noexcept;
extern "C" void reference_late_shared_return_gap_source() noexcept;

extern "C" __declspec(dllexport) const char reference_late_shared_return_marker[] =
    "reference-late-shared-return";

#pragma section(".rdata$late", read)

/// Keeps both hidden code pointers beside a string so Create Address Tables and Reference discover them from data.
/// @return No value; the exported mixed table remains initialized read-only image data.
/// @pre The MASM companion defines both sources without function exports or unwind records.
/// @post Reference sees both source addresses from one relocation-backed table and the string terminates code entries.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$late")) const void*
    reference_late_shared_return_mixed_table[] = {
        reinterpret_cast<const void*>(&reference_late_shared_return_known_source),
        reinterpret_cast<const void*>(&reference_late_shared_return_gap_source),
        static_cast<const void*>(reference_late_shared_return_marker),
    };

/// Stops pointer-table scanning after its two executable addresses and marker string.
/// @return No value; zero bytes remain in the image after the relocation-backed table.
/// @pre The linker keeps this exported object in the same read-only subsection as the table.
/// @post Table scanners have a deterministic non-pointer terminator rather than unrelated section padding.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$late")) const unsigned char
    reference_late_shared_return_sentinel[] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

/// Preserves the mixed pointer table while providing a reachable PE entry point with no path to either hidden source.
/// @return No value; the volatile sink records a stable read of the table.
/// @pre The linker selects this routine as the image entry and the table has at least two code pointers.
/// @post Initial entry-point disassembly cannot discover either jump source by control flow.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_late_shared_return_entry() noexcept {
    const auto* selected = reference_late_shared_return_mixed_table[reference_late_shared_return_sink & 1ULL];
    reference_late_shared_return_sink = selected != nullptr ? reference_late_shared_return_sink + 1ULL : 0ULL;
}
