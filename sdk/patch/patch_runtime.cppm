/// @file
/// Provides the public typed function, data, and trampoline helpers for generated patch code.
/// Callers may identify a target with an explicit address descriptor or pass a main-executable
/// RVA directly; both forms resolve through the same loader-aware address path and preserve ASLR.
export module recode.patch.runtime;

import recode.patch.hook_registry;
import recode.patch.snapshot_test_context;
import recode.patch.target_address;
import std;

export namespace recode::patch {

/// Resolves a target descriptor and reports an actionable error if its module cannot be found.
/// @param target Executable or named-module RVA to resolve in the current process.
/// @return The mapped address corresponding to target.
/// @throws std::runtime_error When the target's executable or named module is unavailable.
[[nodiscard]] void* require_target_address(TargetAddress target) {
    // Test mode must fail closed before a generated reference can enter the original target process.
    reject_original_target_access("direct target-address resolution");
    // Returning null would let callers mistake an unresolved image RVA for a valid typed pointer.
    if (auto* address = resolve_target_address(target); address != nullptr)
        return address;
    const auto rva = std::format("0x{:x}", target.rva());
    // Keep the diagnostic specific because patch-load failures are surfaced to the debugger user.
    if (target.kind() == TargetAddressKind::main_executable)
        throw std::runtime_error{"ReCode Patch could not resolve main executable RVA " + rva};
    throw std::runtime_error{"ReCode Patch could not resolve a named-module target at RVA " + rva};
}

/// Returns a typed callable pointer resolved from an explicit target descriptor.
/// @tparam FunctionPointer Pointer-to-function type that matches the generated declaration.
/// @param target Executable or named-module RVA whose address should be resolved.
/// @return A callable pointer of type FunctionPointer.
/// @throws std::runtime_error When target cannot be resolved in the current process.
template <class FunctionPointer> [[nodiscard]] FunctionPointer function(TargetAddress target) {
    static_assert(std::is_pointer_v<FunctionPointer> && std::is_function_v<std::remove_pointer_t<FunctionPointer>>,
                  "function requires a pointer-to-function type");
    // Resolve through the shared descriptor helper so named modules and the main image use one error contract.
    return reinterpret_cast<FunctionPointer>(require_target_address(target));
}

/// Returns a typed callable pointer resolved relative to the current main executable.
/// @tparam FunctionPointer Pointer-to-function type that matches the generated declaration.
/// @param main_executable_rva RVA from the main image's mapped base, not its preferred virtual address.
/// @return A callable pointer of type FunctionPointer at main_executable_rva.
/// @throws std::runtime_error When the main executable or requested RVA cannot be resolved.
template <class FunctionPointer> [[nodiscard]] FunctionPointer function(std::uint64_t main_executable_rva) {
    return function<FunctionPointer>(TargetAddress::main_executable(main_executable_rva));
}

/// Returns a typed lvalue reference to data at an explicit executable or named-module target.
/// @tparam DataType Object type declared for the generated global.
/// @param target Executable or named-module RVA whose object should be referenced.
/// @return A mutable lvalue reference to the object at target.
/// @throws std::runtime_error When target cannot be resolved in the current process.
template <class DataType> [[nodiscard]] DataType& data(TargetAddress target) {
    static_assert(!std::is_function_v<DataType>, "data requires an object type");
    // The reference is intentionally an lvalue so generated assignments update target storage directly.
    return *reinterpret_cast<DataType*>(require_target_address(target));
}

/// Returns a typed lvalue reference to a generated global in the current main executable.
/// @tparam DataType Object type declared for the generated global.
/// @param main_executable_rva RVA from the main image's mapped base, not its preferred virtual address.
/// @return A mutable lvalue reference to the object at main_executable_rva.
/// @throws std::runtime_error When the main executable or requested RVA cannot be resolved.
template <class DataType> [[nodiscard]] DataType& data(std::uint64_t main_executable_rva) {
    return data<DataType>(TargetAddress::main_executable(main_executable_rva));
}

/// Holds an unresolved main-image global RVA and exposes its storage only when an operation uses it.
/// @tparam DataType Object type declared for the generated global, including array types.
/// The proxy avoids resolving process addresses during DLL static initialization while preserving
/// ordinary lvalue behavior for generated reads and writes.
template <class DataType> class DataReference {
public:
    /// Creates a lazy reference to an object in the current main executable.
    /// @param main_executable_rva RVA from the mapped main-image base.
    explicit constexpr DataReference(std::uint64_t main_executable_rva) noexcept
        : target_(TargetAddress::main_executable(main_executable_rva)) {}

    /// Creates a lazy reference to data in an executable or named module.
    /// @param target Stable executable or named-module RVA of the target object.
    explicit constexpr DataReference(TargetAddress target) noexcept : target_(target) {}

    /// Resolves the referenced storage for operations that require its lvalue.
    /// @return Mutable or const storage according to DataType.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    [[nodiscard]] DataType& get() const {
        if (!snapshot_test_execution_active())
            return data<DataType>(target_);
        auto* storage = require_current_snapshot_test_context().resolve_data(target_, typeid(DataType),
                                                                             sizeof(DataType), alignof(DataType));
        if (storage == nullptr)
            throw std::runtime_error{"Snapshot test data reference has no compatible arena-backed global."};
        return *static_cast<DataType*>(storage);
    }

    /// Converts the proxy to the original object lvalue for reads, indexing, and built-in operators.
    /// @return The target object as an lvalue reference.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    operator DataType&() const {
        return get();
    }

    /// Returns the target object's address so address-taking keeps its original meaning.
    /// @return Pointer to the referenced object.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    [[nodiscard]] DataType* operator&() const {
        return &get();
    }

    /// Assigns a value to writable target storage instead of rebinding the proxy's RVA.
    /// @param value Value copied into the target object.
    /// @return This proxy for assignment chaining.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    DataReference& operator=(const DataType& value)
        requires std::is_assignable_v<DataType&, const DataType&>
    {
        get() = value;
        return *this;
    }

    /// Copies the other target object's value while retaining this proxy's RVA.
    /// @param other Proxy whose resolved value is copied to this target.
    /// @return This proxy for assignment chaining.
    /// @throws std::runtime_error When either target cannot be resolved.
    DataReference& operator=(const DataReference& other)
        requires std::is_assignable_v<DataType&, const DataType&>
    {
        get() = other.get();
        return *this;
    }

    /// Applies a generated compound addition directly to target storage.
    /// @param value Right-hand operand accepted by DataType's `+=` operator.
    /// @return This proxy for chained compound assignments.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class Value>
        requires requires(DataType& target, Value&& operand) { target += std::forward<Value>(operand); }
    DataReference& operator+=(Value&& value) {
        get() += std::forward<Value>(value);
        return *this;
    }

    /// Applies a generated compound subtraction directly to target storage.
    /// @param value Right-hand operand accepted by DataType's `-=` operator.
    /// @return This proxy for chained compound assignments.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class Value>
        requires requires(DataType& target, Value&& operand) { target -= std::forward<Value>(operand); }
    DataReference& operator-=(Value&& value) {
        get() -= std::forward<Value>(value);
        return *this;
    }

    /// Applies a generated compound multiplication directly to target storage.
    /// @param value Right-hand operand accepted by DataType's `*=` operator.
    /// @return This proxy for chained compound assignments.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class Value>
        requires requires(DataType& target, Value&& operand) { target *= std::forward<Value>(operand); }
    DataReference& operator*=(Value&& value) {
        get() *= std::forward<Value>(value);
        return *this;
    }

    /// Applies a generated compound division directly to target storage.
    /// @param value Right-hand operand accepted by DataType's `/=` operator.
    /// @return This proxy for chained compound assignments.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class Value>
        requires requires(DataType& target, Value&& operand) { target /= std::forward<Value>(operand); }
    DataReference& operator/=(Value&& value) {
        get() /= std::forward<Value>(value);
        return *this;
    }

    /// Applies a generated compound remainder directly to target storage.
    /// @param value Right-hand operand accepted by DataType's `%=` operator.
    /// @return This proxy for chained compound assignments.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class Value>
        requires requires(DataType& target, Value&& operand) { target %= std::forward<Value>(operand); }
    DataReference& operator%=(Value&& value) {
        get() %= std::forward<Value>(value);
        return *this;
    }

    /// Applies generated compound bitwise AND directly to target storage.
    /// @param value Right-hand operand accepted by DataType's `&=` operator.
    /// @return This proxy for chained compound assignments.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class Value>
        requires requires(DataType& target, Value&& operand) { target &= std::forward<Value>(operand); }
    DataReference& operator&=(Value&& value) {
        get() &= std::forward<Value>(value);
        return *this;
    }

    /// Applies generated compound bitwise OR directly to target storage.
    /// @param value Right-hand operand accepted by DataType's `|=` operator.
    /// @return This proxy for chained compound assignments.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class Value>
        requires requires(DataType& target, Value&& operand) { target |= std::forward<Value>(operand); }
    DataReference& operator|=(Value&& value) {
        get() |= std::forward<Value>(value);
        return *this;
    }

    /// Applies generated compound bitwise XOR directly to target storage.
    /// @param value Right-hand operand accepted by DataType's `^=` operator.
    /// @return This proxy for chained compound assignments.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class Value>
        requires requires(DataType& target, Value&& operand) { target ^= std::forward<Value>(operand); }
    DataReference& operator^=(Value&& value) {
        get() ^= std::forward<Value>(value);
        return *this;
    }

    /// Applies generated compound left shift directly to target storage.
    /// @param value Shift count accepted by DataType's `<<=` operator.
    /// @return This proxy for chained compound assignments.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class Value>
        requires requires(DataType& target, Value&& operand) { target <<= std::forward<Value>(operand); }
    DataReference& operator<<=(Value&& value) {
        get() <<= std::forward<Value>(value);
        return *this;
    }

    /// Applies generated compound right shift directly to target storage.
    /// @param value Shift count accepted by DataType's `>>=` operator.
    /// @return This proxy for chained compound assignments.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class Value>
        requires requires(DataType& target, Value&& operand) { target >>= std::forward<Value>(operand); }
    DataReference& operator>>=(Value&& value) {
        get() >>= std::forward<Value>(value);
        return *this;
    }

    /// Increments writable arithmetic or iterator-like target storage in place.
    /// @return This proxy after prefix increment.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    DataReference& operator++() {
        ++get();
        return *this;
    }

    /// Increments writable target storage and returns its prior value.
    /// @return A copy of the target value before increment.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    /// @param unused Required postfix-operator discriminator with no runtime meaning.
    DataType operator++(int unused)
        requires std::is_copy_constructible_v<DataType>
    {
        static_cast<void>(unused);
        DataType previous = get();
        ++get();
        return previous;
    }

    /// Decrements writable arithmetic or iterator-like target storage in place.
    /// @return This proxy after prefix decrement.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    DataReference& operator--() {
        --get();
        return *this;
    }

    /// Decrements writable target storage and returns its prior value.
    /// @return A copy of the target value before decrement.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    /// @param unused Required postfix-operator discriminator with no runtime meaning.
    DataType operator--(int unused)
        requires std::is_copy_constructible_v<DataType>
    {
        static_cast<void>(unused);
        DataType previous = get();
        --get();
        return previous;
    }

    /// Indexes an array, pointer, or indexable object stored at the target RVA.
    /// @param index Index forwarded to the underlying subscript operation.
    /// @return The underlying indexed element with its original value category.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class Index>
        requires requires(DataType& target, Index&& offset) { target[std::forward<Index>(offset)]; }
    decltype(auto) operator[](Index&& index) const {
        return get()[std::forward<Index>(index)];
    }

    /// Dereferences a pointer-valued generated global without copying its pointer value.
    /// @return The pointed-to object with its original value category.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    decltype(auto) operator*() const
        requires requires(DataType& target) { *target; }
    {
        return *get();
    }

    /// Provides member access for pointer-valued generated globals.
    /// @return The target pointer value used by the compiler for member access.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    [[nodiscard]] auto operator->() const
        requires std::is_pointer_v<DataType>
    {
        return get();
    }

private:
    /// Stores the stable RVA descriptor until runtime or test mode resolves its backing storage.
    TargetAddress target_;
};

/// Creates a lazy typed proxy for a main-executable global without resolving it during DLL load.
/// @tparam DataType Object type declared for the generated global.
/// @param main_executable_rva RVA from the mapped main-image base.
/// @return A DataReference whose operators access the target global on demand.
template <class DataType>
[[nodiscard]] constexpr DataReference<DataType> data_reference(std::uint64_t main_executable_rva) {
    static_assert(!std::is_function_v<DataType>, "data_reference requires an object type");
    return DataReference<DataType>{main_executable_rva};
}

/// Creates a lazy typed proxy for a named-module global without resolving it during DLL load.
/// @tparam DataType Object type declared for the generated global.
/// @param target Stable executable or named-module RVA of the global.
/// @return A DataReference routed to live process memory or the active test arena.
template <class DataType> [[nodiscard]] constexpr DataReference<DataType> data_reference(TargetAddress target) {
    static_assert(!std::is_function_v<DataType>, "data_reference requires an object type");
    return DataReference<DataType>{target};
}

/// Stores a main-image function RVA and adapts each call to the argument list present in edited code.
/// @tparam FunctionPointer Canonical generated function-pointer type used to retain the return type.
/// The call operator deliberately does not enforce the stale declaration's parameter count: native x64
/// code and lifted expressions can expose different prototypes, but each edited expression controls the
/// ABI argument registers actually supplied at that call site.
template <class FunctionPointer> class FunctionReference;

/// Implements lazy call-site dispatch for an ordinary generated function-pointer declaration.
/// @tparam ReturnType Return type recovered for the canonical target declaration.
/// @tparam DeclaredArguments Canonical parameter types, retained only as type identity for the factory.
template <class ReturnType, class... DeclaredArguments> class FunctionReference<ReturnType (*)(DeclaredArguments...)> {
public:
    /// Names the canonical pointer type accepted by legacy function-pointer expressions.
    using FunctionPointerType = ReturnType (*)(DeclaredArguments...);

    /// Creates a lazy callable for a function in the current main executable.
    /// @param main_executable_rva RVA from the mapped main-image base.
    explicit constexpr FunctionReference(std::uint64_t main_executable_rva) noexcept
        : target_(TargetAddress::main_executable(main_executable_rva)) {}

    /// Creates a lazy callable for a function in an executable or named module.
    /// @param target Stable executable or named-module RVA of the target function.
    explicit constexpr FunctionReference(TargetAddress target) noexcept : target_(target) {}

    /// Converts to the canonical pointer type for address-taking and explicit callback casts.
    /// @return A typed pointer to the target function.
    /// @throws std::runtime_error When the target cannot be resolved or test mode blocks pointer escape.
    operator FunctionPointerType() const {
        reject_original_target_access("function-reference conversion to a native function pointer");
        return reinterpret_cast<FunctionPointerType>(require_target_address(target_));
    }

    /// Invokes the target using the arguments actually present in the edited source expression.
    /// @tparam Arguments Call-site argument types after normal function-argument decay.
    /// @param arguments Values forwarded to the target under the x64 platform ABI.
    /// @return The canonical function return value, or no value for void-returning targets.
    /// @throws std::runtime_error When the main executable or RVA cannot be resolved.
    template <class... Arguments> ReturnType operator()(Arguments&&... arguments) const {
        // An active test must dispatch by stable identity and may never call the trace-producing executable.
        if (snapshot_test_execution_active())
            return invoke_snapshot_test_function<ReturnType>(target_, std::forward<Arguments>(arguments)...);
        using CallPointer = ReturnType (*)(std::decay_t<Arguments>...);
        auto target = reinterpret_cast<CallPointer>(require_target_address(target_));
        // Preserve void calls without forming an invalid return expression.
        if constexpr (std::is_void_v<ReturnType>) {
            target(std::forward<Arguments>(arguments)...);
        } else {
            return target(std::forward<Arguments>(arguments)...);
        }
    }

private:
    /// Stores the stable RVA descriptor until runtime or test mode resolves it.
    TargetAddress target_;
};

/// Creates a lazy callable reference that accepts the argument list used by each generated call site.
/// @tparam FunctionPointer Canonical generated pointer type whose return type is preserved.
/// @param main_executable_rva RVA from the mapped main-image base.
/// @return A FunctionReference that resolves the target when called.
template <class FunctionPointer>
[[nodiscard]] constexpr FunctionReference<FunctionPointer> function_reference(std::uint64_t main_executable_rva) {
    static_assert(std::is_pointer_v<FunctionPointer> && std::is_function_v<std::remove_pointer_t<FunctionPointer>>,
                  "function_reference requires a pointer-to-function type");
    return FunctionReference<FunctionPointer>{main_executable_rva};
}

/// Creates a lazy callable reference to an executable or named-module function.
/// @tparam FunctionPointer Canonical generated pointer type whose return type is preserved.
/// @param target Stable executable or named-module RVA of the referenced function.
/// @return A FunctionReference that dispatches through the active test context or live process.
template <class FunctionPointer>
[[nodiscard]] constexpr FunctionReference<FunctionPointer> function_reference(TargetAddress target) {
    static_assert(std::is_pointer_v<FunctionPointer> && std::is_function_v<std::remove_pointer_t<FunctionPointer>>,
                  "function_reference requires a pointer-to-function type");
    return FunctionReference<FunctionPointer>{target};
}

/// Routes one recompiled indirect call through the next recorded mock while deferring its call expression in test mode.
/// @tparam Callable Generic call expression that invokes the recompiled function or virtual method when called.
/// @tparam Arguments Actual ABI arguments supplied by the edited expression.
/// @param call_expression Deferred call body; it is not evaluated while a snapshot context is active.
/// @param arguments Values passed to the call and checked against the next ordered mock.
/// @return The next recorded mock result in test mode or the live function's result otherwise.
/// @throws std::runtime_error When test-mode mock order, arguments, or result type do not match the snapshot.
template <class Callable, class... Arguments>
auto invoke_indirect_call(Callable&& call_expression, Arguments&&... arguments)
    -> std::invoke_result_t<Callable, Arguments...> {
    using ReturnType = std::invoke_result_t<Callable, Arguments...>;
    static_assert(!std::is_reference_v<ReturnType>,
                  "Indirect snapshot calls with reference return types require an explicit generated adapter.");
    if (snapshot_test_execution_active())
        return invoke_snapshot_test_next_function<ReturnType>(std::forward<Arguments>(arguments)...);

    // The deferred body preserves the original function-pointer or member-call expression in normal patch execution.
    if constexpr (std::is_void_v<ReturnType>) {
        std::invoke(std::forward<Callable>(call_expression), std::forward<Arguments>(arguments)...);
    } else {
        return std::invoke(std::forward<Callable>(call_expression), std::forward<Arguments>(arguments)...);
    }
}

/// Routes an indirect call through a stable original callee identity when the edited source can name that target.
/// @tparam Callable Deferred call body for the recompiled function-pointer expression.
/// @tparam Arguments Actual ABI arguments supplied by the edited expression.
/// @param callee Stable module-relative identity recorded for the original destination.
/// @param call_expression Deferred body evaluated only during normal patch execution.
/// @param arguments Values validated against the next mock after identity and order are checked.
/// @return The recorded mock result in snapshot mode or the live function's result otherwise.
/// @throws std::runtime_error When identity, occurrence, arguments, or return type differs from the snapshot.
template <class Callable, class... Arguments>
auto invoke_indirect_call(TargetAddress callee, Callable&& call_expression, Arguments&&... arguments)
    -> std::invoke_result_t<Callable, Arguments...> {
    using ReturnType = std::invoke_result_t<Callable, Arguments...>;
    static_assert(!std::is_reference_v<ReturnType>,
                  "Indirect snapshot calls with reference return types require an explicit generated adapter.");
    if (snapshot_test_execution_active())
        return invoke_snapshot_test_function<ReturnType>(callee, std::forward<Arguments>(arguments)...);

    // Explicit identity metadata is inert in live mode; the original deferred expression still determines execution.
    if constexpr (std::is_void_v<ReturnType>) {
        std::invoke(std::forward<Callable>(call_expression), std::forward<Arguments>(arguments)...);
    } else {
        return std::invoke(std::forward<Callable>(call_expression), std::forward<Arguments>(arguments)...);
    }
}

/// Routes a deferred C++ member call while including its implicit object pointer in mock argument validation.
/// @tparam Callable Deferred member-call body whose explicit arguments determine the compiled result type.
/// @tparam ThisPointer Pointer to the receiver object, supplied separately because C++ hides it from the call syntax.
/// @tparam Arguments Explicit source-level arguments passed to the member function.
/// @param call_expression Member invocation evaluated only when no snapshot context is active.
/// @param this_pointer Receiver address occupying the first Windows x64 positional slot for an instance method.
/// @param arguments Explicit call arguments checked after the normalized receiver pointer.
/// @return The recorded mock result in snapshot mode or the actual member-call result in live mode.
/// @throws std::runtime_error When snapshot order, receiver identity, argument values, or return type is incompatible.
template <class Callable, class ThisPointer, class... Arguments>
auto invoke_indirect_member_call(Callable&& call_expression, ThisPointer&& this_pointer, Arguments&&... arguments)
    -> std::invoke_result_t<Callable, Arguments...> {
    using ReturnType = std::invoke_result_t<Callable, Arguments...>;
    static_assert(std::is_pointer_v<std::remove_reference_t<ThisPointer>>,
                  "Indirect member snapshot calls require an addressable receiver pointer.");
    static_assert(!std::is_reference_v<ReturnType>,
                  "Indirect snapshot calls with reference return types require an explicit generated adapter.");
    if (snapshot_test_execution_active())
        return invoke_snapshot_test_next_function<ReturnType>(std::forward<ThisPointer>(this_pointer),
                                                              std::forward<Arguments>(arguments)...);

    // The receiver participates in mock identity checks but the native member-call syntax supplies it implicitly.
    if constexpr (std::is_void_v<ReturnType>) {
        std::invoke(std::forward<Callable>(call_expression), std::forward<Arguments>(arguments)...);
    } else {
        return std::invoke(std::forward<Callable>(call_expression), std::forward<Arguments>(arguments)...);
    }
}

/// Routes a member call through a stable original destination while validating its hidden receiver as ABI argument 0.
/// @tparam Callable Deferred member-call body whose explicit arguments determine the compiled result type.
/// @tparam ThisPointer Pointer to the receiver object, supplied separately because C++ hides it from call syntax.
/// @tparam Arguments Explicit source-level arguments passed to the member function.
/// @param callee Stable module-relative identity of the concrete original method selected for this invocation.
/// @param call_expression Member invocation evaluated only in normal patch execution.
/// @param this_pointer Receiver address checked before the explicit positional arguments.
/// @param arguments Explicit call values checked against the same ordered mock.
/// @return The recorded mock result in snapshot mode or the actual member-call result in live mode.
/// @throws std::runtime_error When destination identity, argument identity, occurrence, or result type differs.
template <class Callable, class ThisPointer, class... Arguments>
auto invoke_indirect_member_call(TargetAddress callee, Callable&& call_expression, ThisPointer&& this_pointer,
                                 Arguments&&... arguments) -> std::invoke_result_t<Callable, Arguments...> {
    using ReturnType = std::invoke_result_t<Callable, Arguments...>;
    static_assert(std::is_pointer_v<std::remove_reference_t<ThisPointer>>,
                  "Indirect member snapshot calls require an addressable receiver pointer.");
    static_assert(!std::is_reference_v<ReturnType>,
                  "Indirect snapshot calls with reference return types require an explicit generated adapter.");
    if (snapshot_test_execution_active())
        return invoke_snapshot_test_function<ReturnType>(callee, std::forward<ThisPointer>(this_pointer),
                                                         std::forward<Arguments>(arguments)...);

    // The stable trace identity is used only by isolated tests; live mode evaluates the original member expression.
    if constexpr (std::is_void_v<ReturnType>) {
        std::invoke(std::forward<Callable>(call_expression), std::forward<Arguments>(arguments)...);
    } else {
        return std::invoke(std::forward<Callable>(call_expression), std::forward<Arguments>(arguments)...);
    }
}

/// Stores a hook RVA and calls its MinHook trampoline only after initialization has installed it.
/// @tparam FunctionPointer Canonical generated function-pointer type used to retain the return type.
/// Like FunctionReference, the call operator accepts the argument list present in the edited expression.
template <class FunctionPointer> class OriginalFunctionReference;

/// Implements lazy, call-site-adapted access to a hook's original implementation.
/// @tparam ReturnType Return type recovered for the hooked function.
/// @tparam DeclaredArguments Canonical parameter types retained as type identity for the factory.
template <class ReturnType, class... DeclaredArguments>
class OriginalFunctionReference<ReturnType (*)(DeclaredArguments...)> {
public:
    /// Creates a reference that stores only the hook's main-executable RVA.
    /// @param main_executable_rva RVA registered for the replacement hook.
    explicit constexpr OriginalFunctionReference(std::uint64_t main_executable_rva) noexcept
        : rva_(main_executable_rva) {}

    /// Invokes the installed trampoline using the arguments present at this call site.
    /// @tparam Arguments Call-site argument types after normal function-argument decay.
    /// @param arguments Values forwarded to the original function under the x64 platform ABI.
    /// @return The original function's recovered return value, or no value for void functions.
    /// @throws std::runtime_error When the hook has not installed an original trampoline.
    template <class... Arguments> ReturnType operator()(Arguments&&... arguments) const {
        // Calling an original trampoline would execute code outside the isolated mock boundary.
        reject_original_target_access("original-reference trampoline call");
        const auto target_address = TargetAddress::main_executable(rva_);
        auto* trampoline = original_trampoline(target_address);
        // A missing trampoline means initialization has not completed; never fall back to the hooked entry.
        if (trampoline == nullptr)
            throw std::runtime_error{"ReCode Patch has no installed original trampoline for the requested target"};
        using CallPointer = ReturnType (*)(std::decay_t<Arguments>...);
        auto target = reinterpret_cast<CallPointer>(trampoline);
        // Preserve void calls without forming an invalid return expression.
        if constexpr (std::is_void_v<ReturnType>) {
            target(std::forward<Arguments>(arguments)...);
        } else {
            return target(std::forward<Arguments>(arguments)...);
        }
    }

private:
    /// Stores the RVA until a call resolves the installed trampoline.
    std::uint64_t rva_;
};

/// Creates a lazy callable reference to the original implementation of a registered main-image hook.
/// @tparam FunctionPointer Canonical generated pointer type whose return type is preserved.
/// @param main_executable_rva RVA registered for the replacement hook.
/// @return An OriginalFunctionReference that resolves the trampoline only when invoked.
template <class FunctionPointer>
[[nodiscard]] constexpr OriginalFunctionReference<FunctionPointer>
original_reference(std::uint64_t main_executable_rva) {
    static_assert(std::is_pointer_v<FunctionPointer> && std::is_function_v<std::remove_pointer_t<FunctionPointer>>,
                  "original_reference requires a pointer-to-function type");
    return OriginalFunctionReference<FunctionPointer>{main_executable_rva};
}

/// Returns the typed trampoline installed for an explicit hook target.
/// @tparam FunctionPointer Pointer-to-function type that matches the original generated declaration.
/// @param target Executable or named-module RVA whose installed trampoline is requested.
/// @return A callable pointer to the original function implementation.
/// @throws std::runtime_error When no original trampoline is registered for target.
template <class FunctionPointer> [[nodiscard]] FunctionPointer original(TargetAddress target) {
    static_assert(std::is_pointer_v<FunctionPointer> && std::is_function_v<std::remove_pointer_t<FunctionPointer>>,
                  "original requires a pointer-to-function type");
    reject_original_target_access("original trampoline access");
    auto* trampoline = original_trampoline(target);
    // A missing trampoline means the hook has not been installed, so exposing the target as original is unsafe.
    if (trampoline == nullptr)
        throw std::runtime_error{"ReCode Patch has no installed original trampoline for the requested target"};
    return reinterpret_cast<FunctionPointer>(trampoline);
}

} // namespace recode::patch
