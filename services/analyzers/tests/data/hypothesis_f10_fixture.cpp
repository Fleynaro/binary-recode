// Module purpose: This small native PE fixture gives the hypothesis-system project tests one real caller/callee pair
// whose caller passes a pointer and scalar, whose callee reads/stores a field at byte offset 0x18 and reads/writes
// another field at byte offset 0x20, and whose scalar result flows back to the caller. A separate uncalled export
// accesses a pointer field at `param_1 + 0x18` so entry-field recovery is proven without caller endpoint evidence. The
// fixture has no PDB or C runtime, so graph publication relies on binary/ABI evidence rather than imported source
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

} // namespace

/// Reads/stores the counter at +0x18 and independently reads/writes/reloads a field at +0x20.
/// @param param_1 Non-null pointer to the caller-owned payload; the counter member begins at byte offset 0x18.
/// @return A deterministic scalar combining the counter and value observations through the integer return register.
/// @pre `param_1` points to a readable/writable `HypothesisF10Payload` object for the duration of this call.
/// @post The +0x18 LOAD/STORE and +0x20 volatile reads/STORE remain distinct fixed memory sites.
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

/// Forwards a pointer and scalar to the noinline target, records the result, and returns it unchanged.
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
