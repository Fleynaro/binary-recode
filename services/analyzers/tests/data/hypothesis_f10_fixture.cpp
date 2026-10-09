// Module purpose: This no-PDB native PE fixture covers F01/F03/F04/F05/F10 field, array, and call hypotheses.
// It contains an F04 two-pointer diamond, independent F03 scaled-index caller/callee exports, and an F05 shared-middle
// graph; F10 fields lie at 0x18
// and 0x20, and its scalar result flows back to the caller. The F05 functions forward one unchanged pointer through
// two distinct call contexts while observing fields at 0x20, 0x28, 0x30, and 0x40. Separate uncalled exports access
// a pointer field at `param_1 + 0x18` without caller endpoint evidence and read different storage widths at the exact
// same `param_1 + 0x50` address, allowing the RPC tests to prove explicit union grouping through native analysis.
// The fixture has no PDB or C runtime, so graph publication relies on binary/ABI evidence rather than imported source
// prototypes.

/// Holds a counter and a scalar at the two fixed offsets used by the no-prototype entry-field query.
struct HypothesisF10Payload final {
    /// Reserved prefix places the counter at byte offset 0x18 without packing pragmas.
    unsigned char prefix[0x18];
    /// Counter field read and stored through the first incoming pointer parameter at byte offset 0x18.
    volatile unsigned int counter;
    /// Reserved word separates the value field while preserving its required offset.
    unsigned int reserved;
    /// Value field loaded, stored, and reloaded at byte offset 0x20.
    unsigned int value;
};

namespace {

/// Volatile proof that the caller observes the target result after the call, preventing an optimizing compiler from
/// replacing the native CALL with a tail-jump while keeping the caller's returned value unchanged.
volatile unsigned int hypothesis_f10_call_result_witness{};
/// Retains the result of the isolated F03 indexed-access call so the compiler keeps its native call boundary.
volatile unsigned int hypothesis_f03_array_call_result_witness{};
/// Retains each F05 nested call result so the compiler cannot turn an intermediate direct call into a tail jump.
volatile unsigned int hypothesis_f05_call_result_witness{};
/// Forces the optimized F04 fixture to expose the left pointer as a raw entry-register read before its CBRANCH.
volatile unsigned int* volatile hypothesis_f04_phi_pointer_witness{};

} // namespace

/// Reads and writes one indexed 32-bit element at byte offset `0x20 + index * 4` through a pointer ABI input.
/// @param param_1 Non-null integer-element base whose pointer bytes are associated with the caller's ABI slot.
/// @param index Element index constrained so both volatile accesses remain within the caller-owned object.
/// @return The element value read before the same indexed element is written back.
/// @pre `param_1[index + 8]` denotes a readable and writable element for the duration of this call.
/// @post The exact DFG contains independent LOAD and STORE sites with the same scaled address expression.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f03_array_callee(volatile unsigned int* param_1, unsigned int index) noexcept {
    const unsigned int value = param_1[index + 8U];
    param_1[index + 8U] = value;
    return value;
}

/// Reads/stores the two fixed fields used by the F10 endpoint field-query cases.
/// @param param_1 Non-null pointer to the caller-owned payload; the counter member begins at byte offset 0x18.
/// @return A deterministic scalar combining the fixed-field observations through the integer return register.
/// @pre `param_1` points to a readable/writable `HypothesisF10Payload` object for the duration of this call.
/// @post The +0x18 and +0x20 accesses remain distinct fixed memory sites.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f10_callee(volatile HypothesisF10Payload* param_1) noexcept {
    const unsigned int previous_counter = param_1->counter;
    param_1->counter = previous_counter;
    const unsigned int before_write = param_1->value;
    param_1->value = before_write;
    const unsigned int after_write = param_1->value;
    return previous_counter + before_write + after_write;
}

/// Updates one four-byte field through a direct formal pointer input without any caller prototype or callsite evidence.
/// @param param_1 Non-null byte pointer to an object whose observed counter occupies offset 0x18.
/// @param param_2 Unsigned scalar added to the counter; it is not used as an address base.
/// @return The counter value after the write through the native integer return register.
/// @pre `param_1` points to a readable/writable object for this call.
/// @post One four-byte LOAD and one four-byte STORE target the same fixed displacement and ABI pointer input.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f01_entry_field(volatile unsigned char* param_1, unsigned int param_2) noexcept {
    auto* const counter = reinterpret_cast<volatile unsigned int*>(param_1 + 0x18U);
    const unsigned int previous = *counter;
    *counter = previous + param_2;
    return previous + param_2;
}

/// Reads and writes one indexed element only on the nonzero-index branch, without caller endpoint evidence.
/// @param param_1 Non-null integer-element base whose indexed element is accessed on one CFG route.
/// @param index Element index that supplies both the exact branch predicate and affine address dimension.
/// @return The element value read and written on the guarded route, or zero when the route is not selected.
/// @pre `param_1[index]` denotes readable and writable memory when `index` is nonzero.
/// @post The exact DFG retains independent LOAD and STORE accesses under the captured branch edge guard.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f04_entry_array(volatile unsigned int* param_1, unsigned int index) noexcept {
    if (index != 0U) {
        const unsigned int value = param_1[index];
        param_1[index] = value;
        return value;
    }
    return 0U;
}

/// Selects one of two independent entry pointers on a native branch, then reads the same fixed +0x20 field.
/// @param left First non-null integer-element pointer whose eighth element is readable when selected.
/// @param right Second non-null integer-element pointer whose eighth element is readable when selected.
/// @param selector Scalar whose zero test controls which pointer reaches the merge.
/// @return The four-byte value loaded from the selected pointer at byte offset +0x20.
/// @pre The selected pointer's eighth element is readable for the duration of this call.
/// @post The decompiler can retain distinct MULTIEQUAL input origins and route guards for one merged access.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f04_phi_entry_field(volatile unsigned int* left, volatile unsigned int* right,
                               unsigned int selector) noexcept {
    // The fall-through origin otherwise stays live in RCX without an explicit Low-Pcode read, so it has no complete
    // raw ABI-slot observation for path-dependent field publication.
    hypothesis_f04_phi_pointer_witness = left;
    volatile unsigned int* selected{};
    if (selector == 0U)
        selected = left;
    else
        selected = right;
    return selected[8U];
}

/// Preserves two different-width native reads at one byte offset for explicit-layout alternative integration tests.
/// @param param_1 Non-null byte pointer whose two observed interpretations both begin at offset 0x50.
/// @return The sum of the four-byte and eight-byte observations without selecting either interpretation as canonical.
/// @pre `param_1` points to readable memory through byte offset 0x57 for the duration of this call.
/// @post Two volatile LOAD operations remain at the same displacement with distinct storage widths.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned long long
hypothesis_f10_union_fields(volatile unsigned char* param_1) noexcept {
    auto* const narrow_field = reinterpret_cast<volatile unsigned int*>(param_1 + 0x50U);
    auto* const wide_field = reinterpret_cast<volatile unsigned long long*>(param_1 + 0x50U);
    const unsigned int narrow_value = *narrow_field;
    const unsigned long long wide_value = *wide_field;
    return static_cast<unsigned long long>(narrow_value) + wide_value;
}

/// Calls the indexed callee with the unchanged pointer, keeping a concrete F03 ABI endpoint in the fixture.
/// @param param_1 Non-null integer-element base whose indexed element at byte offset 0x20 is readable and writable.
/// @return The value observed by the callee, retained across a non-tail call boundary.
/// @pre `param_1[8]` remains readable and writable for the duration of the call.
/// @post The caller and callee graphs expose an exact direct-call pointer endpoint and two indexed memory sites.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f03_array_caller(volatile unsigned int* param_1) noexcept {
    const auto result = hypothesis_f03_array_callee(param_1, 0U);
    hypothesis_f03_array_call_result_witness = result;
    return hypothesis_f03_array_call_result_witness;
}

/// Reads the caller's counter through the unchanged formal pointer, then forwards that pointer and records the result.
/// @param payload Non-null pointer forwarded in the Microsoft x64 first integer/pointer argument slot.
/// @return The callee's 32-bit result, preserving the call result through the caller's return operation.
/// @pre `payload` remains readable through the nested call to `hypothesis_f10_callee`.
/// @post The volatile witness preserves both the caller-side field read and direct call boundary in the native graph.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f10_caller(HypothesisF10Payload* payload) noexcept {
    const unsigned int caller_counter = payload->counter;
    const unsigned int result = hypothesis_f10_callee(payload);
    hypothesis_f10_call_result_witness = result + caller_counter;
    return result;
}

/// Reads one four-byte field at +0x40 through the third function's direct entry pointer.
/// @param param_1 Non-null byte pointer whose +0x40 location is the leaf's observed field.
/// @return The volatile field value, preserving a concrete memory observation in the leaf DFG.
/// @pre `param_1` points to readable memory through byte offset 0x43.
/// @post The field read remains an unscaled displacement from the exact entry pointer.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f05_leaf(volatile unsigned char* param_1) noexcept {
    auto* const field = reinterpret_cast<volatile unsigned int*>(param_1 + 0x40U);
    return *field;
}

/// Reads +0x30, calls the leaf with the unchanged pointer, and preserves the nested result after that call.
/// @param param_1 Non-null byte pointer shared with the leaf's pointee type interpretation.
/// @return The sum of the middle and leaf observations, forcing the direct call to remain non-tail.
/// @pre `param_1` points to readable memory through byte offset 0x43.
/// @post The middle field access and leaf call both use the same incoming pointer value.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f05_middle(volatile unsigned char* param_1) noexcept {
    auto* const field = reinterpret_cast<volatile unsigned int*>(param_1 + 0x30U);
    const unsigned int middle_value = *field;
    const unsigned int leaf_value = hypothesis_f05_leaf(param_1);
    hypothesis_f05_call_result_witness = leaf_value + middle_value;
    return hypothesis_f05_call_result_witness;
}

/// Reads +0x28 and independently calls the shared middle function from another static caller context.
/// @param param_1 Non-null byte pointer shared with the middle and leaf functions.
/// @return The sum of this caller's field and the nested result, preserving the direct call boundary.
/// @pre `param_1` points to readable memory through byte offset 0x43.
/// @post This caller has a distinct ABI endpoint identity even though it targets the same middle body.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f05_other_root(volatile unsigned char* param_1) noexcept {
    auto* const field = reinterpret_cast<volatile unsigned int*>(param_1 + 0x28U);
    const unsigned int root_value = *field;
    const unsigned int middle_value = hypothesis_f05_middle(param_1);
    hypothesis_f05_call_result_witness = middle_value + root_value;
    return hypothesis_f05_call_result_witness;
}

/// Reads +0x20, calls the middle function with the unchanged pointer, and preserves the nested result after that call.
/// @param param_1 Non-null byte pointer shared through the root-to-leaf call chain.
/// @return The sum of the root and nested observations, forcing the first direct call to remain non-tail.
/// @pre `param_1` points to readable memory through byte offset 0x43.
/// @post The root field access and middle call both use the same incoming pointer value.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f05_root(volatile unsigned char* param_1) noexcept {
    auto* const field = reinterpret_cast<volatile unsigned int*>(param_1 + 0x20U);
    const unsigned int root_value = *field;
    const unsigned int middle_value = hypothesis_f05_middle(param_1);
    hypothesis_f05_call_result_witness = middle_value + root_value;
    return hypothesis_f05_call_result_witness;
}

/// Supplies a deterministic PE entry point that references both exported functions without requiring a CRT.
/// @return The caller's scalar result for one zero-initialized local payload.
/// @sideeffects Initializes its local payload; the nested caller records its result in a volatile module-local witness.
extern "C" int hypothesis_f10_fixture_entry() noexcept {
    HypothesisF10Payload payload{};
    return static_cast<int>(hypothesis_f10_caller(&payload));
}
