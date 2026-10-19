// MSVC x64 fixture for a string callback that precedes a later table's code-disassembly callback.
// The first table points to a model-negative ASCII candidate; a later all-code table discovers a reader of its
// interior. Ghidra keeps the earlier Reference-created string, while a coalesced native rescan can reject it early.

/// Keeps code-reader loads observable in the emitted Listing.
extern "C" volatile unsigned long long reference_callback_order_reverse_sink = 0ULL;

/// This spelling is rejected by Ghidra's standalone StringModel but accepted by Reference's simpler ASCII probe.
extern "C" __declspec(dllexport) __declspec(align(4)) const volatile char
    reference_callback_order_reverse_string[] = "33s?33s?33s?33s?";

/// Non-code table companion keeps the first address table mixed and prevents CTA's all-code decode path.
extern "C" __declspec(dllexport) const char reference_callback_order_reverse_other[] =
    "callback-order-reverse-other";

/// Reads an interior string byte only after CTA reaches the later all-code table.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_callback_order_reverse_reader() {
    reference_callback_order_reverse_sink =
        static_cast<unsigned char>(reference_callback_order_reverse_string[8]);
}

/// Supplies a second independently decodable target so CTA accepts the later run as an all-code table.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_callback_order_reverse_second_code() {
    reference_callback_order_reverse_sink += 1ULL;
}

#pragma section(".rdata$refptr$a", read)
#pragma section(".rdata$refptr$b", read)
#pragma section(".rdata$refptr$c", read)

/// The lower-address mixed table requests a Reference callback for the string before the later code table is visited.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr$a")) const void*
    reference_callback_order_reverse_string_table[] = {
        static_cast<const void*>(const_cast<const char*>(reference_callback_order_reverse_string)),
        static_cast<const void*>(reference_callback_order_reverse_other),
    };

/// Separates the mixed string table from the following relocation run.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr$b")) const unsigned char
    reference_callback_order_reverse_sentinel[] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

/// The later all-code table causes CTA to list the reader after the earlier string callback.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr$c")) const void*
    reference_callback_order_reverse_code_table[] = {
        reinterpret_cast<const void*>(&reference_callback_order_reverse_reader),
        reinterpret_cast<const void*>(&reference_callback_order_reverse_second_code),
    };

/// Provides the PE entry point without directly reaching either table target.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_callback_order_reverse_entry_point() {
    reference_callback_order_reverse_sink += 2ULL;
}
