// File purpose: This separately optimized fixture exposes scalar, integer-address, indirect-callback, global,
// nested-pointer, eight-position call, and external-call targets. It lets TTD extraction verify register and stack
// inputs, p-code-proven address roots, bounded object graphs, ordinary callback calls, optimized indirect tail jumps,
// mock effects, and return state while the debugger process remains unoptimized.

#include "debugger_snapshot_virtual_fixture.h"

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
/// Links the mixed scalar helper so TTD validates positional GPR, XMM, and stack slots through one direct mock.
extern "C" unsigned int snapshot_external_six(unsigned int first, double second, unsigned int third, float fourth,
                                              unsigned int fifth, double sixth) noexcept;
/// Links a five-position helper whose final pointer argument is passed through the Windows x64 stack area.
extern "C" void snapshot_external_mutate_fifth_pointer(unsigned int first, unsigned int second, unsigned int third,
                                                       unsigned int fourth, volatile unsigned int* value) noexcept;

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

/// Adds a distinct deterministic result so one indirect caller can resolve to two concrete TTD mock identities.
/// @param value Four-byte input passed in ECX by the Windows x64 ABI.
/// @return The input plus seventeen, captured from EAX at the concrete callee return boundary.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int snapshot_callback_bias(unsigned int value) noexcept {
    return value + 17U;
}

/// Applies the player-specific update so virtual dispatch has a concrete, exported destination.
/// @param value Scalar passed through the caller's positional second argument slot.
/// @return Updated player state multiplied by two and offset by one.
unsigned int SnapshotVirtualPlayer::update(unsigned int value) noexcept {
    state += value;
    return state * 2U + 1U;
}

/// Applies the NPC-specific update so the same virtual callsite can resolve to a second concrete destination.
/// @param value Scalar passed through the caller's positional second argument slot.
/// @return State after subtraction, offset by eleven.
unsigned int SnapshotVirtualNpc::update(unsigned int value) noexcept {
    state -= value;
    return state + 11U;
}

/// Calls one virtual override and reads receiver state afterward to expose both the concrete mock and its effect.
/// @param entity Caller-owned polymorphic object passed in RCX; its vtable bytes must stay trace-only.
/// @param value Scalar forwarded through RDX to the selected override.
/// @return Override result plus the state visible to the caller after the method returns.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_virtual_dispatch(SnapshotVirtualEntity* entity, unsigned int value) noexcept {
    const auto method_result = entity->update(value);
    return method_result + entity->state;
}

/// Chooses between two scalar callbacks at one machine CALLIND site to exercise per-invocation target resolution.
/// @param value Four-byte argument forwarded through ECX to the selected callback.
/// @param selector Zero selects the mask callback; any nonzero value selects the bias callback.
/// @return The dynamically selected callback result plus one, compared with the isolated mock replay result.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_indirect_dispatch(unsigned int value, unsigned int selector) noexcept {
    using SnapshotDispatchCallback = unsigned int (*)(unsigned int) noexcept;
    SnapshotDispatchCallback volatile callback = selector == 0U ? &snapshot_callback_mask : &snapshot_callback_bias;
    return callback(value) + 1U;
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

/// Adds all eight positional inputs so real TTD callbacks exercise four register and four stack argument slots.
/// @param first First value passed in RCX.
/// @param second Second value passed in RDX.
/// @param third Third value passed in R8.
/// @param fourth Fourth value passed in R9.
/// @param fifth Fifth value passed in the first stack argument slot.
/// @param sixth Sixth value passed in the second stack argument slot.
/// @param seventh Seventh value passed in the third stack argument slot.
/// @param eighth Eighth value passed in the fourth stack argument slot.
/// @return The sum of all arguments, captured from EAX at the mock return boundary.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_eight_argument_callee(unsigned int first, unsigned int second, unsigned int third, unsigned int fourth,
                               unsigned int fifth, unsigned int sixth, unsigned int seventh,
                               unsigned int eighth) noexcept {
    return first + second + third + fourth + fifth + sixth + seventh + eighth;
}

/// Forwards eight values unchanged to a separately compiled callee and increments its result at the caller.
/// @param first First Windows x64 positional input, carried in RCX.
/// @param second Second positional input, carried in RDX.
/// @param third Third positional input, carried in R8.
/// @param fourth Fourth positional input, carried in R9.
/// @param fifth Fifth positional input, passed on the stack.
/// @param sixth Sixth positional input, passed on the stack.
/// @param seventh Seventh positional input, passed on the stack.
/// @param eighth Eighth positional input, passed on the stack.
/// @return The callee's sum plus one, distinguishing the caller result from the recorded mock result.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_eight_argument_caller(unsigned int first, unsigned int second, unsigned int third, unsigned int fourth,
                               unsigned int fifth, unsigned int sixth, unsigned int seventh,
                               unsigned int eighth) noexcept {
    return snapshot_eight_argument_callee(first, second, third, fourth, fifth, sixth, seventh, eighth) + 1U;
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

/// Updates exactly one of two caller-owned elements so separate TTD invocations exercise opposite memory branches.
/// @param values Two-element array whose selected field is read before the target writes its replacement value.
/// @param selector Zero selects element zero and adds two; any nonzero value selects element one and adds three.
/// @return The selected element after its target-owned update, captured from the Windows x64 EAX return register.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_branch_update(unsigned int* values, unsigned int selector) noexcept {
    if (selector == 0U) {
        values[0] += 2U;
        return values[0];
    }
    values[1] += 3U;
    return values[1];
}

/// Repeats a volatile scalar update so the trace retains zero, one, and many iterations as distinct loop executions.
/// @param value Pointer to one caller-owned scalar that is read and written once for each completed iteration.
/// @param count Number of loop iterations; zero still performs the final return-value read.
/// @return The scalar after all target-owned iterations, or its original value when count is zero.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_loop_increment(volatile unsigned int* value, unsigned int count) noexcept {
    for (unsigned int iteration = 0U; iteration < count; ++iteration)
        *value += 1U;
    return *value;
}

/// Loads a nested scalar pointer once, then carries that proven pointer through both observed loop back edges.
/// @param state Caller-owned root object whose node field points to the nested scalar holder.
/// @param outer_count Number of outer-loop passes, including zero as a no-update boundary case.
/// @param inner_count Number of inner-loop passes performed for each outer iteration.
/// @return The final scalar after outer_count multiplied by inner_count visible updates.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_nested_loop_increment(SnapshotPointerChaseState* state, unsigned int outer_count,
                               unsigned int inner_count) noexcept {
    auto* node = state->node;
    for (unsigned int outer = 0U; outer < outer_count; ++outer)
        for (unsigned int inner = 0U; inner < inner_count; ++inner)
            node->value += 1U;
    return node->value;
}

/// Dereferences a valid pointer only after XOR decoding, providing a concrete address that lacks rooted p-code lineage.
/// @param encoded Address bits XORed with mask by the caller before this function begins.
/// @param mask Reversible mask whose XOR restores the process-local address.
/// @return The pointed-to scalar; extraction must reject it because XOR is not a supported root-preserving operation.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_unrooted_address(unsigned long long encoded, unsigned long long mask) noexcept {
    const auto address = encoded ^ mask;
    const auto* value = reinterpret_cast<volatile unsigned int*>(address);
    return *value;
}

/// Forwards mixed positional scalar classes to a separately compiled helper, then computes after its return.
/// @param first First integer argument carried by RCX.
/// @param second Second positional argument carried by XMM1.
/// @param third Third integer argument carried by R8.
/// @param fourth Fourth positional argument carried by XMM3.
/// @param fifth Fifth positional argument carried in the first stack slot after shadow space.
/// @param sixth Sixth positional argument carried in the second stack slot after shadow space.
/// @return The helper's observed sum plus one, proving the caller computes after its mock boundary returns.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_calls_six_external(unsigned int first, double second, unsigned int third, float fourth, unsigned int fifth,
                            double sixth) noexcept {
    return snapshot_external_six(first, second, third, fourth, fifth, sixth) + 1U;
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

/// Updates an object reached through positional argument five to exercise stack-pointer roots at real callee entry.
/// @param first First scalar register argument, unused by the memory behavior under test.
/// @param second Second scalar register argument, unused by the memory behavior under test.
/// @param third Third scalar register argument, unused by the memory behavior under test.
/// @param fourth Fourth scalar register argument, unused by the memory behavior under test.
/// @param value Stack-passed pointer to one caller-owned scalar that becomes an isolated object root.
/// @return The incremented scalar, compared with both its argument-relative output and the return oracle.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_increment_fifth_pointer(unsigned int first, unsigned int second, unsigned int third, unsigned int fourth,
                                 volatile unsigned int* value) noexcept {
    static_cast<void>(first);
    static_cast<void>(second);
    static_cast<void>(third);
    static_cast<void>(fourth);
    *value += 1U;
    return *value;
}

/// Writes caller-owned memory before a stack-argument mock and reads it after return to prove mock-effect ownership.
/// @param first First unused scalar register argument, preserving the ordinary x64 positional slots.
/// @param second Second unused scalar register argument.
/// @param third Third unused scalar register argument.
/// @param fourth Fourth unused scalar register argument.
/// @param value Fifth stack-passed pointer to the object modified by the opaque helper.
/// @return The caller-observed post-mock value, which must be supplied by the ordered mock effect.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_observe_fifth_pointer_effect(unsigned int first, unsigned int second, unsigned int third, unsigned int fourth,
                                      volatile unsigned int* value) noexcept {
    static_cast<void>(first);
    static_cast<void>(second);
    static_cast<void>(third);
    static_cast<void>(fourth);
    *value = 50U;
    snapshot_external_mutate_fifth_pointer(1U, 2U, 3U, 4U, value);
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

/// Updates a nested pointee reached through a register root while carrying null, root-alias, and child-alias pointers
/// in the four Windows x64 stack argument slots.
/// @param first Register scalar added to the final result.
/// @param second Unused register scalar preserving an ordinary positional slot.
/// @param state Register pointer to a structure whose first field points to the updated scalar.
/// @param fourth Unused register scalar preserving the fourth positional slot.
/// @param optional Null fifth-position pointer proving null stack arguments remain null in the snapshot.
/// @param state_alias Sixth-position stack pointer aliasing the register-passed structure argument.
/// @param value_alias Seventh-position stack pointer aliasing the nested scalar object.
/// @param duplicate_value_alias Eighth-position stack pointer aliasing the same nested scalar object.
/// @return The updated nested value plus `first`, captured as the target's scalar return oracle.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_stack_pointer_graph(unsigned int first, unsigned int second, SnapshotNestedState* state, unsigned int fourth,
                             unsigned int* optional, SnapshotNestedState* state_alias, unsigned int* value_alias,
                             unsigned int* duplicate_value_alias) noexcept {
    static_cast<void>(second);
    static_cast<void>(fourth);
    static_cast<void>(optional);
    static_cast<void>(state_alias);
    static_cast<void>(duplicate_value_alias);
    ++*state->value;
    return *value_alias + first;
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

/// Executes a mock only on one recorded branch, then reads the mock-updated pointee before returning.
/// @param value Caller-owned scalar that the target writes, the opaque helper replaces, and the caller observes.
/// @param selector Zero enters the mock path; nonzero skips the call and returns the current scalar.
/// @return The value visible after the selected branch, which distinguishes target writes from mock effects.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_branch_mock_effect(unsigned int* value, unsigned int selector) noexcept {
    if (selector == 0U) {
        *value = 50U;
        snapshot_external_mutate(value);
    }
    return *value;
}
