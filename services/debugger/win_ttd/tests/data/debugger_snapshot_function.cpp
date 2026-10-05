// File purpose: This separately optimized fixture exposes scalar, integer-address, indirect-callback, global,
// nested-pointer, and external-call targets. It lets TTD extraction verify register inputs, p-code-proven address
// roots, bounded object graphs, ordinary callback calls, optimized indirect tail jumps, mock effects, and return
// state while the debugger process remains unoptimized.

/// Describes the one-pointer object used to verify nested snapshot memory paths.
/// The concrete trace stores this pointer to a caller-owned scalar so pointer identity must survive arena replay.
struct SnapshotNestedState {
    /// Pointer to the scalar that the target updates through a second dereference.
    unsigned int* value;
};

/// Links a direct helper compiled in a separate translation unit so the optimizer cannot move calls across it.
/// @param value Scalar value passed in RCX by the Windows x64 ABI.
/// @return Twice the input plus three, captured from EAX/RAX in the recorded trace.
extern "C" unsigned int snapshot_external_scale(unsigned int value) noexcept;
/// Links the separately compiled process fixture's exported global into this optimized target translation unit.
extern "C" unsigned int g_snapshot_global_value;
/// Links the `add` target's dedicated global output so its store is independent of other snapshot scenarios.
extern "C" unsigned int g_snapshot_add_output;
/// Links the observed pointer mutation helper compiled in the process fixture.
extern "C" void snapshot_external_mutate(unsigned int* value) noexcept;
/// Links the blocked helper that permits a distinct trace thread to mutate a watched global root.
extern "C" void snapshot_concurrent_wait() noexcept;

/// Subtracts a scalar through a fixed-offset address carried by an ordinary eight-byte integer parameter.
/// @param address_bits Integer representation of the object base; p-code proves the value reaches memory addressing.
/// @param decrement Number subtracted from the 32-bit field at byte offset 24.
/// @return No value; TTD captures the argument-relative memory input and output instead.
extern "C" __declspec(dllexport) __declspec(noinline) void snapshot_offset_subtract(unsigned long long address_bits,
                                                                                    unsigned int decrement) noexcept {
    const auto address = address_bits + 0x18ULL;
    auto* field = reinterpret_cast<unsigned int*>(address);
    *field -= decrement;
}

/// Implements the callback-mask expression as a separately addressable indirect-call target.
/// @param value Four-byte callback input passed in ECX by the Windows x64 ABI.
/// @return The input XOR mask, limited to its low 24 bits and returned through EAX.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int snapshot_callback_mask(unsigned int value) noexcept {
    return (value ^ 0xffa5a5a5U) & 0x00ffffffU;
}

/// Tail-calls the mask target through a volatile callback slot so /O2 emits an indirect JMP with the caller's return
/// address still at RSP, reproducing optimized analyzer callbacks that have no CALL fallthrough of their own.
/// @param value Four-byte input forwarded unchanged through ECX to the callback target.
/// @return The callback's low-24-bit masked result, returned directly to the original caller.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_callback_tail_jump(unsigned int value) noexcept {
    using SnapshotMaskCallback = unsigned int (*)(unsigned int) noexcept;
    SnapshotMaskCallback volatile callback = &snapshot_callback_mask;
    return callback(value);
}

/// Replaces one scalar through a same-image helper so the target's final direct JMP has a caller-visible mock effect.
/// @param value Pointer to the integer field written first by the target and then by this terminal callee.
/// @return No value; extraction records the tail mock's final object bytes at the original target return boundary.
extern "C" __declspec(dllexport) __declspec(noinline) void snapshot_direct_tail_effect(unsigned int* value) noexcept {
    *value = 73U;
}

/// Writes an initial value and tail-calls a separately addressable helper through a direct same-image JMP.
/// @param value Caller-owned integer storage passed in RCX and retained unchanged through the target body.
/// @return No value; TTD must pair the helper's final effect with the original caller return address.
extern "C" __declspec(dllexport) __declspec(noinline) void snapshot_direct_tail_jump(unsigned int* value) noexcept {
    *value = 31U;
    snapshot_direct_tail_effect(value);
}
/// Computes a stable value while ignoring an opaque first register argument and storing the sum in a module global,
/// matching the decompiler-recovered `add` implementation whose signature has no explicit ABI storage annotations.
/// @param opaque First eight-byte value passed in RCX and intentionally unused by the target body.
/// @param left First arithmetic value passed in RDX.
/// @param right Second arithmetic value passed in R8.
/// @return The sum captured from EAX/RAX; the same value is recorded as the module-global output.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_add(unsigned long long opaque, unsigned int left, unsigned int right) noexcept {
    static_cast<void>(opaque);
    const auto sum = left + right;
    g_snapshot_add_output = sum;
    return sum;
}

/// Computes a deterministic double result through the Windows x64 positional XMM argument and return registers.
/// @param left First binary64 value carried by XMM0.
/// @param right Second binary64 value carried by XMM1.
/// @return The first value scaled by 1.5 plus the second value, returned through XMM0.
extern "C" __declspec(dllexport) __declspec(noinline) double snapshot_add_float(double left, double right) noexcept {
    return left * 1.5 + right;
}

/// Increments one indexed array element so extraction must bind an integer parameter to a dynamic p-code offset.
/// @param values Base of a bounded four-scalar array passed by pointer in RCX.
/// @param index Nonnegative array index passed by value in RDX and multiplied by the element stride.
/// @return The selected array value after increment, captured as a normalized root-relative output.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_indexed_increment(unsigned int* values, unsigned int index) noexcept {
    return ++values[index];
}

/// Computes a small recursive sum so extraction can distinguish target recursion from an external helper mock.
/// @param value Number of descending recursive steps; the fixture invokes this with a small finite value.
/// @return Sum from zero through value, computed by the edited implementation when its snapshot runs.
// Preserve an actual CALL instruction in the optimized fixture so TTD reports a real recursive call-return pair.
#pragma optimize("", off)
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int snapshot_recursive_sum(unsigned int value) noexcept {
    // The zero case bounds recursion and makes each return value depend on the next target-owned invocation.
    if (value == 0U)
        return 0U;
    return value + snapshot_recursive_sum(value - 1U);
}
#pragma optimize("", on)

/// Increments one scalar through its ABI pointer so the TTD extractor can prove entry and final memory bytes.
/// @param value Pointer to one writable unsigned scalar supplied in the Windows x64 RCX register.
/// @return The scalar after increment; the test adapter must compare both this value and the pointed-to bytes.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int snapshot_increment(unsigned int* value) noexcept {
    ++*value;
    return *value;
}

/// Follows one pointer field and increments its scalar target to exercise nested object graph extraction.
/// @param state Root object whose value field points to caller-owned unsigned scalar storage.
/// @param alias Independent parameter carrying the same scalar address, used to verify alias identity survives replay.
/// @return The nested scalar after increment; input and output paths must traverse the reconstructed pointer edge.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_nested_increment(SnapshotNestedState* state, unsigned int* alias) noexcept {
    ++*state->value;
    return *alias;
}

/// Returns the original scalar pointer so TTD extraction can normalize pointer results to argument object identity.
/// @param value Caller-owned scalar pointer captured as an invocation object root.
/// @return The same pointer identity; snapshots must not serialize its loaded process address.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int*
snapshot_return_argument_pointer(unsigned int* value) noexcept {
    return value;
}

/// Initializes a scalar pointer before reading it, proving that entry memory is not required for write-before-read.
/// @param value Pointer to writable unsigned scalar storage supplied by the Windows x64 caller.
/// @return The constant stored through value, captured from the RAX return boundary.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_store_then_read(unsigned int* value) noexcept {
    *value = 73U;
    return *value;
}

/// Increments one exported image global so snapshot extraction can store it as a module-relative data root.
/// @return The updated global value, which is captured separately from the expected memory output.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int snapshot_global_increment() noexcept {
    return ++g_snapshot_global_value;
}

/// Reads one module global after an opaque synchronization call so the trace can expose concurrent mutation.
/// @return The post-helper global value; extraction must reject the invocation if another thread changes the root.
#pragma optimize("", off)
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int snapshot_observe_concurrent_global() noexcept {
    snapshot_concurrent_wait();
    return g_snapshot_global_value;
}
#pragma optimize("", on)

/// Observes one direct callee's scalar pointer mutation after the mock boundary returns.
/// @param value Pointer to caller-owned scalar storage also passed to the external helper.
/// @return The value written by the helper over the target's earlier local store and read immediately afterward.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_observe_external_effect(unsigned int* value) noexcept {
    // The call must replace a target-owned definition; its newly visible value belongs to the mock boundary.
    *value = 50U;
    snapshot_external_mutate(value);
    return *value;
}

/// Calls the same external helper twice so snapshots prove per-occurrence arguments and results remain ordered.
/// @param value First value passed to the external helper; the second call receives value plus five.
/// @return Sum of both helper results, which the edited caller must compute itself.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_calls_external(unsigned int value) noexcept {
    const auto first = snapshot_external_scale(value);
    const auto second = snapshot_external_scale(value + 5U);
    return first + second;
}
