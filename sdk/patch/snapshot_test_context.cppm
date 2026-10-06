// Module purpose: This module defines the scoped routing boundary used by isolated patch tests. A thread-local context
// owns the current snapshot and mock state, while a synchronized process-wide scope count serves only as a fail-closed
// guard against accidentally resolving original target addresses from unpropagated worker threads.
export module recode.patch.snapshot_test_context;

import recode.patch.target_address;
import std;

export namespace recode::patch {

/// Identifies the observed function represented by one snapshot directory without naming a loaded process address.
/// The value is validation metadata only; generated tests invoke their compiled editable-function pointer directly.
struct SnapshotFunctionIdentity final {
    /// Original image module basename recorded in the trace, used only to reject snapshots from another target.
    std::string module;
    /// Stable image-relative function entry used only to reject stale snapshots; this is not a callable address.
    std::uint64_t relative_entry{};
};

/// Carries one compile-time call-site argument to a type-erased mock boundary.
struct SnapshotDispatchArgument {
    /// Copyable original argument used by custom test dispatchers.
    std::any value;
    /// Exact decayed type identity used to reject incompatible arguments.
    std::type_index type;
    /// Native byte representation available only inside the current test process.
    std::vector<std::uint8_t> representation;
    /// Pointer value for identity matching against arena allocations; never serialized as an address.
    const void* pointer_value{};
    /// Distinguishes a null object pointer from a non-pointer argument.
    bool is_pointer_value{};
    /// Mutable pointee for supported object-pointer mock effects; never serialized as an address.
    void* mutable_pointee{};
};

/// Carries a typed mock result without requiring the runtime parser to construct arbitrary C++ types dynamically.
struct SnapshotDispatchResult {
    /// Copyable custom result used by unit test contexts that already know their C++ return type.
    std::any type_erased_value;
    /// Canonical result bytes copied into the statically known return type at the call site.
    std::vector<std::uint8_t> representation;
    /// Arena object pointer for object-pointer returns; null is distinguished by is_pointer_value.
    void* object_pointer{};
    /// Marks pointer results so a null value remains distinct from an absent result.
    bool is_pointer_value{};
};

/// Owns type-erased mock dispatch and arena-backed data resolution for one test invocation.
class SnapshotTestContext {
public:
    /// Releases the test context through its polymorphic boundary.
    virtual ~SnapshotTestContext() = default;

    /// Dispatches one typed reference call to its recorded mock expectation.
    /// @param target Stable module-relative identity of the referenced function.
    /// @param arguments Decayed call-site values and transient representations for compatibility/effect checks.
    /// @param return_type Static return type expected by the compiled call site.
    /// @return A type-erased value, canonical bytes, or normalized pointer matching return_type.
    /// @throws std::runtime_error When the call is unexpected, incompatible, or out of order.
    [[nodiscard]] virtual SnapshotDispatchResult invoke_function(TargetAddress target,
                                                                 std::span<const SnapshotDispatchArgument> arguments,
                                                                 const std::type_info& return_type) = 0;

    /// Dispatches the next ordered mock when edited code has no portable concrete callee pointer.
    /// @param arguments Decayed call-site values used to validate the recorded positional mock arguments.
    /// @param return_type Static return type expected by the edited indirect call expression.
    /// @return The recorded typed result after applying only this mock's caller-observed effects.
    /// @throws std::runtime_error When no mock remains or its arguments/result are incompatible.
    virtual SnapshotDispatchResult invoke_next_function(std::span<const SnapshotDispatchArgument> arguments,
                                                        const std::type_info& return_type) = 0;

    /// Resolves a referenced global into this invocation's isolated memory arena.
    /// @param target Stable module-relative identity of the referenced global.
    /// @param data_type Static type expected by the compiled data reference.
    /// @param size Required byte size of the typed object.
    /// @param alignment Required alignment for safe typed access.
    /// @return Writable storage in the test arena, or null when no compatible root exists.
    /// @throws std::runtime_error When the global is absent, stale, or outside the arena.
    [[nodiscard]] virtual void* resolve_data(TargetAddress target, const std::type_info& data_type, std::size_t size,
                                             std::size_t alignment) = 0;
};

namespace detail {

/// Counts active test scopes only to prevent original-target fallback on an unbound thread.
inline std::atomic_size_t snapshot_test_scope_count{};
/// Stores the test context for the current thread and restores nested contexts in LIFO order.
inline thread_local SnapshotTestContext* thread_snapshot_test_context{};

} // namespace detail

/// Reports whether any isolated snapshot test is active in this process.
/// @return True while at least one scoped test context is alive on any thread.
[[nodiscard]] inline bool snapshot_test_execution_active() noexcept {
    return detail::snapshot_test_scope_count.load(std::memory_order_acquire) != 0U;
}

/// Returns the snapshot context bound to the current thread.
/// @return The current thread's context, or null when no context was installed on this thread.
[[nodiscard]] inline SnapshotTestContext* current_snapshot_test_context() noexcept {
    return detail::thread_snapshot_test_context;
}

/// Installs one thread-local test context and restores its predecessor on scope exit.
class ScopedSnapshotTestContext final {
public:
    /// Enters test mode for context and increments the synchronized fail-closed scope count.
    /// @param context Invocation context that resolves references and dispatches mocks.
    explicit ScopedSnapshotTestContext(SnapshotTestContext& context) : previous_(detail::thread_snapshot_test_context) {
        detail::snapshot_test_scope_count.fetch_add(1U, std::memory_order_acq_rel);
        detail::thread_snapshot_test_context = &context;
    }

    /// Restores the prior thread-local context before allowing runtime fallback again.
    ~ScopedSnapshotTestContext() {
        detail::thread_snapshot_test_context = previous_;
        detail::snapshot_test_scope_count.fetch_sub(1U, std::memory_order_acq_rel);
    }

    /// Prevents copying a scope that owns one process-wide test-mode count.
    ScopedSnapshotTestContext(const ScopedSnapshotTestContext&) = delete;
    /// Prevents copy assignment from corrupting nested-scope restoration.
    ScopedSnapshotTestContext& operator=(const ScopedSnapshotTestContext&) = delete;
    /// Prevents moving a scope away from the stack location that bounds its lifetime.
    ScopedSnapshotTestContext(ScopedSnapshotTestContext&&) = delete;
    /// Prevents move assignment from changing which scope restores the previous context.
    ScopedSnapshotTestContext& operator=(ScopedSnapshotTestContext&&) = delete;

private:
    /// Previous context restored when this scope exits.
    SnapshotTestContext* previous_{};
};

/// Requires a context on the current thread while any test scope is active.
/// @return The current thread's bound context.
/// @throws std::runtime_error When asynchronous work reaches a reference without propagated test state.
[[nodiscard]] inline SnapshotTestContext& require_current_snapshot_test_context() {
    if (auto* context = current_snapshot_test_context(); context != nullptr)
        return *context;
    throw std::runtime_error{"A patch reference was used on a thread without the active snapshot test context. "
                             "Asynchronous and cross-thread target calls are unsupported in isolated snapshot tests."};
}

/// Rejects an operation that would expose or execute the original target address.
/// @param operation Short operation name used in the actionable diagnostic.
/// @throws std::runtime_error When a snapshot test is active.
inline void reject_original_target_access(std::string_view operation) {
    if (!snapshot_test_execution_active())
        return;
    throw std::runtime_error{"Snapshot test mode blocks " + std::string{operation} +
                             " because it would bypass isolated reference dispatch."};
}

/// Boxes one call argument using the same decay used by the runtime function-reference call.
/// @tparam Argument Static call-site expression type before forwarding.
/// @param argument Value or lvalue forwarded to a typed function reference.
/// @return A copyable ABI argument value consumed by the snapshot mock.
template <class Argument> [[nodiscard]] SnapshotDispatchArgument box_snapshot_argument(Argument&& argument) {
    using AbiArgument = std::decay_t<Argument>;
    AbiArgument value(std::forward<Argument>(argument));
    SnapshotDispatchArgument boxed{
        .value = std::any{value},
        .type = std::type_index{typeid(AbiArgument)},
    };
    if constexpr (std::is_trivially_copyable_v<AbiArgument>) {
        const auto* first = reinterpret_cast<const std::uint8_t*>(std::addressof(value));
        boxed.representation.assign(first, first + sizeof(AbiArgument));
    }
    if constexpr (std::is_pointer_v<AbiArgument> && !std::is_function_v<std::remove_pointer_t<AbiArgument>>) {
        boxed.pointer_value = const_cast<const void*>(static_cast<const volatile void*>(value));
        boxed.is_pointer_value = true;
    }
    if constexpr (std::is_pointer_v<AbiArgument> && !std::is_function_v<std::remove_pointer_t<AbiArgument>> &&
                  !std::is_const_v<std::remove_pointer_t<AbiArgument>>) {
        boxed.mutable_pointee = const_cast<void*>(static_cast<const volatile void*>(value));
    }
    return boxed;
}

/// Dispatches an edited call through the current test context and checks the typed result.
/// @tparam ReturnType Static return type of the referenced function.
/// @tparam Arguments Static call-site argument types before forwarding.
/// @param target Stable module-relative identity of the referenced function.
/// @param arguments Actual values supplied by the edited function at this call site.
/// @return The typed recorded result, or no value for void-returning functions.
/// @throws std::runtime_error When no thread context exists or the mock result has the wrong type or width.
template <class ReturnType, class... Arguments>
ReturnType invoke_snapshot_test_function(TargetAddress target, Arguments&&... arguments) {
    static_assert(!std::is_reference_v<ReturnType>,
                  "Snapshot function references with reference return types require an explicit generated adapter.");
    std::array<SnapshotDispatchArgument, sizeof...(Arguments)> boxed{
        box_snapshot_argument(std::forward<Arguments>(arguments))...};
    auto& context = require_current_snapshot_test_context();
    auto result = context.invoke_function(target, std::span<const SnapshotDispatchArgument>{boxed}, typeid(ReturnType));
    if constexpr (std::is_void_v<ReturnType>) {
        return;
    } else {
        if (result.type_erased_value.has_value()) {
            try {
                return std::any_cast<ReturnType>(std::move(result.type_erased_value));
            } catch (const std::bad_any_cast&) {
                throw std::runtime_error{"Snapshot mock result type does not match the compiled function reference."};
            }
        }
        if constexpr (std::is_pointer_v<ReturnType>) {
            if (!result.is_pointer_value)
                throw std::runtime_error{"Snapshot mock result is not a normalized pointer value."};
            return reinterpret_cast<ReturnType>(result.object_pointer);
        } else if (result.is_pointer_value) {
            throw std::runtime_error{"Snapshot mock returned a pointer for a non-pointer function reference."};
        }
        if constexpr (std::is_trivially_copyable_v<ReturnType>) {
            if (result.representation.size() == sizeof(ReturnType)) {
                ReturnType value{};
                std::memcpy(std::addressof(value), result.representation.data(), sizeof(ReturnType));
                return value;
            }
        }
        throw std::runtime_error{"Snapshot mock result type or width does not match the compiled function reference."};
    }
}

/// Dispatches an indirect edited call by recorded occurrence without resolving its trace-process function pointer.
/// @tparam ReturnType Static return type inferred from the edited indirect-call expression.
/// @tparam Arguments Static call-site argument types before forwarding.
/// @param arguments Values supplied at this callsite and checked against the next recorded mock.
/// @return The typed recorded result, or no value for a void-returning call.
/// @throws std::runtime_error When no thread context exists or the next mock result has an incompatible type/width.
template <class ReturnType, class... Arguments>
ReturnType invoke_snapshot_test_next_function(Arguments&&... arguments) {
    static_assert(!std::is_reference_v<ReturnType>,
                  "Snapshot indirect references with reference return types require an explicit generated adapter.");
    std::array<SnapshotDispatchArgument, sizeof...(Arguments)> boxed{
        box_snapshot_argument(std::forward<Arguments>(arguments))...};
    auto& context = require_current_snapshot_test_context();
    auto result = context.invoke_next_function(std::span<const SnapshotDispatchArgument>{boxed}, typeid(ReturnType));
    if constexpr (std::is_void_v<ReturnType>) {
        return;
    } else {
        if (result.type_erased_value.has_value()) {
            try {
                return std::any_cast<ReturnType>(std::move(result.type_erased_value));
            } catch (const std::bad_any_cast&) {
                throw std::runtime_error{"Snapshot indirect mock result type does not match the compiled call."};
            }
        }
        if constexpr (std::is_pointer_v<ReturnType>) {
            if (!result.is_pointer_value)
                throw std::runtime_error{"Snapshot indirect mock result is not a normalized pointer value."};
            return reinterpret_cast<ReturnType>(result.object_pointer);
        } else if (result.is_pointer_value) {
            throw std::runtime_error{"Snapshot indirect mock returned a pointer for a non-pointer call."};
        }
        if constexpr (std::is_trivially_copyable_v<ReturnType>) {
            if (result.representation.size() == sizeof(ReturnType)) {
                ReturnType value{};
                std::memcpy(std::addressof(value), result.representation.data(), sizeof(ReturnType));
                return value;
            }
        }
        throw std::runtime_error{"Snapshot indirect mock result type or width does not match the compiled call."};
    }
}

} // namespace recode::patch
