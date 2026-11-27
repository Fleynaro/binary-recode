// Module purpose: Builds a mixed pointer table that exposes an unowned backward JMP located between two known
// function boundaries. Its destination precedes the previous function and has no export, unwind row, or prologue.

extern "C" void reference_shared_return_boundary_source() noexcept;

extern "C" __declspec(dllexport) const char reference_shared_return_boundary_string[] =
    "reference-shared-return-boundary";

#pragma section(".rdata$srbd", read)

/// Exposes the hidden jump source through a mixed code/string pointer table for Reference discovery.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$srbd")) const void*
    reference_shared_return_mixed_table[] = {
        reinterpret_cast<const void*>(&reference_shared_return_boundary_source),
        static_cast<const void*>(reference_shared_return_boundary_string),
    };

/// Terminates the pointer run so both Ghidra and native address-table discovery observe the same two entries.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$srbd")) const unsigned char
    reference_shared_return_boundary_sentinel[] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
