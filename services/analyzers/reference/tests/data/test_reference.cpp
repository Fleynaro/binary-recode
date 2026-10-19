// MSVC x64 integration fixture for Ghidra's "Reference" analyzer.
//
// Exact Java implementation:
//   Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
//   Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/DataOperandReferenceAnalyzer.java
//
// Intended behavior and artifacts:
// * The original analyzer consumes instruction/data units and existing references,
//   then creates only relations that pass memory, symbol, relocation, offcut, and
//   existing-reference checks. The Python harness disassembles with code analysis
//   disabled, then enables Create Address Tables and Reference to expose both
//   instruction- and data-sourced references without unrelated code discovery.
// * reference_text, reference_unicode_text, reference_table, reference_value, and
//   the no-inline functions exercise instruction references. The exported
//   reference_pointer_table adds four strings referenced only by CTA pointer data and one string also referenced
//   from instructions at both its base and an interior byte, exposing callback-order differences.
//   reference_unscoped_target has no scheduled Listing source and supports a
//   callback-scope regression for arbitrary data-reference mutations.

// Volatile forces the fixture function to retain a real memory read so Reference sees a Listing operand to this literal.
extern "C" volatile const char reference_text[] = "reference-fixture";
extern "C" volatile const char16_t reference_unicode_text[] = u"unicode-fixture";
extern "C" volatile unsigned long long reference_value = 0x1122334455667788ULL;
extern "C" const unsigned long long reference_table[] = {0x1111111111111111ULL, 0x2222222222222222ULL,
                                                         0x3333333333333333ULL};

// Keep an address table whose strings have no PE export entries or base relocations. Those loader-created incoming
// references would let Ghidra's earlier Reference pass find the literals before CTA runs and hide late-event drift.
extern "C" const char reference_pointer_text_alpha[] = "pointer-table-alpha";
extern "C" const char reference_pointer_text_bravo[] = "pointer-table-bravo";
extern "C" const char reference_pointer_text_charlie[] = "pointer-table-charlie";
extern "C" const char reference_pointer_text_delta[] = "pointer-table-delta";
extern "C" const char reference_writable_text_alpha[] = "writable-table-alpha";
extern "C" const char reference_writable_text_bravo[] = "writable-table-bravo";
extern "C" const char reference_writable_text_charlie[] = "writable-table-charlie";
extern "C" const char reference_writable_text_delta[] = "writable-table-delta";
extern "C" volatile const char reference_unscoped_target[] = "unscoped-reference-target";
extern "C" volatile const char reference_shared_text[] = "prefix--interior-reference-probe";

// Export the table alone so CTA can discover its cells while no loader reference points directly at each literal;
// the final entry shares instruction references whose interior edge must be visible before Reference claims the base.
extern "C" __declspec(dllexport) const volatile char* const reference_pointer_table[] = {
    reference_pointer_text_alpha,
    reference_pointer_text_bravo,
    reference_pointer_text_charlie,
    reference_pointer_text_delta,
    reference_shared_text,
};

// Exercise the same callback contract when table bytes live in writable .data instead of read-only .rdata.
#pragma section(".data$references", read, write)
extern "C" __declspec(dllexport) __declspec(allocate(".data$references")) const char* volatile
    reference_writable_pointer_table[] = {
        reference_writable_text_alpha,
        reference_writable_text_bravo,
        reference_writable_text_charlie,
        reference_writable_text_delta,
    };

// Retain a visible write sink so the compiler keeps a real instruction reference to the writable table.
extern "C" const char* volatile reference_writable_sink = nullptr;

// Read both string encodings and the table so their data remain live in the PE.
extern "C" __declspec(noinline) unsigned long long reference_read() {
    reference_value += static_cast<unsigned long long>(reference_text[0]) +
                       static_cast<unsigned long long>(reference_unicode_text[0]);
    return reference_value ^ reference_table[1];
}

// Case: multiple memory reads selected by a branch and a variable offset.
// Purpose: make Reference inspect several operand positions and targets in one
// function instead of only one read and one write.
// Expected Ghidra behavior: each concrete memory access has its own exact
// source, target, operand, and access direction; no reference is invented for
// a computed address itself.
// This catches: ports that collapse references by target or only process the
// first memory operation in a basic block.
extern "C" __declspec(noinline) unsigned long long reference_mixed_reads(unsigned int selector) {
    const unsigned long long selected = (selector & 1U) != 0U ? reference_table[0] : reference_table[2];
    return selected ^ static_cast<unsigned long long>(selector);
}

// Keep two ordered references to one string so Reference must see the interior edge before it defines the base.
extern "C" __declspec(noinline) unsigned long long reference_read_shared_text_edges() {
    const auto first = static_cast<unsigned char>(reference_shared_text[0]);
    const auto interior = static_cast<unsigned char>(reference_shared_text[8]);
    return static_cast<unsigned long long>(first) + static_cast<unsigned long long>(interior);
}

// Retain an ordinary direct call that the generic reference analyzer can observe.
extern "C" __declspec(noinline) void reference_entry() {
    reference_value = reference_read();
    reference_value ^= reference_mixed_reads(static_cast<unsigned int>(reference_value));
    reference_value ^= reference_read_shared_text_edges();
    reference_writable_sink = reference_writable_pointer_table[reference_value & 3ULL];
}
