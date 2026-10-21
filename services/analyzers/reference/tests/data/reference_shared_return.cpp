// Module purpose: Builds a small PE where a mixed pointer table exposes a hidden tail-jump instruction only to the
// Reference analyzer. The target routine has a loader-visible runtime-function record, while the source has no
// prologue or unwind row; this isolates whether Shared Return Calls sees code decoded by Reference inline or later.

extern "C" volatile unsigned long long reference_shared_return_sink = 0ULL;

extern "C" __declspec(dllexport) __declspec(noinline) void reference_shared_return_target() noexcept;
extern "C" void reference_shared_return_jump_source() noexcept;

extern "C" __declspec(dllexport) const char reference_shared_return_table_string[] =
    "reference-shared-return-table";

#pragma section(".rdata$srptr", read)

/// Holds one hidden executable target beside a string so Create Address Tables leaves code discovery to Reference.
/// @return No value; the exported table is retained as initialized PE read-only data.
/// @pre The linker resolves the assembly source address and the local marker string.
/// @post The table has one code pointer and one data pointer, preventing the all-code table fast path.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$srptr")) const void*
    reference_shared_return_mixed_table[] = {
        reinterpret_cast<const void*>(&reference_shared_return_jump_source),
        static_cast<const void*>(reference_shared_return_table_string),
    };

/// Terminates the relocation-backed pointer run without allowing adjacent linker padding to become another entry.
/// @return No value; the exported zero bytes remain mapped after the mixed pointer table.
/// @pre The linker places this symbol in the same read-only subsection as the table.
/// @post The next eight bytes are deterministic zeros for Ghidra and native table discovery.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$srptr")) const unsigned char
    reference_shared_return_table_sentinel[] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

/// Provides a reachable entry that reads one mixed-table slot without calling the hidden jump source.
/// @return No value; a volatile sink preserves the table read in the executable image.
/// @pre The linker selects this function as the PE entry point.
/// @post Initial entry-point traversal cannot reach the hidden jump source through control flow.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_shared_return_entry() noexcept {
    const auto* selected = reference_shared_return_mixed_table[reference_shared_return_sink & 1ULL];
    reference_shared_return_sink = selected != nullptr ? reference_shared_return_sink + 1ULL : 0ULL;
}

/// Supplies a loader-visible return target while keeping its body independent of the hidden jump-source path.
/// @return No value; a volatile update prevents the linker from discarding the function body.
/// @pre Shared Return Calls may inspect this routine after Reference decodes the source jump.
/// @post The function ends with a real return instruction and has a normal x64 runtime-function record.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_shared_return_target() noexcept {
    reference_shared_return_sink += 0x1234ULL;
}
