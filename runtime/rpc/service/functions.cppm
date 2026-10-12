// Module purpose: This module implements function metadata and prototype endpoints, CFG and instruction queries,
// decompiler results, and related function operations using borrowed project snapshots.
export module recode.runtime.rpc.service.functions;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.rpc.json;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.protocol.error;
import recode.runtime.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace api = recode::runtime::api;
namespace telemetry = recode::runtime::telemetry;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::service::source::GeneratedFunctionArtifact;
using recode::runtime::rpc::service::source::GeneratedSourceRepository;

/// Records one hypothesis RPC handler lifecycle without copying request values or response payloads into telemetry.
/// The existing handler span carries operation-specific counts; this companion supplies consistent boundary logs.
class HypothesisRpcTelemetry final {
public:
    /// Starts bounded TRACE logging for one handler and captures its elapsed-time baseline.
    /// @param method Stable JSON-RPC method name; arbitrary request fields must not be passed here.
    explicit HypothesisRpcTelemetry(std::string_view method)
        : method_(method), started_at_(std::chrono::steady_clock::now()),
          uncaught_on_entry_(std::uncaught_exceptions()) {
        if (telemetry::enabled(telemetry::Severity::trace, "hypothesis"))
            telemetry::log(telemetry::Severity::trace, "hypothesis", "Hypothesis RPC handler started",
                           std::array{telemetry::Field{"recode.rpc.method", std::string{method_}}});
    }

    /// Emits a completion summary or a fallback failure record when a handler exits unexpectedly.
    ~HypothesisRpcTelemetry() {
        const auto elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started_at_)
                .count();
        if (!failure_reported_ && std::uncaught_exceptions() > uncaught_on_entry_) {
            telemetry::log(
                telemetry::Severity::error, "hypothesis", "Hypothesis RPC handler exited during exception unwinding",
                std::array{telemetry::Field{"recode.rpc.method", std::string{method_}},
                           telemetry::Field{"recode.rpc.duration_ms", static_cast<std::int64_t>(elapsed)},
                           telemetry::Field{"recode.error.type", std::string{"unreported_exception"}},
                           telemetry::Field{"recode.error.remediation",
                                            std::string{"Inspect the correlated RPC span and backend logs."}}});
            return;
        }
        if (!failure_reported_)
            telemetry::log(telemetry::Severity::debug, "hypothesis", "Hypothesis RPC handler completed",
                           std::array{telemetry::Field{"recode.rpc.method", std::string{method_}},
                                      telemetry::Field{"recode.rpc.duration_ms", static_cast<std::int64_t>(elapsed)},
                                      telemetry::Field{"recode.result", std::string{"ok"}}});
    }

    /// Prevents duplicate lifecycle records from copying one handler's completion ownership.
    HypothesisRpcTelemetry(const HypothesisRpcTelemetry&) = delete;

    /// Prevents duplicate lifecycle records from copying one handler's completion ownership.
    HypothesisRpcTelemetry& operator=(const HypothesisRpcTelemetry&) = delete;

    /// Logs the active handler exception with its public RPC code or bounded exception summary.
    /// @param exception Exception currently handled by a hypothesis RPC catch block.
    void fail(std::exception_ptr exception) noexcept {
        failure_reported_ = true;
        const auto elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started_at_)
                .count();
        try {
            if (exception)
                std::rethrow_exception(exception);
            log_failure("unknown_exception", 0, "No active exception was available to the RPC diagnostic", false,
                        elapsed);
        } catch (const RpcError& error) {
            // These codes describe caller-recoverable request shape, missing-project, page-budget, or stale-snapshot
            // cases.
            const bool expected = error.code() == -32600 || error.code() == -32601 || error.code() == -32602 ||
                                  error.code() == -32001 || error.code() == -32002 || error.code() == -32009;
            log_failure("rpc_error", error.code(), error.what(), expected, elapsed);
        } catch (const std::exception& error) {
            log_failure("std_exception", 0, error.what(), false, elapsed);
        } catch (...) {
            log_failure("non_standard_exception", 0, "The handler raised a non-standard exception", false, elapsed);
        }
    }

private:
    /// Emits one bounded failure record with severity based on recoverability.
    /// @param type Stable exception category that does not expose implementation-specific type names.
    /// @param code JSON-RPC code, or zero when the exception has no protocol code.
    /// @param message Public diagnostic text or exception summary to normalize before logging.
    /// @param expected Whether the caller can recover by correcting request bounds or restarting a snapshot.
    /// @param elapsed Elapsed handler time in milliseconds at the failure boundary.
    void log_failure(std::string_view type, std::int64_t code, std::string_view message, bool expected,
                     std::int64_t elapsed) const noexcept {
        try {
            std::string bounded_message;
            bounded_message.reserve(std::min<std::size_t>(message.size(), 512U));
            for (const unsigned char character : message) {
                if (bounded_message.size() >= 512U)
                    break;
                bounded_message.push_back(character < 0x20U || character == 0x7fU ? ' ' : static_cast<char>(character));
            }
            std::string remediation{"Inspect the correlated RPC span and backend logs before retrying."};
            if (code == -32602)
                remediation = "Correct the request fields or cursor and retry.";
            else if (code == -32002)
                remediation = "Reduce the requested page size or use the byte-paged payload endpoint.";
            else if (code == -32009)
                remediation = "Restart paging from its first page against the current hypothesis snapshot.";
            const auto severity = expected ? telemetry::Severity::warning : telemetry::Severity::error;
            telemetry::log(severity, "hypothesis",
                           expected ? "Hypothesis RPC request was rejected" : "Hypothesis RPC handler failed",
                           std::array{telemetry::Field{"recode.rpc.method", std::string{method_}},
                                      telemetry::Field{"recode.rpc.duration_ms", elapsed},
                                      telemetry::Field{"recode.error.type", std::string{type}},
                                      telemetry::Field{"recode.error.code", code},
                                      telemetry::Field{"recode.error.message", std::move(bounded_message)},
                                      telemetry::Field{"recode.error.remediation", std::move(remediation)}});
        } catch (...) {
            // Telemetry formatting is best-effort and must never mask the endpoint's original exception.
        }
    }

    /// Stable handler name attached to each lifecycle log, never request-provided text.
    std::string method_;
    /// Monotonic entry time used for duration metadata.
    std::chrono::steady_clock::time_point started_at_;
    /// Exception nesting depth used to detect an unreported escape during stack unwinding.
    int uncaught_on_entry_{};
    /// Whether a catch block already emitted the detailed failure record.
    bool failure_reported_{};
};

/// Keeps a bounded set of immutable hypothesis query epochs alive while clients page or compare read results.
/// Leases are intentionally process-local; durable historical reconstruction is owned by event/history storage.
class HypothesisSnapshotLeaseRegistry final {
    /// One query epoch retained until its idle lease expires or capacity pressure evicts it.
    struct Lease final {
        /// Immutable registry/query object captured at the leased revision.
        std::shared_ptr<const core::contracts::IHypothesisQuery> query;
        /// Project revision used to deduplicate same-epoch requests within one active project.
        std::uint64_t revision{};
        /// Idle expiry refreshed whenever the lease is used by a request.
        std::chrono::steady_clock::time_point expires_at;
    };

public:
    /// Retains or refreshes the exact query epoch and returns its opaque client token.
    /// @param query Immutable query object captured from the project projection.
    /// @return Snapshot token shared by requests for the same retained revision.
    [[nodiscard]] std::string retain(std::shared_ptr<const core::contracts::IHypothesisQuery> query) {
        const auto now = std::chrono::steady_clock::now();
        std::scoped_lock lock{mutex_};
        prune_expired(now);
        const auto revision = query->revision().value;
        for (auto& [snapshot_id, lease] : leases_) {
            if (lease.revision == revision) {
                lease.expires_at = now + idle_lifetime;
                if (telemetry::enabled(telemetry::Severity::trace, "hypothesis"))
                    telemetry::log(telemetry::Severity::trace, "hypothesis",
                                   "Reused a live hypothesis snapshot lease for the same revision",
                                   std::array{telemetry::Field{"recode.hypothesis.snapshot_id", snapshot_id},
                                              telemetry::Field{"recode.hypothesis.snapshot_revision",
                                                               static_cast<std::int64_t>(revision)},
                                              telemetry::Field{"recode.hypothesis.live_lease_count",
                                                               static_cast<std::int64_t>(leases_.size())}});
                return snapshot_id;
            }
        }
        if (leases_.size() >= maximum_leases) {
            auto oldest = leases_.begin();
            for (auto candidate = std::next(leases_.begin()); candidate != leases_.end(); ++candidate)
                if (candidate->second.expires_at < oldest->second.expires_at)
                    oldest = candidate;
            telemetry::log(
                telemetry::Severity::debug, "hypothesis",
                "Evicted the least-recently-used hypothesis snapshot lease at capacity",
                std::array{
                    telemetry::Field{"recode.hypothesis.evicted_snapshot_id", oldest->first},
                    telemetry::Field{"recode.hypothesis.evicted_snapshot_revision",
                                     static_cast<std::int64_t>(oldest->second.revision)},
                    telemetry::Field{"recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision)},
                    telemetry::Field{"recode.hypothesis.lease_capacity", static_cast<std::int64_t>(maximum_leases)}});
            leases_.erase(oldest);
        }
        const auto snapshot_id = "hsl1." + std::to_string(revision) + "." + std::to_string(next_id_++);
        leases_.emplace(snapshot_id, Lease{std::move(query), revision, now + idle_lifetime});
        if (telemetry::enabled(telemetry::Severity::trace, "hypothesis"))
            telemetry::log(
                telemetry::Severity::trace, "hypothesis", "Retained a hypothesis snapshot lease",
                std::array{
                    telemetry::Field{"recode.hypothesis.snapshot_id", snapshot_id},
                    telemetry::Field{"recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision)},
                    telemetry::Field{"recode.hypothesis.live_lease_count", static_cast<std::int64_t>(leases_.size())}});
        return snapshot_id;
    }

    /// Resolves a live snapshot token and refreshes its bounded idle lifetime.
    /// @param snapshot_id Client token returned by an earlier hypothesis response.
    /// @return The exact immutable query epoch, or an empty pointer after expiry, eviction, or an unknown token.
    [[nodiscard]] std::shared_ptr<const core::contracts::IHypothesisQuery> resolve(std::string_view snapshot_id) {
        const auto now = std::chrono::steady_clock::now();
        std::scoped_lock lock{mutex_};
        prune_expired(now);
        const auto found = leases_.find(std::string{snapshot_id});
        if (found == leases_.end()) {
            telemetry::log(telemetry::Severity::debug, "hypothesis",
                           "Hypothesis snapshot lease was unavailable during resolution",
                           std::array{telemetry::Field{"recode.hypothesis.snapshot_id", std::string{snapshot_id}},
                                      telemetry::Field{"recode.hypothesis.live_lease_count",
                                                       static_cast<std::int64_t>(leases_.size())}});
            return {};
        }
        found->second.expires_at = now + idle_lifetime;
        if (telemetry::enabled(telemetry::Severity::trace, "hypothesis"))
            telemetry::log(telemetry::Severity::trace, "hypothesis",
                           "Resolved and refreshed a hypothesis snapshot lease",
                           std::array{telemetry::Field{"recode.hypothesis.snapshot_id", std::string{snapshot_id}},
                                      telemetry::Field{"recode.hypothesis.snapshot_revision",
                                                       static_cast<std::int64_t>(found->second.revision)}});
        return found->second.query;
    }

    /// Drops every lease when the backend closes or replaces its active project.
    void clear() {
        std::scoped_lock lock{mutex_};
        if (!leases_.empty())
            telemetry::log(telemetry::Severity::debug, "hypothesis", "Cleared retained hypothesis snapshot leases",
                           std::array{telemetry::Field{"recode.hypothesis.cleared_lease_count",
                                                       static_cast<std::int64_t>(leases_.size())}});
        leases_.clear();
    }

private:
    /// Removes idle-expired epochs before admitting or resolving a snapshot token.
    /// @param now Monotonic time captured once by the public operation.
    void prune_expired(std::chrono::steady_clock::time_point now) {
        for (auto lease = leases_.begin(); lease != leases_.end();) {
            if (lease->second.expires_at <= now) {
                if (telemetry::enabled(telemetry::Severity::trace, "hypothesis"))
                    telemetry::log(telemetry::Severity::trace, "hypothesis",
                                   "Expired an idle hypothesis snapshot lease",
                                   std::array{telemetry::Field{"recode.hypothesis.snapshot_id", lease->first},
                                              telemetry::Field{"recode.hypothesis.snapshot_revision",
                                                               static_cast<std::int64_t>(lease->second.revision)}});
                lease = leases_.erase(lease);
            } else
                ++lease;
        }
    }

    /// Maximum number of immutable project epochs held for cross-request queries.
    static constexpr std::size_t maximum_leases{8U};
    /// Idle expiration bound that allows active paging without retaining stale epochs indefinitely.
    static constexpr std::chrono::minutes idle_lifetime{10};
    /// Protects lease lookup, refresh, eviction, and project-close cleanup.
    std::mutex mutex_;
    /// Live snapshot tokens and the immutable query objects that keep their store epochs alive.
    std::map<std::string, Lease> leases_;
    /// Monotonic disambiguator prevents a new process-local lease from reusing an earlier token.
    std::uint64_t next_id_{1U};
};

/// Provides function snapshots and narrow DTO, lookup, and address conversion callbacks.
/// Snapshot references and mutable state are borrowed from BackendService and require its request lock to remain held
/// for the lifetime of the per-request service; the project facade keeps shared ownership of the active project.
struct FunctionRpcContext final {
    /// Projected function records owned or indexed by this value.
    const std::vector<core::FunctionSnapshot>& functions;
    /// Decoded instructions that make up the represented function or range.
    const std::vector<core::Instruction>& instructions;
    /// Instruction positions indexed by their program addresses.
    const std::map<core::Address, std::size_t>& instruction_index_by_address;
    /// Identity of the binary image loaded into the project.
    const std::string& image_id;
    /// Version of listing state associated with this snapshot.
    const std::uint64_t& listing_version;
    /// Public API facade through which project operations are invoked.
    std::shared_ptr<api::ProjectFacade> facade;
    /// Callback that resolves a function identity to its immutable snapshot.
    std::function<const core::FunctionSnapshot&(std::string_view)> find_function;
    /// Callback that builds the summary JSON value for a function.
    std::function<JsonValue(const core::FunctionSnapshot&)> function_summary;
    /// Callback that builds the metadata JSON value for a function.
    std::function<JsonValue(const core::FunctionSnapshot&)> function_metadata;
    /// Callback that converts an instruction into its RPC data-transfer object.
    std::function<JsonValue(const core::Instruction&)> instruction_dto;
    /// Callback that returns the instruction's low P-Code, decoding it on demand when its snapshot omitted it.
    std::function<std::vector<core::PcodeOp>(const core::Instruction&)> low_pcode_operations;
    /// Callback that parses a client address spelling into the core address type.
    std::function<core::Address(std::string_view)> parse_address;
    /// Callback that formats a core address for RPC output.
    std::function<std::string(const core::Address&)> address_string;
    /// Text representing the project ID in this function RPC context.
    const std::string& project_id;
    /// Name overrides applied to variables in generated function sources.
    std::map<std::string, std::pair<std::string, std::string>>& variable_renames;
    /// Stable symbol names assigned to function parameters.
    std::map<std::string, std::string>& parameter_symbol_names;
    /// Revision from which the generated source was produced.
    std::uint64_t& source_revision;
    /// Callback that returns generated function source and reports whether it was cached.
    std::function<std::string(const core::FunctionSnapshot&, bool&)> generated_source;
    /// Callback that returns the current generated-source version.
    std::function<std::uint64_t()> source_version;
    /// Callback that retrieves the generated high-P-code artifact for a function.
    std::function<const GeneratedFunctionArtifact&(const core::FunctionSnapshot&)> high_pcode_artifact;
    /// Callback that recovers a function signature for generated source.
    std::function<std::optional<core::FunctionSignature>(const core::FunctionSnapshot&, std::string_view)>
        recover_signature;
    /// Callback that refreshes the project model and optionally retains unaffected generated function artifacts.
    std::function<void(bool)> refresh_model;
    /// Callback that removes cached generated source for one changed function identity.
    std::function<void(std::string_view)> invalidate_function_source_artifacts;
    /// Callback that builds the RPC result for a data-type mutation.
    std::function<JsonValue(std::string, std::uint64_t, std::string)> type_mutation_result;
    /// Shared process-local query-epoch leases used across per-request function service instances.
    std::shared_ptr<HypothesisSnapshotLeaseRegistry> hypothesis_snapshot_leases{
        std::make_shared<HypothesisSnapshotLeaseRegistry>()};
};

/// Owns function search, address, CFG, instruction-range, and dependency RPC endpoints.
class FunctionRpcService final {
    /// Binds a continuation cursor to one immutable identity and registry revision.
    struct HypothesisPayloadCursor final {
        /// Snapshot revision captured before the first payload chunk was returned.
        std::uint64_t revision{};
        /// Byte offset of the next payload chunk in the opaque canonical payload.
        std::size_t offset{};
        /// Stable hypothesis ID whose canonical payload is being paged.
        std::string hypothesis_id;
        /// Lease that pins the immutable registry epoch referenced by this cursor.
        std::string snapshot_id;
    };

    /// Binds a typed graph-section cursor to one graph identity and project revision.
    struct HypothesisGraphPageCursor final {
        /// Snapshot revision captured before the first structured graph page was returned.
        std::uint64_t revision{};
        /// Index of the next typed record in the named graph section.
        std::size_t offset{};
        /// Immutable graph identity whose section is being paged.
        std::string hypothesis_id;
        /// Exact graph section bound to this continuation token.
        std::string section;
        /// Lease that pins the immutable registry epoch referenced by this cursor.
        std::string snapshot_id;
    };

    /// Binds one ABI endpoint field-access page to the endpoint identity, project revision, and snapshot lease.
    struct HypothesisEndpointFieldAccessCursor final {
        /// Snapshot revision represented by the first access page.
        std::uint64_t revision{};
        /// Index of the next access candidate in exact graph-operation order.
        std::size_t offset{};
        /// ABI argument endpoint whose callee graph is queried.
        std::string endpoint_id;
        /// Lease that pins the immutable hypothesis epoch used by the query.
        std::string snapshot_id;
    };

    /// Binds a direct support-explanation page to one hypothesis and project revision.
    struct HypothesisExplainCursor final {
        /// Snapshot revision represented by the first explanation page.
        std::uint64_t revision{};
        /// Index of the next stable derivation ID in the conclusion index.
        std::size_t offset{};
        /// Immutable hypothesis whose direct recipes are being explained.
        std::string hypothesis_id;
        /// Lease that pins the immutable registry epoch referenced by this cursor.
        std::string snapshot_id;
    };

    /// Tracks one hypothesis branch while a bounded depth-first explanation is paged.
    enum class HypothesisExpansionPhase : std::uint8_t {
        /// The hypothesis summary has not been emitted yet.
        hypothesis,
        /// The next alternative recipe for this conclusion should be inspected.
        recipe,
        /// The current recipe's premises are being visited in their recorded order.
        premise
    };

    /// Stores enough traversal state to resume one branch without serializing the full proof graph.
    struct HypothesisExpansionFrame final {
        /// Stable hypothesis whose direct proof alternatives are being walked.
        std::string hypothesis_id;
        /// Premise-edge depth from the requested root; the root is depth zero.
        std::size_t depth{};
        /// First recipe offset not yet emitted for this conclusion.
        std::size_t next_recipe_offset{};
        /// First premise index not yet visited in the currently emitted recipe.
        std::size_t next_premise_offset{};
        /// Operation the traversal must resume for this hypothesis.
        HypothesisExpansionPhase phase{HypothesisExpansionPhase::hypothesis};
    };

    /// Binds a recursive explanation continuation to one root, depth cap, revision, and bounded stack.
    struct HypothesisExpansionCursor final {
        /// Project event revision represented by every item in the continued explanation.
        std::uint64_t revision{};
        /// Maximum premise depth selected by the first request.
        std::size_t max_depth{};
        /// Number of explanation items emitted before this continuation.
        std::size_t offset{};
        /// Whether any branch was stopped by the configured depth cap before this page.
        bool truncated_by_depth{};
        /// Exact root hypothesis whose proof tree is being expanded.
        std::string root_id;
        /// Depth-first frames from the root through the next pending hypothesis branch.
        std::vector<HypothesisExpansionFrame> frames;
        /// Lease that pins the immutable registry epoch referenced by this cursor.
        std::string snapshot_id;
    };

    /// Binds a direct dependency page to one hypothesis, relation kind, and project revision.
    struct HypothesisDependencyCursor final {
        /// Snapshot revision represented by the first dependency page.
        std::uint64_t revision{};
        /// Index of the next stable dependency reference in its relation-specific index.
        std::size_t offset{};
        /// Relation kind selected for the original request.
        std::string mode;
        /// Owner, conclusion, or evidence premise whose direct references are listed.
        std::string hypothesis_id;
        /// Lease that pins the immutable registry epoch referenced by this cursor.
        std::string snapshot_id;
    };

    /// Binds one graph-neighborhood relation page to its stable focus and immutable project snapshot.
    struct HypothesisGraphNeighborhoodCursor final {
        /// Project revision represented by the neighborhood page sequence.
        std::uint64_t revision{};
        /// Stable offset within the selected direct relation index.
        std::size_t offset{};
        /// Kind of stable public record being expanded.
        std::string focus_type;
        /// Exact relation stream being paged for the focus record.
        std::string relation;
        /// Stable hypothesis or derivation identity used as the expansion center.
        std::string focus_id;
        /// Lease that pins the immutable hypothesis query epoch.
        std::string snapshot_id;
    };

    /// Binds a subject candidate page to its exact optional filters and project revision.
    struct HypothesisCandidatesCursor final {
        /// Snapshot revision represented by the first candidate page.
        std::uint64_t revision{};
        /// Index of the next filtered proposition in stable hypothesis-ID order.
        std::size_t offset{};
        /// Exact semantic subject selected for the candidate query.
        std::string subject;
        /// Optional versioned-kind filter included in the first page request.
        std::optional<std::string> kind;
        /// Optional exact scope filter included in the first page request.
        std::optional<std::string> scope;
        /// Lease that pins the immutable registry epoch referenced by this cursor.
        std::string snapshot_id;
    };

    /// Binds a hypothesis-list continuation to one exact scope, page offset, and snapshot lease.
    struct HypothesisListCursor final {
        /// Project event revision represented by this page sequence.
        std::uint64_t revision{};
        /// Next stable hypothesis row offset.
        std::size_t offset{};
        /// Scope discriminator included in the initial request.
        std::string scope_type;
        /// Exact function hypothesis or semantic subject for this list.
        std::string scope_value;
        /// Lease that keeps every row and relationship at the same project epoch.
        std::string snapshot_id;
    };

    /// Couples a response token to the immutable query view it names.
    struct ResolvedHypothesisSnapshot final {
        /// Client-visible lease token echoed across hypothesis endpoints.
        std::string snapshot_id;
        /// Query object whose registry and revision remain immutable for the lease lifetime.
        std::shared_ptr<const core::contracts::IHypothesisQuery> query;
    };

    /// Separates the lease identity from one versioned endpoint-specific cursor body.
    struct HypothesisCursorEnvelope final {
        /// Snapshot lease whose immutable query epoch the inner cursor resumes.
        std::string snapshot_id;
        /// Existing endpoint cursor body containing its specific ID, filter, and offset.
        std::string inner_cursor;
    };

public:
    /// Creates an endpoint service over the active function snapshots and DTO callbacks.
    /// @param context RPC context containing the project services needed by this endpoint.
    explicit FunctionRpcService(FunctionRpcContext context) : context_(std::move(context)) {}

    /// Returns function metadata for one stable function ID.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue function_get(const JsonValue& params) const {
        return context_.function_metadata(context_.find_function(required_string(params, "functionId")));
    }

    /// Generates Ghidra-oracle-style Markdown reports for selected local functions in entry-address order.
    /// @param params Optional `functionIds` and `limit` selectors; omitting `functionIds` selects every local function.
    /// @return Report Markdown and per-function instruction counters, plus selection totals and ordering metadata.
    /// @throws RpcError when the project is unavailable or a selector is malformed or names an external function.
    [[nodiscard]] JsonValue function_reports_generate(const JsonValue& params) const {
        telemetry::Span span{"function.reports.generate", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "analysis"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};

            std::optional<std::size_t> limit;
            if (const auto* requested_limit = params.find("limit"); requested_limit != nullptr) {
                if (!requested_limit->is_number() || requested_limit->integer() <= 0)
                    throw RpcError{-32602, "limit must be a positive integer"};
                limit = static_cast<std::size_t>(requested_limit->integer());
                span.attribute("recode.function_report.limit", static_cast<std::int64_t>(*limit));
            }

            std::set<std::string> requested_ids;
            if (const auto* requested = params.find("functionIds"); requested != nullptr) {
                if (!requested->is_array() || requested->array().empty())
                    throw RpcError{-32602, "functionIds must be a non-empty array when provided"};
                for (const auto& value : requested->array()) {
                    if (!value.is_string() || value.string().empty())
                        throw RpcError{-32602, "functionIds must contain non-empty strings"};
                    if (!requested_ids.insert(value.string()).second)
                        throw RpcError{-32602, "functionIds must not contain duplicates"};
                    if (context_.find_function(value.string()).external)
                        throw RpcError{-32602, "External functions do not have local function reports"};
                }
            }

            std::vector<const core::FunctionSnapshot*> selected;
            selected.reserve(requested_ids.empty() ? context_.functions.size() : requested_ids.size());
            for (const auto& function : context_.functions)
                if (!function.external &&
                    (requested_ids.empty() || requested_ids.contains(function.key.entity.value())))
                    selected.push_back(std::addressof(function));
            // The oracle orders by entry address regardless of how a caller arranged an explicit ID list.
            std::ranges::sort(selected, [](const auto* left, const auto* right) {
                if (left->key.entry != right->key.entry)
                    return left->key.entry < right->key.entry;
                return left->key.entity < right->key.entity;
            });
            if (!requested_ids.empty() && selected.size() != requested_ids.size())
                throw RpcError{-32602, "functionIds must identify local functions in the active project"};
            if (limit && selected.size() > *limit)
                selected.resize(*limit);

            const auto query = context_.facade->query();
            if (!query)
                throw RpcError{-32001, "The active project query is unavailable"};
            const auto memory_regions = query->memory_regions();
            const auto call_relationships = build_function_call_relationships();
            std::set<std::string> exported_function_ids;
            for (const auto* function : selected)
                exported_function_ids.insert(function->key.entity.value());

            JsonValue::Array reports;
            reports.reserve(selected.size());
            std::size_t original_instruction_total{};
            std::size_t pcode_operation_total{};
            std::size_t markdown_byte_total{};
            std::size_t tail_branch_call_site_total{};
            const FunctionCallRelationships no_call_relationships;
            for (const auto* function : selected) {
                const auto relationships = call_relationships.find(function->key.entity.value());
                if (relationships != call_relationships.end())
                    tail_branch_call_site_total += relationships->second.tail_branch_call_site_count;
                const auto rendered = render_function_report(
                    *function, memory_regions,
                    relationships == call_relationships.end() ? no_call_relationships : relationships->second,
                    exported_function_ids);
                original_instruction_total += rendered.original_instruction_count;
                pcode_operation_total += rendered.pcode_operation_count;
                markdown_byte_total += rendered.markdown.size();
                reports.push_back(object({{"functionId", function->key.entity.value()},
                                          {"name", rendered.name},
                                          {"entryAddress", context_.address_string(function->key.entry)},
                                          {"originalInstructionCount",
                                           static_cast<std::int64_t>(rendered.original_instruction_count)},
                                          {"pcodeOperationCount",
                                           static_cast<std::int64_t>(rendered.pcode_operation_count)},
                                          {"markdown", rendered.markdown}}));
            }

            span.attribute("recode.function_report.total_local_function_count",
                           static_cast<std::int64_t>(std::ranges::count_if(
                               context_.functions, [](const auto& function) { return !function.external; })));
            span.attribute("recode.function_report.generated_function_count", static_cast<std::int64_t>(reports.size()));
            span.attribute("recode.function_report.original_instruction_count",
                           static_cast<std::int64_t>(original_instruction_total));
            span.attribute("recode.function_report.pcode_operation_count",
                           static_cast<std::int64_t>(pcode_operation_total));
            span.attribute("recode.function_report.markdown_bytes", static_cast<std::int64_t>(markdown_byte_total));
            span.attribute("recode.function_report.tail_branch_call_site_count",
                           static_cast<std::int64_t>(tail_branch_call_site_total));
            span.result("completed");
            telemetry::log(
                telemetry::Severity::debug, "analysis", "Generated function comparison reports",
                std::array{telemetry::Field{"recode.function_report.generated_function_count",
                                             static_cast<std::int64_t>(reports.size())},
                           telemetry::Field{"recode.function_report.original_instruction_count",
                                            static_cast<std::int64_t>(original_instruction_total)},
                           telemetry::Field{"recode.function_report.pcode_operation_count",
                                            static_cast<std::int64_t>(pcode_operation_total)},
                           telemetry::Field{"recode.function_report.markdown_bytes",
                                            static_cast<std::int64_t>(markdown_byte_total)},
                           telemetry::Field{"recode.function_report.tail_branch_call_site_count",
                                            static_cast<std::int64_t>(tail_branch_call_site_total)},
                           telemetry::Field{"recode.result", std::string{"completed"}}});

            return object({{"imageId", context_.image_id},
                           {"totalLocalFunctionCount", static_cast<std::int64_t>(std::ranges::count_if(
                                context_.functions, [](const auto& function) { return !function.external; }))},
                           {"generatedFunctionCount", static_cast<std::int64_t>(reports.size())},
                           {"limit", limit ? JsonValue{static_cast<std::int64_t>(*limit)} : JsonValue{}},
                           {"functionOrder", "entryAddressAscending"},
                           {"reports", JsonValue{std::move(reports)}}});
        } catch (const RpcError& error) {
            span.attribute("rpc.error.code", error.code());
            span.fail(error.what());
            throw;
        } catch (const std::exception& error) {
            span.exception("std.exception", error.what());
            throw;
        } catch (...) {
            span.exception("unknown", "Function report generation failed with a non-standard exception");
            throw;
        }
    }

    /// Lists every body interpretation and body-owned name at one function entry.
    /// @param params JSON-RPC parameter object containing `functionId`.
    /// @return Revision-pinned candidate bodies, support state, and the current selection conflict.
    /// @throws RpcError when no project is open or the requested compatibility function is unknown.
    [[nodiscard]] JsonValue function_candidates(const JsonValue& params) const {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto function = context_.find_function(required_string(params, "functionId"));
        const auto listing = context_.facade->function_body_candidates_at(function.key.entry);
        JsonValue::Array candidates;
        candidates.reserve(listing.candidates.size());
        for (const auto& candidate : listing.candidates) {
            JsonValue::Array ranges;
            ranges.reserve(candidate.body.body_ranges.size());
            for (const auto& range : candidate.body.body_ranges)
                ranges.push_back(
                    object({{"start", context_.address_string(core::Address{function.key.entry.space, range.start})},
                            {"endExclusive",
                             context_.address_string(core::Address{function.key.entry.space, range.end_exclusive})}}));
            JsonValue::Array instruction_starts;
            instruction_starts.reserve(candidate.body.instruction_starts.size());
            for (const auto address : candidate.body.instruction_starts)
                instruction_starts.emplace_back(
                    context_.address_string(core::Address{function.key.entry.space, address}));
            JsonValue::Array names;
            names.reserve(candidate.names.size());
            for (const auto& name : candidate.names)
                names.push_back(
                    object({{"hypothesisId", name.id.value()}, {"name", name.name}, {"eligible", name.eligible}}));
            candidates.push_back(object({{"candidateId", candidate.id.value()},
                                         {"eligible", candidate.eligible},
                                         {"bodyRanges", JsonValue{std::move(ranges)}},
                                         {"instructionStarts", JsonValue{std::move(instruction_starts)}},
                                         {"names", JsonValue{std::move(names)}}}));
        }
        JsonValue::Array conflicts;
        conflicts.reserve(listing.selection.conflicting_candidates.size());
        for (const auto& candidate : listing.selection.conflicting_candidates)
            conflicts.emplace_back(candidate.value());
        const JsonValue selected = listing.selection.selected_candidate
                                       ? JsonValue{listing.selection.selected_candidate->value()}
                                       : JsonValue{};
        return object({{"functionId", function.key.entity.value()},
                       {"entry", context_.address_string(function.key.entry)},
                       {"revision", static_cast<std::int64_t>(listing.revision.value)},
                       {"selectedCandidateId", selected},
                       {"conflictingCandidateIds", JsonValue{std::move(conflicts)}},
                       {"candidates", JsonValue{std::move(candidates)}}});
    }

    /// Returns one immutable hypothesis identity and a bounded chunk of its portable payload.
    /// @param params JSON-RPC parameter object containing `hypothesisId` and optional `snapshot`, `cursor`, and
    /// `maxBytes`.
    /// @return Stable record metadata, a snapshot lease, and a Base64 payload page with a leased continuation cursor.
    /// @throws RpcError when the project/record is unavailable, the cursor is malformed or stale, or the page
    /// budget is invalid. Clients restart at the first page after a stale-snapshot error.
    [[nodiscard]] JsonValue hypothesis_get(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.get", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/get"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto hypothesis_id = required_string(params, "hypothesisId");
            std::optional<HypothesisPayloadCursor> cursor;
            std::size_t offset = 0U;
            if (const auto* cursor_value = params.find("cursor"); cursor_value != nullptr) {
                if (!cursor_value->is_string())
                    throw RpcError{-32602, "cursor must be a string returned by hypothesis/get"};
                cursor = parse_hypothesis_payload_cursor(cursor_value->string());
                if (!cursor)
                    throw RpcError{-32602, "cursor is malformed; restart payload retrieval from the first page"};
                if (cursor->hypothesis_id != hypothesis_id)
                    throw RpcError{-32602, "cursor belongs to a different hypothesis"};
                offset = cursor->offset;
            }
            const auto snapshot = resolve_hypothesis_snapshot(
                params, cursor && !cursor->snapshot_id.empty() ? std::optional<std::string_view>{cursor->snapshot_id}
                                                               : std::nullopt);
            const auto& query = snapshot.query;
            const auto revision = query->revision();
            if (cursor && cursor->revision != revision.value)
                throw RpcError{-32009,
                               "Cursor revision does not match its retained snapshot; restart payload retrieval"};

            constexpr std::size_t default_page_bytes = 64U * 1024U;
            constexpr std::size_t maximum_page_bytes = 1024U * 1024U;
            std::size_t page_bytes = default_page_bytes;
            if (const auto* requested = params.find("maxBytes"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 1 || static_cast<std::uint64_t>(*integer) > maximum_page_bytes)
                    throw RpcError{-32602, "maxBytes must be an integer from 1 through 1048576"};
                page_bytes = static_cast<std::size_t>(*integer);
            }

            const auto slice = query->hypothesis_payload_slice(core::HypothesisId{hypothesis_id}, offset, page_bytes);
            if (!slice)
                throw RpcError{-32602, offset == 0U ? "Unknown hypothesis ID"
                                                    : "cursor offset is outside the hypothesis payload"};

            JsonValue::Array required_references;
            required_references.reserve(slice->required_references.size());
            for (const auto& required : slice->required_references)
                required_references.emplace_back(required.value());
            const auto next_offset = offset + slice->chunk_bytes.size();
            const auto next_cursor =
                slice->has_more ? JsonValue{make_hypothesis_cursor_envelope(
                                      snapshot.snapshot_id,
                                      make_hypothesis_payload_cursor(slice->hypothesis_id, revision, next_offset))}
                                : JsonValue{};
            span.attribute("recode.hypothesis.kind", slice->kind);
            span.attribute("recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision.value));
            span.attribute("recode.hypothesis.payload_bytes", static_cast<std::int64_t>(slice->payload_byte_count));
            span.attribute("recode.hypothesis.page_bytes", static_cast<std::int64_t>(slice->chunk_bytes.size()));
            span.attribute("recode.hypothesis.has_next_page", slice->has_more);
            span.result("completed");
            return object({{"hypothesisId", slice->hypothesis_id.value()},
                           {"kind", slice->kind},
                           {"subject", slice->subject.value()},
                           {"scope", slice->scope.value()},
                           {"requiredReferences", JsonValue{std::move(required_references)}},
                           {"revision", static_cast<std::int64_t>(revision.value)},
                           {"snapshotId", snapshot.snapshot_id},
                           {"payloadBytes", static_cast<std::int64_t>(slice->payload_byte_count)},
                           {"payloadOffset", static_cast<std::int64_t>(slice->byte_offset)},
                           {"payloadEncoding", "base64"},
                           {"payloadChunkBase64", base64_encode(slice->chunk_bytes)},
                           {"nextCursor", next_cursor}});
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Hypothesis payload retrieval failed");
            throw;
        }
    }

    /// Returns one bounded page of typed nodes or edges from a retained High CFG/DFG hypothesis.
    /// @param params JSON-RPC object containing `hypothesisId`, `section`, and optional `snapshot`, `cursor`, and
    /// `pageSize`.
    /// @return Typed graph records with a continuation cursor pinned to the exact project revision and section.
    /// @throws RpcError when the graph/section is unavailable, the cursor is stale or foreign, or bounds are invalid.
    [[nodiscard]] JsonValue hypothesis_graph_page(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.graph.page", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/graph/page"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto hypothesis_id = required_string(params, "hypothesisId");
            const auto section = required_string(params, "section");
            const auto section_kind = parse_graph_section(section);
            if (!section_kind)
                throw RpcError{-32602, "section must name a supported High CFG/DFG collection"};

            std::optional<HypothesisGraphPageCursor> cursor;
            std::size_t offset = 0U;
            if (const auto* cursor_value = params.find("cursor"); cursor_value != nullptr) {
                if (!cursor_value->is_string())
                    throw RpcError{-32602, "cursor must be a string returned by hypothesis/graph/page"};
                cursor = parse_hypothesis_graph_cursor(cursor_value->string());
                if (!cursor)
                    throw RpcError{-32602, "cursor is malformed; restart graph retrieval from the first page"};
                if (cursor->hypothesis_id != hypothesis_id || cursor->section != section)
                    throw RpcError{-32602, "cursor belongs to a different graph or section"};
                offset = cursor->offset;
            }
            const auto snapshot = resolve_hypothesis_snapshot(
                params, cursor && !cursor->snapshot_id.empty() ? std::optional<std::string_view>{cursor->snapshot_id}
                                                               : std::nullopt);
            const auto& query = snapshot.query;
            const auto revision = query->revision();
            if (cursor && cursor->revision != revision.value)
                throw RpcError{-32009, "Cursor revision does not match its retained snapshot; restart graph retrieval"};

            constexpr std::size_t default_page_size = 128U;
            constexpr std::size_t maximum_page_size = 256U;
            std::size_t page_size = default_page_size;
            if (const auto* requested = params.find("pageSize"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 1 || static_cast<std::uint64_t>(*integer) > maximum_page_size)
                    throw RpcError{-32602, "pageSize must be an integer from 1 through 256"};
                page_size = static_cast<std::size_t>(*integer);
            }

            const auto page =
                query->hypothesis_graph_page(core::HypothesisId{hypothesis_id}, *section_kind, offset, page_size);
            if (!page) {
                if (page.error().code == core::DiagnosticCode::resource_mismatch)
                    throw RpcError{-32602, page.error().message};
                throw_project_error(page.error());
            }

            JsonValue::Array items;
            items.reserve(page->items.size());
            constexpr std::size_t maximum_page_bytes = 1024U * 1024U;
            constexpr std::size_t response_metadata_reserve = 512U;
            std::size_t encoded_items_bytes = 0U;
            std::size_t resolved_register_name_count = 0U;
            std::size_t register_name_resolution_failure_count = 0U;
            std::map<std::tuple<std::string, std::uint64_t, std::uint32_t>, std::string> register_names_by_storage;
            for (const auto& item : page->items) {
                auto encoded_item = graph_page_item_json(item);
                if (const auto* value = std::get_if<core::HighPcodeValue>(&item);
                    value != nullptr && value->address_space == "register") {
                    // Resolve each exact byte range through Sleigh once per page so names cover registers absent from
                    // the companion native SSA graph without repeatedly taking the decoder lock for aliases.
                    const auto storage = std::tuple{value->address_space, value->offset, value->width_bytes};
                    const auto [register_name, inserted] = register_names_by_storage.try_emplace(storage);
                    if (inserted) {
                        try {
                            register_name->second = context_.facade->register_name(
                                value->address_space, value->offset, value->width_bytes);
                        } catch (const std::exception&) {
                            // Register labels are optional presentation data; a decoder failure must not hide the DFG.
                            ++register_name_resolution_failure_count;
                        }
                    }
                    if (!register_name->second.empty()) {
                        encoded_item.object().emplace("registerName", register_name->second);
                        ++resolved_register_name_count;
                    }
                }
                const auto item_bytes = encoded_item.stringify().size() + 1U;
                if (item_bytes > maximum_page_bytes - response_metadata_reserve - encoded_items_bytes)
                    throw RpcError{
                        -32002, "Structured graph page exceeds 1 MiB; reduce pageSize or use hypothesis/get byte pages "
                                "for a single oversized record"};
                encoded_items_bytes += item_bytes;
                items.push_back(std::move(encoded_item));
            }
            const auto next_offset = offset + page->items.size();
            const auto has_more = next_offset < page->total_items;
            const auto next_cursor =
                has_more ? JsonValue{make_hypothesis_cursor_envelope(
                               snapshot.snapshot_id,
                               make_hypothesis_graph_cursor(hypothesis_id, section, revision.value, next_offset))}
                         : JsonValue{};
            span.attribute("recode.hypothesis.graph_section", section);
            span.attribute("recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision.value));
            span.attribute("recode.hypothesis.graph_offset", static_cast<std::int64_t>(offset));
            span.attribute("recode.hypothesis.graph_item_count", static_cast<std::int64_t>(page->items.size()));
            span.attribute("recode.hypothesis.graph_total_items", static_cast<std::int64_t>(page->total_items));
            span.attribute("recode.hypothesis.graph_page_bytes", static_cast<std::int64_t>(encoded_items_bytes));
            span.attribute("recode.hypothesis.register_name_count",
                           static_cast<std::int64_t>(resolved_register_name_count));
            span.attribute("recode.hypothesis.register_name_resolution_failures",
                           static_cast<std::int64_t>(register_name_resolution_failure_count));
            span.attribute("recode.hypothesis.has_next_page", has_more);
            span.result("completed");
            return object({{"hypothesisId", hypothesis_id},
                           {"section", section},
                           {"revision", static_cast<std::int64_t>(revision.value)},
                           {"snapshotId", snapshot.snapshot_id},
                           {"offset", static_cast<std::int64_t>(offset)},
                           {"totalItems", static_cast<std::int64_t>(page->total_items)},
                           {"items", JsonValue{std::move(items)}},
                           {"nextCursor", next_cursor}});
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Structured hypothesis graph page retrieval failed");
            throw;
        }
    }

    /// Returns access-only field candidates rooted at one supported callee argument endpoint.
    /// @param params JSON-RPC object with `endpointId` and optional snapshot-bound cursor/pageSize.
    /// @return Exact graph-local LOAD/STORE observations, fixed offsets, endpoint provenance, and completeness state.
    /// @throws RpcError when the endpoint is unsupported, stale, malformed, or its page exceeds the response bound.
    [[nodiscard]] JsonValue hypothesis_endpoint_field_accesses(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.endpoint.field_accesses", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/endpoint/field-accesses"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto endpoint_id = required_string(params, "endpointId");
            std::optional<HypothesisEndpointFieldAccessCursor> cursor;
            std::size_t offset = 0U;
            if (const auto* cursor_value = params.find("cursor"); cursor_value != nullptr) {
                if (!cursor_value->is_string())
                    throw RpcError{-32602, "cursor must be a string returned by hypothesis/endpoint/field-accesses"};
                cursor = parse_hypothesis_endpoint_field_access_cursor(cursor_value->string());
                if (!cursor)
                    throw RpcError{-32602, "cursor is malformed; restart the endpoint field-access query"};
                if (cursor->endpoint_id != endpoint_id)
                    throw RpcError{-32602, "cursor belongs to a different ABI endpoint"};
                offset = cursor->offset;
            }
            const auto snapshot = resolve_hypothesis_snapshot(
                params, cursor && !cursor->snapshot_id.empty() ? std::optional<std::string_view>{cursor->snapshot_id}
                                                               : std::nullopt);
            const auto& query = snapshot.query;
            const auto revision = query->revision();
            if (cursor && cursor->revision != revision.value)
                throw RpcError{-32009, "Cursor revision does not match its retained snapshot; restart the query"};

            constexpr std::size_t default_page_size = 128U;
            constexpr std::size_t maximum_page_size = 256U;
            std::size_t page_size = default_page_size;
            if (const auto* requested = params.find("pageSize"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 1 || static_cast<std::uint64_t>(*integer) > maximum_page_size)
                    throw RpcError{-32602, "pageSize must be an integer from 1 through 256"};
                page_size = static_cast<std::size_t>(*integer);
            }

            const auto page =
                query->abi_call_endpoint_field_accesses(core::HypothesisId{endpoint_id}, offset, page_size);
            if (!page) {
                if (page.error().code == core::DiagnosticCode::invalid_argument ||
                    page.error().code == core::DiagnosticCode::resource_mismatch)
                    throw RpcError{-32602, page.error().message};
                throw_project_error(page.error());
            }

            JsonValue::Array items;
            items.reserve(page->candidates.size());
            std::size_t item_bytes = 0U;
            for (const auto& access : page->candidates) {
                auto item = abi_endpoint_field_access_json(access);
                const auto encoded_bytes = item.stringify().size() + 1U;
                if (encoded_bytes > 1024U * 1024U - 512U - item_bytes)
                    throw RpcError{-32002, "Field-access page exceeds 1 MiB; reduce pageSize"};
                item_bytes += encoded_bytes;
                items.push_back(std::move(item));
            }
            const auto next_offset = offset + page->candidates.size();
            const bool has_more = !page->budget_exceeded && next_offset < page->total_items;
            const auto next_cursor =
                has_more ? JsonValue{make_hypothesis_cursor_envelope(
                               snapshot.snapshot_id,
                               make_hypothesis_endpoint_field_access_cursor(endpoint_id, revision.value, next_offset))}
                         : JsonValue{};
            span.attribute("recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision.value));
            span.attribute("recode.field_access.offset", static_cast<std::int64_t>(page->offset));
            span.attribute("recode.field_access.item_count", static_cast<std::int64_t>(page->candidates.size()));
            span.attribute("recode.field_access.total_items", static_cast<std::int64_t>(page->total_items));
            span.attribute("recode.field_access.evidence_complete", page->evidence_complete);
            span.attribute("recode.field_access.budget_exceeded", page->budget_exceeded);
            span.result(page->budget_exceeded     ? "budget_exceeded"
                        : page->evidence_complete ? "complete"
                                                  : "incomplete");
            return object(
                {{"endpointId", endpoint_id},
                 {"revision", static_cast<std::int64_t>(revision.value)},
                 {"snapshotId", snapshot.snapshot_id},
                 {"offset", static_cast<std::int64_t>(page->offset)},
                 {"totalItems", static_cast<std::int64_t>(page->total_items)},
                 {"unresolvedAddressAccessCount", static_cast<std::int64_t>(page->unresolved_address_access_count)},
                 {"evidenceComplete", page->evidence_complete},
                 {"budgetExceeded", page->budget_exceeded},
                 {"items", JsonValue{std::move(items)}},
                 {"nextCursor", next_cursor}});
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("ABI endpoint field-access query failed");
            throw;
        }
    }

    /// Reads durable array-member interpretations derived from one exact ABI argument endpoint.
    /// @param params JSON-RPC object containing `endpointId`, optional `snapshot`, `offset`, and `pageSize`.
    /// @return Revalidated persisted candidates with exact byte widths, signed index strides, unknown extents, and
    /// current grounded eligibility.
    /// @throws RpcError when the endpoint or owner graph is invalid, the snapshot is stale, or a bound is exceeded.
    [[nodiscard]] JsonValue hypothesis_endpoint_array_fields(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.endpoint.array_fields", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/endpoint/array-fields"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto endpoint_id = required_string(params, "endpointId");
            std::size_t offset = 0U;
            if (const auto* requested = params.find("offset"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 0 || static_cast<std::uint64_t>(*integer) > 4096U)
                    throw RpcError{-32602, "offset must be an integer from zero through 4096"};
                offset = static_cast<std::size_t>(*integer);
            }
            constexpr std::size_t default_page_size = 64U;
            constexpr std::size_t maximum_page_size = 256U;
            std::size_t page_size = default_page_size;
            if (const auto* requested = params.find("pageSize"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 1 || static_cast<std::uint64_t>(*integer) > maximum_page_size)
                    throw RpcError{-32602, "pageSize must be an integer from one through 256"};
                page_size = static_cast<std::size_t>(*integer);
            }

            const auto snapshot = resolve_hypothesis_snapshot(params);
            const auto& query = snapshot.query;
            const auto revision = query->revision();
            const core::HypothesisId endpoint_hypothesis_id{endpoint_id};
            const auto endpoint_record = query->hypothesis(endpoint_hypothesis_id);
            if (!endpoint_record || endpoint_record->identity.kind != core::abi_call_endpoint_hypothesis_kind)
                throw RpcError{-32602, "endpointId must identify an ABI argument endpoint hypothesis"};
            const auto endpoint = core::decode_abi_call_endpoint_hypothesis_payload(
                endpoint_record->identity.payload_key);
            if (!endpoint)
                throw_project_error(endpoint.error());

            const auto graph_record = query->hypothesis(endpoint->callee_data_flow_id);
            if (!graph_record || graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind)
                throw RpcError{-32602, "The ABI endpoint does not own a retained callee data-flow graph"};
            const auto callee_graph = core::decode_function_data_flow_graph_payload(graph_record->identity.payload_key);
            if (!callee_graph)
                throw_project_error(callee_graph.error());

            constexpr std::size_t maximum_access_observations = 4096U;
            const auto inferred = core::derive_abi_call_endpoint_array_fields(
                endpoint_hypothesis_id, *endpoint, *callee_graph, endpoint_record->identity.scope,
                maximum_access_observations);
            if (!inferred)
                throw_project_error(inferred.error());

            std::vector<const core::AbiCallEndpointArrayFieldCandidate*> persisted_candidates;
            persisted_candidates.reserve(inferred->candidates.size());
            for (const auto& candidate : inferred->candidates) {
                const auto stored = query->hypothesis(candidate.hypothesis.id);
                // Re-derivation also enumerates conservative proposals that were never durably published.
                if (!stored)
                    continue;
                if (stored->canonical_key != candidate.hypothesis.canonical_key)
                    throw RpcError{-32000, "A persisted array-field identity disagrees with its endpoint evidence"};
                persisted_candidates.push_back(std::addressof(candidate));
            }
            // Do not return persisted-looking prefixes when this endpoint scan cannot prove completeness.
            const auto total_items = inferred->evidence_complete && !inferred->budget_exceeded
                                         ? persisted_candidates.size()
                                         : 0U;
            if (offset > total_items)
                throw RpcError{-32602, "offset exceeds the bounded endpoint array-candidate count"};

            std::set<core::HypothesisId> eligible_hypotheses;
            if (total_items != 0U) {
                for (const auto& id : query->eligible_hypotheses())
                    eligible_hypotheses.emplace(id);
            }
            const auto end = offset + std::min(page_size, total_items - offset);
            JsonValue::Array items;
            items.reserve(end - offset);
            std::size_t encoded_items_bytes = 0U;
            constexpr std::size_t maximum_response_bytes = 1024U * 1024U;
            constexpr std::size_t response_metadata_reserve = 512U;
            for (std::size_t index = offset; index < end; ++index) {
                const auto& candidate = *persisted_candidates[index];
                const auto support_page = query->supporting_derivations(candidate.hypothesis.id, 0U, 64U);
                if (!support_page)
                    throw_project_error(support_page.error());
                const auto payload = core::decode_array_field_hypothesis_payload(
                    candidate.hypothesis.identity.payload_key);
                if (!payload)
                    throw_project_error(payload.error());
                JsonValue::Array dimensions;
                dimensions.reserve(payload->dimensions.size());
                for (const auto& dimension : payload->dimensions)
                    dimensions.push_back(object({{"strideBytes", std::to_string(dimension.stride_bytes)},
                                                 {"extent", dimension.extent
                                                                ? JsonValue{std::to_string(*dimension.extent)}
                                                                : JsonValue{}}}));
                JsonValue::Array supporting_operation_ids;
                supporting_operation_ids.reserve(candidate.access_operation_ids.size());
                for (const auto operation_id : candidate.access_operation_ids)
                    supporting_operation_ids.emplace_back(std::to_string(operation_id));
                auto item = object({{"hypothesisId", candidate.hypothesis.id.value()},
                                    {"eligible", eligible_hypotheses.contains(candidate.hypothesis.id)},
                                    {"dataFlowId", endpoint->callee_data_flow_id.value()},
                                    {"byteOffset", std::to_string(payload->byte_offset)},
                                    {"pointerWidthBytes", static_cast<std::int64_t>(payload->pointer_width_bytes)},
                                    {"accessWidthBytes", static_cast<std::int64_t>(payload->access_width_bytes)},
                                    {"dimensions", JsonValue{std::move(dimensions)}},
                                    {"supportingOperationIds", JsonValue{std::move(supporting_operation_ids)}},
                                    {"supportRecipeCount", static_cast<std::int64_t>(support_page->total_items)}});
                const auto item_bytes = item.stringify().size() + 1U;
                if (item_bytes > maximum_response_bytes - response_metadata_reserve - encoded_items_bytes)
                    throw RpcError{-32002, "Array-field candidate page exceeds 1 MiB; reduce pageSize"};
                encoded_items_bytes += item_bytes;
                items.push_back(std::move(item));
            }
            const auto next_offset = end < total_items ? JsonValue{static_cast<std::int64_t>(end)} : JsonValue{};
            span.attribute("recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision.value));
            span.attribute("recode.hypothesis.array_candidate_count", static_cast<std::int64_t>(end - offset));
            span.attribute("recode.hypothesis.array_candidate_total", static_cast<std::int64_t>(total_items));
            span.attribute("recode.hypothesis.access_observation_count",
                           static_cast<std::int64_t>(inferred->access_observation_count));
            span.attribute("recode.hypothesis.evidence_complete", inferred->evidence_complete);
            span.attribute("recode.hypothesis.budget_exceeded", inferred->budget_exceeded);
            span.result(inferred->budget_exceeded     ? "budget_exceeded"
                        : inferred->evidence_complete ? "complete"
                                                      : "incomplete");
            return object({{"endpointId", endpoint_id},
                           {"revision", static_cast<std::int64_t>(revision.value)},
                           {"snapshotId", snapshot.snapshot_id},
                           {"offset", static_cast<std::int64_t>(offset)},
                           {"totalItems", static_cast<std::int64_t>(total_items)},
                           {"evidenceComplete", inferred->evidence_complete},
                           {"budgetExceeded", inferred->budget_exceeded},
                           {"items", JsonValue{std::move(items)}},
                           {"nextOffset", next_offset}});
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("ABI endpoint array-field query failed");
            throw;
        }
    }

    /// Returns one snapshot-pinned page from the common supported structure-field query.
    /// @param params JSON-RPC object containing a tagged typeOccurrence, abiEndpoint, or dfgNode target and optional
    /// query, traversal, paging, and snapshot controls.
    /// @return Typed field proposals with active recipes, exact SameType routes, applicability guards, and completeness
    /// fingerprints.
    /// @throws RpcError when target identity, query bounds, snapshot lease, or the response byte budget is invalid.
    [[nodiscard]] JsonValue hypothesis_struct_fields(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.struct_fields", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/struct-fields"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};

            const auto* target_value = params.find("target");
            if (target_value == nullptr || !target_value->is_object())
                throw RpcError{-32602, "target must be a tagged typeOccurrence, abiEndpoint, or dfgNode object"};
            const auto target_type = required_string(*target_value, "type");
            const auto target_string = [&](const JsonValue& value, std::string_view key) {
                const auto parsed = required_string(value, key);
                if (parsed.size() > 4096U)
                    throw RpcError{-32602, std::string{key} + " exceeds the 4096-byte field-query limit"};
                return parsed;
            };

            core::StructFieldQueryTarget target;
            JsonValue canonical_target;
            if (target_type == "typeOccurrence") {
                const auto subject = target_string(*target_value, "subject");
                const auto level = target_string(*target_value, "level");
                const auto parse_level = [](std::string_view name) -> std::optional<core::TypeInterpretationLevel> {
                    if (name == "value")
                        return core::TypeInterpretationLevel::value;
                    if (name == "pointer")
                        return core::TypeInterpretationLevel::pointer;
                    if (name == "pointee")
                        return core::TypeInterpretationLevel::pointee;
                    if (name == "qualified_storage")
                        return core::TypeInterpretationLevel::qualified_storage;
                    return std::nullopt;
                };
                const auto parsed_level = parse_level(level);
                if (!parsed_level)
                    throw RpcError{-32602, "target.level must be value, pointer, pointee, or qualified_storage"};
                target = core::TypeOccurrenceRef{core::SubjectRef{subject}, *parsed_level};
                canonical_target = object({{"type", "typeOccurrence"},
                                           {"subject", subject},
                                           {"level", std::string{core::type_interpretation_level_name(*parsed_level)}}});
            } else if (target_type == "abiEndpoint") {
                const auto endpoint_id = target_string(*target_value, "hypothesisId");
                target = core::HypothesisId{endpoint_id};
                canonical_target = object({{"type", "abiEndpoint"}, {"hypothesisId", endpoint_id}});
            } else if (target_type == "dfgNode") {
                const auto data_flow_id = target_string(*target_value, "dataFlowHypothesisId");
                const auto value_id = target_value->find("valueId");
                if (value_id == nullptr || !std::holds_alternative<std::int64_t>(value_id->storage()) ||
                    value_id->integer() < 0 ||
                    static_cast<std::uint64_t>(value_id->integer()) > std::numeric_limits<std::uint32_t>::max())
                    throw RpcError{-32602, "target.valueId must be an integer from zero through 4294967295"};
                const auto graph_value_id = static_cast<std::uint32_t>(value_id->integer());
                target = core::NodeRef{core::HypothesisId{data_flow_id}, graph_value_id};
                canonical_target = object({{"type", "dfgNode"},
                                           {"dataFlowHypothesisId", data_flow_id},
                                           {"valueId", graph_u32(graph_value_id)}});
            } else {
                throw RpcError{-32602, "target.type must be typeOccurrence, abiEndpoint, or dfgNode"};
            }

            const auto optional_bounded_string = [&](std::string_view key) {
                std::string result;
                if (const auto* value = params.find(key); value != nullptr) {
                    if (!value->is_string() || value->string().size() > 4096U)
                        throw RpcError{-32602, std::string{key} + " must be a string no longer than 4096 bytes"};
                    result = value->string();
                }
                return result;
            };
            core::StructFieldQueryOptions options;
            options.scope = core::ScopeRef{optional_bounded_string("scope")};
            options.condition_context = core::ConditionContextRef{optional_bounded_string("conditionContext")};
            if (const auto* composition = params.find("allowContextComposition"); composition != nullptr) {
                const auto* enabled = std::get_if<bool>(&composition->storage());
                if (enabled == nullptr)
                    throw RpcError{-32602, "allowContextComposition must be a boolean"};
                options.allow_context_composition = *enabled;
            }

            const auto bounded_size = [&](std::string_view key, std::size_t fallback, std::size_t minimum,
                                          std::size_t maximum) {
                const auto* requested = params.find(key);
                if (requested == nullptr)
                    return fallback;
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 0 || static_cast<std::uint64_t>(*integer) < minimum ||
                    static_cast<std::uint64_t>(*integer) > maximum)
                    throw RpcError{-32602, std::string{key} + " is outside its supported integer range"};
                return static_cast<std::size_t>(*integer);
            };
            options.offset = bounded_size("offset", 0U, 0U, core::maximum_struct_field_query_candidates);
            options.limit = bounded_size("pageSize", 64U, 1U, 256U);
            options.maximum_type_states = bounded_size("maximumTypeStates", 4096U, 1U,
                                                       core::same_type_query_max_states);
            options.maximum_routes_per_type = bounded_size("maximumRoutesPerType", 32U, 1U,
                                                           core::same_type_query_max_routes_per_target);
            options.maximum_context_roots = bounded_size("maximumContextRoots", 64U, 1U,
                                                         core::maximum_struct_field_query_context_roots);

            const auto snapshot = resolve_hypothesis_snapshot(params);
            const auto revision = snapshot.query->revision();
            const auto page = snapshot.query->struct_fields(std::move(target), options);
            if (!page)
                throw_project_error(page.error());

            const auto precision_name = [](core::GuardPrecision precision) -> std::string_view {
                switch (precision) {
                    case core::GuardPrecision::exact:
                        return "exact";
                    case core::GuardPrecision::necessary_overapproximation:
                        return "necessary_overapproximation";
                    case core::GuardPrecision::unknown:
                        return "unknown";
                }
                return "unknown";
            };
            JsonValue::Array fields;
            fields.reserve(page->fields.size());
            std::size_t encoded_items_bytes = 0U;
            constexpr std::size_t maximum_response_bytes = 1024U * 1024U;
            constexpr std::size_t response_metadata_reserve = 1024U;
            for (const auto& candidate : page->fields) {
                const auto& payload = candidate.payload;
                JsonValue field_type;
                if (payload.field_type)
                    field_type = object({{"subject", payload.field_type->subject.value()},
                                         {"level", std::string{
                                                       core::type_interpretation_level_name(payload.field_type->level)}}});
                JsonValue::Array active_supports;
                active_supports.reserve(candidate.supports.size());
                for (const auto& support : candidate.supports) {
                    JsonValue::Array premises;
                    premises.reserve(support.derivation.premises.size());
                    for (const auto& premise : support.derivation.premises)
                        premises.emplace_back(premise.value());
                    JsonValue::Array activation_ids;
                    activation_ids.reserve(support.active_activations.size());
                    for (const auto& activation : support.active_activations)
                        activation_ids.emplace_back(activation.value());
                    active_supports.push_back(object({{"derivationId", support.derivation.id.value()},
                                                      {"recipeKey", support.derivation.recipe_key},
                                                      {"scope", support.derivation.scope.value()},
                                                      {"premises", JsonValue{std::move(premises)}},
                                                      {"activeActivationIds", JsonValue{std::move(activation_ids)}}}));
                }
                JsonValue::Array type_routes;
                type_routes.reserve(candidate.type_routes.size());
                for (const auto& route : candidate.type_routes) {
                    JsonValue::Array relation_ids;
                    relation_ids.reserve(route.proof.relation_ids.size());
                    for (const auto& relation : route.proof.relation_ids)
                        relation_ids.emplace_back(relation.value());
                    JsonValue::Array relation_contexts;
                    relation_contexts.reserve(route.proof.relation_contexts.size());
                    for (const auto& relation_context : route.proof.relation_contexts)
                        relation_contexts.emplace_back(relation_context.value());
                    JsonValue::Array guards;
                    guards.reserve(route.proof.guard_expressions.size());
                    for (const auto& guard : route.proof.guard_expressions)
                        guards.emplace_back(guard.value());
                    type_routes.push_back(object({{"conditionContext", route.condition_context.value()},
                                                  {"relationIds", JsonValue{std::move(relation_ids)}},
                                                  {"relationContexts", JsonValue{std::move(relation_contexts)}},
                                                  {"guardExpressions", JsonValue{std::move(guards)}},
                                                  {"precision", std::string{precision_name(route.proof.precision)}}}));
                }
                auto field = object({{"hypothesisId", candidate.record.id.value()},
                                     {"kind", candidate.record.identity.kind},
                                     {"subject", candidate.record.identity.subject.value()},
                                     {"scope", candidate.record.identity.scope.value()},
                                     {"typeSubject", payload.type_subject.value()},
                                     {"byteOffset", std::to_string(payload.byte_offset)},
                                     {"storageWidthBytes", static_cast<std::int64_t>(payload.storage_width_bytes)},
                                     {"fieldType", std::move(field_type)},
                                     {"guardExpression", payload.guard_expression
                                                              ? JsonValue{payload.guard_expression->value()}
                                                              : JsonValue{}},
                                     {"guardPrecision", std::string{precision_name(payload.guard_precision)}},
                                     {"conditionContext", payload.condition_context.value()},
                                     {"activeSupports", JsonValue{std::move(active_supports)}},
                                     {"typeRoutes", JsonValue{std::move(type_routes)}}});
                const auto item_bytes = field.stringify().size() + 1U;
                if (item_bytes > maximum_response_bytes - response_metadata_reserve - encoded_items_bytes)
                    throw RpcError{-32002, "Struct-field page exceeds 1 MiB; reduce pageSize"};
                encoded_items_bytes += item_bytes;
                fields.push_back(std::move(field));
            }
            const auto next_offset = page->offset + page->fields.size();
            const auto next_value = next_offset < page->total_items ? JsonValue{static_cast<std::int64_t>(next_offset)}
                                                                    : JsonValue{};
            span.attribute("recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision.value));
            span.attribute("recode.hypothesis.struct_field.offset", static_cast<std::int64_t>(page->offset));
            span.attribute("recode.hypothesis.struct_field.item_count", static_cast<std::int64_t>(page->fields.size()));
            span.attribute("recode.hypothesis.struct_field.total_items", static_cast<std::int64_t>(page->total_items));
            span.attribute("recode.hypothesis.struct_field.complete", page->complete);
            span.attribute("recode.hypothesis.struct_field.enumeration_complete", page->enumeration_complete);
            span.attribute("recode.hypothesis.struct_field.target_type", target_type);
            span.result(page->complete ? "complete" : "incomplete");
            return object({{"target", std::move(canonical_target)},
                           {"revision", static_cast<std::int64_t>(revision.value)},
                           {"snapshotId", snapshot.snapshot_id},
                           {"offset", static_cast<std::int64_t>(page->offset)},
                           {"totalItems", static_cast<std::int64_t>(page->total_items)},
                           {"fields", JsonValue{std::move(fields)}},
                           {"complete", page->complete},
                           {"enumerationComplete", page->enumeration_complete},
                           {"incompleteReason", page->incomplete_reason ? JsonValue{*page->incomplete_reason}
                                                                        : JsonValue{}},
                           {"readSetFingerprint", page->read_set_fingerprint ? JsonValue{*page->read_set_fingerprint}
                                                                            : JsonValue{}},
                           {"enumerationFingerprint", page->enumeration_fingerprint
                                                          ? JsonValue{*page->enumeration_fingerprint}
                                                          : JsonValue{}},
                           {"nextOffset", next_value}});
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Common structure-field query failed");
            throw;
        }
    }

    /// Returns a bounded direct proof page and optionally a resumable depth-limited support tree.
    /// @param params JSON-RPC object containing `hypothesisId`, optional `snapshot`, direct/expansion cursors, and
    /// budgets.
    /// @return Immutable owner metadata, a snapshot lease, direct OR-of-AND recipes, and an optional recursive page.
    /// @throws RpcError when the hypothesis, cursor, page bound, snapshot, or encoded byte budget is invalid.
    [[nodiscard]] JsonValue hypothesis_explain(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.explain", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/explain"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto hypothesis_id = required_string(params, "hypothesisId");
            constexpr std::size_t maximum_depth_limit = 16U;
            constexpr std::size_t default_expansion_page_size = 32U;
            constexpr std::size_t maximum_expansion_page_size = 64U;
            constexpr std::size_t maximum_response_limit = 1024U * 1024U;
            std::size_t maximum_response_bytes = maximum_response_limit;
            if (const auto* requested = params.find("maxBytes"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 1 || static_cast<std::uint64_t>(*integer) > maximum_response_limit)
                    throw RpcError{-32602, "maxBytes must be an integer from 1 through 1048576"};
                maximum_response_bytes = static_cast<std::size_t>(*integer);
            }

            std::optional<std::size_t> requested_max_depth;
            if (const auto* requested = params.find("maxDepth"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 0 || static_cast<std::uint64_t>(*integer) > maximum_depth_limit)
                    throw RpcError{-32602, "maxDepth must be an integer from 0 through 16"};
                requested_max_depth = static_cast<std::size_t>(*integer);
            }
            const auto* expansion_cursor_value = params.find("expansionCursor");
            const bool expansion_requested = requested_max_depth.has_value() || expansion_cursor_value != nullptr;
            std::size_t expansion_page_size = default_expansion_page_size;
            if (const auto* requested = params.find("maxItems"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 1 ||
                    static_cast<std::uint64_t>(*integer) > maximum_expansion_page_size)
                    throw RpcError{-32602, "maxItems must be an integer from 1 through 64"};
                if (!expansion_requested)
                    throw RpcError{-32602, "maxItems requires maxDepth or an expansionCursor"};
                expansion_page_size = static_cast<std::size_t>(*integer);
            }
            std::optional<HypothesisExpansionCursor> expansion_cursor;
            if (expansion_cursor_value != nullptr) {
                if (!expansion_cursor_value->is_string())
                    throw RpcError{-32602, "expansionCursor must be a string returned by hypothesis/explain"};
                expansion_cursor = parse_hypothesis_expansion_cursor(expansion_cursor_value->string());
                if (!expansion_cursor)
                    throw RpcError{-32602, "expansionCursor is malformed; restart explanation from the root"};
                if (expansion_cursor->root_id != hypothesis_id)
                    throw RpcError{-32602, "expansionCursor belongs to a different root hypothesis"};
                if (requested_max_depth && *requested_max_depth != expansion_cursor->max_depth)
                    throw RpcError{-32602, "expansionCursor belongs to a different maxDepth"};
                if (expansion_cursor->frames.empty())
                    throw RpcError{-32602, "expansionCursor contains no pending explanation work"};
            }
            if (expansion_requested && !requested_max_depth && !expansion_cursor)
                throw RpcError{-32602, "maxDepth is required when starting recursive explanation"};
            const auto expansion_max_depth =
                requested_max_depth.value_or(expansion_cursor ? expansion_cursor->max_depth : 0U);
            std::size_t expansion_offset = expansion_cursor ? expansion_cursor->offset : 0U;
            bool expansion_truncated_by_depth = expansion_cursor && expansion_cursor->truncated_by_depth;
            std::vector<HypothesisExpansionFrame> expansion_frames;
            if (expansion_cursor)
                expansion_frames = std::move(expansion_cursor->frames);
            else if (expansion_requested)
                expansion_frames.push_back(
                    HypothesisExpansionFrame{hypothesis_id, 0U, 0U, 0U, HypothesisExpansionPhase::hypothesis});

            std::optional<HypothesisExplainCursor> direct_cursor;
            std::size_t offset = 0U;
            if (const auto* cursor_value = params.find("cursor"); cursor_value != nullptr) {
                if (!cursor_value->is_string())
                    throw RpcError{-32602, "cursor must be a string returned by hypothesis/explain"};
                direct_cursor = parse_hypothesis_explain_cursor(cursor_value->string());
                if (!direct_cursor)
                    throw RpcError{-32602, "cursor is malformed; restart explanation from the first page"};
                if (direct_cursor->hypothesis_id != hypothesis_id)
                    throw RpcError{-32602, "cursor belongs to a different hypothesis"};
                offset = direct_cursor->offset;
            }

            std::optional<std::string_view> cursor_snapshot_id;
            if (expansion_cursor && !expansion_cursor->snapshot_id.empty())
                cursor_snapshot_id = expansion_cursor->snapshot_id;
            if (direct_cursor && !direct_cursor->snapshot_id.empty()) {
                if (cursor_snapshot_id && *cursor_snapshot_id != direct_cursor->snapshot_id)
                    throw RpcError{-32602, "direct and expansion cursors refer to different query epochs"};
                cursor_snapshot_id = direct_cursor->snapshot_id;
            }
            const auto snapshot = resolve_hypothesis_snapshot(params, cursor_snapshot_id);
            const auto& query = snapshot.query;
            const auto revision = query->revision();
            if (expansion_cursor && expansion_cursor->revision != revision.value)
                throw RpcError{-32009, "Recursive explanation cursor revision does not match its retained snapshot"};
            if (direct_cursor && direct_cursor->revision != revision.value)
                throw RpcError{-32009, "Explanation cursor revision does not match its retained snapshot"};

            constexpr std::size_t default_recipe_limit = 16U;
            constexpr std::size_t maximum_recipe_limit = 64U;
            std::size_t recipe_limit = default_recipe_limit;
            if (const auto* requested = params.find("maxRecipes"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 1 || static_cast<std::uint64_t>(*integer) > maximum_recipe_limit)
                    throw RpcError{-32602, "maxRecipes must be an integer from 1 through 64"};
                recipe_limit = static_cast<std::size_t>(*integer);
            }

            // The slice carries only immutable identity metadata, avoiding a full payload copy for a support summary.
            const auto metadata = query->hypothesis_payload_slice(core::HypothesisId{hypothesis_id}, 0U, 1U);
            if (!metadata)
                throw RpcError{-32602, "Unknown hypothesis ID"};
            const auto support_page =
                query->supporting_derivations(core::HypothesisId{hypothesis_id}, offset, recipe_limit);
            if (!support_page)
                throw RpcError{-32602, "cursor offset is outside the hypothesis recipe list"};
            const auto count = support_page->derivation_ids.size();

            // Bound string expansion before constructing recipe JSON; the serializer escapes controls by at most six
            // bytes and leaves other UTF-8 bytes intact.
            std::size_t estimated_response_bytes = 512U;
            /// Adds one non-negative estimate without allowing arithmetic past the protocol's page ceiling.
            /// @param bytes Number of additional encoded bytes reserved in the response estimate.
            /// @return Whether the new estimate remains within the protocol response limit.
            const auto add_estimate = [&](std::size_t bytes) {
                if (estimated_response_bytes > maximum_response_bytes ||
                    bytes > maximum_response_bytes - estimated_response_bytes)
                    return false;
                estimated_response_bytes += bytes;
                return true;
            };
            /// Counts one JSON string's encoded size before its potentially large value is copied into the response.
            /// @param value UTF-8 bytes whose compact JSON representation is estimated.
            /// @return Whether the string fits inside the remaining response budget.
            const auto add_string_estimate = [&](std::string_view value) {
                std::size_t bytes = 2U;
                if (bytes > maximum_response_bytes)
                    return false;
                for (const unsigned char character : value) {
                    const std::size_t extra = character < 0x20U                         ? 6U
                                              : (character == '"' || character == '\\') ? 2U
                                                                                        : 1U;
                    if (extra > maximum_response_bytes - bytes)
                        return false;
                    bytes += extra;
                }
                return add_estimate(bytes);
            };
            bool within_response_budget = add_string_estimate(hypothesis_id) && add_string_estimate(metadata->kind) &&
                                          add_string_estimate(metadata->subject.value()) &&
                                          add_string_estimate(metadata->scope.value());
            for (const auto& owner : metadata->required_references)
                within_response_budget =
                    within_response_budget && add_estimate(1U) && add_string_estimate(owner.value());
            if (!within_response_budget)
                throw RpcError{-32002, "Support explanation metadata exceeds the requested maxBytes limit"};
            JsonValue::Array owner_references;
            owner_references.reserve(metadata->required_references.size());
            for (const auto& owner : metadata->required_references)
                owner_references.emplace_back(owner.value());

            std::size_t encoded_recipe_bytes = 0U;
            std::size_t active_assertion_count = 0U;
            JsonValue::Array recipes;
            recipes.reserve(count);
            for (const auto& derivation_id : support_page->derivation_ids) {
                const auto recipe = query->derivation(derivation_id);
                if (!recipe || recipe->conclusion.value() != hypothesis_id)
                    throw RpcError{-32000, "The pinned support index refers to a missing or mismatched recipe"};
                const auto active_ids = query->active_activations_of(recipe->id);
                // A conservative per-row reserve covers field names, commas, array delimiters, and bounded numbers.
                bool recipe_within_budget = add_estimate(512U) && add_string_estimate(recipe->id.value()) &&
                                            add_string_estimate(recipe->recipe_key) &&
                                            add_string_estimate(recipe->scope.value());
                for (const auto& premise : recipe->premises)
                    recipe_within_budget =
                        recipe_within_budget && add_estimate(1U) && add_string_estimate(premise.value());
                for (const auto& activation : active_ids)
                    recipe_within_budget =
                        recipe_within_budget && add_estimate(1U) && add_string_estimate(activation.value());
                if (!recipe_within_budget)
                    throw RpcError{
                        -32002,
                        "Support explanation page exceeds maxBytes; reduce maxRecipes or inspect fewer recipes"};
                JsonValue::Array premises;
                premises.reserve(recipe->premises.size());
                for (const auto& premise : recipe->premises)
                    premises.emplace_back(premise.value());
                active_assertion_count += active_ids.size();
                JsonValue::Array active_activations;
                active_activations.reserve(active_ids.size());
                for (const auto& activation : active_ids)
                    active_activations.emplace_back(activation.value());
                auto item = object({{"derivationId", recipe->id.value()},
                                    {"recipeKey", recipe->recipe_key},
                                    {"scope", recipe->scope.value()},
                                    {"premises", JsonValue{std::move(premises)}},
                                    {"activeActivationIds", JsonValue{std::move(active_activations)}}});
                const auto item_bytes = item.stringify().size() + 1U;
                encoded_recipe_bytes += item_bytes;
                recipes.push_back(std::move(item));
            }

            const auto next_offset = offset + count;
            const auto has_more = next_offset < support_page->total_items;
            if (has_more && (!add_estimate(64U) || !add_string_estimate(hypothesis_id)))
                throw RpcError{-32002, "Support explanation cursor exceeds the requested maxBytes limit"};
            const auto next_cursor =
                has_more ? JsonValue{make_hypothesis_cursor_envelope(
                               snapshot.snapshot_id,
                               make_hypothesis_explain_cursor(hypothesis_id, revision.value, next_offset))}
                         : JsonValue{};
            auto response = object({{"hypothesisId", hypothesis_id},
                                    {"kind", metadata->kind},
                                    {"subject", metadata->subject.value()},
                                    {"scope", metadata->scope.value()},
                                    {"ownerReferences", JsonValue{std::move(owner_references)}},
                                    {"revision", static_cast<std::int64_t>(revision.value)},
                                    {"snapshotId", snapshot.snapshot_id},
                                    {"offset", static_cast<std::int64_t>(offset)},
                                    {"totalRecipes", static_cast<std::int64_t>(support_page->total_items)},
                                    {"recipes", JsonValue{std::move(recipes)}},
                                    {"complete", !has_more},
                                    {"nextCursor", next_cursor}});

            const auto base_response_bytes = response.stringify().size();
            if (base_response_bytes > maximum_response_bytes)
                throw RpcError{-32002, "Support explanation page exceeds the requested maxBytes limit"};

            if (expansion_requested) {
                estimated_response_bytes = base_response_bytes;
                if (!add_estimate(256U))
                    throw RpcError{-32002, "Recursive explanation page exceeds the requested maxBytes limit"};
                const auto eligible_hypotheses = query->eligible_hypotheses();
                JsonValue::Array expansion_items;
                expansion_items.reserve(expansion_page_size);

                while (!expansion_frames.empty()) {
                    auto& frame = expansion_frames.back();
                    // Emit each proposition once before visiting its alternatives so the row stream is pre-order.
                    if (frame.phase == HypothesisExpansionPhase::hypothesis) {
                        if (expansion_items.size() >= expansion_page_size)
                            break;
                        const auto branch =
                            query->hypothesis_payload_slice(core::HypothesisId{frame.hypothesis_id}, 0U, 1U);
                        if (!branch)
                            throw RpcError{-32000, "A pinned explanation premise references a missing hypothesis"};
                        bool branch_fits = add_estimate(192U) && add_string_estimate(branch->hypothesis_id.value()) &&
                                           add_string_estimate(branch->kind) &&
                                           add_string_estimate(branch->subject.value()) &&
                                           add_string_estimate(branch->scope.value());
                        for (const auto& owner : branch->required_references)
                            branch_fits = branch_fits && add_estimate(1U) && add_string_estimate(owner.value());
                        if (!branch_fits)
                            throw RpcError{-32002,
                                           "Recursive hypothesis item exceeds maxBytes; reduce maxItems or owners"};
                        JsonValue::Array branch_owners;
                        branch_owners.reserve(branch->required_references.size());
                        for (const auto& owner : branch->required_references)
                            branch_owners.emplace_back(owner.value());
                        expansion_items.emplace_back(object(
                            {{"recordType", "hypothesis"},
                             {"hypothesisId", branch->hypothesis_id.value()},
                             {"depth", static_cast<std::int64_t>(frame.depth)},
                             {"kind", branch->kind},
                             {"subject", branch->subject.value()},
                             {"scope", branch->scope.value()},
                             {"ownerReferences", JsonValue{std::move(branch_owners)}},
                             {"eligible", std::ranges::binary_search(eligible_hypotheses, branch->hypothesis_id)}}));
                        frame.phase = HypothesisExpansionPhase::recipe;
                        continue;
                    }

                    // Query alternatives one at a time so a page boundary can resume at the exact stable recipe ID.
                    if (frame.phase == HypothesisExpansionPhase::recipe) {
                        const auto recipe_page = query->supporting_derivations(core::HypothesisId{frame.hypothesis_id},
                                                                               frame.next_recipe_offset, 1U);
                        if (!recipe_page)
                            throw RpcError{-32000, "The pinned explanation recipe offset is inconsistent"};
                        if (recipe_page->derivation_ids.empty()) {
                            // Exhausted branches are removed before returning a cursor, avoiding empty continuation
                            // pages.
                            expansion_frames.pop_back();
                            continue;
                        }
                        if (expansion_items.size() >= expansion_page_size)
                            break;
                        const auto recipe = query->derivation(recipe_page->derivation_ids.front());
                        if (!recipe || recipe->conclusion.value() != frame.hypothesis_id)
                            throw RpcError{-32000, "The pinned support index refers to a missing or mismatched recipe"};
                        const auto activations = query->active_activations_of(recipe->id);
                        // Keep evidence IDs visible at the boundary but do not claim that their support was expanded.
                        const bool depth_limited = frame.depth >= expansion_max_depth && !recipe->premises.empty();
                        bool recipe_fits = add_estimate(384U) && add_string_estimate(recipe->id.value()) &&
                                           add_string_estimate(recipe->conclusion.value()) &&
                                           add_string_estimate(recipe->recipe_key) &&
                                           add_string_estimate(recipe->scope.value());
                        for (const auto& premise : recipe->premises)
                            recipe_fits = recipe_fits && add_estimate(1U) && add_string_estimate(premise.value());
                        for (const auto& activation : activations)
                            recipe_fits = recipe_fits && add_estimate(1U) && add_string_estimate(activation.value());
                        if (!recipe_fits)
                            throw RpcError{
                                -32002,
                                "Recursive recipe item exceeds maxBytes; reduce maxItems or inspect fewer premises"};
                        JsonValue::Array premises;
                        premises.reserve(recipe->premises.size());
                        for (const auto& premise : recipe->premises)
                            premises.emplace_back(premise.value());
                        JsonValue::Array active_ids;
                        active_ids.reserve(activations.size());
                        for (const auto& activation : activations)
                            active_ids.emplace_back(activation.value());
                        expansion_items.emplace_back(object({{"recordType", "derivation"},
                                                             {"derivationId", recipe->id.value()},
                                                             {"conclusionHypothesisId", recipe->conclusion.value()},
                                                             {"depth", static_cast<std::int64_t>(frame.depth)},
                                                             {"recipeKey", recipe->recipe_key},
                                                             {"scope", recipe->scope.value()},
                                                             {"premises", JsonValue{std::move(premises)}},
                                                             {"activeActivationIds", JsonValue{std::move(active_ids)}},
                                                             {"depthLimited", depth_limited}}));
                        ++frame.next_recipe_offset;
                        frame.next_premise_offset = 0U;
                        if (depth_limited) {
                            expansion_truncated_by_depth = true;
                            // Continue with sibling alternatives while preserving the explicit incompleteness flag.
                            frame.phase = HypothesisExpansionPhase::recipe;
                        } else if (recipe->premises.empty()) {
                            frame.phase = HypothesisExpansionPhase::recipe;
                        } else {
                            frame.phase = HypothesisExpansionPhase::premise;
                        }
                        continue;
                    }

                    if (frame.next_recipe_offset == 0U)
                        throw RpcError{-32000, "The pinned explanation cursor has an invalid premise phase"};
                    // Re-read the immutable current recipe instead of copying the whole proof graph into the cursor.
                    const auto current_recipe_page = query->supporting_derivations(
                        core::HypothesisId{frame.hypothesis_id}, frame.next_recipe_offset - 1U, 1U);
                    if (!current_recipe_page || current_recipe_page->derivation_ids.size() != 1U)
                        throw RpcError{-32000, "The pinned explanation cursor lost its current recipe"};
                    const auto current_recipe = query->derivation(current_recipe_page->derivation_ids.front());
                    if (!current_recipe || current_recipe->conclusion.value() != frame.hypothesis_id)
                        throw RpcError{-32000, "The pinned support index refers to a missing or mismatched recipe"};
                    if (frame.next_premise_offset >= current_recipe->premises.size()) {
                        frame.phase = HypothesisExpansionPhase::recipe;
                        frame.next_premise_offset = 0U;
                        continue;
                    }
                    if (expansion_items.size() >= expansion_page_size)
                        break;
                    const auto premise_id = current_recipe->premises[frame.next_premise_offset++];
                    const auto child_depth = frame.depth + 1U;
                    expansion_frames.push_back(HypothesisExpansionFrame{premise_id.value(), child_depth, 0U, 0U,
                                                                        HypothesisExpansionPhase::hypothesis});
                }

                const auto expanded_item_count = expansion_items.size();
                const auto maximum_offset = static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max());
                if (expansion_offset > maximum_offset || expanded_item_count > maximum_offset - expansion_offset)
                    throw RpcError{-32002, "Recursive explanation offset exceeds the supported integer range"};
                const auto expansion_has_more = !expansion_frames.empty();
                const auto expansion_complete = !expansion_has_more && !expansion_truncated_by_depth;
                JsonValue expansion_next_cursor;
                if (expansion_has_more) {
                    const auto cursor_offset = expansion_offset + expanded_item_count;
                    const auto cursor = make_hypothesis_cursor_envelope(
                        snapshot.snapshot_id, make_hypothesis_expansion_cursor(
                                                  hypothesis_id, revision.value, expansion_max_depth, cursor_offset,
                                                  expansion_truncated_by_depth, expansion_frames));
                    if (!add_estimate(128U) || !add_string_estimate(cursor))
                        throw RpcError{-32002, "Recursive explanation cursor exceeds the requested maxBytes limit"};
                    expansion_next_cursor = JsonValue{cursor};
                }
                response.object().emplace("expansion",
                                          object({{"maxDepth", static_cast<std::int64_t>(expansion_max_depth)},
                                                  {"offset", static_cast<std::int64_t>(expansion_offset)},
                                                  {"items", JsonValue{std::move(expansion_items)}},
                                                  {"complete", expansion_complete},
                                                  {"truncatedByDepth", expansion_truncated_by_depth},
                                                  {"nextCursor", expansion_next_cursor}}));
                span.attribute("recode.hypothesis.expansion_depth_limit",
                               static_cast<std::int64_t>(expansion_max_depth));
                span.attribute("recode.hypothesis.expansion_item_count",
                               static_cast<std::int64_t>(expanded_item_count));
                span.attribute("recode.hypothesis.expansion_truncated_by_depth", expansion_truncated_by_depth);
                span.attribute("recode.hypothesis.expansion_complete", expansion_complete);
            }

            const auto exact_response_bytes = response.stringify().size();
            if (exact_response_bytes > maximum_response_bytes)
                throw RpcError{-32002, "Support explanation page exceeds the requested maxBytes limit"};
            span.attribute("recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision.value));
            span.attribute("recode.hypothesis.support_recipe_count", static_cast<std::int64_t>(count));
            span.attribute("recode.hypothesis.support_total_recipe_count",
                           static_cast<std::int64_t>(support_page->total_items));
            span.attribute("recode.hypothesis.active_assertion_count",
                           static_cast<std::int64_t>(active_assertion_count));
            span.attribute("recode.hypothesis.explanation_complete", !has_more);
            span.attribute("recode.hypothesis.explanation_page_bytes", static_cast<std::int64_t>(exact_response_bytes));
            span.attribute("recode.hypothesis.recipe_item_bytes", static_cast<std::int64_t>(encoded_recipe_bytes));
            span.result("completed");
            return response;
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Hypothesis support explanation failed");
            throw;
        }
    }

    /// Returns one bounded page of direct ownership or proof-premise dependencies for a hypothesis.
    /// @param params JSON-RPC object containing `hypothesisId`, `mode`, and optional `snapshot`, `cursor`, and
    /// `pageSize`.
    /// @return Stable direct references from one project revision with a cursor when more rows remain.
    /// @throws RpcError when the project, hypothesis, mode, cursor, page bounds, or response budget is invalid.
    [[nodiscard]] JsonValue hypothesis_dependencies(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.dependencies", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/dependencies"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto hypothesis_id = required_string(params, "hypothesisId");
            const auto mode = required_string(params, "mode");
            const auto mode_value = parse_hypothesis_dependency_mode(mode);
            if (!mode_value)
                throw RpcError{-32602, "mode must be ownership, premises, or dependents"};
            std::optional<HypothesisDependencyCursor> cursor;
            std::size_t offset = 0U;
            if (const auto* cursor_value = params.find("cursor"); cursor_value != nullptr) {
                if (!cursor_value->is_string())
                    throw RpcError{-32602, "cursor must be a string returned by hypothesis/dependencies"};
                cursor = parse_hypothesis_dependency_cursor(cursor_value->string());
                if (!cursor)
                    throw RpcError{-32602, "cursor is malformed; restart dependencies from the first page"};
                if (cursor->hypothesis_id != hypothesis_id || cursor->mode != mode)
                    throw RpcError{-32602, "cursor belongs to a different hypothesis or dependency mode"};
                offset = cursor->offset;
            }
            const auto snapshot = resolve_hypothesis_snapshot(
                params, cursor && !cursor->snapshot_id.empty() ? std::optional<std::string_view>{cursor->snapshot_id}
                                                               : std::nullopt);
            const auto& query = snapshot.query;
            const auto revision = query->revision();
            if (cursor && cursor->revision != revision.value)
                throw RpcError{-32009, "Cursor revision does not match its retained snapshot; restart dependencies"};

            constexpr std::size_t default_page_size = 32U;
            constexpr std::size_t maximum_page_size = 64U;
            std::size_t page_size = default_page_size;
            if (const auto* requested = params.find("pageSize"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 1 || static_cast<std::uint64_t>(*integer) > maximum_page_size)
                    throw RpcError{-32602, "pageSize must be an integer from 1 through 64"};
                page_size = static_cast<std::size_t>(*integer);
            }

            const auto metadata = query->hypothesis_payload_slice(core::HypothesisId{hypothesis_id}, 0U, 1U);
            if (!metadata)
                throw RpcError{-32602, "Unknown hypothesis ID"};
            const auto page =
                query->hypothesis_dependencies(core::HypothesisId{hypothesis_id}, *mode_value, offset, page_size);
            if (!page)
                throw RpcError{-32602, page.error().message};

            constexpr std::size_t maximum_response_bytes = 1024U * 1024U;
            std::size_t estimated_response_bytes = 512U;
            /// Adds a bounded estimate while preventing arithmetic from exceeding the response ceiling.
            /// @param bytes Number of estimated encoded bytes to reserve.
            /// @return Whether the estimate remains within the 1 MiB response limit.
            const auto add_estimate = [&](std::size_t bytes) {
                if (bytes > maximum_response_bytes - estimated_response_bytes)
                    return false;
                estimated_response_bytes += bytes;
                return true;
            };
            /// Reserves a conservative compact-JSON size for an ID before copying it into a response object.
            /// @param value Opaque UTF-8 identity included in the page.
            /// @return Whether this string fits within the remaining encoded response budget.
            const auto add_string_estimate = [&](std::string_view value) {
                std::size_t bytes = 2U;
                for (const unsigned char character : value) {
                    const std::size_t extra = character < 0x20U                         ? 6U
                                              : (character == '"' || character == '\\') ? 2U
                                                                                        : 1U;
                    if (extra > maximum_response_bytes - bytes)
                        return false;
                    bytes += extra;
                }
                return add_estimate(bytes);
            };
            bool within_response_budget = add_string_estimate(hypothesis_id) && add_string_estimate(mode);
            for (const auto& item : page->items) {
                // Reserve space for the exact identity fields selected by this relation's discriminated row.
                const bool item_fits = std::visit(
                    [&](const auto& dependency) {
                        using Item = std::remove_cvref_t<decltype(dependency)>;
                        if constexpr (std::is_same_v<Item, core::OwnedHypothesisDependency>)
                            return add_estimate(80U) && add_string_estimate(dependency.child_id.value());
                        else if constexpr (std::is_same_v<Item, core::PremiseRecipeDependency>)
                            return add_estimate(80U) && add_string_estimate(dependency.derivation_id.value());
                        else
                            return add_estimate(112U) && add_string_estimate(dependency.derivation_id.value()) &&
                                   add_string_estimate(dependency.conclusion_id.value());
                    },
                    item);
                within_response_budget = within_response_budget && item_fits;
            }
            const auto next_offset = offset + page->items.size();
            const auto has_more = next_offset < page->total_items;
            if (has_more)
                within_response_budget = within_response_budget && add_estimate(96U) &&
                                         add_string_estimate(hypothesis_id) && add_string_estimate(mode);
            if (!within_response_budget)
                throw RpcError{-32002, "Hypothesis dependency page exceeds the 1 MiB response limit"};

            JsonValue::Array items;
            items.reserve(page->items.size());
            for (const auto& item : page->items) {
                // Keep ownership, concluding alternatives, and reverse evidence uses distinct on the wire.
                items.push_back(std::visit(
                    [](const auto& dependency) -> JsonValue {
                        using Item = std::remove_cvref_t<decltype(dependency)>;
                        if constexpr (std::is_same_v<Item, core::OwnedHypothesisDependency>)
                            return object(
                                {{"recordType", "ownedHypothesis"}, {"hypothesisId", dependency.child_id.value()}});
                        else if constexpr (std::is_same_v<Item, core::PremiseRecipeDependency>)
                            return object(
                                {{"recordType", "premiseRecipe"}, {"derivationId", dependency.derivation_id.value()}});
                        else
                            return object({{"recordType", "premiseDependent"},
                                           {"derivationId", dependency.derivation_id.value()},
                                           {"conclusionHypothesisId", dependency.conclusion_id.value()}});
                    },
                    item));
            }
            const auto next_cursor =
                has_more ? JsonValue{make_hypothesis_cursor_envelope(
                               snapshot.snapshot_id,
                               make_hypothesis_dependency_cursor(hypothesis_id, mode, revision.value, next_offset))}
                         : JsonValue{};
            auto response = object({{"hypothesisId", hypothesis_id},
                                    {"mode", mode},
                                    {"revision", static_cast<std::int64_t>(revision.value)},
                                    {"snapshotId", snapshot.snapshot_id},
                                    {"offset", static_cast<std::int64_t>(offset)},
                                    {"totalItems", static_cast<std::int64_t>(page->total_items)},
                                    {"items", JsonValue{std::move(items)}},
                                    {"nextCursor", next_cursor}});
            const auto exact_response_bytes = response.stringify().size();
            if (exact_response_bytes > maximum_response_bytes)
                throw RpcError{-32002, "Hypothesis dependency page exceeds the 1 MiB response limit"};
            span.attribute("recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision.value));
            span.attribute("recode.hypothesis.dependency_mode", mode);
            span.attribute("recode.hypothesis.dependency_page_count", static_cast<std::int64_t>(page->items.size()));
            span.attribute("recode.hypothesis.dependency_total_count", static_cast<std::int64_t>(page->total_items));
            span.attribute("recode.hypothesis.dependency_page_bytes", static_cast<std::int64_t>(exact_response_bytes));
            span.result(has_more ? "page" : "complete");
            return response;
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Hypothesis dependency page retrieval failed");
            throw;
        }
    }

    /// Returns a bounded one-hop provenance neighborhood from one immutable hypothesis snapshot.
    /// @param params JSON-RPC object containing `focusType`, `focusId`, `relation`, and optional page controls.
    /// @return Deduplicated stable hypothesis/derivation nodes, typed edges, and relation-specific cursors.
    /// @throws RpcError when the focus, relation, snapshot, cursor, or requested bounds are invalid.
    [[nodiscard]] JsonValue hypothesis_graph_neighborhood(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.graph.neighborhood", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/graph/neighborhood"};
        try {
            const auto focus_type = required_string(params, "focusType");
            const auto focus_id = required_string(params, "focusId");
            const auto relation = required_string(params, "relation");
            const bool hypothesis_focus = focus_type == "hypothesis";
            const bool derivation_focus = focus_type == "derivation";
            if ((!hypothesis_focus && !derivation_focus) || focus_id.empty())
                throw RpcError{-32602, "focusType must be hypothesis or derivation and focusId must be non-empty"};
            if ((hypothesis_focus && relation != "all" && relation != "supports" && relation != "dependents" &&
                 relation != "ownership") ||
                (derivation_focus && relation != "premises"))
                throw RpcError{-32602, "relation is not available for this focus type"};

            constexpr std::size_t default_page_size = 8U;
            constexpr std::size_t maximum_page_size = 24U;
            std::size_t page_size = default_page_size;
            if (const auto* requested = params.find("pageSize"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 1 || static_cast<std::uint64_t>(*integer) > maximum_page_size)
                    throw RpcError{-32602, "pageSize must be an integer from 1 through 24"};
                page_size = static_cast<std::size_t>(*integer);
            }

            std::optional<HypothesisGraphNeighborhoodCursor> cursor;
            if (const auto* cursor_value = params.find("cursor"); cursor_value != nullptr) {
                if (!cursor_value->is_string())
                    throw RpcError{-32602, "cursor must be a string returned by hypothesis/graph/neighborhood"};
                cursor = parse_hypothesis_graph_neighborhood_cursor(cursor_value->string());
                if (!cursor)
                    throw RpcError{-32602, "cursor is malformed; restart this neighborhood relation"};
                if (cursor->focus_type != focus_type || cursor->focus_id != focus_id || cursor->relation != relation)
                    throw RpcError{-32602, "cursor belongs to a different focus or relation"};
            }
            if (relation == "all" && cursor)
                throw RpcError{-32602, "the all relation is an initial bundle; continue its relation pages separately"};

            const auto snapshot = resolve_hypothesis_snapshot(
                params, cursor ? std::optional<std::string_view>{cursor->snapshot_id} : std::nullopt);
            const auto& query = snapshot.query;
            const auto revision = query->revision();
            if (cursor && cursor->revision != revision.value)
                throw RpcError{-32009, "Cursor revision does not match its retained snapshot; restart neighborhood"};
            const std::size_t offset = cursor ? cursor->offset : 0U;

            JsonValue::Array nodes;
            JsonValue::Array edges;
            JsonValue::Array relation_pages;
            std::map<std::string, bool> emitted_nodes;
            std::map<std::string, bool> emitted_edges;
            /// Adds one hypothesis's identity-only view; payload bytes remain on the existing bounded get endpoint.
            /// @param id Stable public hypothesis identity resolved inside the retained query epoch.
            /// @return Whether the hypothesis could be resolved and was emitted or had already been emitted.
            const auto add_hypothesis = [&](const core::HypothesisId& id) {
                const auto public_id = id.value();
                const auto node_key = "hypothesis:" + public_id;
                if (emitted_nodes.contains(node_key))
                    return true;
                const auto record = query->hypothesis(id);
                const auto payload = query->hypothesis_payload_slice(id, 0U, 1U);
                if (!record || !payload)
                    return false;
                JsonValue::Array required_references;
                required_references.reserve(record->identity.required_references.size());
                for (const auto& required : record->identity.required_references)
                    required_references.emplace_back(required.value());
                nodes.push_back(object({{"nodeType", "hypothesis"},
                                        {"hypothesisId", public_id},
                                        {"kind", record->identity.kind},
                                        {"subject", record->identity.subject.value()},
                                        {"scope", record->identity.scope.value()},
                                        {"requiredReferences", JsonValue{std::move(required_references)}},
                                        {"payloadBytes", static_cast<std::int64_t>(payload->payload_byte_count)},
                                        {"eligibility", "unknown"}}));
                emitted_nodes.emplace(node_key, true);
                return true;
            };
            /// Adds a derivation summary without copying its full premise collection into each graph response.
            /// @param id Stable public derivation identity resolved from the same immutable epoch.
            /// @return Whether the derivation was resolved and emitted or had already been emitted.
            const auto add_derivation = [&](const core::DerivationId& id) {
                const auto public_id = id.value();
                const auto node_key = "derivation:" + public_id;
                if (emitted_nodes.contains(node_key))
                    return true;
                const auto record = query->derivation(id);
                if (!record)
                    return false;
                const auto active_count = query->active_activations_of(id).size();
                nodes.push_back(object({{"nodeType", "derivation"},
                                        {"derivationId", public_id},
                                        {"conclusionHypothesisId", record->conclusion.value()},
                                        {"recipeKey", record->recipe_key},
                                        {"scope", record->scope.value()},
                                        {"premiseCount", static_cast<std::int64_t>(record->premises.size())},
                                        {"activeActivationCount", static_cast<std::int64_t>(active_count)},
                                        {"state", active_count == 0U ? "inactive" : "active"}}));
                emitted_nodes.emplace(node_key, true);
                return true;
            };
            /// Emits each typed relationship once even when records occur in several returned relation pages.
            /// @param sourceType Type discriminator for the directed edge's source.
            /// @param sourceId Stable source identity.
            /// @param targetType Type discriminator for the directed edge's target.
            /// @param targetId Stable target identity.
            /// @param edgeRelation Meaning carried by the backend relationship.
            const auto add_edge = [&](std::string_view source_type, std::string_view source_id,
                                      std::string_view target_type, std::string_view target_id,
                                      std::string_view edge_relation) {
                const std::string edge_key = std::string{source_type} + ":" + std::string{source_id} + ">" +
                                             std::string{target_type} + ":" + std::string{target_id} + ":" +
                                             std::string{edge_relation};
                if (!emitted_edges.emplace(edge_key, true).second)
                    return;
                edges.push_back(object({{"sourceType", std::string{source_type}},
                                        {"sourceId", std::string{source_id}},
                                        {"targetType", std::string{target_type}},
                                        {"targetId", std::string{target_id}},
                                        {"relation", std::string{edge_relation}}}));
            };
            /// Records the count and continuation token for a paged direct relation.
            /// @param relation_name Direct index being represented by this result row.
            /// @param total Number of available items in the retained relation index.
            /// @param item_count Number of items returned at the current offset.
            const auto add_relation_page = [&](std::string_view relation_name, std::size_t total,
                                               std::size_t item_count) {
                const auto next_offset = offset + item_count;
                const bool has_more = next_offset < total;
                JsonValue next_cursor;
                if (has_more) {
                    const auto inner = make_hypothesis_graph_neighborhood_cursor(focus_type, relation_name, focus_id,
                                                                                 revision.value, next_offset);
                    next_cursor = JsonValue{make_hypothesis_cursor_envelope(snapshot.snapshot_id, inner)};
                }
                relation_pages.push_back(object({{"relation", std::string{relation_name}},
                                                 {"offset", static_cast<std::int64_t>(offset)},
                                                 {"totalItems", static_cast<std::int64_t>(total)},
                                                 {"nextCursor", next_cursor}}));
            };

            if (hypothesis_focus) {
                const auto focus = core::HypothesisId{focus_id};
                if (!add_hypothesis(focus))
                    throw RpcError{-32602, "Unknown hypothesis ID"};
                const auto emit_hypothesis_relation = [&](std::string_view relation_name) {
                    if (relation_name == "supports") {
                        const auto page = query->supporting_derivations(focus, offset, page_size);
                        if (!page)
                            throw RpcError{-32602, page.error().message};
                        for (const auto& derivation_id : page->derivation_ids) {
                            if (!add_derivation(derivation_id))
                                throw RpcError{-32000, "A support recipe could not be resolved in its snapshot"};
                            add_edge("derivation", derivation_id.value(), "hypothesis", focus_id, "conclusion");
                        }
                        add_relation_page(relation_name, page->total_items, page->derivation_ids.size());
                    } else {
                        const auto mode = relation_name == "ownership" ? core::HypothesisDependencyMode::ownership
                                                                       : core::HypothesisDependencyMode::dependents;
                        const auto page = query->hypothesis_dependencies(focus, mode, offset, page_size);
                        if (!page)
                            throw RpcError{-32602, page.error().message};
                        for (const auto& item : page->items) {
                            if (const auto* owned = std::get_if<core::OwnedHypothesisDependency>(&item)) {
                                if (!add_hypothesis(owned->child_id))
                                    throw RpcError{-32000, "An owned hypothesis could not be resolved in its snapshot"};
                                add_edge("hypothesis", focus_id, "hypothesis", owned->child_id.value(), "owner");
                            } else if (const auto* dependent = std::get_if<core::PremiseDependentDependency>(&item)) {
                                if (!add_derivation(dependent->derivation_id) ||
                                    !add_hypothesis(dependent->conclusion_id))
                                    throw RpcError{-32000, "A dependent recipe could not be resolved in its snapshot"};
                                add_edge("hypothesis", focus_id, "derivation", dependent->derivation_id.value(),
                                         "premise");
                                add_edge("derivation", dependent->derivation_id.value(), "hypothesis",
                                         dependent->conclusion_id.value(), "conclusion");
                            }
                        }
                        add_relation_page(relation_name, page->total_items, page->items.size());
                    }
                };
                if (relation == "all") {
                    emit_hypothesis_relation("supports");
                    emit_hypothesis_relation("dependents");
                    emit_hypothesis_relation("ownership");
                } else {
                    emit_hypothesis_relation(relation);
                }
            } else {
                const auto derivation_id = core::DerivationId{focus_id};
                if (!add_derivation(derivation_id))
                    throw RpcError{-32602, "Unknown derivation ID"};
                const auto record = query->derivation(derivation_id);
                if (!record || !add_hypothesis(record->conclusion))
                    throw RpcError{-32000, "The derivation conclusion could not be resolved in its snapshot"};
                if (offset > record->premises.size())
                    throw RpcError{-32602, "cursor offset exceeds the derivation's premise count"};
                add_edge("derivation", focus_id, "hypothesis", record->conclusion.value(), "conclusion");
                const auto end = offset + std::min(page_size, record->premises.size() - offset);
                for (std::size_t index = offset; index < end; ++index) {
                    const auto& premise = record->premises[index];
                    if (!add_hypothesis(premise))
                        throw RpcError{-32000, "A derivation premise could not be resolved in its snapshot"};
                    add_edge("hypothesis", premise.value(), "derivation", focus_id, "premise");
                }
                add_relation_page("premises", record->premises.size(), end - offset);
            }

            const auto graph_node_count = nodes.size();
            const auto graph_edge_count = edges.size();
            auto response = object({{"focusType", focus_type},
                                    {"focusId", focus_id},
                                    {"relation", relation},
                                    {"revision", static_cast<std::int64_t>(revision.value)},
                                    {"snapshotId", snapshot.snapshot_id},
                                    {"nodes", JsonValue{std::move(nodes)}},
                                    {"edges", JsonValue{std::move(edges)}},
                                    {"relationPages", JsonValue{std::move(relation_pages)}}});
            constexpr std::size_t maximum_response_bytes = 1024U * 1024U;
            const auto response_bytes = response.stringify().size();
            if (response_bytes > maximum_response_bytes)
                throw RpcError{-32002, "Hypothesis graph neighborhood exceeds the 1 MiB response limit"};
            span.attribute("recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision.value));
            span.attribute("recode.hypothesis.graph_node_count", static_cast<std::int64_t>(graph_node_count));
            span.attribute("recode.hypothesis.graph_edge_count", static_cast<std::int64_t>(graph_edge_count));
            span.attribute("recode.hypothesis.graph_page_bytes", static_cast<std::int64_t>(response_bytes));
            span.result("completed");
            return response;
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Hypothesis graph neighborhood retrieval failed");
            throw;
        }
    }

    /// Lists proposition alternatives for one semantic subject without returning their full payloads.
    /// @param params JSON-RPC object containing `subject` and optional `kind`, `scope`, `snapshot`, `cursor`, and
    /// `pageSize`.
    /// @return Stable bounded proposition summaries, current grounded-support state, and a filtered continuation.
    /// @throws RpcError when a filter, cursor, page bound, project snapshot, or encoded response is invalid.
    [[nodiscard]] JsonValue hypothesis_candidates(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.candidates", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/candidates"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto subject = required_string(params, "subject");
            std::optional<std::string> kind;
            if (const auto* value = params.find("kind"); value != nullptr) {
                if (!value->is_string() || value->string().empty())
                    throw RpcError{-32602, "kind must be a non-empty versioned hypothesis kind string"};
                kind = value->string();
            }
            std::optional<std::string> scope;
            if (const auto* value = params.find("scope"); value != nullptr) {
                if (!value->is_string() || value->string().empty())
                    throw RpcError{-32602, "scope must be a non-empty applicability scope string"};
                scope = value->string();
            }

            std::optional<HypothesisCandidatesCursor> cursor;
            std::size_t offset = 0U;
            if (const auto* cursor_value = params.find("cursor"); cursor_value != nullptr) {
                if (!cursor_value->is_string())
                    throw RpcError{-32602, "cursor must be a string returned by hypothesis/candidates"};
                cursor = parse_hypothesis_candidates_cursor(cursor_value->string());
                if (!cursor)
                    throw RpcError{-32602, "cursor is malformed; restart candidates from the first page"};
                if (cursor->subject != subject || cursor->kind != kind || cursor->scope != scope)
                    throw RpcError{-32602, "cursor belongs to a different subject or candidate filter"};
                offset = cursor->offset;
            }
            const auto snapshot = resolve_hypothesis_snapshot(
                params, cursor && !cursor->snapshot_id.empty() ? std::optional<std::string_view>{cursor->snapshot_id}
                                                               : std::nullopt);
            const auto& query = snapshot.query;
            const auto revision = query->revision();
            if (cursor && cursor->revision != revision.value)
                throw RpcError{-32009, "Cursor revision does not match its retained snapshot; restart candidates"};

            constexpr std::size_t default_page_size = 32U;
            constexpr std::size_t maximum_page_size = 64U;
            std::size_t page_size = default_page_size;
            if (const auto* requested = params.find("pageSize"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 1 || static_cast<std::uint64_t>(*integer) > maximum_page_size)
                    throw RpcError{-32602, "pageSize must be an integer from 1 through 64"};
                page_size = static_cast<std::size_t>(*integer);
            }

            const auto scope_filter = scope ? std::optional<core::ScopeRef>{core::ScopeRef{*scope}} : std::nullopt;
            const auto page =
                query->hypothesis_candidates(core::SubjectRef{subject}, kind, scope_filter, offset, page_size);
            if (!page)
                throw RpcError{-32602, page.error().message};

            constexpr std::size_t maximum_response_bytes = 1024U * 1024U;
            std::size_t estimated_response_bytes = 512U;
            /// Adds a conservative byte estimate without allowing arithmetic beyond the response ceiling.
            /// @param bytes Number of additional encoded bytes reserved in the candidate page estimate.
            /// @return Whether the estimate remains within the 1 MiB wire response limit.
            const auto add_estimate = [&](std::size_t bytes) {
                if (bytes > maximum_response_bytes - estimated_response_bytes)
                    return false;
                estimated_response_bytes += bytes;
                return true;
            };
            /// Counts one compact JSON string before the large value is copied into an RPC DTO.
            /// @param value UTF-8 bytes whose encoded response length is being estimated.
            /// @return Whether this value fits inside the remaining page byte budget.
            const auto add_string_estimate = [&](std::string_view value) {
                std::size_t bytes = 2U;
                for (const unsigned char character : value) {
                    const std::size_t extra = character < 0x20U                         ? 6U
                                              : (character == '"' || character == '\\') ? 2U
                                                                                        : 1U;
                    if (extra > maximum_response_bytes - bytes)
                        return false;
                    bytes += extra;
                }
                return add_estimate(bytes);
            };
            bool within_response_budget = add_string_estimate(subject);
            if (kind)
                within_response_budget = within_response_budget && add_estimate(16U) && add_string_estimate(*kind);
            if (scope)
                within_response_budget = within_response_budget && add_estimate(16U) && add_string_estimate(*scope);
            for (const auto& candidate : page->candidates) {
                bool candidate_fits =
                    within_response_budget && add_estimate(192U) && add_string_estimate(candidate.id.value()) &&
                    add_string_estimate(candidate.kind) && add_string_estimate(candidate.subject.value()) &&
                    add_string_estimate(candidate.scope.value());
                for (const auto& owner : candidate.required_references)
                    candidate_fits = candidate_fits && add_estimate(1U) && add_string_estimate(owner.value());
                within_response_budget = within_response_budget && candidate_fits;
            }
            const auto next_offset = offset + page->candidates.size();
            const auto has_more = next_offset < page->total_items;
            if (has_more) {
                std::size_t cursor_filter_bytes = 0U;
                /// Accounts for one cursor filter without allowing the encoded-length sum to overflow.
                /// @param value_bytes Source bytes that will be hexadecimal-encoded into the cursor.
                /// @return Whether this value fits in the cursor's bounded response allowance.
                const auto add_cursor_filter_size = [&](std::size_t value_bytes) {
                    // Candidate filter text is hex-encoded in the inner cursor and the complete cursor is hex-framed
                    // again with its snapshot lease, so reserve four wire bytes per source byte.
                    const auto maximum_cursor_filter_bytes = maximum_response_bytes / 4U;
                    if (value_bytes > maximum_cursor_filter_bytes - cursor_filter_bytes)
                        return false;
                    cursor_filter_bytes += value_bytes;
                    return true;
                };
                const auto filters_fit = add_cursor_filter_size(subject.size()) &&
                                         (!kind || add_cursor_filter_size(kind->size())) &&
                                         (!scope || add_cursor_filter_size(scope->size()));
                within_response_budget =
                    within_response_budget && filters_fit && add_estimate(192U + cursor_filter_bytes * 4U);
            }
            if (!within_response_budget)
                throw RpcError{-32002, "Hypothesis candidate page exceeds the 1 MiB response limit"};

            JsonValue::Array candidates;
            candidates.reserve(page->candidates.size());
            for (const auto& candidate : page->candidates) {
                JsonValue::Array owners;
                owners.reserve(candidate.required_references.size());
                for (const auto& owner : candidate.required_references)
                    owners.emplace_back(owner.value());
                candidates.emplace_back(
                    object({{"hypothesisId", candidate.id.value()},
                            {"kind", candidate.kind},
                            {"subject", candidate.subject.value()},
                            {"scope", candidate.scope.value()},
                            {"ownerReferences", JsonValue{std::move(owners)}},
                            {"payloadBytes", static_cast<std::int64_t>(candidate.payload_byte_count)},
                            {"eligible", candidate.eligible}}));
            }
            const auto next_cursor =
                has_more ? JsonValue{make_hypothesis_cursor_envelope(
                               snapshot.snapshot_id,
                               make_hypothesis_candidates_cursor(subject, kind, scope, revision.value, next_offset))}
                         : JsonValue{};
            auto response = object({{"subject", subject},
                                    {"revision", static_cast<std::int64_t>(revision.value)},
                                    {"snapshotId", snapshot.snapshot_id},
                                    {"offset", static_cast<std::int64_t>(offset)},
                                    {"totalItems", static_cast<std::int64_t>(page->total_items)},
                                    {"candidates", JsonValue{std::move(candidates)}},
                                    {"nextCursor", next_cursor}});
            const auto exact_response_bytes = response.stringify().size();
            if (exact_response_bytes > maximum_response_bytes)
                throw RpcError{-32002, "Hypothesis candidate page exceeds the 1 MiB response limit"};
            span.attribute("recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision.value));
            span.attribute("recode.hypothesis.candidate_page_count",
                           static_cast<std::int64_t>(page->candidates.size()));
            span.attribute("recode.hypothesis.candidate_total_count", static_cast<std::int64_t>(page->total_items));
            span.attribute("recode.hypothesis.candidate_page_bytes", static_cast<std::int64_t>(exact_response_bytes));
            span.attribute("recode.hypothesis.candidate_filter_kind", kind.has_value());
            span.attribute("recode.hypothesis.candidate_filter_scope", scope.has_value());
            span.result(has_more ? "page" : "complete");
            return response;
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Hypothesis candidate page retrieval failed");
            throw;
        }
    }

    /// Lists semantic proposition rows in one bounded, snapshot-pinned owner scope.
    /// @param params JSON-RPC object containing a function/subject `scope` and optional `snapshot`, `cursor`, and
    /// `pageSize`.
    /// @return Semantic identities, bounded payload previews, support counts, and available graph dimensions.
    /// @throws RpcError when the scope, cursor, page bound, retained snapshot, or response budget is invalid.
    [[nodiscard]] JsonValue hypothesis_list(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.list", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/list"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto* scope = params.find("scope");
            if (scope == nullptr || !scope->is_object())
                throw RpcError{-32602, "scope must be a function, subject, or global object"};
            const auto* scope_type_value = scope->find("type");
            if (scope_type_value == nullptr || !scope_type_value->is_string())
                throw RpcError{-32602, "scope.type must be function, subject, or global"};
            const auto scope_type = scope_type_value->string();
            std::string scope_value;
            if (scope_type == "function") {
                const auto* function_id = scope->find("functionHypothesisId");
                if (function_id == nullptr || !function_id->is_string() || function_id->string().empty())
                    throw RpcError{-32602, "function scope requires functionHypothesisId"};
                scope_value = function_id->string();
            } else if (scope_type == "subject") {
                const auto* subject = scope->find("subject");
                if (subject == nullptr || !subject->is_string() || subject->string().empty())
                    throw RpcError{-32602, "subject scope requires a non-empty subject"};
                scope_value = subject->string();
            } else if (scope_type == "global") {
                throw RpcError{-32602, "Global hypothesis browsing is not supported yet"};
            } else {
                throw RpcError{-32602, "scope.type must be function, subject, or global"};
            }

            std::optional<HypothesisListCursor> cursor;
            std::size_t offset = 0U;
            if (const auto* cursor_value = params.find("cursor"); cursor_value != nullptr) {
                if (!cursor_value->is_string())
                    throw RpcError{-32602, "cursor must be a string returned by hypothesis/list"};
                cursor = parse_hypothesis_list_cursor(cursor_value->string());
                if (!cursor)
                    throw RpcError{-32602, "cursor is malformed; restart the hypothesis list"};
                if (cursor->scope_type != scope_type || cursor->scope_value != scope_value)
                    throw RpcError{-32602, "cursor belongs to a different hypothesis-list scope"};
                offset = cursor->offset;
            }
            const auto snapshot = resolve_hypothesis_snapshot(
                params, cursor && !cursor->snapshot_id.empty() ? std::optional<std::string_view>{cursor->snapshot_id}
                                                               : std::nullopt);
            const auto& query = snapshot.query;
            const auto revision = query->revision();
            if (cursor && cursor->revision != revision.value)
                throw RpcError{-32009, "Cursor revision does not match its retained snapshot; restart the list"};

            constexpr std::size_t default_page_size = 32U;
            constexpr std::size_t maximum_page_size = 48U;
            constexpr std::size_t maximum_scope_rows = 256U;
            constexpr std::size_t maximum_owner_depth = 4U;
            constexpr std::size_t maximum_evidence_depth = 4U;
            constexpr std::size_t maximum_evidence_links = 4096U;
            constexpr std::size_t ownership_page_size = 64U;
            constexpr std::size_t payload_preview_bytes = 4096U;
            std::size_t page_size = default_page_size;
            if (const auto* requested = params.find("pageSize"); requested != nullptr) {
                const auto* integer = std::get_if<std::int64_t>(&requested->storage());
                if (integer == nullptr || *integer < 1 || static_cast<std::uint64_t>(*integer) > maximum_page_size)
                    throw RpcError{-32602, "pageSize must be an integer from 1 through 48"};
                page_size = static_cast<std::size_t>(*integer);
            }

            std::map<std::string, std::size_t> row_depths;
            std::map<std::string, std::set<std::string>> evidence_sources;
            std::set<std::string> evidence_rows;
            std::size_t evidence_links_examined = 0U;
            bool scope_truncated = false;
            if (scope_type == "function") {
                const core::HypothesisId root_id{scope_value};
                const auto root = query->hypothesis(root_id);
                if (!root || !root->identity.kind.starts_with("FunctionBodyHypothesis"))
                    throw RpcError{-32602, "functionHypothesisId must identify a Function Body hypothesis"};

                std::deque<std::pair<core::HypothesisId, std::size_t>> owners;
                row_depths.emplace(root_id.value(), 0U);
                owners.emplace_back(root_id, 0U);
                while (!owners.empty() && !scope_truncated) {
                    const auto [owner_id, owner_depth] = owners.front();
                    owners.pop_front();
                    if (owner_depth >= maximum_owner_depth) {
                        // Report a truncated owner closure only when the cap actually hides descendants.
                        const auto boundary =
                            query->hypothesis_dependencies(owner_id, core::HypothesisDependencyMode::ownership, 0U, 1U);
                        if (!boundary)
                            throw RpcError{-32000, boundary.error().message};
                        scope_truncated = boundary->total_items > 0U;
                        continue;
                    }

                    std::size_t relation_offset = 0U;
                    for (;;) {
                        const auto dependencies = query->hypothesis_dependencies(
                            owner_id, core::HypothesisDependencyMode::ownership, relation_offset, ownership_page_size);
                        if (!dependencies)
                            throw RpcError{-32000, dependencies.error().message};
                        for (const auto& item : dependencies->items) {
                            const auto* child = std::get_if<core::OwnedHypothesisDependency>(&item);
                            if (child == nullptr)
                                throw RpcError{-32000, "Ownership query returned a non-owner dependency"};
                            if (row_depths.contains(child->child_id.value()))
                                continue;
                            if (row_depths.size() >= maximum_scope_rows) {
                                scope_truncated = true;
                                break;
                            }
                            const auto child_depth = owner_depth + 1U;
                            row_depths.emplace(child->child_id.value(), child_depth);
                            owners.emplace_back(child->child_id, child_depth);
                        }
                        if (scope_truncated || dependencies->items.empty())
                            break;
                        relation_offset += dependencies->items.size();
                        if (relation_offset >= dependencies->total_items)
                            break;
                    }
                }

                // Ownership answers which records require this body/graph; proof dependents answer which other
                // propositions use that owned evidence. Keep both paths explicit so evidence never becomes an owner.
                std::deque<std::pair<core::HypothesisId, std::size_t>> evidence_work;
                for (const auto& [owned_id, owner_depth] : row_depths) {
                    static_cast<void>(owner_depth);
                    evidence_work.emplace_back(core::HypothesisId{owned_id}, 0U);
                }
                std::set<std::string> processed_evidence;
                while (!evidence_work.empty() && !scope_truncated) {
                    const auto [evidence_id, evidence_depth] = evidence_work.front();
                    evidence_work.pop_front();
                    if (!processed_evidence.insert(evidence_id.value()).second)
                        continue;

                    std::size_t relation_offset = 0U;
                    for (;;) {
                        const auto dependents =
                            query->hypothesis_dependencies(evidence_id, core::HypothesisDependencyMode::dependents,
                                                           relation_offset, ownership_page_size);
                        if (!dependents)
                            throw RpcError{-32000, dependents.error().message};
                        for (const auto& dependency : dependents->items) {
                            if (evidence_links_examined >= maximum_evidence_links) {
                                scope_truncated = true;
                                break;
                            }
                            ++evidence_links_examined;
                            const auto* dependent = std::get_if<core::PremiseDependentDependency>(&dependency);
                            if (dependent == nullptr)
                                throw RpcError{-32000, "Dependent query returned a non-premise dependency"};
                            const auto& conclusion = dependent->conclusion_id;
                            evidence_sources[conclusion.value()].insert(evidence_id.value());
                            if (row_depths.contains(conclusion.value()) || evidence_rows.contains(conclusion.value()))
                                continue;
                            if (evidence_depth >= maximum_evidence_depth ||
                                row_depths.size() + evidence_rows.size() >= maximum_scope_rows) {
                                scope_truncated = true;
                                break;
                            }
                            evidence_rows.emplace(conclusion.value());
                            evidence_work.emplace_back(conclusion, evidence_depth + 1U);
                        }
                        if (scope_truncated || dependents->items.empty())
                            break;
                        relation_offset += dependents->items.size();
                        if (relation_offset >= dependents->total_items)
                            break;
                    }
                }
            } else {
                std::size_t subject_offset = 0U;
                for (;;) {
                    const auto candidates = query->hypothesis_candidates(
                        core::SubjectRef{scope_value}, std::nullopt, std::nullopt, subject_offset,
                        std::min(ownership_page_size, maximum_scope_rows - row_depths.size()));
                    if (!candidates)
                        throw RpcError{-32602, candidates.error().message};
                    if (candidates->candidates.empty() && subject_offset < candidates->total_items)
                        throw RpcError{-32000, "Subject index returned an empty page before its reported end"};
                    for (const auto& candidate : candidates->candidates)
                        row_depths.emplace(candidate.id.value(), 0U);
                    subject_offset += candidates->candidates.size();
                    if (subject_offset >= candidates->total_items || row_depths.size() >= maximum_scope_rows) {
                        scope_truncated = subject_offset < candidates->total_items;
                        break;
                    }
                }
            }

            std::vector<std::string> ordered_rows;
            ordered_rows.reserve(row_depths.size() + evidence_rows.size());
            for (const auto& [hypothesis_id, owner_depth] : row_depths) {
                static_cast<void>(owner_depth);
                ordered_rows.push_back(hypothesis_id);
            }
            ordered_rows.insert(ordered_rows.end(), evidence_rows.begin(), evidence_rows.end());
            std::sort(ordered_rows.begin(), ordered_rows.end());
            if (offset > ordered_rows.size())
                throw RpcError{-32602, "cursor offset exceeds the bounded hypothesis-list size"};

            // The query exposes a pinned grounded closure; materializing it once avoids a per-row state RPC.
            const auto eligible_ids = query->eligible_hypotheses();
            std::set<std::string> eligible;
            for (const auto& id : eligible_ids)
                eligible.emplace(id.value());
            const auto end = offset + std::min(page_size, ordered_rows.size() - offset);
            JsonValue::Array items;
            items.reserve(end - offset);
            for (std::size_t index = offset; index < end; ++index) {
                const auto& hypothesis_id = ordered_rows[index];
                const core::HypothesisId id{hypothesis_id};
                const auto owner_depth = row_depths.find(hypothesis_id);
                const auto record = query->hypothesis(id);
                const auto payload = query->hypothesis_payload_slice(id, 0U, payload_preview_bytes);
                const auto supports = query->supporting_derivations(id, 0U, 1U);
                if (!record || !payload || !supports)
                    throw RpcError{-32000, "A hypothesis-list row could not be resolved in its snapshot"};

                JsonValue::Object graph_stats;
                const auto add_graph_count = [&](core::HighPcodeGraphSection section, std::string_view field) {
                    const auto graph_page = query->hypothesis_graph_page(id, section, 0U, 1U);
                    if (graph_page)
                        graph_stats.insert_or_assign(std::string{field},
                                                     JsonValue{static_cast<std::int64_t>(graph_page->total_items)});
                };
                if (record->identity.kind.starts_with("HighControlFlowGraphHypothesis")) {
                    add_graph_count(core::HighPcodeGraphSection::control_flow_blocks, "blockCount");
                    add_graph_count(core::HighPcodeGraphSection::control_flow_edges, "edgeCount");
                } else if (record->identity.kind.starts_with("FunctionDataFlowGraphHypothesis")) {
                    add_graph_count(core::HighPcodeGraphSection::values, "valueCount");
                    add_graph_count(core::HighPcodeGraphSection::operations, "operationCount");
                }

                JsonValue::Array owners_json;
                owners_json.reserve(record->identity.required_references.size());
                for (const auto& owner : record->identity.required_references)
                    owners_json.emplace_back(owner.value());
                JsonValue::Array evidence_sources_json;
                if (const auto evidence = evidence_sources.find(hypothesis_id); evidence != evidence_sources.end()) {
                    evidence_sources_json.reserve(evidence->second.size());
                    for (const auto& source_id : evidence->second)
                        evidence_sources_json.emplace_back(source_id);
                }
                const auto scope_relation = scope_type == "subject"           ? std::string{"subject"}
                                            : owner_depth == row_depths.end() ? std::string{"evidence"}
                                            : owner_depth->second == 0U       ? std::string{"root"}
                                                                              : std::string{"owned"};
                JsonValue::Object item{
                    {"hypothesisId", id.value()},
                    {"kind", record->identity.kind},
                    {"subject", record->identity.subject.value()},
                    {"scope", record->identity.scope.value()},
                    {"ownerReferences", JsonValue{std::move(owners_json)}},
                    {"scopeRelation", scope_relation},
                    {"scopeEvidenceReferences", JsonValue{std::move(evidence_sources_json)}},
                    {"payloadBytes", static_cast<std::int64_t>(payload->payload_byte_count)},
                    {"payloadPreviewBase64", base64_encode(payload->chunk_bytes)},
                    {"payloadPreviewComplete", !payload->has_more},
                    {"eligible", eligible.contains(id.value())},
                    {"supportRecipeCount", static_cast<std::int64_t>(supports->total_items)},
                    {"ownerDepth", owner_depth == row_depths.end()
                                       ? JsonValue{}
                                       : JsonValue{static_cast<std::int64_t>(owner_depth->second)}},
                };
                if (!graph_stats.empty())
                    item.insert_or_assign("graphStats", JsonValue{std::move(graph_stats)});
                items.emplace_back(std::move(item));
            }

            const auto next_offset = end;
            const bool has_more = next_offset < ordered_rows.size();
            const JsonValue next_cursor =
                has_more ? JsonValue{make_hypothesis_cursor_envelope(
                               snapshot.snapshot_id,
                               make_hypothesis_list_cursor(scope_type, scope_value, revision.value, next_offset))}
                         : JsonValue{};
            JsonValue::Object scope_json{{"type", scope_type}};
            if (scope_type == "function")
                scope_json.insert_or_assign("functionHypothesisId", JsonValue{scope_value});
            else
                scope_json.insert_or_assign("subject", JsonValue{scope_value});
            auto response = object({{"scope", JsonValue{std::move(scope_json)}},
                                    {"revision", static_cast<std::int64_t>(revision.value)},
                                    {"snapshotId", snapshot.snapshot_id},
                                    {"offset", static_cast<std::int64_t>(offset)},
                                    {"totalItems", static_cast<std::int64_t>(ordered_rows.size())},
                                    {"items", JsonValue{std::move(items)}},
                                    {"nextCursor", next_cursor},
                                    {"scopeTruncated", scope_truncated}});
            constexpr std::size_t maximum_response_bytes = 1024U * 1024U;
            const auto response_bytes = response.stringify().size();
            if (response_bytes > maximum_response_bytes)
                throw RpcError{-32002, "Hypothesis-list page exceeds the 1 MiB response limit"};
            span.attribute("recode.hypothesis.scope_type", scope_type);
            span.attribute("recode.hypothesis.snapshot_revision", static_cast<std::int64_t>(revision.value));
            span.attribute("recode.hypothesis.list_row_count", static_cast<std::int64_t>(end - offset));
            span.attribute("recode.hypothesis.list_total_count", static_cast<std::int64_t>(ordered_rows.size()));
            span.attribute("recode.hypothesis.list_owner_row_count", static_cast<std::int64_t>(row_depths.size()));
            span.attribute("recode.hypothesis.list_evidence_row_count",
                           static_cast<std::int64_t>(evidence_rows.size()));
            span.attribute("recode.hypothesis.list_evidence_link_count",
                           static_cast<std::int64_t>(evidence_links_examined));
            span.attribute("recode.hypothesis.list_scope_truncated", scope_truncated);
            span.attribute("recode.hypothesis.list_page_bytes", static_cast<std::int64_t>(response_bytes));
            span.result(scope_truncated ? "bounded_scope" : (has_more ? "page" : "complete"));
            return response;
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Hypothesis list retrieval failed");
            throw;
        }
    }

    /// Adds a user-nominated stable type binding and its eligible field lifts in one durable project write.
    /// @param params JSON-RPC object containing source field, explicit type name, action ID, and expected revision.
    /// @return A readable type label, number of transferred fields, and the revision containing the complete batch.
    /// @throws RpcError when the source is stale/ineligible, the name is invalid, or atomic publication fails.
    [[nodiscard]] JsonValue hypothesis_field_nominate(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.field.nominate", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/field/nominate"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto field_id = required_string(params, "sourceFieldHypothesisId");
            const auto type_name = required_string(params, "typeName");
            const auto operation_id = required_string(params, "operationId");
            if (operation_id.size() > 128U)
                throw RpcError{-32602, "operationId must contain at most 128 bytes"};
            const auto publication = context_.facade->nominate_struct_fields(
                core::HypothesisId{field_id}, type_name, core::OperationId{operation_id}, expected_revision(params));
            if (!publication)
                throw_project_error(publication.error());
            span.attribute("recode.hypothesis.nomination.lifted_field_count",
                           static_cast<std::int64_t>(publication->lifted_field_count));
            span.attribute("recode.hypothesis.nomination.revision",
                           static_cast<std::int64_t>(publication->revision.value));
            span.result("committed");
            return object({{"typeName", publication->type_name},
                           {"typeSubject", publication->type_subject.value()},
                           {"liftedFieldCount", static_cast<std::int64_t>(publication->lifted_field_count)},
                           {"alreadyApplied", publication->already_applied},
                           {"revision", static_cast<std::int64_t>(publication->revision.value)}});
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Explicit stable type nomination failed");
            throw;
        }
    }

    /// Publishes a revision-pinned partial or complete-known-field aggregate for a nominated type.
    /// @param params JSON-RPC object containing root subject, exact scope, completeness mode, expected revision, and
    /// optional partial field subset or caller-declared overlap groups for either completeness mode.
    /// @return Aggregate identity for follow-up inspection, member count, publication mode, and committed revision.
    /// @throws RpcError when values are malformed, the project changed, or the field query cannot support the claim.
    [[nodiscard]] JsonValue hypothesis_aggregate_build(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.aggregate.build", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/aggregate/build"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto root_subject = required_string(params, "rootSubject");
            const auto scope = required_string(params, "scope");
            const auto completeness = required_string(params, "completeness");
            if (root_subject.empty() || scope.empty() || root_subject.size() > 4096U || scope.size() > 4096U)
                throw RpcError{-32602, "rootSubject and scope must be non-empty and contain at most 4096 bytes"};
            if (completeness != "partial" && completeness != "complete")
                throw RpcError{-32602, "completeness must be partial or complete"};

            core::ConditionContextRef applicability_context;
            if (const auto* encoded_context = params.find("conditionContext"); encoded_context != nullptr) {
                if (!encoded_context->is_string() || encoded_context->string().size() > 4096U)
                    throw RpcError{-32602, "conditionContext must be a string containing at most 4096 bytes"};
                applicability_context = core::ConditionContextRef{encoded_context->string()};
            }
            if (completeness == "complete" && !applicability_context.empty())
                throw RpcError{-32602, "conditionContext is supported only for partial aggregates"};

            std::vector<core::HypothesisId> selected_field_ids;
            bool has_explicit_field_selection{};
            if (const auto* encoded_selection = params.find("fieldHypothesisIds"); encoded_selection != nullptr) {
                has_explicit_field_selection = true;
                if (completeness != "partial")
                    throw RpcError{-32602, "fieldHypothesisIds is supported only for partial aggregates"};
                if (!encoded_selection->is_array() || encoded_selection->array().empty() ||
                    encoded_selection->array().size() > core::maximum_type_aggregate_fields)
                    throw RpcError{-32602,
                                   "fieldHypothesisIds must be a nonempty array containing at most 4,096 field IDs"};
                selected_field_ids.reserve(encoded_selection->array().size());
                for (const auto& encoded_id : encoded_selection->array()) {
                    if (!encoded_id.is_string() || encoded_id.string().empty() || encoded_id.string().size() > 256U)
                        throw RpcError{-32602,
                                       "Every selected field ID must be a nonempty string of at most 256 bytes"};
                    selected_field_ids.emplace_back(encoded_id.string());
                }
            }

            std::vector<core::TypeAggregateUnionMemberGroup> explicit_union_member_groups;
            if (const auto* encoded_groups = params.find("unionMemberGroups"); encoded_groups != nullptr) {
                // Partial requests must select group members explicitly; complete requests name groups inside the
                // pinned full enumeration and still reject any fieldHypothesisIds subset above.
                if ((completeness == "partial" && !has_explicit_field_selection) || !encoded_groups->is_array() ||
                    encoded_groups->array().empty() ||
                    encoded_groups->array().size() > core::maximum_type_aggregate_fields)
                    throw RpcError{-32602,
                                   "unionMemberGroups requires a nonempty bounded array; partial groups also require "
                                   "an explicit field selection"};

                std::size_t total_group_members{};
                explicit_union_member_groups.reserve(encoded_groups->array().size());
                for (const auto& encoded_group : encoded_groups->array()) {
                    if (!encoded_group.is_array())
                        throw RpcError{-32602, "Every union member group must be an array of field IDs"};
                    if (encoded_group.array().size() < 2U)
                        throw RpcError{-32602, "Every union member group must contain at least two field IDs"};
                    if (encoded_group.array().size() > core::maximum_type_aggregate_fields ||
                        encoded_group.array().size() > core::maximum_type_aggregate_fields - total_group_members)
                        throw RpcError{-32602, "Union member groups may contain at most 4,096 field IDs in total"};
                    core::TypeAggregateUnionMemberGroup group;
                    group.field_hypothesis_ids.reserve(encoded_group.array().size());
                    for (const auto& encoded_id : encoded_group.array()) {
                        if (!encoded_id.is_string() || encoded_id.string().empty() || encoded_id.string().size() > 256U)
                            throw RpcError{-32602,
                                           "Every union member ID must be a nonempty string of at most 256 bytes"};
                        const core::HypothesisId member_id{encoded_id.string()};
                        if (has_explicit_field_selection &&
                            std::ranges::find(selected_field_ids, member_id) == selected_field_ids.end())
                            throw RpcError{-32602, "Every union member ID must also appear in fieldHypothesisIds"};
                        group.field_hypothesis_ids.push_back(member_id);
                    }
                    total_group_members += group.field_hypothesis_ids.size();
                    explicit_union_member_groups.push_back(std::move(group));
                }
            }

            const auto expected = expected_revision(params);
            if (!expected)
                throw RpcError{-32602, "expectedRevision is required for a structure aggregate write"};
            const auto publication =
                completeness == "complete"
                    ? context_.facade->derive_and_publish_complete_struct_aggregate(
                          core::SubjectRef{root_subject}, core::ScopeRef{scope}, expected, explicit_union_member_groups)
                    : context_.facade->derive_and_publish_partial_struct_aggregate(
                          core::SubjectRef{root_subject}, core::ScopeRef{scope}, expected, selected_field_ids,
                          explicit_union_member_groups, applicability_context);
            if (!publication)
                throw_project_error(publication.error());
            span.attribute("recode.hypothesis.aggregate.field_count",
                           static_cast<std::int64_t>(publication->field_count));
            span.attribute("recode.hypothesis.aggregate.completeness", completeness);
            span.attribute("recode.hypothesis.aggregate.applicability_context_present",
                           !applicability_context.empty());
            span.attribute("recode.hypothesis.aggregate.explicit_field_selection", !selected_field_ids.empty());
            span.attribute("recode.hypothesis.aggregate.selected_field_count",
                           static_cast<std::int64_t>(selected_field_ids.size()));
            span.attribute("recode.hypothesis.aggregate.explicit_union_group_count",
                           static_cast<std::int64_t>(explicit_union_member_groups.size()));
            span.attribute("recode.hypothesis.aggregate.revision",
                           static_cast<std::int64_t>(publication->revision.value));
            span.result(publication->already_applied ? "already_applied" : "published");
            return object({{"aggregateHypothesisId", publication->aggregate_id.value()},
                           {"fieldCount", static_cast<std::int64_t>(publication->field_count)},
                           {"unionGroupCount", static_cast<std::int64_t>(explicit_union_member_groups.size())},
                           {"completeness", completeness},
                           {"alreadyApplied", publication->already_applied},
                           {"revision", static_cast<std::int64_t>(publication->revision.value)}});
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Structure aggregate publication failed");
            throw;
        }
    }

    /// Rechecks an aggregate's observed field membership against the latest bounded project query.
    /// @param params JSON-RPC object containing an aggregate hypothesis ID.
    /// @return Partial/current/stale/unavailable status, field count, revision, and a bounded explanation if needed.
    /// @throws RpcError when the project is closed or the identity is not a registered aggregate hypothesis.
    [[nodiscard]] JsonValue hypothesis_aggregate_currentness(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.aggregate.currentness", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        HypothesisRpcTelemetry call{"hypothesis/aggregate/currentness"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto aggregate_id = required_string(params, "aggregateHypothesisId");
            if (aggregate_id.size() > 256U)
                throw RpcError{-32602, "aggregateHypothesisId must contain at most 256 bytes"};
            const auto currentness = context_.facade->struct_aggregate_currentness(core::HypothesisId{aggregate_id});
            if (!currentness)
                throw_project_error(currentness.error());

            using CurrentnessStatus = decltype(currentness->status);
            std::string_view status;
            switch (currentness->status) {
                case CurrentnessStatus::partial:
                    status = "partial";
                    break;
                case CurrentnessStatus::current:
                    status = "current";
                    break;
                case CurrentnessStatus::stale:
                    status = "stale";
                    break;
                case CurrentnessStatus::unavailable:
                    status = "unavailable";
                    break;
            }
            span.attribute("recode.hypothesis.aggregate.currentness", status);
            span.attribute("recode.hypothesis.aggregate.field_count",
                           static_cast<std::int64_t>(currentness->field_count));
            span.attribute("recode.hypothesis.aggregate.revision",
                           static_cast<std::int64_t>(currentness->revision.value));
            span.result(status);
            return object(
                {{"aggregateHypothesisId", currentness->aggregate_id.value()},
                 {"status", std::string{status}},
                 {"fieldCount", static_cast<std::int64_t>(currentness->field_count)},
                 {"revision", static_cast<std::int64_t>(currentness->revision.value)},
                 {"unavailableReason",
                  currentness->unavailable_reason ? JsonValue{*currentness->unavailable_reason} : JsonValue{}}});
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Structure aggregate currentness query failed");
            throw;
        }
    }

    /// Materializes one eligible aggregate as canonical project types and a generated C++ header snapshot.
    /// @param params JSON-RPC object containing aggregate identity, chosen name, explicit size/alignment, unknown-byte
    /// policy, optional field-to-type choices, and expected project revision.
    /// @return Type identity and layout counts alongside the normal generated-source invalidation result.
    /// @throws RpcError when the layout is stale, the consumer cannot represent it, or any parameter is malformed.
    [[nodiscard]] JsonValue hypothesis_aggregate_materialize(const JsonValue& params) const {
        telemetry::Span span{"hypothesis.aggregate.materialize", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        HypothesisRpcTelemetry call{"hypothesis/aggregate/materialize"};
        // Preserve the operation boundary in diagnostics because an internal map lookup can fail after publication.
        std::string_view stage{"request validation"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto aggregate_id = required_string(params, "aggregateHypothesisId");
            const auto type_name = required_string(params, "typeName");
            if (aggregate_id.size() > 256U || type_name.size() > 128U)
                throw RpcError{-32602, "Aggregate ID or type name exceeds its length limit"};
            const auto read_bounded_integer = [&params](std::string_view key, std::uint32_t maximum) {
                const auto* value = params.find(key);
                if (value == nullptr ||
                    !std::holds_alternative<std::int64_t>(value->storage()) || value->integer() < 0 ||
                    static_cast<std::uint64_t>(value->integer()) > maximum)
                    throw RpcError{-32602, std::string(key) + " must be a bounded non-negative integer"};
                return static_cast<std::uint32_t>(value->integer());
            };
            const auto size = read_bounded_integer("size", 16U * 1024U * 1024U);
            const auto alignment = read_bounded_integer("alignment", 4096U);
            const auto* preserve_bytes = params.find("preserveUnboundFieldsAsBytes");
            if (preserve_bytes == nullptr || !preserve_bytes->is_boolean())
                throw RpcError{-32602, "preserveUnboundFieldsAsBytes must be a required boolean"};
            const auto expected = expected_revision(params);
            if (!expected)
                throw RpcError{-32602, "expectedRevision is required for aggregate materialization"};

            std::vector<recode::runtime::project::StructAggregateFieldTypeChoice> type_choices;
            if (const auto* encoded_choices = params.find("fieldTypeChoices"); encoded_choices != nullptr) {
                if (!encoded_choices->is_array() ||
                    encoded_choices->array().size() > core::maximum_type_aggregate_materialization_fields)
                    throw RpcError{-32602, "fieldTypeChoices must be an array with at most 1,024 mappings"};
                type_choices.reserve(encoded_choices->array().size());
                for (const auto& encoded_choice : encoded_choices->array()) {
                    if (!encoded_choice.is_object())
                        throw RpcError{-32602, "Every field type choice must be an object"};
                    const auto field_id = required_string(encoded_choice, "fieldHypothesisId");
                    const auto type_id = required_string(encoded_choice, "typeId");
                    if (field_id.size() > 256U || type_id.size() > 512U)
                        throw RpcError{-32602, "A field type choice identity exceeds its length limit"};
                    type_choices.push_back(recode::runtime::project::StructAggregateFieldTypeChoice{
                        core::HypothesisId{field_id}, type_id});
                }
            }

            stage = "canonical type publication";
            const auto publication = context_.facade->materialize_struct_aggregate(
                core::HypothesisId{aggregate_id}, type_name, size, alignment, preserve_bytes->boolean(), type_choices,
                *expected);
            if (!publication)
                throw_project_error(publication.error());
            span.attribute("recode.hypothesis.aggregate.field_count",
                           static_cast<std::int64_t>(publication->field_count));
            span.attribute("recode.hypothesis.aggregate.byte_storage_field_count",
                           static_cast<std::int64_t>(publication->byte_storage_field_count));
            span.attribute("recode.hypothesis.aggregate.union_group_count",
                           static_cast<std::int64_t>(publication->union_group_count));
            span.result(publication->already_applied ? "already_applied" : "materialized");

            stage = "generated source invalidation";
            JsonValue changed = context_.type_mutation_result
                                    ? context_.type_mutation_result(publication->type_id,
                                                                    publication->revision.value,
                                                                    publication->type_id)
                                    : object({{"changedFiles", JsonValue::Array{}},
                                              {"removedFiles", JsonValue::Array{}},
                                              {"invalidatedFiles", JsonValue::Array{}},
                                              {"sourceVersion", std::int64_t{0}}});
            stage = "response construction";
            auto response = changed.object();
            response.emplace("aggregateHypothesisId", publication->aggregate_id.value());
            response.emplace("typeId", publication->type_id);
            response.emplace("typeName", publication->type_name);
            response.emplace("relativePath", publication->relative_path);
            response.emplace("fieldCount", static_cast<std::int64_t>(publication->field_count));
            response.emplace("byteStorageFieldCount", static_cast<std::int64_t>(publication->byte_storage_field_count));
            response.emplace("unionGroupCount", static_cast<std::int64_t>(publication->union_group_count));
            response.emplace("alreadyApplied", publication->already_applied);
            response.emplace("revision", static_cast<std::int64_t>(publication->revision.value));
            return JsonValue{std::move(response)};
        } catch (const std::out_of_range& error) {
            // A missing internal key is a backend consistency failure, so return its operation stage to aid repair.
            call.fail(std::current_exception());
            span.fail("Aggregate materialization hit an inconsistent internal lookup");
            throw RpcError{-32001, "Aggregate materialization failed during " + std::string{stage} + ": " +
                                       error.what()};
        } catch (...) {
            call.fail(std::current_exception());
            span.fail("Aggregate layout materialization failed");
            throw;
        }
    }

    /// Commits one durable candidate selection through the facade's optimistic project command lane.
    /// @param params JSON-RPC parameter object containing `functionId`, `candidateId`, and optional revision.
    /// @return The committed selection identity, revision, and generated documents invalidated by the selection.
    /// @throws RpcError when the project/function/candidate is invalid, the expected revision is stale, or the
    /// command cannot be completed. The project query and generated-artifact cache are refreshed after commit.
    [[nodiscard]] JsonValue function_candidate_select(const JsonValue& params) const {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        // Copy the snapshot because a successful command refresh replaces the indexed vector it came from.
        const auto function = context_.find_function(required_string(params, "functionId"));
        const auto candidate_id = required_string(params, "candidateId");
        auto operation_id = telemetry::current_operation_id();
        if (operation_id.empty())
            operation_id = telemetry::make_operation_id();
        const auto current_revision = context_.facade->query()->current_revision();
        const auto expected = expected_revision(params).value_or(current_revision);
        const core::contracts::CommandRequest request{
            core::CommandId{"rpc-function-candidate-select:" + operation_id.value()},
            core::ProjectId{context_.project_id},
            core::CorrelationId{operation_id.value()},
            std::nullopt,
            expected,
            core::contracts::ExecutionMode::inline_mode,
            core::contracts::WorkPriority::interactive,
            core::contracts::SelectFunctionCandidate{function.key, core::HypothesisId{candidate_id}}};
        const auto result = context_.facade->execute(request);
        if (!result)
            throw_project_error(result.error());
        // Inline execution is required because this write reports the committed compatibility projection revision.
        if (result->status != core::contracts::CommandStatus::completed)
            throw RpcError{-32001, "Function candidate selection did not complete"};
        // Candidate selection changes one function body; unrelated generated functions remain valid and reusable.
        context_.refresh_model(true);
        context_.invalidate_function_source_artifacts(function.key.entity.value());
        const auto selected_view = context_.facade->function_body_candidates_at(function.key.entry);
        // The persistent preference and compatibility adapter must be published in the same canonical commit.
        if (selected_view.selection.selected_candidate != core::HypothesisId{candidate_id})
            throw RpcError{-32009, "The candidate selection did not resolve to the requested body"};
        const auto invalidated_source = GeneratedSourceRepository::function_source_relative_path(function, ".cpp");
        const auto invalidated_header = GeneratedSourceRepository::function_source_relative_path(function, ".h");
        return object({{"functionId", function.key.entity.value()},
                       {"candidateId", candidate_id},
                       {"revision", static_cast<std::int64_t>(result->committed_revision.value_or(expected).value)},
                       {"changedFiles", JsonValue::Array{}},
                       {"removedFiles", JsonValue::Array{}},
                       {"invalidatedFiles", JsonValue::Array{JsonValue{invalidated_source.generic_string()},
                                                             JsonValue{invalidated_header.generic_string()}}},
                       {"sourceVersion", static_cast<std::int64_t>(context_.source_version())}});
    }

    /// Searches function prototypes and signature types on the backend, returning only a bounded ranked page.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue function_prototype_search(const JsonValue& params) const {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto* query_value = params.find("query");
        if (query_value == nullptr || !query_value->is_string())
            throw RpcError{-32602, "Prototype search query must be a string"};
        auto query = query_value->string();
        const auto first = query.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            query.clear();
        } else {
            query.erase(0, first);
            const auto last = query.find_last_not_of(" \t\r\n");
            query.resize(last + 1U);
        }
        if (!query.empty() && query.size() < 2U)
            return object({{"results", JsonValue::Array{}}, {"hasMore", false}});

        std::size_t limit = 25U;
        if (const auto* requested_limit = params.find("limit"); requested_limit != nullptr) {
            if (!requested_limit->is_number() || requested_limit->integer() <= 0)
                throw RpcError{-32602, "Prototype search limit must be a positive integer"};
            limit = std::min<std::size_t>(static_cast<std::size_t>(requested_limit->integer()), 50U);
        }
        const auto lowercase = [](std::string_view text) {
            std::string value{text};
            std::ranges::transform(value, value.begin(),
                                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            return value;
        };
        const auto folded_query = lowercase(query);
        using SearchKey = std::tuple<int, std::string, std::string>;
        using SearchHit = std::pair<SearchKey, JsonValue>;
        std::vector<SearchHit> hits;
        hits.reserve(limit);
        std::size_t match_count = 0U;
        const auto add_match = [&](std::string_view kind, const std::string& id, const std::string& name,
                                   const std::string& path, const std::string& entry) {
            const auto folded_name = lowercase(name);
            const auto folded_path = lowercase(path);
            const auto folded_id = lowercase(id);
            const auto folded_entry = lowercase(entry);
            if (!folded_query.empty() && folded_name.find(folded_query) == std::string::npos &&
                folded_path.find(folded_query) == std::string::npos &&
                folded_id.find(folded_query) == std::string::npos &&
                folded_entry.find(folded_query) == std::string::npos)
                return;
            const auto rank = folded_query.empty()                                  ? 4
                              : folded_name == folded_query                         ? 0
                              : folded_name.starts_with(folded_query)               ? 1
                              : folded_name.find(folded_query) != std::string::npos ? 2
                                                                                    : 3;
            ++match_count;
            JsonValue::Object item{{"kind", std::string{kind}}, {"id", id}, {"name", name}};
            if (!path.empty())
                item.emplace("path", path);
            if (!entry.empty())
                item.emplace("entry", entry);
            SearchHit candidate{{rank, folded_name, id}, JsonValue{std::move(item)}};
            if (hits.size() < limit) {
                hits.push_back(std::move(candidate));
                return;
            }
            const auto worst = std::ranges::max_element(hits, {}, &SearchHit::first);
            if (candidate.first < worst->first)
                *worst = std::move(candidate);
        };

        for (const auto& function : context_.functions)
            add_match("function", function.key.entity.value(), function.name, {},
                      context_.address_string(function.key.entry));
        std::map<std::string, std::string> type_paths;
        for (const auto& file : context_.facade->query()->data_type_files())
            for (const auto& type_id : file.type_ids)
                type_paths.insert_or_assign(type_id, file.relative_path);
        for (const auto& type : context_.facade->query()->data_types()) {
            if (!type.function_signature)
                continue;
            const auto path = type_paths.contains(type.id) ? type_paths.at(type.id) : type.path;
            add_match("type", type.id, type.name, path, {});
        }
        std::ranges::sort(hits, {}, &SearchHit::first);
        JsonValue::Array results;
        for (auto& hit : hits)
            results.push_back(std::move(hit.second));
        return object({{"results", std::move(results)}, {"hasMore", match_count > limit}});
    }

    /// Resolves an address to a containing native function or JSON null.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue function_resolve_address(const JsonValue& params) const {
        if (required_string(params, "imageId") != context_.image_id)
            throw RpcError{-32602, "Unknown image ID"};
        const auto address = context_.parse_address(required_string(params, "address"));
        for (const auto& function : context_.functions)
            if (function.body.contains(address))
                return context_.function_summary(function);
        return JsonValue{};
    }

    /// Returns a CFG DTO from native basic block ownership and successors.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue cfg_get(const JsonValue& params) const {
        const auto& function = context_.find_function(required_string(params, "functionId"));
        JsonValue::Array blocks;
        JsonValue::Array edges;
        const auto entry_block =
            std::ranges::find(function.blocks, core::BasicBlockKind::entry, &core::BasicBlock::kind);
        std::string entry_id = entry_block != function.blocks.end() ? entry_block->id.value()
                               : function.blocks.empty()            ? "block.unknown"
                                                                    : function.blocks.front().id.value();
        for (const auto& block : function.blocks) {
            const auto start = block.ranges.ranges().empty() ? function.key.entry : block.ranges.ranges().front().start;
            const auto end = block.ranges.ranges().empty() ? start : block.ranges.ranges().back().end;
            blocks.push_back(object({{"id", block.id.value()},
                                     {"functionId", function.key.entity.value()},
                                     {"start", context_.address_string(start)},
                                     {"end", context_.address_string(end)},
                                     {"instructionCount", static_cast<std::int64_t>(block.instruction_starts.size())},
                                     {"isEntry", block.id.value() == entry_id}}));
            const core::Instruction* terminal_instruction = nullptr;
            if (!block.instruction_starts.empty()) {
                const auto address = core::Address{function.key.entry.space, block.instruction_starts.back()};
                if (const auto found = context_.instruction_index_by_address.find(address);
                    found != context_.instruction_index_by_address.end())
                    terminal_instruction = &context_.instructions[found->second];
            }
            for (const auto& successor : block.successors) {
                std::string kind = "unconditional";
                std::string label;
                const auto target_block = std::ranges::find(function.blocks, successor, &core::BasicBlock::id);
                if (terminal_instruction != nullptr &&
                    terminal_instruction->flow.kind == core::FlowKind::conditional_branch &&
                    target_block != function.blocks.end() && !target_block->instruction_starts.empty()) {
                    const auto target_start =
                        core::Address{function.key.entry.space, target_block->instruction_starts.front()};
                    if (terminal_instruction->flow.target == target_start) {
                        kind = "conditional-true";
                        label = "taken";
                    } else if (terminal_instruction->flow.has_fallthrough && terminal_instruction->length > 0 &&
                               terminal_instruction->length <= std::numeric_limits<std::uint64_t>::max() -
                                                                   terminal_instruction->key.address.offset &&
                               target_start.offset ==
                                   terminal_instruction->key.address.offset + terminal_instruction->length) {
                        kind = "conditional-false";
                        label = "fallthrough";
                    }
                }
                auto edge = object({{"id", "edge." + block.id.value() + "." + successor.value()},
                                    {"from", block.id.value()},
                                    {"to", successor.value()},
                                    {"kind", std::move(kind)}})
                                .object();
                if (!label.empty())
                    edge.emplace("label", std::move(label));
                edges.emplace_back(std::move(edge));
            }
        }
        return object({{"functionId", function.key.entity.value()},
                       {"entryBlockId", entry_id},
                       {"blocks", std::move(blocks)},
                       {"edges", std::move(edges)},
                       {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Returns a bounded instruction address range.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue instructions_get(const JsonValue& params) const {
        if (required_string(params, "imageId") != context_.image_id)
            throw RpcError{-32602, "Unknown image ID"};
        const auto start = context_.parse_address(required_string(params, "startAddress"));
        const auto end = context_.parse_address(required_string(params, "endAddress"));
        if (start.offset > end.offset)
            throw RpcError{-32602, "startAddress must not exceed endAddress"};
        std::size_t limit = 512U;
        if (const auto* max = params.find("maxInstructions"); max != nullptr) {
            if (!max->is_number() || max->integer() <= 0)
                throw RpcError{-32602, "maxInstructions must be positive"};
            limit = std::min<std::size_t>(static_cast<std::size_t>(max->integer()), 512U);
        }
        JsonValue::Array values;
        for (const auto& instruction : context_.instructions) {
            if (instruction.key.address.space != start.space || instruction.key.address.offset < start.offset ||
                instruction.key.address.offset > end.offset)
                continue;
            values.push_back(context_.instruction_dto(instruction));
            if (values.size() >= limit)
                break;
        }
        return object(
            {{"imageId", context_.image_id},
             {"startAddress", values.empty() ? context_.address_string(start) : values.front().at("address").string()},
             {"endAddress", values.empty() ? context_.address_string(end) : values.back().at("address").string()},
             {"instructions", std::move(values)},
             {"hasMoreBefore", false},
             {"hasMoreAfter", false},
             {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Rejects unsupported destructive instruction mutation rather than lying
    /// about the native projection after deleting only a presentation row.
    [[nodiscard]] JsonValue instruction_delete(
        const JsonValue& /* JSON request payload for the unsupported instruction deletion operation. */) const {
        throw RpcError{-32001, "Instruction deletion is not yet supported by the native event model"};
    }

    /// Validates and durably replaces an ordinary function prototype through the shared core command.
    /// It also preserves ordinal parameter identity by mapping the native decompiler names to the new editable names,
    /// so generated declarations and body references remain consistent after a prototype edit.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return Mutation result containing the stable function ID, revision, and generated-file impact.
    /// @throws RpcError when the project, prototype, referenced types, or durable command is invalid.
    [[nodiscard]] JsonValue function_prototype_set(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto function_id = required_string(params, "functionId");
        const auto& function = context_.find_function(function_id);
        const auto* prototype = params.find("prototype");
        if (prototype == nullptr || !prototype->is_object())
            throw RpcError{-32602, "prototype must be an object"};

        core::FunctionSignature signature;
        const auto return_type = required_string(*prototype, "returnTypeId");
        if (!context_.facade->query()->data_type(return_type))
            throw RpcError{-32602, "Function prototype references an unknown return type: " + return_type};
        signature.return_type = core::DataTypeId{return_type};
        signature.calling_convention.name = descriptor_string(*prototype, "callingConvention", "unknown");
        if (signature.calling_convention.name.empty())
            throw RpcError{-32602, "Function prototype calling convention cannot be empty"};
        signature.calling_convention.compiler_spec_id = descriptor_string(*prototype, "compilerSpecId");
        const auto flag = [prototype](std::string_view key) {
            const auto* value = prototype->find(key);
            if (value == nullptr)
                return false;
            if (!value->is_boolean())
                throw RpcError{-32602, "Function prototype flag must be boolean: " + std::string(key)};
            return value->boolean();
        };
        signature.variadic = flag("varargs");
        signature.no_return = flag("noReturn");
        signature.inline_hint = flag("inline");
        signature.this_call = flag("thisCall");
        const auto* parameters = prototype->find("parameters");
        if (parameters == nullptr || !parameters->is_array())
            throw RpcError{-32602, "Function prototype parameters must be an array"};
        std::set<std::string> parameter_names;
        std::set<std::string> parameter_ids;
        for (std::size_t index = 0; index < parameters->array().size(); ++index) {
            const auto& value = parameters->array()[index];
            if (!value.is_object())
                throw RpcError{-32602, "Function prototype parameters must be objects"};
            const auto name = required_string(value, "name");
            if (!std::regex_match(name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
                throw RpcError{-32602, "Function prototype parameter name must be a valid C++ identifier"};
            if (!parameter_names.insert(name).second)
                throw RpcError{-32602, "Function prototype parameter names must be unique"};
            const auto id = descriptor_string(value, "id", "parameter." + std::to_string(index));
            if (id.empty() || id.size() > 256 || !std::regex_match(id, std::regex("[A-Za-z_][A-Za-z0-9_.-]*")))
                throw RpcError{-32602, "Function prototype parameter ID must be a stable identifier"};
            if (!parameter_ids.insert(id).second)
                throw RpcError{-32602, "Function prototype parameter IDs must be unique"};
            const auto type_id = required_string(value, "typeId");
            if (!context_.facade->query()->data_type(type_id))
                throw RpcError{-32602, "Function prototype references an unknown parameter type: " + type_id};
            core::FunctionParameter parameter{name,  core::DataTypeId{type_id},
                                              {},    static_cast<std::uint32_t>(index),
                                              false, descriptor_string(value, "comment")};
            parameter.id = id;
            signature.parameters.push_back(std::move(parameter));
        }
        auto previous_signature = function.signature;
        std::vector<std::string> native_source_parameter_names;
        if (!previous_signature && context_.facade) {
            const auto decompiled = context_.facade->decompile(function.key).get();
            if (decompiled && !decompiled->c_source.empty()) {
                previous_signature = context_.recover_signature(function, decompiled->c_source);
                native_source_parameter_names = source_parameter_names(decompiled->c_source, function.name);
            }
        } else if (context_.facade) {
            // The analyzed signature can use PDB names while the body still uses the decompiler's `param_N` names.
            const auto decompiled = context_.facade->decompile(function.key).get();
            if (decompiled && !decompiled->c_source.empty())
                native_source_parameter_names = source_parameter_names(decompiled->c_source, function.name);
        }
        std::vector<std::string> native_parameter_names;
        std::vector<std::string> requested_parameter_names;
        native_parameter_names.reserve(signature.parameters.size());
        requested_parameter_names.reserve(signature.parameters.size());
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            const auto parameter_id = function_id + ".parameter." + std::to_string(index);
            requested_parameter_names.push_back(signature.parameters[index].name);
            if (const auto existing = context_.variable_renames.find(parameter_id);
                existing != context_.variable_renames.end()) {
                native_parameter_names.push_back(existing->second.first);
            } else if (index < native_source_parameter_names.size() && !native_source_parameter_names[index].empty()) {
                native_parameter_names.push_back(native_source_parameter_names[index]);
            } else if (previous_signature && index < previous_signature->parameters.size()) {
                native_parameter_names.push_back(previous_signature->parameters[index].name);
            } else if (const auto known = context_.parameter_symbol_names.find(parameter_id);
                       known != context_.parameter_symbol_names.end()) {
                native_parameter_names.push_back(known->second);
            } else {
                native_parameter_names.emplace_back();
            }
        }
        signature.comment = prototype->find("comment") == nullptr
                                ? (previous_signature ? previous_signature->comment : std::string{})
                                : descriptor_string(*prototype, "comment");
        if (previous_signature && previous_signature->calling_convention.name == signature.calling_convention.name &&
            previous_signature->calling_convention.compiler_spec_id == signature.calling_convention.compiler_spec_id) {
            if (previous_signature->return_type == signature.return_type)
                signature.return_storage = previous_signature->return_storage;
            // Keep ABI assignments for unchanged parameters without carrying stale locations across ABI changes.
            for (auto& parameter : signature.parameters) {
                const auto same_parameter =
                    std::ranges::find_if(previous_signature->parameters, [&](const auto& previous) {
                        return previous.name == parameter.name && previous.type == parameter.type &&
                               previous.ordinal == parameter.ordinal;
                    });
                if (same_parameter != previous_signature->parameters.end()) {
                    parameter.storage = same_parameter->storage;
                    parameter.indirect = same_parameter->indirect;
                    continue;
                }
                const auto same_ordinal =
                    std::ranges::find_if(previous_signature->parameters, [&](const auto& previous) {
                        return previous.ordinal == parameter.ordinal && previous.type == parameter.type;
                    });
                if (same_ordinal != previous_signature->parameters.end()) {
                    parameter.storage = same_ordinal->storage;
                    parameter.indirect = same_ordinal->indirect;
                }
            }
        }
        // Snapshot ABI repair must be able to distinguish an explicit user prototype from analyzer-derived guesses.
        signature.source = "user";
        core::contracts::CommandRequest request{
            core::CommandId{"rpc-set-function-prototype-" + function_id + "-" +
                            std::to_string(context_.source_version())},
            core::ProjectId{context_.project_id},
            core::CorrelationId{"rpc-set-function-prototype-correlation-" + function_id},
            std::nullopt,
            context_.facade->query()->current_revision(),
            core::contracts::ExecutionMode::inline_mode,
            core::contracts::WorkPriority::interactive,
            core::contracts::AssignFunctionSignature{function.key, std::move(signature)}};
        auto committed = context_.facade->execute(request);
        // A completing native delta wave can publish several small revisions after this RPC reads the current
        // prototype. The explicit user prototype is safe to replay, so allow a bounded one-second settling window.
        constexpr std::size_t maximum_revision_conflict_retries = 40U;
        std::size_t revision_conflict_retries{};
        while (!committed && revision_conflict_retries < maximum_revision_conflict_retries &&
               committed.error().message.find("Project revision changed before commit") != std::string::npos) {
            // This RPC has no caller-supplied revision fence; retrying its unchanged explicit prototype is safe when
            // a hypothesis delta wins the short interval between our fresh query and the project writer commit.
            ++revision_conflict_retries;
            telemetry::log(
                telemetry::Severity::debug, "rpc",
                "Retrying function prototype assignment after a concurrent project revision change",
                std::array{telemetry::Field{"recode.rpc.method", std::string{"function/prototype/set"}},
                           telemetry::Field{"recode.rpc.revision_conflict_retry",
                                            static_cast<std::int64_t>(revision_conflict_retries)}});
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
            request.expected_revision = context_.facade->query()->current_revision();
            committed = context_.facade->execute(request);
        }
        if (!committed)
            throw RpcError{-32602, committed.error().message};
        if (committed->status != core::contracts::CommandStatus::completed)
            throw RpcError{-32001, "Function prototype assignment did not complete"};
        // Rebuild name overlays from native spellings so parameter identifiers in the retained decompiler body follow
        // the persisted prototype by ordinal, including edits made after an earlier rename overlay.
        const auto parameter_prefix = function_id + ".parameter.";
        std::erase_if(context_.variable_renames,
                      [&](const auto& rename) { return rename.first.starts_with(parameter_prefix); });
        std::erase_if(context_.parameter_symbol_names,
                      [&](const auto& parameter) { return parameter.first.starts_with(parameter_prefix); });
        for (std::size_t index = 0; index < requested_parameter_names.size(); ++index) {
            const auto parameter_id = parameter_prefix + std::to_string(index);
            const auto& native_name = native_parameter_names[index];
            const auto& requested_name = requested_parameter_names[index];
            if (!native_name.empty() && native_name != requested_name)
                context_.variable_renames[parameter_id] = {native_name, requested_name};
            context_.parameter_symbol_names[parameter_id] = requested_name;
        }
        // A full prototype edit affects only this function's declaration and source artifact.
        context_.refresh_model(true);
        context_.invalidate_function_source_artifacts(function_id);
        ++context_.source_revision;
        const auto revision = committed->committed_revision.value_or(core::Revision{context_.source_version()});
        return context_.type_mutation_result(function_id, revision.value, {});
    }

    /// Returns generated C for a function and records lookup duration, source revision, and cache outcome.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue decompiler_get(const JsonValue& params) const {
        telemetry::Span span{"decompiler.artifact.get", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompiler"};
        bool cache_hit{};
        try {
            const auto function_id = required_string(params, "functionId");
            span.attribute("recode.function.id", function_id);
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto& function = context_.find_function(function_id);
            span.attribute("recode.function.address", static_cast<std::int64_t>(function.key.entry.offset));

            const auto& artifact = context_.generated_source(function, cache_hit);
            span.attribute("recode.decompiler.source_artifact.cache_hit", cache_hit);
            span.attribute("recode.decompiler.source_artifact.cache_outcome", cache_hit ? "hit" : "generated");
            span.attribute("recode.source.version", static_cast<std::int64_t>(context_.source_version()));
            const std::string_view cache_outcome = cache_hit ? "cache_hit" : "generated";
            span.result(cache_outcome);
            // One bounded DEBUG record makes cache-only reads visible in focused decompiler Loki queries.
            telemetry::log(
                telemetry::Severity::debug, "decompiler", "Generated function source artifact returned",
                std::array{
                    telemetry::Field{"recode.function.id", function.key.entity.value()},
                    telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.key.entry.offset)},
                    telemetry::Field{"recode.decompiler.source_artifact.cache_hit", cache_hit},
                    telemetry::Field{"recode.decompiler.source_artifact.cache_outcome", std::string{cache_outcome}},
                    telemetry::Field{"recode.source.version", static_cast<std::int64_t>(context_.source_version())},
                    telemetry::Field{"recode.result", std::string{cache_outcome}}});
            return object({{"functionId", function.key.entity.value()},
                           {"language", "c"},
                           {"source", artifact},
                           {"version", static_cast<std::int64_t>(context_.source_version())}});
        } catch (...) {
            span.fail("Function source artifact retrieval failed");
            throw;
        }
    }

    /// Decompiles one candidate by durable identity and keeps that identity in the source response.
    /// @param params JSON-RPC parameter object containing `candidateId`.
    /// @return Candidate-specific C, High P-Code, control-flow text, status, and pinned revision.
    /// @throws RpcError when the project/candidate is unavailable, the worker fails, or the decompiler returns a
    /// different body identity.
    [[nodiscard]] JsonValue candidate_decompiler_get(const JsonValue& params) const {
        telemetry::Span span{"decompiler.candidate.get", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompiler"};
        const auto candidate_id = required_string(params, "candidateId");
        span.attribute("recode.hypothesis.candidate_decompile", true);
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            core::Result<core::Decompilation> result = std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable, "Candidate decompilation did not run"));
            try {
                result = context_.facade->decompile_candidate(core::HypothesisId{candidate_id}).get();
            } catch (const std::exception& error) {
                throw RpcError{-32000, "Candidate decompilation failed: " + std::string{error.what()}};
            } catch (...) {
                throw RpcError{-32000, "Candidate decompilation failed with an unknown worker exception"};
            }
            if (!result)
                throw_project_error(result.error());
            if (result->body_hypothesis != core::HypothesisId{candidate_id})
                throw RpcError{-32000, "Candidate decompiler returned a mismatched body identity"};
            span.attribute("recode.function.id", result->function.entity.value());
            span.attribute("recode.function.address", static_cast<std::int64_t>(result->function.entry.offset));
            span.attribute("recode.source.version", static_cast<std::int64_t>(result->read_revision.value));
            span.attribute("recode.hypothesis.graph_published", result->graph_hypotheses.has_value());
            span.attribute("recode.hypothesis.graph_publish_failed", result->graph_hypothesis_diagnostic.has_value());
            if (result->graph_hypotheses) {
                span.attribute(
                    "recode.decompiler.candidate.abi_high_call_target_count",
                    static_cast<std::int64_t>(result->graph_hypotheses->abi_high_call_target_candidate_count));
                span.attribute(
                    "recode.decompiler.candidate.abi_high_call_target_unmatched_raw_call_count",
                    static_cast<std::int64_t>(result->graph_hypotheses->abi_high_call_target_unmatched_raw_call_count));
                span.attribute("recode.decompiler.candidate.abi_high_call_target_budget_exceeded",
                               result->graph_hypotheses->abi_high_call_target_binding_budget_exceeded);
                span.attribute("recode.decompiler.candidate.abi_call_endpoint_hypothesis_count",
                               static_cast<std::int64_t>(result->graph_hypotheses->abi_call_endpoint_hypothesis_count));
                span.attribute(
                    "recode.decompiler.candidate.abi_call_return_endpoint_hypothesis_count",
                    static_cast<std::int64_t>(result->graph_hypotheses->abi_call_return_endpoint_hypothesis_count));
                span.attribute(
                    "recode.decompiler.candidate.abi_call_endpoint_incomplete_graph_pair_count",
                    static_cast<std::int64_t>(result->graph_hypotheses->abi_call_endpoint_incomplete_graph_pair_count));
                span.attribute("recode.decompiler.candidate.abi_call_endpoint_binding_budget_exceeded",
                               result->graph_hypotheses->abi_call_endpoint_binding_budget_exceeded);
                span.attribute("recode.decompiler.candidate.abi_call_return_endpoint_incomplete_graph_pair_count",
                               static_cast<std::int64_t>(
                                   result->graph_hypotheses->abi_call_return_endpoint_incomplete_graph_pair_count));
            }
            span.result(result->graph_hypothesis_diagnostic ? "source_completed_graph_unavailable" : "completed");
            return object(
                {{"candidateId", candidate_id},
                 {"functionId", result->function.entity.value()},
                 {"entry", context_.address_string(result->function.entry)},
                 {"revision", static_cast<std::int64_t>(result->read_revision.value)},
                 {"status", std::string{decompilation_status(result->status)}},
                 {"language", "c"},
                 {"source", result->c_source},
                 {"highPcode", result->high_pcode},
                 {"controlFlow", result->control_flow_text},
                 {"graphHypothesisDiagnostic",
                  result->graph_hypothesis_diagnostic ? JsonValue{*result->graph_hypothesis_diagnostic} : JsonValue{}},
                 {"graphHypotheses",
                  result->graph_hypotheses
                      ? object(
                            {{"highCfgId", result->graph_hypotheses->high_cfg.value()},
                             {"dataFlowId", result->graph_hypotheses->data_flow.value()},
                             {"conditionExpressionCount",
                              static_cast<std::int64_t>(result->graph_hypotheses->condition_expression_count)},
                             {"edgeGuardCount", static_cast<std::int64_t>(result->graph_hypotheses->edge_guard_count)},
                             {"abiHighValueBindingVersion",
                              result->graph_hypotheses->abi_high_value_binding_rule_version},
                             {"abiHighValueCandidateCount",
                              static_cast<std::int64_t>(result->graph_hypotheses->abi_high_value_candidate_count)},
                             {"abiHighValueUnmatchedSlotObservationCount",
                              static_cast<std::int64_t>(
                                  result->graph_hypotheses->abi_high_value_unmatched_slot_observation_count)},
                             {"abiHighValueBindingBudgetExceeded",
                              result->graph_hypotheses->abi_high_value_binding_budget_exceeded},
                             {"abiHighCallTargetBindingVersion",
                              result->graph_hypotheses->abi_high_call_target_binding_rule_version},
                             {"abiHighCallTargetCandidateCount",
                              static_cast<std::int64_t>(
                                  result->graph_hypotheses->abi_high_call_target_candidate_count)},
                             {"abiHighCallTargetUnmatchedRawCallCount",
                              static_cast<std::int64_t>(
                                  result->graph_hypotheses->abi_high_call_target_unmatched_raw_call_count)},
                             {"abiHighCallTargetBindingBudgetExceeded",
                              result->graph_hypotheses->abi_high_call_target_binding_budget_exceeded},
                             {"callTargetHypothesisCount",
                              static_cast<std::int64_t>(result->graph_hypotheses->call_target_hypothesis_count)},
                             {"abiCallEndpointHypothesisCount",
                              static_cast<std::int64_t>(result->graph_hypotheses->abi_call_endpoint_hypothesis_count)},
                             {"abiCallReturnEndpointHypothesisCount",
                              static_cast<std::int64_t>(
                                  result->graph_hypotheses->abi_call_return_endpoint_hypothesis_count)},
                             {"abiCallEndpointIncompleteGraphPairCount",
                              static_cast<std::int64_t>(
                                  result->graph_hypotheses->abi_call_endpoint_incomplete_graph_pair_count)},
                             {"abiCallReturnEndpointIncompleteGraphPairCount",
                              static_cast<std::int64_t>(
                                  result->graph_hypotheses->abi_call_return_endpoint_incomplete_graph_pair_count)},
                             {"abiCallEndpointBindingBudgetExceeded",
                              result->graph_hypotheses->abi_call_endpoint_binding_budget_exceeded},
                             {"exportFingerprint", result->graph_hypotheses->export_fingerprint},
                             {"publishedRevision",
                              static_cast<std::int64_t>(result->graph_hypotheses->published_revision.value)}})
                      : JsonValue{}}});
        } catch (...) {
            span.fail("Candidate decompilation retrieval failed");
            throw;
        }
    }

    /// Returns the requested Full SSA or backend-simplified graph with bounded mode and result telemetry.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue high_pcode_get(const JsonValue& params) const {
        telemetry::Span span{"high_pcode.graph.get", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "decompiler"};
        try {
            const auto function_id = required_string(params, "functionId");
            const auto* requested_mode = params.find("mode");
            const std::string mode = requested_mode == nullptr     ? "full"
                                     : requested_mode->is_string() ? requested_mode->string()
                                                                   : std::string{};
            if (mode != "full" && mode != "simplified")
                throw RpcError{-32602, "mode must be either full or simplified"};

            const auto& function = context_.find_function(function_id);
            const auto& artifact = context_.high_pcode_artifact(function);
            auto graph = object({
                {"functionId", function.key.entity.value()},
                {"version", static_cast<std::int64_t>(context_.source_version())},
                {"text", artifact.high_pcode},
                {"operations", artifact.high_pcode_operations},
                {"values", artifact.high_pcode_values},
                {"instructions", artifact.high_pcode_instructions},
                {"highControlFlowBlocks", artifact.high_control_flow_blocks},
                {"highControlFlowEdges", artifact.high_control_flow_edges},
                {"mode", "full"},
            });
            const auto original_operation_count = graph.at("operations").array().size();
            span.attribute("recode.function.id", function_id);
            span.attribute("recode.high_pcode.mode", mode);
            span.attribute("recode.high_pcode.input_operation_count",
                           static_cast<std::int64_t>(original_operation_count));

            if (mode == "simplified") {
                telemetry::Span simplification_span{"high_pcode.graph.simplify", telemetry::current_operation_id(),
                                                    telemetry::SpanKind::internal, "decompiler"};
                try {
                    graph = simplify_high_pcode_graph(graph);
                    const auto simplified_operation_count = graph.at("operations").array().size();
                    const auto edge_only_value_count = graph.at("edgeOnlyValueIds").array().size();
                    simplification_span.attribute("recode.high_pcode.input_operation_count",
                                                  static_cast<std::int64_t>(original_operation_count));
                    simplification_span.attribute("recode.high_pcode.output_operation_count",
                                                  static_cast<std::int64_t>(simplified_operation_count));
                    simplification_span.attribute(
                        "recode.high_pcode.contracted_operation_count",
                        static_cast<std::int64_t>(original_operation_count - simplified_operation_count));
                    simplification_span.attribute("recode.high_pcode.edge_only_value_count",
                                                  static_cast<std::int64_t>(edge_only_value_count));
                    simplification_span.result("completed");
                    telemetry::log(telemetry::Severity::debug, "decompiler", "High P-Code graph simplified",
                                   std::array{telemetry::Field{"recode.function.id", function_id},
                                              telemetry::Field{"recode.high_pcode.input_operation_count",
                                                               static_cast<std::int64_t>(original_operation_count)},
                                              telemetry::Field{"recode.high_pcode.output_operation_count",
                                                               static_cast<std::int64_t>(simplified_operation_count)},
                                              telemetry::Field{"recode.high_pcode.contracted_operation_count",
                                                               static_cast<std::int64_t>(original_operation_count -
                                                                                         simplified_operation_count)},
                                              telemetry::Field{"recode.high_pcode.edge_only_value_count",
                                                               static_cast<std::int64_t>(edge_only_value_count)},
                                              telemetry::Field{"recode.result", std::string{"completed"}}});
                } catch (...) {
                    simplification_span.fail("High P-Code graph simplification failed");
                    throw;
                }
            }

            span.attribute("recode.high_pcode.output_operation_count",
                           static_cast<std::int64_t>(graph.at("operations").array().size()));
            span.result(mode);
            return graph;
        } catch (...) {
            span.fail("High P-Code graph retrieval failed");
            throw;
        }
    }

private:
    /// Holds the rendered document and bounded semantic counts returned beside its Markdown.
    struct RenderedFunctionReport final {
        /// Display name used in the report heading and RPC result.
        std::string name;
        /// Complete Ghidra-oracle-style Markdown document for one function.
        std::string markdown;
        /// Number of owned machine instructions included in the low-P-Code section.
        std::size_t original_instruction_count{};
        /// Number of low-P-Code operations successfully rendered for the function.
        std::size_t pcode_operation_count{};
    };

    /// Stores the address-ordered local functions reached by or targeting one function.
    struct FunctionCallRelationships final {
        /// Unique local callees resolved from direct call flow or cross-function tail branches.
        std::vector<const core::FunctionSnapshot*> callees;
        /// Unique local caller functions whose direct calls or cross-function branches resolve here.
        std::vector<const core::FunctionSnapshot*> callers;
        /// Number of cross-function branch sites reported as tail-call relationships.
        std::size_t tail_branch_call_site_count{};
    };

    /// Builds deterministic local call relationships from decoded calls and cross-function tail branches.
    /// @return Relationships indexed by stable function entity ID; unresolved and indirect targets are omitted.
    [[nodiscard]] std::map<std::string, FunctionCallRelationships> build_function_call_relationships() const {
        std::map<core::Address, const core::FunctionSnapshot*> functions_by_entry;
        std::map<core::Address, const core::FunctionSnapshot*> functions_by_instruction;
        std::map<std::string, const core::FunctionSnapshot*> functions_by_id;
        std::map<std::string, std::set<std::string>> callees_by_function;
        std::map<std::string, std::set<std::string>> callers_by_function;
        std::map<std::string, std::size_t> tail_branch_call_sites_by_function;
        std::vector<const core::FunctionSnapshot*> body_fallback_functions;

        for (const auto& function : context_.functions) {
            if (function.external)
                continue;
            const auto* function_pointer = std::addressof(function);
            const auto& function_id = function.key.entity.value();
            functions_by_entry.emplace(function.key.entry, function_pointer);
            functions_by_id.emplace(function_id, function_pointer);
            callees_by_function.try_emplace(function_id);
            callers_by_function.try_emplace(function_id);
            if (function.instruction_starts.empty()) {
                // Old snapshots can lack instruction ownership indexes, so retain body-range lookup as a fallback.
                body_fallback_functions.push_back(function_pointer);
                continue;
            }
            for (const auto offset : function.instruction_starts)
                functions_by_instruction.try_emplace(core::Address{function.key.entry.space, offset}, function_pointer);
        }

        for (const auto& instruction : context_.instructions) {
            const auto kind = instruction.flow.kind;
            const bool direct_call_flow = kind == core::FlowKind::call || kind == core::FlowKind::conditional_call;
            const bool direct_branch_candidate = kind == core::FlowKind::branch;
            if ((!direct_call_flow && !direct_branch_candidate) || !instruction.flow.target)
                continue;

            const core::FunctionSnapshot* caller{};
            if (const auto owner = functions_by_instruction.find(instruction.key.address);
                owner != functions_by_instruction.end()) {
                caller = owner->second;
            } else {
                for (const auto* fallback : body_fallback_functions) {
                    if (fallback->key.entry.space == instruction.key.address.space &&
                        fallback->body.contains(instruction.key.address)) {
                        caller = fallback;
                        break;
                    }
                }
            }
            if (caller == nullptr)
                continue;

            const auto callee = functions_by_entry.find(*instruction.flow.target);
            // Imported or unresolved targets have no local address-named function report to link from this export.
            if (callee == functions_by_entry.end())
                continue;

            const auto& caller_id = caller->key.entity.value();
            const auto& callee_id = callee->second->key.entity.value();
            if (direct_branch_candidate) {
                // A branch to a different function entry outside the caller's body transfers the original
                // continuation, so report it as a tail call even when the instruction remains BRANCH in P-Code.
                if (caller_id == callee_id || caller->body.contains(*instruction.flow.target))
                    continue;
                ++tail_branch_call_sites_by_function[caller_id];
            }

            callees_by_function[caller_id].insert(callee_id);
            callers_by_function[callee_id].insert(caller_id);
        }

        std::map<std::string, FunctionCallRelationships> relationships;
        for (const auto& [function_id, function] : functions_by_id) {
            auto& function_relationships = relationships[function_id];
            for (const auto& callee_id : callees_by_function.at(function_id))
                function_relationships.callees.push_back(functions_by_id.at(callee_id));
            for (const auto& caller_id : callers_by_function.at(function_id))
                function_relationships.callers.push_back(functions_by_id.at(caller_id));
            function_relationships.tail_branch_call_site_count = tail_branch_call_sites_by_function[function_id];
            const auto by_entry = [](const auto* left, const auto* right) {
                if (left->key.entry != right->key.entry)
                    return left->key.entry < right->key.entry;
                return left->key.entity < right->key.entity;
            };
            std::ranges::sort(function_relationships.callees, by_entry);
            std::ranges::sort(function_relationships.callers, by_entry);
        }
        return relationships;
    }

    /// Escapes table metadata using the same pipe and line-break rules as the PyGhidra report.
    /// @param value Arbitrary metadata value that will appear in a Markdown table cell.
    /// @return Text with table separators escaped and line breaks represented as `<br>`.
    [[nodiscard]] static std::string report_markdown_cell(std::string_view value) {
        std::string rendered;
        rendered.reserve(value.size());
        for (const auto character : value) {
            if (character == '|')
                rendered += "\\|";
            else if (character == '\r')
                continue;
            else if (character == '\n')
                rendered += "<br>";
            else
                rendered.push_back(character);
        }
        return rendered;
    }

    /// Wraps one report value in a code span whose delimiter cannot be closed by that value.
    /// @param value Text displayed as inline code in the Markdown report.
    /// @return A valid inline-code span with a delimiter longer than any run in the value.
    [[nodiscard]] static std::string report_inline_code(std::string_view value) {
        std::size_t longest_backtick_run{};
        std::size_t current_backtick_run{};
        for (const auto character : value) {
            if (character == '`') {
                ++current_backtick_run;
                longest_backtick_run = std::max(longest_backtick_run, current_backtick_run);
            } else {
                current_backtick_run = 0U;
            }
        }
        const std::string delimiter(std::max<std::size_t>(longest_backtick_run + 1U, 1U), '`');
        const bool needs_padding = !value.empty() &&
                                   (value.front() == '`' || value.back() == '`' || value.front() == ' ' ||
                                    value.back() == ' ');
        return delimiter + (needs_padding ? " " : "") + std::string{value} + (needs_padding ? " " : "") + delimiter;
    }

    /// Builds a fenced code block that remains valid when decompiler output contains backticks.
    /// @param content Decompiled source or low-P-Code text placed inside the fence.
    /// @param language Optional Markdown code-language hint such as `c` or `text`.
    /// @return Complete fenced block with trailing content whitespace normalized.
    [[nodiscard]] static std::string report_code_fence(std::string_view content, std::string_view language = {}) {
        std::size_t longest_backtick_run{};
        std::size_t current_backtick_run{};
        for (const auto character : content) {
            if (character == '`') {
                ++current_backtick_run;
                longest_backtick_run = std::max(longest_backtick_run, current_backtick_run);
            } else {
                current_backtick_run = 0U;
            }
        }
        const std::string delimiter(std::max<std::size_t>(longest_backtick_run + 1U, 3U), '`');
        const auto end = content.find_last_not_of(" \t\r\n");
        const auto trimmed = end == std::string_view::npos ? std::string_view{} : content.substr(0U, end + 1U);
        std::string normalized;
        normalized.reserve(trimmed.size());
        std::size_t line_start{};
        while (line_start < trimmed.size()) {
            const auto newline = trimmed.find('\n', line_start);
            const auto line_end = newline == std::string_view::npos ? trimmed.size() : newline;
            const auto content_end = trimmed.substr(line_start, line_end - line_start).find_last_not_of(" \t\r");
            if (content_end != std::string_view::npos)
                normalized.append(trimmed.substr(line_start, content_end + 1U));
            if (newline != std::string_view::npos) {
                // Markdown code blocks should not retain decompiler padding as trailing-space syntax.
                normalized.push_back('\n');
                line_start = newline + 1U;
            } else {
                line_start = trimmed.size();
            }
        }
        return delimiter + std::string{language} + "\n" + normalized + "\n" + delimiter;
    }

    /// Formats one p-code storage location with the symbol spelling used by the oracle report.
    /// @param location Register, constant, unique, or address-space value carried by the operation.
    /// @return Ghidra-style varnode text with explicit byte width where applicable.
    [[nodiscard]] std::string report_pcode_varnode(const core::StorageLocation& location) const {
        const auto& space = location.space.name();
        if (space == "const")
            return std::format("0x{:X}:{}", location.offset, location.size);
        if (space == "register") {
            if (context_.facade) {
                const auto name = context_.facade->register_name(space, location.offset, location.size);
                if (!name.empty())
                    return name;
            }
            return std::format("register[0x{:X}]:{}", location.offset, location.size);
        }
        if (space == "unique")
            return std::format("unique_{:X}:{}", location.offset, location.size);
        return std::format("{}[0x{:X}]:{}", space, location.offset, location.size);
    }

    /// Renders one low-P-Code operation in the same function-call notation as Ghidra's PcodeOp mnemonic.
    /// @param operation Canonical p-code operation whose output and ordered inputs are preserved.
    /// @return Assignment-like mnemonic text with every input varnode shown in order.
    [[nodiscard]] std::string report_pcode_operation(const core::PcodeOp& operation) const {
        std::string expression{core::pcode_opcode_name(operation.opcode)};
        expression.push_back('(');
        const bool memory_access = operation.memory_space &&
                                   (operation.opcode == core::PcodeOpcode::load ||
                                    operation.opcode == core::PcodeOpcode::store);
        for (std::size_t index = 0; index < operation.inputs.size(); ++index) {
            if (index != 0U)
                expression += ", ";
            if (memory_access && index == 0U) {
                // The persisted selector offset is provider-specific; its canonical address-space name is stable.
                expression += operation.memory_space->name();
            } else {
                expression += report_pcode_varnode(operation.inputs[index]);
            }
        }
        expression.push_back(')');
        if (operation.output)
            return report_pcode_varnode(*operation.output) + " = " + expression;
        return expression;
    }

    /// Restores the mnemonic prefix when the persisted assembly field contains operands only.
    /// @param instruction Decoded instruction carrying a mnemonic and its native assembly spelling.
    /// @return One full display line matching Ghidra's instruction string convention.
    [[nodiscard]] static std::string report_instruction_assembly(const core::Instruction& instruction) {
        const auto first = instruction.assembly.find_first_not_of(" \t\r\n");
        const auto operand_text = first == std::string::npos
                                      ? std::string_view{}
                                      : std::string_view{instruction.assembly}.substr(first);
        if (operand_text.empty())
            return instruction.mnemonic;
        if (instruction.mnemonic.empty())
            return std::string{operand_text};

        const auto begins_with_mnemonic = operand_text.size() >= instruction.mnemonic.size() &&
                                          std::ranges::equal(
                                              instruction.mnemonic,
                                              operand_text.substr(0U, instruction.mnemonic.size()),
                                              [](char expected, char actual) {
                                                  return std::toupper(static_cast<unsigned char>(expected)) ==
                                                         std::toupper(static_cast<unsigned char>(actual));
                                              });
        return begins_with_mnemonic ? std::string{operand_text}
                                   : instruction.mnemonic + " " + std::string{operand_text};
    }

    /// Appends stable Markdown links for the unique direct callees and callers of one function.
    /// @param lines Report lines receiving the call-relationship section.
    /// @param relationships Address-ordered local caller and callee snapshots for the current function.
    /// @param exported_function_ids IDs whose Markdown files are included in this RPC response.
    void append_call_relationships(std::vector<std::string>& lines, const FunctionCallRelationships& relationships,
                                  const std::set<std::string>& exported_function_ids) const {
        lines.insert(lines.end(), {"", "## Call relationships", "", "<details>",
                                   "<summary>Show called and calling functions</summary>", "",
                                   "### Functions called", ""});
        const auto append_group = [&](const std::vector<const core::FunctionSnapshot*>& related_functions) {
            if (related_functions.empty()) {
                lines.emplace_back("- None");
                lines.emplace_back("");
                return;
            }
            for (const auto* related : related_functions) {
                const auto filename = std::format("FUN_{:X}.md", related->key.entry.offset);
                const auto name = related->name.empty()
                                      ? std::format("FUN_{:X}", related->key.entry.offset)
                                      : related->name;
                const auto export_note = exported_function_ids.contains(related->key.entity.value())
                                             ? std::string{}
                                             : std::string{" *(report not included in this sample)*"};
                lines.push_back("- [" + filename + "](" + filename + ") — " + report_inline_code(name) + " at " +
                                report_inline_code(context_.address_string(related->key.entry)) + export_note);
            }
            lines.emplace_back("");
        };
        append_group(relationships.callees);
        lines.insert(lines.end(), {"### Calling functions", ""});
        append_group(relationships.callers);
        lines.emplace_back("</details>");
        lines.emplace_back("");
    }

    /// Assembles one per-function report from canonical snapshots, decoded low P-Code, and generated C source.
    /// @param function Local function snapshot selected from the active project.
    /// @param memory_regions Current image regions used to identify the blocks intersecting the body.
    /// @param call_relationships Unique local callers and callees detected for the selected function.
    /// @param exported_function_ids IDs whose Markdown files are included in this RPC response.
    /// @return Markdown and instruction counters used by the batch response and telemetry.
    [[nodiscard]] RenderedFunctionReport render_function_report(
        const core::FunctionSnapshot& function, const std::vector<core::MemoryRegion>& memory_regions,
        const FunctionCallRelationships& call_relationships,
        const std::set<std::string>& exported_function_ids) const {
        RenderedFunctionReport rendered;
        rendered.name = function.name.empty() ? std::format("FUN_{:X}", function.key.entry.offset) : function.name;
        const auto entry = context_.address_string(function.key.entry);
        const auto metadata = context_.function_metadata(function);
        const auto* signature_value = metadata.find("signature");
        std::string signature = signature_value != nullptr && signature_value->is_string()
                                    ? signature_value->string()
                                    : rendered.name;
        const auto calling_convention = function.signature ? function.signature->calling_convention.name : std::string{};
        if (!calling_convention.empty() && calling_convention != "unknown") {
            const auto argument_list = signature.find('(');
            const auto function_name_offset = signature.rfind(rendered.name, argument_list);
            // The final name occurrence before arguments is the function identifier; an earlier one may belong to a
            // qualified return type such as `engine::Asset*` for the `Asset` constructor.
            if (function_name_offset != std::string::npos)
                signature.insert(function_name_offset, calling_convention + " ");
        }
        const auto namespace_name = function.namespace_name.empty() ? std::string{"Global"} : function.namespace_name;

        std::uint64_t body_address_count{};
        std::vector<std::string> body_ranges;
        body_ranges.reserve(function.body.ranges().size());
        for (const auto& range : function.body.ranges()) {
            body_ranges.push_back(context_.address_string(range.start) + "-" + context_.address_string(range.end));
            const auto difference = range.end.offset - range.start.offset;
            const auto range_count = difference == std::numeric_limits<std::uint64_t>::max()
                                         ? difference
                                         : difference + 1U;
            if (range_count > std::numeric_limits<std::uint64_t>::max() - body_address_count)
                body_address_count = std::numeric_limits<std::uint64_t>::max();
            else
                body_address_count += range_count;
        }
        std::string body_ranges_text;
        for (const auto& range : body_ranges) {
            if (!body_ranges_text.empty())
                body_ranges_text += ", ";
            body_ranges_text += range;
        }
        if (body_ranges_text.empty())
            body_ranges_text = "<empty body>";

        std::vector<const core::MemoryRegion*> intersecting_regions;
        for (const auto& region : memory_regions) {
            const bool intersects = std::ranges::any_of(function.body.ranges(), [&](const auto& range) {
                return region.range.start.space == range.start.space &&
                       region.range.start.offset <= range.end.offset && range.start.offset <= region.range.end.offset;
            });
            if (intersects)
                intersecting_regions.push_back(std::addressof(region));
        }
        std::ranges::sort(intersecting_regions, [](const auto* left, const auto* right) {
            if (left->name != right->name)
                return left->name < right->name;
            if (left->range.start != right->range.start)
                return left->range.start < right->range.start;
            return left->id < right->id;
        });

        std::vector<const core::Instruction*> owned_instructions;
        std::set<std::uint64_t> instruction_starts(function.instruction_starts.begin(),
                                                   function.instruction_starts.end());
        for (const auto& instruction : context_.instructions) {
            if (instruction.key.address.space != function.key.entry.space || !function.body.contains(instruction.key.address))
                continue;
            // Older snapshots may omit instruction starts, so the canonical body ranges remain the fallback owner.
            if (!instruction_starts.empty() && !instruction_starts.contains(instruction.key.address.offset))
                continue;
            owned_instructions.push_back(std::addressof(instruction));
        }
        std::ranges::sort(owned_instructions, {}, [](const auto* instruction) { return instruction->key.address; });
        owned_instructions.erase(
            std::unique(owned_instructions.begin(), owned_instructions.end(), [](const auto* left, const auto* right) {
                return left->key.address == right->key.address;
            }),
            owned_instructions.end());

        std::vector<std::pair<const core::Instruction*, std::vector<std::string>>> low_pcode_rows;
        low_pcode_rows.reserve(owned_instructions.size());
        for (const auto* instruction : owned_instructions) {
            std::vector<std::string> operations_text;
            try {
                const auto operations = context_.low_pcode_operations
                                            ? context_.low_pcode_operations(*instruction)
                                            : instruction->pcode.operations;
                if (operations.empty()) {
                    operations_text.emplace_back("<instruction has no p-code operations>");
                } else {
                    rendered.pcode_operation_count += operations.size();
                    operations_text.reserve(operations.size());
                    for (const auto& operation : operations)
                        operations_text.push_back(report_pcode_operation(operation));
                }
            } catch (const std::exception& error) {
                // A single missing low-P-Code decode remains visible without suppressing the rest of the function.
                operations_text.push_back("<p-code extraction failed: " + std::string{error.what()} + ">");
            } catch (...) {
                operations_text.emplace_back("<p-code extraction failed: unknown error>");
            }
            low_pcode_rows.emplace_back(instruction, std::move(operations_text));
        }
        rendered.original_instruction_count = low_pcode_rows.size();

        std::vector<std::string> lines{
            "# Function " + report_inline_code(rendered.name) + " at " + report_inline_code(entry),
            "",
            "## Function information",
            "",
            "- **Entry address:** " + report_inline_code(entry),
            "- **Name:** " + report_inline_code(report_markdown_cell(rendered.name)),
            "- **Namespace:** " + report_inline_code(report_markdown_cell(namespace_name)),
            "- **Signature:** " + report_inline_code(report_markdown_cell(signature)),
            "- **Body ranges:** " + report_inline_code(body_ranges_text),
            "- **Body address count:** " + report_inline_code(std::to_string(body_address_count)),
            "- **Function kind:** " + report_inline_code(function.thunk_target ? "thunk" : "ordinary"),
            "- **Thunk:** " + report_inline_code(function.thunk_target ? "true" : "false"),
            "- **No return:** " + report_inline_code(function.no_return ||
                                                               (function.signature && function.signature->no_return)
                                                           ? "true"
                                                           : "false"),
            "- **Calling convention:** " +
                report_inline_code(function.signature && !function.signature->calling_convention.name.empty()
                                       ? function.signature->calling_convention.name
                                       : "unknown"),
            "",
            "### Memory blocks",
            "",
            "| Block | Range | Permissions | State |",
            "| --- | --- | --- | --- |",
        };
        if (intersecting_regions.empty()) {
            lines.emplace_back("| `<unmapped>` | | | |");
        } else {
            for (const auto* region : intersecting_regions) {
                std::string permissions;
                permissions += region->permissions.readable ? 'R' : '-';
                permissions += region->permissions.writable ? 'W' : '-';
                permissions += region->permissions.executable ? 'X' : '-';
                const auto range = context_.address_string(region->range.start) + "-" +
                                   context_.address_string(region->range.end);
                // MemoryStateChanged v1 omits the loader's initialized bit; decoded bytes prove this body is mapped.
                const bool has_decoded_bytes = std::ranges::any_of(owned_instructions, [&](const auto* instruction) {
                    return region->range.contains(instruction->key.address) && !instruction->bytes.empty();
                });
                const auto block_state = region->initialized || has_decoded_bytes ? "initialized" : "uninitialized";
                lines.push_back("| " + report_inline_code(report_markdown_cell(region->name)) + " | " +
                                report_inline_code(range) + " | " + report_inline_code(permissions) + " | " +
                                report_inline_code(block_state) + " |");
            }
        }

        append_call_relationships(lines, call_relationships, exported_function_ids);
        lines.insert(lines.end(), {"## Low p-code", "",
                                   "- **Original instructions:** " +
                                       report_inline_code(std::to_string(rendered.original_instruction_count)),
                                   "- **P-code instructions (operations):** " +
                                       report_inline_code(std::to_string(rendered.pcode_operation_count)),
                                   "", "<details>", "<summary>Expand low p-code</summary>", ""});
        for (const auto& [instruction, operations] : low_pcode_rows) {
            const auto assembly = report_instruction_assembly(*instruction);
            lines.push_back("### " + report_inline_code(context_.address_string(instruction->key.address)) + " " +
                            report_inline_code(assembly));
            lines.emplace_back("");
            std::string operation_text;
            for (const auto& operation : operations) {
                if (!operation_text.empty())
                    operation_text.push_back('\n');
                operation_text += operation;
            }
            lines.push_back(report_code_fence(operation_text, "text"));
            lines.emplace_back("");
        }
        lines.insert(lines.end(), {"</details>", "", "## Decompiled C", ""});
        std::string decompiled_source;
        try {
            if (!context_.generated_source)
                throw std::runtime_error("generated source callback is unavailable");
            bool cache_hit{};
            decompiled_source = context_.generated_source(function, cache_hit);
        } catch (const std::exception& error) {
            // Preserve useful address and P-Code evidence when source generation fails for one function.
            decompiled_source = "<decompilation failed: " + std::string{error.what()} + ">";
        } catch (...) {
            decompiled_source = "<decompilation failed: unknown error>";
        }
        lines.push_back(report_code_fence(decompiled_source, "c"));
        lines.emplace_back("");

        for (std::size_t index = 0; index < lines.size(); ++index) {
            if (index != 0U)
                rendered.markdown.push_back('\n');
            rendered.markdown += lines[index];
        }
        return rendered;
    }

    /// Extracts native parameter identifiers from one decompiler declaration for prototype-to-body overlays.
    /// @param source Decompiled function text whose declaration and body remain owned by the facade.
    /// @param function_name Canonical function name used to locate the declaration before its parameter list.
    /// @return Parameter names in declaration order, excluding the special empty `void` parameter list.
    [[nodiscard]] static std::vector<std::string> source_parameter_names(std::string_view source,
                                                                          std::string_view function_name) {
        auto name_offset = function_name.empty() ? std::string_view::npos : source.find(function_name);
        auto open = name_offset == std::string_view::npos ? std::string_view::npos
                                                         : source.find('(', name_offset + function_name.size());
        if (open == std::string_view::npos)
            open = source.find('(');
        if (open == std::string_view::npos)
            return {};

        std::size_t close = open + 1U;
        std::size_t depth = 1U;
        for (; close < source.size() && depth != 0U; ++close) {
            if (source[close] == '(')
                ++depth;
            else if (source[close] == ')')
                --depth;
        }
        if (depth != 0U)
            return {};
        --close;

        /// Removes only surrounding declaration whitespace before extracting one identifier.
        /// @param value One native C parameter declaration or subrange.
        /// @return The same view without leading or trailing ASCII whitespace.
        const auto trim = [](std::string_view value) {
            const auto start = value.find_first_not_of(" \t\r\n");
            if (start == std::string_view::npos)
                return value.substr(value.size());
            const auto end = value.find_last_not_of(" \t\r\n");
            return value.substr(start, end - start + 1U);
        };
        std::vector<std::string> names;
        std::size_t parameter_start = open + 1U;
        std::size_t nested_parentheses = 0U;
        std::size_t nested_brackets = 0U;
        /// Appends the final ordinary identifier from one comma-delimited parameter declaration.
        /// @param parameter Parameter declaration text with nested function/array commas already isolated.
        /// @return No value; unidentifiable declarations are skipped so only exact source names become overlays.
        const auto append_parameter_name = [&](std::string_view parameter) {
            parameter = trim(parameter);
            if (parameter.empty() || parameter == "void" || parameter == "...")
                return;
            auto end = parameter.size();
            while (end > 0U && std::isspace(static_cast<unsigned char>(parameter[end - 1U])))
                --end;
            auto start = end;
            while (start > 0U) {
                const auto character = static_cast<unsigned char>(parameter[start - 1U]);
                if (std::isalnum(character) == 0 && parameter[start - 1U] != '_')
                    break;
                --start;
            }
            if (start == end)
                return;
            const auto candidate = parameter.substr(start, end - start);
            if (!std::isalpha(static_cast<unsigned char>(candidate.front())) && candidate.front() != '_')
                return;
            names.emplace_back(candidate);
        };
        for (std::size_t cursor = open + 1U; cursor < close; ++cursor) {
            if (source[cursor] == '(')
                ++nested_parentheses;
            else if (source[cursor] == ')' && nested_parentheses != 0U)
                --nested_parentheses;
            else if (source[cursor] == '[')
                ++nested_brackets;
            else if (source[cursor] == ']' && nested_brackets != 0U)
                --nested_brackets;
            else if (source[cursor] == ',' && nested_parentheses == 0U && nested_brackets == 0U) {
                append_parameter_name(source.substr(parameter_start, cursor - parameter_start));
                parameter_start = cursor + 1U;
            }
        }
        append_parameter_name(source.substr(parameter_start, close - parameter_start));
        return names;
    }

    /// Encodes arbitrary UTF-8 filter bytes as lowercase hexadecimal for an unambiguous opaque cursor.
    /// @param value Subject, kind, or scope string carried by the query.
    /// @return Two lowercase hexadecimal digits for every input byte.
    [[nodiscard]] static std::string cursor_hex_encode(std::string_view value) {
        constexpr std::string_view digits = "0123456789abcdef";
        std::string encoded;
        encoded.reserve(value.size() * 2U);
        for (const unsigned char byte : value) {
            encoded.push_back(digits[byte >> 4U]);
            encoded.push_back(digits[byte & 0x0fU]);
        }
        return encoded;
    }

    /// Decodes one lowercase or uppercase hexadecimal cursor component.
    /// @param encoded Hexadecimal component from a candidate cursor.
    /// @return Original bytes, or no value for odd-length/non-hex input.
    [[nodiscard]] static std::optional<std::string> cursor_hex_decode(std::string_view encoded) {
        if (encoded.size() % 2U != 0U)
            return std::nullopt;
        const auto nibble = [](char character) -> std::optional<unsigned char> {
            if (character >= '0' && character <= '9')
                return static_cast<unsigned char>(character - '0');
            if (character >= 'a' && character <= 'f')
                return static_cast<unsigned char>(character - 'a' + 10);
            if (character >= 'A' && character <= 'F')
                return static_cast<unsigned char>(character - 'A' + 10);
            return std::nullopt;
        };
        std::string decoded;
        decoded.reserve(encoded.size() / 2U);
        for (std::size_t index = 0U; index < encoded.size(); index += 2U) {
            const auto high = nibble(encoded[index]);
            const auto low = nibble(encoded[index + 1U]);
            if (!high || !low)
                return std::nullopt;
            decoded.push_back(static_cast<char>((*high << 4U) | *low));
        }
        return decoded;
    }

    /// Reads the snapshot envelope used by current cursors while keeping pre-lease cursor bodies parseable.
    /// @param encoded Full cursor returned by a hypothesis endpoint.
    /// @return Lease ID and inner cursor, or no value when the current envelope is malformed.
    [[nodiscard]] static std::optional<HypothesisCursorEnvelope>
    parse_hypothesis_cursor_envelope(std::string_view encoded) {
        constexpr std::string_view prefix{"hys1."};
        if (!encoded.starts_with(prefix))
            return HypothesisCursorEnvelope{{}, std::string{encoded}};
        const auto lease_end = encoded.find('.', prefix.size());
        if (lease_end == std::string_view::npos || lease_end + 1U == encoded.size())
            return std::nullopt;
        const auto snapshot_id = cursor_hex_decode(encoded.substr(prefix.size(), lease_end - prefix.size()));
        const auto inner_cursor = cursor_hex_decode(encoded.substr(lease_end + 1U));
        if (!snapshot_id || snapshot_id->empty() || !inner_cursor || inner_cursor->empty())
            return std::nullopt;
        return HypothesisCursorEnvelope{*snapshot_id, *inner_cursor};
    }

    /// Wraps one endpoint cursor so continuation resolves the same retained immutable query epoch.
    /// @param snapshot_id Snapshot lease token returned alongside the first response page.
    /// @param inner_cursor Versioned endpoint cursor containing its own identity and continuation state.
    /// @return Versioned opaque envelope that binds the cursor to the snapshot lease.
    [[nodiscard]] static std::string make_hypothesis_cursor_envelope(std::string_view snapshot_id,
                                                                     std::string_view inner_cursor) {
        return "hys1." + cursor_hex_encode(snapshot_id) + "." + cursor_hex_encode(inner_cursor);
    }

    /// Resolves an explicit/cursor snapshot or captures and leases the current immutable hypothesis epoch.
    /// @param params Request object that may contain a public `snapshot` token.
    /// @param cursor_snapshot_id Lease identity embedded in a continuation cursor, when it is a current cursor.
    /// @return Token and query object for exactly one revision; current requests create or reuse a bounded lease.
    /// @throws RpcError when a token is malformed/expired, conflicts with its cursor, or the project is unavailable.
    [[nodiscard]] ResolvedHypothesisSnapshot
    resolve_hypothesis_snapshot(const JsonValue& params,
                                std::optional<std::string_view> cursor_snapshot_id = std::nullopt) const {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        if (!context_.hypothesis_snapshot_leases)
            throw RpcError{-32001, "Hypothesis snapshot lease service is unavailable"};

        std::optional<std::string> requested_snapshot;
        if (const auto* requested = params.find("snapshot"); requested != nullptr) {
            if (!requested->is_string() || requested->string().empty())
                throw RpcError{-32602, "snapshot must be a lease token returned by a hypothesis query"};
            requested_snapshot = requested->string();
        }
        if (cursor_snapshot_id && !cursor_snapshot_id->empty() && requested_snapshot &&
            *requested_snapshot != *cursor_snapshot_id)
            throw RpcError{-32602, "cursor and snapshot refer to different query epochs"};

        const auto snapshot_id =
            requested_snapshot ? *requested_snapshot
                               : (cursor_snapshot_id && !cursor_snapshot_id->empty() ? std::string{*cursor_snapshot_id}
                                                                                     : std::string{});
        if (!snapshot_id.empty()) {
            auto query = context_.hypothesis_snapshot_leases->resolve(snapshot_id);
            if (!query)
                throw RpcError{-32009,
                               "Snapshot lease is unknown or expired; refresh the query from the current project"};
            return ResolvedHypothesisSnapshot{snapshot_id, std::move(query)};
        }

        auto query = context_.facade->query()->hypothesis_query();
        auto lease_id = context_.hypothesis_snapshot_leases->retain(query);
        return ResolvedHypothesisSnapshot{std::move(lease_id), std::move(query)};
    }

    /// Converts one public dependency relation spelling into the native relation enum.
    /// @param mode JSON-RPC dependency selector.
    /// @return Supported dependency mode, or no value for an unknown spelling.
    [[nodiscard]] static std::optional<core::HypothesisDependencyMode>
    parse_hypothesis_dependency_mode(std::string_view mode) {
        if (mode == "ownership")
            return core::HypothesisDependencyMode::ownership;
        if (mode == "premises")
            return core::HypothesisDependencyMode::premises;
        if (mode == "dependents")
            return core::HypothesisDependencyMode::dependents;
        return std::nullopt;
    }

    /// Converts one public section spelling into the portable native graph section enum.
    /// @param section JSON-RPC section selector.
    /// @return Supported graph section, or no value for an unknown spelling.
    [[nodiscard]] static std::optional<core::HighPcodeGraphSection> parse_graph_section(std::string_view section) {
        if (section == "values")
            return core::HighPcodeGraphSection::values;
        if (section == "rawLowPcode")
            return core::HighPcodeGraphSection::raw_low_pcode;
        if (section == "prototypeAssumptions")
            return core::HighPcodeGraphSection::prototype_assumptions;
        if (section == "abiRegisterInputs")
            return core::HighPcodeGraphSection::abi_register_inputs;
        if (section == "abiCallBoundaries")
            return core::HighPcodeGraphSection::abi_call_boundaries;
        if (section == "abiRegisterSlots")
            return core::HighPcodeGraphSection::abi_register_slots;
        if (section == "abiHighValueCandidates")
            return core::HighPcodeGraphSection::abi_high_value_candidates;
        if (section == "abiHighCallTargets")
            return core::HighPcodeGraphSection::abi_high_call_targets;
        if (section == "operations")
            return core::HighPcodeGraphSection::operations;
        if (section == "instructionProvenance")
            return core::HighPcodeGraphSection::instruction_provenance;
        if (section == "controlFlowBlocks")
            return core::HighPcodeGraphSection::control_flow_blocks;
        if (section == "controlFlowEdges")
            return core::HighPcodeGraphSection::control_flow_edges;
        if (section == "dataFlowEdges")
            return core::HighPcodeGraphSection::data_flow_edges;
        if (section == "memoryAccesses")
            return core::HighPcodeGraphSection::memory_accesses;
        if (section == "memoryFlow")
            return core::HighPcodeGraphSection::memory_flow;
        return std::nullopt;
    }

    /// Converts a 32-bit graph identity or ordinal to the JSON-RPC integer representation.
    /// @param value Bounded graph-local value that is exactly representable as a JSON integer.
    /// @return Signed JSON integer.
    [[nodiscard]] static JsonValue graph_u32(std::uint32_t value) {
        return static_cast<std::int64_t>(value);
    }

    /// Preserves a full 64-bit graph identity without JavaScript's unsafe-number rounding.
    /// @param value Native graph identity or address value.
    /// @return Decimal string with no precision loss.
    [[nodiscard]] static JsonValue graph_u64(std::uint64_t value) {
        return std::to_string(value);
    }

    /// Converts one optional graph-local 32-bit reference into an integer or JSON null.
    /// @param value Optional block/value reference.
    /// @return Integer when present, otherwise JSON null.
    [[nodiscard]] static JsonValue optional_graph_u32(std::optional<std::uint32_t> value) {
        return value ? graph_u32(*value) : JsonValue{};
    }

    /// Converts one optional 64-bit graph identity into a precision-safe string or JSON null.
    /// @param value Optional operation identity.
    /// @return Decimal string when present, otherwise JSON null.
    [[nodiscard]] static JsonValue optional_graph_u64(std::optional<std::uint64_t> value) {
        return value ? graph_u64(*value) : JsonValue{};
    }

public:
    /// Serializes one typed native graph record with a discriminator for section-aware clients.
    /// This seam also lets focused tests verify graph-row encoding without constructing a project runtime.
    /// @param item Raw operation, prototype/ABI evidence, value, High operation, provenance, or derived DFG edge.
    /// @return Stable JSON-RPC object that preserves source storage and native operand order.
    [[nodiscard]] static JsonValue graph_page_item_json(const core::HighPcodeGraphPageItem& item) {
        return std::visit(
            [](const auto& value) -> JsonValue {
                using Item = std::remove_cvref_t<decltype(value)>;
                if constexpr (std::is_same_v<Item, core::RawLowPcodeOperationObservation>) {
                    const core::PcodeOp& operation = value.operation;
                    const auto storage_json = [](const core::StorageLocation& storage) {
                        return object({{"addressSpace", storage.space.name()},
                                       {"offset", graph_u64(storage.offset)},
                                       {"sizeBytes", graph_u32(storage.size)}});
                    };
                    JsonValue::Array inputs;
                    inputs.reserve(operation.inputs.size());
                    for (const auto& input : operation.inputs)
                        inputs.push_back(storage_json(input));
                    const auto semantics = core::pcode_operation_semantics(operation.opcode);
                    const auto normalized_effects =
                        object({{"readsMemory", semantics.effects.reads_memory},
                                {"writesMemory", semantics.effects.writes_memory},
                                {"mayCall", semantics.effects.may_call},
                                {"changesControlFlow", semantics.effects.changes_control_flow},
                                {"mayTrap", semantics.effects.may_trap},
                                {"unknownEffect", semantics.effects.unknown_effect}});
                    const auto normalized_semantics =
                        object({{"version", std::string{core::pcode_semantics_version}},
                                {"kind", std::string{core::pcode_semantic_kind_name(semantics.kind)}},
                                {"comparisonDomain",
                                 std::string{core::pcode_comparison_domain_name(semantics.comparison_domain)}},
                                {"effects", JsonValue{normalized_effects}}});
                    return object(
                        {{"recordType", "rawLowPcodeOperation"},
                         {"instructionAddressSpace", value.instruction_address.space.name()},
                         {"instructionAddress", graph_u64(value.instruction_address.offset)},
                         {"operationOrdinal", graph_u32(value.operation_ordinal)},
                         {"sequenceIndex", graph_u64(operation.sequence_index)},
                         {"opcode", std::string{core::pcode_opcode_name(operation.opcode)}},
                         {"opcodeValue", graph_u32(std::to_underlying(operation.opcode))},
                         {"semantics", JsonValue{normalized_semantics}},
                         {"output", operation.output ? storage_json(*operation.output) : JsonValue{}},
                         {"inputs", JsonValue{std::move(inputs)}},
                         {"memorySpace",
                          operation.memory_space ? JsonValue{operation.memory_space->name()} : JsonValue{}},
                         {"sourceOperandOrdinal", operation.source_operand
                                                      ? graph_u64(static_cast<std::uint64_t>(*operation.source_operand))
                                                      : JsonValue{}}});
                } else if constexpr (std::is_same_v<Item, core::DecompilationPrototypeQuery>) {
                    const auto storage_json = [](const core::StorageLocation& storage) {
                        return object({{"addressSpace", storage.space.name()},
                                       {"offset", graph_u64(storage.offset)},
                                       {"sizeBytes", graph_u32(storage.size)}});
                    };
                    JsonValue prototype;
                    if (value.prototype) {
                        const auto& assumption = *value.prototype;
                        JsonValue::Array return_pieces;
                        for (const auto& piece : assumption.return_storage_pieces)
                            return_pieces.push_back(storage_json(piece));
                        JsonValue::Array parameters;
                        for (const auto& parameter : assumption.parameters) {
                            JsonValue::Array parameter_pieces;
                            for (const auto& piece : parameter.storage_pieces)
                                parameter_pieces.push_back(storage_json(piece));
                            parameters.push_back(
                                object({{"name", parameter.name},
                                        {"typeName", parameter.type_name},
                                        {"storage", parameter.storage ? storage_json(*parameter.storage) : JsonValue{}},
                                        {"storagePieces", JsonValue{std::move(parameter_pieces)}},
                                        {"indirectStorage", parameter.indirect_storage}}));
                        }
                        prototype = object(
                            {{"callingConvention", assumption.calling_convention},
                             {"returnType", assumption.return_type},
                             {"returnStorage",
                              assumption.return_storage ? storage_json(*assumption.return_storage) : JsonValue{}},
                             {"returnStoragePieces", JsonValue{std::move(return_pieces)}},
                             {"parameters", JsonValue{std::move(parameters)}},
                             {"noReturn", assumption.no_return},
                             {"inlineFunction", assumption.inline_function},
                             {"variadic", assumption.variadic},
                             {"callFixup", assumption.call_fixup ? JsonValue{*assumption.call_fixup} : JsonValue{}},
                             {"hiddenReturnStorage", assumption.hidden_return_storage
                                                         ? storage_json(*assumption.hidden_return_storage)
                                                         : JsonValue{}}});
                    }
                    return object({{"recordType", "prototypeAssumption"},
                                   {"functionAddressSpace", value.function_address.space.name()},
                                   {"functionAddress", graph_u64(value.function_address.offset)},
                                   {"prototype", std::move(prototype)}});
                } else if constexpr (std::is_same_v<Item, core::AbiRegisterInputObservation>) {
                    const auto storage_json = [](const core::StorageLocation& storage) {
                        return object({{"addressSpace", storage.space.name()},
                                       {"offset", graph_u64(storage.offset)},
                                       {"sizeBytes", graph_u32(storage.size)}});
                    };
                    JsonValue::Array entry_backed_pieces;
                    entry_backed_pieces.reserve(value.entry_backed_pieces.size());
                    for (const auto& piece : value.entry_backed_pieces)
                        entry_backed_pieces.push_back(storage_json(piece));
                    return object({{"recordType", "abiRegisterInput"},
                                   {"instructionAddressSpace", value.instruction_address.space.name()},
                                   {"instructionAddress", graph_u64(value.instruction_address.offset)},
                                   {"operationOrdinal", graph_u32(value.operation_ordinal)},
                                   {"inputOrdinal", graph_u32(value.input_ordinal)},
                                   {"inputStorage", storage_json(value.input_storage)},
                                   {"entryBackedPieces", JsonValue{std::move(entry_backed_pieces)}},
                                   {"controlFlowOverapproximated", value.control_flow_overapproximated}});
                } else if constexpr (std::is_same_v<Item, core::AbiCallBoundaryObservation>) {
                    const auto storage_json = [](const core::StorageLocation& storage) {
                        return object({{"addressSpace", storage.space.name()},
                                       {"offset", graph_u64(storage.offset)},
                                       {"sizeBytes", graph_u32(storage.size)}});
                    };
                    JsonValue::Array entry_backed_pieces;
                    entry_backed_pieces.reserve(value.entry_backed_pieces.size());
                    for (const auto& piece : value.entry_backed_pieces)
                        entry_backed_pieces.push_back(storage_json(piece));
                    return object({{"recordType", "abiCallBoundary"},
                                   {"instructionAddressSpace", value.instruction_address.space.name()},
                                   {"instructionAddress", graph_u64(value.instruction_address.offset)},
                                   {"operationOrdinal", graph_u32(value.operation_ordinal)},
                                   {"entryBackedPieces", JsonValue{std::move(entry_backed_pieces)}},
                                   {"controlFlowOverapproximated", value.control_flow_overapproximated}});
                } else if constexpr (std::is_same_v<Item, core::AbiRegisterSlotObservation>) {
                    // Keep the profile match bound to its exact storage and raw provenance for clients that build
                    // endpoint candidates; the value class is a convention alternative, not a recovered source type.
                    /// @param storage Exact profile or raw-evidence register byte range.
                    /// @return Stable JSON storage object with decimal text for the full 64-bit byte offset.
                    const auto storage_json = [](const core::StorageLocation& storage) {
                        return object({{"addressSpace", storage.space.name()},
                                       {"offset", graph_u64(storage.offset)},
                                       {"sizeBytes", graph_u32(storage.size)}});
                    };
                    JsonValue::Array entry_backed_pieces;
                    entry_backed_pieces.reserve(value.entry_backed_pieces.size());
                    for (const auto& piece : value.entry_backed_pieces)
                        entry_backed_pieces.push_back(storage_json(piece));
                    const std::string_view site =
                        value.site == core::AbiRegisterSlotObservationSite::function_entry_input ? "functionEntryInput"
                                                                                                 : "callArgument";
                    const std::string_view value_class =
                        value.value_class == core::AbiValueClass::integer_or_pointer ? "integerOrPointer"
                        : value.value_class == core::AbiValueClass::floating_point   ? "floatingPoint"
                                                                                     : "vector";
                    return object(
                        {{"recordType", "abiRegisterSlot"},
                         {"site", std::string{site}},
                         {"profileId", value.profile_id},
                         {"ordinal", graph_u32(value.ordinal)},
                         {"valueClass", std::string{value_class}},
                         {"slotStorage", storage_json(value.slot_storage)},
                         {"instructionAddressSpace", value.instruction_address.space.name()},
                         {"instructionAddress", graph_u64(value.instruction_address.offset)},
                         {"operationOrdinal", graph_u32(value.operation_ordinal)},
                         {"inputOrdinal", value.input_ordinal ? graph_u32(*value.input_ordinal) : JsonValue{}},
                         {"inputStorage", value.input_storage ? storage_json(*value.input_storage) : JsonValue{}},
                         {"entryBackedPieces", JsonValue{std::move(entry_backed_pieces)}},
                         {"controlFlowOverapproximated", value.control_flow_overapproximated}});
                } else if constexpr (std::is_same_v<Item, core::AbiHighValueCandidate>) {
                    JsonValue::Array matched_storage_pieces;
                    matched_storage_pieces.reserve(value.matched_storage_pieces.size());
                    for (const auto& storage : value.matched_storage_pieces)
                        matched_storage_pieces.push_back(object({{"addressSpace", storage.space.name()},
                                                                 {"offset", graph_u64(storage.offset)},
                                                                 {"sizeBytes", graph_u32(storage.size)}}));
                    return object({{"recordType", "abiHighValueCandidate"},
                                   {"slotObservationIndex", graph_u32(value.slot_observation_index)},
                                   {"highOperationId", graph_u64(value.high_operation_id)},
                                   {"inputOrdinal", graph_u32(value.input_ordinal)},
                                   {"highValueId", graph_u32(value.high_value_id)},
                                   {"matchedStoragePieces", JsonValue{std::move(matched_storage_pieces)}},
                                   {"controlFlowOverapproximated", value.control_flow_overapproximated}});
                } else if constexpr (std::is_same_v<Item, core::AbiHighCallTargetCandidate>) {
                    JsonValue::Array matched_storage_pieces;
                    matched_storage_pieces.reserve(value.matched_storage_pieces.size());
                    for (const auto& storage : value.matched_storage_pieces)
                        matched_storage_pieces.push_back(object({{"addressSpace", storage.space.name()},
                                                                 {"offset", graph_u64(storage.offset)},
                                                                 {"sizeBytes", graph_u32(storage.size)}}));
                    // Keep a computed address separate from storage overlap: it is a validated SSA value, not bytes.
                    return object(
                        {{"recordType", "abiHighCallTargetCandidate"},
                         {"rawCallObservationIndex", graph_u32(value.raw_call_observation_index)},
                         {"highOperationId", graph_u64(value.high_operation_id)},
                         {"highTargetValueId", graph_u32(value.high_target_value_id)},
                         {"evidenceKind", value.evidence_kind == core::AbiHighCallTargetEvidenceKind::storage_overlap
                                              ? "storageOverlap"
                                          : value.evidence_kind == core::AbiHighCallTargetEvidenceKind::native_function_spec
                                              ? "nativeFunctionSpec"
                                              : "highConstantValue"},
                         {"resolvedConstantValue", optional_graph_u64(value.resolved_constant_value)},
                         {"matchedStoragePieces", JsonValue{std::move(matched_storage_pieces)}}});
                } else if constexpr (std::is_same_v<Item, core::HighPcodeValue>) {
                    return object({{"recordType", "value"},
                                   {"id", graph_u32(value.id)},
                                   {"addressSpace", value.address_space},
                                   {"offset", graph_u64(value.offset)},
                                   {"widthBytes", graph_u32(value.width_bytes)},
                                   {"definingOperation", optional_graph_u64(value.defining_operation)},
                                   {"highVariableName", value.high_variable_name},
                                   {"referencedOperation", optional_graph_u64(value.referenced_operation)}});
                } else if constexpr (std::is_same_v<Item, core::HighPcodeOperation>) {
                    JsonValue::Array inputs;
                    inputs.reserve(value.input_values.size());
                    for (const auto input : value.input_values)
                        inputs.push_back(graph_u32(input));
                    JsonValue::Array phi_inputs;
                    phi_inputs.reserve(value.phi_inputs.size());
                    for (const auto& phi : value.phi_inputs)
                        phi_inputs.push_back(object(
                            {{"operandOrdinal", graph_u32(phi.operand_ordinal)},
                             {"predecessorBlock", optional_graph_u32(phi.predecessor_block)},
                             {"predecessorOutgoingOrdinal", optional_graph_u32(phi.predecessor_outgoing_ordinal)},
                             {"incomingOrdinal", optional_graph_u32(phi.incoming_ordinal)}}));
                    JsonValue::Array source_nodes;
                    source_nodes.reserve(value.source_nodes.size());
                    for (const auto source_node : value.source_nodes)
                        source_nodes.push_back(graph_u64(source_node));
                    const auto semantics = core::pcode_operation_semantics(value.opcode);
                    const auto normalized_effects =
                        object({{"readsMemory", semantics.effects.reads_memory},
                                {"writesMemory", semantics.effects.writes_memory},
                                {"mayCall", semantics.effects.may_call},
                                {"changesControlFlow", semantics.effects.changes_control_flow},
                                {"mayTrap", semantics.effects.may_trap},
                                {"unknownEffect", semantics.effects.unknown_effect}});
                    const auto normalized_semantics =
                        object({{"version", std::string{core::pcode_semantics_version}},
                                {"kind", std::string{core::pcode_semantic_kind_name(semantics.kind)}},
                                {"comparisonDomain",
                                 std::string{core::pcode_comparison_domain_name(semantics.comparison_domain)}},
                                {"effects", JsonValue{normalized_effects}}});
                    return object({{"recordType", "operation"},
                                   {"id", graph_u64(value.id)},
                                   {"opcode", value.opcode},
                                   {"opcodeValue", graph_u32(value.opcode_value)},
                                   {"semantics", JsonValue{normalized_semantics}},
                                   {"addressSpace", value.address_space},
                                   {"address", graph_u64(value.address)},
                                   {"outputValue", optional_graph_u32(value.output_value)},
                                   {"inputValues", JsonValue{std::move(inputs)}},
                                   {"parentBlock", optional_graph_u32(value.parent_block)},
                                   {"phiInputs", JsonValue{std::move(phi_inputs)}},
                                   {"sourceNodes", JsonValue{std::move(source_nodes)}},
                                   {"memorySpace",
                                    value.memory_space ? JsonValue{value.memory_space->name()} : JsonValue{nullptr}}});
                } else if constexpr (std::is_same_v<Item, core::DecompilationInstructionProvenance>) {
                    JsonValue::Array operations;
                    operations.reserve(value.pcode_operations.size());
                    for (const auto operation : value.pcode_operations)
                        operations.push_back(graph_u64(operation));
                    JsonValue::Array source_nodes;
                    source_nodes.reserve(value.clang_node_ids.size());
                    for (const auto source_node : value.clang_node_ids)
                        source_nodes.push_back(graph_u64(source_node));
                    return object({{"recordType", "instructionProvenance"},
                                   {"addressSpace", value.address_space},
                                   {"address", graph_u64(value.address)},
                                   {"length", graph_u32(value.length)},
                                   {"pcodeOperations", JsonValue{std::move(operations)}},
                                   {"clangNodeIds", JsonValue{std::move(source_nodes)}}});
                } else if constexpr (std::is_same_v<Item, core::DecompilationHighControlFlowBlock>) {
                    return object({{"recordType", "controlFlowBlock"},
                                   {"id", graph_u32(value.id)},
                                   {"addressSpace", value.address_space},
                                   {"entryAddress", optional_graph_u64(value.entry_address)}});
                } else if constexpr (std::is_same_v<Item, core::DecompilationHighControlFlowEdge>) {
                    return object(
                        {{"recordType", "controlFlowEdge"},
                         {"sourceBlock", graph_u32(value.source_block)},
                         {"targetBlock", graph_u32(value.target_block)},
                         {"outgoingOrdinal", graph_u32(value.outgoing_ordinal)},
                         {"incomingOrdinal", graph_u32(value.incoming_ordinal)},
                         {"backEdge", value.back_edge},
                         {"loopEdge", value.loop_edge},
                         {"irreducible", value.irreducible},
                         {"gotoEdge", value.goto_edge},
                         {"loopExit", value.loop_exit},
                         {"defaultSwitch", value.default_switch},
                         {"conditionState",
                          std::string{core::high_control_flow_condition_state_name(value.condition_state)}},
                         {"branchConditionValue", optional_graph_u32(value.branch_condition_value)},
                         {"nativeTrueEdge", value.native_true_edge ? JsonValue{*value.native_true_edge} : JsonValue{}},
                         {"conditionBooleanFlip",
                          value.condition_boolean_flip ? JsonValue{*value.condition_boolean_flip} : JsonValue{}},
                         {"fallthroughWhenTrue",
                          value.fallthrough_when_true ? JsonValue{*value.fallthrough_when_true} : JsonValue{}}});
                } else if constexpr (std::is_same_v<Item, core::MemoryAccessObservation>) {
                    JsonValue address_expression;
                    if (value.address_expression) {
                        JsonValue::Array terms;
                        terms.reserve(value.address_expression->terms.size());
                        for (const auto& term : value.address_expression->terms)
                            terms.push_back(object(
                                {{"valueId", graph_u32(term.value_id)},
                                 {"coefficient", graph_u64(term.coefficient)},
                                 {"atomKind",
                                  term.atom_kind == core::MemoryExpressionAtomKind::value ? "value" : "residual"}}));
                        address_expression =
                            object({{"graphScope", value.address_expression->graph_scope},
                                    {"memorySpace", value.address_expression->memory_space
                                                        ? JsonValue{value.address_expression->memory_space->name()}
                                                        : JsonValue{}},
                                    {"pointerWidthBytes", graph_u32(value.address_expression->pointer_width_bytes)},
                                    {"displacementBits", graph_u64(value.address_expression->displacement_bits)},
                                    {"terms", JsonValue{std::move(terms)}}});
                    }
                    return object(
                        {{"recordType", "memoryAccess"},
                         {"graphScope", value.graph_scope},
                         {"operationId", graph_u64(value.operation_id)},
                         {"opcode", value.opcode},
                         {"instructionAddressSpace", value.instruction_address_space},
                         {"instructionAddress", graph_u64(value.instruction_address)},
                         {"direction", std::string{core::memory_access_direction_name(value.direction)}},
                         {"memorySpace", value.memory_space ? JsonValue{value.memory_space->name()} : JsonValue{}},
                         {"addressValueId", optional_graph_u32(value.address_value_id)},
                         {"addressExpression", std::move(address_expression)},
                         {"accessWidthBytes", optional_graph_u32(value.access_width_bytes)},
                         {"valueId", optional_graph_u32(value.value_id)},
                         {"expressionUnknownReason", value.expression_unknown_reason
                                                         ? JsonValue{*value.expression_unknown_reason}
                                                         : JsonValue{}}});
                } else if constexpr (std::is_same_v<Item, core::MemoryFlowObservation>) {
                    JsonValue::Array candidate_store_ids;
                    candidate_store_ids.reserve(value.may_reaching_store_ids.size());
                    for (const auto store_id : value.may_reaching_store_ids)
                        candidate_store_ids.push_back(graph_u64(store_id));
                    return object(
                        {{"recordType", "memoryFlow"},
                         {"analysisVersion", std::string{core::memory_flow_analysis_version}},
                         {"graphScope", value.graph_scope},
                         {"loadOperationId", graph_u64(value.load_operation_id)},
                         {"memorySpace", value.memory_space ? JsonValue{value.memory_space->name()} : JsonValue{}},
                         {"accessWidthBytes", optional_graph_u32(value.access_width_bytes)},
                         {"certainty", std::string{core::memory_flow_certainty_name(value.certainty)}},
                         {"mustReachingStoreId", optional_graph_u64(value.must_reaching_store_id)},
                         {"mayReachingStoreIds", JsonValue{std::move(candidate_store_ids)}},
                         {"effectBarrierAfterCandidate", value.effect_barrier_after_candidate},
                         {"reason", value.reason ? JsonValue{*value.reason} : JsonValue{}}});
                } else {
                    const auto endpoint_name = [](core::HighPcodeGraphEndpointKind kind) {
                        return kind == core::HighPcodeGraphEndpointKind::value ? "value" : "operation";
                    };
                    const auto edge_name = [](core::HighPcodeGraphEdgeKind kind) {
                        switch (kind) {
                            case core::HighPcodeGraphEdgeKind::use:
                                return "use";
                            case core::HighPcodeGraphEdgeKind::definition:
                                return "definition";
                            case core::HighPcodeGraphEdgeKind::phi_input:
                                return "phiInput";
                        }
                        return "unknown";
                    };
                    return object(
                        {{"recordType", "dataFlowEdge"},
                         {"sourceKind", endpoint_name(value.source_kind)},
                         {"sourceId", graph_u64(value.source_id)},
                         {"targetKind", endpoint_name(value.target_kind)},
                         {"targetId", graph_u64(value.target_id)},
                         {"kind", edge_name(value.kind)},
                         {"operandOrdinal", optional_graph_u32(value.operand_ordinal)},
                         {"predecessorBlock", optional_graph_u32(value.predecessor_block)},
                         {"predecessorOutgoingOrdinal", optional_graph_u32(value.predecessor_outgoing_ordinal)},
                         {"incomingOrdinal", optional_graph_u32(value.incoming_ordinal)}});
                }
            },
            item);
    }

    /// Serializes one endpoint-rooted access without treating its byte span as a declared source member.
    /// @param access Exact ABI endpoint, DFG, High access operation, and normalized address observation.
    /// @return JSON preserving graph-local IDs, fixed-offset eligibility, and all affine address terms.
    [[nodiscard]] static JsonValue abi_endpoint_field_access_json(const core::AbiCallEndpointFieldAccess& access) {
        JsonValue::Array terms;
        terms.reserve(access.address_expression.terms.size());
        for (const auto& term : access.address_expression.terms)
            terms.push_back(
                object({{"valueId", graph_u32(term.value_id)},
                        {"coefficient", graph_u64(term.coefficient)},
                        {"atomKind", term.atom_kind == core::MemoryExpressionAtomKind::value ? "value" : "residual"}}));
        const auto expression = object({{"graphScope", access.address_expression.graph_scope},
                                        {"memorySpace", access.address_expression.memory_space
                                                            ? JsonValue{access.address_expression.memory_space->name()}
                                                            : JsonValue{}},
                                        {"pointerWidthBytes", graph_u32(access.address_expression.pointer_width_bytes)},
                                        {"displacementBits", graph_u64(access.address_expression.displacement_bits)},
                                        {"terms", JsonValue{std::move(terms)}}});
        return object({{"recordType", "abiEndpointFieldAccess"},
                       {"endpointId", access.endpoint_hypothesis_id.value()},
                       {"calleeDataFlowId", access.callee_data_flow_id.value()},
                       {"operationId", graph_u64(access.access_operation_id)},
                       {"opcode", access.opcode},
                       {"instructionAddressSpace", access.instruction_address_space},
                       {"instructionAddress", graph_u64(access.instruction_address)},
                       {"direction", std::string{core::memory_access_direction_name(access.direction)}},
                       {"endpointValueId", graph_u32(access.endpoint_value_id)},
                       {"addressExpression", JsonValue{expression}},
                       {"fixedFieldOffsetBytes", access.fixed_field_offset_bytes
                                                     ? JsonValue{std::to_string(*access.fixed_field_offset_bytes)}
                                                     : JsonValue{}},
                       {"accessWidthBytes", optional_graph_u32(access.access_width_bytes)},
                       {"accessedValueId", optional_graph_u32(access.accessed_value_id)},
                       {"controlFlowOverapproximated", access.control_flow_overapproximated}});
    }

private:
    /// Parses a graph-page continuation cursor without treating its opaque hypothesis ID as structured text.
    /// @param encoded Cursor returned by an earlier `hypothesis/graph/page` response.
    /// @return Revision, next offset, graph identity, and section when the token is well formed.
    [[nodiscard]] static std::optional<HypothesisGraphPageCursor>
    parse_hypothesis_graph_cursor(std::string_view encoded) {
        const auto envelope = parse_hypothesis_cursor_envelope(encoded);
        if (!envelope)
            return std::nullopt;
        encoded = envelope->inner_cursor;
        constexpr std::string_view prefix{"hgp1."};
        if (!encoded.starts_with(prefix))
            return std::nullopt;
        const auto revision_end = encoded.find('.', prefix.size());
        if (revision_end == std::string_view::npos)
            return std::nullopt;
        const auto offset_end = encoded.find('.', revision_end + 1U);
        if (offset_end == std::string_view::npos)
            return std::nullopt;
        const auto section_end = encoded.find('.', offset_end + 1U);
        if (section_end == std::string_view::npos || section_end + 1U == encoded.size())
            return std::nullopt;
        std::uint64_t revision = 0U;
        const auto revision_text = encoded.substr(prefix.size(), revision_end - prefix.size());
        const auto revision_parse =
            std::from_chars(revision_text.data(), revision_text.data() + revision_text.size(), revision);
        if (revision_text.empty() || revision_parse.ec != std::errc{} ||
            revision_parse.ptr != revision_text.data() + revision_text.size())
            return std::nullopt;
        std::size_t offset = 0U;
        const auto offset_text = encoded.substr(revision_end + 1U, offset_end - revision_end - 1U);
        const auto offset_parse = std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset);
        if (offset_text.empty() || offset_parse.ec != std::errc{} ||
            offset_parse.ptr != offset_text.data() + offset_text.size())
            return std::nullopt;
        const auto section_text = encoded.substr(offset_end + 1U, section_end - offset_end - 1U);
        if (!parse_graph_section(section_text))
            return std::nullopt;
        return HypothesisGraphPageCursor{revision, offset, std::string{encoded.substr(section_end + 1U)},
                                         std::string{section_text}, envelope->snapshot_id};
    }

    /// Parses a continuation token without interpreting the opaque endpoint identity as source text.
    /// @param encoded Cursor returned by an earlier `hypothesis/endpoint/field-accesses` response.
    /// @return Snapshot revision, next item offset, endpoint identity, and snapshot lease when well formed.
    [[nodiscard]] static std::optional<HypothesisEndpointFieldAccessCursor>
    parse_hypothesis_endpoint_field_access_cursor(std::string_view encoded) {
        const auto envelope = parse_hypothesis_cursor_envelope(encoded);
        if (!envelope)
            return std::nullopt;
        encoded = envelope->inner_cursor;
        constexpr std::string_view prefix{"hfa1."};
        if (!encoded.starts_with(prefix))
            return std::nullopt;
        const auto revision_end = encoded.find('.', prefix.size());
        if (revision_end == std::string_view::npos)
            return std::nullopt;
        const auto offset_end = encoded.find('.', revision_end + 1U);
        if (offset_end == std::string_view::npos || offset_end + 1U == encoded.size())
            return std::nullopt;
        std::uint64_t revision = 0U;
        const auto revision_text = encoded.substr(prefix.size(), revision_end - prefix.size());
        const auto revision_parse =
            std::from_chars(revision_text.data(), revision_text.data() + revision_text.size(), revision);
        if (revision_text.empty() || revision_parse.ec != std::errc{} ||
            revision_parse.ptr != revision_text.data() + revision_text.size())
            return std::nullopt;
        std::size_t offset = 0U;
        const auto offset_text = encoded.substr(revision_end + 1U, offset_end - revision_end - 1U);
        const auto offset_parse = std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset);
        if (offset_text.empty() || offset_parse.ec != std::errc{} ||
            offset_parse.ptr != offset_text.data() + offset_text.size())
            return std::nullopt;
        return HypothesisEndpointFieldAccessCursor{revision, offset, std::string{encoded.substr(offset_end + 1U)},
                                                   envelope->snapshot_id};
    }

    /// Parses a revision-bound direct support cursor while preserving opaque hypothesis identities.
    /// @param encoded Cursor returned by a previous `hypothesis/explain` page.
    /// @return Snapshot revision, next recipe offset, and hypothesis identity when well formed.
    [[nodiscard]] static std::optional<HypothesisExplainCursor>
    parse_hypothesis_explain_cursor(std::string_view encoded) {
        const auto envelope = parse_hypothesis_cursor_envelope(encoded);
        if (!envelope)
            return std::nullopt;
        encoded = envelope->inner_cursor;
        constexpr std::string_view prefix{"hxe1."};
        if (!encoded.starts_with(prefix))
            return std::nullopt;
        const auto revision_end = encoded.find('.', prefix.size());
        if (revision_end == std::string_view::npos)
            return std::nullopt;
        const auto offset_end = encoded.find('.', revision_end + 1U);
        if (offset_end == std::string_view::npos || offset_end + 1U == encoded.size())
            return std::nullopt;

        std::uint64_t revision = 0U;
        const auto revision_text = encoded.substr(prefix.size(), revision_end - prefix.size());
        const auto revision_parse =
            std::from_chars(revision_text.data(), revision_text.data() + revision_text.size(), revision);
        if (revision_text.empty() || revision_parse.ec != std::errc{} ||
            revision_parse.ptr != revision_text.data() + revision_text.size())
            return std::nullopt;

        std::size_t offset = 0U;
        const auto offset_text = encoded.substr(revision_end + 1U, offset_end - revision_end - 1U);
        const auto offset_parse = std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset);
        if (offset_text.empty() || offset_parse.ec != std::errc{} ||
            offset_parse.ptr != offset_text.data() + offset_text.size())
            return std::nullopt;
        return HypothesisExplainCursor{revision, offset, std::string{encoded.substr(offset_end + 1U)},
                                       envelope->snapshot_id};
    }

    /// Parses a bounded recursive explanation cursor and validates its compact depth-first frame stack.
    /// @param encoded Continuation token returned by a recursive `hypothesis/explain` page.
    /// @return Snapshot, depth cap, item offset, root, and resumable frames when every field is valid.
    [[nodiscard]] static std::optional<HypothesisExpansionCursor>
    parse_hypothesis_expansion_cursor(std::string_view encoded) {
        const auto envelope = parse_hypothesis_cursor_envelope(encoded);
        if (!envelope)
            return std::nullopt;
        encoded = envelope->inner_cursor;
        constexpr std::string_view prefix{"hxt1."};
        if (!encoded.starts_with(prefix))
            return std::nullopt;
        const auto revision_end = encoded.find('.', prefix.size());
        if (revision_end == std::string_view::npos)
            return std::nullopt;
        const auto depth_end = encoded.find('.', revision_end + 1U);
        if (depth_end == std::string_view::npos)
            return std::nullopt;
        const auto offset_end = encoded.find('.', depth_end + 1U);
        if (offset_end == std::string_view::npos)
            return std::nullopt;
        const auto truncated_end = encoded.find('.', offset_end + 1U);
        if (truncated_end == std::string_view::npos)
            return std::nullopt;
        const auto root_end = encoded.find('.', truncated_end + 1U);
        if (root_end == std::string_view::npos || root_end + 1U == encoded.size())
            return std::nullopt;

        /// Parses one complete unsigned cursor field without accepting signs or trailing characters.
        /// @param text Encoded decimal field from the opaque cursor.
        /// @param value Destination integer whose type supplies the field's permitted range.
        /// @return Whether the whole field parsed without overflow or trailing data.
        const auto parse_unsigned = [](std::string_view text, auto& value) {
            const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
            return !text.empty() && parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size();
        };
        std::uint64_t revision = 0U;
        std::size_t max_depth = 0U;
        std::size_t offset = 0U;
        if (!parse_unsigned(encoded.substr(prefix.size(), revision_end - prefix.size()), revision) ||
            !parse_unsigned(encoded.substr(revision_end + 1U, depth_end - revision_end - 1U), max_depth) ||
            !parse_unsigned(encoded.substr(depth_end + 1U, offset_end - depth_end - 1U), offset) || max_depth > 16U ||
            offset == 0U || offset > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))
            return std::nullopt;

        const auto truncated_text = encoded.substr(offset_end + 1U, truncated_end - offset_end - 1U);
        if (truncated_text != "0" && truncated_text != "1")
            return std::nullopt;
        const auto root = cursor_hex_decode(encoded.substr(truncated_end + 1U, root_end - truncated_end - 1U));
        const auto frame_text = encoded.substr(root_end + 1U);
        if (!root || root->empty() || frame_text.empty())
            return std::nullopt;

        std::vector<HypothesisExpansionFrame> frames;
        std::size_t frame_start = 0U;
        while (frame_start < frame_text.size()) {
            const auto frame_end = frame_text.find(';', frame_start);
            const auto frame =
                frame_text.substr(frame_start, frame_end == std::string_view::npos ? frame_text.size() - frame_start
                                                                                   : frame_end - frame_start);
            if (frame.empty() || frames.size() >= max_depth + 1U)
                return std::nullopt;
            std::array<std::string_view, 5U> fields{};
            std::size_t field_start = 0U;
            for (std::size_t index = 0U; index < fields.size(); ++index) {
                const auto field_end = frame.find(',', field_start);
                if (index + 1U == fields.size()) {
                    if (field_end != std::string_view::npos)
                        return std::nullopt;
                    fields[index] = frame.substr(field_start);
                } else {
                    if (field_end == std::string_view::npos)
                        return std::nullopt;
                    fields[index] = frame.substr(field_start, field_end - field_start);
                    field_start = field_end + 1U;
                }
            }
            const auto id = cursor_hex_decode(fields[0]);
            std::size_t depth = 0U;
            std::size_t next_recipe = 0U;
            std::size_t next_premise = 0U;
            if (!id || id->empty() || !parse_unsigned(fields[1], depth) || !parse_unsigned(fields[3], next_recipe) ||
                !parse_unsigned(fields[4], next_premise) || depth != frames.size() || depth > max_depth)
                return std::nullopt;
            HypothesisExpansionPhase phase{};
            if (fields[2] == "h")
                phase = HypothesisExpansionPhase::hypothesis;
            else if (fields[2] == "r")
                phase = HypothesisExpansionPhase::recipe;
            else if (fields[2] == "p")
                phase = HypothesisExpansionPhase::premise;
            else
                return std::nullopt;
            if ((phase == HypothesisExpansionPhase::hypothesis && (next_recipe != 0U || next_premise != 0U)) ||
                (phase == HypothesisExpansionPhase::recipe && next_premise != 0U) ||
                (phase == HypothesisExpansionPhase::premise && next_recipe == 0U))
                return std::nullopt;
            frames.push_back(HypothesisExpansionFrame{*id, depth, next_recipe, next_premise, phase});
            if (frame_end == std::string_view::npos)
                break;
            frame_start = frame_end + 1U;
            if (frame_start == frame_text.size())
                return std::nullopt;
        }
        if (frames.empty() || frames.front().hypothesis_id != *root || frames.front().depth != 0U)
            return std::nullopt;
        return HypothesisExpansionCursor{
            revision, max_depth, offset, truncated_text == "1", *root, std::move(frames), envelope->snapshot_id};
    }

    /// Parses a revision-bound dependency cursor while preserving relation mode and opaque identity.
    /// @param encoded Cursor returned by a previous `hypothesis/dependencies` page.
    /// @return Snapshot revision, next row offset, mode, and identity when all cursor fields are valid.
    [[nodiscard]] static std::optional<HypothesisDependencyCursor>
    parse_hypothesis_dependency_cursor(std::string_view encoded) {
        const auto envelope = parse_hypothesis_cursor_envelope(encoded);
        if (!envelope)
            return std::nullopt;
        encoded = envelope->inner_cursor;
        constexpr std::string_view prefix{"hxd1."};
        if (!encoded.starts_with(prefix))
            return std::nullopt;
        const auto revision_end = encoded.find('.', prefix.size());
        if (revision_end == std::string_view::npos)
            return std::nullopt;
        const auto offset_end = encoded.find('.', revision_end + 1U);
        if (offset_end == std::string_view::npos)
            return std::nullopt;
        const auto mode_end = encoded.find('.', offset_end + 1U);
        if (mode_end == std::string_view::npos || mode_end + 1U == encoded.size())
            return std::nullopt;

        std::uint64_t revision = 0U;
        const auto revision_text = encoded.substr(prefix.size(), revision_end - prefix.size());
        const auto revision_parse =
            std::from_chars(revision_text.data(), revision_text.data() + revision_text.size(), revision);
        if (revision_text.empty() || revision_parse.ec != std::errc{} ||
            revision_parse.ptr != revision_text.data() + revision_text.size())
            return std::nullopt;

        std::size_t offset = 0U;
        const auto offset_text = encoded.substr(revision_end + 1U, offset_end - revision_end - 1U);
        const auto offset_parse = std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset);
        if (offset_text.empty() || offset_parse.ec != std::errc{} ||
            offset_parse.ptr != offset_text.data() + offset_text.size())
            return std::nullopt;

        const auto mode_text = encoded.substr(offset_end + 1U, mode_end - offset_end - 1U);
        if (!parse_hypothesis_dependency_mode(mode_text))
            return std::nullopt;
        return HypothesisDependencyCursor{revision, offset, std::string{mode_text},
                                          std::string{encoded.substr(mode_end + 1U)}, envelope->snapshot_id};
    }

    /// Parses a revision-bound candidate cursor whose filter strings are independently hex-framed.
    /// @param encoded Cursor returned by an earlier `hypothesis/candidates` page.
    /// @return Snapshot, next filtered offset, subject, and optional exact filters when well formed.
    [[nodiscard]] static std::optional<HypothesisCandidatesCursor>
    parse_hypothesis_candidates_cursor(std::string_view encoded) {
        const auto envelope = parse_hypothesis_cursor_envelope(encoded);
        if (!envelope)
            return std::nullopt;
        encoded = envelope->inner_cursor;
        constexpr std::string_view prefix{"hxc1."};
        if (!encoded.starts_with(prefix))
            return std::nullopt;
        const auto revision_end = encoded.find('.', prefix.size());
        if (revision_end == std::string_view::npos)
            return std::nullopt;
        const auto offset_end = encoded.find('.', revision_end + 1U);
        if (offset_end == std::string_view::npos)
            return std::nullopt;
        const auto kind_end = encoded.find('.', offset_end + 1U);
        if (kind_end == std::string_view::npos)
            return std::nullopt;
        const auto scope_end = encoded.find('.', kind_end + 1U);
        if (scope_end == std::string_view::npos || scope_end + 1U == encoded.size())
            return std::nullopt;

        std::uint64_t revision = 0U;
        const auto revision_text = encoded.substr(prefix.size(), revision_end - prefix.size());
        const auto revision_parse =
            std::from_chars(revision_text.data(), revision_text.data() + revision_text.size(), revision);
        if (revision_text.empty() || revision_parse.ec != std::errc{} ||
            revision_parse.ptr != revision_text.data() + revision_text.size())
            return std::nullopt;

        std::size_t offset = 0U;
        const auto offset_text = encoded.substr(revision_end + 1U, offset_end - revision_end - 1U);
        const auto offset_parse = std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset);
        if (offset_text.empty() || offset_parse.ec != std::errc{} ||
            offset_parse.ptr != offset_text.data() + offset_text.size())
            return std::nullopt;

        const auto kind_hex = encoded.substr(offset_end + 1U, kind_end - offset_end - 1U);
        const auto scope_hex = encoded.substr(kind_end + 1U, scope_end - kind_end - 1U);
        const auto kind = cursor_hex_decode(kind_hex);
        const auto scope = cursor_hex_decode(scope_hex);
        const auto subject = cursor_hex_decode(encoded.substr(scope_end + 1U));
        if (!kind || !scope || !subject || subject->empty())
            return std::nullopt;
        return HypothesisCandidatesCursor{revision,
                                          offset,
                                          *subject,
                                          kind_hex.empty() ? std::nullopt : std::optional<std::string>{*kind},
                                          scope_hex.empty() ? std::nullopt : std::optional<std::string>{*scope},
                                          envelope->snapshot_id};
    }

    /// Parses one function/subject-list cursor without exposing raw scope values in delimiter positions.
    /// @param encoded Cursor returned by an earlier `hypothesis/list` page.
    /// @return Exact scope, pinned revision, next row offset, and snapshot lease when well formed.
    [[nodiscard]] static std::optional<HypothesisListCursor> parse_hypothesis_list_cursor(std::string_view encoded) {
        const auto envelope = parse_hypothesis_cursor_envelope(encoded);
        if (!envelope)
            return std::nullopt;
        encoded = envelope->inner_cursor;
        constexpr std::string_view prefix{"hxl1."};
        if (!encoded.starts_with(prefix))
            return std::nullopt;
        const auto revision_end = encoded.find('.', prefix.size());
        if (revision_end == std::string_view::npos)
            return std::nullopt;
        const auto offset_end = encoded.find('.', revision_end + 1U);
        if (offset_end == std::string_view::npos)
            return std::nullopt;
        const auto type_end = encoded.find('.', offset_end + 1U);
        if (type_end == std::string_view::npos || type_end + 1U == encoded.size())
            return std::nullopt;
        const auto type = cursor_hex_decode(encoded.substr(offset_end + 1U, type_end - offset_end - 1U));
        const auto value = cursor_hex_decode(encoded.substr(type_end + 1U));
        if (!type || (*type != "function" && *type != "subject") || !value || value->empty())
            return std::nullopt;

        std::uint64_t revision = 0U;
        const auto revision_text = encoded.substr(prefix.size(), revision_end - prefix.size());
        const auto revision_parse =
            std::from_chars(revision_text.data(), revision_text.data() + revision_text.size(), revision);
        if (revision_text.empty() || revision_parse.ec != std::errc{} ||
            revision_parse.ptr != revision_text.data() + revision_text.size())
            return std::nullopt;

        std::size_t offset = 0U;
        const auto offset_text = encoded.substr(revision_end + 1U, offset_end - revision_end - 1U);
        const auto offset_parse = std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset);
        if (offset_text.empty() || offset_parse.ec != std::errc{} ||
            offset_parse.ptr != offset_text.data() + offset_text.size())
            return std::nullopt;
        return HypothesisListCursor{revision, offset, *type, *value, envelope->snapshot_id};
    }

    /// Encodes the next semantic list page without exposing scope values in cursor delimiters.
    /// @param scope_type Function-owner or exact-subject scope discriminator.
    /// @param scope_value Exact root hypothesis ID or semantic subject string.
    /// @param revision Immutable project revision represented by the cursor.
    /// @param offset Next row offset in stable hypothesis-ID order.
    /// @return Versioned cursor body to wrap with the active snapshot lease.
    [[nodiscard]] static std::string make_hypothesis_list_cursor(std::string_view scope_type,
                                                                 std::string_view scope_value, std::uint64_t revision,
                                                                 std::size_t offset) {
        return "hxl1." + std::to_string(revision) + "." + std::to_string(offset) + "." + cursor_hex_encode(scope_type) +
               "." + cursor_hex_encode(scope_value);
    }

    /// Creates an opaque explanation cursor bound to one immutable hypothesis and project revision.
    /// @param hypothesis_id Proposition whose direct support alternatives are being paged.
    /// @param revision Snapshot revision represented by the first explanation page.
    /// @param offset Next stable recipe position to return.
    /// @return Cursor that a client must echo unchanged to continue the explanation.
    [[nodiscard]] static std::string make_hypothesis_explain_cursor(std::string_view hypothesis_id,
                                                                    std::uint64_t revision, std::size_t offset) {
        return "hxe1." + std::to_string(revision) + "." + std::to_string(offset) + "." + std::string{hypothesis_id};
    }

    /// Serializes a bounded depth-first continuation without embedding payloads or the traversed proof graph.
    /// @param root_id Exact requested root hypothesis, which binds the cursor to one explanation.
    /// @param revision Project snapshot represented by the current and earlier item pages.
    /// @param max_depth Premise depth cap selected for the explanation.
    /// @param offset Number of explanation items already emitted before the next page.
    /// @param truncated_by_depth Whether an earlier branch reached the configured depth boundary.
    /// @param frames Pending hypothesis/recipe/premise positions from the root to the next item.
    /// @return A versioned opaque continuation with hex-framed identities and bounded stack depth.
    [[nodiscard]] static std::string
    make_hypothesis_expansion_cursor(std::string_view root_id, std::uint64_t revision, std::size_t max_depth,
                                     std::size_t offset, bool truncated_by_depth,
                                     const std::vector<HypothesisExpansionFrame>& frames) {
        std::string encoded = "hxt1." + std::to_string(revision) + "." + std::to_string(max_depth) + "." +
                              std::to_string(offset) + "." + (truncated_by_depth ? "1" : "0") + "." +
                              cursor_hex_encode(root_id) + ".";
        for (std::size_t index = 0U; index < frames.size(); ++index) {
            if (index != 0U)
                encoded.push_back(';');
            const auto& frame = frames[index];
            const auto phase = frame.phase == HypothesisExpansionPhase::hypothesis
                                   ? "h"
                                   : (frame.phase == HypothesisExpansionPhase::recipe ? "r" : "p");
            encoded += cursor_hex_encode(frame.hypothesis_id) + "," + std::to_string(frame.depth) + "," + phase + "," +
                       std::to_string(frame.next_recipe_offset) + "," + std::to_string(frame.next_premise_offset);
        }
        return encoded;
    }

    /// Creates an opaque dependency cursor bound to one relation, identity, offset, and project revision.
    /// @param hypothesis_id Owner, conclusion, or premise whose direct references are being paged.
    /// @param mode Relation selector returned with the first page.
    /// @param revision Snapshot revision represented by the first dependency page.
    /// @param offset Next stable dependency position to return.
    /// @return Cursor that a client must echo unchanged to continue the same relation query.
    [[nodiscard]] static std::string make_hypothesis_dependency_cursor(std::string_view hypothesis_id,
                                                                       std::string_view mode, std::uint64_t revision,
                                                                       std::size_t offset) {
        return "hxd1." + std::to_string(revision) + "." + std::to_string(offset) + "." + std::string{mode} + "." +
               std::string{hypothesis_id};
    }

    /// Encodes an opaque continuation for one focus, relation, and retained graph snapshot.
    /// @param focus_type Stable node kind used to validate the next request.
    /// @param relation Direct relation stream being paged.
    /// @param focus_id Stable public hypothesis or derivation identity.
    /// @param revision Immutable project revision represented by the page sequence.
    /// @param offset Next item position in the selected relation.
    /// @return Versioned cursor body wrapped separately with its process-local snapshot lease.
    [[nodiscard]] static std::string
    make_hypothesis_graph_neighborhood_cursor(std::string_view focus_type, std::string_view relation,
                                              std::string_view focus_id, std::uint64_t revision, std::size_t offset) {
        return "hgn1." + std::to_string(revision) + "." + std::to_string(offset) + "." + std::string{focus_type} + "." +
               std::string{relation} + "." + cursor_hex_encode(focus_id);
    }

    /// Parses a neighborhood cursor while preserving opaque public identities and its snapshot envelope.
    /// @param encoded Cursor returned by an earlier `hypothesis/graph/neighborhood` page.
    /// @return Snapshot revision, offset, focus kind, relation, and ID when every field is valid.
    [[nodiscard]] static std::optional<HypothesisGraphNeighborhoodCursor>
    parse_hypothesis_graph_neighborhood_cursor(std::string_view encoded) {
        const auto envelope = parse_hypothesis_cursor_envelope(encoded);
        if (!envelope)
            return std::nullopt;
        encoded = envelope->inner_cursor;
        constexpr std::string_view prefix{"hgn1."};
        if (!encoded.starts_with(prefix))
            return std::nullopt;
        const auto revision_end = encoded.find('.', prefix.size());
        if (revision_end == std::string_view::npos)
            return std::nullopt;
        const auto offset_end = encoded.find('.', revision_end + 1U);
        if (offset_end == std::string_view::npos)
            return std::nullopt;
        const auto focus_type_end = encoded.find('.', offset_end + 1U);
        if (focus_type_end == std::string_view::npos)
            return std::nullopt;
        const auto relation_end = encoded.find('.', focus_type_end + 1U);
        if (relation_end == std::string_view::npos || relation_end + 1U == encoded.size())
            return std::nullopt;

        std::uint64_t revision = 0U;
        const auto revision_text = encoded.substr(prefix.size(), revision_end - prefix.size());
        const auto revision_parse =
            std::from_chars(revision_text.data(), revision_text.data() + revision_text.size(), revision);
        if (revision_text.empty() || revision_parse.ec != std::errc{} ||
            revision_parse.ptr != revision_text.data() + revision_text.size())
            return std::nullopt;
        std::size_t offset = 0U;
        const auto offset_text = encoded.substr(revision_end + 1U, offset_end - revision_end - 1U);
        const auto offset_parse = std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset);
        if (offset_text.empty() || offset_parse.ec != std::errc{} ||
            offset_parse.ptr != offset_text.data() + offset_text.size())
            return std::nullopt;
        const auto focus_type = encoded.substr(offset_end + 1U, focus_type_end - offset_end - 1U);
        const auto relation = encoded.substr(focus_type_end + 1U, relation_end - focus_type_end - 1U);
        if ((focus_type != "hypothesis" && focus_type != "derivation") || relation.empty())
            return std::nullopt;
        const auto focus_id = cursor_hex_decode(encoded.substr(relation_end + 1U));
        if (!focus_id || focus_id->empty())
            return std::nullopt;
        return HypothesisGraphNeighborhoodCursor{
            revision, offset, std::string{focus_type}, std::string{relation}, *focus_id, envelope->snapshot_id};
    }

    /// Creates an opaque candidate continuation bound to subject, optional filters, offset, and project revision.
    /// @param subject Semantic subject whose alternatives are being paged.
    /// @param kind Optional exact proposition-kind filter.
    /// @param scope Optional exact applicability-scope filter.
    /// @param revision Snapshot revision represented by the first candidate page.
    /// @param offset Next stable filtered candidate position to return.
    /// @return Cursor whose hex-framed filters cannot collide with delimiter characters in user identities.
    [[nodiscard]] static std::string make_hypothesis_candidates_cursor(std::string_view subject,
                                                                       const std::optional<std::string>& kind,
                                                                       const std::optional<std::string>& scope,
                                                                       std::uint64_t revision, std::size_t offset) {
        return "hxc1." + std::to_string(revision) + "." + std::to_string(offset) + "." +
               cursor_hex_encode(kind ? std::string_view{*kind} : std::string_view{}) + "." +
               cursor_hex_encode(scope ? std::string_view{*scope} : std::string_view{}) + "." +
               cursor_hex_encode(subject);
    }

    /// Creates a continuation token that binds graph identity, section, and item offset to one project revision.
    /// @param hypothesis_id Immutable graph identity being paged.
    /// @param section Exact graph section name.
    /// @param revision Pinned event-log revision represented by the first page.
    /// @param offset Next item index to return.
    /// @return Opaque token that clients must echo unchanged on the next page request.
    [[nodiscard]] static std::string make_hypothesis_graph_cursor(std::string_view hypothesis_id,
                                                                  std::string_view section, std::uint64_t revision,
                                                                  std::size_t offset) {
        return "hgp1." + std::to_string(revision) + "." + std::to_string(offset) + "." + std::string{section} + "." +
               std::string{hypothesis_id};
    }

    /// Creates a continuation token bound to one endpoint, offset, and immutable query revision.
    /// @param endpoint_id Exact ABI endpoint whose callee graph produced the page.
    /// @param revision Snapshot revision retained by the continuation lease.
    /// @param offset Next stable endpoint-access candidate position.
    /// @return Opaque token that must be echoed with the same endpoint identity.
    [[nodiscard]] static std::string make_hypothesis_endpoint_field_access_cursor(std::string_view endpoint_id,
                                                                                  std::uint64_t revision,
                                                                                  std::size_t offset) {
        return "hfa1." + std::to_string(revision) + "." + std::to_string(offset) + "." + std::string{endpoint_id};
    }

    /// Parses a cursor whose delimiters keep arbitrary opaque hypothesis IDs intact.
    /// @param encoded Cursor returned by a previous `hypothesis/get` page.
    /// @return Snapshot, byte offset, and identity when all cursor fields are valid.
    [[nodiscard]] static std::optional<HypothesisPayloadCursor>
    parse_hypothesis_payload_cursor(std::string_view encoded) {
        const auto envelope = parse_hypothesis_cursor_envelope(encoded);
        if (!envelope)
            return std::nullopt;
        encoded = envelope->inner_cursor;
        constexpr std::string_view prefix{"hyp1."};
        if (!encoded.starts_with(prefix))
            return std::nullopt;
        const auto revision_end = encoded.find('.', prefix.size());
        if (revision_end == std::string_view::npos)
            return std::nullopt;
        const auto offset_end = encoded.find('.', revision_end + 1U);
        if (offset_end == std::string_view::npos || offset_end + 1U == encoded.size())
            return std::nullopt;

        std::uint64_t revision = 0U;
        const auto revision_text = encoded.substr(prefix.size(), revision_end - prefix.size());
        const auto revision_parse =
            std::from_chars(revision_text.data(), revision_text.data() + revision_text.size(), revision);
        if (revision_text.empty() || revision_parse.ec != std::errc{} ||
            revision_parse.ptr != revision_text.data() + revision_text.size())
            return std::nullopt;

        std::size_t offset = 0U;
        const auto offset_text = encoded.substr(revision_end + 1U, offset_end - revision_end - 1U);
        const auto offset_parse = std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset);
        if (offset_text.empty() || offset_parse.ec != std::errc{} ||
            offset_parse.ptr != offset_text.data() + offset_text.size())
            return std::nullopt;
        return HypothesisPayloadCursor{revision, offset, std::string{encoded.substr(offset_end + 1U)},
                                       envelope->snapshot_id};
    }

    /// Encodes a cursor without exposing dense handles or changing the identity it resumes.
    /// @param id Immutable hypothesis whose payload is being retrieved.
    /// @param revision Snapshot revision that must remain current for the continuation.
    /// @param offset Next byte offset in the exact stored payload.
    /// @return Opaque revision- and identity-bound continuation token.
    [[nodiscard]] static std::string make_hypothesis_payload_cursor(const core::HypothesisId& id,
                                                                    core::Revision revision, std::size_t offset) {
        return "hyp1." + std::to_string(revision.value) + "." + std::to_string(offset) + "." + id.value();
    }

    /// Encodes one already bounded payload byte range so JSON-RPC never assumes its bytes are UTF-8 text.
    /// @param bytes Exact payload byte range copied from the immutable hypothesis store.
    /// @return Standard padded Base64 using the RFC 4648 alphabet.
    [[nodiscard]] static std::string base64_encode(std::string_view bytes) {
        constexpr std::string_view alphabet{"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"};
        std::string encoded;
        encoded.reserve(((bytes.size() + 2U) / 3U) * 4U);
        for (std::size_t index = 0U; index < bytes.size(); index += 3U) {
            const auto first = static_cast<unsigned char>(bytes[index]);
            const auto has_second = index + 1U < bytes.size();
            const auto has_third = index + 2U < bytes.size();
            const auto second = has_second ? static_cast<unsigned char>(bytes[index + 1U]) : 0U;
            const auto third = has_third ? static_cast<unsigned char>(bytes[index + 2U]) : 0U;
            const auto packed = (static_cast<std::uint32_t>(first) << 16U) |
                                (static_cast<std::uint32_t>(second) << 8U) | static_cast<std::uint32_t>(third);
            encoded.push_back(alphabet[(packed >> 18U) & 0x3fU]);
            encoded.push_back(alphabet[(packed >> 12U) & 0x3fU]);
            // Padding marks missing input bytes so concatenated pages decode to their exact source ranges.
            encoded.push_back(has_second ? alphabet[(packed >> 6U) & 0x3fU] : '=');
            encoded.push_back(has_third ? alphabet[packed & 0x3fU] : '=');
        }
        return encoded;
    }

    /// Maps domain errors into the stable RPC classifications used by typed project edits.
    /// @param error Domain error returned by the project command or candidate decompiler.
    [[noreturn]] static void throw_project_error(const core::Error& error) {
        std::int64_t code = -32000;
        if (error.code == core::DiagnosticCode::invalid_argument)
            code = -32602;
        else if (error.code == core::DiagnosticCode::conflict)
            code = -32009;
        else if (error.code == core::DiagnosticCode::unsupported ||
                 error.code == core::DiagnosticCode::resource_unavailable)
            code = -32002;
        throw RpcError{code, error.message};
    }

    /// Reads an optional non-negative optimistic revision from a candidate-selection request.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return The requested project revision, or no value when callers accept the current revision.
    /// @throws RpcError when a supplied value is not a non-negative integer.
    [[nodiscard]] static std::optional<core::Revision> expected_revision(const JsonValue& params) {
        const auto* value = params.find("expectedRevision");
        if (value == nullptr)
            return std::nullopt;
        if (!value->is_number() || value->integer() < 0)
            throw RpcError{-32602, "expectedRevision must be a non-negative integer"};
        return core::Revision{static_cast<std::uint64_t>(value->integer())};
    }

    /// Encodes the bounded lifecycle value for one native decompilation result.
    /// @param status Lifecycle status produced by the native decompiler pipeline.
    /// @return Stable lowercase status spelling consumed by frontend RPC DTOs.
    [[nodiscard]] static std::string_view decompilation_status(core::DecompilationStatus status) noexcept {
        switch (status) {
            case core::DecompilationStatus::complete:
                return "complete";
            case core::DecompilationStatus::timeout:
                return "timeout";
            case core::DecompilationStatus::cancelled:
                return "cancelled";
            case core::DecompilationStatus::failed:
                return "failed";
        }
        return "failed";
    }

    /// Project callbacks and services used by function-related RPC methods.
    FunctionRpcContext context_;

    /// Reads a required non-empty string from function endpoint parameters.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string required_string(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_string() || member->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return member->string();
    }

    /// Reads an optional string member and preserves the established editable-descriptor diagnostic.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    /// @param fallback Fallback value used when the preferred value is unavailable.
    [[nodiscard]] static std::string descriptor_string(const JsonValue& value, std::string_view key,
                                                       std::string fallback = {}) {
        const auto* member = value.find(key);
        if (member == nullptr)
            return fallback;
        if (!member->is_string())
            throw RpcError{-32602, "Type field must be a string: " + std::string(key)};
        return member->string();
    }
};

} // namespace recode::runtime::rpc::service
