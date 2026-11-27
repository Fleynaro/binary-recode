// MSVC x64 fixture for one CTA bulk-disassembly callback containing multiple string-reading code targets.
// The first target reads the candidate base and the second reads an interior byte; Ghidra's all-code AddressSet
// callback sees both Listing references before Reference probes either string target.

/// Keeps both target loads observable in the decoded code.
extern "C" volatile unsigned long long reference_callback_order_bulk_sink = 0ULL;

/// This spelling is rejected by standalone Ghidra StringModel if Reference does not claim it first.
extern "C" __declspec(dllexport) __declspec(align(4)) const volatile char
    reference_callback_order_bulk_string[] = "33s?33s?33s?33s?";

/// A non-code table entry makes the later string table mixed and leaves its code target handling to Reference.
extern "C" __declspec(dllexport) const char reference_callback_order_bulk_other[] = "callback-bulk-other";

/// Reads the candidate's first byte from the first target in CTA's all-code table.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_callback_order_bulk_base_reader() {
    reference_callback_order_bulk_sink =
        static_cast<unsigned char>(reference_callback_order_bulk_string[0]);
}

/// Reads an interior candidate byte from the second target in the same CTA table.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_callback_order_bulk_interior_reader() {
    reference_callback_order_bulk_sink +=
        static_cast<unsigned char>(reference_callback_order_bulk_string[8]);
}

#pragma section(".rdata$refptr$a", read)
#pragma section(".rdata$refptr$b", read)
#pragma section(".rdata$refptr$c", read)

/// CTA sends both executable targets through one valid-code AddressSet after this table's codeDefined callback.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr$a")) const void*
    reference_callback_order_bulk_code_table[] = {
        reinterpret_cast<const void*>(&reference_callback_order_bulk_base_reader),
        reinterpret_cast<const void*>(&reference_callback_order_bulk_interior_reader),
    };

/// Separates the code table from the later mixed string table's relocation run.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr$b")) const unsigned char
    reference_callback_order_bulk_sentinel[] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

/// The later table exposes the same candidate to Reference only after both code targets have been decoded.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$refptr$c")) const void*
    reference_callback_order_bulk_string_table[] = {
        static_cast<const void*>(const_cast<const char*>(reference_callback_order_bulk_string)),
        static_cast<const void*>(reference_callback_order_bulk_other),
    };

/// Provides the PE entry point without directly reaching either target table.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_callback_order_bulk_entry_point() {
    reference_callback_order_bulk_sink += 1ULL;
}
