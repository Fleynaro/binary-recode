// Module purpose: This module defines strongly typed identities that prevent unrelated IDs from being interchanged.
// Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to
// project lifecycle or native implementations.
export module recode.core.identifiers;

import std;

export namespace recode::core {

/// Stores a stable identifier without allowing callers to confuse it with an unrelated string.
/// The project uses canonical textual identifiers in the MVP so event codecs remain portable.
template <class Tag> class StrongIdentifier final {
public:
    /// Constructs an empty identifier for optional/uninitialized values.
    StrongIdentifier() = default;

    /// Constructs an identifier from its canonical textual representation.
    /// @param value Canonical textual representation to store in this identifier.
    explicit StrongIdentifier(std::string value) : value_(std::move(value)) {}

    /// Returns the canonical identifier text.
    [[nodiscard]] const std::string& value() const noexcept {
        return value_;
    }

    /// Reports whether this identifier has a usable value.
    [[nodiscard]] bool empty() const noexcept {
        return value_.empty();
    }

    /// Provides boolean validity checks without implicit string conversion.
    explicit operator bool() const noexcept {
        return !empty();
    }

    /// Compares identifiers by their canonical representation.
    friend auto operator<=>(const StrongIdentifier&, const StrongIdentifier&) = default;

private:
    /// Canonical serialized identifier carried by this strongly typed wrapper.
    std::string value_;
};

/// Tags the identifier of a project session.
struct ProjectIdTag;
/// Tags the identifier of an input artifact.
struct ArtifactIdTag;
/// Tags the identifier of a projected entity.
struct EntityIdTag;
/// Tags a project-owned namespace identity independently of its current C++ path.
struct NamespaceIdTag;
/// Tags the identifier of a command request.
struct CommandIdTag;
/// Tags the identifier of a persisted event.
struct EventIdTag;
/// Tags a request/response correlation.
struct CorrelationIdTag;
/// Tags the event or command that caused a new event.
struct CausationIdTag;
/// Tags one automatic analysis run.
struct AnalysisRunIdTag;
/// Tags one user-visible logical operation independently of its distributed trace.
struct OperationIdTag;

/// Stable project identifier.
using ProjectId = StrongIdentifier<ProjectIdTag>;
/// Stable artifact identifier.
using ArtifactId = StrongIdentifier<ArtifactIdTag>;
/// Stable projected entity identifier.
using EntityId = StrongIdentifier<EntityIdTag>;
/// Stable identity of a logical namespace; its rendered C++ path may change over time.
using NamespaceId = StrongIdentifier<NamespaceIdTag>;
/// Stable command identifier.
using CommandId = StrongIdentifier<CommandIdTag>;
/// Stable event identifier.
using EventId = StrongIdentifier<EventIdTag>;
/// Stable correlation identifier.
using CorrelationId = StrongIdentifier<CorrelationIdTag>;
/// Stable causation identifier.
using CausationId = StrongIdentifier<CausationIdTag>;
/// Stable analysis-run identifier.
using AnalysisRunId = StrongIdentifier<AnalysisRunIdTag>;
/// Stable identifier for one logical user operation across frontend, backend, and queued work.
using OperationId = StrongIdentifier<OperationIdTag>;
/// Represents a monotonically increasing position in one project's event log.
struct Revision {
    /// Monotonic project revision number represented by this value.
    std::uint64_t value{};

    /// Compares revisions by their log position.
    friend auto operator<=>(const Revision&, const Revision&) = default;
};

/// Creates a deterministic identifier suitable for project-local generated entities.
/// @param prefix Identifier prefix used to generate the strong ID.
/// @param ordinal Stable ordinal used to construct the generated identifier.
[[nodiscard]] inline std::string make_identifier(std::string_view prefix, std::uint64_t ordinal) {
    return std::string(prefix) + "-" + std::to_string(ordinal);
}

/// Creates the canonical address-derived identity shared by backend functions and generated-source paths.
/// @param address Function entry offset whose stable textual identity is needed.
/// @return Uppercase `FUN_` identity with the address encoded in hexadecimal and no `0x` prefix.
[[nodiscard]] inline std::string make_function_identifier(std::uint64_t address) {
    return std::format("FUN_{:X}", address);
}

} // namespace recode::core

export namespace std {

/// Hashes strong identifiers using their canonical string representation.
template <class Tag> struct hash<recode::core::StrongIdentifier<Tag>> {
    /// Returns a hash value for the supplied strongly typed identifier.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] std::size_t operator()(const recode::core::StrongIdentifier<Tag>& id) const noexcept {
        return std::hash<std::string>{}(id.value());
    }
};

} // namespace std
