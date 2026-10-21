// Module purpose: Builds a mixed-pointer PE whose hidden tail-jump source and destination have no export or unwind
// metadata. It isolates whether an instruction-only Reference discovery can make Shared Return Calls create an
// otherwise unknown destination, which is the key distinction from the companion seeded-target fixture.

extern "C" volatile unsigned long long reference_shared_return_gap_sink = 0ULL;
extern "C" void reference_shared_return_gap_source() noexcept;

extern "C" __declspec(dllexport) const char reference_shared_return_gap_string[] =
    "reference-shared-return-gap";

#pragma section(".rdata$srptr", read)

/// Exposes the hidden jump source beside ordinary data so Reference must handle a mixed CTA table.
/// @return No value; the exported table remains as initialized read-only image data.
/// @pre The MASM companion defines the source without a function export or runtime-function record.
/// @post The source is discoverable as a pointer target but is not a control-flow successor of the entry.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$srptr")) const void*
    reference_shared_return_gap_table[] = {
        reinterpret_cast<const void*>(&reference_shared_return_gap_source),
        static_cast<const void*>(reference_shared_return_gap_string),
    };

/// Stops table scanning at a deterministic zero row after the mixed code/string entries.
/// @return No value; the sentinel contributes no executable target or printable string.
/// @pre The linker places the sentinel immediately after the two-pointer table subsection.
/// @post Both analyzers inspect an identical relocation run across reproducible builds.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$srptr")) const unsigned char
    reference_shared_return_gap_sentinel[] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

/// Provides one ordinary entry point that reads the table without calling either hidden assembly routine.
/// @return No value; the volatile state keeps the relocation-bearing table live in the PE.
/// @pre The linker uses this function as the image entry point.
/// @post Initial entry traversal has no control-flow path into the hidden jump source or destination.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_shared_return_gap_entry() noexcept {
    const auto* selected = reference_shared_return_gap_table[reference_shared_return_gap_sink & 1ULL];
    reference_shared_return_gap_sink = selected != nullptr ? reference_shared_return_gap_sink + 1ULL : 0ULL;
}
