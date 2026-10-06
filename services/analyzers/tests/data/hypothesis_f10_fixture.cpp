// Module purpose: This small native PE fixture gives the hypothesis-system project tests one real caller/callee pair
// whose caller passes a pointer, whose callee reads and writes a field at byte offset 0x20, and whose scalar result
// flows back to the caller. It is compiled without a PDB or C runtime so graph publication must rely on binary/ABI
// evidence rather than imported source prototypes.

/// Holds one observable scalar at the fixed offset used by the F10 no-prototype field query.
struct HypothesisF10Payload final {
    /// Reserved prefix forces the observed field to begin at byte offset 0x20 without packing pragmas.
    unsigned char prefix[0x20];
    /// Integer value loaded by the target function and returned through the x64 scalar ABI register.
    unsigned int value;
};

namespace {

/// Volatile proof that the caller observes the target result after the call, preventing an optimizing compiler from
/// replacing the native CALL with a tail-jump while keeping the caller's returned value unchanged.
volatile unsigned int hypothesis_f10_call_result_witness{};

} // namespace

/// Reads a 32-bit field, writes the observed value back, reads it again, and returns both observations' sum.
/// @param payload Non-null pointer to the caller-owned payload whose `value` member begins at offset 0x20; volatile
/// qualification preserves both reads and the write as distinct memory observations.
/// @return The sum of the pre-write and post-write 32-bit observations, returned through the integer return-register
/// convention.
/// @pre `payload` points to a readable `HypothesisF10Payload` object for the duration of this call.
/// @post The value is written back unchanged; both volatile reads and the STORE use the same fixed field offset/width.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f10_callee(volatile HypothesisF10Payload* payload) noexcept {
    const unsigned int before_write = payload->value;
    payload->value = before_write;
    const unsigned int after_write = payload->value;
    return before_write + after_write;
}

/// Forwards the same pointer to the noinline target, records the result, and returns the scalar result unchanged.
/// @param payload Non-null pointer forwarded in the Microsoft x64 first integer/pointer argument slot.
/// @return The callee's 32-bit result, preserving the call result through the caller's return operation.
/// @pre `payload` remains readable through the nested call to `hypothesis_f10_callee`.
/// @post No payload bytes are written; the volatile witness prevents tail-call conversion of the direct boundary.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
hypothesis_f10_caller(HypothesisF10Payload* payload) noexcept {
    const unsigned int result = hypothesis_f10_callee(payload);
    hypothesis_f10_call_result_witness = result;
    return result;
}

/// Supplies a deterministic PE entry point that references both exported functions without requiring a CRT.
/// @return The caller's scalar result for one zero-initialized local payload.
/// @sideeffects Initializes its local payload; the nested caller records its result in a volatile module-local witness.
extern "C" int hypothesis_f10_fixture_entry() noexcept {
    HypothesisF10Payload payload{};
    return static_cast<int>(hypothesis_f10_caller(&payload));
}
