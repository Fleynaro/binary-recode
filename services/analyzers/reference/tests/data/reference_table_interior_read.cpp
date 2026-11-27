// PE fixture that couples a CTA pointer-to-string cell with instruction reads from the string base and interior.
// It exposes callback ordering bugs where Reference claims the table target before its code target is disassembled.

extern "C" volatile unsigned long long reference_interior_read_sink = 0ULL;

extern "C" __declspec(dllexport) const volatile char reference_table_interior_string[] = {
    'r', 'e', 'f', 'e', 'r', 'e', 'n', 'c', 'e', '-', 't', 'a', 'b', 'l', 'e', '-', 'i', 'n', 't', 'e', 'r',
    'i', 'o', 'r', '-', 'r', 'e', 'a', 'd', '!', '\0'};

// Force real reads at the base and ten-byte interior so both runtimes must reconcile the same candidate range.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_table_interior_code_target() {
    const auto base_character = static_cast<unsigned char>(reference_table_interior_string[0]);
    const auto interior_character = static_cast<unsigned char>(reference_table_interior_string[10]);
    reference_interior_read_sink = base_character + interior_character;
}

#pragma section(".rdata$refptr", read)

// The mixed table makes Reference, rather than an all-code table shortcut, discover the code target.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr")) const void*
    reference_table_interior_mixed_table[] = {
        reinterpret_cast<const void*>(&reference_table_interior_code_target),
        static_cast<const void*>(const_cast<const char*>(reference_table_interior_string)),
    };

// A zero cell terminates the relocatable pointer run without relying on linker padding.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr")) const unsigned char
    reference_table_interior_sentinel[] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

// Keep a valid image entry point without directly calling the code target under test.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_table_interior_entry_point() {
    const auto selected = reference_table_interior_mixed_table[reference_interior_read_sink & 1ULL];
    reference_interior_read_sink = selected != nullptr ? reference_interior_read_sink + 1ULL : 0ULL;
}
