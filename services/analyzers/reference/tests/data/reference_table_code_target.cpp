// MSVC x64 fixture for Ghidra Reference's CTA-scoped pointer-to-code path.
// The mixed pointer table prevents Create Address Tables from disassembling every entry itself, so Reference must
// process its table-cell source range, recognize the executable target, and schedule code without creating a function.

extern "C" volatile unsigned long long reference_table_sink = 0ULL;

#pragma section(".rdata$refptr", read)

// This valid multi-instruction target is reachable only through the mixed data pointer table during the selected run.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_table_code_target() {
    reference_table_sink = reference_table_sink + 0x1234ULL;
}

// The explicit three-byte zero suffix makes the reference candidate unaligned while keeping a later ASCII pass free
// to prove whether it can widen an already-defined string at the same start.
extern "C" __declspec(dllexport) const char reference_table_string[] = {
    'r', 'e', 'f', 'e', 'r', 'e', 'n', 'c', 'e', '-', 't', 'a', 'b', 'l', 'e', '-', 'c', 'o', 'd', 'e', '-',
    't', 'a', 'r', 'g', 'e', 't', '!', '\0', '\0', '\0', '\0'};

// Store one code address and one string address in the same relocation-bearing pointer run.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr")) const void* reference_mixed_table[] = {
    reinterpret_cast<const void*>(&reference_table_code_target),
    static_cast<const void*>(reference_table_string),
};

// Terminate table recognition deterministically without relying on unrelated linker padding bytes.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr")) const unsigned char
    reference_mixed_table_sentinel[] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

// Provide the PE entry point while keeping the code target reachable only through table analysis.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_table_entry_point() {
    const void* selected = reference_mixed_table[reference_table_sink & 1ULL];
    reference_table_sink = selected != nullptr ? reference_table_sink + 1ULL : 0ULL;
}
