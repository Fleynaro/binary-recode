// Purpose: Builds a small PE Listing that exposes Ghidra's constant-propagation reference at an unowned leaf return.
// A relocation-backed pointer table lets Reference disassemble a LEA/RET function without making it a Function;
// Constant Reference Analysis must then place the returned string reference even though no Function owns the code.

/// Volatile state keeps the entry point's pointer-table read visible after optimization.
extern "C" volatile unsigned long long reference_unowned_return_sink = 0ULL;

/// Padded literal returned by the unowned LEA/RET leaf; the three zero bytes distinguish Reference's exact extent from
/// the standalone ASCII Strings analyzer's four-byte end alignment.
extern "C" __declspec(dllexport) __declspec(align(4)) const char reference_unowned_return_text[12] = "iostream";

/// Independent string target keeps the pointer run mixed, so Create Address Tables delegates code discovery to
/// Reference instead of claiming every pointer entry as a function.
extern "C" __declspec(dllexport) const char reference_unowned_return_table_text[] = "table-seed";

/// Leaf target used only by the relocation-backed table; it deliberately has no call site and returns a pointer.
extern "C" __declspec(noinline) const char* reference_unowned_return_leaf() noexcept {
    return reference_unowned_return_text;
}

#pragma section(".rdata$unownedret", read)

/// Mixed code/string pointer run that makes the leaf visible to Create Address Tables and Reference.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$unownedret")) const void*
    reference_unowned_return_table[] = {
        reinterpret_cast<const void*>(&reference_unowned_return_leaf),
        static_cast<const void*>(reference_unowned_return_table_text),
};

/// Deterministic zero bytes terminate the pointer run without depending on linker padding.
extern "C" __declspec(allocate(".rdata$unownedret")) const unsigned char reference_unowned_return_sentinel[8] = {};

/// PE entry point reads the table but never calls its code entry, preserving the target's unowned Listing state.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_unowned_return_entry() {
    const void* selected = reference_unowned_return_table[reference_unowned_return_sink & 1ULL];
    reference_unowned_return_sink = selected != nullptr ? reference_unowned_return_sink + 1ULL : 0ULL;
}
