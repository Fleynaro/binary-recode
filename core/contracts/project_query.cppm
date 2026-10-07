// Module purpose: This module declares the revision-stamped, read-only project query surface, including candidate
// support, selection holes, and per-resource semantic authority. It keeps shared callers independent of runtime
// infrastructure so implementations can be composed or replaced without changing the core interface.
export module recode.core.contracts.project_query;

import std;
import recode.core.address;
import recode.core.address_range;
import recode.core.data_object;
import recode.core.function;
import recode.core.identifiers;
import recode.core.instruction;
import recode.core.memory_region;
import recode.core.reference;
import recode.core.symbol;
import recode.core.data_type;
import recode.core.hypothesis;
import recode.core.function_candidates;
import recode.core.high_pcode_graph;
import recode.core.abi_call_endpoints;
import recode.core.type_relations;
import recode.core.struct_field;

export namespace recode::core::contracts {

/// Names one independently migrated category of recovered program knowledge.
enum class SemanticKind : std::uint8_t {
    /// Function entry, body ranges, decode boundaries, and control-flow membership.
    function_body,
    /// Human-readable function names attached to a stable function subject.
    function_name,
    /// Return, parameter, calling-convention, and effect interpretations.
    function_prototype,
    /// Recovered data-type, field, and layout interpretations.
    data_type
};

/// Identifies which representation is allowed to define the current compatibility value for one semantic kind.
enum class SemanticAuthority : std::uint8_t {
    /// The established legacy state events remain the current compatibility source.
    legacy,
    /// Eligible hypothesis candidates and their selected resolution define the compatibility value.
    hypothesis
};

/// Describes one semantic kind's durable write and read authority for a resource.
/// @param kind Semantic category whose authority is being recorded.
/// @return Stable event-key spelling, or an empty view for an invalid enum value.
[[nodiscard]] inline std::string_view semantic_kind_key(SemanticKind kind) noexcept {
    switch (kind) {
        case SemanticKind::function_body:
            return "function_body";
        case SemanticKind::function_name:
            return "function_name";
        case SemanticKind::function_prototype:
            return "function_prototype";
        case SemanticKind::data_type:
            return "data_type";
    }
    return {};
}

/// Describes the durable user preference for one function-entry candidate partition.
struct FunctionBodySelection final {
    /// Candidate chosen only when exactly one eligible preference exists for this entry.
    std::optional<HypothesisId> selected_candidate;
    /// Distinct eligible candidate IDs retained when incompatible user preferences create a hole.
    std::vector<HypothesisId> conflicting_candidates;
    /// Eligible preference hypotheses that explain either the selection or its conflict.
    std::vector<HypothesisId> preference_hypotheses;

    /// Supports stable comparisons of a pinned preference view and its conflict explanations.
    friend bool operator==(const FunctionBodySelection&, const FunctionBodySelection&) = default;
};

/// Describes one body-owned name proposition visible to a candidate-aware caller.
struct FunctionNameCandidate final {
    /// Durable identity of the immutable name proposition.
    HypothesisId id;
    /// Name value asserted for exactly one body candidate.
    std::string name;
    /// Whether this name proposition has grounded support in the captured revision.
    bool eligible{};
};

/// Describes one immutable body interpretation and only names that require this exact body.
struct FunctionBodyCandidate final {
    /// Durable identity used to decompile, select, or cite this body interpretation.
    HypothesisId id;
    /// Canonical half-open ranges and exact decoder-byte evidence carried by the hypothesis.
    FunctionBodyHypothesisPayload body;
    /// Whether the body proposition has grounded support in the captured revision.
    bool eligible{};
    /// Names whose mandatory owner reference is this candidate, in stable ID order.
    std::vector<FunctionNameCandidate> names;
};

/// Groups all body interpretations with their selection state at one pinned project revision.
struct FunctionBodyCandidateListing final {
    /// Revision captured with this candidate set and its preference state.
    Revision revision;
    /// Durable selected candidate or explicit conflicting preference candidates for the same entry.
    FunctionBodySelection selection;
    /// All immutable candidates, including unsupported history, ordered by hypothesis ID.
    std::vector<FunctionBodyCandidate> candidates;
};

/// Provides a pinned read-only hypothesis and support view from one committed project revision.
class IHypothesisQuery {
public:
    /// Releases a pinned hypothesis view through its contract.
    virtual ~IHypothesisQuery() = default;

    /// Returns the project revision captured by this immutable hypothesis view.
    [[nodiscard]] virtual Revision revision() const = 0;

    /// Returns one immutable proposition by its stable semantic identity.
    /// @param id Stable proposition identity to look up.
    [[nodiscard]] virtual std::optional<HypothesisRecord> hypothesis(const HypothesisId& id) const = 0;

    /// Copies one bounded byte range without copying the complete potentially large hypothesis payload.
    /// @param id Stable proposition identity whose payload is being read.
    /// @param byte_offset First payload byte represented by the returned slice.
    /// @param max_bytes Maximum payload bytes to copy; callers must provide a positive bounded value.
    /// @return Identity metadata and the requested byte range, or no value when the identity/range is unavailable.
    [[nodiscard]] virtual std::optional<HypothesisPayloadSlice>
    hypothesis_payload_slice(const HypothesisId& id, std::size_t byte_offset, std::size_t max_bytes) const = 0;

    /// Decodes one retained native CFG/DFG section into a bounded typed page from this captured revision.
    /// @param id Stable immutable graph hypothesis whose payload is queried.
    /// @param section Graph collection to enumerate; the implementation rejects collections absent from that graph.
    /// @param offset Zero-based item offset in deterministic graph/operand order.
    /// @param limit Positive maximum item count, capped at 256 by the portable graph decoder.
    /// @return Typed graph page or a diagnostic when the ID, section, payload, or bounds are invalid.
    [[nodiscard]] virtual Result<HighPcodeGraphPage> hypothesis_graph_page(const HypothesisId& id,
                                                                           HighPcodeGraphSection section,
                                                                           std::size_t offset,
                                                                           std::size_t limit) const = 0;

    /// Returns one sufficient derivation recipe by its stable identity.
    /// @param id Stable recipe identity to look up.
    [[nodiscard]] virtual std::optional<DerivationRecord> derivation(const DerivationId& id) const = 0;

    /// Returns one bounded page of proof alternatives for a hypothesis in stable identity order.
    /// @param conclusion Proposition whose sufficient alternative recipes are requested.
    /// @param offset Zero-based position in the conclusion's stable derivation index.
    /// @param limit Positive maximum number of recipe identities to copy.
    /// @return Pinned recipe IDs and total count, or a diagnostic for invalid bounds.
    [[nodiscard]] virtual Result<SupportingDerivationPage>
    supporting_derivations(const HypothesisId& conclusion, std::size_t offset, std::size_t limit) const = 0;

    /// Returns one bounded direct owner/evidence dependency page from the captured registry epoch.
    /// @param id Owner, conclusion, or evidence premise whose direct relation is queried.
    /// @param mode Selects owned children, premise recipes for a conclusion, or recipes depending on a premise.
    /// @param offset Zero-based stable position in the selected relation index.
    /// @param limit Maximum references copied; must be between 1 and 64.
    /// @return Typed stable references, or a diagnostic for invalid bounds or a missing indexed dependency.
    [[nodiscard]] virtual Result<HypothesisDependencyPage> hypothesis_dependencies(const HypothesisId& id,
                                                                                   HypothesisDependencyMode mode,
                                                                                   std::size_t offset,
                                                                                   std::size_t limit) const = 0;

    /// Returns one bounded page of proposition alternatives for an exact semantic subject.
    /// @param subject Stable question anchor whose alternatives are requested.
    /// @param kind Optional versioned proposition-kind filter; absent includes every kind at the subject.
    /// @param scope Optional exact applicability-scope filter; absent includes every scope at the subject.
    /// @param offset Zero-based position in the stable filtered hypothesis-ID order.
    /// @param limit Maximum summaries copied; implementations must reject zero and cap the value at 64.
    /// @return Identity/support summaries without payload bytes, or a diagnostic for invalid page bounds.
    [[nodiscard]] virtual Result<HypothesisCandidatePage>
    hypothesis_candidates(const SubjectRef& subject, const std::optional<std::string>& kind,
                          const std::optional<ScopeRef>& scope, std::size_t offset, std::size_t limit) const = 0;

    /// Queries connected, currently supported SameType relations from this exact project revision.
    /// @param source Stable occurrence and interpretation level used as the traversal origin.
    /// @param options Applicability scope, guard context, and bounded route/state limits.
    /// @return Deterministic reachable occurrences and separate proof routes, or a diagnostic for invalid limits or
    /// corrupt relation/index data.
    [[nodiscard]] virtual Result<SameTypeQueryResult> related_types(const TypeOccurrenceRef& source,
                                                                    const SameTypeQueryOptions& options) const = 0;

    /// Queries memory accesses rooted at one supported callee ABI endpoint without inferring a member type.
    /// @param endpoint Stable immutable ABI argument-binding hypothesis to use as the graph-local base value.
    /// @return Exact access-only candidates from its pinned callee DFG, or an error for unsupported/stale ownership.
    [[nodiscard]] virtual Result<AbiCallEndpointFieldAccessPage>
    abi_call_endpoint_field_accesses(const HypothesisId& endpoint, std::size_t offset, std::size_t limit) const = 0;

    /// Queries supported field hypotheses through an exact type subject, ABI endpoint, or graph-local SSA value.
    /// @param target Stable type occurrence, eligible ABI endpoint ID, or exact DFG NodeRef.
    /// @param options Scope/context filters and bounded candidate/route paging options.
    /// @return Typed field propositions with active support recipes and SameType provenance from this pinned revision.
    [[nodiscard]] virtual Result<StructFieldQueryPage> struct_fields(StructFieldQueryTarget target,
                                                                     const StructFieldQueryOptions& options) const = 0;

    /// Returns candidate proposition IDs for one stable subject in deterministic order.
    /// @param subject Stable question anchor whose candidate propositions are requested.
    [[nodiscard]] virtual std::vector<HypothesisId> for_subject(const SubjectRef& subject) const = 0;

    /// Returns every body interpretation asserted at one exact resource entry, including currently unsupported history.
    /// @param resource_identity Stable artifact/resource key used when body subjects were created.
    /// @param entry Space-aware entry address shared by the competing function-body candidates.
    /// @return Candidate IDs in stable order; eligibility is queried separately and no candidate is silently selected.
    [[nodiscard]] virtual std::vector<HypothesisId> function_body_candidates_at(std::string_view resource_identity,
                                                                                const Address& entry) const = 0;

    /// Returns candidate payloads, grounded status, exact body-owned names, and durable selection from one revision.
    /// @param resource_identity Stable artifact/resource key used when candidate subjects were created.
    /// @param entry Space-aware entry whose complete candidate alternatives are requested.
    /// @return Deterministically ordered alternatives, including unsupported history, with one pinned preference view.
    [[nodiscard]] virtual FunctionBodyCandidateListing
    function_body_candidate_listing(std::string_view resource_identity, const Address& entry) const = 0;

    /// Returns every body interpretation whose half-open intervals contain one address in a resource.
    /// @param resource_identity Stable artifact/resource key used when body subjects were created.
    /// @param address Space-aware program address tested against candidate body claims.
    /// @return Candidate IDs in stable order, including unsupported history; callers query eligibility separately.
    [[nodiscard]] virtual std::vector<HypothesisId>
    function_body_candidates_containing(std::string_view resource_identity, const Address& address) const = 0;

    /// Returns every name interpretation asserted at one exact resource entry.
    /// @param resource_identity Stable artifact/resource key used when name subjects were created.
    /// @param entry Space-aware entry address whose alternative names are being inspected.
    /// @return Name-hypothesis IDs in stable order; callers use required references to associate a name with its body.
    [[nodiscard]] virtual std::vector<HypothesisId> function_name_candidates_at(std::string_view resource_identity,
                                                                                const Address& entry) const = 0;

    /// Returns the currently supported user body choice or an explicit conflict for one function entry.
    /// @param resource_identity Stable resource key used by the body's canonical subject.
    /// @param entry Space-aware function entry whose durable selection is requested.
    /// @return One selected candidate, no preference, or the distinct conflicting candidates with their preference IDs.
    [[nodiscard]] virtual FunctionBodySelection function_body_selection_at(std::string_view resource_identity,
                                                                           const Address& entry) const = 0;

    /// Returns propositions that have active grounded support and eligible mandatory owners.
    [[nodiscard]] virtual std::vector<HypothesisId> eligible_hypotheses() const = 0;

    /// Returns active sufficient recipes whose evidence and mandatory owners are all eligible.
    [[nodiscard]] virtual std::vector<DerivationId> eligible_derivations() const = 0;

    /// Returns live assertion tags for one recipe within this pinned revision.
    /// @param id Stable recipe identity whose active support tags are requested.
    [[nodiscard]] virtual std::vector<SupportActivationId> active_activations_of(const DerivationId& id) const = 0;

    /// Resolves one observed assertion tag to the immutable recipe it activates.
    /// @param id Durable support tag named by an activation or withdrawal event.
    /// @return The recipe that owns the tag, or no value when the tag is unknown in this snapshot.
    [[nodiscard]] virtual std::optional<DerivationRecord>
    derivation_for_activation(const SupportActivationId& id) const = 0;
};

/// Provides a revision-stamped read-only view over the current projection.
class IProjectQuery {
public:
    /// Releases a query provider through its contract.
    virtual ~IProjectQuery() = default;

    /// Returns the revision represented by this query view.
    [[nodiscard]] virtual Revision current_revision() const = 0;

    /// Captures one immutable hypothesis query at the current project revision.
    /// @return Shared snapshot that remains stable after later commits publish new project state.
    [[nodiscard]] virtual std::shared_ptr<const IHypothesisQuery> hypothesis_query() const = 0;

    /// Returns which representation owns one semantic kind for a stable resource identity.
    /// @param resource_identity Stable artifact identity used by the relevant hypothesis subjects.
    /// @param kind Semantic kind whose current migration authority is requested.
    /// @return The recorded authority, defaulting to legacy before that kind is explicitly switched.
    [[nodiscard]] virtual SemanticAuthority semantic_authority(std::string_view resource_identity,
                                                               SemanticKind kind) const {
        static_cast<void>(resource_identity);
        static_cast<void>(kind);
        return SemanticAuthority::legacy;
    }

    /// Returns the latest persisted event timestamp for an entity, in Unix milliseconds.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    [[nodiscard]] virtual std::optional<std::uint64_t> last_modified_at(std::string_view entity_id) const = 0;

    /// Returns one instruction at an exact address.
    /// @param address Exact address of the instruction to retrieve.
    [[nodiscard]] virtual std::optional<Instruction> instruction_at(Address address) const = 0;

    /// Returns one function at an entry address.
    /// @param address Entry address of the function to retrieve.
    [[nodiscard]] virtual std::optional<FunctionSnapshot> function_at(Address address) const = 0;

    /// Returns the function containing an address, if known.
    /// @param address Address to locate inside a function body.
    [[nodiscard]] virtual std::optional<FunctionSnapshot> function_containing(Address address) const = 0;

    /// Returns all current functions in deterministic entry order.
    [[nodiscard]] virtual std::vector<FunctionSnapshot> functions() const = 0;

    /// Returns all current instructions in deterministic address order.
    [[nodiscard]] virtual std::vector<Instruction> instructions() const = 0;

    /// Returns matching instructions in address order without copying unrelated project instructions.
    /// It returns one copied instruction per projected address contained by the normalized ranges.
    /// @param ranges Address ranges that bound the operation.
    [[nodiscard]] virtual std::vector<Instruction> instructions_in(const AddressRangeSet& ranges) const = 0;

    /// Returns all current data objects.
    [[nodiscard]] virtual std::vector<DataObject> data_objects() const = 0;

    /// Returns references originating at an address.
    /// @param address Source address whose outgoing references are requested.
    [[nodiscard]] virtual std::vector<Reference> references_from(Address address) const = 0;

    /// Returns current symbols.
    [[nodiscard]] virtual std::vector<Symbol> symbols() const = 0;

    /// Returns current mapped memory regions.
    [[nodiscard]] virtual std::vector<MemoryRegion> memory_regions() const = 0;

    /// Returns all current canonical data-type descriptors in stable ID order.
    [[nodiscard]] virtual std::vector<DataTypeDescriptor> data_types() const = 0;

    /// Returns one canonical data type by stable identity, if it exists.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] virtual std::optional<DataTypeDescriptor> data_type(std::string_view id) const = 0;

    /// Returns all generated type-file bindings in deterministic path order.
    [[nodiscard]] virtual std::vector<DataTypeFileBinding> data_type_files() const = 0;
};

} // namespace recode::core::contracts
