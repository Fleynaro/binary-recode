// Module Purpose: Defines the backend-owned RPC presentation and query state bundles shared by focused services.
// These values stay owned by BackendService; the module only gives collaborators stable types for explicit borrowed
// contexts, keeping request locking and process/project lifetime decisions in the composition root.
export module recode.runtime.rpc.service.backend_state;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.rpc.json;
import recode.runtime.storage.cache_budget;
import recode.runtime.rpc.service.listing;
import recode.runtime.rpc.service.listing_row;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.tree;
import std;

export namespace recode::runtime::rpc::service {
namespace api = recode::runtime::api;
namespace core = recode::core;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::service::ListingRow;
using recode::runtime::rpc::service::ListingRpcService;
using recode::runtime::rpc::service::source::GeneratedSourceRepository;

/// Finds the first stable function at an entry in the canonical entry-ordered function snapshot.
/// @param functions Functions ordered by entry address and entity identity.
/// @param entry Entry address to resolve.
/// @return The first matching vector index, preserving the former map's duplicate-entry choice.
[[nodiscard]] inline std::optional<std::size_t> find_function_index_by_entry(
    const std::vector<core::FunctionSnapshot>& functions, const core::Address& entry) noexcept {
    const auto found = std::lower_bound(functions.begin(), functions.end(), entry,
                                        [](const core::FunctionSnapshot& function, const core::Address& address) {
                                            return function.key.entry < address;
                                        });
    if (found == functions.end() || found->key.entry != entry)
        return std::nullopt;
    return static_cast<std::size_t>(found - functions.begin());
}

/// Marks serialized RPC waiters whose awaited decompiler worker may need the backend state lock to publish its result.
/// The waiter's release/acquire counter lets a source publisher borrow immutable request state without waiting on a
/// lock held by the RPC that cannot return until the worker completes.
class QueuedTaskWaiterGuard final {
public:
    /// Registers one RPC wait before it blocks on durable or interactive decompiler work that can publish source.
    /// @param waiters Shared publisher handoff counter owned by BackendService for its full lifetime.
    explicit QueuedTaskWaiterGuard(std::atomic_uint32_t& waiters) : waiters_(waiters) {
        waiters_.fetch_add(1U, std::memory_order_release);
    }

    /// Clears this RPC's handoff signal after the worker returns or the wait exits with an error.
    ~QueuedTaskWaiterGuard() {
        waiters_.fetch_sub(1U, std::memory_order_release);
    }

    /// Prevents copying from unbalancing the shared waiter count.
    QueuedTaskWaiterGuard(const QueuedTaskWaiterGuard&) = delete;

    /// Prevents assignment from changing the counter reference owned by an active wait.
    QueuedTaskWaiterGuard& operator=(const QueuedTaskWaiterGuard&) = delete;

private:
    /// Counter whose lifetime is owned by the composing BackendService.
    std::atomic_uint32_t& waiters_;
};

    /// Stores the frontend project identity while the runtime facade owns project resources.
    struct BackendProjectDescriptor final {
        /// Identity of the project described by this descriptor.
        std::string id;
        /// Project name shown to clients while this project is open.
        std::string name;
        /// Absolute or workspace-relative directory containing the project files.
        std::string rootPath;
        /// Configured path of the primary binary loaded for the project.
        std::string binaryPath;
        /// Processor architecture identifier reported for the primary binary.
        std::string architecture;
        /// Compiler specification used to interpret calling conventions and storage.
        std::string compiler;
        /// Explicit opt-in fixture profile; empty for ordinary user projects.
        std::string fixtureProfile;
        /// Stable provider format identity for projects opened from a migration snapshot.
        std::string migrationFormat;
        /// Original file or folder path recorded for a migrated project.
        std::string migrationSourcePath;
        /// Whether initial analysis has completed for the current project revision.
        bool analysisComplete{};
    };

    /// Groups project lifecycle values that are replaced or cleared together after open and close transitions.
    struct BackendProjectState final {
        /// Public API facade through which project operations are invoked.
        std::shared_ptr<api::ProjectFacade> facade;
        /// Analyzer metadata used to select and schedule the implementation.
        BackendProjectDescriptor descriptor;
        /// Last cleanup diagnostic retained after a project close failure.
        std::string cleanup_error;
        /// Whether the current project has completed its initial analysis pass.
        bool analyzed{};
    };

    /// Keeps canonical query snapshots and their address indexes coherent under the backend request lock.
    struct BackendQueryState final {
        /// Live project query used to capture request-local pins for the copied instruction, function, and symbol snapshots below.
        std::shared_ptr<const core::contracts::IProjectQuery> project_query;
        /// Projected function records owned or indexed by this value.
        std::vector<core::FunctionSnapshot> functions;
        /// Total function rows in SQLite; `functions` retains only a fixed-size front-page working set.
        std::size_t project_function_count{};
        /// Decoded instructions that make up the represented function or range.
        std::vector<core::Instruction> instructions;
        /// Canonical symbol snapshots used by global lookup and address-backed Listing queries.
        std::vector<core::Symbol> symbols;
        /// Boundary after address-sorted symbols; keeps exact-address lookups from retaining a duplicate index vector.
        std::size_t addressable_symbol_count{};
        /// PE-only region catalog, bounded by the 16-bit section count plus Headers and released on project close.
        std::vector<core::MemoryRegion> memory_regions;
        /// Projected listing rows returned for the requested range.
        std::vector<ListingRow> listing_rows;
        /// Unknown mapped-byte runs kept as bounded descriptors instead of one resident row per byte.
        std::vector<recode::runtime::rpc::service::ListingUnknownSpan> listing_unknown_spans;
        /// Mapping from function identities to their listing instruction positions.
        std::vector<std::vector<std::size_t>> function_instruction_indices;
        /// Identity of the binary image loaded into the project.
        std::string image_id{"no-image"};
        /// Preferred image base recorded for this query index state.
        std::uint64_t preferred_image_base{};
        /// One immutable cached p-code response and its shared-budget lease.
        struct CachedInstructionPcode final {
            /// P-code operations retained for one canonical instruction address.
            JsonValue::Array operations;
            /// Process-wide decoded-instruction reservation held until this cache entry is erased.
            recode::runtime::storage::CacheBudgetLease budget;
            /// Position in the query state's least-recently-used key list.
            std::list<std::string>::iterator recent_position;
        };
        /// Cached instruction p-code responses indexed by canonical address text.
        mutable std::map<std::string, CachedInstructionPcode> instruction_pcode_cache;
        /// Least-to-most recent key order used by byte- and entry-bounded p-code eviction.
        mutable std::list<std::string> instruction_pcode_cache_order;
    };

    /// Owns UI-facing listing markers, settings, and stable service timestamps independently of canonical facts.
    struct BackendListingState final {
        /// UI bookmark markers retained independently of canonical project facts.
        JsonValue::Array bookmarks;
        /// Breakpoint definitions owned by the session.
        JsonValue::Array breakpoints;
        /// Listing display settings exposed by the frontend.
        JsonValue settings{ListingRpcService::default_settings()};
        /// Version of listing state associated with this snapshot.
        std::uint64_t listing_version{};
        /// Sequence number used to identify the active marker update.
        std::uint64_t marker_sequence{};
        /// Service timestamp recorded for this listing presentation state.
        std::uint64_t service_timestamp{};
    };

    /// Keeps a fixed recent window of generated-function IDs for bounded source-tree publication.
    /// Large projects never retain one presentation marker per project function in RAM.
    class MaterializedFunctionIds final {
    public:
        /// Maximum number of recent identities retained for generated function files.
        static constexpr std::size_t maximum_size{512U};

        /// Records a newly materialized function and evicts the oldest identity when the window is full.
        /// @param identity Stable project function ID whose source pair was published.
        void insert(std::string identity) {
            std::scoped_lock lock{mutex_};
            if (!identities_.insert(identity).second)
                return;
            order_.push_back(std::move(identity));
            while (order_.size() > maximum_size) {
                identities_.erase(order_.front());
                order_.pop_front();
            }
        }

        /// Checks whether a function source pair is known to be materialized in the current revision.
        /// @param identity Stable project function ID.
        /// @return True when the identity remains in the recent window.
        [[nodiscard]] bool contains(std::string_view identity) const {
            std::scoped_lock lock{mutex_};
            return identities_.contains(std::string{identity});
        }

        /// Removes one identity and its order entry after its source becomes stale.
        /// @param identity Stable project function ID.
        void erase(std::string_view identity) {
            std::scoped_lock lock{mutex_};
            const std::string key{identity};
            identities_.erase(key);
            std::erase(order_, key);
        }

        /// Releases the bounded window when the project or source revision changes.
        void clear() {
            std::scoped_lock lock{mutex_};
            identities_.clear();
            order_.clear();
        }

        /// Returns a stable copy of at most 512 recent function IDs.
        [[nodiscard]] std::vector<std::string> snapshot() const {
            std::scoped_lock lock{mutex_};
            return {order_.begin(), order_.end()};
        }

    private:
        mutable std::mutex mutex_;
        std::set<std::string> identities_;
        std::deque<std::string> order_;
    };

    /// Owns process-local naming overlays and generated source artifacts layered over canonical project data.
    struct BackendSourceState final {
        /// Holds one recovered ABI together with the source revision whose native output supplied it.
        struct CachedFunctionSignature final {
            /// Project/source revision to which the recovered ABI belongs.
            std::uint64_t source_version{};
            /// Parsed prototype, with an empty value retained when decompiled source has no usable declaration.
            std::optional<core::FunctionSignature> signature;
            /// Durable task run that produced the source, zero when no durable source provenance exists.
            std::uint64_t source_task_run_id{};
            /// Distinguishes persisted source from transient source so coordinator runs can apply their watermark.
            bool durable_artifact_source{};
        };

        /// Generated-source repository that owns artifact caching and lookup.
        GeneratedSourceRepository repository;
        /// Protects the scalar fingerprint for the last complete generated-header file set.
        std::mutex generated_header_fingerprint_mutex;
        /// Type/header model and readonly-file metadata last published successfully; stores no paths or file contents.
        std::optional<std::uint64_t> generated_header_fingerprint;
        /// User-selected function names indexed by function identity.
        std::map<std::string, std::pair<std::string, std::string>> function_renames;
        /// Name overrides applied to variables in generated function sources.
        std::map<std::string, std::pair<std::string, std::string>> variable_renames;
        /// User-selected global names indexed by symbol identity.
        std::map<std::string, std::pair<std::string, std::string>> global_renames;
        /// User-selected source types indexed by symbol identity.
        std::map<std::string, std::string> global_type_overrides;
        /// User-selected source types indexed by stable function-scoped local identity.
        std::map<std::string, std::string> local_type_overrides;
        /// User-selected local variables with the mapped storage and type sent to native decompilation.
        std::map<std::string, core::VariableDescription> local_variable_type_bindings;
        /// Function ABI inferred before local type locks, reused to keep native casts and declarations stable.
        std::map<std::string, core::FunctionSignature> local_type_signature_overrides;
        /// Native prototypes recovered for function metadata, keyed by stable function ID and source revision.
        std::map<std::string, CachedFunctionSignature> recovered_function_signatures;
        /// Protects process-local name maps while parallel workers publish artifacts and RPCs edit symbol names.
        mutable std::shared_mutex symbol_names_mutex;
        /// Resolved global names indexed by symbol identity.
        mutable std::map<std::string, std::string> global_symbol_names;
        /// Artifact-derived global IDs that resolve to one canonical project symbol ID.
        /// This is sparse (duplicate identities only) and shares the name-map lock and project lifecycle.
        mutable std::map<std::string, std::string> global_symbol_aliases;
        /// Reverse index used by one generated declaration to expose its known artifact aliases in source maps.
        mutable std::map<std::string, std::vector<std::string>, std::less<>> global_symbol_aliases_by_canonical;
        /// Stable symbol names assigned to function parameters.
        mutable std::map<std::string, std::string> parameter_symbol_names;
        /// Stable symbol names assigned to function locals.
        mutable std::map<std::string, std::string> local_symbol_names;
        /// Revision from which the generated source was produced.
        std::uint64_t source_revision{};
        /// Canonical revisions appended only to register default function files during queued source publication.
        /// This lets publishers distinguish safe sibling materialization from user or analysis model edits.
        std::atomic_uint64_t generated_function_layout_revision{};
        /// Process-local epoch changed on project close so retained source metadata cannot cross sessions.
        std::atomic_uint64_t project_metadata_epoch{};
        /// Project identity for which the current asynchronous function-source generation is running.
        std::string generation_project_id;
        /// True while the background worker is producing functions for the current project revision.
        bool generation_pending{};
        /// True once every function for the current source version was attempted.
        bool generation_complete{};
        /// True while the source-generation worker still owns a batch, including cancellation between projects.
        bool generation_worker_running{};
        /// Monotonic token preventing a stale project worker from publishing into a replacement project.
        std::uint64_t generation_epoch{};
        /// Canonical source version associated with the current generation status.
        std::uint64_t generation_source_version{};
        /// Number of functions whose source and header have been materialized.
        std::size_t generation_completed_functions{};
        /// Number of functions scheduled for the current generation pass.
        std::size_t generation_total_functions{};
        /// One bounded repair pass for cache entries lost during concurrent project refreshes.
        std::size_t generation_repair_attempts{};
        /// Failures retained so callers can distinguish partial output from active generation.
        std::vector<source::SourceTreeGenerationError> generation_errors;
        /// Function source/header pairs already published in the current source revision.
        MaterializedFunctionIds materialized_function_ids;
        /// Bounds warning volume when projects contain many MASM-ineligible source files.
        std::atomic_uint64_t masm_generation_warning_count{};
    };

 } // namespace recode::runtime::rpc::service
