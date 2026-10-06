// File purpose: Shares the small polymorphic and pointer-chase object layouts between the real debuggee and separately
// optimized snapshot functions. TTD records genuine MSVC dispatch and pointer edges while snapshots retain only
// caller-root-relative object identities, never process vtable or heap addresses.

/// Describes the receiver layout consumed by the virtual-call snapshot fixture.
/// @details Its vtable is present only in the original TTD process; snapshot replay must mock the selected method.
struct SnapshotVirtualEntity {
    /// Dispatches one value through the concrete class implementation.
    /// @param value Scalar method argument occupying the second Windows x64 positional slot after `this`.
    /// @return A deterministic value that distinguishes the concrete override in the trace.
    virtual unsigned int update(unsigned int value) noexcept = 0;

    /// Mutable field read by the tested wrapper after the virtual call, making the receiver object caller-visible.
    unsigned int state{};
};

/// Provides the first concrete override used to verify one dynamic destination at a shared virtual callsite.
struct SnapshotVirtualPlayer final : SnapshotVirtualEntity {
    /// Applies player-specific state and returns a deterministic override result.
    /// @param value Scalar input supplied at the virtual call boundary.
    /// @return Updated state multiplied by two and offset by one.
    __declspec(dllexport) unsigned int update(unsigned int value) noexcept override;
};

/// Provides a distinct override so one callsite can resolve to a second concrete identity in another invocation.
struct SnapshotVirtualNpc final : SnapshotVirtualEntity {
    /// Applies NPC-specific state and returns a deterministic override result.
    /// @param value Scalar input supplied at the virtual call boundary.
    /// @return State after subtraction, offset by eleven.
    __declspec(dllexport) unsigned int update(unsigned int value) noexcept override;
};

/// Represents the nested object whose scalar is mutated repeatedly through one carried pointer value.
struct SnapshotPointerChaseNode {
    /// Scalar at offset zero, reached through the known-root pointer field and retained across loop back edges.
    volatile unsigned int value{};
    /// Padding word keeps the pointed-to object size stable without changing the scalar access path.
    unsigned int reserved{};
};

/// Provides a known argument-root field that points to the node reused across the observed dynamic loop.
struct SnapshotPointerChaseState {
    /// Non-pointer prefix that places the known-root pointer field at byte offset eight.
    unsigned long long tag{};
    /// Rooted edge to the nested node; TTD's numeric address is never used as independent identity evidence.
    SnapshotPointerChaseNode* node{};
};

/// Links the exported caller whose concrete virtual destination varies with the receiver's dynamic class.
/// @param entity Address of the polymorphic object whose state is read after the mocked call.
/// @param value Scalar passed to the selected override in positional slot one.
/// @return Override result plus the caller-observed receiver state.
extern "C" __declspec(dllexport) unsigned int snapshot_virtual_dispatch(SnapshotVirtualEntity* entity,
                                                                        unsigned int value) noexcept;
