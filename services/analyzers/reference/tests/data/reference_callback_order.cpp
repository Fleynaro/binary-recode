// MSVC x64 fixture for Reference callback ordering across separately discovered address tables.
// The first mixed table points to a code reader; the later table points to the bytes that reader inspects. Ghidra can
// process the first table's codeDefined callback before it sees the later string candidate, while the native event
// batch may contain both tables. The paired string read at offset eight makes that scheduling difference observable.

/// Volatile sink keeps the reader's two memory accesses in the emitted Listing.
extern "C" volatile unsigned long long reference_callback_order_sink = 0ULL;

/// Candidate whose raw NUL-terminated length is not guaranteed to meet Ghidra's default four-byte string alignment.
extern "C" __declspec(dllexport) const volatile char reference_callback_order_string[] = {
    'c', 'a', 'l', 'l', 'b', 'a', 'c', 'k', '-', 'o', 'r', 'd', 'e', 'r', '-', 's', 't', 'r', 'i', 'n', 'g',
    '!', '\0', '\0', '\0', '\0'};

/// Non-code target keeps the first pointer run mixed so Create Address Tables leaves code-target handling to Reference.
extern "C" __declspec(dllexport) const char reference_callback_order_other[] = "callback-order-secondary";

/// Reads the candidate base and an interior byte so Reference can recognize an existing offcut destination.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_callback_order_code_target() {
    const auto base_character = static_cast<unsigned char>(reference_callback_order_string[0]);
    const auto interior_character = static_cast<unsigned char>(reference_callback_order_string[8]);
    reference_callback_order_sink = base_character + interior_character;
}

#pragma section(".rdata$refptr$a", read)
#pragma section(".rdata$refptr$b", read)
#pragma section(".rdata$refptr$c", read)

/// First relocatable table schedules the code target before the later string table by section-address order.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr$a")) const void*
    reference_callback_order_code_table[] = {
        reinterpret_cast<const void*>(&reference_callback_order_code_target),
        static_cast<const void*>(reference_callback_order_other),
    };

/// Zero sentinel keeps the two address tables in separate relocation runs after section coalescing.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr$b")) const unsigned char
    reference_callback_order_sentinel[] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

/// Later relocatable table publishes the string only after the code-target callback has been scheduled.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr$c")) const void*
    reference_callback_order_string_table[] = {
        static_cast<const void*>(const_cast<const char*>(reference_callback_order_string)),
        static_cast<const void*>(reference_callback_order_other),
    };

/// Provides the PE entry point without making either table target directly reachable from code.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_callback_order_entry_point() {
    reference_callback_order_sink = reference_callback_order_sink + 1ULL;
}
