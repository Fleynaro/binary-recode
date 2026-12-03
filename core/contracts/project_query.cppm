// Module purpose: This module declares revision-stamped read-only project queries and bounded project-model
// currentness contracts. It keeps shared callers independent of runtime infrastructure so implementations can be
// composed or replaced without changing the core interface.
export module recode.core.contracts.project_query;

import std;
import recode.core.address;
import recode.core.address_range;
import recode.core.data_object;
import recode.core.function;
import recode.core.function_signature;
import recode.core.flow;
import recode.core.identifiers;
import recode.core.instruction;
import recode.core.memory_region;
import recode.core.processor_context;
import recode.core.reference;
import recode.core.symbol;
import recode.core.data_type;
import recode.core.generated_source;
import recode.core.source_materialization;

export namespace recode::core::contracts {

/// Maximum number of distinct type identities accepted by one compact type-size lookup.
inline constexpr std::size_t maximum_project_model_type_size_lookup_count{4096U};

/// Maximum number of type IDs accepted when resolving display names for one generated file's members.
inline constexpr std::size_t maximum_project_model_type_name_lookup_count{50'000U};

/// Maximum exact type-name/namespace pairs accepted by one indexed source-rendering lookup.
inline constexpr std::size_t maximum_project_model_type_name_owner_lookup_count{50'000U};

/// Maximum number of symbol IDs accepted when resolving display names for one generated file's members.
inline constexpr std::size_t maximum_project_model_symbol_name_lookup_count{4'096U};

/// Maximum number of symbol IDs accepted when hydrating current symbols for one generated-source repair.
inline constexpr std::size_t maximum_project_model_symbol_descriptor_lookup_count{4'096U};

/// Maximum collision-group candidates accepted by one bounded global-symbol lookup.
inline constexpr std::size_t maximum_project_model_symbol_collision_candidate_count{16'384U};

/// Maximum current symbols returned while resolving collision groups for one commit chunk.
inline constexpr std::size_t maximum_project_model_symbol_collision_member_count{65'536U};

/// Maximum exact names checked for conflicts while assigning global-symbol suffixes.
inline constexpr std::size_t maximum_project_model_symbol_name_owner_lookup_count{16'384U};
inline constexpr std::size_t maximum_project_model_entity_name_owner_lookup_count{2'048U};

/// Maximum number of distinct type identities accepted by one batched canonical type-descriptor lookup.
inline constexpr std::size_t maximum_project_model_type_descriptor_lookup_count{4096U};

/// Maximum number of function identities a caller may resolve in one bounded metadata request.
inline constexpr std::size_t maximum_function_identity_metadata_batch_size{500U};

/// Maximum number of function entry addresses accepted by one prototype-metadata lookup.
inline constexpr std::size_t maximum_function_prototype_lookup_batch_size{64U};
/// Maximum number of exact entry addresses accepted by the compact function-presence query.
inline constexpr std::size_t maximum_function_entry_flags_batch_size{512U};

/// Maximum number of entity identities accepted by one batched last-modified lookup.
inline constexpr std::size_t maximum_entity_last_modified_batch_size{500U};
/// Maximum generated-bookmark identities checked in one pinned query batch.
inline constexpr std::size_t maximum_project_model_bookmark_identity_lookup_count{512U};

/// Maximum number of authoritative event payloads retained while resolving function metadata.
inline constexpr std::size_t function_identity_metadata_read_batch_size{64U};

/// Maximum number of full function snapshots returned by one set-oriented identity query.
inline constexpr std::size_t maximum_function_snapshot_identity_batch_size{64U};
inline constexpr std::size_t maximum_generated_source_file_identity_batch_size{250U};
/// Maximum generated-file paths resolved in one set-oriented include-identity lookup.
inline constexpr std::size_t maximum_generated_source_file_path_lookup_count{250U};

/// Carries only the function fields needed for identity-based navigation and list displays.
struct FunctionIdentityMetadata final {
    /// Stable project identity used to correlate the metadata with its request.
    EntityId identity;
    /// Current display name.
    std::string name;
    /// Function entry used by Listing navigation.
    Address entry;
    /// Whether the function is an imported/external linkage stub rather than code in the loaded image.
    bool external{};
    /// C++ namespace path used when a caller needs a readable, fully qualified display name.
    std::string namespace_name;
    /// Stable namespace identity used by dependency invalidation and current-name rendering.
    NamespaceId namespace_id;
};

/// Carries only the function fields needed to install a native call prototype.
struct FunctionPrototypeMetadata final {
    /// Stable identity used to recover an optional signature from a durable artifact.
    EntityId identity;
    /// Exact function entry returned by the address-indexed lookup.
    Address entry;
    /// Current display name used for the native function symbol.
    std::string name;
    /// Namespace used to reconstruct an omitted method receiver type.
    std::string namespace_name;
    /// Whether this function is an imported/external linkage stub.
    bool external{};
    /// Whether the function is known not to return.
    bool no_return{};
    /// Optional exact ABI signature installed for call sites.
    std::optional<FunctionSignature> signature;
    /// Exact function whose ABI is forwarded by this function when it is a verified direct tail thunk.
    std::optional<FunctionKey> thunk_target;
    /// Stable namespace identity used by dependency invalidation and current-name rendering.
    NamespaceId namespace_id;

    /// Supports deterministic provider and projection comparisons.
    friend bool operator==(const FunctionPrototypeMetadata&, const FunctionPrototypeMetadata&) = default;
};

/// Carries the scalar type-size fact needed to size a bounded set of project globals without hydrating full types.
struct ProjectModelDataTypeSize final {
    /// Stable canonical type identity selected by the query.
    std::string type_id;
    /// Declared byte size in the current pinned projection.
    std::uint64_t size{};

    /// Supports deterministic value comparisons in provider tests and query adapters.
    friend bool operator==(const ProjectModelDataTypeSize&, const ProjectModelDataTypeSize&) = default;
};

/// Carries stable identity, readable name, and source-renderer kind for one bounded set of type members.
struct ProjectModelDataTypeName final {
    /// Stable canonical type identity selected by the query.
    std::string type_id;
    /// Current unqualified source/display name.
    std::string name;
    /// Current C++ namespace path, empty for project-global types.
    std::string namespace_name;
    /// Stable data-type kind spelling from the indexed projection.
    std::string kind;

    /// Supports deterministic value comparisons in provider tests and query adapters.
    friend bool operator==(const ProjectModelDataTypeName&, const ProjectModelDataTypeName&) = default;
};

/// Identifies the first current type that owns one exact source name in a namespace.
struct ProjectModelDataTypeNameOwner final {
    /// Exact current source spelling selected from the SQLite type-name index.
    std::string name;
    /// Namespace that scopes the exact type name.
    std::string namespace_name;
    /// Stable current type identity owning that name.
    std::string type_id;

    /// Supports deterministic provider and query comparisons.
    friend bool operator==(const ProjectModelDataTypeNameOwner&, const ProjectModelDataTypeNameOwner&) = default;
};

/// Selects one exact namespace/name pair for a bounded type-name owner lookup.
struct ProjectModelDataTypeNameOwnerCandidate final {
    /// Exact source spelling to check.
    std::string name;
    /// Namespace in which the name must be resolved.
    std::string namespace_name;

    /// Supports deterministic provider and query comparisons.
    friend bool operator==(const ProjectModelDataTypeNameOwnerCandidate&,
                           const ProjectModelDataTypeNameOwnerCandidate&) = default;
};

/// Identifies one current type or function signature that refers to a canonical data type.
struct ProjectModelTypeReferenceOwner final {
    /// Stable owner kind, currently `type` or `function`.
    std::string owner_kind;
    /// Stable current data-type or function identity.
    std::string owner_id;

    /// Supports deterministic provider and projection comparisons.
    friend bool operator==(const ProjectModelTypeReferenceOwner&, const ProjectModelTypeReferenceOwner&) = default;
};

/// Carries the stable identity and current indexed display name for one generated-file global member.
struct ProjectModelSymbolName final {
    /// Stable project symbol identity selected by the query.
    std::string symbol_id;
    /// Current source/display name stored in the SQLite symbol projection.
    std::string name;

    /// Supports deterministic value comparisons in provider tests and query adapters.
    friend bool operator==(const ProjectModelSymbolName&, const ProjectModelSymbolName&) = default;
};

/// Selects a source-name group and legacy spelling for a bounded collision lookup.
struct ProjectModelSymbolCollisionCandidate final {
    /// Sanitized source-safe name shared by the collision group.
    std::string source_name_base;
    /// Exact provider spelling used to find symbols written before collision metadata existed.
    std::string source_name;
    /// Supports deterministic provider and query comparisons.
    friend bool operator==(const ProjectModelSymbolCollisionCandidate&,
                           const ProjectModelSymbolCollisionCandidate&) = default;
};

/// Carries only the indexed fields needed to resolve one current global-symbol collision group.
struct ProjectModelSymbolCollisionMember final {
    /// Candidate base that selected this current symbol.
    std::string source_name_base;
    /// Namespace that scopes this symbol's source-name collision group.
    std::string namespace_name;
    /// Stable current symbol identity.
    std::string symbol_id;
    /// Project-level name currently visible in search, Listing, and generated source.
    std::string name;
    /// Original provider name retained for stable re-analysis assignment.
    std::string source_name;
    /// Persisted collision-group base; empty for a legacy row written before schema version four.
    std::string stored_source_name_base;
    /// Persisted suffix, or zero for a legacy or uncollided symbol.
    std::uint32_t source_name_suffix{};
    /// Address space of this global variable.
    std::string address_space;
    /// Decimal address spelling of this global variable.
    std::string address;

    /// Supports deterministic provider and query comparisons.
    friend bool operator==(const ProjectModelSymbolCollisionMember&,
                           const ProjectModelSymbolCollisionMember&) = default;
};

/// Identifies a current owner of one exact project-level symbol name.
struct ProjectModelSymbolNameOwner final {
    /// Exact current symbol name selected from the SQLite name index.
    std::string name;
    /// Namespace that scopes the exact symbol name.
    std::string namespace_name;
    /// Stable current symbol identity owning that name.
    std::string symbol_id;

    /// Supports deterministic provider and query comparisons.
    friend bool operator==(const ProjectModelSymbolNameOwner&, const ProjectModelSymbolNameOwner&) = default;
};

/// Selects one exact symbol-name and namespace pair for a bounded owner lookup.
struct ProjectModelSymbolNameOwnerCandidate final {
    /// Exact source name to check.
    std::string name;
    /// Namespace in which the name must be unique.
    std::string namespace_name;

    /// Supports deterministic provider and query comparisons.
    friend bool operator==(const ProjectModelSymbolNameOwnerCandidate&,
                           const ProjectModelSymbolNameOwnerCandidate&) = default;
};

/// Identifies a current entity family that reserves a source name inside one namespace.
enum class ProjectModelEntityNameKind : std::uint8_t {
    function,
    data_type,
    global_symbol
};

/// Selects one exact current source name within a stable namespace scope.
struct ProjectModelEntityNameOwnerCandidate final {
    /// Exact canonical source name to check.
    std::string name;
    /// Stable namespace scope; empty denotes global scope.
    NamespaceId namespace_id;

    /// Supports deterministic provider and query comparisons.
    friend bool operator==(const ProjectModelEntityNameOwnerCandidate&,
                           const ProjectModelEntityNameOwnerCandidate&) = default;
};

/// Carries the stable identity and family of one current owner of a scoped source name.
struct ProjectModelEntityNameOwner final {
    /// Exact canonical source name selected from the current SQLite projection.
    std::string name;
    /// Stable namespace scope; empty denotes global scope.
    NamespaceId namespace_id;
    /// Entity family that owns the name.
    ProjectModelEntityNameKind kind{ProjectModelEntityNameKind::function};
    /// Stable function, data-type, or global-symbol identity.
    std::string entity_id;
    /// Original spelling used by the global-symbol suffix allocator, empty for other families.
    std::string source_name_base;
    /// Existing global-symbol suffix index, zero for other families.
    std::uint32_t source_name_suffix{};

    /// Supports deterministic provider and query comparisons.
    friend bool operator==(const ProjectModelEntityNameOwner&, const ProjectModelEntityNameOwner&) = default;
};

/// Selects one exact canonical row or scoped query family that an analyzer can observe in the project model.
enum class ProjectModelPartitionKind : std::uint8_t {
    /// One deterministic function selection returned by `IProjectQuery::function_at` for its exact entry address.
    function_entry,
    /// One instruction as returned by `IProjectQuery::instruction_at` for its exact address.
    instruction_address,
    /// Every instruction returned by `IProjectQuery::instructions_in` for one normalized range set.
    instruction_range,
    /// Every reference returned by `IProjectQuery::references_from` for one exact source address.
    references_from
};

/// Names one exact project-model row or bounded logical query for currentness checks.
struct ProjectModelPartition final {
    /// Row family whose canonical query result is read.
    ProjectModelPartitionKind kind{ProjectModelPartitionKind::function_entry};
    /// Exact function entry, instruction address, or reference source selected by `kind`.
    Address address;
    /// Normalized inclusive ranges selected by `instruction_range`; empty for all other kinds.
    std::vector<AddressRange> ranges;

    /// Supports stable equality checks for decoded and constructed partition scopes.
    friend bool operator==(const ProjectModelPartition&, const ProjectModelPartition&) = default;
};

/// Selects one complete project-model collection whose membership and rows affect an analyzer result.
enum class ProjectModelEnumerationKind : std::uint8_t {
    /// Every function returned by the pinned project query.
    functions,
    /// Every instruction returned by the pinned project query.
    instructions,
    /// Every data object returned by the pinned project query.
    data_objects,
    /// Every symbol returned by the pinned project query.
    symbols,
    /// Every mapped memory region returned by the pinned project query.
    memory_regions,
    /// Every data-type descriptor returned by the pinned project query.
    data_types,
};

/// Names one whole-project collection read without tying it to a global revision number.
struct ProjectModelEnumeration final {
    /// Collection family whose full membership and row contents were read.
    ProjectModelEnumerationKind kind{ProjectModelEnumerationKind::functions};

    /// Supports exact equality between a declared read and its decoded canonical key.
    friend bool operator==(const ProjectModelEnumeration&, const ProjectModelEnumeration&) = default;
};

/// Maximum number of owned project rows a provider may return in one enumeration page.
// Large model hydration is paged through SQLite and immutable objects. A 512-row page cuts query and
// event-hydration round trips by 8x versus 64 while keeping each transient batch strictly bounded.
inline constexpr std::size_t maximum_project_model_enumeration_page_size{512U};
/// Maximum memory-region rows retained by one explicit analysis/catalog enumeration.
inline constexpr std::size_t maximum_project_memory_region_catalog_count{65'535U};
/// Maximum accounted bytes for one retained memory-region catalog, excluding bounded allocator bookkeeping.
inline constexpr std::size_t maximum_project_memory_region_catalog_payload_bytes{32U * 1024U * 1024U};

/// Maximum distinct exact function names resolved for one generated source artifact.
inline constexpr std::size_t maximum_function_name_lookup_batch_size{64U};

/// Maximum full function snapshots returned by one exact-name batch before ambiguity is reported.
inline constexpr std::size_t maximum_function_name_lookup_result_count{512U};

/// Independently changing project-model family whose stable projection watermark can key derived caches.
enum class ProjectModelFamily : std::uint8_t { symbols, types };

/// Maximum verified symbol events returned by a classification page that hydrates no unrelated symbol families.
inline constexpr std::size_t maximum_project_model_symbol_classification_page_size{4096U};

/// Maximum independent symbol address ranges joined into one decompiler metadata query.
inline constexpr std::size_t maximum_project_model_symbol_address_ranges{128U};

/// Maximum row count a whole-collection currentness fingerprint may normalize.
inline constexpr std::size_t maximum_project_model_enumeration_rows{4096U};

/// Maximum rows a scoped instruction/reference fingerprint may traverse.
inline constexpr std::size_t maximum_project_model_partition_rows{4096U};

/// Selects an exact-name search family backed by the project's indexed current entities.
enum class ProjectModelNameSearchKind : std::uint8_t {
    /// Functions whose decoded name and namespace exactly match the request.
    functions,
    /// Symbols whose decoded name and namespace exactly match the request.
    symbols,
    /// Address-backed global symbols whose current name and namespace exactly match the request.
    global_symbols
};

/// Defines one exact name-and-namespace lookup without exposing a storage query language.
struct ProjectModelNameSearch final {
    /// Entity family whose current names are searched.
    ProjectModelNameSearchKind kind{ProjectModelNameSearchKind::functions};
    /// Case-sensitive complete name to match.
    std::string name;
    /// Complete namespace path compared exactly when `all_namespaces` is false; empty then selects the global namespace.
    std::string namespace_name;
    /// When true, the exact name is searched across namespaces and `namespace_name` must be empty.
    bool all_namespaces{};
};

/// Holds one bounded, stable-identity page from a name-and-namespace search.
struct ProjectModelNameSearchPage final {
    /// Search family that selected these results.
    ProjectModelNameSearchKind kind{ProjectModelNameSearchKind::functions};
    /// Zero-based result position represented by the first row.
    std::size_t offset{};
    /// Total exact-name matches in the query's pinned revision.
    std::size_t total_count{};
    /// Typed matching entities in increasing stable-ID order.
    std::variant<std::vector<FunctionSnapshot>, std::vector<Symbol>> rows{std::vector<FunctionSnapshot>{}};
};

/// Selects one family of current rows whose canonical location falls inside an address interval.
enum class ProjectModelAddressPageKind : std::uint8_t {
    /// Direct event-backed instructions; immutable chunk candidates use ListingQueryRange instead.
    instruction_events,
    /// Functions whose entry address belongs to the requested interval.
    function_entries,
    /// Address-backed symbols whose location belongs to the requested interval.
    symbols
};

/// Requests a bounded address-ordered page of direct instructions, functions, or symbols.
struct ProjectModelAddressPageRequest final {
    /// Row family selected by this request.
    ProjectModelAddressPageKind kind{ProjectModelAddressPageKind::function_entries};
    /// Inclusive, single-address-space interval to query.
    AddressRange range;
    /// Zero-based offset within rows ordered by address and stable identity.
    std::size_t offset{};
    /// Maximum row count, capped by the shared project-query page size.
    std::size_t limit{};
};

/// Holds one bounded address-ordered page from the selected current row family.
struct ProjectModelAddressPage final {
    /// Row family selected by the request.
    ProjectModelAddressPageKind kind{ProjectModelAddressPageKind::function_entries};
    /// Inclusive address interval used to select the rows.
    AddressRange range;
    /// Zero-based offset within the complete matching row set.
    std::size_t offset{};
    /// Total matching rows at the pinned project revision.
    std::size_t total_count{};
    /// Complete typed rows, ordered by address then stable entity identity.
    std::variant<std::vector<Instruction>, std::vector<FunctionSnapshot>, std::vector<Symbol>> rows{
        std::vector<Instruction>{}};
};

/// Identifies the last row returned from an address-ordered project-model cursor page.
struct ProjectModelAddressCursor final {
    /// Canonical address shared by the row-family address index.
    Address address;
    /// Stable entity identity used to continue through duplicate-address function or symbol rows.
    std::string entity_id;

    /// Enables stable optional cursors to be compared during validation and paging.
    bool operator==(const ProjectModelAddressCursor&) const = default;
};

/// Holds one bounded page of selected data-object root addresses in an inclusive range.
/// The address cursor lets consumers retrieve only roots belonging to one mapped region.
struct ProjectModelDataObjectRangePage final {
    /// Selected roots whose start addresses occur in the requested range, in ascending address order.
    std::vector<DataObject> objects;
    /// Exclusive continuation address for the next page; absent when no roots were returned.
    std::optional<Address> next_cursor;
    /// True when another selected root starts after this page in the requested range.
    bool has_more{};
};

/// Requests a keyset page from one address-ordered current-entity index without counting the remaining project rows.
struct ProjectModelAddressCursorPageRequest final {
    /// Current row family selected by this request.
    ProjectModelAddressPageKind kind{ProjectModelAddressPageKind::function_entries};
    /// Inclusive lower bound for a new traversal; mutually exclusive with `cursor`.
    std::optional<Address> start_address;
    /// Exclusive continuation key from the preceding page; mutually exclusive with `start_address`.
    std::optional<ProjectModelAddressCursor> cursor;
    /// Maximum rows returned; must be from one through the shared project-model page limit.
    std::size_t limit{};
};

/// Holds a bounded keyset page from one current address index.
struct ProjectModelAddressCursorPage final {
    /// Row family represented by the page.
    ProjectModelAddressPageKind kind{ProjectModelAddressPageKind::function_entries};
    /// At most `limit` typed rows in ascending address and stable identity order.
    std::variant<std::vector<Instruction>, std::vector<FunctionSnapshot>, std::vector<Symbol>> rows{
        std::vector<Instruction>{}};
    /// Durable event sequence aligned with `rows`; zero is used by providers without event-backed sequencing.
    std::vector<std::uint64_t> row_sequences;
    /// Exclusive continuation key for the final returned row, absent when the page is empty.
    std::optional<ProjectModelAddressCursor> next_cursor;
    /// True only when the provider found at least one row after this page without calculating the total count.
    bool has_more{};
};

/// Requests one globally address-ordered page of direct instruction events across every address space.
struct ProjectModelInstructionCursorPageRequest final {
    /// Exclusive continuation key from the preceding page; absent to start at the first address space.
    std::optional<ProjectModelAddressCursor> cursor;
    /// Maximum instruction rows returned; must be from one through the shared project-model page limit.
    std::size_t limit{};
};

/// Holds a bounded globally address-ordered page of direct instruction events and their durable sequences.
struct ProjectModelInstructionCursorPage final {
    /// At most `limit` canonical direct instruction snapshots in address and identity order.
    std::vector<Instruction> instructions;
    /// Durable event sequence aligned with `instructions`.
    std::vector<std::uint64_t> row_sequences;
    /// Exclusive continuation key for the final returned row, absent when the page is empty.
    std::optional<ProjectModelAddressCursor> next_cursor;
    /// True only when the provider found at least one row after this page without counting the full collection.
    bool has_more{};
};

/// Identifies one function row in the global SQLite order `(address_space, entry_address, function_id)`.
struct ProjectModelFunctionCursor final {
    /// Canonical address-space name used by the persisted composite function index.
    std::string address_space;
    /// Entry offset within `address_space`.
    std::uint64_t entry_offset{};
    /// Stable function identity used to continue through duplicate-entry rows.
    std::string function_id;

    /// Enables exact continuation-key validation.
    bool operator==(const ProjectModelFunctionCursor&) const = default;
};

/// Requests a bounded keyset page of functions across all address spaces.
struct ProjectModelFunctionCursorPageRequest final {
    /// Exclusive continuation key from the preceding page; absent to start at the first indexed function.
    std::optional<ProjectModelFunctionCursor> cursor;
    /// Maximum function rows returned; must be from one through the shared project-model page limit.
    std::size_t limit{};
};

/// Holds a bounded globally ordered function page and the continuation key selected by SQLite.
struct ProjectModelFunctionCursorPage final {
    /// At most `limit` function snapshots, ordered by address space, entry address, and stable identity.
    std::vector<FunctionSnapshot> functions;
    /// Durable event sequence aligned with `functions`.
    std::vector<std::uint64_t> row_sequences;
    /// Exclusive continuation key for the final returned function, absent when the page is empty.
    std::optional<ProjectModelFunctionCursor> next_cursor;
    /// True only when the provider found at least one row after this page without counting the full collection.
    bool has_more{};
};

/// Validates one bounded globally ordered function cursor page.
[[nodiscard]] inline Result<void> validate_project_model_function_cursor_page(
    const ProjectModelFunctionCursorPage& page, const ProjectModelFunctionCursorPageRequest& request) {
    if (request.limit == 0U || request.limit > maximum_project_model_enumeration_page_size ||
        (request.cursor && (request.cursor->address_space.empty() || request.cursor->function_id.empty() ||
                            request.cursor->function_id.size() > 4096U)))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Project-model function cursor request is outside its supported bounds"));
    if (page.functions.size() > request.limit || page.row_sequences.size() != page.functions.size() ||
        (page.has_more && page.functions.size() != request.limit) ||
        (page.functions.empty() != !page.next_cursor))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model function cursor page has invalid row coverage"));

    const auto key = [](const FunctionSnapshot& function) {
        return std::tuple{std::string_view{function.key.entry.space.name()}, function.key.entry.offset,
                          std::string_view{function.key.entity.value()}};
    };
    std::optional<std::tuple<std::string_view, std::uint64_t, std::string_view>> previous;
    if (request.cursor)
        previous = std::tuple{std::string_view{request.cursor->address_space}, request.cursor->entry_offset,
                              std::string_view{request.cursor->function_id}};
    for (const auto& function : page.functions) {
        const auto current = key(function);
        if (std::get<0>(current).empty() || std::get<2>(current).empty() || (previous && !(*previous < current)))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Project-model function cursor rows are unordered"));
        previous = current;
    }
    if (previous &&
        page.next_cursor != std::optional<ProjectModelFunctionCursor>{ProjectModelFunctionCursor{
                                std::string{std::get<0>(*previous)}, std::get<1>(*previous),
                                std::string{std::get<2>(*previous)}}})
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model function cursor has an invalid continuation key"));
    return {};
}

/// Validates one bounded global instruction cursor page against its request and stable row order.
[[nodiscard]] inline Result<void> validate_project_model_instruction_cursor_page(
    const ProjectModelInstructionCursorPage& page, const ProjectModelInstructionCursorPageRequest& request) {
    if (request.limit == 0U || request.limit > maximum_project_model_enumeration_page_size ||
        (request.cursor && (request.cursor->address.space.empty() || request.cursor->entity_id.empty() ||
                            request.cursor->entity_id.size() > 4096U)))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Project-model instruction cursor request is outside its supported bounds"));
    if (page.instructions.size() > request.limit || page.row_sequences.size() != page.instructions.size() ||
        (page.has_more && page.instructions.size() != request.limit) ||
        (page.instructions.empty() != !page.next_cursor))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model instruction cursor page has invalid row coverage"));
    std::optional<ProjectModelAddressCursor> previous;
    for (const auto& instruction : page.instructions) {
        const ProjectModelAddressCursor current{instruction.key.address, instruction.key.entity.value()};
        if (current.address.space.empty() || current.entity_id.empty() ||
            (request.cursor && !(request.cursor->address < current.address ||
                                 (request.cursor->address == current.address &&
                                  request.cursor->entity_id < current.entity_id))) ||
            (previous && !(previous->address < current.address ||
                           (previous->address == current.address && previous->entity_id < current.entity_id))))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Project-model instruction cursor rows are unordered"));
        previous = current;
    }
    if (previous && page.next_cursor != previous)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model instruction cursor has an invalid continuation key"));
    return {};
}

/// Validates one bounded address cursor result against its request and stable row order.
/// @param page Provider result containing typed rows and an optional exclusive continuation key.
/// @param request Original address cursor request.
/// @return Success for a complete bounded page, or an argument/projection diagnostic.
[[nodiscard]] inline Result<void> validate_project_model_address_cursor_page(
    const ProjectModelAddressCursorPage& page, const ProjectModelAddressCursorPageRequest& request) {
    if ((request.start_address.has_value() == request.cursor.has_value()) || request.limit == 0U ||
        request.limit > maximum_project_model_enumeration_page_size ||
        (request.start_address && request.start_address->space.empty()) ||
        (request.cursor && (request.cursor->address.space.empty() || request.cursor->entity_id.empty() ||
                            request.cursor->entity_id.size() > 4096U)))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Project-model address cursor request is outside its supported bounds"));
    if (page.kind != request.kind)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model address cursor page has a different row family"));
    const auto count = std::visit(
        [&](const auto& rows) -> std::optional<std::size_t> {
            using Rows = std::remove_cvref_t<decltype(rows)>;
            const bool matches =
                (request.kind == ProjectModelAddressPageKind::instruction_events &&
                 std::is_same_v<Rows, std::vector<Instruction>>) ||
                (request.kind == ProjectModelAddressPageKind::function_entries &&
                 std::is_same_v<Rows, std::vector<FunctionSnapshot>>) ||
                (request.kind == ProjectModelAddressPageKind::symbols && std::is_same_v<Rows, std::vector<Symbol>>);
            return matches ? std::optional<std::size_t>{rows.size()} : std::nullopt;
        },
        page.rows);
    if (!count || *count > request.limit || (page.has_more && *count != request.limit) ||
        (!page.row_sequences.empty() && page.row_sequences.size() != *count) ||
        (count.value_or(0U) == 0U) != !page.next_cursor)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model address cursor page has invalid row coverage"));
    std::optional<ProjectModelAddressCursor> previous;
    const auto ordered = std::visit(
        [&](const auto& rows) {
            using Row = typename std::remove_cvref_t<decltype(rows)>::value_type;
            for (const auto& row : rows) {
                ProjectModelAddressCursor current;
                if constexpr (std::is_same_v<Row, Instruction>) {
                    current = {row.key.address, row.key.entity.value()};
                } else if constexpr (std::is_same_v<Row, FunctionSnapshot>) {
                    current = {row.key.entry, row.key.entity.value()};
                } else {
                    if (!row.address)
                        return false;
                    current = {*row.address, row.id.value()};
                }
                if (request.start_address &&
                    (current.address.space != request.start_address->space ||
                     current.address.offset < request.start_address->offset))
                    return false;
                if (request.cursor &&
                    (current.address.space != request.cursor->address.space ||
                     !(request.cursor->address < current.address ||
                       (request.cursor->address == current.address &&
                        request.cursor->entity_id < current.entity_id))))
                    return false;
                if (previous &&
                    !(previous->address < current.address ||
                      (previous->address == current.address && previous->entity_id < current.entity_id)))
                    return false;
                previous = std::move(current);
            }
            return true;
        },
        page.rows);
    if (!ordered || (previous && page.next_cursor != previous))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model address cursor rows are unordered or have an invalid cursor"));
    return {};
}

/// Associates one indexed body-containment result with the requested address whose function owner it resolves.
struct ProjectModelFunctionContainmentMatch final {
    /// Position of the requested address in the caller's bounded input span.
    std::size_t address_index{};
    /// Function snapshots whose normalized body contains the corresponding address.
    FunctionSnapshot function;
};

/// Validates one bounded address-ordered query result and its row-family semantics.
/// @param page Provider result whose range, identity, ordering, and coverage are checked.
/// @param request Original bounded range request.
/// @return Success for an exact address-ordered page, or an argument or projection diagnostic.
[[nodiscard]] inline Result<void> validate_project_model_address_page(
    const ProjectModelAddressPage& page, const ProjectModelAddressPageRequest& request) {
    if (request.range.start.space != request.range.end.space ||
        request.range.start.offset > request.range.end.offset || request.limit == 0U ||
        request.limit > maximum_project_model_enumeration_page_size)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Project-model address page request is outside its supported bounds"));
    if (page.kind != request.kind || page.range != request.range || page.offset != request.offset ||
        page.offset > page.total_count)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model address page identity or range is inconsistent"));
    const auto row_count = std::visit(
        [&](const auto& values) -> std::optional<std::size_t> {
            using Rows = std::remove_cvref_t<decltype(values)>;
            const bool matches =
                (request.kind == ProjectModelAddressPageKind::instruction_events &&
                 std::is_same_v<Rows, std::vector<Instruction>>) ||
                (request.kind == ProjectModelAddressPageKind::function_entries &&
                 std::is_same_v<Rows, std::vector<FunctionSnapshot>>) ||
                (request.kind == ProjectModelAddressPageKind::symbols && std::is_same_v<Rows, std::vector<Symbol>>);
            return matches ? std::optional<std::size_t>{values.size()} : std::nullopt;
        },
        page.rows);
    if (!row_count || page.offset > page.total_count ||
        *row_count != std::min(request.limit, page.total_count - page.offset))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model address page has an invalid row family or coverage"));

    const auto address_and_identity = [](const auto& row) {
        using Row = std::remove_cvref_t<decltype(row)>;
        if constexpr (std::is_same_v<Row, Instruction>)
            return std::pair{row.key.address, row.key.entity.value()};
        else if constexpr (std::is_same_v<Row, FunctionSnapshot>)
            return std::pair{row.key.entry, row.key.entity.value()};
        else
            return std::pair{row.address.value_or(Address{}), row.id.value()};
    };
    bool ordered = true;
    std::optional<std::pair<Address, std::string>> previous;
    std::visit(
        [&](const auto& values) {
            for (const auto& row : values) {
                const auto current = address_and_identity(row);
                if (current.first.space != request.range.start.space ||
                    current.first.offset < request.range.start.offset || current.first.offset > request.range.end.offset ||
                    (previous && current < *previous)) {
                    ordered = false;
                    return;
                }
                if constexpr (std::is_same_v<std::remove_cvref_t<decltype(row)>, Symbol>)
                    if (!row.address) {
                        ordered = false;
                        return;
                    }
                previous = current;
            }
        },
        page.rows);
    if (!ordered)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model address page rows are outside the range or not address ordered"));
    return {};
}

/// Requests a bounded, case-insensitive substring search over current function names and qualified names.
struct ProjectModelFunctionTextSearchRequest final {
    /// Literal text to find inside a function name or its namespace-qualified spelling; empty matches every function.
    std::string query;
    /// Last-modified timestamp from the preceding page, absent for the first page.
    std::optional<std::uint64_t> cursor_last_modified_at;
    /// Stable entity identity from the preceding page; required when a timestamp cursor is present.
    std::string cursor_entity_id;
    /// Maximum number of matching functions to return, capped by the shared page size.
    std::size_t limit{};
    /// Excludes external/imported snapshots when the caller renders imports through a separate combined-search stream.
    bool exclude_external{};
    /// Restricts results to a snapshot category; empty or `all` includes every current function snapshot.
    std::string category_filter;
};

/// Pairs one matching current function with the timestamp used to rank and continue its search page.
struct ProjectModelFunctionTextSearchRow final {
    /// Complete current function snapshot selected from the query's pinned project revision.
    FunctionSnapshot function;
    /// Latest persisted event timestamp in Unix milliseconds for this function.
    std::uint64_t last_modified_at{};
};

/// Holds a bounded page of current function search matches and the stable total before keyset paging.
struct ProjectModelFunctionTextSearchPage final {
    /// Number of all current functions matching the literal query, independent of any page cursor.
    std::size_t total_count{};
    /// Ordered function rows after the supplied cursor, with at most the requested limit.
    std::vector<ProjectModelFunctionTextSearchRow> rows;
};

/// Requests a bounded substring search over durable function-import/export and global-symbol rows.
struct ProjectModelSymbolTextSearchRequest final {
    /// Literal text matched in symbol names, stable identities, or global addresses.
    std::string query;
    /// Search family: all symbols, imports/exports, or address-backed globals.
    std::string filter;
    /// Optional visible function category; `internal` selects no symbol rows but keeps their totals available.
    std::string category_filter;
    /// Optional result group whose continuation page is requested.
    std::string page_category;
    /// Last-modified event timestamp from the preceding page, absent for the first page.
    std::optional<std::uint64_t> cursor_last_modified_at;
    /// Stable entity identity from the preceding page; required when a timestamp cursor is present.
    std::string cursor_entity_id;
    /// Maximum selected row count for each result group.
    std::size_t limit{};
};

/// Carries the bounded projected symbol fields needed to render one Global Search result.
struct ProjectModelSymbolTextSearchMatch final {
    /// Stable identity of the selected symbol.
    std::string entity_id;
    /// Current display name stored in the SQLite symbol projection.
    std::string name;
    /// Namespace spelling stored with the symbol, retained as a fallback when no stable ID is available.
    std::string namespace_name;
    /// Stable namespace identity used to resolve the current path after a namespace rename.
    std::string namespace_id;
    /// Optional user-authored comment stored with the symbol state.
    std::string comment;
    /// Optional address used by global results and symbol navigation.
    std::optional<Address> address;
    /// Result category: `global`, `import`, or `export`.
    std::string category;
    /// Canonical imported FunctionSnapshot identity when this symbol has a matching external function snapshot.
    std::optional<std::string> function_entity_id;
    /// Canonical imported FunctionSnapshot entry address, normally the matching `__imp_*` IAT slot.
    std::optional<Address> function_address;
    /// Result group used to limit and continue this search page.
    std::string page_category;
    /// Latest persisted event timestamp used for stable ordering and cursors.
    std::uint64_t last_modified_at{};
};

/// Holds exact symbol category totals and bounded rows selected from one pinned SQLite revision.
struct ProjectModelSymbolTextSearchPage final {
    /// Exact matching counts by the visible Global Search group.
    std::map<std::string, std::size_t> category_counts;
    /// Bounded symbol rows selected after group, category, and keyset paging.
    std::vector<ProjectModelSymbolTextSearchMatch> rows;
};

/// Validates result groups, category totals, cursor order, and per-group limits for symbol search.
/// @param request Query, filter, cursor, and page size issued by Global Search.
/// @param page SQL-selected category counts and symbol rows for the same pinned revision.
/// @return Success for a complete bounded page; otherwise an argument or projection-integrity diagnostic.
[[nodiscard]] inline Result<void> validate_project_model_symbol_text_search_page(
    const ProjectModelSymbolTextSearchRequest& request, const ProjectModelSymbolTextSearchPage& page) {
    if (request.query.size() > 4096U || request.limit == 0U ||
        request.limit > maximum_project_model_enumeration_page_size ||
        (request.filter != "all" && request.filter != "functions" && request.filter != "globals") ||
        (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty()) ||
        (request.cursor_last_modified_at && request.page_category.empty()) ||
        (request.filter == "functions"
             ? request.category_filter != "all" && request.category_filter != "internal" &&
                   request.category_filter != "import" && request.category_filter != "export"
             : request.category_filter != "all"))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Project-model symbol text search is outside its supported bounds"));

    const auto valid_group = [&](std::string_view group) {
        if (request.filter == "all")
            return group == "functions" || group == "globals";
        if (request.filter == "functions")
            return group == "internal" || group == "import" || group == "export";
        return group == "globals";
    };
    if (!request.page_category.empty() && !valid_group(request.page_category))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Project-model symbol search page group is unsupported"));

    for (const auto& [category, count] : page.category_counts) {
        static_cast<void>(count);
        const bool valid = request.filter == "all"
                               ? category == "functions" || category == "globals"
                               : request.filter == "functions" ? category == "import" || category == "export"
                                                                 : category == "globals";
        if (!valid)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Project-model symbol search returned an unknown category total"));
    }

    std::set<std::pair<std::string_view, std::string_view>> seen;
    std::map<std::string, std::size_t> rows_per_group;
    for (const auto& row : page.rows) {
        const bool valid_category = row.category == "global" || row.category == "import" || row.category == "export";
        const auto expected_group = row.category == "global"
                                        ? std::string_view{"globals"}
                                    : request.filter == "all" ? std::string_view{"functions"}
                                                               : std::string_view{row.category};
        if (row.entity_id.empty() || !valid_category || row.page_category != expected_group ||
            !valid_group(row.page_category) ||
            (request.filter == "globals" && row.category != "global") ||
            (request.filter == "functions" && row.category == "global") ||
            (request.category_filter != "all" && request.category_filter != "internal" &&
             row.category != request.category_filter) ||
            (!request.page_category.empty() && row.page_category != request.page_category) ||
            !seen.emplace(row.page_category, row.entity_id).second)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Project-model symbol search contains an invalid result row"));
        if (request.cursor_last_modified_at &&
            (row.last_modified_at > *request.cursor_last_modified_at ||
             (row.last_modified_at == *request.cursor_last_modified_at &&
              row.entity_id <= request.cursor_entity_id)))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Project-model symbol search violated its keyset cursor"));
        ++rows_per_group[row.page_category];
    }
    for (const auto& [group, count] : rows_per_group) {
        static_cast<void>(group);
        if (count > request.limit)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Project-model symbol search exceeded its per-group row limit"));
    }
    return {};
}

/// Requests an indexed substring search over current data types and their child fields.
struct ProjectModelTypeTextSearchRequest final {
    /// Literal text to find across a type or field's searchable values.
    std::string query;
    /// Search family: all entities, only types, or only fields.
    std::string filter;
    /// Optional type category used to narrow returned rows while retaining all category counts.
    std::string category_filter;
    /// When true, return only the selected category's exact count; defaults to all matching category counts.
    /// This is intended for bounded internal indexes that already know which category they need.
    bool count_only_selected_category{};
    /// When true, search only type descriptors and return one bounded page across all type categories.
    /// Used by the native type picker, which does not display field results or require one page per category.
    bool type_candidates_only{};
    /// Optional result group used for one continuation page.
    std::string page_category;
    /// Last-modified timestamp from the preceding page, absent for the first page.
    std::optional<std::uint64_t> cursor_last_modified_at;
    /// Stable entity identity from the preceding page; required when a timestamp cursor is present.
    std::string cursor_entity_id;
    /// Maximum number of matching rows to return per result group.
    std::size_t limit{};
};

/// Identifies one matched type or field row and the owning descriptor needed for bounded hydration.
struct ProjectModelTypeTextSearchMatch final {
    /// Stable identity of the selected type or field result.
    std::string entity_id;
    /// Stable identity of the type descriptor containing this result.
    std::string type_id;
    /// Result category used by Global Search grouping and pagination.
    std::string category;
    /// Resolved generated header path for source navigation and text matching.
    std::string relative_path;
    /// Latest persisted event timestamp for the owning type descriptor.
    std::uint64_t last_modified_at{};
};

/// Holds exact category totals, a bounded set of matching rows, and unique descriptors for those rows.
struct ProjectModelTypeTextSearchPage final {
    /// Exact counts for every matching category, or just the selected category when explicitly requested.
    std::map<std::string, std::size_t> category_counts;
    /// Matching type or field rows after category and keyset paging.
    std::vector<ProjectModelTypeTextSearchMatch> matches;
    /// Unique parent descriptors required to render the returned matches.
    std::vector<DataTypeDescriptor> types;
};

/// Requests a bounded substring search over current string-valued typed-data objects.
struct ProjectModelStringTextSearchRequest final {
    /// Literal text to find in a string data object's display or stored value.
    std::string query;
    /// Last-modified event timestamp from the preceding page, absent for the first page.
    std::optional<std::uint64_t> cursor_last_modified_at;
    /// Stable data-object identity from the preceding page; required when a timestamp cursor is present.
    std::string cursor_entity_id;
    /// Maximum number of matching rows to return.
    std::size_t limit{};
};

/// Carries the bounded string fields needed to render one Global Search result.
struct ProjectModelStringTextSearchMatch final {
    /// Stable identity of the typed-data string object.
    std::string entity_id;
    /// Bounded user-facing display text, falling back to the stored string value.
    std::string name;
    /// Address-space name containing the string object.
    std::string address_space;
    /// Start address of the string object in its address space.
    std::uint64_t address{};
    /// Latest persisted event timestamp used for stable ordering and cursors.
    std::uint64_t last_modified_at{};
};

/// Holds an exact total and one bounded page selected from a pinned SQLite revision.
struct ProjectModelStringTextSearchPage final {
    /// Exact number of current string-valued data objects matching the query.
    std::size_t total_count{};
    /// Newest-first selected rows after the optional keyset cursor.
    std::vector<ProjectModelStringTextSearchMatch> matches;
};

/// Requests a bounded prefix search over current child namespaces.
struct ProjectModelNamespaceTextSearchRequest final {
    /// Case-insensitive prefix matched against a full namespace path or its final component.
    std::string query;
    /// Stable namespace identity of the preceding path-ordered result, when requesting another page.
    std::string cursor_namespace_id;
    /// Maximum selected rows, capped by the shared search page size.
    std::size_t limit{};
};

/// Carries the current path and stable identity of one matching namespace.
struct ProjectModelNamespaceTextSearchMatch final {
    /// Stable namespace identity unaffected by renaming.
    NamespaceId namespace_id;
    /// Current fully qualified path used for display and path-ordered paging.
    std::string current_path;
};

/// Holds a bounded page and exact count for one current namespace-path prefix search.
struct ProjectModelNamespaceTextSearchPage final {
    /// Total current namespaces matching the prefix, before the optional cursor.
    std::size_t total_count{};
    /// Current matching namespace rows after the path cursor.
    std::vector<ProjectModelNamespaceTextSearchMatch> rows;
};

/// Validates the cursor, address, identity, and page-size contract for string search.
/// @param request Query text, optional continuation cursor, and result limit.
/// @param page Exact match count and SQL-selected rows for the same project revision.
/// @return Success for a complete bounded page; otherwise an argument or projection-integrity diagnostic.
[[nodiscard]] inline Result<void> validate_project_model_string_text_search_page(
    const ProjectModelStringTextSearchRequest& request, const ProjectModelStringTextSearchPage& page) {
    if (request.query.size() > 4096U || request.limit == 0U ||
        request.limit > maximum_project_model_enumeration_page_size ||
        (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty()))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Project-model string text search is outside its supported bounds"));
    if (page.matches.size() > request.limit)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model string text-search page exceeds its row limit"));

    std::set<std::string_view> seen;
    for (const auto& match : page.matches) {
        if (match.entity_id.empty() || match.name.empty() || match.address_space.empty() ||
            !seen.emplace(match.entity_id).second)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Project-model string search contains an invalid result row"));
        if (request.cursor_last_modified_at &&
            (match.last_modified_at > *request.cursor_last_modified_at ||
             (match.last_modified_at == *request.cursor_last_modified_at &&
              match.entity_id <= request.cursor_entity_id)))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Project-model string search violated its keyset cursor"));
    }
    if (page.total_count < page.matches.size())
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model string search page exceeds its exact match count"));
    return {};
}

/// Bounded file-picker row containing no membership payload or hydrated entity data.
struct GeneratedSourceFileSummary final {
    /// Stable file identity selected by placement editors.
    std::string id;
    /// Project-relative path used for display, selection, and include generation.
    std::string relative_path;
    /// `.h` or `.cpp` source role.
    GeneratedSourceFileKind kind{GeneratedSourceFileKind::header};
    /// Whether implementation members are wrapped in per-namespace source blocks.
    bool group_by_namespace{};
};

/// Cursor request for a path-prefix search over existing generated-source files.
struct GeneratedSourceFilePageRequest final {
    /// Optional literal prefix used by the file selector.
    std::string path_prefix;
    /// Exclusive path cursor from the previous page.
    std::optional<std::string> after_path;
    /// Maximum result count; providers cap this at the shared page limit.
    std::size_t limit{50U};
    /// Restricts results to declarations or definitions when supplied.
    std::optional<GeneratedSourceFileKind> kind;
};

/// One bounded page of file-picker rows.
struct GeneratedSourceFilePage final {
    /// Indexed file rows in normalized path order.
    std::vector<GeneratedSourceFileSummary> files;
    /// True when a later cursor can return additional matching rows.
    bool has_more{};
    /// Exclusive continuation path for the next request.
    std::optional<std::string> next_after_path;
};

/// One indexed reverse-owner match for a generated-source entity role.
struct GeneratedSourceMemberOwner final {
    /// Entity identity and declaration/definition role selected by the caller.
    GeneratedSourceFileMember member;
    /// Current managed file ID that owns this entity role.
    std::string file_id;
    /// Project-relative path needed to emit the current owning header include without hydrating its members.
    std::string relative_path;
};

/// Maximum members resolved in one set-oriented generated-source ownership query.
inline constexpr std::size_t maximum_generated_source_member_owner_batch_size{250U};

/// Validates the bounded row, category, and descriptor-reference contract for a type text-search page.
/// @param request Search text, group selection, cursor, and per-group page limit.
/// @param page Provider result whose exact counts and hydrated rows are checked.
/// @return Success for a bounded, unique, fully hydrated page; otherwise an argument or integrity diagnostic.
[[nodiscard]] inline Result<void> validate_project_model_type_text_search_page(
    const ProjectModelTypeTextSearchRequest& request, const ProjectModelTypeTextSearchPage& page) {
    if (request.query.size() > 4096U || request.limit == 0U ||
        request.limit > maximum_project_model_enumeration_page_size ||
        (request.filter != "all" && request.filter != "types" && request.filter != "fields") ||
        (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty()) ||
        (request.cursor_last_modified_at && request.page_category.empty()) ||
        (request.count_only_selected_category &&
         (request.filter != "types" || request.category_filter.empty() || request.category_filter == "all" ||
          request.page_category != request.category_filter)) ||
        (request.filter != "types" && request.category_filter != "all") ||
        (request.type_candidates_only &&
         (request.filter != "types" || request.category_filter != "all" || request.query.empty() ||
          !request.page_category.empty() || request.cursor_last_modified_at || !request.cursor_entity_id.empty())))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Project-model type text search is outside its supported bounds"));
    if (page.matches.size() > request.limit * std::max<std::size_t>(1U, page.category_counts.size()))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Type text-search page exceeds its per-category row bound"));
    if (request.type_candidates_only && page.matches.size() > request.limit)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Type-candidate search page exceeds its global row bound"));

    static constexpr std::array<std::string_view, 9> known_categories{
        "primitive", "struct", "enum", "typedef", "pointer", "array", "function-signature", "field"};
    for (const auto& [category, count] : page.category_counts) {
        static_cast<void>(count);
        const bool known = request.filter == "types"
                               ? std::ranges::find(known_categories, category) != known_categories.end()
                               : request.filter == "fields" ? category == "fields"
                                                             : category == "types" || category == "fields";
        if (!known)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Type text-search page contains an unknown result category"));
    }
    std::unordered_map<std::string_view, const DataTypeDescriptor*> types_by_id;
    types_by_id.reserve(page.types.size());
    for (const auto& type : page.types)
        if (type.id.empty() || !types_by_id.emplace(type.id, &type).second)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Type text-search page contains a duplicate or empty type identity"));

    std::set<std::pair<std::string_view, std::string_view>> seen;
    std::map<std::string, std::size_t> rows_per_category;
    for (const auto& match : page.matches) {
        const auto type = types_by_id.find(match.type_id);
        if (match.entity_id.empty() || match.type_id.empty() || match.relative_path.empty() ||
            type == types_by_id.end() ||
            std::ranges::find(known_categories, match.category) == known_categories.end() ||
            (request.type_candidates_only && match.category == "field") ||
            !seen.emplace(match.category, match.entity_id).second)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Type text-search page contains an invalid or duplicate result row"));
        if (match.category == "field" &&
            std::ranges::none_of(type->second->fields,
                                 [&](const auto& field) { return field.id == match.entity_id; }))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Type text-search field row is missing from its hydrated parent"));
        if (match.category != "field" && match.entity_id != match.type_id)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Type text-search descriptor row does not match its stable identity"));
        ++rows_per_category[match.category];
    }
    for (const auto& [category, count] : rows_per_category) {
        static_cast<void>(category);
        if (count > request.limit)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Type text-search category exceeds its requested page limit"));
    }
    return {};
}

/// Validates the keyset and row-order contract for a function substring-search page.
/// @param request Search query, cursor, and row limit issued by the caller.
/// @param page Provider result whose count, row bounds, and order are checked.
/// @return Success when the result is bounded, unique, and correctly ordered; otherwise a validation diagnostic.
[[nodiscard]] inline Result<void> validate_project_model_function_text_search_page(
    const ProjectModelFunctionTextSearchRequest& request, const ProjectModelFunctionTextSearchPage& page) {
    if (request.query.size() > 4096U || request.limit == 0U ||
        request.limit > maximum_project_model_enumeration_page_size ||
        (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty()) ||
        (request.category_filter != "" && request.category_filter != "all" &&
         request.category_filter != "internal" && request.category_filter != "import" &&
         request.category_filter != "export" && request.category_filter != "undefined"))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Project-model function text search is outside its supported bounds"));
    if (page.rows.size() > request.limit || page.rows.size() > page.total_count)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Function text-search page exceeds its stable match count or limit"));

    std::unordered_set<std::string> seen;
    seen.reserve(page.rows.size());
    const ProjectModelFunctionTextSearchRow* previous{};
    for (const auto& row : page.rows) {
        const auto& id = row.function.key.entity.value();
        if (id.empty() || !seen.insert(id).second)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Function text-search page contains an empty or duplicate identity"));
        if (request.cursor_last_modified_at &&
            (row.last_modified_at > *request.cursor_last_modified_at ||
             (row.last_modified_at == *request.cursor_last_modified_at && id <= request.cursor_entity_id)))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Function text-search page did not advance beyond its keyset cursor"));
        if (previous &&
            (row.last_modified_at > previous->last_modified_at ||
             (row.last_modified_at == previous->last_modified_at &&
              id <= previous->function.key.entity.value())))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Function text-search page is not in stable newest-first order"));
        previous = &row;
    }
    return {};
}

/// Validates page identity, typed row family, and exact match coverage.
/// @param page Provider result whose identity and row count are checked.
/// @param expected_kind Search family requested by the caller.
/// @param expected_offset Zero-based position requested from the provider.
/// @param requested_limit Maximum rows requested, capped by the shared page size.
/// @param expected_total Optional stable count returned by an earlier page from the same snapshot.
/// @return Success for a complete bounded page, or an argument/corruption diagnostic.
[[nodiscard]] inline Result<void> validate_project_model_name_search_page(
    const ProjectModelNameSearchPage& page, ProjectModelNameSearchKind expected_kind, std::size_t expected_offset,
    std::size_t requested_limit, std::optional<std::size_t> expected_total = std::nullopt) {
    if (requested_limit == 0U || requested_limit > maximum_project_model_enumeration_page_size)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A project-model name-search page limit must be from 1 through 512"));
    if (page.kind != expected_kind || page.offset != expected_offset || page.offset > page.total_count ||
        (expected_total && page.total_count != *expected_total))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model name-search page identity or total is inconsistent"));
    const auto row_count = std::visit(
        [&](const auto& values) -> std::optional<std::size_t> {
            using Rows = std::remove_cvref_t<decltype(values)>;
            const bool matches = expected_kind == ProjectModelNameSearchKind::functions
                                     ? std::is_same_v<Rows, std::vector<FunctionSnapshot>>
                                     : std::is_same_v<Rows, std::vector<Symbol>>;
            return matches ? std::optional<std::size_t>{values.size()} : std::nullopt;
        },
        page.rows);
    if (!row_count)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model name-search page returned the wrong row family"));
    if (*row_count != std::min(requested_limit, page.total_count - page.offset))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model name-search page is incomplete or exceeds its limit"));
    return {};
}

/// Maximum number of instructions a lazy listing query may return in one page.
inline constexpr std::size_t maximum_listing_query_page_size{512U};

/// Selects the traversal order for lazy instruction pages.
enum class ListingQueryDirection : std::uint8_t {
    /// Visit instructions in ascending address order.
    forward,
    /// Visit instructions in descending address order.
    reverse
};

/// Selects the cache priority for a listing read so bulk scans preserve interactive cache capacity.
enum class QueryAccessPattern : std::uint8_t {
    /// User-facing reads may populate caches while preserving the bounded-transient reserve.
    interactive,
    /// One-shot bounded reads use reserved transient capacity and release their scope after producing the result.
    bounded_transient,
    /// One-off sequential reads avoid cache promotion and preserve a resident share for interactive work.
    sequential_scan
};

/// Retains the source publication identity needed to fence sparse edits to one instruction.
struct ListingQueryRecord final {
    /// Complete decoded compatibility value for the unique boundary at this address.
    Instruction instruction;
    /// Module whose bytes were decoded for this instruction.
    std::string module_id;
    /// Producer that owns the instruction's logical scope.
    std::string producer_id;
    /// Stable scope-owner identity used to fence edits; it does not distinguish alternative decodes.
    std::string candidate_identity;
    /// Immutable publication identity that supplied this instruction's chunk object.
    std::string publication_identity;
    /// Event sequence at which this instruction publication became visible.
    std::uint64_t publication_sequence{};
    /// Scope-owner identity that the active user overlay was based on.
    std::string base_candidate_identity;
    /// Immutable publication identity required to preserve the edit precondition.
    std::string base_publication_identity;
    /// Latest active user override that changed this instruction, when one exists.
    std::string override_identity;
    /// Producer owning the immutable publication used as the edit precondition.
    std::string base_producer_identity;
    /// Processor context layered on this instruction for subsequent decode operations.
    ProcessorContext processor_context;
};

/// Receives one bounded batch during a full sequential Listing scan.
/// The span is valid only until the callback returns.
using ListingInstructionBatchVisitor =
    std::function<Result<void>(std::span<const ListingQueryRecord>)>;

/// Contains the instruction boundary and flow facts used by analysis in one requested address space.
struct ListingInstructionFlowFact final {
    std::uint64_t address{};
    std::uint32_t length{};
    FlowKind kind{};
    bool has_fallthrough{};
};

/// Receives an ordered batch of flow facts valid only until the callback returns.
using ListingInstructionFlowBatchVisitor =
    std::function<Result<void>(std::span<const ListingInstructionFlowFact>)>;

/// Identifies the semantic kind of one row in the complete virtualized Listing document.
enum class ListingViewRowKind : std::uint8_t {
    /// Executable instruction, including its P-Code/source provenance snapshot.
    instruction,
    /// Function entry header positioned immediately before its first instruction.
    function_header,
    /// Canonical address-backed symbol row.
    data_symbol,
    /// PE memory-region section header.
    segment_header,
    /// One unknown byte or one compact unknown-byte run according to the active display setting.
    unknown_bytes
};

/// One bounded Listing presentation row with only the payload needed to render that row.
struct ListingViewRow final {
    /// Semantic row family used by the RPC presenter.
    ListingViewRowKind kind{ListingViewRowKind::instruction};
    /// Address at which the row is presented.
    Address address;
    /// Covered byte count; zero for headers, one for expanded unknown-byte rows, and run length for compact gaps.
    std::uint64_t byte_length{};
    /// One typed source fact for entity rows; unknown-byte rows use `std::monostate`.
    std::variant<std::monostate, ListingQueryRecord, FunctionSnapshot, Symbol, MemoryRegion> payload;
};

/// One bounded positional page from the complete mixed-row Listing document.
struct ListingViewPage final {
    /// Zero-based logical position represented by the first returned row.
    std::size_t offset{};
    /// Exact total number of rows for the selected unknown-byte display mode.
    std::size_t total_count{};
    /// Ordered mixed semantic rows, capped at the common 512-row Listing page limit.
    std::vector<ListingViewRow> rows;
};

/// Compact identity for one address-resolved Listing row, without copying its full presentation payload.
struct ListingViewResolvedPosition final {
    /// Absolute logical row position in the active Listing layout.
    std::size_t position{};
    /// Semantic row kind used by the RPC presenter to form its stable entry identity.
    ListingViewRowKind kind{ListingViewRowKind::instruction};
    /// Stable entity identity for headers and symbol rows; empty for instructions and unknown bytes.
    std::string entity_id;
    /// Presented row address, including the selected byte when unknown bytes are expanded.
    Address address;
};

/// Compact PE section metadata whose positions refer to the selected complete Listing layout.
struct ListingViewSegment final {
    /// Stable project identity of the memory region.
    EntityId id;
    /// Inclusive start address of the mapped PE region.
    Address start;
    /// Inclusive end address of the mapped PE region.
    Address end;
    /// User-facing section name.
    std::string name;
    /// Absolute logical row position of the section header.
    std::size_t position{};
    /// Absolute logical row position at or before the section's inclusive end address.
    std::size_t end_position{};
    /// Address carried by the row at `end_position`, allowing metadata callers to avoid loading that page again.
    Address end_row_address;
};

/// Validates that a mixed Listing page is bounded and agrees with the caller's absolute position request.
[[nodiscard]] inline Result<void> validate_listing_view_page(const ListingViewPage& page,
                                                             std::size_t requested_offset,
                                                             std::size_t requested_limit) {
    if (requested_limit == 0U || requested_limit > maximum_listing_query_page_size ||
        page.offset != requested_offset || requested_offset > page.total_count ||
        page.rows.size() > requested_limit || page.rows.size() > page.total_count - requested_offset)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Mixed Listing page identity, total, or row count is inconsistent"));
    return {};
}

/// Holds one bounded positional page from the chunk-backed instruction stream.
struct ListingQueryPage final {
    /// Zero-based instruction offset represented by the first returned row in forward order.
    std::size_t offset{};
    /// Total unique instruction boundaries in the pinned query revision.
    std::size_t total_count{};
    /// Traversal direction used to select and order this page.
    ListingQueryDirection direction{ListingQueryDirection::forward};
    /// Owned instruction rows, always capped by `maximum_listing_query_page_size`.
    std::vector<ListingQueryRecord> records;
    /// True when another instruction exists in the requested traversal direction.
    bool has_more{};
};

/// Stable address-only keyset cursor for resuming a listing walk without a project-wide positional rank.
struct ListingQueryCursor final {
    /// Unique address of the instruction that ended the preceding page.
    Address address;
};

/// Holds one bounded keyset page from the chunk-backed instruction stream.
struct ListingQueryCursorPage final {
    /// Traversal order used to select and order this page.
    ListingQueryDirection direction{ListingQueryDirection::forward};
    /// Owned instruction rows, always capped by `maximum_listing_query_page_size`.
    std::vector<ListingQueryRecord> records;
    /// Exclusive continuation point for the next request, when at least one row was returned.
    std::optional<ListingQueryCursor> next_cursor;
    /// True when another instruction exists after this page in the requested direction.
    bool has_more{};
};

/// Holds the sole instruction covering one point, or an exact undecoded gap when the point is uncovered.
struct ListingAddressLookup final {
    /// Address whose instruction coverage was inspected.
    Address address;
    /// The single active instruction whose byte interval contains `address`.
    std::optional<ListingQueryRecord> instruction;
    /// Gap bounds when the address lies in a known chunk scope but no instruction covers it.
    std::optional<AddressRange> undecoded_gap;
};

/// Validates the exact shape and bounded row count of a lazy listing query page.
/// @param page Provider result to validate.
/// @param requested_offset Zero-based instruction offset passed to the provider.
/// @param requested_limit Maximum instruction count passed to the provider.
/// @param expected_total Optional total established by an earlier page from the same snapshot.
/// @return Success for a complete bounded page, or a diagnostic for an invalid page identity or shape.
[[nodiscard]] inline Result<void> validate_listing_query_page(const ListingQueryPage& page,
                                                              std::size_t requested_offset,
                                                              std::size_t requested_limit,
                                                              std::optional<std::size_t> expected_total = std::nullopt) {
    if (requested_limit == 0U || requested_limit > maximum_listing_query_page_size)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A lazy listing page limit must be from 1 through 512"));
    if (page.offset != requested_offset || (expected_total && page.total_count != *expected_total) ||
        requested_offset > page.total_count || page.records.size() > requested_limit ||
        page.records.size() > page.total_count - requested_offset ||
        page.has_more != (requested_offset + page.records.size() < page.total_count))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Lazy listing page identity, total, or continuation state is inconsistent"));
    return {};
}

/// Documents a bounded listing read by address space and inclusive byte interval.
struct ListingQueryRange final {
    /// Exact address space selected for this read.
    AddressSpaceId address_space;
    /// Inclusive lowest byte address to include.
    std::uint64_t start_offset{};
    /// Inclusive highest byte address to include.
    std::uint64_t end_offset_inclusive{};
    /// Zero-based offset into the sorted matching instruction boundaries.
    std::size_t offset{};
    /// Maximum instructions to return, bounded by `maximum_listing_query_page_size`.
    std::size_t limit{};
    /// Direction that controls page selection and result ordering.
    ListingQueryDirection direction{ListingQueryDirection::forward};
    /// Includes records that begin before `start_offset` but whose bytes overlap it. Disable only when the caller
    /// already supplies a known record boundary, such as an exact function body range.
    bool include_instructions_overlapping_start{true};
};

/// Holds one bounded page from an exact range or source-address project-model query.
struct ProjectModelPartitionPage final {
    /// Scoped query family whose rows are returned by this page.
    ProjectModelPartitionKind kind{ProjectModelPartitionKind::instruction_range};
    /// Zero-based position of the first row in the complete scoped query result.
    std::size_t offset{};
    /// Total matching rows in the pinned query revision.
    std::size_t total_count{};
    /// Owned rows selected by the scoped query family.
    std::variant<std::vector<Instruction>, std::vector<Reference>> rows{std::vector<Instruction>{}};
};

/// Validates exact page identity, family, total, and complete coverage for a scoped project-model read.
/// @param page Provider result whose identity, offset, and row count are checked.
/// @param expected_kind Scoped query family requested by the analyzer.
/// @param expected_offset Zero-based page offset requested from the provider.
/// @param requested_limit Maximum row count passed to the provider.
/// @param expected_total Optional stable total reported by a previous page.
/// @return Success for an exact bounded page, or a diagnostic for malformed identity or shape.
[[nodiscard]] inline Result<void>
validate_project_model_partition_page(const ProjectModelPartitionPage& page, ProjectModelPartitionKind expected_kind,
                                      std::size_t expected_offset, std::size_t requested_limit,
                                      std::optional<std::size_t> expected_total = std::nullopt) {
    if (requested_limit == 0U || requested_limit > maximum_project_model_enumeration_page_size)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A scoped project-model page limit must be from 1 through 512"));
    if ((expected_kind != ProjectModelPartitionKind::instruction_range &&
         expected_kind != ProjectModelPartitionKind::references_from) ||
        page.kind != expected_kind || page.offset != expected_offset ||
        (expected_total && page.total_count != *expected_total) || page.offset > page.total_count)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "Scoped project-model page identity or total is inconsistent"));
    const auto row_count = std::visit(
        [&](const auto& values) -> std::optional<std::size_t> {
            using Rows = std::remove_cvref_t<decltype(values)>;
            const bool matches = expected_kind == ProjectModelPartitionKind::instruction_range
                                     ? std::is_same_v<Rows, std::vector<Instruction>>
                                     : std::is_same_v<Rows, std::vector<Reference>>;
            return matches ? std::optional<std::size_t>{values.size()} : std::nullopt;
        },
        page.rows);
    if (!row_count)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "Scoped project-model page returned the wrong row family"));
    const auto expected_count = std::min(requested_limit, page.total_count - page.offset);
    if (*row_count != expected_count)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "Scoped project-model page is incomplete or exceeds its limit"));
    return {};
}

/// Holds one bounded, identity-ordered page from a complete project-model enumeration.
struct ProjectModelEnumerationPage final {
    /// One typed collection-family page; keyset reads reuse this exact row representation.
    using Rows = std::variant<std::vector<FunctionSnapshot>, std::vector<Instruction>, std::vector<DataObject>,
                              std::vector<Symbol>, std::vector<MemoryRegion>, std::vector<DataTypeDescriptor>>;

    /// Collection family whose rows are returned by this page.
    ProjectModelEnumerationKind kind{ProjectModelEnumerationKind::functions};
    /// Zero-based position of the first row in the complete stable collection.
    std::size_t offset{};
    /// Total rows reported for the pinned collection; every page must agree on this value.
    std::size_t total_count{};
    /// Owned rows for exactly one collection family, selected by `kind`.
    Rows rows{std::vector<FunctionSnapshot>{}};
};

/// Validates the shape and exact coverage of one project-model enumeration page.
/// @param page Provider result whose identity, offset, and row count are checked.
/// @param expected_kind Collection family requested by the caller.
/// @param expected_offset Zero-based position requested by the caller.
/// @param requested_limit Maximum row count passed to the provider.
/// @param expected_total Optional total returned by an earlier page from the same pinned snapshot.
/// @return Success for a correctly shaped complete page, or a corruption/argument diagnostic.
[[nodiscard]] inline Result<void> validate_project_model_enumeration_page(
    const ProjectModelEnumerationPage& page, ProjectModelEnumerationKind expected_kind, std::size_t expected_offset,
    std::size_t requested_limit, std::optional<std::size_t> expected_total = std::nullopt,
    std::size_t maximum_page_size = maximum_project_model_enumeration_page_size) {
    if (requested_limit == 0U || requested_limit > maximum_page_size)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A project-model enumeration page limit is outside its supported bounds"));
    if (page.kind != expected_kind || page.offset != expected_offset ||
        (expected_total && page.total_count != *expected_total) || page.offset > page.total_count)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model enumeration page identity or total is inconsistent"));

    const auto row_count = std::visit(
        [&](const auto& values) -> std::optional<std::size_t> {
            using Rows = std::remove_cvref_t<decltype(values)>;
            bool matches{};
            switch (expected_kind) {
                case ProjectModelEnumerationKind::functions:
                    matches = std::is_same_v<Rows, std::vector<FunctionSnapshot>>;
                    break;
                case ProjectModelEnumerationKind::instructions:
                    matches = std::is_same_v<Rows, std::vector<Instruction>>;
                    break;
                case ProjectModelEnumerationKind::data_objects:
                    matches = std::is_same_v<Rows, std::vector<DataObject>>;
                    break;
                case ProjectModelEnumerationKind::symbols:
                    matches = std::is_same_v<Rows, std::vector<Symbol>>;
                    break;
                case ProjectModelEnumerationKind::memory_regions:
                    matches = std::is_same_v<Rows, std::vector<MemoryRegion>>;
                    break;
                case ProjectModelEnumerationKind::data_types:
                    matches = std::is_same_v<Rows, std::vector<DataTypeDescriptor>>;
                    break;
                default:
                    break;
            }
            return matches ? std::optional<std::size_t>{values.size()} : std::nullopt;
        },
        page.rows);
    if (!row_count)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "Project-model enumeration page returned the wrong row family"));

    const auto expected_count = std::min(requested_limit, page.total_count - page.offset);
    if (*row_count != expected_count)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model enumeration page is incomplete or exceeds its limit"));
    return {};
}

/// Encodes one project-model collection as a stable, versioned analyzer partition key.
/// @param enumeration Collection whose complete contents the analyzer observed.
/// @return Canonical key, or an error for an unknown collection family.
[[nodiscard]] inline Result<std::string>
encode_project_model_enumeration_key(const ProjectModelEnumeration& enumeration) {
    std::string_view collection;
    switch (enumeration.kind) {
        case ProjectModelEnumerationKind::functions:
            collection = "functions";
            break;
        case ProjectModelEnumerationKind::instructions:
            collection = "instructions";
            break;
        case ProjectModelEnumerationKind::data_objects:
            collection = "data-objects";
            break;
        case ProjectModelEnumerationKind::symbols:
            collection = "symbols";
            break;
        case ProjectModelEnumerationKind::memory_regions:
            collection = "memory-regions";
            break;
        case ProjectModelEnumerationKind::data_types:
            collection = "data-types";
            break;
        default:
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Project-model enumeration has an unknown collection family"));
    }
    return "project-model-enumeration.v1" + std::to_string(collection.size()) + ":" + std::string{collection};
}

/// Decodes a project-model collection key and rejects aliases or trailing bytes.
/// @param key Versioned stable key supplied by an analyzer read declaration.
/// @return Exact collection family, or a diagnostic for malformed or unsupported keys.
[[nodiscard]] inline Result<ProjectModelEnumeration> decode_project_model_enumeration_key(std::string_view key) {
    constexpr std::string_view prefix{"project-model-enumeration.v1"};
    constexpr std::size_t maximum_key_bytes{128U};
    if (key.size() > maximum_key_bytes || !key.starts_with(prefix))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "Project-model enumeration key has an unknown version or exceeds its limit"));
    const std::string original_key{key};
    key.remove_prefix(prefix.size());
    const auto separator = key.find(':');
    if (separator == std::string_view::npos || separator == 0U)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model enumeration key is malformed"));
    const auto length_text = key.substr(0U, separator);
    std::size_t length{};
    const auto [end, error] = std::from_chars(length_text.data(), length_text.data() + length_text.size(), length);
    if (error != std::errc{} || end != length_text.data() + length_text.size() ||
        (length_text.size() > 1U && length_text.front() == '0'))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model enumeration length is not canonical"));
    key.remove_prefix(separator + 1U);
    if (length != key.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Project-model enumeration key has trailing or missing bytes"));

    ProjectModelEnumerationKind kind;
    if (key == "functions")
        kind = ProjectModelEnumerationKind::functions;
    else if (key == "instructions")
        kind = ProjectModelEnumerationKind::instructions;
    else if (key == "data-objects")
        kind = ProjectModelEnumerationKind::data_objects;
    else if (key == "symbols")
        kind = ProjectModelEnumerationKind::symbols;
    else if (key == "memory-regions")
        kind = ProjectModelEnumerationKind::memory_regions;
    else if (key == "data-types")
        kind = ProjectModelEnumerationKind::data_types;
    else
        return std::unexpected(
            Error::make(DiagnosticCode::unsupported, "Project-model enumeration collection is not supported"));

    const ProjectModelEnumeration decoded{kind};
    const auto canonical_key = encode_project_model_enumeration_key(decoded);
    if (!canonical_key || *canonical_key != original_key)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model enumeration key is not canonical"));
    return decoded;
}

/// Encodes one exact project-model row or scoped query as a versioned, length-framed stable key.
/// @param partition Exact row, normalized instruction range, or reference source observed by an analyzer.
/// @return Canonical key suitable for `AnalyzerPartitionRead::stable_key`, or an error for an invalid/oversized scope.
[[nodiscard]] inline Result<std::string> encode_project_model_partition_key(const ProjectModelPartition& partition) {
    std::string_view kind;
    switch (partition.kind) {
        case ProjectModelPartitionKind::function_entry:
            kind = "function-entry";
            break;
        case ProjectModelPartitionKind::instruction_address:
            kind = "instruction-address";
            break;
        case ProjectModelPartitionKind::instruction_range:
            kind = "instruction-range";
            break;
        case ProjectModelPartitionKind::references_from:
            kind = "references-from";
            break;
        default:
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Project-model partition has an unknown row family"));
    }
    std::string key{"project-model-partition.v1"};
    const auto append = [&key](std::string_view value) {
        const auto length = std::to_string(value.size());
        if (key.size() > 4096U || length.size() + 1U > 4096U - key.size() ||
            value.size() > 4096U - key.size() - length.size() - 1U)
            return false;
        key += length;
        key.push_back(':');
        key.append(value);
        return true;
    };
    if (!append(kind))
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "Project-model partition key exceeds its size limit"));
    if (partition.kind == ProjectModelPartitionKind::instruction_range) {
        if (!partition.address.space.empty() || partition.address.offset != 0U ||
            partition.ranges.size() > maximum_project_model_partition_rows)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition has an invalid scope"));
        AddressRangeSet normalized;
        for (const auto& range : partition.ranges) {
            if (range.start.space.empty() || range.start.space.name().size() > 4096U ||
                range.start.space != range.end.space || range.start.offset > range.end.offset)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition has an invalid range"));
            normalized.add(range);
        }
        if (normalized.ranges() != partition.ranges)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition is not normalized"));
        if (!append(std::to_string(partition.ranges.size())))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Project-model partition key exceeds its size limit"));
        for (const auto& range : partition.ranges) {
            if (!append(range.start.space.name()) || !append(std::to_string(range.start.offset)) ||
                !append(std::to_string(range.end.offset)))
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "Project-model partition key exceeds its size limit"));
        }
    } else {
        if (!partition.ranges.empty() || partition.address.space.empty() ||
            partition.address.space.name().size() > 4096U)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Project-model partition requires one exact address"));
        if (!append(partition.address.space.name()) || !append(std::to_string(partition.address.offset)))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Project-model partition key exceeds its size limit"));
    }
    if (key.size() > 4096U)
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "Project-model partition key exceeds its size limit"));
    return key;
}

/// Decodes and validates one canonical project-model partition key without accepting alternate spellings.
/// @param key Versioned stable key supplied by an analyzer read declaration.
/// @return Exact project-model row scope, or an error for malformed, non-canonical, or unsupported keys.
[[nodiscard]] inline Result<ProjectModelPartition> decode_project_model_partition_key(std::string_view key) {
    constexpr std::string_view prefix{"project-model-partition.v1"};
    constexpr std::size_t maximum_address_space_bytes{4096U};
    const std::string original_key{key};
    if (key.size() > 4096U || !key.starts_with(prefix))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model partition key has an unknown version"));
    key.remove_prefix(prefix.size());
    // Length framing lets adjacent components be parsed without delimiter escaping, while a hard bound limits work.
    const auto read_component = [&key](std::size_t maximum_bytes) -> std::optional<std::string_view> {
        const auto separator = key.find(':');
        if (separator == std::string_view::npos || separator == 0U)
            return std::nullopt;
        const auto digits = key.substr(0U, separator);
        std::size_t length{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), length);
        if (error != std::errc{} || end != digits.data() + digits.size() ||
            (digits.size() > 1U && digits.front() == '0') || length > maximum_bytes)
            return std::nullopt;
        key.remove_prefix(separator + 1U);
        if (length > key.size())
            return std::nullopt;
        const auto component = key.substr(0U, length);
        key.remove_prefix(length);
        return component;
    };
    const auto kind = read_component(64U);
    if (!kind)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model partition key is malformed"));
    ProjectModelPartitionKind partition_kind;
    if (*kind == "function-entry")
        partition_kind = ProjectModelPartitionKind::function_entry;
    else if (*kind == "instruction-address")
        partition_kind = ProjectModelPartitionKind::instruction_address;
    else if (*kind == "instruction-range")
        partition_kind = ProjectModelPartitionKind::instruction_range;
    else if (*kind == "references-from")
        partition_kind = ProjectModelPartitionKind::references_from;
    else
        return std::unexpected(
            Error::make(DiagnosticCode::unsupported, "Project-model partition row family is not supported"));
    // Reject alternate decimal spellings so decoded scopes always re-encode to the same durable key.
    const auto parse_offset = [](std::string_view text) -> std::optional<std::uint64_t> {
        std::uint64_t value{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (text.empty() || error != std::errc{} || end != text.data() + text.size() ||
            (text.size() > 1U && text.front() == '0'))
            return std::nullopt;
        return value;
    };
    ProjectModelPartition decoded{partition_kind, Address{}, {}};
    if (partition_kind == ProjectModelPartitionKind::instruction_range) {
        const auto count_text = read_component(10U);
        std::size_t count{};
        if (!count_text || count_text->empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition is malformed"));
        const auto [count_end, count_error] =
            std::from_chars(count_text->data(), count_text->data() + count_text->size(), count);
        if (count_error != std::errc{} || count_end != count_text->data() + count_text->size() ||
            count > maximum_project_model_partition_rows || (count_text->size() > 1U && count_text->front() == '0'))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition count is invalid"));
        decoded.ranges.reserve(count);
        for (std::size_t index = 0U; index < count; ++index) {
            const auto space = read_component(maximum_address_space_bytes);
            const auto start_text = read_component(20U);
            const auto end_text = read_component(20U);
            const auto start = start_text ? parse_offset(*start_text) : std::nullopt;
            const auto end = end_text ? parse_offset(*end_text) : std::nullopt;
            if (!space || space->empty() || !start || !end || *start > *end)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Instruction-range partition contains an invalid range"));
            const AddressRange range{Address{AddressSpaceId{std::string{*space}}, *start},
                                     Address{AddressSpaceId{std::string{*space}}, *end}};
            decoded.ranges.push_back(range);
        }
        if (!key.empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition has trailing bytes"));
    } else {
        const auto space = read_component(maximum_address_space_bytes);
        const auto offset_text = read_component(20U);
        const auto offset = offset_text ? parse_offset(*offset_text) : std::nullopt;
        if (!space || space->empty() || !offset || !key.empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Project-model partition address is malformed"));
        decoded.address = Address{AddressSpaceId{std::string{*space}}, *offset};
    }
    const auto canonical = encode_project_model_partition_key(decoded);
    if (!canonical || *canonical != original_key)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model partition key is not canonical"));
    return decoded;
}

/// Provides a revision-stamped read-only view over the current projection.
class IProjectQuery {
public:
    /// Releases a query provider through its contract.
    virtual ~IProjectQuery() = default;

    /// Returns the revision represented by this query view.
    /// @return Revision whose complete entity state and query results this provider exposes.
    [[nodiscard]] virtual Revision current_revision() const = 0;

    /// Returns the last committed revision that changed one directly indexed model family.
    ///
    /// Providers that cannot distinguish families may return `current_revision()`; this preserves correctness while
    /// causing derived caches to invalidate more often. Durable providers should use an indexed checkpoint field so
    /// unrelated function-artifact publications do not invalidate symbol or type metadata.
    /// @param family Model family whose stable watermark is requested.
    /// @return Monotonic family sequence for the same pinned query view.
    [[nodiscard]] virtual Result<std::uint64_t>
    project_model_family_revision(ProjectModelFamily family) const {
        static_cast<void>(family);
        return current_revision().value;
    }

    /// Captures an immutable query view whose revision and every project row come from one published boundary.
    /// @return Shared query snapshot that remains unchanged after later projection commits.
    /// @pre Implementations capture revision and model rows under one publication boundary and never expose a batch
    /// while it is being reduced or rolled back.
    [[nodiscard]] virtual std::shared_ptr<const IProjectQuery> pinned_snapshot() const = 0;

    /// Recomputes one exact row or complete scoped project-model token, including stable empty-query tokens.
    /// @param partition Exact function/instruction row, normalized instruction range, or reference source read.
    /// @return Versioned content token, or an unsupported/resource diagnostic when currentness cannot be proven.
    [[nodiscard]] virtual Result<std::string>
    project_model_partition_fingerprint(const ProjectModelPartition& partition) const {
        static_cast<void>(partition);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot recompute exact project-model partition currentness",
            "Keep the project mutation lock held and add a bounded provider-backed row fingerprint before publishing "
            "the analyzer output."));
    }

    /// Returns one bounded page from an exact instruction-range or reference-source query.
    /// @param partition Exact normalized range or source address read by the analyzer.
    /// @param offset Zero-based result position requested from the provider.
    /// @param limit Maximum number of rows to copy; must not exceed the shared 64-row page limit.
    /// @return Stable total and at most `limit` query rows, or an unsupported/resource diagnostic.
    [[nodiscard]] virtual Result<ProjectModelPartitionPage>
    project_model_partition_page(const ProjectModelPartition& partition, std::size_t offset, std::size_t limit) const {
        static_cast<void>(partition);
        static_cast<void>(offset);
        static_cast<void>(limit);
        return std::unexpected(
            Error::make(DiagnosticCode::unsupported,
                        "This project query provider cannot return bounded pages for scoped project-model reads",
                        "Implement provider-backed paging before using range or reference currentness."));
    }

    /// Recomputes the bounded content token for a complete project-model collection.
    /// @param enumeration Exact whole-project collection read by the analyzer.
    /// @return Versioned token for complete membership and row contents, or an unsupported/resource diagnostic.
    [[nodiscard]] virtual Result<std::string>
    project_model_enumeration_fingerprint(const ProjectModelEnumeration& enumeration) const {
        static_cast<void>(enumeration);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot recompute project-model enumeration currentness",
            "Keep the project mutation lock held and add a bounded provider-backed collection fingerprint before "
            "publishing analyzer output."));
    }

    /// Returns one bounded, identity-ordered page from a complete pinned project-model collection.
    /// @param enumeration Collection family whose rows are being paged.
    /// @param offset Zero-based row offset in the complete stable collection.
    /// @param limit Maximum number of rows to copy; must not exceed the shared page-size cap.
    /// @return Page identity, stable total, and at most `limit` owned rows, or an unsupported/resource diagnostic.
    [[nodiscard]] virtual Result<ProjectModelEnumerationPage>
    project_model_enumeration_page(const ProjectModelEnumeration& enumeration, std::size_t offset,
                                   std::size_t limit) const {
        static_cast<void>(enumeration);
        static_cast<void>(offset);
        static_cast<void>(limit);
        return std::unexpected(
            Error::make(DiagnosticCode::unsupported,
                        "This project query provider cannot return bounded project-model enumeration pages",
                        "Implement stable provider-backed paging before using whole-collection currentness."));
    }

    /// Returns one indexed page from a symbol classification without enumerating unrelated symbol rows.
    /// @param kind Current projected symbol kind to match.
    /// @param source Current projected symbol provenance to match.
    /// @param offset Stable entity-identity offset within that classification.
    /// @param limit Maximum rows returned, capped by the classification-specific bounded event batch size.
    /// @return The exact classification count and one bounded symbol page, or an unsupported/storage diagnostic.
    [[nodiscard]] virtual Result<ProjectModelEnumerationPage>
    project_symbol_classification_page(SymbolKind kind, SymbolSource source, std::size_t offset,
                                       std::size_t limit) const {
        static_cast<void>(kind);
        static_cast<void>(source);
        static_cast<void>(offset);
        static_cast<void>(limit);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot page symbols by their indexed classification"));
    }

    /// Resolves symbols that overlap a bounded set of address ranges with one set-oriented provider query.
    /// @param ranges Inclusive single-address-space ranges, capped per SQL statement by the shared 128-range limit.
    /// @return Current matching symbols only; providers must use address indexes and bound the returned set.
    [[nodiscard]] virtual Result<std::vector<Symbol>>
    symbols_of_kind_in_address_ranges(SymbolKind kind, std::span<const AddressRange> ranges) const {
        static_cast<void>(kind);
        static_cast<void>(ranges);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve symbols in bounded address ranges"));
    }

    /// Resolves the nearest preceding generated C++ global for each bounded target address.
    /// The selected owner is identity-backed by a current generated definition. MASM address relocation policy
    /// allows an addend beyond its declared size; runtime placement equivalence is outside this query contract.
    [[nodiscard]] virtual Result<std::vector<Symbol>>
    nearest_generated_global_symbols_at_or_before(std::span<const Address> targets) const {
        static_cast<void>(targets);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve nearest generated globals by address"));
    }

    /// Resolves named data symbols usable by the native decompiler over bounded address ranges.
    /// Providers should discard unnamed rows and generated `DAT_<hex-address>` defaults before event hydration.
    /// @param ranges Inclusive address ranges, capped per SQL statement by the shared 128-range limit.
    /// @return Current semantic data symbols only; default labels are synthesized by the decompiler on demand.
    [[nodiscard]] virtual Result<std::vector<Symbol>>
    named_data_symbols_in_address_ranges(std::span<const AddressRange> ranges) const {
        auto symbols = symbols_of_kind_in_address_ranges(SymbolKind::data, ranges);
        if (!symbols)
            return std::unexpected(symbols.error());
        std::erase_if(*symbols, [](const Symbol& symbol) {
            if (symbol.name.empty())
                return true;
            if (symbol.source != SymbolSource::default_name || !symbol.name.starts_with("DAT_") ||
                symbol.name.size() == 4U)
                return false;
            return std::ranges::all_of(symbol.name.substr(4U), [](char character) {
                return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f') ||
                       (character >= 'A' && character <= 'F');
            });
        });
        return symbols;
    }

    /// Returns direct instruction events, function entries, or symbols from one bounded address interval.
    /// @param request Exact row family, inclusive address interval, offset, and page limit.
    /// @return A typed, address-ordered page with an exact total, or an unsupported/storage diagnostic.
    [[nodiscard]] virtual Result<ProjectModelAddressPage>
    project_model_address_page(const ProjectModelAddressPageRequest& request) const {
        static_cast<void>(request);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot page address-backed model entities"));
    }

    /// Returns one bounded keyset page from an address index without a project-wide COUNT or OFFSET scan.
    /// @param request Row family, inclusive starting address or exclusive row cursor, and page limit.
    /// @return Typed rows and one continuation key, or an unsupported/storage diagnostic.
    [[nodiscard]] virtual Result<ProjectModelAddressCursorPage>
    project_model_address_cursor_page(const ProjectModelAddressCursorPageRequest& request) const {
        static_cast<void>(request);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot page address-indexed entities by keyset cursor"));
    }

    /// Returns a bounded keyset page of direct instructions ordered across all address spaces.
    /// @param request Exclusive global address cursor and bounded row limit.
    /// @return Typed instructions with durable event sequences and a continuation key.
    [[nodiscard]] virtual Result<ProjectModelInstructionCursorPage>
    project_model_instruction_cursor_page(const ProjectModelInstructionCursorPageRequest& request) const {
        static_cast<void>(request);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot page instructions across address spaces by keyset cursor"));
    }

    /// Returns a bounded keyset page of functions ordered across all address spaces.
    /// @param request Exclusive function cursor and bounded row limit.
    /// @return Typed function snapshots with durable sequences and a continuation key.
    [[nodiscard]] virtual Result<ProjectModelFunctionCursorPage>
    project_model_function_cursor_page(const ProjectModelFunctionCursorPageRequest& request) const {
        static_cast<void>(request);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot page functions across address spaces by keyset cursor"));
    }

    /// Returns one bounded page from an exact current function or symbol name search.
    /// @param search Exact case-sensitive name and either one current namespace path or all namespaces.
    /// @param offset Zero-based position in stable entity-ID order.
    /// @param limit Maximum result count, capped by the shared 64-row page limit.
    /// @return Stable total and typed matching rows from this query revision, or an unsupported/storage diagnostic.
    [[nodiscard]] virtual Result<ProjectModelNameSearchPage>
    project_model_name_search_page(const ProjectModelNameSearch& search, std::size_t offset,
                                   std::size_t limit) const {
        static_cast<void>(search);
        static_cast<void>(offset);
        static_cast<void>(limit);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot page exact-name searches"));
    }

    /// Returns a bounded, newest-first page of current functions matching a literal substring.
    /// @param request Search text, optional last-modified/entity-ID cursor, and maximum page size.
    /// @return Stable total match count and bounded typed rows, or an unsupported/storage diagnostic.
    [[nodiscard]] virtual Result<ProjectModelFunctionTextSearchPage>
    project_model_function_text_search_page(const ProjectModelFunctionTextSearchRequest& request) const {
        static_cast<void>(request);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot search current function names with bounded text pages"));
    }

    /// Returns exact category totals and bounded current-symbol rows from an indexed text search.
    /// @param request Search text, symbol family/category, optional page cursor, and per-group row limit.
    /// @return Stable counts and bounded address/name rows from this query revision, or an unsupported/storage error.
    [[nodiscard]] virtual Result<ProjectModelSymbolTextSearchPage>
    project_model_symbol_text_search_page(const ProjectModelSymbolTextSearchRequest& request) const {
        static_cast<void>(request);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot search current symbols with bounded text pages"));
    }

    /// Returns a bounded SQLite-backed page of current type and field text matches.
    /// @param request Literal search text, category/group selection, continuation cursor, and per-group limit.
    /// @return Exact group counts and selected matches with only their unique parent descriptors hydrated.
    [[nodiscard]] virtual Result<ProjectModelTypeTextSearchPage>
    project_model_type_text_search_page(const ProjectModelTypeTextSearchRequest& request) const {
        static_cast<void>(request);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot search current type and field names with bounded text pages"));
    }

    /// Returns an exact count and a bounded page of current string-valued typed-data objects.
    /// @param request Literal search text, optional continuation cursor, and page size.
    /// @return Exact match count and bounded rows, or an unsupported/storage diagnostic.
    [[nodiscard]] virtual Result<ProjectModelStringTextSearchPage>
    project_model_string_text_search_page(const ProjectModelStringTextSearchRequest& request) const {
        static_cast<void>(request);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot search current string data with bounded text pages"));
    }

    /// Returns an indexed, bounded page of current namespace paths matching a case-insensitive prefix.
    /// @param request Prefix, optional stable namespace cursor, and result limit.
    /// @return Exact match count and current stable namespace identities, or an unsupported/storage diagnostic.
    [[nodiscard]] virtual Result<ProjectModelNamespaceTextSearchPage>
    project_model_namespace_text_search_page(const ProjectModelNamespaceTextSearchRequest& request) const {
        static_cast<void>(request);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot search current namespace paths with bounded pages"));
    }

    /// Returns the latest persisted event timestamp for an entity, in Unix milliseconds.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    [[nodiscard]] virtual std::optional<std::uint64_t> last_modified_at(std::string_view entity_id) const = 0;

    /// Returns latest persisted timestamps for a bounded ordered set of one aggregate kind.
    /// @param entity_ids Entity identities in the order expected in the result.
    /// @param aggregate_kind Stable project-event kind used to seek the target index.
    /// @return One timestamp per input identity, with zero for identities without durable history.
    [[nodiscard]] virtual Result<std::vector<std::uint64_t>>
    last_modified_at_batch(std::span<const std::string> entity_ids, std::string_view aggregate_kind) const {
        if (entity_ids.size() > maximum_entity_last_modified_batch_size || aggregate_kind.empty() ||
            aggregate_kind.size() > 64U)
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "Project-model last-modified batch is outside its supported identity or aggregate-kind limits"));
        std::vector<std::uint64_t> timestamps;
        timestamps.reserve(entity_ids.size());
        for (const auto& entity_id : entity_ids)
            timestamps.push_back(last_modified_at(entity_id).value_or(0U));
        return timestamps;
    }

    /// Returns the subset of analyzer-generated bookmark IDs that currently exist in this pinned project snapshot.
    /// @param bookmark_ids Stable IDs selected from one bounded analyzer output batch.
    /// @return Existing bookmark IDs only, or an unsupported/storage diagnostic.
    [[nodiscard]] virtual Result<std::vector<std::string>>
    existing_listing_bookmark_ids(std::span<const std::string> bookmark_ids) const {
        if (bookmark_ids.size() > maximum_project_model_bookmark_identity_lookup_count)
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "Bookmark identity lookup exceeds its bounded batch limit"));
        static_cast<void>(bookmark_ids);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve current Listing bookmark identities"));
    }

    /// Returns one instruction at an exact address.
    /// @param address Exact address of the instruction to retrieve.
    [[nodiscard]] virtual std::optional<Instruction> instruction_at(Address address) const = 0;

    /// Checks exact Listing instruction starts for a bounded batch of addresses without hydrating instruction rows.
    /// @param addresses Addresses to check; implementations should group by Listing scope and avoid one query per row.
    /// @return One aligned byte flag per input address (`1` for an exact instruction boundary).
    [[nodiscard]] virtual Result<std::vector<std::uint8_t>>
    listing_instruction_flags_batch(std::span<const Address> addresses) const {
        if (addresses.size() > maximum_project_model_enumeration_page_size)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Listing instruction flag batch exceeds 512 addresses"));
        static_cast<void>(addresses);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported, "This project query provider cannot batch-check Listing instructions"));
    }

    /// Returns one instruction only when the pinned project already owns reusable p-code for that address.
    /// Providers with compact listings can override this method to avoid decoding full snapshots when p-code is absent.
    /// @param address Exact code address whose persisted p-code may be reused by a decompiler provider.
    /// @return Instruction with nonempty p-code, or no value when decoding must fall back to the memory provider.
    [[nodiscard]] virtual std::optional<Instruction> instruction_with_pcode_at(Address address) const {
        auto instruction = instruction_at(address);
        if (!instruction || instruction->pcode.operations.empty())
            return std::nullopt;
        return instruction;
    }

    /// Returns direct instruction-event addresses with persisted p-code inside a bounded function body.
    ///
    /// This is an optional negative-lookup accelerator for decompilation. The compact instruction projection keeps
    /// a p-code operation count, not the operations themselves, so a returned address is only a candidate:
    /// callers must still use `instruction_with_pcode_at` to verify that the event contains reusable operations and
    /// is not shadowed by a newer compact Listing publication. Addresses omitted from a successful result have no
    /// current direct instruction row with a nonzero p-code count in the requested body. Providers that cannot
    /// answer this from an indexed query return unsupported.
    /// @param body Normalized function-body ranges; implementations must not enumerate outside these ranges.
    /// @return Candidate addresses in stable order, or unsupported/storage/validation diagnostics.
    [[nodiscard]] virtual Result<std::vector<Address>>
    instruction_pcode_candidates_in(const AddressRangeSet& body) const {
        static_cast<void>(body);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot batch-query persisted instruction p-code candidates"));
    }

    /// Returns the exact mixed-row Listing total from its maintained count-only SQLite scope ranks.
    /// @param expand_unknown_bytes Select one row per unknown byte when true, otherwise one row per gap.
    [[nodiscard]] virtual Result<std::size_t> listing_view_count(bool expand_unknown_bytes) const {
        static_cast<void>(expand_unknown_bytes);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot read mixed Listing ranks"));
    }

    /// Returns one bounded mixed-row Listing page at an exact global position.
    /// @param offset Absolute row position in the currently selected Listing layout.
    /// @param limit Maximum number of mixed rows, from 1 through the shared 512-row limit.
    /// @param expand_unknown_bytes Select one row per unknown byte when true, otherwise one row per gap.
    /// @param cancellation Cooperative stop request checked between scopes and object reads.
    [[nodiscard]] virtual Result<ListingViewPage> listing_view_page(std::size_t offset, std::size_t limit,
                                                                    bool expand_unknown_bytes,
                                                                    std::stop_token cancellation = {}) const {
        static_cast<void>(offset);
        static_cast<void>(limit);
        static_cast<void>(expand_unknown_bytes);
        static_cast<void>(cancellation);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot return mixed Listing pages"));
    }

    /// Resolves a bounded batch of addresses to exact or containing mixed-row positions in one query operation.
    /// @param addresses Ordered addresses to resolve; at most 512 are accepted.
    /// @param expand_unknown_bytes Select the same absolute position layout used by the active Listing view.
    [[nodiscard]] virtual Result<std::vector<std::optional<std::size_t>>>
    listing_view_positions(std::span<const Address> addresses, bool expand_unknown_bytes) const {
        static_cast<void>(addresses);
        static_cast<void>(expand_unknown_bytes);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot batch-resolve Listing positions"));
    }

    /// Resolves one address to its compact row identity in the same bounded scope read as its position.
    /// The fallback preserves compatibility for alternate providers; indexed projection providers should override it
    /// to derive the identity from the scope rows already read by their position query.
    [[nodiscard]] virtual Result<std::optional<ListingViewResolvedPosition>>
    listing_view_resolve_position(Address address, bool expand_unknown_bytes) const {
        const std::array addresses{address};
        const auto positions = listing_view_positions(addresses, expand_unknown_bytes);
        if (!positions)
            return std::unexpected(positions.error());
        if (positions->size() != 1U)
            return std::unexpected(Error::make(DiagnosticCode::projection_failure,
                                                "Listing position provider returned an invalid result count"));
        if (!positions->front())
            return std::optional<ListingViewResolvedPosition>{};
        const auto page = listing_view_page(*positions->front(), 1U, expand_unknown_bytes);
        if (!page)
            return std::unexpected(page.error());
        if (page->rows.size() != 1U)
            return std::unexpected(Error::make(DiagnosticCode::projection_failure,
                                                "Listing position provider returned no presentation row"));
        const auto& row = page->rows.front();
        ListingViewResolvedPosition resolved{*positions->front(), row.kind, {}, row.address};
        switch (row.kind) {
            case ListingViewRowKind::function_header:
                if (const auto* function = std::get_if<FunctionSnapshot>(&row.payload))
                    resolved.entity_id = function->key.entity.value();
                break;
            case ListingViewRowKind::data_symbol:
                if (const auto* symbol = std::get_if<Symbol>(&row.payload))
                    resolved.entity_id = symbol->id.value();
                break;
            case ListingViewRowKind::segment_header:
                if (const auto* region = std::get_if<MemoryRegion>(&row.payload))
                    resolved.entity_id = region->id.value();
                break;
            case ListingViewRowKind::instruction:
            case ListingViewRowKind::unknown_bytes:
                break;
        }
        return std::optional<ListingViewResolvedPosition>{std::move(resolved)};
    }

    /// Returns PE segment bounds with absolute header/end positions for one selected Listing layout.
    /// @param expand_unknown_bytes Select the same absolute position layout used by the active Listing view.
    [[nodiscard]] virtual Result<std::vector<ListingViewSegment>>
    listing_view_segments(bool expand_unknown_bytes) const {
        static_cast<void>(expand_unknown_bytes);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot resolve mixed Listing segments"));
    }

    /// Returns a bounded page from the immutable chunk-backed instruction listing.
    /// @param offset Zero-based instruction offset in the complete address-ordered listing.
    /// @param limit Maximum instruction count; must be from 1 through 512.
    /// @param direction Ascending or descending address traversal.
    /// @param cancellation Cooperative stop request checked before object reads and while copying rows.
    /// @param access Interactive reads may be retained; sequential scans should avoid displacing hot pages.
    /// @return Stable instruction total and bounded rows, or unsupported, cancellation, or storage diagnostics.
    [[nodiscard]] virtual Result<ListingQueryPage> listing_page(std::size_t offset, std::size_t limit,
                                                                 ListingQueryDirection direction,
                                                                 std::stop_token cancellation = {},
                                                                 QueryAccessPattern access = QueryAccessPattern::interactive) const {
        static_cast<void>(offset);
        static_cast<void>(limit);
        static_cast<void>(direction);
        static_cast<void>(cancellation);
        static_cast<void>(access);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot page chunk-backed instructions"));
    }

    /// Returns a bounded keyset page without counting or decoding instructions outside the requested chunk groups.
    /// @param start_address Optional inclusive address anchor for the first page; omitted starts at the traversal edge.
    /// @param cursor Optional exclusive address cursor from the preceding page; mutually exclusive with
    /// start_address.
    /// @param limit Maximum instruction count; must be from 1 through 512.
    /// @param direction Ascending or descending address traversal.
    /// @param cancellation Cooperative stop request checked before object reads and while copying rows.
    /// @param access Interactive reads may be retained; sequential scans should avoid displacing hot pages.
    /// @return At most `limit` instructions, an address continuation key, and a bounded has-more result.
    [[nodiscard]] virtual Result<ListingQueryCursorPage>
    listing_cursor_page(std::optional<Address> start_address, std::optional<ListingQueryCursor> cursor,
                        std::size_t limit, ListingQueryDirection direction, std::stop_token cancellation = {},
                        QueryAccessPattern access = QueryAccessPattern::interactive) const {
        static_cast<void>(start_address);
        static_cast<void>(cursor);
        static_cast<void>(limit);
        static_cast<void>(direction);
        static_cast<void>(cancellation);
        static_cast<void>(access);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot page chunk-backed instructions by keyset cursor"));
    }

    /// Streams every active Listing instruction in bounded batches, loading each immutable scope only once.
    /// @param visitor Receives ordered batches of at most `maximum_listing_query_page_size` Listing rows.
    /// @param cancellation Cooperative stop request checked between scopes, rows, and batches.
    /// @return Success after one complete pass, or an unsupported, cancellation, storage, or callback diagnostic.
    /// @remarks Implementations must not retain batches after the callback returns or materialize the whole Listing.
    [[nodiscard]] virtual Result<void>
    for_each_listing_instruction_batch(const ListingInstructionBatchVisitor& visitor,
                                      std::stop_token cancellation = {}) const {
        if (!visitor)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A sequential Listing scan requires a batch visitor"));
        static_cast<void>(cancellation);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot stream the Listing in bounded instruction batches"));
    }

    /// Streams at most 512 boundary and flow facts per callback from one address space in the same pinned revision.
    /// Providers with a compact representation can avoid constructing compatibility instruction snapshots.
    [[nodiscard]] virtual Result<void>
    for_each_listing_instruction_flow_batch(const AddressSpaceId& space,
                                           const ListingInstructionFlowBatchVisitor& visitor,
                                           std::stop_token cancellation = {}) const {
        if (!visitor)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A Listing flow scan requires a batch visitor"));
        std::vector<ListingInstructionFlowFact> facts;
        facts.reserve(maximum_listing_query_page_size);
        return for_each_listing_instruction_batch(
            [&](std::span<const ListingQueryRecord> rows) -> Result<void> {
                if (rows.size() > maximum_listing_query_page_size)
                    return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                       "Listing stream exceeded its instruction batch limit"));
                facts.clear();
                for (const auto& row : rows) {
                    const auto& instruction = row.instruction;
                    if (instruction.key.address.space != space)
                        continue;
                    if (instruction.length == 0U || instruction.length > std::numeric_limits<std::uint32_t>::max())
                        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                           "Listing stream contains an invalid instruction length"));
                    facts.push_back({instruction.key.address.offset, static_cast<std::uint32_t>(instruction.length),
                                     instruction.flow.kind, instruction.flow.has_fallthrough});
                }
                return facts.empty() ? Result<void>{} : visitor(facts);
            },
            cancellation);
    }

    /// Reads a bounded address-space-specific interval of unique instruction boundaries.
    /// @param range Inclusive address and page selection contract; `start_offset` must not exceed its end.
    /// @param cancellation Cooperative stop request checked before object reads and while copying rows.
    /// @param access Interactive reads may be retained; sequential scans should avoid displacing hot pages.
    /// @return Stable matching count and bounded instructions, or unsupported, cancellation, or storage diagnostics.
    [[nodiscard]] virtual Result<ListingQueryPage> listing_range_page(const ListingQueryRange& range,
                                                                       std::stop_token cancellation = {},
                                                                       QueryAccessPattern access = QueryAccessPattern::interactive) const {
        static_cast<void>(range);
        static_cast<void>(cancellation);
        static_cast<void>(access);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot page chunk-backed address ranges"));
    }

    /// Finds the unique active instruction covering one byte or reports its known undecoded gap.
    /// @param address Exact address to inspect, including its address-space identity.
    /// @param cancellation Cooperative stop request checked before object reads and while inspecting records.
    /// @param access Interactive reads may be retained; sequential scans should avoid displacing hot pages.
    /// @return One covering instruction or a gap within a known scope; multiple covering instructions are corruption.
    [[nodiscard]] virtual Result<ListingAddressLookup> lookup_listing_address(Address address,
                                                                                std::stop_token cancellation = {},
                                                                                QueryAccessPattern access = QueryAccessPattern::interactive) const {
        static_cast<void>(address);
        static_cast<void>(cancellation);
        static_cast<void>(access);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot resolve chunk-backed listing addresses"));
    }

    /// Returns every active function candidate at one exact entry in stable entity-ID order.
    /// @param address Entry address whose candidates are requested.
    /// @return All supported candidates, or an unsupported/storage/resource diagnostic.
    [[nodiscard]] virtual Result<std::vector<FunctionSnapshot>> function_candidates_at(Address address) const {
        static_cast<void>(address);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot enumerate entry candidates"));
    }

    /// Returns every active function candidate whose indexed body contains an address.
    /// @param address Address whose overlapping function bodies are requested.
    /// @return Up to 4,096 candidates in stable entry/entity order, or a storage/resource diagnostic.
    [[nodiscard]] virtual Result<std::vector<FunctionSnapshot>>
    function_candidates_containing(Address address) const {
        static_cast<void>(address);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot enumerate body candidates"));
    }

    /// Resolves containing functions for a bounded address batch in one provider operation.
    /// @param addresses Requested addresses, all in one address space, with at most 512 values.
    /// @return Stable address-indexed matches; implementations should use a set-oriented indexed query.
    [[nodiscard]] virtual Result<std::vector<ProjectModelFunctionContainmentMatch>>
    function_candidates_containing_batch(std::span<const Address> addresses) const {
        if (addresses.size() > maximum_listing_query_page_size)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function containment batch exceeds the 512-address limit"));
        return std::unexpected(
            Error::make(DiagnosticCode::unsupported,
            "This project query provider cannot resolve function ownership for a bounded address batch"));
    }

    /// Returns a compact owner-presence flag for each address in a bounded Listing page.
    /// @param addresses Addresses whose current function-body ownership is queried.
    /// @return One byte per input address (`1` if any current body owns it), or a bounded-query diagnostic.
    /// @remarks Providers should answer this with an indexed existence query and avoid decoding full function rows.
    [[nodiscard]] virtual Result<std::vector<std::uint8_t>>
    function_owner_flags_batch(std::span<const Address> addresses) const {
        if (addresses.size() > maximum_listing_query_page_size)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function-owner flag lookup exceeds the 512-address limit"));
        auto matches = function_candidates_containing_batch(addresses);
        if (!matches)
            return std::unexpected(matches.error());
        std::vector<std::uint8_t> flags(addresses.size(), 0U);
        for (const auto& match : *matches) {
            if (match.address_index >= flags.size())
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "Function-owner batch returned an invalid address index"));
            flags[match.address_index] = 1U;
        }
        return flags;
    }

    /// Returns addresses owned by at least one non-undefined function body.
    /// @param addresses Addresses whose concrete function ownership is queried in one bounded Listing page.
    /// @return One byte per input (`1` if any non-undefined function owns it); unsupported providers fail closed
    ///         through the generic owner-presence query, which conservatively treats every owner as concrete.
    /// @remarks Persistent providers should answer with an indexed range query and the current function's
    ///          `is_undefined` projection flag, without decoding function events.
    [[nodiscard]] virtual Result<std::vector<std::uint8_t>>
    function_non_undefined_owner_flags_batch(std::span<const Address> addresses) const {
        return function_owner_flags_batch(addresses);
    }

    /// Returns one compact flag per exact function entry without hydrating function snapshots.
    /// @param addresses Entry addresses to check; duplicates preserve their input positions.
    /// @return One byte per address (`1` when at least one current function starts there), or a bounded-query error.
    /// @remarks Persistent providers should use the indexed current-entry projection rather than the event log.
    [[nodiscard]] virtual Result<std::vector<std::uint8_t>>
    function_entry_flags_batch(std::span<const Address> addresses) const {
        if (addresses.size() > maximum_function_entry_flags_batch_size)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function-entry flag lookup exceeds the 512-address limit"));
        std::vector<std::uint8_t> flags(addresses.size(), 0U);
        for (std::size_t index{}; index < addresses.size(); ++index) {
            auto candidates = function_candidates_at(addresses[index]);
            if (!candidates)
                return std::unexpected(candidates.error());
            flags[index] = candidates->empty() ? 0U : 1U;
        }
        return flags;
    }

    /// Returns one deterministic function selection at an entry address; paged enumeration preserves distinct
    /// candidates.
    /// @param address Entry address of the function to retrieve.
    [[nodiscard]] virtual std::optional<FunctionSnapshot> function_at(Address address) const = 0;

    /// Resolves exact-entry prototype facts for a bounded, single-address-space set in one query.
    /// @param addresses Function entries to resolve; repeated offsets are collapsed.
    /// @return Existing functions in ascending entry order, or a bounded-query diagnostic.
    [[nodiscard]] virtual Result<std::vector<FunctionPrototypeMetadata>>
    function_prototypes_at(std::span<const Address> addresses) const {
        if (addresses.size() > maximum_function_prototype_lookup_batch_size)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function prototype lookup exceeds its 64-entry limit"));
        if (!addresses.empty() &&
            std::ranges::any_of(addresses, [&](const Address& address) {
                return address.space != addresses.front().space;
            }))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function prototype lookup requires one address space"));

        std::vector<Address> unique_addresses;
        unique_addresses.reserve(addresses.size());
        for (const Address& address : addresses)
            if (std::ranges::find(unique_addresses, address) == unique_addresses.end())
                unique_addresses.push_back(address);
        std::ranges::sort(unique_addresses, {}, &Address::offset);

        std::vector<FunctionPrototypeMetadata> result;
        result.reserve(unique_addresses.size());
        for (const Address& address : unique_addresses) {
            const auto function = function_at(address);
            if (!function)
                continue;
            result.push_back(FunctionPrototypeMetadata{function->key.entity, function->key.entry, function->name,
                                                       function->namespace_name, function->external,
                                                       function->no_return, function->signature,
                                                       function->thunk_target, function->namespace_id});
        }
        return result;
    }

    /// Returns one current function snapshot by its stable project entity identity.
    /// @param entity_id Stable function entity ID stored by durable runtime tasks and dependency edges.
    /// @return The current snapshot or an error when the query provider cannot resolve it by identity.
    [[nodiscard]] virtual Result<std::optional<FunctionSnapshot>> function_by_identity(std::string_view entity_id) const {
        static_cast<void>(entity_id);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot resolve functions by identity"));
    }

    /// Resolves a bounded set of full function snapshots with one set-oriented identity query.
    /// @param entity_ids Stable function identities selected from one generated-file layout.
    /// @return Existing functions in deterministic identity order, or a storage diagnostic.
    [[nodiscard]] virtual Result<std::vector<FunctionSnapshot>>
    function_snapshots_by_identity(std::span<const std::string> entity_ids) const {
        if (entity_ids.size() > maximum_function_snapshot_identity_batch_size)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function snapshot request exceeds its 64-identity limit"));
        std::unordered_set<std::string> seen;
        seen.reserve(entity_ids.size());
        std::vector<FunctionSnapshot> result;
        result.reserve(entity_ids.size());
        for (const auto& entity_id : entity_ids) {
            if (entity_id.empty())
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Function snapshot request contains an empty identity"));
            if (!seen.insert(entity_id).second)
                continue;
            const auto function = function_by_identity(entity_id);
            if (!function)
                return std::unexpected(function.error());
            if (function->has_value())
                result.push_back(std::move(**function));
        }
        std::ranges::sort(result, {}, [](const auto& function) { return function.key.entity.value(); });
        return result;
    }

    /// Resolves a bounded set of exact function names using one set-oriented indexed query.
    /// @param names Distinct or repeated case-sensitive names extracted from one function's import call sites.
    /// @return Matching current snapshots in stable name/identity order, or a bounded-query diagnostic.
    [[nodiscard]] virtual Result<std::vector<FunctionSnapshot>>
    function_snapshots_by_name(std::span<const std::string> names) const {
        if (names.size() > maximum_function_name_lookup_batch_size)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function name lookup exceeds its 64-name limit"));
        static_cast<void>(names);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot batch exact function names"));
    }

    /// Resolves a bounded set of function identities into navigation metadata without retaining function bodies.
    /// @param entity_ids Stable identities selected by a bounded caller page; repeated identities are collapsed.
    /// @return Existing functions in stable identity order, or an argument/storage diagnostic.
    [[nodiscard]] virtual Result<std::vector<FunctionIdentityMetadata>>
    function_metadata_by_identity(std::span<const std::string> entity_ids) const {
        if (entity_ids.size() > maximum_function_identity_metadata_batch_size)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function metadata request exceeds its 500-identity limit"));
        std::unordered_set<std::string> seen;
        seen.reserve(entity_ids.size());
        std::vector<FunctionIdentityMetadata> result;
        result.reserve(entity_ids.size());
        for (const auto& entity_id : entity_ids) {
            if (entity_id.empty())
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Function metadata request contains an empty identity"));
            if (!seen.insert(entity_id).second)
                continue;
            const auto function = function_by_identity(entity_id);
            if (!function)
                return std::unexpected(function.error());
            if (function->has_value())
                result.push_back(FunctionIdentityMetadata{function->value().key.entity, function->value().name,
                                                          function->value().key.entry, function->value().external,
                                                          function->value().namespace_name,
                                                          function->value().namespace_id});
        }
        std::ranges::sort(result, {}, [](const auto& metadata) { return metadata.identity.value(); });
        return result;
    }

    /// Returns the function containing an address, if known.
    /// @param address Address to locate inside a function body.
    [[nodiscard]] virtual std::optional<FunctionSnapshot> function_containing(Address address) const = 0;

    /// Returns all current functions in deterministic entry order.
    [[nodiscard]] virtual std::vector<FunctionSnapshot> functions() const = 0;

    /// Returns all current instructions in ascending address order, with deterministic identity ordering for ties.
    /// Implementations must preserve this order so consumers can merge the result with other indexed streams without
    /// project-wide validation or sorting.
    [[nodiscard]] virtual std::vector<Instruction> instructions() const = 0;

    /// Returns matching instructions in address order without copying unrelated project instructions.
    /// It returns one copied instruction per projected address contained by the normalized ranges.
    /// @param ranges Address ranges that bound the operation.
    [[nodiscard]] virtual std::vector<Instruction> instructions_in(const AddressRangeSet& ranges) const = 0;

    /// Returns all current data objects.
    [[nodiscard]] virtual std::vector<DataObject> data_objects() const = 0;

    /// Resolves selected data-object roots whose starts occur on one bounded Listing page.
    /// @param addresses Distinct or repeated canonical addresses from one image and address-space page.
    /// @param include_untyped Whether roots without a present type fact should also be returned.
    /// @return Unique selected data objects at requested root addresses, or a storage diagnostic.
    /// @note The address batch is capped at `maximum_listing_query_page_size`; file-backed implementations use the
    /// `data_objects_by_range` index so lookup cost depends on the requested addresses and returned roots.
    [[nodiscard]] virtual Result<std::vector<DataObject>>
    data_objects_starting_at(std::span<const Address> addresses, bool include_untyped = false) const {
        static_cast<void>(addresses);
        static_cast<void>(include_untyped);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve data-object roots by a bounded address batch"));
    }

    /// Reads one keyset page of selected DataObject roots starting in an inclusive address range.
    /// @param range Inclusive single-address-space interval to query.
    /// @param after_start Exclusive root-address cursor; absent to start at the beginning of the range.
    /// @param limit Maximum distinct roots returned, capped at the shared project-model page limit.
    /// @return Selected roots ordered by address and a bounded continuation cursor.
    /// @note File-backed providers seek through the selected-data start index and hydrate only the returned roots.
    [[nodiscard]] virtual Result<ProjectModelDataObjectRangePage>
    data_objects_in_range_page(AddressRange range, std::optional<Address> after_start, std::size_t limit) const {
        static_cast<void>(range);
        static_cast<void>(after_start);
        static_cast<void>(limit);
        return std::unexpected(core::Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot page selected data-object roots by address range"));
    }

    /// Resolves selected data objects covering any address in one bounded page.
    /// @param addresses Distinct or repeated canonical addresses from one image and address-space page.
    /// @return Unique selected objects whose inclusive ranges contain requested addresses.
    /// @note File-backed implementations seek to each predecessor through the selected start index; work is bounded
    /// by the address page and returned roots, without enumerating unrelated data objects.
    [[nodiscard]] virtual Result<std::vector<DataObject>>
    data_objects_covering_addresses(std::span<const Address> addresses) const {
        static_cast<void>(addresses);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve covering data objects by a bounded address batch"));
    }

    /// Resolves the nearest selected data-object root before a Listing page boundary when it covers that address.
    /// @param address First mapped Listing address in the bounded page.
    /// @return The preceding selected object covering the boundary, or no value when no such object exists.
    [[nodiscard]] virtual Result<std::optional<DataObject>> data_object_covering_before(Address address) const {
        static_cast<void>(address);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve the preceding data-object range at a Listing boundary"));
    }

    /// Reads one keyset page of data objects owned by a producer.
    /// @param provenance Exact provenance token stored on the current data-object snapshots.
    /// @param after_entity_id Exclusive lexicographic cursor; empty starts at the first identity.
    /// @param limit Maximum rows returned, capped at `maximum_project_model_enumeration_page_size`.
    /// @return Current producer-owned rows in entity-ID order, or a storage/argument diagnostic.
    /// @note File-backed implementations use `(provenance,entity_id)` and do not scan unrelated data objects.
    [[nodiscard]] virtual Result<std::vector<DataObject>>
    data_objects_by_provenance_page(std::string_view provenance, std::string_view after_entity_id,
                                    std::size_t limit) const {
        static_cast<void>(provenance);
        static_cast<void>(after_entity_id);
        static_cast<void>(limit);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot page data objects by provenance"));
    }

    /// Reads one keyset page of current data objects whose provenance begins with a producer-owned prefix.
    /// @param provenance_prefix Prefix stored on current data-object snapshots.
    /// @param after_provenance Exclusive first cursor component; empty starts at the prefix lower bound.
    /// @param after_entity_id Exclusive second cursor component within `after_provenance`.
    /// @param limit Maximum rows returned, capped at `maximum_project_model_enumeration_page_size`.
    /// @return Current matching rows ordered by `(provenance,entity_id)`, or a storage/argument diagnostic.
    /// @note File-backed implementations seek through `(provenance,entity_id)` and avoid sorting unrelated objects.
    [[nodiscard]] virtual Result<std::vector<DataObject>>
    data_objects_with_provenance_prefix_page(std::string_view provenance_prefix,
                                             std::string_view after_provenance,
                                             std::string_view after_entity_id, std::size_t limit) const {
        static_cast<void>(provenance_prefix);
        static_cast<void>(after_provenance);
        static_cast<void>(after_entity_id);
        static_cast<void>(limit);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot page data objects by provenance prefix"));
    }

    /// Returns references originating at an address.
    /// @param address Source address whose outgoing references are requested.
    /// @return Owned rows in deterministic projection insertion order.
    [[nodiscard]] virtual std::vector<Reference> references_from(Address address) const = 0;

    /// Returns references targeting an address.
    /// @param address Exact target address whose incoming references are requested.
    /// @return Owned rows in deterministic projection insertion order.
    [[nodiscard]] virtual std::vector<Reference> references_to(Address address) const = 0;

    /// Returns the number of outgoing references without copying their rows.
    /// @param address Exact source address whose outgoing reference count is requested.
    /// @return Number of indexed rows at the source address.
    [[nodiscard]] virtual std::size_t reference_count_from(Address address) const = 0;

    /// Returns the number of incoming references without copying their rows.
    /// @param address Exact destination address whose incoming reference count is requested.
    /// @return Number of indexed rows at the destination address.
    [[nodiscard]] virtual std::size_t reference_count_to(Address address) const = 0;

    /// Returns one bounded page from the outgoing reference index.
    /// @param address Exact source address whose outgoing references are requested.
    /// @param offset Zero-based row offset in deterministic projection insertion order.
    /// @param limit Maximum number of references copied into the page.
    /// @return Total row count and the requested bounded source-indexed copies.
    [[nodiscard]] virtual ReferencePage references_from_page(Address address, std::size_t offset,
                                                              std::size_t limit) const = 0;

    /// Returns one bounded page from the incoming reference index.
    /// @param address Exact destination address whose incoming references are requested.
    /// @param offset Zero-based row offset in deterministic projection insertion order.
    /// @param limit Maximum number of references copied into the page.
    /// @return Total row count and the requested bounded target-indexed copies.
    [[nodiscard]] virtual ReferencePage references_to_page(Address address, std::size_t offset,
                                                            std::size_t limit) const = 0;

    /// Reads a checked source-indexed reference page without hiding SQLite or projection failures.
    /// @param address Exact source address whose outgoing references are requested.
    /// @param offset Zero-based page offset in deterministic event order.
    /// @param limit Maximum number of references copied into the page.
    /// @return Stable total and bounded page, or the underlying storage or validation error.
    [[nodiscard]] virtual Result<ReferencePage> references_from_page_checked(Address address, std::size_t offset,
                                                                             std::size_t limit) const = 0;

    /// Reads one bounded keyset page of references whose source addresses fall inside an inclusive image range.
    /// @param range Inclusive source-address interval, normally one initialized data-section extent.
    /// @param after Optional cursor returned by the preceding page; empty starts at the first indexed row.
    /// @param limit Maximum number of reference rows copied into the page.
    /// @return Bounded rows and the next cursor, or the underlying query or validation error.
    [[nodiscard]] virtual Result<ReferenceRangePage>
    references_from_range_page_checked(AddressRange range, std::optional<ReferenceRangeCursor> after,
                                       std::size_t limit) const {
        static_cast<void>(range);
        static_cast<void>(after);
        static_cast<void>(limit);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot read references from an address range"));
    }

    /// Reads a checked destination-indexed reference page without hiding SQLite or projection failures.
    /// @param address Exact target address whose incoming references are requested.
    /// @param offset Zero-based page offset in deterministic event order.
    /// @param limit Maximum number of references copied into the page.
    /// @return Stable total and bounded page, or the underlying storage or validation error.
    [[nodiscard]] virtual Result<ReferencePage> references_to_page_checked(Address address, std::size_t offset,
                                                                           std::size_t limit) const = 0;

    /// Reads one incoming-reference page for each target through a single indexed batch query.
    /// @param addresses Target addresses in the exact output order; duplicate addresses are permitted.
    /// @param offset Zero-based page offset shared by every target.
    /// @param limit Maximum number of references copied for each target, capped at 64.
    /// @return Aligned pages with stable totals, or the storage, argument, or decoding error.
    [[nodiscard]] virtual Result<std::vector<ReferencePage>>
    references_to_pages(std::span<const Address> addresses, std::size_t offset, std::size_t limit) const = 0;

    /// Reads one outgoing-reference page for each source through a single indexed batch query.
    /// @param addresses Source addresses in the exact output order; duplicate addresses are permitted.
    /// @param offset Zero-based page offset shared by every source.
    /// @param limit Maximum number of references copied for each source, capped at 64.
    /// @return Aligned pages with stable totals, or the storage, argument, or decoding error.
    [[nodiscard]] virtual Result<std::vector<ReferencePage>>
    references_from_pages(std::span<const Address> addresses, std::size_t offset, std::size_t limit) const = 0;

    /// Reads only references that have a control-flow destination for a batch of target addresses.
    /// This bounded query supports Listing arrows and must exclude data references before ranking/counting rows.
    /// @param addresses Target addresses in the exact output order; duplicate addresses are permitted.
    /// @param offset Zero-based page offset shared by every target.
    /// @param limit Maximum references copied for each target, capped at 64.
    /// @return Aligned control-flow pages with exact per-target totals, or the storage, argument, or decoding error.
    [[nodiscard]] virtual Result<std::vector<ReferencePage>>
    control_flow_references_to_pages(std::span<const Address> addresses, std::size_t offset,
                                     std::size_t limit) const = 0;

    /// Reads only references that have a control-flow destination for a batch of source addresses.
    /// This bounded query supports Listing arrows and must exclude data references before ranking/counting rows.
    /// @param addresses Source addresses in the exact output order; duplicate addresses are permitted.
    /// @param offset Zero-based page offset shared by every source.
    /// @param limit Maximum references copied for each source, capped at 64.
    /// @return Aligned control-flow pages with exact per-source totals, or the storage, argument, or decoding error.
    [[nodiscard]] virtual Result<std::vector<ReferencePage>>
    control_flow_references_from_pages(std::span<const Address> addresses, std::size_t offset,
                                       std::size_t limit) const = 0;

    /// Reads every source reference with storage failures exposed to the caller.
    /// @param address Exact source address whose complete outgoing set is requested.
    /// @return Owned rows in deterministic event order, or the underlying storage or row-decoding error.
    [[nodiscard]] virtual Result<std::vector<Reference>> references_from_checked(Address address) const = 0;

    /// Counts outgoing references through SQLite without copying their payloads.
    /// @param address Exact source address whose outgoing row count is requested.
    /// @return Number of active references, or the underlying storage error.
    [[nodiscard]] virtual Result<std::size_t> reference_count_from_checked(Address address) const = 0;

    /// Counts incoming references through SQLite without copying their payloads.
    /// @param address Exact destination address whose incoming row count is requested.
    /// @return Number of active references, or the underlying storage error.
    [[nodiscard]] virtual Result<std::size_t> reference_count_to_checked(Address address) const = 0;

    /// Returns current symbols.
    [[nodiscard]] virtual std::vector<Symbol> symbols() const = 0;

    /// Reads one keyset page of current symbol identities with a producer-owned prefix.
    /// @param id_prefix Exact prefix identifying the producer's symbol IDs.
    /// @param after_entity_id Exclusive lexicographic cursor; empty starts at the first matching identity.
    /// @param limit Maximum identities returned, capped at `maximum_project_model_enumeration_page_size`.
    /// @return Current matching identities in lexicographic order, or a storage/argument diagnostic.
    /// @note File-backed implementations range-scan the symbol primary key and return only the requested page.
    [[nodiscard]] virtual Result<std::vector<std::string>>
    symbol_ids_with_prefix_page(std::string_view id_prefix, std::string_view after_entity_id,
                                std::size_t limit) const {
        static_cast<void>(id_prefix);
        static_cast<void>(after_entity_id);
        static_cast<void>(limit);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot page symbol identities by prefix"));
    }

    /// Resolves one symbol by stable identity without requiring callers to enumerate the project symbol catalog.
    /// @param id Stable symbol entity identity carried by a reference or mutation.
    /// @return The current symbol row, or no value when the identity is absent.
    [[nodiscard]] virtual std::optional<Symbol> symbol_by_identity(std::string_view id) const {
        const auto current = symbols();
        const auto found = std::ranges::find(current, id, [](const auto& symbol) { return symbol.id.value(); });
        return found == current.end() ? std::nullopt : std::optional<Symbol>{*found};
    }

    /// Reads current symbol snapshots for a bounded set of identities through the provider's identity index.
    /// @param symbol_ids Stable identities selected from one generated file's membership.
    /// @return Existing current symbols in first-input order, omitting removed identities.
    [[nodiscard]] virtual Result<std::vector<Symbol>>
    symbols_by_identity_checked(std::span<const std::string> symbol_ids) const {
        static_cast<void>(symbol_ids);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve a bounded batch of symbol snapshots"));
    }

    /// Reads display names for a bounded set of symbol IDs through the indexed symbol projection.
    /// @param symbol_ids IDs owned by one generated file; providers must avoid enumerating unrelated symbols.
    /// @return Existing IDs and names in first-input order, or an argument/storage diagnostic.
    [[nodiscard]] virtual Result<std::vector<ProjectModelSymbolName>>
    symbol_names_checked(std::span<const std::string> symbol_ids) const {
        static_cast<void>(symbol_ids);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve a bounded batch of symbol display names"));
    }

    /// Resolves the current address-backed data symbols that collide with a set of source-safe global names.
    /// @param candidates Unique source-name bases, exact legacy spellings, and namespaces selected by one commit chunk.
    /// @return Only matching current symbol rows from indexed collision/name lookups, or a storage/argument error.
    [[nodiscard]] virtual Result<std::vector<ProjectModelSymbolCollisionMember>>
    symbol_collision_members_checked(std::span<const ProjectModelSymbolCollisionCandidate> candidates) const {
        static_cast<void>(candidates);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported, "This project query provider cannot resolve indexed symbol collision groups"));
    }

    /// Resolves current owners for a bounded set of exact candidate names.
    /// @param names Exact names and namespaces that a collision assignment may use.
    /// @return Existing current name owners in deterministic order, or a storage/argument error.
    [[nodiscard]] virtual Result<std::vector<ProjectModelSymbolNameOwner>>
    symbol_name_owners_checked(std::span<const ProjectModelSymbolNameOwnerCandidate> names) const {
        static_cast<void>(names);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported, "This project query provider cannot check indexed symbol-name owners"));
    }

    /// Resolves current function, type, and address-backed global owners for exact names in stable namespace scopes.
    /// @param names Names whose owners are needed by one bounded entity-creation commit.
    /// @return Only current matching owners in deterministic scope/name/family/identity order.
    [[nodiscard]] virtual Result<std::vector<ProjectModelEntityNameOwner>>
    project_entity_name_owners_checked(std::span<const ProjectModelEntityNameOwnerCandidate> names) const {
        static_cast<void>(names);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported, "This project query provider cannot resolve scoped entity-name owners"));
    }

    /// Returns current mapped memory regions.
    [[nodiscard]] virtual std::vector<MemoryRegion> memory_regions() const = 0;

    /// Returns the unique mapped memory region containing an address through its persistent address index.
    /// @param address Address selected by one bounded memory read.
    /// @return The containing region, no value when unmapped, or an integrity/query diagnostic.
    [[nodiscard]] virtual Result<std::optional<MemoryRegion>> memory_region_at(Address address) const {
        static_cast<void>(address);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported, "This project query provider cannot resolve mapped memory by address"));
    }

    /// Returns mapped regions intersecting one bounded address interval through the persistent region index.
    /// @param range Inclusive address range used by one Listing scope or memory read batch.
    /// @param limit Maximum number of intersecting regions to return, capped at 512.
    /// @return Matching regions in address order, or a validation/storage diagnostic when the range is too broad.
    [[nodiscard]] virtual Result<std::vector<MemoryRegion>>
    memory_regions_in_range(AddressRange range, std::size_t limit = 512U) const {
        static_cast<void>(range);
        static_cast<void>(limit);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported, "This project query provider cannot resolve memory regions by range"));
    }

    /// Returns all current canonical data-type descriptors in stable ID order.
    [[nodiscard]] virtual std::vector<DataTypeDescriptor> data_types() const = 0;

    /// Resolves the current display path for one stable namespace identity through the namespace primary key.
    [[nodiscard]] virtual Result<std::optional<std::string>>
    namespace_path_by_id_checked(const NamespaceId& namespace_id) const {
        static_cast<void>(namespace_id);
        return std::optional<std::string>{};
    }

    /// Resolves one exact current spelling to its stable namespace identity through the unique path index.
    [[nodiscard]] virtual Result<std::optional<NamespaceId>>
    namespace_id_by_current_path_checked(std::string_view current_path) const {
        static_cast<void>(current_path);
        return std::optional<NamespaceId>{};
    }

    /// Resolves IDs for one exact current path and its bounded descendants through the current-path index.
    [[nodiscard]] virtual Result<std::vector<NamespaceId>>
    namespace_ids_in_current_subtree_checked(std::string_view current_path, std::size_t limit = 4096U) const {
        static_cast<void>(current_path);
        static_cast<void>(limit);
        return std::vector<NamespaceId>{};
    }

    /// Resolves a bounded set of stable namespace identities without scanning the project-wide namespace catalog.
    [[nodiscard]] virtual Result<std::vector<NamespacePathMapping>>
    namespace_paths_by_identity_checked(std::span<const NamespaceId> namespace_ids) const {
        static_cast<void>(namespace_ids);
        return std::vector<NamespacePathMapping>{};
    }

    /// Resolves a bounded set of exact current paths through the namespace catalog's unique path index.
    [[nodiscard]] virtual Result<std::vector<NamespacePathMapping>>
    namespace_ids_by_current_paths_checked(std::span<const std::string> current_paths) const {
        static_cast<void>(current_paths);
        return std::vector<NamespacePathMapping>{};
    }

    /// Resolves a bounded set of source-safe namespace spellings through the namespace projection's indexed alias key.
    [[nodiscard]] virtual Result<std::vector<NamespacePathMapping>>
    namespace_ids_by_source_paths_checked(std::span<const std::string> source_paths) const {
        static_cast<void>(source_paths);
        return std::vector<NamespacePathMapping>{};
    }

    /// Returns one canonical data type by stable identity, if it exists.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] virtual std::optional<DataTypeDescriptor> data_type(std::string_view id) const = 0;

    /// Reads a bounded set of canonical data-type descriptors through the current identity index.
    /// @param type_ids Distinct or repeated stable type identities needed by one bounded source operation.
    /// @return Existing descriptors in input order, omitting identities that are not present.
    [[nodiscard]] virtual Result<std::vector<DataTypeDescriptor>>
    data_types_by_identity_checked(std::span<const std::string> type_ids) const {
        static_cast<void>(type_ids);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve a bounded batch of data-type descriptors"));
    }

    /// Reads declared sizes for a bounded set of current canonical type identities.
    /// @param type_ids Distinct or repeated type IDs whose scalar sizes are needed by an interactive provider.
    /// @return Existing type sizes in input order, omitting identities that are not present.
    [[nodiscard]] virtual Result<std::vector<ProjectModelDataTypeSize>>
    data_type_sizes_checked(std::span<const std::string> type_ids) const {
        static_cast<void>(type_ids);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve a bounded batch of data-type sizes"));
    }

    /// Reads names and kinds for a bounded set of current canonical type identities without hydrating full events.
    /// @param type_ids Distinct or repeated type IDs whose names are needed for a generated file's member list.
    /// @return Existing type names in input order, omitting identities that are not present.
    [[nodiscard]] virtual Result<std::vector<ProjectModelDataTypeName>>
    data_type_names_checked(std::span<const std::string> type_ids) const {
        static_cast<void>(type_ids);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve a bounded batch of data-type names"));
    }

    /// Reads one bounded keyset page of current type/function signature references to a canonical type.
    /// @param type_id Referenced canonical type identity.
    /// @param owner_kind Owner family, `type` or `function`.
    /// @param after_owner_id Exclusive stable identity cursor.
    /// @param limit Maximum selected page plus optional look-ahead row, capped at 1,001.
    /// @return Current owners ordered by identity, or an argument/storage diagnostic.
    [[nodiscard]] virtual Result<std::vector<ProjectModelTypeReferenceOwner>>
    type_reference_owners_checked(std::string_view type_id, std::string_view owner_kind,
                                  std::string_view after_owner_id, std::size_t limit) const {
        static_cast<void>(type_id);
        static_cast<void>(owner_kind);
        static_cast<void>(after_owner_id);
        static_cast<void>(limit);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported, "This project query provider cannot read indexed type references"));
    }

    /// Resolves a bounded set of exact type names without hydrating one event per name.
    /// @param names Source name and namespace pairs selected by one generated header.
    /// @return Existing current owners in deterministic input order, or a storage/argument diagnostic.
    [[nodiscard]] virtual Result<std::vector<ProjectModelDataTypeNameOwner>>
    data_type_name_owners_checked(std::span<const ProjectModelDataTypeNameOwnerCandidate> names) const {
        static_cast<void>(names);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported, "This project query provider cannot batch exact type-name owners"));
    }

    /// Returns one type whose exact canonical name and namespace match the supplied source spelling.
    /// @param name_space Exact namespace, empty for a project-global type.
    /// @param name Exact unqualified type name.
    /// @return The matching descriptor, or no value when the name is absent or ambiguous to the provider.
    [[nodiscard]] virtual Result<std::optional<DataTypeDescriptor>>
    data_type_by_name(std::string_view name_space, std::string_view name) const {
        static_cast<void>(name_space);
        static_cast<void>(name);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve a data type by exact canonical name"));
    }

    /// Returns one canonical data type when its exact unqualified name is unique across all namespaces.
    /// @param name Exact unqualified source type name.
    /// @return The unique descriptor, or no value when absent or ambiguous to the provider.
    [[nodiscard]] virtual Result<std::optional<DataTypeDescriptor>>
    data_type_by_unqualified_name(std::string_view name) const {
        static_cast<void>(name);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot resolve a unique unqualified data-type name"));
    }

    /// Returns the largest current declared type size through a provider-side aggregate/index query.
    /// @return Maximum type size, or one when the catalog is empty.
    [[nodiscard]] virtual Result<std::uint64_t> maximum_data_type_size_checked() const {
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot read the indexed maximum data type size"));
    }

    /// Resolves one managed generated-source file through its indexed stable identity.
    /// Expected work is one file-index lookup plus hydration of only that file's bounded member list.
    [[nodiscard]] virtual Result<std::optional<GeneratedSourceFile>>
    generated_source_file(std::string_view id) const {
        static_cast<void>(id);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot resolve generated-source files"));
    }

    /// Resolves a bounded set of managed generated-source files and their indexed members in set-oriented batches.
    /// Expected work is one file-index range query, one event-store batch, and one member-index query for at most
    /// `maximum_generated_source_file_identity_batch_size` selected files; no unrelated file is hydrated.
    [[nodiscard]] virtual Result<std::vector<GeneratedSourceFile>>
    generated_source_files_by_identity(std::span<const std::string> ids) const {
        if (ids.size() > maximum_generated_source_file_identity_batch_size)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Generated-source file batch exceeds the 250-file limit"));
        std::vector<GeneratedSourceFile> files;
        files.reserve(ids.size());
        for (const auto& id : ids) {
            const auto file = generated_source_file(id);
            if (!file)
                return std::unexpected(file.error());
            if (file->has_value())
                files.push_back(file->value());
        }
        return files;
    }

    /// Resolves one managed generated-source file by its exact normalized project-relative path.
    /// Expected work is one unique path-index lookup plus hydration of only the selected file.
    [[nodiscard]] virtual Result<std::optional<GeneratedSourceFile>>
    generated_source_file_by_path(std::string_view relative_path) const {
        static_cast<void>(relative_path);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot resolve generated-source paths"));
    }

    /// Resolves bounded generated-file identity summaries through exact path indexes without hydrating memberships.
    /// Providers with an indexed batch path should override this compatibility implementation.
    [[nodiscard]] virtual Result<std::vector<GeneratedSourceFileSummary>>
    generated_source_file_summaries_by_path(std::span<const std::string> relative_paths) const {
        if (relative_paths.size() > maximum_generated_source_file_path_lookup_count)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Generated-source path batch exceeds the 250-path limit"));
        std::set<std::string, std::less<>> unique_paths;
        std::vector<GeneratedSourceFileSummary> summaries;
        summaries.reserve(relative_paths.size());
        for (const auto& relative_path : relative_paths) {
            if (relative_path.empty() || relative_path.size() > 4096U || !unique_paths.emplace(relative_path).second)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Generated-source path batch contains an invalid or duplicate path"));
            const auto file = generated_source_file_by_path(relative_path);
            if (!file)
                return std::unexpected(file.error());
            if (file->has_value())
                summaries.push_back({file->value().id, file->value().relative_path, file->value().kind,
                                     file->value().group_by_namespace});
        }
        return summaries;
    }

    /// Resolves the file owning one exact entity role through the unique reverse-membership index.
    /// Expected work is one `(entity kind, entity ID, role)` index seek plus one file hydration.
    [[nodiscard]] virtual Result<std::optional<GeneratedSourceFile>>
    generated_source_file_for_member(GeneratedSourceEntityKind entity_kind, std::string_view entity_id,
                                     GeneratedSourceEntityRole role) const {
        static_cast<void>(entity_kind);
        static_cast<void>(entity_id);
        static_cast<void>(role);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot resolve generated-source ownership"));
    }

    /// Resolves a bounded set of exact entity roles through one set-oriented reverse-membership lookup.
    /// Expected work is one indexed query over at most 250 requested owner keys; it does not hydrate file contents.
    [[nodiscard]] virtual Result<std::vector<GeneratedSourceMemberOwner>>
    generated_source_member_owners(std::span<const GeneratedSourceFileMember> members) const {
        if (members.size() > maximum_generated_source_member_owner_batch_size)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Generated-source owner batch exceeds the 250-member limit"));
        std::vector<GeneratedSourceMemberOwner> owners;
        owners.reserve(members.size());
        for (const auto& member : members) {
            const auto file = generated_source_file_for_member(member.entity_kind, member.entity_id, member.role);
            if (!file)
                return std::unexpected(file.error());
            if (file->has_value())
                owners.push_back({member, file->value().id, file->value().relative_path});
        }
        return owners;
    }

    /// Returns a cursor page of generated files for a search picker.
    /// Expected work is one path-index range seek and at most `limit + 1` summary rows.
    [[nodiscard]] virtual Result<GeneratedSourceFilePage>
    generated_source_file_page(const GeneratedSourceFilePageRequest& request) const {
        static_cast<void>(request);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "This project query provider cannot page generated-source files"));
    }

};

/// Reads a complete but explicitly bounded memory-region catalog from a pinned project query.
///
/// This helper is for background analysis and other callers that genuinely need a complete region catalog. It pages
/// SQLite in 512-row chunks and caps the catalog at 65,535 rows and 32 MiB of accounted row payload. The provider may
/// retain one bounded copy and return another to its caller; callers should release the returned value promptly. It
/// must not be used to build an interactive request response when a point/range query would suffice.
/// Exact duplicate mappings from different import/load producers collapse to one region when they reference the same
/// backing bytes and have the same address, permissions, and other mapping facts. Their header flags are merged. A
/// partial overlap or a same-range mapping with different bytes remains visible so callers can reject the conflict.
/// @param query Revision-pinned project model provider.
/// @return The complete stable catalog, or a bounded resource/query diagnostic.
[[nodiscard]] inline Result<std::vector<MemoryRegion>>
read_project_memory_region_catalog(const IProjectQuery& query) {
    constexpr auto page_size = maximum_project_model_enumeration_page_size;
    const ProjectModelEnumeration enumeration{ProjectModelEnumerationKind::memory_regions};
    auto first_page = query.project_model_enumeration_page(enumeration, 0U, page_size);
    if (!first_page)
        return std::unexpected(first_page.error());
    if (const auto valid = validate_project_model_enumeration_page(
            *first_page, ProjectModelEnumerationKind::memory_regions, 0U, page_size);
        !valid)
        return std::unexpected(valid.error());
    if (first_page->total_count > maximum_project_memory_region_catalog_count)
        return std::unexpected(Error::make(
            DiagnosticCode::resource_unavailable,
            "Project memory-region catalog exceeds the bounded analysis limit"));

    std::vector<MemoryRegion> regions;
    regions.reserve(first_page->total_count);
    std::size_t accounted_payload_bytes{};
    const auto append_page = [&](const ProjectModelEnumerationPage& page) -> Result<void> {
        const auto* rows = std::get_if<std::vector<MemoryRegion>>(&page.rows);
        if (rows == nullptr)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Memory-region enumeration returned a different row family"));
        for (const auto& region : *rows) {
            constexpr auto fixed_payload = sizeof(MemoryRegion);
            const std::array<std::size_t, 6U> string_lengths{
                region.id.value().size(), region.range.start.space.name().size(), region.name.size(),
                region.provenance.size(), region.content_object_id.size(), region.content_object_namespace.size()};
            std::size_t row_bytes = fixed_payload;
            for (const auto length : string_lengths) {
                if (length > maximum_project_memory_region_catalog_payload_bytes - row_bytes)
                    return std::unexpected(Error::make(
                        DiagnosticCode::resource_unavailable,
                        "One memory-region descriptor exceeds the bounded catalog payload"));
                row_bytes += length;
            }
            if (row_bytes > maximum_project_memory_region_catalog_payload_bytes - accounted_payload_bytes)
                return std::unexpected(Error::make(
                    DiagnosticCode::resource_unavailable,
                    "Project memory-region catalog exceeds the bounded analysis payload"));
            accounted_payload_bytes += row_bytes;
        }
        regions.insert(regions.end(), rows->begin(), rows->end());
        return {};
    };
    if (const auto appended = append_page(*first_page); !appended)
        return std::unexpected(appended.error());

    const auto* first_rows = std::get_if<std::vector<MemoryRegion>>(&first_page->rows);
    if (first_rows == nullptr)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Memory-region enumeration returned a different row family"));
    for (std::size_t offset = first_rows->size(); offset < first_page->total_count;) {
        auto page = query.project_model_enumeration_page(enumeration, offset, page_size);
        if (!page)
            return std::unexpected(page.error());
        if (const auto valid = validate_project_model_enumeration_page(
                *page, ProjectModelEnumerationKind::memory_regions, offset, page_size, first_page->total_count);
            !valid)
            return std::unexpected(valid.error());
        const auto* rows = std::get_if<std::vector<MemoryRegion>>(&page->rows);
        if (rows == nullptr || rows->empty())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Memory-region enumeration stopped before its stable total"));
        if (const auto appended = append_page(*page); !appended)
            return std::unexpected(appended.error());
        offset += rows->size();
    }
    if (regions.size() != first_page->total_count)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Memory-region enumeration did not cover its reported total"));

    const auto same_mapping = [](const MemoryRegion& left, const MemoryRegion& right) {
        return left.range == right.range && left.name == right.name &&
               left.permissions.readable == right.permissions.readable &&
               left.permissions.writable == right.permissions.writable &&
               left.permissions.executable == right.permissions.executable &&
               left.initialized == right.initialized && left.file_backed == right.file_backed &&
               left.artifact_range == right.artifact_range &&
               left.artifact_range_state == right.artifact_range_state &&
               left.content_object_id == right.content_object_id &&
               left.content_object_namespace == right.content_object_namespace &&
               left.content_object_schema_version == right.content_object_schema_version &&
               left.content_object_byte_length == right.content_object_byte_length;
    };
    std::ranges::sort(regions, [](const MemoryRegion& left, const MemoryRegion& right) {
        if (left.range.start != right.range.start)
            return left.range.start < right.range.start;
        if (left.range.end != right.range.end)
            return left.range.end < right.range.end;
        return left.id.value() < right.id.value();
    });
    std::vector<MemoryRegion> canonical_regions;
    canonical_regions.reserve(regions.size());
    for (auto& region : regions) {
        if (!canonical_regions.empty() && same_mapping(canonical_regions.back(), region)) {
            const bool headers = canonical_regions.back().headers || region.headers;
            if (region.headers && !canonical_regions.back().headers)
                canonical_regions.back() = std::move(region);
            canonical_regions.back().headers = headers;
            continue;
        }
        canonical_regions.push_back(std::move(region));
    }
    return canonical_regions;
}

} // namespace recode::core::contracts
