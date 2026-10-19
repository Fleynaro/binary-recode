// Module purpose: Builds a PE whose exported but unreachable function is present only through its .pdata runtime row.
// The function embeds an ASCII-looking immediate so the matched Create Address Tables, Reference, and ASCII Strings
// run can prove whether loader-seeded function placeholders are decoded before string discovery.

extern "C" volatile unsigned long long reference_pdata_sink = 0ULL;

/// Keeps a multi-instruction, unwind-backed target in the image without making it reachable from the entry point.
/// @param input Value mixed into a volatile local so MSVC emits a stack-backed function body and an x64 .pdata row.
/// @return The computed local value after the function performs an unrelated volatile write.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned long long reference_pdata_code_target(
    unsigned long long input) {
    volatile unsigned long long stack_value = input ^ 0x123456789ABCDEF0ULL;
    reference_pdata_sink = 0x006E776F6E6B6E55ULL;
    return stack_value;
}

#pragma section(".rdata$pdptr", read)

/// Gives Create Address Tables a mixed table whose code pointer names the unwind-backed provider stub.
extern "C" __declspec(dllexport) const char reference_pdata_table_text[] = "pdata-code-target-table";

/// Keeps one executable target and one ordinary string in the same relocation-backed pointer run.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$pdptr")) const void*
    reference_pdata_mixed_table[] = {
        reinterpret_cast<const void*>(&reference_pdata_code_target),
        static_cast<const void*>(reference_pdata_table_text),
    };

/// Prevents following unrelated adjacent relocation bytes as part of the pointer run.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$pdptr")) const unsigned char
    reference_pdata_table_sentinel[] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

/// Supplies a valid executable entry point without calling the isolated .pdata target.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_pdata_entry_point() {
    reference_pdata_sink = reference_pdata_sink + 1ULL;
}
