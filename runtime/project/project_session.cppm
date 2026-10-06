// Module purpose: This module owns one project's event history, commit lane, projections, lock, and analysis lifecycle
// so mutations remain serialized. It also routes user body writes through candidate hypotheses after the per-resource
// function-body authority cut while retaining name and prototype compatibility metadata in body-free events.
export module recode.runtime.project.session;

import std;
import recode.core;
import recode.core.condition_expression;
import analyzer;
import recode.runtime.event_bus;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.event_store.log;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.projection;
import recode.runtime.workers.pool;
import recode.runtime.telemetry;
import recode.service.decompiler;
import recode.service.pe_loader;
import recode.service.sleigh;
import recode.service.analyzers.entry_materialization;
import recode.runtime.project.config;
import recode.runtime.project.state;
import recode.runtime.project.loading.primary_binary_loader;
import recode.runtime.project.analysis.coordinator;
import recode.runtime.project.analysis.legacy_analysis_adapter;

export namespace recode::runtime::project {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace pe_service = recode::services::pe_loader;
namespace sleigh_service = recode::services::sleigh;
namespace decompiler_service = recode::services::decompiler;
namespace project_loading = recode::runtime::project::loading;
namespace project_analysis = recode::runtime::project::analysis;

/// Stable event name for an atomic manifest that records which current legacy function rows were shadow-imported.
inline constexpr std::string_view legacy_function_migration_manifest_event_type{
    "LegacyFunctionStateMigrationManifestRecorded"};
/// Names the current migration reducer so opens can safely upgrade older shadow manifests without duplicate imports.
inline constexpr std::string_view legacy_function_import_reducer{"legacy-current-function-import.v4"};

/// Identifies the two immutable graph records durably published for one candidate export.
struct FunctionGraphPublication final {
    /// High CFG hypothesis ID consumed as a required reference by the DFG.
    core::HypothesisId high_cfg;
    /// DFG hypothesis ID scoped to the exact body and High CFG interpretations.
    core::HypothesisId data_flow;
    /// Branch-condition hypotheses extracted from exact CBRANCH values in the published DFG.
    std::vector<core::HypothesisId> condition_expressions;
    /// Compact normalized guard hypotheses associated with exact CFG edges.
    std::vector<core::HypothesisId> edge_guards;
    /// Number of exact ABI-slot-to-High-use candidate rows in the durable DFG.
    std::size_t abi_high_value_candidate_count{};
    /// Number of ABI slot rows with no same-instruction High-use storage candidate.
    std::size_t abi_high_value_unmatched_slot_observation_count{};
    /// Whether the candidate pass discarded all partial rows after exhausting its work budget.
    bool abi_high_value_binding_budget_exceeded{};
    /// Number of exact raw CALL/CALLIND-to-High target-use candidate rows.
    std::size_t abi_high_call_target_candidate_count{};
    /// Number of raw calls with no exact same-instruction High target-use match.
    std::size_t abi_high_call_target_unmatched_raw_call_count{};
    /// Whether the target-use pass suppressed all rows after a budget cutoff.
    bool abi_high_call_target_binding_budget_exceeded{};
    /// Number of resolved direct-call hypotheses retained across target-body alternatives.
    std::size_t call_target_hypothesis_count{};
    /// Number of caller-argument to callee-entry ABI endpoint relations published or relinked with this graph.
    std::size_t abi_call_endpoint_hypothesis_count{};
    /// Number of CALL-result to callee-RETURN ABI endpoint relations published or relinked with this graph.
    std::size_t abi_call_return_endpoint_hypothesis_count{};
    /// Number of missing or incomplete callee graph pairs that could not justify endpoint output.
    std::size_t abi_call_endpoint_incomplete_graph_pair_count{};
    /// Number of graph pairs whose captured CALL output/RETURN ABI evidence remained incomplete.
    std::size_t abi_call_return_endpoint_incomplete_graph_pair_count{};
    /// Whether the publication-wide endpoint work or output cap suppressed every partial endpoint row.
    bool abi_call_endpoint_binding_budget_exceeded{};
    /// Shared digest proving both records came from one producer/export snapshot.
    std::string export_fingerprint;
    /// Project revision at which both graph records and support recipes became visible.
    core::Revision revision;
};

/// Owns one project's lifecycle, services, authoritative history, and current projection.
class ProjectSession final : public core::contracts::ICommandHandler,
                             public std::enable_shared_from_this<ProjectSession> {
public:
    /// Opens/recover one project directory and rebuilds its current projection from history.
    /// @param config Durable project configuration used to open the session.
    /// @param workers Shared worker pool used to schedule asynchronous work.
    /// @param bus Event bus shared by the project sessions.
    static core::Result<std::shared_ptr<ProjectSession>>
    open(ProjectConfig config, std::shared_ptr<workers::WorkerPool> workers, std::shared_ptr<event_bus::EventBus> bus) {
        std::error_code error;
        std::filesystem::create_directories(config.directory, error);
        if (error)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::io_failure, "Unable to create the project directory"));
        auto log = event_store::AppendOnlyLog::open(config.directory / "events.log");
        if (!log)
            return std::unexpected(log.error());
        auto projection_store =
            std::make_shared<storage::SqliteProjectionStore>(config.directory / "projection.sqlite");
        if (const auto opened = projection_store->open(config.id); !opened)
            return std::unexpected(opened.error());
        auto projection = std::make_shared<projections::SoftwareModelProjection>(config.id);
        auto session = std::shared_ptr<ProjectSession>(
            new ProjectSession(std::move(config), std::move(workers), std::move(bus), std::move(*log),
                               std::move(projection_store), std::move(projection)));
        if (const auto registered = session->analyzer_registry_->register_analyzer(
                std::make_shared<recode::services::analyzers::EntryMaterializationAnalyzer>());
            !registered)
            return std::unexpected(registered.error());
        if (const auto rebuilt = session->coordinator_.rebuild(session->config_.id); !rebuilt)
            return std::unexpected(rebuilt.error());
        session->state_.status = ProjectStatus::open;
        session->state_.revision = session->projection_->checkpoint();
        if (session->state_.revision.value == 0) {
            const auto correlation = core::CorrelationId{core::make_identifier("open", session->next_operation_++)};
            const auto created = core::events::project_created(session->config_.id, correlation);
            if (const auto committed = session->commit(std::span{&created, 1}, std::nullopt); !committed)
                return std::unexpected(committed.error());
        }
        if (const auto migrated = session->import_current_legacy_function_state(); !migrated)
            return std::unexpected(migrated.error());
        return session;
    }

    /// Closes services and makes all later mutation requests fail.
    void close() noexcept {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return;
        state_.status = ProjectStatus::closing;
        if (log_)
            log_->close();
        state_.status = ProjectStatus::closed;
    }

    /// Returns the stable project identity.
    [[nodiscard]] const core::ProjectId& id() const noexcept {
        return config_.id;
    }

    /// Returns the current lifecycle snapshot.
    [[nodiscard]] ProjectState state() const {
        std::scoped_lock lock(mutex_);
        return state_;
    }

    /// Returns the current revision-stamped project query.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> query() const noexcept {
        return projection_;
    }

    /// Returns a candidate catalogue using this session's stable primary-artifact identity.
    /// @param entry Space-aware function entry whose body alternatives are requested.
    /// @return Candidate bodies, body-owned names, selection state, and the captured event revision.
    [[nodiscard]] core::contracts::FunctionBodyCandidateListing
    function_body_candidates_at(const core::Address& entry) const {
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        return projection_->hypothesis_query()->function_body_candidate_listing(artifact_key, entry);
    }

    /// Commits an ordered group of immutable hypothesis and support operations through the project event lane.
    /// @param events Typed hypothesis records, recipes, activations, and withdrawals in dependency order.
    /// @param expected Expected current project revision for optimistic concurrency.
    /// @return Revision committed for the complete batch, or an error without publishing a prefix.
    [[nodiscard]] core::Result<core::Revision>
    publish_hypothesis_events(std::span<const core::events::HypothesisEvent> events,
                              std::optional<core::Revision> expected = std::nullopt) {
        telemetry::Span span{"project.hypothesis_publish", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.event.count", static_cast<std::int64_t>(events.size()));
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed) {
            span.fail("Project is closed");
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        }
        // Empty commits have no event-store meaning and would make a caller's successful result ambiguous.
        if (events.empty()) {
            span.result("rejected");
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A hypothesis publication batch cannot be empty"));
        }

        // Event history is append-first: a projection validation error afterward is committed-but-pending, not a
        // rollback. Validate direct call targets and reserved contextual SameType propositions and recipes against
        // the pinned graph and records earlier in this batch before creating drafts, so forged proof evidence cannot
        // poison replay history.
        const auto existing_hypothesis_view = projection_->hypothesis_query();
        std::map<core::HypothesisId, core::HypothesisRecord> prior_batch_hypotheses;
        for (const auto& event : events) {
            if (const auto* derivation = std::get_if<core::DerivationRecord>(&event)) {
                std::optional<core::HypothesisRecord> conclusion_record;
                if (const auto found = prior_batch_hypotheses.find(derivation->conclusion);
                    found != prior_batch_hypotheses.end())
                    conclusion_record = found->second;
                else
                    conclusion_record = existing_hypothesis_view->hypothesis(derivation->conclusion);

                if (!conclusion_record) {
                    const auto later_conclusion = std::ranges::find_if(events, [&](const auto& candidate_event) {
                        const auto* candidate = std::get_if<core::HypothesisRecord>(&candidate_event);
                        return candidate != nullptr && candidate->id == derivation->conclusion;
                    });
                    const auto message =
                        later_conclusion != events.end()
                            ? "A derivation must follow its conclusion hypothesis: " + derivation->conclusion.value()
                            : "A derivation conclusion is not registered in the project or earlier batch: " +
                                  derivation->conclusion.value();
                    span.fail("Hypothesis support recipe has no earlier registered conclusion");
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::resource_mismatch, message,
                                          "Register the immutable proposition before adding its support recipe."));
                }

                if (conclusion_record && conclusion_record->identity.kind == core::same_type_hypothesis_kind) {
                    const auto relation = core::decode_same_type_hypothesis_record(*conclusion_record, false);
                    if (!relation) {
                        span.fail("SameType proof recipe conclusion failed typed validation before event append");
                        return std::unexpected(relation.error());
                    }
                    const auto context = relation->payload.condition_context.value();
                    if (context.starts_with(core::abi_call_endpoint_pointee_same_type_context_prefix)) {
                        const core::HypothesisId endpoint_id{
                            context.substr(core::abi_call_endpoint_pointee_same_type_context_prefix.size())};
                        /// Resolves the owners needed to rederive a call-scoped type producer before append.
                        /// @param id Exact endpoint or callee DFG identity referenced by the context/payload.
                        /// @return The owner only when it already exists or precedes this recipe in the batch.
                        const auto resolve_type_owner =
                            [&](const core::HypothesisId& id) -> std::optional<core::HypothesisRecord> {
                            if (const auto found = prior_batch_hypotheses.find(id);
                                found != prior_batch_hypotheses.end())
                                return found->second;
                            return existing_hypothesis_view->hypothesis(id);
                        };
                        const auto endpoint_record = resolve_type_owner(endpoint_id);
                        if (endpoint_id.empty() || !endpoint_record ||
                            endpoint_record->identity.kind != core::abi_call_endpoint_hypothesis_kind ||
                            endpoint_record->identity.scope != conclusion_record->identity.scope) {
                            span.fail("SameType producer recipe lacks its exact scoped ABI endpoint");
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_mismatch,
                                "An ABI pointee SameType recipe must use its exact endpoint as a proof premise"));
                        }
                        const auto endpoint =
                            core::decode_abi_call_endpoint_hypothesis_payload(endpoint_record->identity.payload_key);
                        const auto graph_record =
                            endpoint ? resolve_type_owner(endpoint->callee_data_flow_id) : std::nullopt;
                        if (!endpoint || !graph_record ||
                            graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                            graph_record->identity.scope != conclusion_record->identity.scope) {
                            span.fail("SameType producer recipe lacks its exact scoped callee graph");
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_mismatch,
                                "An ABI pointee SameType recipe must require its endpoint's exact callee DFG"));
                        }
                        const auto graph =
                            core::decode_function_data_flow_graph_payload(graph_record->identity.payload_key);
                        if (!graph) {
                            span.fail("SameType producer recipe callee graph failed typed decoding");
                            return std::unexpected(graph.error());
                        }
                        const auto expected = core::derive_abi_call_endpoint_pointee_same_type(
                            endpoint_id, *endpoint, *graph, conclusion_record->identity.scope);
                        if (!expected || !expected->has_value() ||
                            (**expected).hypothesis.id != derivation->conclusion ||
                            (**expected).derivation != *derivation) {
                            span.fail("SameType producer recipe does not match its endpoint and pointer-use evidence");
                            return std::unexpected(
                                expected ? core::Error::make(
                                               core::DiagnosticCode::resource_mismatch,
                                               "An ABI pointee SameType recipe differs from the exact endpoint and "
                                               "pointer-use rule")
                                         : expected.error());
                        }
                    } else if (derivation->recipe_key.starts_with(
                                   core::abi_call_endpoint_pointee_same_type_rule_version)) {
                        span.fail("ABI pointee SameType producer was used outside its reserved call context");
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "The ABI pointee SameType producer requires its exact endpoint-scoped context"));
                    }
                }
                if (conclusion_record && conclusion_record->identity.kind == core::struct_field_hypothesis_kind) {
                    const auto payload =
                        core::decode_struct_field_hypothesis_payload(conclusion_record->identity.payload_key);
                    const auto typed_record = core::validate_struct_field_hypothesis_record(*conclusion_record);
                    if (!payload || !typed_record) {
                        span.fail("StructField proof recipe conclusion failed typed validation before event append");
                        return std::unexpected(!payload ? payload.error() : typed_record.error());
                    }
                    const auto context = payload->condition_context.value();
                    if (context.starts_with(core::abi_call_endpoint_pointee_same_type_context_prefix)) {
                        const core::HypothesisId endpoint_id{
                            context.substr(core::abi_call_endpoint_pointee_same_type_context_prefix.size())};
                        /// Resolves exact endpoint owners from this batch prefix or the pinned project revision.
                        /// @param id Endpoint or callee graph identity referenced by the field context.
                        /// @return The owner record when it precedes this recipe or exists in the pinned snapshot.
                        const auto resolve_field_owner =
                            [&](const core::HypothesisId& id) -> std::optional<core::HypothesisRecord> {
                            if (const auto found = prior_batch_hypotheses.find(id);
                                found != prior_batch_hypotheses.end())
                                return found->second;
                            return existing_hypothesis_view->hypothesis(id);
                        };
                        const auto endpoint_record = resolve_field_owner(endpoint_id);
                        if (endpoint_id.empty() || !endpoint_record ||
                            endpoint_record->identity.kind != core::abi_call_endpoint_hypothesis_kind ||
                            endpoint_record->identity.scope != conclusion_record->identity.scope) {
                            span.fail("StructField recipe lacks its exact scoped ABI endpoint");
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_mismatch,
                                "An ABI-derived field recipe must use its exact scoped call endpoint"));
                        }
                        const auto endpoint =
                            core::decode_abi_call_endpoint_hypothesis_payload(endpoint_record->identity.payload_key);
                        const auto graph_record =
                            endpoint ? resolve_field_owner(endpoint->callee_data_flow_id) : std::nullopt;
                        if (!endpoint || !graph_record ||
                            graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                            graph_record->identity.scope != conclusion_record->identity.scope) {
                            span.fail("StructField recipe lacks its exact scoped callee graph");
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_mismatch,
                                "An ABI-derived field recipe must use the endpoint's exact callee DFG"));
                        }
                        const auto graph =
                            core::decode_function_data_flow_graph_payload(graph_record->identity.payload_key);
                        if (!graph) {
                            span.fail("StructField recipe callee graph failed typed decoding");
                            return std::unexpected(graph.error());
                        }
                        if (const auto reproduced =
                                core::validate_abi_call_endpoint_struct_field_derivation_against_graph(
                                    *conclusion_record, *derivation, endpoint_id, *endpoint, *graph,
                                    conclusion_record->identity.scope);
                            !reproduced) {
                            span.fail("StructField recipe differs from exact endpoint access evidence");
                            return std::unexpected(reproduced.error());
                        }
                    } else if (derivation->recipe_key.starts_with(core::function_entry_struct_field_rule_version)) {
                        if (!context.empty() || derivation->premises.size() != 2U) {
                            span.fail("Function-entry StructField recipe lacks its unconditional body/DFG proof");
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_mismatch,
                                "A function-entry field recipe requires an unconditional subject and exact body/DFG "
                                "evidence"));
                        }
                        /// Resolves exact body and graph owners before an entry-field recipe is durably appended.
                        /// @param id Stable hypothesis identity named by one of the recipe premises.
                        /// @return Owner from this ordered batch prefix or the pinned project snapshot.
                        const auto resolve_entry_owner =
                            [&](const core::HypothesisId& id) -> std::optional<core::HypothesisRecord> {
                            if (const auto found = prior_batch_hypotheses.find(id);
                                found != prior_batch_hypotheses.end())
                                return found->second;
                            return existing_hypothesis_view->hypothesis(id);
                        };
                        const auto body_id = std::ranges::find_if(derivation->premises, [&](const auto& premise) {
                            const auto owner = resolve_entry_owner(premise);
                            return owner && owner->identity.kind == "FunctionBodyHypothesis.v1";
                        });
                        const auto graph_id = std::ranges::find_if(derivation->premises, [&](const auto& premise) {
                            const auto owner = resolve_entry_owner(premise);
                            return owner && owner->identity.kind == core::function_data_flow_graph_hypothesis_kind;
                        });
                        const auto body_record =
                            body_id == derivation->premises.end() ? std::nullopt : resolve_entry_owner(*body_id);
                        const auto graph_record =
                            graph_id == derivation->premises.end() ? std::nullopt : resolve_entry_owner(*graph_id);
                        if (!body_record || !graph_record ||
                            body_record->identity.scope != conclusion_record->identity.scope ||
                            graph_record->identity.scope != conclusion_record->identity.scope ||
                            graph_record->identity.subject != body_record->identity.subject ||
                            std::ranges::find(graph_record->identity.required_references, body_record->id) ==
                                graph_record->identity.required_references.end()) {
                            span.fail("Function-entry StructField recipe owners are missing or inconsistent");
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_mismatch,
                                "A function-entry field recipe must cite its same-scope body and that body's DFG"));
                        }
                        const auto cfg_id = std::ranges::find_if(
                            graph_record->identity.required_references, [&](const auto& reference) {
                                const auto owner = resolve_entry_owner(reference);
                                return owner && owner->identity.kind == core::high_control_flow_graph_hypothesis_kind;
                            });
                        const auto cfg_record = cfg_id == graph_record->identity.required_references.end()
                                                    ? std::nullopt
                                                    : resolve_entry_owner(*cfg_id);
                        const auto body =
                            core::decode_function_body_hypothesis_payload(body_record->identity.payload_key);
                        const auto graph =
                            core::decode_function_data_flow_graph_payload(graph_record->identity.payload_key);
                        const auto cfg =
                            cfg_record ? core::decode_high_control_flow_graph_payload(cfg_record->identity.payload_key)
                                       : core::Result<core::HighControlFlowGraphPayload>{std::unexpected(
                                             core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                               "The field DFG has no exact CFG owner"))};
                        if (!body || !graph || !cfg || !cfg_record ||
                            cfg_record->identity.scope != conclusion_record->identity.scope ||
                            cfg_record->identity.subject != body_record->identity.subject) {
                            span.fail(
                                "Function-entry StructField evidence owners failed typed decoding or scope checks");
                            return std::unexpected(
                                !body    ? body.error()
                                : !graph ? graph.error()
                                : !cfg   ? cfg.error()
                                         : core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                             "The field CFG is not the exact same-scope owner "
                                                             "of the body and DFG"));
                        }
                        if (const auto reproduced = core::validate_function_entry_struct_field_derivation_against_graph(
                                *conclusion_record, *derivation, body_record->id, *body, graph_record->id, *cfg, *graph,
                                conclusion_record->identity.scope);
                            !reproduced) {
                            span.fail("Function-entry StructField recipe differs from its exact graph evidence");
                            return std::unexpected(reproduced.error());
                        }
                    } else if (derivation->recipe_key.starts_with(core::abi_call_endpoint_struct_field_rule_version)) {
                        span.fail("ABI StructField producer was used outside its reserved call context");
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "The ABI StructField producer requires its exact endpoint-scoped context"));
                    }
                } else if (derivation->recipe_key.starts_with(core::abi_call_endpoint_struct_field_rule_version)) {
                    span.fail("ABI StructField producer concluded a proposition of another kind");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "The ABI StructField producer can only support a typed structure-field proposition"));
                }
                continue;
            }
            const auto* record = std::get_if<core::HypothesisRecord>(&event);
            if (record == nullptr)
                continue;

            if (record->identity.kind == core::call_target_hypothesis_kind) {
                const auto payload = core::decode_call_target_hypothesis_payload(record->identity.payload_key);
                if (!payload ||
                    record->identity.required_references != core::call_target_required_references(*payload) ||
                    record->identity.subject != core::call_target_subject(payload->caller_body_id, payload->call_site,
                                                                          payload->raw_call_observation_index,
                                                                          payload->high_operation_id,
                                                                          payload->high_target_value_id)) {
                    span.fail("Call-target hypothesis failed pre-append identity validation");
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "A call-target hypothesis must carry its canonical "
                                                             "callsite subject and exact owner references"));
                }

                /// Resolves a call-target owner only from the pinned snapshot or an earlier record in this same batch.
                /// @param id Stable owner identity named by the call-target payload.
                /// @return Exact known record, or no value when the batch has not yet supplied that owner.
                const auto resolve_prior_owner =
                    [&](const core::HypothesisId& id) -> std::optional<core::HypothesisRecord> {
                    if (const auto found = prior_batch_hypotheses.find(id); found != prior_batch_hypotheses.end())
                        return found->second;
                    return existing_hypothesis_view->hypothesis(id);
                };
                const auto caller_record = resolve_prior_owner(payload->caller_body_id);
                const auto graph_record = resolve_prior_owner(payload->caller_data_flow_id);
                const auto target_record = resolve_prior_owner(payload->target_body_id);
                if (!caller_record || !graph_record || !target_record ||
                    caller_record->identity.kind != "FunctionBodyHypothesis.v1" ||
                    graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                    target_record->identity.kind != "FunctionBodyHypothesis.v1" ||
                    caller_record->identity.subject != graph_record->identity.subject ||
                    caller_record->identity.scope != record->identity.scope ||
                    graph_record->identity.scope != record->identity.scope ||
                    target_record->identity.scope != record->identity.scope ||
                    std::ranges::find(graph_record->identity.required_references, payload->caller_body_id) ==
                        graph_record->identity.required_references.end()) {
                    span.fail("Call-target hypothesis owners are missing, out of order, or inconsistently scoped");
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                             "A call-target hypothesis must follow or reference its "
                                                             "exact caller body, caller DFG, and target body"));
                }

                const auto caller_subject = core::decode_function_body_subject(caller_record->identity.subject);
                const auto caller_body =
                    core::decode_function_body_hypothesis_payload(caller_record->identity.payload_key);
                const auto target_subject = core::decode_function_body_subject(target_record->identity.subject);
                const auto target_body =
                    core::decode_function_body_hypothesis_payload(target_record->identity.payload_key);
                const auto graph = core::decode_function_data_flow_graph_payload(graph_record->identity.payload_key);
                if (!caller_subject || !caller_body || !target_subject || !target_body || !graph ||
                    caller_subject->resource_identity != target_subject->resource_identity ||
                    target_subject->entry != payload->target_entry || target_body->entry != payload->target_entry ||
                    target_record->identity.subject !=
                        core::function_body_subject(caller_subject->resource_identity, payload->target_entry)) {
                    span.fail("Call-target hypothesis body owners disagree with its resource or target entry");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A direct call-target hypothesis must name a same-resource body at the exact constant entry"));
                }
                if (const auto valid = core::validate_call_target_hypothesis_against_graph(*payload, caller_record->id,
                                                                                           *caller_body, *graph);
                    !valid) {
                    span.fail("Call-target hypothesis does not match its exact raw and High graph evidence");
                    return std::unexpected(valid.error());
                }
            }
            if (record->identity.kind == core::abi_call_endpoint_hypothesis_kind) {
                const auto payload = core::decode_abi_call_endpoint_hypothesis_payload(record->identity.payload_key);
                if (!payload ||
                    record->identity.required_references != core::abi_call_endpoint_required_references(*payload) ||
                    record->identity.subject != core::abi_call_endpoint_subject(
                                                    payload->call_target_hypothesis_id, payload->candidate.profile_id,
                                                    payload->candidate.ordinal, payload->candidate.value_class)) {
                    span.fail("ABI call-endpoint hypothesis failed pre-append identity validation");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "An ABI endpoint hypothesis must carry its canonical call-target and ABI-position subject"));
                }

                /// Resolves one endpoint owner only from the pinned revision or an earlier hypothesis event.
                /// @param id Exact call-target, body, or graph identity required by the endpoint proposition.
                /// @return Stable record when available in this ordered publication, or no value when absent.
                const auto resolve_endpoint_owner =
                    [&](const core::HypothesisId& id) -> std::optional<core::HypothesisRecord> {
                    if (const auto found = prior_batch_hypotheses.find(id); found != prior_batch_hypotheses.end())
                        return found->second;
                    return existing_hypothesis_view->hypothesis(id);
                };
                const auto target_record = resolve_endpoint_owner(payload->call_target_hypothesis_id);
                const auto caller_record = resolve_endpoint_owner(payload->caller_body_id);
                const auto caller_graph_record = resolve_endpoint_owner(payload->caller_data_flow_id);
                const auto callee_record = resolve_endpoint_owner(payload->callee_body_id);
                const auto callee_graph_record = resolve_endpoint_owner(payload->callee_data_flow_id);
                if (!target_record || !caller_record || !caller_graph_record || !callee_record ||
                    !callee_graph_record) {
                    span.fail("ABI endpoint hypothesis owners are missing or ordered after the endpoint event");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI endpoint event must follow its call-target relation, both bodies, and both DFGs"));
                }
                const auto target_payload =
                    target_record->identity.kind == core::call_target_hypothesis_kind
                        ? core::decode_call_target_hypothesis_payload(target_record->identity.payload_key)
                        : core::Result<core::CallTargetHypothesisPayload>{std::unexpected(
                              core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                "The ABI endpoint target reference is not a call-target"))};
                const auto caller_subject = core::decode_function_body_subject(caller_record->identity.subject);
                const auto caller_body =
                    core::decode_function_body_hypothesis_payload(caller_record->identity.payload_key);
                const auto caller_graph =
                    core::decode_function_data_flow_graph_payload(caller_graph_record->identity.payload_key);
                const auto callee_subject = core::decode_function_body_subject(callee_record->identity.subject);
                const auto callee_body =
                    core::decode_function_body_hypothesis_payload(callee_record->identity.payload_key);
                const auto callee_graph =
                    core::decode_function_data_flow_graph_payload(callee_graph_record->identity.payload_key);
                const auto has_body_owner = [](const core::HypothesisRecord& graph, const core::HypothesisId& body_id) {
                    return std::ranges::find(graph.identity.required_references, body_id) !=
                           graph.identity.required_references.end();
                };
                if (!target_payload || !caller_subject || !caller_body || !caller_graph || !callee_subject ||
                    !callee_body || !callee_graph || caller_record->identity.kind != "FunctionBodyHypothesis.v1" ||
                    caller_graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                    callee_record->identity.kind != "FunctionBodyHypothesis.v1" ||
                    callee_graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                    target_record->identity.scope != record->identity.scope ||
                    caller_record->identity.scope != record->identity.scope ||
                    caller_graph_record->identity.scope != record->identity.scope ||
                    callee_record->identity.scope != record->identity.scope ||
                    callee_graph_record->identity.scope != record->identity.scope ||
                    caller_graph_record->identity.subject != caller_record->identity.subject ||
                    callee_graph_record->identity.subject != callee_record->identity.subject ||
                    !has_body_owner(*caller_graph_record, payload->caller_body_id) ||
                    !has_body_owner(*callee_graph_record, payload->callee_body_id) ||
                    target_payload->caller_body_id != payload->caller_body_id ||
                    target_payload->caller_data_flow_id != payload->caller_data_flow_id ||
                    target_payload->target_body_id != payload->callee_body_id ||
                    caller_subject->resource_identity != callee_subject->resource_identity ||
                    target_payload->target_entry != callee_subject->entry ||
                    callee_body->entry != callee_subject->entry) {
                    span.fail("ABI endpoint event owners do not form one scoped direct-call graph boundary");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI endpoint event must bind exact caller/callee bodies and DFGs selected by its target"));
                }
                if (const auto valid = core::validate_abi_call_endpoint_hypothesis_against_graphs(
                        *payload, target_record->id, *target_payload, caller_record->id, caller_graph_record->id,
                        *caller_body, *caller_graph, callee_record->id, callee_graph_record->id, *callee_body,
                        *callee_graph);
                    !valid) {
                    span.fail("ABI endpoint event does not match its exact caller and callee graph evidence");
                    return std::unexpected(valid.error());
                }
            }
            if (record->identity.kind == core::abi_call_return_endpoint_hypothesis_kind) {
                const auto payload =
                    core::decode_abi_call_return_endpoint_hypothesis_payload(record->identity.payload_key);
                if (!payload ||
                    record->identity.required_references !=
                        core::abi_call_return_endpoint_required_references(*payload) ||
                    record->identity.subject != core::abi_call_return_endpoint_subject(
                                                    payload->call_target_hypothesis_id, payload->candidate)) {
                    span.fail("ABI call-return hypothesis failed pre-append identity validation");
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::event_corrupt,
                                          "A return endpoint must carry its canonical target and return-use subject"));
                }

                /// Resolves one exact return-endpoint owner from this ordered batch or the pinned project view.
                /// @param id Mandatory target/body/graph hypothesis identity named by the endpoint payload.
                /// @return The owner record if it precedes the endpoint event or already exists in the pinned view.
                const auto resolve_return_owner =
                    [&](const core::HypothesisId& id) -> std::optional<core::HypothesisRecord> {
                    if (const auto found = prior_batch_hypotheses.find(id); found != prior_batch_hypotheses.end())
                        return found->second;
                    return existing_hypothesis_view->hypothesis(id);
                };
                const auto target_record = resolve_return_owner(payload->call_target_hypothesis_id);
                const auto caller_record = resolve_return_owner(payload->caller_body_id);
                const auto caller_graph_record = resolve_return_owner(payload->caller_data_flow_id);
                const auto callee_record = resolve_return_owner(payload->callee_body_id);
                const auto callee_graph_record = resolve_return_owner(payload->callee_data_flow_id);
                if (!target_record || !caller_record || !caller_graph_record || !callee_record ||
                    !callee_graph_record) {
                    span.fail("ABI call-return owners are missing or ordered after their endpoint event");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A return endpoint must follow its call-target relation, exact bodies, and DFGs"));
                }
                const auto target_payload =
                    target_record->identity.kind == core::call_target_hypothesis_kind
                        ? core::decode_call_target_hypothesis_payload(target_record->identity.payload_key)
                        : core::Result<core::CallTargetHypothesisPayload>{std::unexpected(
                              core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                "The return endpoint target owner is not a call-target relation"))};
                const auto caller_subject = core::decode_function_body_subject(caller_record->identity.subject);
                const auto caller_body =
                    core::decode_function_body_hypothesis_payload(caller_record->identity.payload_key);
                const auto caller_graph =
                    core::decode_function_data_flow_graph_payload(caller_graph_record->identity.payload_key);
                const auto callee_subject = core::decode_function_body_subject(callee_record->identity.subject);
                const auto callee_body =
                    core::decode_function_body_hypothesis_payload(callee_record->identity.payload_key);
                const auto callee_graph =
                    core::decode_function_data_flow_graph_payload(callee_graph_record->identity.payload_key);
                const auto has_body_owner = [](const core::HypothesisRecord& graph, const core::HypothesisId& body_id) {
                    return std::ranges::find(graph.identity.required_references, body_id) !=
                           graph.identity.required_references.end();
                };
                if (!target_payload || !caller_subject || !caller_body || !caller_graph || !callee_subject ||
                    !callee_body || !callee_graph || caller_record->identity.kind != "FunctionBodyHypothesis.v1" ||
                    caller_graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                    callee_record->identity.kind != "FunctionBodyHypothesis.v1" ||
                    callee_graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                    target_record->identity.scope != record->identity.scope ||
                    caller_record->identity.scope != record->identity.scope ||
                    caller_graph_record->identity.scope != record->identity.scope ||
                    callee_record->identity.scope != record->identity.scope ||
                    callee_graph_record->identity.scope != record->identity.scope ||
                    caller_graph_record->identity.subject != caller_record->identity.subject ||
                    callee_graph_record->identity.subject != callee_record->identity.subject ||
                    !has_body_owner(*caller_graph_record, payload->caller_body_id) ||
                    !has_body_owner(*callee_graph_record, payload->callee_body_id) ||
                    target_payload->caller_body_id != payload->caller_body_id ||
                    target_payload->caller_data_flow_id != payload->caller_data_flow_id ||
                    target_payload->target_body_id != payload->callee_body_id ||
                    caller_subject->resource_identity != callee_subject->resource_identity ||
                    target_payload->target_entry != callee_subject->entry ||
                    callee_body->entry != callee_subject->entry) {
                    span.fail("ABI call-return event owners do not form one scoped direct-call boundary");
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                             "A return endpoint must bind exact caller/callee bodies "
                                                             "and DFGs selected by its direct target"));
                }
                if (const auto valid = core::validate_abi_call_return_endpoint_hypothesis_against_graphs(
                        *payload, target_record->id, *target_payload, caller_record->id, caller_graph_record->id,
                        *caller_body, *caller_graph, callee_record->id, callee_graph_record->id, *callee_body,
                        *callee_graph);
                    !valid) {
                    span.fail("ABI call-return event does not match its exact CALL and RETURN graph evidence");
                    return std::unexpected(valid.error());
                }
            }
            // The reserved callsite context is an inference contract: reject it before durable append unless the exact
            // endpoint, target DFG, relation payload, and producer recipe all recompute identically.
            if (record->identity.kind == core::same_type_hypothesis_kind) {
                const auto relation = core::decode_same_type_hypothesis_record(*record, false);
                if (!relation) {
                    span.fail("SameType payload failed typed validation before event append");
                    return std::unexpected(relation.error());
                }
                const auto context = relation->payload.condition_context.value();
                if (context.starts_with(core::abi_call_endpoint_pointee_same_type_context_prefix)) {
                    const auto endpoint_id_text =
                        context.substr(core::abi_call_endpoint_pointee_same_type_context_prefix.size());
                    const core::HypothesisId endpoint_id{endpoint_id_text};
                    /// Resolves an exact owner from this ordered batch or the pinned snapshot.
                    /// @param id ABI endpoint or callee DFG named by the contextual SameType proposition.
                    /// @return The owner record only when it is already available before this proposition is applied.
                    const auto resolve_pointee_owner =
                        [&](const core::HypothesisId& id) -> std::optional<core::HypothesisRecord> {
                        if (const auto found = prior_batch_hypotheses.find(id); found != prior_batch_hypotheses.end())
                            return found->second;
                        return existing_hypothesis_view->hypothesis(id);
                    };
                    const auto endpoint_record = resolve_pointee_owner(endpoint_id);
                    if (endpoint_id.empty() || !endpoint_record ||
                        endpoint_record->identity.kind != core::abi_call_endpoint_hypothesis_kind) {
                        span.fail("Call-scoped SameType evidence has no exact ABI endpoint owner");
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "An ABI pointee SameType record must follow or reference its exact endpoint hypothesis"));
                    }
                    const auto endpoint =
                        core::decode_abi_call_endpoint_hypothesis_payload(endpoint_record->identity.payload_key);
                    if (!endpoint) {
                        span.fail("Call-scoped SameType endpoint owner failed typed decoding");
                        return std::unexpected(endpoint.error());
                    }
                    const auto callee_graph_record = resolve_pointee_owner(endpoint->callee_data_flow_id);
                    if (!callee_graph_record ||
                        callee_graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                        callee_graph_record->identity.scope != record->identity.scope ||
                        endpoint_record->identity.scope != record->identity.scope) {
                        span.fail("Call-scoped SameType evidence lacks its exact scoped callee graph");
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "An ABI pointee SameType record must use the endpoint's exact callee DFG and scope"));
                    }
                    const auto callee_graph =
                        core::decode_function_data_flow_graph_payload(callee_graph_record->identity.payload_key);
                    if (!callee_graph) {
                        span.fail("Call-scoped SameType callee graph failed typed decoding");
                        return std::unexpected(callee_graph.error());
                    }
                    const auto expected = core::derive_abi_call_endpoint_pointee_same_type(
                        endpoint_id, *endpoint, *callee_graph, record->identity.scope);
                    if (!expected || !expected->has_value() ||
                        (**expected).hypothesis.canonical_key != record->canonical_key) {
                        span.fail("Call-scoped SameType does not rederive from its exact ABI and pointer-use evidence");
                        return std::unexpected(
                            expected ? core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                         "An ABI pointee SameType record is unsupported or differs "
                                                         "from its exact call-bound pointer-use derivation")
                                     : expected.error());
                    }
                    const auto existing_derivation = existing_hypothesis_view->derivation((**expected).derivation.id);
                    /// Finds the recomputed support recipe emitted in this same atomic publication batch.
                    /// @param candidate_event Event whose derivation identity and canonical contents are inspected.
                    /// @return True only when it is the exact recipe expected for the inferred SameType proposition.
                    const auto batch_derivation = std::ranges::find_if(events, [&](const auto& candidate_event) {
                        const auto* derivation = std::get_if<core::DerivationRecord>(&candidate_event);
                        return derivation != nullptr && derivation->id == (**expected).derivation.id;
                    });
                    if ((existing_derivation && *existing_derivation != (**expected).derivation) ||
                        (!existing_derivation && batch_derivation == events.end())) {
                        span.fail("Call-scoped SameType lacks its exact recomputable support recipe");
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "An ABI pointee SameType record must be committed with its endpoint-and-DFG proof recipe"));
                    }
                }
            }
            if (record->identity.kind == core::struct_field_hypothesis_kind) {
                const auto canonical = core::HypothesisRecord::create(record->identity);
                const auto payload = core::decode_struct_field_hypothesis_payload(record->identity.payload_key);
                const auto typed_record = core::validate_struct_field_hypothesis_record(*record);
                if (canonical.id != record->id || canonical.canonical_key != record->canonical_key || !payload ||
                    !typed_record) {
                    span.fail("StructField proposition failed canonical or typed validation before event append");
                    return std::unexpected(
                        !payload        ? payload.error()
                        : !typed_record ? typed_record.error()
                                        : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                            "A StructField record ID or canonical key is invalid"));
                }
                const auto context = payload->condition_context.value();
                if (context.starts_with(core::abi_call_endpoint_pointee_same_type_context_prefix)) {
                    const core::HypothesisId endpoint_id{
                        context.substr(core::abi_call_endpoint_pointee_same_type_context_prefix.size())};
                    /// Resolves a field inference owner only from the pinned revision or an earlier batch record.
                    /// @param id Exact endpoint or callee DFG identity named by the candidate context.
                    /// @return Owner record when it is available before this proposition is appended.
                    const auto resolve_struct_field_owner =
                        [&](const core::HypothesisId& id) -> std::optional<core::HypothesisRecord> {
                        if (const auto found = prior_batch_hypotheses.find(id); found != prior_batch_hypotheses.end())
                            return found->second;
                        return existing_hypothesis_view->hypothesis(id);
                    };
                    const auto endpoint_record = resolve_struct_field_owner(endpoint_id);
                    if (endpoint_id.empty() || !endpoint_record ||
                        endpoint_record->identity.kind != core::abi_call_endpoint_hypothesis_kind ||
                        endpoint_record->identity.scope != record->identity.scope) {
                        span.fail("Call-scoped StructField has no exact scoped endpoint before append");
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "An ABI-derived field proposition must follow its exact scoped call endpoint"));
                    }
                    const auto endpoint =
                        core::decode_abi_call_endpoint_hypothesis_payload(endpoint_record->identity.payload_key);
                    const auto graph_record =
                        endpoint ? resolve_struct_field_owner(endpoint->callee_data_flow_id) : std::nullopt;
                    if (!endpoint || !graph_record ||
                        graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                        graph_record->identity.scope != record->identity.scope) {
                        span.fail("Call-scoped StructField has no exact scoped callee DFG before append");
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "An ABI-derived field proposition must use its endpoint's exact scoped callee DFG"));
                    }
                    const auto graph =
                        core::decode_function_data_flow_graph_payload(graph_record->identity.payload_key);
                    if (!graph) {
                        span.fail("Call-scoped StructField callee DFG failed typed decoding");
                        return std::unexpected(graph.error());
                    }
                    if (const auto reproduced = core::validate_abi_call_endpoint_struct_field_hypothesis_against_graph(
                            *record, endpoint_id, *endpoint, *graph, record->identity.scope);
                        !reproduced) {
                        span.fail("StructField proposition differs from exact endpoint access evidence");
                        return std::unexpected(reproduced.error());
                    }
                    const auto inferred = core::derive_abi_call_endpoint_struct_fields(endpoint_id, *endpoint, *graph,
                                                                                       record->identity.scope);
                    if (!inferred || !inferred->evidence_complete || inferred->budget_exceeded) {
                        span.fail("StructField proposition has incomplete evidence and cannot carry a durable recipe");
                        return std::unexpected(
                            inferred ? core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                         "Incomplete endpoint evidence cannot support durable fields")
                                     : inferred.error());
                    }
                    const auto expected_candidate =
                        std::ranges::find(inferred->candidates, record->id,
                                          [](const auto& candidate) { return candidate.hypothesis.id; });
                    if (expected_candidate == inferred->candidates.end()) {
                        span.fail("Call-scoped StructField is absent from its exact access derivation");
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "A call-scoped field proposition must match an exact endpoint memory access"));
                    }
                    for (const auto& expected_recipe : expected_candidate->derivations) {
                        const auto existing_recipe = existing_hypothesis_view->derivation(expected_recipe.id);
                        /// Finds an access recipe emitted in this same ordered publication batch.
                        /// @param candidate_event Event to compare against the exact deterministic recipe.
                        /// @return Iterator to a recipe with the expected stable ID, or batch end when absent.
                        const auto batch_recipe = std::ranges::find_if(events, [&](const auto& candidate_event) {
                            const auto* derivation = std::get_if<core::DerivationRecord>(&candidate_event);
                            return derivation != nullptr && derivation->id == expected_recipe.id;
                        });
                        if ((existing_recipe && *existing_recipe != expected_recipe) ||
                            (!existing_recipe && batch_recipe == events.end()) ||
                            (batch_recipe != events.end() &&
                             *std::get_if<core::DerivationRecord>(&*batch_recipe) != expected_recipe)) {
                            span.fail("Call-scoped StructField lacks its exact recomputable access recipe");
                            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                                     "An ABI-derived field proposition must be "
                                                                     "committed with its exact access-site recipes"));
                        }
                    }
                }
            }
            prior_batch_hypotheses.insert_or_assign(record->id, *record);
        }

        const auto correlation = core::CorrelationId{core::make_identifier("hypothesis", next_operation_++)};
        std::vector<core::events::EventDraft> drafts;
        drafts.reserve(events.size());
        for (const auto& event : events) {
            auto draft = std::visit(
                [&](const auto& value) -> core::Result<core::events::EventDraft> {
                    using EventType = std::remove_cvref_t<decltype(value)>;
                    if constexpr (std::is_same_v<EventType, core::HypothesisRecord>)
                        return core::events::hypothesis_recorded(config_.id, value, correlation);
                    else if constexpr (std::is_same_v<EventType, core::DerivationRecord>)
                        return core::events::derivation_recorded(config_.id, value, correlation);
                    else if constexpr (std::is_same_v<EventType, core::events::HypothesisSupportActivation>)
                        return core::events::support_activated(config_.id, value.derivation_id, value.activation_id,
                                                               correlation);
                    else
                        return core::events::support_withdrawn(config_.id, value.activation_id, correlation);
                },
                event);
            // Validate every immutable payload before entering the event store so one malformed item cannot
            // accidentally commit the valid prefix of a caller's batch.
            if (!draft) {
                span.fail("Hypothesis event validation failed");
                return std::unexpected(draft.error());
            }
            drafts.push_back(std::move(*draft));
        }

        auto committed = commit(drafts, expected);
        if (!committed) {
            span.fail("Hypothesis event batch commit failed");
            return std::unexpected(committed.error());
        }
        span.result("ok");
        return committed->committed_revision;
    }

    /// Persists a complete candidate decompilation's High CFG and DFG as exact-owner hypotheses.
    /// @param candidate_id Supported function-body candidate that owns the graph-local node IDs.
    /// @param decompilation Completed native result carrying that exact candidate identity.
    /// @param expected Expected project revision for the atomic graph/support publication.
    /// @return Graph IDs, extracted condition IDs, their shared export fingerprint, and committed revision.
    [[nodiscard]] core::Result<FunctionGraphPublication>
    publish_candidate_graph_hypotheses(const core::HypothesisId& candidate_id, const core::Decompilation& decompilation,
                                       std::optional<core::Revision> expected = std::nullopt) {
        telemetry::Span span{"project.hypothesis.graph_publish", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        const auto publication_lock_started = std::chrono::steady_clock::now();
        const std::scoped_lock publication_lock{graph_hypothesis_publication_mutex_};
        span.attribute("recode.hypothesis.graph_publish.lock_wait_ms",
                       static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                     std::chrono::steady_clock::now() - publication_lock_started)
                                                     .count()));
        const auto view = projection_->hypothesis_query();
        if (expected && *expected != view->revision()) {
            span.attribute("recode.project.expected_revision", static_cast<std::int64_t>(expected->value));
            span.attribute("recode.project.current_revision", static_cast<std::int64_t>(view->revision().value));
            span.fail("Candidate graph publication revision is stale");
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Candidate graph publication used a stale project revision",
                                                     "Refresh the project snapshot and retry graph publication."));
        }
        const auto eligible_values = view->eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        const auto candidate = view->hypothesis(candidate_id);
        if (!candidate || candidate->identity.kind != "FunctionBodyHypothesis.v1" || !eligible.contains(candidate_id) ||
            !decompilation.body_hypothesis || *decompilation.body_hypothesis != candidate_id) {
            span.fail("Candidate graph owner is missing, unsupported, or inconsistent");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "The decompilation does not belong to a currently supported function-body candidate",
                "Decompile an eligible candidate and publish the graph using the same candidate ID."));
        }

        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto subject = core::decode_function_body_subject(candidate->identity.subject);
        if (!subject || subject->resource_identity != artifact_key) {
            span.fail("Graph owner belongs to a different project resource");
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_mismatch,
                                  "The graph candidate does not belong to the project's active primary artifact"));
        }

        // The current exporter exposes architecture and compiler-spec identity, but not native binary build IDs;
        // those known configuration inputs enter the export fingerprint and the missing build IDs remain explicit.
        std::string producer_fingerprint{"recode-native-high-pcode.v1"};
        if (architecture_) {
            producer_fingerprint += "|language=" + architecture_->language_id;
            producer_fingerprint += "|architecture=" + architecture_->architecture_id;
            producer_fingerprint += "|compiler_spec=" + architecture_->compiler_spec_id;
            producer_fingerprint += "|pointer_size=" + std::to_string(architecture_->pointer_size);
            producer_fingerprint += architecture_->big_endian ? "|endian=big" : "|endian=little";
        } else {
            producer_fingerprint += "|architecture=" + config_.primary_artifact.architecture_hint;
        }
        std::vector<core::AddressSpaceDescriptor> address_spaces;
        if (architecture_)
            address_spaces = architecture_->spaces;
        std::vector<core::AbiCallingConventionProfile> convention_profiles;
        if (architecture_ && decoder_ && architecture_->language_id == "x86:LE:64:default" &&
            architecture_->compiler_spec_id == "windows" && architecture_->pointer_size == 8U &&
            !architecture_->big_endian) {
            // The versioned Microsoft x64 mapping is emitted only when the active SLA resolves every named alias;
            // unresolved names leave graph publication useful as raw storage evidence without guessed positions.
            /// @param name Exact x86-64 register symbol requested from the active SLA.
            /// @return Canonical byte storage when the active language declares this register.
            const auto profile = core::make_microsoft_x64_abi_profile(
                [this](std::string_view name) { return decoder_->register_storage(name); });
            if (!profile) {
                span.fail("The active Sleigh language returned invalid ABI register storage");
                return std::unexpected(profile.error());
            }
            if (profile->has_value()) {
                convention_profiles.push_back(std::move(**profile));
                producer_fingerprint += "|abi_profile=" + convention_profiles.back().id;
            }
        }
        if (decoder_) {
            std::set<std::tuple<std::string, std::uint64_t, std::uint32_t>> checked_register_storage;
            // PE metadata may omit processor storage spaces, so classify only exact raw operands that the active
            // Sleigh translator resolves back to a named register before asking the core may-origin solver to use it.
            /// @param storage Raw provider range whose exact name resolution can justify register-space membership.
            /// @return No value; the descriptor vector is extended only for exact named-register ranges.
            const auto include_if_register = [&](const core::StorageLocation& storage) {
                if (storage.space.empty() || storage.size == 0U ||
                    !checked_register_storage.emplace(storage.space.name(), storage.offset, storage.size).second ||
                    decoder_->register_name(storage.space.name(), storage.offset, storage.size).empty())
                    return;
                const auto already_registered = std::ranges::any_of(address_spaces, [&](const auto& descriptor) {
                    return descriptor.id == storage.space && descriptor.kind == core::AddressSpaceKind::reg;
                });
                if (already_registered)
                    return;
                const auto pointer_size = architecture_ ? architecture_->pointer_size : 8U;
                const auto big_endian = architecture_ && architecture_->big_endian;
                address_spaces.push_back(core::AddressSpaceDescriptor{storage.space, core::AddressSpaceKind::reg, 64U,
                                                                      1U, pointer_size, big_endian, false, false});
            };
            for (const auto& instruction : decompilation.raw_instructions)
                for (const auto& operation : instruction.pcode.operations) {
                    for (const auto& input : operation.inputs)
                        include_if_register(input);
                    if (operation.output)
                        include_if_register(*operation.output);
                }
        }
        auto graph_records = core::create_function_graph_hypothesis_records(
            *candidate, decompilation, producer_fingerprint, address_spaces, convention_profiles);
        if (!graph_records) {
            span.fail("Native graph payload validation failed");
            return std::unexpected(graph_records.error());
        }
        span.attribute("recode.hypothesis.abi_register_input_count",
                       static_cast<std::int64_t>(graph_records->abi_register_input_count));
        span.attribute("recode.hypothesis.abi_register_space_count",
                       static_cast<std::int64_t>(graph_records->abi_register_space_count));
        span.attribute("recode.hypothesis.abi_register_body_complete",
                       graph_records->abi_register_body_instructions_complete);
        span.attribute("recode.hypothesis.abi_register_analysis_budget_exceeded",
                       graph_records->abi_register_analysis_budget_exceeded);
        span.attribute("recode.hypothesis.abi_convention_profile_count",
                       static_cast<std::int64_t>(graph_records->abi_convention_profile_count));
        span.attribute("recode.hypothesis.abi_register_slot_observation_count",
                       static_cast<std::int64_t>(graph_records->abi_register_slot_observation_count));
        span.attribute("recode.hypothesis.abi_convention_mapping_budget_exceeded",
                       graph_records->abi_convention_mapping_budget_exceeded);
        span.attribute("recode.hypothesis.abi_high_value_candidate_count",
                       static_cast<std::int64_t>(graph_records->abi_high_value_candidate_count));
        span.attribute("recode.hypothesis.abi_high_value_unmatched_slot_count",
                       static_cast<std::int64_t>(graph_records->abi_high_value_unmatched_slot_observation_count));
        span.attribute("recode.hypothesis.abi_high_value_binding_budget_exceeded",
                       graph_records->abi_high_value_binding_budget_exceeded);
        span.attribute("recode.hypothesis.abi_high_call_target_candidate_count",
                       static_cast<std::int64_t>(graph_records->abi_high_call_target_candidate_count));
        span.attribute("recode.hypothesis.abi_high_call_target_unmatched_raw_call_count",
                       static_cast<std::int64_t>(graph_records->abi_high_call_target_unmatched_raw_call_count));
        span.attribute("recode.hypothesis.abi_high_call_target_binding_budget_exceeded",
                       graph_records->abi_high_call_target_binding_budget_exceeded);

        const auto high_cfg_id = graph_records->high_cfg.id;
        const auto data_flow_id = graph_records->data_flow.id;
        const auto cfg_payload =
            core::decode_high_control_flow_graph_payload(graph_records->high_cfg.identity.payload_key);
        const auto data_flow_payload =
            core::decode_function_data_flow_graph_payload(graph_records->data_flow.identity.payload_key);
        const auto current_body_payload =
            core::decode_function_body_hypothesis_payload(candidate->identity.payload_key);
        if (!cfg_payload || !data_flow_payload || !current_body_payload) {
            span.fail("New graph payloads could not be decoded for condition extraction");
            return std::unexpected(!cfg_payload         ? cfg_payload.error()
                                   : !data_flow_payload ? data_flow_payload.error()
                                                        : current_body_payload.error());
        }
        const auto function_entry_field_inference =
            core::derive_function_entry_struct_fields(candidate_id, *current_body_payload, data_flow_id, *cfg_payload,
                                                      *data_flow_payload, candidate->identity.scope);
        if (!function_entry_field_inference) {
            span.fail("Function-entry struct field inference rejected its captured DFG");
            return std::unexpected(function_entry_field_inference.error());
        }
        span.attribute("recode.hypothesis.function_entry_struct_field_count",
                       static_cast<std::int64_t>(function_entry_field_inference->candidates.size()));
        span.attribute("recode.hypothesis.function_entry_struct_field_access_count",
                       static_cast<std::int64_t>(function_entry_field_inference->access_observation_count));

        // One condition record represents each distinct DFG value consumed by a captured native CBRANCH. Edge
        // polarity is deliberately retained in the CFG and is not guessed into this source-value expression.
        std::set<std::uint32_t> branch_condition_values;
        for (const auto& edge : cfg_payload->edges)
            if (edge.condition_state == core::DecompilationHighControlFlowConditionState::cbranch &&
                edge.branch_condition_value)
                branch_condition_values.insert(*edge.branch_condition_value);
        std::vector<core::HypothesisRecord> condition_records;
        condition_records.reserve(branch_condition_values.size());
        std::map<std::uint32_t, core::ConditionExpressionExtraction> condition_extractions;
        std::map<std::uint32_t, core::HypothesisId> condition_ids_by_value;
        std::size_t exact_conditions{};
        std::size_t widened_conditions{};
        std::size_t unknown_conditions{};
        const core::ConditionContextRef condition_context{"intra-function:" + data_flow_id.value()};
        for (const auto condition_value : branch_condition_values) {
            auto extraction = core::extract_condition_expression(data_flow_id, *data_flow_payload, condition_value,
                                                                 condition_context);
            if (!extraction) {
                span.fail("Native branch condition could not be represented within bounded extraction rules");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A captured CBRANCH condition could not be converted to a durable expression summary"));
            }
            if (extraction->summary.precision == core::GuardPrecision::exact)
                ++exact_conditions;
            else if (extraction->summary.precision == core::GuardPrecision::necessary_overapproximation)
                ++widened_conditions;
            else
                ++unknown_conditions;
            const auto payload = core::encode_condition_expression_extraction(*extraction);
            if (!payload) {
                span.fail("Native branch condition failed canonical payload encoding");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "A captured CBRANCH condition failed durable expression payload validation"));
            }
            auto record = core::HypothesisRecord::create(
                core::HypothesisIdentity{std::string{core::condition_expression_hypothesis_kind},
                                         graph_records->data_flow.identity.subject,
                                         *payload,
                                         graph_records->data_flow.identity.scope,
                                         {data_flow_id}});
            condition_ids_by_value.emplace(condition_value, record.id);
            condition_extractions.emplace(condition_value, std::move(*extraction));
            condition_records.push_back(std::move(record));
        }
        span.attribute("recode.hypothesis.condition_expression_count",
                       static_cast<std::int64_t>(condition_records.size()));
        span.attribute("recode.hypothesis.condition_expression_exact_count",
                       static_cast<std::int64_t>(exact_conditions));
        span.attribute("recode.hypothesis.condition_expression_widened_count",
                       static_cast<std::int64_t>(widened_conditions));
        span.attribute("recode.hypothesis.condition_expression_unknown_count",
                       static_cast<std::int64_t>(unknown_conditions));

        // Each edge stores only its normalized root and references the one shared source-condition DAG. This keeps
        // parallel branch records independently addressable without multiplying large expression payloads.
        std::vector<core::HypothesisRecord> edge_guard_records;
        edge_guard_records.reserve(cfg_payload->edges.size());
        std::size_t exact_edge_guards{};
        std::size_t widened_edge_guards{};
        std::size_t unknown_edge_guards{};
        for (const auto& edge : cfg_payload->edges) {
            const auto source_condition = edge.branch_condition_value
                                              ? condition_extractions.find(*edge.branch_condition_value)
                                              : condition_extractions.end();
            const auto* source = source_condition == condition_extractions.end() ? nullptr : &source_condition->second;
            auto normalized = core::derive_condition_edge_guard(edge, source, condition_context);
            if (!normalized) {
                span.fail("Native CFG edge guard could not be normalized within bounded expression rules");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "A captured CFG edge could not be converted to a durable guard summary"));
            }
            if (normalized->summary.precision == core::GuardPrecision::exact)
                ++exact_edge_guards;
            else if (normalized->summary.precision == core::GuardPrecision::necessary_overapproximation)
                ++widened_edge_guards;
            else
                ++unknown_edge_guards;
            std::optional<core::HypothesisId> source_condition_id;
            std::vector<core::HypothesisId> references{high_cfg_id, data_flow_id};
            if (edge.branch_condition_value) {
                const auto source_id = condition_ids_by_value.find(*edge.branch_condition_value);
                if (source_id != condition_ids_by_value.end()) {
                    source_condition_id = source_id->second;
                    references.push_back(*source_condition_id);
                }
            }
            const core::ConditionEdgeGuardHypothesisPayload guard_payload{
                high_cfg_id, data_flow_id, source_condition_id, edge, normalized->summary};
            const auto payload = core::encode_condition_edge_guard_payload(guard_payload);
            if (!payload) {
                span.fail("Normalized CFG edge guard failed canonical payload encoding");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "A captured CFG edge guard failed durable owner or precision validation"));
            }
            edge_guard_records.push_back(core::HypothesisRecord::create(core::HypothesisIdentity{
                std::string{core::condition_edge_guard_hypothesis_kind}, graph_records->data_flow.identity.subject,
                *payload, graph_records->data_flow.identity.scope, std::move(references)}));
        }
        span.attribute("recode.hypothesis.condition_edge_guard_count",
                       static_cast<std::int64_t>(edge_guard_records.size()));
        span.attribute("recode.hypothesis.condition_edge_guard_exact_count",
                       static_cast<std::int64_t>(exact_edge_guards));
        span.attribute("recode.hypothesis.condition_edge_guard_widened_count",
                       static_cast<std::int64_t>(widened_edge_guards));
        span.attribute("recode.hypothesis.condition_edge_guard_unknown_count",
                       static_cast<std::int64_t>(unknown_edge_guards));

        const auto high_cfg_derivation = core::DerivationRecord::create(
            high_cfg_id, "native-high-cfg-export.v1:" + graph_records->export_fingerprint, {candidate_id},
            candidate->identity.scope);
        const auto data_flow_derivation = core::DerivationRecord::create(
            data_flow_id, "native-high-dfg-export.v1:" + graph_records->export_fingerprint, {candidate_id, high_cfg_id},
            candidate->identity.scope);

        // Repeated decompilation of an unchanged candidate/export reuses the existing exact graph pair and support.
        const auto existing_high_cfg = view->hypothesis(high_cfg_id);
        const auto existing_data_flow = view->hypothesis(data_flow_id);
        if ((existing_high_cfg && existing_high_cfg->canonical_key != graph_records->high_cfg.canonical_key) ||
            (existing_data_flow && existing_data_flow->canonical_key != graph_records->data_flow.canonical_key)) {
            span.fail("Stable graph identity collided with different payload bytes");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "A stable graph hypothesis ID is already attached to different canonical graph content"));
        }
        const auto existing_high_cfg_derivation = view->derivation(high_cfg_derivation.id);
        const auto existing_data_flow_derivation = view->derivation(data_flow_derivation.id);
        if ((existing_high_cfg_derivation && *existing_high_cfg_derivation != high_cfg_derivation) ||
            (existing_data_flow_derivation && *existing_data_flow_derivation != data_flow_derivation)) {
            span.fail("Stable graph derivation identity collided with different recipe content");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "A stable graph support ID is already attached to different producer or premise content"));
        }
        struct ConditionSupport final {
            /// Immutable branch-condition record being deduplicated against the pinned project snapshot.
            core::HypothesisRecord record;
            /// Sufficient producer recipe activated together with the condition record.
            core::DerivationRecord derivation;
            /// Existing immutable record, when the same exact export was published before.
            std::optional<core::HypothesisRecord> existing_record;
            /// Existing support recipe, when the same exact export was published before.
            std::optional<core::DerivationRecord> existing_derivation;
        };
        std::vector<ConditionSupport> condition_supports;
        condition_supports.reserve(condition_records.size());
        std::vector<core::HypothesisId> condition_ids;
        condition_ids.reserve(condition_records.size());
        for (auto& record : condition_records) {
            const auto extraction = core::decode_condition_expression_extraction(record.identity.payload_key);
            if (!extraction) {
                span.fail("Generated condition payload changed before event construction");
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "A generated branch-condition payload failed verification"));
            }
            const auto derivation = core::DerivationRecord::create(
                record.id,
                "native-condition-expression.v1:" + graph_records->export_fingerprint + ":" +
                    std::to_string(extraction->condition_value) + ":" + extraction->summary.context.value(),
                {data_flow_id}, candidate->identity.scope);
            const auto existing_record = view->hypothesis(record.id);
            const auto existing_derivation = view->derivation(derivation.id);
            if ((existing_record && existing_record->canonical_key != record.canonical_key) ||
                (existing_derivation && *existing_derivation != derivation)) {
                span.fail("Stable condition identity collided with different payload or support content");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "A stable condition hypothesis ID or support ID is attached to different canonical content"));
            }
            condition_ids.push_back(record.id);
            condition_supports.push_back(
                ConditionSupport{std::move(record), derivation, existing_record, existing_derivation});
        }
        struct EdgeGuardSupport final {
            /// Exact edge guard proposition derived from the native CFG and source-condition record.
            core::HypothesisRecord record;
            /// Sufficient producer recipe activated with the immutable edge guard.
            core::DerivationRecord derivation;
            /// Existing immutable proposition, when this exact edge/export was already published.
            std::optional<core::HypothesisRecord> existing_record;
            /// Existing producer recipe, when this exact edge/export was already published.
            std::optional<core::DerivationRecord> existing_derivation;
        };
        std::vector<EdgeGuardSupport> edge_guard_supports;
        edge_guard_supports.reserve(edge_guard_records.size());
        std::vector<core::HypothesisId> edge_guard_ids;
        edge_guard_ids.reserve(edge_guard_records.size());
        for (auto& record : edge_guard_records) {
            const auto derivation = core::DerivationRecord::create(
                record.id,
                "native-condition-edge-guard.v1:" + graph_records->export_fingerprint + ":" + record.id.value(),
                record.identity.required_references, candidate->identity.scope);
            const auto existing_record = view->hypothesis(record.id);
            const auto existing_derivation = view->derivation(derivation.id);
            if ((existing_record && existing_record->canonical_key != record.canonical_key) ||
                (existing_derivation && *existing_derivation != derivation)) {
                span.fail("Stable edge-guard identity collided with different payload or support content");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "A stable edge-guard hypothesis or support ID is attached to different canonical content"));
            }
            edge_guard_ids.push_back(record.id);
            edge_guard_supports.push_back(
                EdgeGuardSupport{std::move(record), derivation, existing_record, existing_derivation});
        }

        // A direct target becomes a call-to-function relation only when raw P-Code and High operand zero agree on
        // the complete constant bytes and the project already knows an exact body candidate at that entry.
        struct CallTargetSupport final {
            /// Immutable caller-callsite-to-callee-body interpretation.
            core::HypothesisRecord record;
            /// Sufficient rule recipe requiring the exact caller graph and target body evidence.
            core::DerivationRecord derivation;
            /// Existing proposition when the same target interpretation was published earlier.
            std::optional<core::HypothesisRecord> existing_record;
            /// Existing sufficient recipe when this export already published the same relation.
            std::optional<core::DerivationRecord> existing_derivation;
        };
        std::vector<CallTargetSupport> call_target_supports;
        std::vector<core::HypothesisId> call_target_ids;
        std::set<core::HypothesisId> unique_call_target_ids;
        if (!data_flow_payload->abi_high_call_target_binding_budget_exceeded) {
            for (const auto& row : data_flow_payload->abi_high_call_target_candidates) {
                const auto target_entry = core::direct_call_target_entry(*data_flow_payload, row);
                if (!target_entry) {
                    span.fail("A validated raw-to-High call target failed direct-entry interpretation");
                    return std::unexpected(target_entry.error());
                }
                if (!*target_entry)
                    continue;

                const auto body_candidates = view->function_body_candidates_at(artifact_key, **target_entry);
                for (const auto& target_body_id : body_candidates) {
                    const auto target_body_record = view->hypothesis(target_body_id);
                    if (!target_body_record || target_body_record->identity.kind != "FunctionBodyHypothesis.v1")
                        continue;
                    const auto target_subject =
                        core::decode_function_body_subject(target_body_record->identity.subject);
                    const auto target_body =
                        core::decode_function_body_hypothesis_payload(target_body_record->identity.payload_key);
                    // Interval lookup can also return a body that merely covers the address; a direct call resolves
                    // only to a candidate whose exact entry and resource match the constant target.
                    if (!target_subject || !target_body || target_subject->resource_identity != artifact_key ||
                        target_subject->entry != **target_entry || target_body->entry != **target_entry ||
                        target_body_record->identity.scope != candidate->identity.scope)
                        continue;

                    const auto& raw = data_flow_payload->raw_low_pcode[row.raw_call_observation_index];
                    const bool native_fspec_target =
                        row.evidence_kind == core::AbiHighCallTargetEvidenceKind::native_function_spec;
                    const auto target_storage_pieces =
                        native_fspec_target ? std::vector<core::StorageLocation>{raw.operation.inputs.front()}
                                            : row.matched_storage_pieces;
                    core::CallTargetHypothesisPayload payload{
                        candidate_id,
                        data_flow_id,
                        raw.instruction_address,
                        row.raw_call_observation_index,
                        row.high_operation_id,
                        row.high_target_value_id,
                        core::CallTargetKind::direct,
                        **target_entry,
                        target_body_id,
                        target_storage_pieces,
                        std::string{native_fspec_target ? core::direct_call_target_native_fspec_rule_version
                                                        : core::direct_call_target_rule_version}};
                    const auto record = core::create_call_target_hypothesis_record(payload, candidate->identity.scope);
                    if (!record) {
                        span.fail("A direct call-target candidate could not be encoded as a durable proposition");
                        return std::unexpected(record.error());
                    }
                    if (!unique_call_target_ids.insert(record->id).second)
                        continue;
                    const std::string recipe_key =
                        native_fspec_target
                            ? "native-no-prototype-fspec-call-target.v1:" + graph_records->export_fingerprint + ":" +
                                  std::to_string(row.high_operation_id) + ":" +
                                  std::to_string(row.high_target_value_id) + ":" + target_body_id.value()
                            : "native-direct-call-target.v1:" + graph_records->export_fingerprint + ":" +
                                  target_body_id.value();
                    const auto derivation = core::DerivationRecord::create(
                        record->id, recipe_key, {data_flow_id, target_body_id}, candidate->identity.scope);
                    const auto existing_record = view->hypothesis(record->id);
                    const auto existing_derivation = view->derivation(derivation.id);
                    if ((existing_record && existing_record->canonical_key != record->canonical_key) ||
                        (existing_derivation && *existing_derivation != derivation)) {
                        span.fail("Stable call-target identity collided with different evidence or support content");
                        return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                                 "A stable call-target hypothesis or support ID is "
                                                                 "attached to different canonical content"));
                    }
                    call_target_ids.push_back(record->id);
                    call_target_supports.push_back(
                        CallTargetSupport{*record, derivation, existing_record, existing_derivation});
                }
            }
        }
        std::ranges::sort(call_target_ids);
        span.attribute("recode.hypothesis.call_target_hypothesis_count",
                       static_cast<std::int64_t>(call_target_ids.size()));

        // Endpoint relations can use only callee graphs already present in the pinned revision; publishing a call
        // graph must not start a decompilation or turn a missing target graph into negative parameter evidence.
        struct CallEndpointSupport final {
            /// Immutable ABI-only association between exact caller and callee High uses.
            core::HypothesisRecord record;
            /// Sufficient recipe requiring both graph snapshots and the exact selected call-target alternative.
            core::DerivationRecord derivation;
            /// Existing proposition when this endpoint was already published from the same graph export.
            std::optional<core::HypothesisRecord> existing_record;
            /// Existing sufficient recipe when this endpoint was already supported by the same export.
            std::optional<core::DerivationRecord> existing_derivation;
        };
        std::vector<CallEndpointSupport> call_endpoint_supports;
        std::set<core::HypothesisId> unique_call_endpoint_ids;
        struct CallReturnEndpointSupport final {
            /// Immutable ABI-only association between one call result and a callee RETURN operand.
            core::HypothesisRecord record;
            /// Sufficient recipe requiring the exact call, caller/callee bodies, and both graph versions.
            core::DerivationRecord derivation;
            /// Existing proposition when the identical return binding was already published.
            std::optional<core::HypothesisRecord> existing_record;
            /// Existing proof recipe when the identical return graph pair was already supported.
            std::optional<core::DerivationRecord> existing_derivation;
        };
        std::vector<CallReturnEndpointSupport> call_return_endpoint_supports;
        std::set<core::HypothesisId> unique_call_return_endpoint_ids;
        struct CallEndpointPointeeTypeSupport final {
            /// SameType proposition inferred from one ABI endpoint and a callee-side pointer use.
            core::HypothesisRecord record;
            /// Recomputable proof requiring the exact endpoint and callee DFG.
            core::DerivationRecord derivation;
            /// Existing immutable equality when this exact callsite evidence was published earlier.
            std::optional<core::HypothesisRecord> existing_record;
            /// Existing producer recipe when this exact access witness was already active in project history.
            std::optional<core::DerivationRecord> existing_derivation;
        };
        std::vector<CallEndpointPointeeTypeSupport> call_endpoint_pointee_type_supports;
        std::set<core::HypothesisId> unique_call_endpoint_pointee_type_ids;
        struct CallEndpointStructFieldSupport final {
            /// Immutable field proposition derived from one exact ABI endpoint and callee DFG.
            core::HypothesisRecord record;
            /// Independent sufficient recipe for one endpoint-rooted memory access.
            core::DerivationRecord derivation;
            /// Existing immutable candidate, when another support already published it.
            std::optional<core::HypothesisRecord> existing_record;
            /// Existing proof recipe when this exact memory access was already published.
            std::optional<core::DerivationRecord> existing_derivation;
        };
        std::vector<CallEndpointStructFieldSupport> call_endpoint_struct_field_supports;
        std::set<core::HypothesisId> unique_call_endpoint_struct_field_ids;
        std::set<core::DerivationId> unique_call_endpoint_struct_field_recipe_ids;
        constexpr std::size_t maximum_endpoint_targets{1024U};
        constexpr std::size_t maximum_endpoint_dependency_items_per_target{256U};
        constexpr std::size_t maximum_endpoint_graph_pairs{256U};
        constexpr std::size_t maximum_endpoint_rows{100'000U};
        constexpr core::AbiCallEndpointBindingLimits endpoint_limits{250'000U, 10'000U};
        std::size_t endpoint_targets{};
        std::size_t endpoint_graph_pairs{};
        std::size_t incomplete_endpoint_graph_pair_count{};
        std::size_t incomplete_call_return_graph_pair_count{};
        bool endpoint_budget_exceeded{};
        constexpr core::AbiCallReturnEndpointBindingLimits call_return_endpoint_limits{250'000U, 10'000U};
        const auto append_call_return_endpoint_supports =
            [&](const core::HypothesisRecord& target_record, const core::CallTargetHypothesisPayload& target_payload,
                const core::HypothesisId& caller_body_id, const core::FunctionBodyHypothesisPayload& caller_body,
                const core::HypothesisId& caller_graph_id, const core::FunctionDataFlowGraphPayload& caller_graph,
                const core::HypothesisId& callee_body_id, const core::FunctionBodyHypothesisPayload& callee_body,
                const core::HypothesisId& callee_graph_id,
                const core::FunctionDataFlowGraphPayload& callee_graph) -> core::Result<void> {
            const auto returns = core::derive_abi_call_return_endpoint_bindings(
                target_payload, caller_body_id, caller_body, caller_graph, callee_body_id, callee_body, callee_graph,
                call_return_endpoint_limits);
            if (!returns) {
                span.fail("Exact caller/callee graph pair failed ABI return endpoint matching");
                return std::unexpected(returns.error());
            }
            if (returns->budget_exceeded) {
                endpoint_budget_exceeded = true;
                return {};
            }
            if (!returns->evidence_complete) {
                ++incomplete_call_return_graph_pair_count;
                return {};
            }
            for (const auto& binding : returns->candidates) {
                core::AbiCallReturnEndpointBindingHypothesisPayload payload{
                    target_record.id,
                    caller_body_id,
                    caller_graph_id,
                    callee_body_id,
                    callee_graph_id,
                    binding,
                    std::string{core::abi_call_return_endpoint_rule_version}};
                const auto record =
                    core::create_abi_call_return_endpoint_hypothesis_record(payload, candidate->identity.scope);
                if (!record) {
                    span.fail("A bounded ABI return endpoint failed canonical encoding");
                    return std::unexpected(record.error());
                }
                if (!unique_call_return_endpoint_ids.insert(record->id).second)
                    continue;
                if (call_endpoint_supports.size() + call_return_endpoint_supports.size() >= maximum_endpoint_rows) {
                    endpoint_budget_exceeded = true;
                    break;
                }
                const auto derivation = core::DerivationRecord::create(
                    record->id,
                    "native-abi-call-return-endpoint.v1:" + caller_graph.export_fingerprint + ":" +
                        callee_graph.export_fingerprint + ":" + target_record.id.value(),
                    core::abi_call_return_endpoint_required_references(payload), candidate->identity.scope);
                const auto existing_record = view->hypothesis(record->id);
                const auto existing_derivation = view->derivation(derivation.id);
                if ((existing_record && existing_record->canonical_key != record->canonical_key) ||
                    (existing_derivation && *existing_derivation != derivation)) {
                    span.fail("Stable ABI return endpoint identity collided with different graph evidence");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "A return endpoint hypothesis or recipe ID is attached to different content"));
                }
                call_return_endpoint_supports.push_back(
                    CallReturnEndpointSupport{*record, derivation, existing_record, existing_derivation});
            }
            return {};
        };
        /// Adds a call-scoped pointee equality only when exact ABI bytes and a callee address use justify it.
        /// @param endpoint_record Newly validated immutable ABI boundary proposition.
        /// @param endpoint_payload Exact caller/callee use identities decoded while deriving that proposition.
        /// @param callee_graph Retained target graph whose address operations can independently justify pointer use.
        /// @return Success when there is no qualifying pointer use or the recipe is stored, otherwise a validation
        /// diagnostic; a row-budget failure marks the enclosing batch for all-or-nothing suppression.
        const auto append_call_endpoint_pointee_type_support =
            [&](const core::HypothesisRecord& endpoint_record,
                const core::AbiCallEndpointBindingHypothesisPayload& endpoint_payload,
                const core::FunctionDataFlowGraphPayload& callee_graph) -> core::Result<void> {
            const auto inferred = core::derive_abi_call_endpoint_pointee_same_type(
                endpoint_record.id, endpoint_payload, callee_graph, candidate->identity.scope);
            if (!inferred) {
                span.fail("ABI endpoint pointee interpretation failed its bounded evidence check");
                return std::unexpected(inferred.error());
            }
            // ABI byte compatibility alone is deliberately inconclusive; no relation is emitted without a pointer use.
            if (!inferred->has_value())
                return {};
            const auto& type_support = **inferred;
            if (!unique_call_endpoint_pointee_type_ids.insert(type_support.hypothesis.id).second)
                return {};
            // This publication-wide cap is shared with the other endpoint relations so partial semantic batches never
            // escape when one unusually large caller/callee join exceeds the configured work bound.
            if (call_endpoint_supports.size() + call_return_endpoint_supports.size() +
                    call_endpoint_pointee_type_supports.size() >=
                maximum_endpoint_rows) {
                endpoint_budget_exceeded = true;
                return {};
            }
            const auto existing_record = view->hypothesis(type_support.hypothesis.id);
            const auto existing_derivation = view->derivation(type_support.derivation.id);
            if ((existing_record && existing_record->canonical_key != type_support.hypothesis.canonical_key) ||
                (existing_derivation && *existing_derivation != type_support.derivation)) {
                span.fail("Stable ABI pointee SameType identity collided with different evidence or support");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "An ABI pointee SameType identity or producer recipe is attached to different content"));
            }
            call_endpoint_pointee_type_supports.push_back(CallEndpointPointeeTypeSupport{
                type_support.hypothesis, type_support.derivation, existing_record, existing_derivation});
            return {};
        };
        /// Adds exact fixed-offset field hypotheses only after the same endpoint also supports a pointee relation.
        /// @param endpoint_record Newly validated immutable ABI boundary proposition.
        /// @param endpoint_payload Exact caller/callee use identities decoded while deriving that proposition.
        /// @param callee_graph Retained target graph carrying the candidate memory accesses.
        /// @return Success after staging every field and separate access recipe, or a validation/budget diagnostic.
        const auto append_call_endpoint_struct_field_supports =
            [&](const core::HypothesisRecord& endpoint_record,
                const core::AbiCallEndpointBindingHypothesisPayload& endpoint_payload,
                const core::FunctionDataFlowGraphPayload& callee_graph) -> core::Result<void> {
            const auto inferred = core::derive_abi_call_endpoint_struct_fields(
                endpoint_record.id, endpoint_payload, callee_graph, candidate->identity.scope, 4096U);
            if (!inferred) {
                span.fail("ABI endpoint field inference failed its bounded graph-evidence check");
                return std::unexpected(inferred.error());
            }
            if (!inferred->evidence_complete) {
                ++incomplete_endpoint_graph_pair_count;
                return {};
            }
            if (inferred->budget_exceeded) {
                endpoint_budget_exceeded = true;
                return {};
            }
            for (const auto& field : inferred->candidates) {
                for (const auto& derivation : field.derivations) {
                    if (!unique_call_endpoint_struct_field_recipe_ids.insert(derivation.id).second)
                        continue;
                    const auto pending_support_count =
                        call_endpoint_supports.size() + call_return_endpoint_supports.size() +
                        call_endpoint_pointee_type_supports.size() + call_endpoint_struct_field_supports.size();
                    if (pending_support_count >= maximum_endpoint_rows) {
                        endpoint_budget_exceeded = true;
                        return {};
                    }
                    const auto existing_record = view->hypothesis(field.hypothesis.id);
                    const auto existing_derivation = view->derivation(derivation.id);
                    if ((existing_record && existing_record->canonical_key != field.hypothesis.canonical_key) ||
                        (existing_derivation && *existing_derivation != derivation)) {
                        span.fail("Stable ABI field hypothesis or recipe collided with different graph evidence");
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::conflict,
                            "An ABI-derived field candidate or support recipe ID is attached to different content"));
                    }
                    unique_call_endpoint_struct_field_ids.insert(field.hypothesis.id);
                    call_endpoint_struct_field_supports.push_back(CallEndpointStructFieldSupport{
                        field.hypothesis, derivation, existing_record, existing_derivation});
                }
            }
            return {};
        };
        for (const auto& target_support : call_target_supports) {
            if (++endpoint_targets > maximum_endpoint_targets) {
                endpoint_budget_exceeded = true;
                break;
            }
            const auto target_payload =
                core::decode_call_target_hypothesis_payload(target_support.record.identity.payload_key);
            if (!target_payload) {
                span.fail("A just-created direct-call relation failed endpoint matching decode");
                return std::unexpected(target_payload.error());
            }
            const auto callee_body_record = view->hypothesis(target_payload->target_body_id);
            if (!callee_body_record || callee_body_record->identity.kind != "FunctionBodyHypothesis.v1" ||
                callee_body_record->identity.scope != candidate->identity.scope) {
                span.fail("Resolved call target has no exact scoped body candidate in the pinned graph view");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "An ABI endpoint relation requires the exact callee body named by its direct-call target"));
            }
            const auto callee_body_payload =
                core::decode_function_body_hypothesis_payload(callee_body_record->identity.payload_key);
            if (!callee_body_payload) {
                span.fail("Callee body candidate could not be decoded for ABI endpoint matching");
                return std::unexpected(callee_body_payload.error());
            }
            std::size_t dependency_offset{};
            bool has_callee_graph{};
            constexpr std::size_t dependency_page_size{64U};
            while (true) {
                const auto owned = view->hypothesis_dependencies(target_payload->target_body_id,
                                                                 core::HypothesisDependencyMode::ownership,
                                                                 dependency_offset, dependency_page_size);
                if (!owned) {
                    span.fail("Target-body graph dependencies could not be paged for endpoint matching");
                    return std::unexpected(owned.error());
                }
                for (const auto& item : owned->items) {
                    const auto* child = std::get_if<core::OwnedHypothesisDependency>(&item);
                    if (child == nullptr)
                        continue;
                    const auto callee_graph_record = view->hypothesis(child->child_id);
                    if (!callee_graph_record ||
                        callee_graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                        callee_graph_record->identity.scope != candidate->identity.scope ||
                        callee_graph_record->identity.subject != callee_body_record->identity.subject ||
                        std::ranges::find(callee_graph_record->identity.required_references,
                                          target_payload->target_body_id) ==
                            callee_graph_record->identity.required_references.end())
                        continue;
                    has_callee_graph = true;
                    if (++endpoint_graph_pairs > maximum_endpoint_graph_pairs) {
                        endpoint_budget_exceeded = true;
                        break;
                    }
                    const auto callee_graph_payload =
                        core::decode_function_data_flow_graph_payload(callee_graph_record->identity.payload_key);
                    if (!callee_graph_payload) {
                        span.fail("A target graph owner failed ABI endpoint payload decoding");
                        return std::unexpected(callee_graph_payload.error());
                    }
                    if (const auto linked = append_call_return_endpoint_supports(
                            target_support.record, *target_payload, candidate_id, *current_body_payload, data_flow_id,
                            *data_flow_payload, target_payload->target_body_id, *callee_body_payload,
                            callee_graph_record->id, *callee_graph_payload);
                        !linked)
                        return std::unexpected(linked.error());
                    if (endpoint_budget_exceeded)
                        break;
                    const auto bindings = core::derive_abi_call_endpoint_bindings(
                        *target_payload, candidate_id, *current_body_payload, *data_flow_payload,
                        target_payload->target_body_id, *callee_body_payload, *callee_graph_payload, endpoint_limits);
                    if (!bindings) {
                        span.fail("Caller/callee graph pair failed bounded ABI endpoint matching");
                        return std::unexpected(bindings.error());
                    }
                    if (bindings->budget_exceeded) {
                        endpoint_budget_exceeded = true;
                        break;
                    }
                    if (!bindings->evidence_complete) {
                        ++incomplete_endpoint_graph_pair_count;
                        continue;
                    }
                    for (const auto& binding : bindings->candidates) {
                        core::AbiCallEndpointBindingHypothesisPayload endpoint_payload{
                            target_support.record.id,
                            candidate_id,
                            data_flow_id,
                            target_payload->target_body_id,
                            callee_graph_record->id,
                            binding,
                            std::string{core::abi_call_endpoint_rule_version_for(binding.caller_evidence_kind)}};
                        const auto endpoint_record = core::create_abi_call_endpoint_hypothesis_record(
                            endpoint_payload, candidate->identity.scope);
                        if (!endpoint_record) {
                            span.fail("A bounded ABI endpoint candidate could not be encoded for persistence");
                            return std::unexpected(endpoint_record.error());
                        }
                        if (!unique_call_endpoint_ids.insert(endpoint_record->id).second)
                            continue;
                        if (call_endpoint_supports.size() + call_return_endpoint_supports.size() >=
                            maximum_endpoint_rows) {
                            endpoint_budget_exceeded = true;
                            break;
                        }
                        // Separate support IDs prevent a raw register snapshot from masquerading as a High SSA-use
                        // path.
                        const auto recipe_prefix =
                            binding.caller_evidence_kind == core::AbiCallEndpointCallerEvidenceKind::raw_call_boundary
                                ? "native-abi-call-boundary-endpoint.v1:"
                                : "native-abi-call-endpoint.v1:";
                        const auto derivation = core::DerivationRecord::create(
                            endpoint_record->id,
                            recipe_prefix + graph_records->export_fingerprint + ":" + target_support.record.id.value() +
                                ":" + callee_graph_record->id.value(),
                            core::abi_call_endpoint_required_references(endpoint_payload), candidate->identity.scope);
                        const auto existing_record = view->hypothesis(endpoint_record->id);
                        const auto existing_derivation = view->derivation(derivation.id);
                        if ((existing_record && existing_record->canonical_key != endpoint_record->canonical_key) ||
                            (existing_derivation && *existing_derivation != derivation)) {
                            span.fail("Stable ABI endpoint identity collided with different graph or support content");
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::conflict,
                                "A stable ABI endpoint proposition or support ID is attached to different content"));
                        }
                        call_endpoint_supports.push_back(
                            CallEndpointSupport{*endpoint_record, derivation, existing_record, existing_derivation});
                        if (const auto inferred = append_call_endpoint_pointee_type_support(
                                *endpoint_record, endpoint_payload, *callee_graph_payload);
                            !inferred)
                            return std::unexpected(inferred.error());
                        if (const auto inferred = append_call_endpoint_struct_field_supports(
                                *endpoint_record, endpoint_payload, *callee_graph_payload);
                            !inferred)
                            return std::unexpected(inferred.error());
                        if (endpoint_budget_exceeded)
                            break;
                    }
                    if (endpoint_budget_exceeded)
                        break;
                }
                if (endpoint_budget_exceeded)
                    break;
                if (dependency_offset + owned->items.size() < owned->total_items &&
                    dependency_offset + owned->items.size() >= maximum_endpoint_dependency_items_per_target) {
                    endpoint_budget_exceeded = true;
                    break;
                }
                if (dependency_offset + owned->items.size() >= owned->total_items)
                    break;
                dependency_offset += owned->items.size();
            }
            if (endpoint_budget_exceeded) {
                call_endpoint_supports.clear();
                unique_call_endpoint_ids.clear();
                call_return_endpoint_supports.clear();
                unique_call_return_endpoint_ids.clear();
                call_endpoint_pointee_type_supports.clear();
                unique_call_endpoint_pointee_type_ids.clear();
                call_endpoint_struct_field_supports.clear();
                unique_call_endpoint_struct_field_ids.clear();
                unique_call_endpoint_struct_field_recipe_ids.clear();
                break;
            }
            if (!has_callee_graph) {
                ++incomplete_endpoint_graph_pair_count;
                ++incomplete_call_return_graph_pair_count;
            }
        }

        // A target-body DFG may be published after one or more callers already recorded their direct-call target
        // relations. Revisit only those indexed dependents in this new graph transaction; this does not start an
        // implicit decompilation and keeps the exact caller snapshot as a required endpoint owner.
        if (!endpoint_budget_exceeded) {
            constexpr std::size_t maximum_late_target_dependency_items{4096U};
            std::size_t dependency_offset{};
            std::size_t late_target_items{};
            std::set<core::HypothesisId> visited_late_call_targets;
            while (true) {
                constexpr std::size_t dependency_page_size{64U};
                const auto dependents = view->hypothesis_dependencies(
                    candidate_id, core::HypothesisDependencyMode::dependents, dependency_offset, dependency_page_size);
                if (!dependents) {
                    span.fail("Existing call-target dependents could not be paged for late endpoint relinking");
                    return std::unexpected(dependents.error());
                }
                for (const auto& item : dependents->items) {
                    if (++late_target_items > maximum_late_target_dependency_items) {
                        endpoint_budget_exceeded = true;
                        break;
                    }
                    const auto* dependent = std::get_if<core::PremiseDependentDependency>(&item);
                    if (dependent == nullptr || !visited_late_call_targets.insert(dependent->conclusion_id).second)
                        continue;
                    const auto target_record = view->hypothesis(dependent->conclusion_id);
                    if (!target_record || target_record->identity.kind != core::call_target_hypothesis_kind ||
                        !eligible.contains(target_record->id))
                        continue;
                    const auto target_payload =
                        core::decode_call_target_hypothesis_payload(target_record->identity.payload_key);
                    if (!target_payload) {
                        span.fail("A stored dependent call-target relation failed late-link decoding");
                        return std::unexpected(target_payload.error());
                    }
                    if (target_payload->target_body_id != candidate_id ||
                        target_record->identity.scope != candidate->identity.scope)
                        continue;
                    if (++endpoint_targets > maximum_endpoint_targets ||
                        ++endpoint_graph_pairs > maximum_endpoint_graph_pairs) {
                        endpoint_budget_exceeded = true;
                        break;
                    }

                    const auto caller_body_record = view->hypothesis(target_payload->caller_body_id);
                    const auto caller_graph_record = view->hypothesis(target_payload->caller_data_flow_id);
                    if (!caller_body_record || caller_body_record->identity.kind != "FunctionBodyHypothesis.v1" ||
                        caller_body_record->identity.scope != candidate->identity.scope ||
                        !eligible.contains(caller_body_record->id) || !caller_graph_record ||
                        caller_graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                        caller_graph_record->identity.scope != candidate->identity.scope ||
                        !eligible.contains(caller_graph_record->id))
                        continue;

                    const auto caller_body =
                        core::decode_function_body_hypothesis_payload(caller_body_record->identity.payload_key);
                    const auto caller_graph =
                        core::decode_function_data_flow_graph_payload(caller_graph_record->identity.payload_key);
                    if (!caller_body || !caller_graph) {
                        span.fail("A stored caller graph owner failed late-link payload decoding");
                        return std::unexpected(!caller_body ? caller_body.error() : caller_graph.error());
                    }

                    if (const auto linked = append_call_return_endpoint_supports(
                            *target_record, *target_payload, caller_body_record->id, *caller_body,
                            caller_graph_record->id, *caller_graph, candidate_id, *current_body_payload, data_flow_id,
                            *data_flow_payload);
                        !linked)
                        return std::unexpected(linked.error());
                    if (endpoint_budget_exceeded)
                        break;

                    const auto bindings = core::derive_abi_call_endpoint_bindings(
                        *target_payload, caller_body_record->id, *caller_body, *caller_graph, candidate_id,
                        *current_body_payload, *data_flow_payload, endpoint_limits);
                    if (!bindings) {
                        span.fail("A late caller/callee graph pair failed bounded ABI endpoint matching");
                        return std::unexpected(bindings.error());
                    }
                    if (bindings->budget_exceeded) {
                        endpoint_budget_exceeded = true;
                        break;
                    }
                    if (!bindings->evidence_complete) {
                        ++incomplete_endpoint_graph_pair_count;
                        continue;
                    }

                    for (const auto& binding : bindings->candidates) {
                        core::AbiCallEndpointBindingHypothesisPayload endpoint_payload{
                            target_record->id,
                            caller_body_record->id,
                            caller_graph_record->id,
                            candidate_id,
                            data_flow_id,
                            binding,
                            std::string{core::abi_call_endpoint_rule_version_for(binding.caller_evidence_kind)}};
                        const auto endpoint_record = core::create_abi_call_endpoint_hypothesis_record(
                            endpoint_payload, candidate->identity.scope);
                        if (!endpoint_record) {
                            span.fail("A late ABI endpoint candidate could not be encoded for persistence");
                            return std::unexpected(endpoint_record.error());
                        }
                        if (!unique_call_endpoint_ids.insert(endpoint_record->id).second)
                            continue;
                        if (call_endpoint_supports.size() + call_return_endpoint_supports.size() >=
                            maximum_endpoint_rows) {
                            endpoint_budget_exceeded = true;
                            break;
                        }
                        // Late graph discovery records the same evidence distinction as caller-first publication.
                        const auto recipe_prefix =
                            binding.caller_evidence_kind == core::AbiCallEndpointCallerEvidenceKind::raw_call_boundary
                                ? "native-abi-call-boundary-endpoint.v1:"
                                : "native-abi-call-endpoint.v1:";
                        const auto derivation = core::DerivationRecord::create(
                            endpoint_record->id,
                            recipe_prefix + caller_graph->export_fingerprint + ":" + target_record->id.value() + ":" +
                                data_flow_id.value(),
                            core::abi_call_endpoint_required_references(endpoint_payload), candidate->identity.scope);
                        const auto existing_record = view->hypothesis(endpoint_record->id);
                        const auto existing_derivation = view->derivation(derivation.id);
                        if ((existing_record && existing_record->canonical_key != endpoint_record->canonical_key) ||
                            (existing_derivation && *existing_derivation != derivation)) {
                            span.fail("Late ABI endpoint identity collided with different graph or support content");
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::conflict,
                                "A late ABI endpoint proposition or support ID is attached to different content"));
                        }
                        call_endpoint_supports.push_back(
                            CallEndpointSupport{*endpoint_record, derivation, existing_record, existing_derivation});
                        if (const auto inferred = append_call_endpoint_pointee_type_support(
                                *endpoint_record, endpoint_payload, *data_flow_payload);
                            !inferred)
                            return std::unexpected(inferred.error());
                        if (const auto inferred = append_call_endpoint_struct_field_supports(
                                *endpoint_record, endpoint_payload, *data_flow_payload);
                            !inferred)
                            return std::unexpected(inferred.error());
                        if (endpoint_budget_exceeded)
                            break;
                    }
                    if (endpoint_budget_exceeded)
                        break;
                }
                if (endpoint_budget_exceeded)
                    break;
                if (dependency_offset + dependents->items.size() >= dependents->total_items)
                    break;
                dependency_offset += dependents->items.size();
            }
            if (endpoint_budget_exceeded) {
                call_endpoint_supports.clear();
                unique_call_endpoint_ids.clear();
                call_return_endpoint_supports.clear();
                unique_call_return_endpoint_ids.clear();
                call_endpoint_pointee_type_supports.clear();
                unique_call_endpoint_pointee_type_ids.clear();
                call_endpoint_struct_field_supports.clear();
                unique_call_endpoint_struct_field_ids.clear();
                unique_call_endpoint_struct_field_recipe_ids.clear();
            }
        }
        span.attribute("recode.hypothesis.abi_call_endpoint_incomplete_graph_pair_count",
                       static_cast<std::int64_t>(incomplete_endpoint_graph_pair_count));
        span.attribute("recode.hypothesis.abi_call_endpoint_binding_budget_exceeded", endpoint_budget_exceeded);
        span.attribute("recode.hypothesis.abi_call_endpoint_hypothesis_count",
                       static_cast<std::int64_t>(call_endpoint_supports.size()));
        span.attribute("recode.hypothesis.abi_call_endpoint_pointee_same_type_hypothesis_count",
                       static_cast<std::int64_t>(call_endpoint_pointee_type_supports.size()));
        span.attribute("recode.hypothesis.abi_call_endpoint_struct_field_hypothesis_count",
                       static_cast<std::int64_t>(unique_call_endpoint_struct_field_ids.size()));
        span.attribute("recode.hypothesis.abi_call_endpoint_struct_field_recipe_count",
                       static_cast<std::int64_t>(call_endpoint_struct_field_supports.size()));
        span.attribute("recode.hypothesis.abi_call_return_endpoint_incomplete_graph_pair_count",
                       static_cast<std::int64_t>(incomplete_call_return_graph_pair_count));
        span.attribute("recode.hypothesis.abi_call_return_endpoint_hypothesis_count",
                       static_cast<std::int64_t>(call_return_endpoint_supports.size()));

        std::vector<core::events::HypothesisEvent> events;
        events.reserve(6U + condition_supports.size() * 3U + edge_guard_supports.size() * 3U +
                       call_target_supports.size() * 3U + call_endpoint_supports.size() * 3U +
                       call_return_endpoint_supports.size() * 3U + call_endpoint_pointee_type_supports.size() * 3U +
                       call_endpoint_struct_field_supports.size() * 3U +
                       function_entry_field_inference->candidates.size() * 3U);
        if (!existing_high_cfg)
            events.emplace_back(std::move(graph_records->high_cfg));
        if (!existing_high_cfg_derivation)
            events.emplace_back(high_cfg_derivation);
        if (view->active_activations_of(high_cfg_derivation.id).empty()) {
            const core::SupportActivationId activation{"native-graph-export:" + high_cfg_derivation.id.value() + ":r" +
                                                       std::to_string(view->revision().value)};
            events.emplace_back(core::events::HypothesisSupportActivation{high_cfg_derivation.id, activation});
        }
        if (!existing_data_flow)
            events.emplace_back(std::move(graph_records->data_flow));
        if (!existing_data_flow_derivation)
            events.emplace_back(data_flow_derivation);
        if (view->active_activations_of(data_flow_derivation.id).empty()) {
            const core::SupportActivationId activation{"native-graph-export:" + data_flow_derivation.id.value() + ":r" +
                                                       std::to_string(view->revision().value)};
            events.emplace_back(core::events::HypothesisSupportActivation{data_flow_derivation.id, activation});
        }
        // Function-entry fields are stable per body/ABI slot and share an unconditional subject; each access remains
        // an independent DFG-backed recipe so another graph revision can add evidence without duplicating the field.
        for (const auto& candidate_field : function_entry_field_inference->candidates) {
            const auto existing_field = view->hypothesis(candidate_field.hypothesis.id);
            if (existing_field && existing_field->canonical_key != candidate_field.hypothesis.canonical_key) {
                span.fail("Function-entry field identity collided with different member content");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::conflict,
                                      "One function-entry field hypothesis ID is attached to different payloads"));
            }
            if (!existing_field)
                events.emplace_back(candidate_field.hypothesis);
            for (const auto& derivation : candidate_field.derivations) {
                const auto existing_derivation = view->derivation(derivation.id);
                if (existing_derivation && *existing_derivation != derivation) {
                    span.fail("Function-entry field support recipe collided with different premises");
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::conflict,
                                          "One function-entry field derivation ID is attached to different evidence"));
                }
                if (!existing_derivation)
                    events.emplace_back(derivation);
                if (view->active_activations_of(derivation.id).empty()) {
                    const core::SupportActivationId activation{
                        "native-function-entry-struct-field:" + derivation.id.value() + ":r" +
                        std::to_string(view->revision().value)};
                    events.emplace_back(core::events::HypothesisSupportActivation{derivation.id, activation});
                }
            }
        }
        // The DFG owner event above precedes each child record so both live projection and replay can validate it.
        for (const auto& support : condition_supports) {
            if (!support.existing_record)
                events.emplace_back(support.record);
            if (!support.existing_derivation)
                events.emplace_back(support.derivation);
            if (view->active_activations_of(support.derivation.id).empty()) {
                const core::SupportActivationId activation{
                    "native-condition-expression:" + support.derivation.id.value() + ":r" +
                    std::to_string(view->revision().value)};
                events.emplace_back(core::events::HypothesisSupportActivation{support.derivation.id, activation});
            }
        }
        // Guards are appended after their CFG, DFG, and source-condition owners so replay validates the same closure.
        for (const auto& support : edge_guard_supports) {
            if (!support.existing_record)
                events.emplace_back(support.record);
            if (!support.existing_derivation)
                events.emplace_back(support.derivation);
            if (view->active_activations_of(support.derivation.id).empty()) {
                const core::SupportActivationId activation{
                    "native-condition-edge-guard:" + support.derivation.id.value() + ":r" +
                    std::to_string(view->revision().value)};
                events.emplace_back(core::events::HypothesisSupportActivation{support.derivation.id, activation});
            }
        }
        // Call-target records follow their caller DFG and already registered callee-body owners in event order.
        for (const auto& support : call_target_supports) {
            if (!support.existing_record)
                events.emplace_back(support.record);
            if (!support.existing_derivation)
                events.emplace_back(support.derivation);
            if (view->active_activations_of(support.derivation.id).empty()) {
                const core::SupportActivationId activation{
                    "native-direct-call-target:" + support.derivation.id.value() + ":r" +
                    std::to_string(view->revision().value)};
                events.emplace_back(core::events::HypothesisSupportActivation{support.derivation.id, activation});
            }
        }
        // Endpoint owners and target relations are already emitted above, so replay sees the same exact graph closure.
        for (const auto& support : call_endpoint_supports) {
            if (!support.existing_record)
                events.emplace_back(support.record);
            if (!support.existing_derivation)
                events.emplace_back(support.derivation);
            if (view->active_activations_of(support.derivation.id).empty()) {
                const core::SupportActivationId activation{"native-abi-call-endpoint:" + support.derivation.id.value() +
                                                           ":r" + std::to_string(view->revision().value)};
                events.emplace_back(core::events::HypothesisSupportActivation{support.derivation.id, activation});
            }
        }
        // Pointee equalities follow the endpoint and its graph owners; their support recipe keeps the inference local
        // to this call boundary instead of publishing an unconditional callee-wide type component.
        for (const auto& support : call_endpoint_pointee_type_supports) {
            if (!support.existing_record)
                events.emplace_back(support.record);
            if (!support.existing_derivation)
                events.emplace_back(support.derivation);
            if (view->active_activations_of(support.derivation.id).empty()) {
                const core::SupportActivationId activation{
                    "native-abi-endpoint-pointee-same-type:" + support.derivation.id.value() + ":r" +
                    std::to_string(view->revision().value)};
                events.emplace_back(core::events::HypothesisSupportActivation{support.derivation.id, activation});
            }
        }
        // Field propositions follow their ABI endpoint, exact DFG and pointee SameType owners; each access retains an
        // independent recipe so withdrawing one operation does not erase unrelated support for the same byte range.
        std::set<core::HypothesisId> emitted_struct_field_hypotheses;
        for (const auto& support : call_endpoint_struct_field_supports) {
            if (!support.existing_record && emitted_struct_field_hypotheses.insert(support.record.id).second)
                events.emplace_back(support.record);
            if (!support.existing_derivation)
                events.emplace_back(support.derivation);
            if (view->active_activations_of(support.derivation.id).empty()) {
                const core::SupportActivationId activation{
                    "native-abi-endpoint-struct-field:" + support.derivation.id.value() + ":r" +
                    std::to_string(view->revision().value)};
                events.emplace_back(core::events::HypothesisSupportActivation{support.derivation.id, activation});
            }
        }
        // Return associations follow both exact graphs and the selected call-target row for deterministic replay.
        for (const auto& support : call_return_endpoint_supports) {
            if (!support.existing_record)
                events.emplace_back(support.record);
            if (!support.existing_derivation)
                events.emplace_back(support.derivation);
            if (view->active_activations_of(support.derivation.id).empty()) {
                const core::SupportActivationId activation{
                    "native-abi-call-return-endpoint:" + support.derivation.id.value() + ":r" +
                    std::to_string(view->revision().value)};
                events.emplace_back(core::events::HypothesisSupportActivation{support.derivation.id, activation});
            }
        }

        if (events.empty()) {
            span.attribute("recode.hypothesis.graph_node_count",
                           static_cast<std::int64_t>(decompilation.varnode_provenance.size() +
                                                     decompilation.pcode_provenance.size()));
            span.result("reused");
            return FunctionGraphPublication{high_cfg_id,
                                            data_flow_id,
                                            std::move(condition_ids),
                                            std::move(edge_guard_ids),
                                            graph_records->abi_high_value_candidate_count,
                                            graph_records->abi_high_value_unmatched_slot_observation_count,
                                            graph_records->abi_high_value_binding_budget_exceeded,
                                            graph_records->abi_high_call_target_candidate_count,
                                            graph_records->abi_high_call_target_unmatched_raw_call_count,
                                            graph_records->abi_high_call_target_binding_budget_exceeded,
                                            call_target_ids.size(),
                                            call_endpoint_supports.size(),
                                            call_return_endpoint_supports.size(),
                                            incomplete_endpoint_graph_pair_count,
                                            incomplete_call_return_graph_pair_count,
                                            endpoint_budget_exceeded,
                                            graph_records->export_fingerprint,
                                            view->revision()};
        }

        // A caller that supplied an expected revision asks for optimistic concurrency. The normal candidate
        // completion path is unpinned: publish_hypothesis_events validates this derived batch against the latest
        // projection while holding the project commit lane, so unrelated writes during graph construction do not
        // turn valid native output into a publication failure.
        const auto revision = publish_hypothesis_events(events, expected);
        if (!revision) {
            span.fail("Durable graph hypothesis commit failed");
            auto error = revision.error();
            // Append-first projection failures must retain enough local order evidence to identify which staged
            // proposition/recipe pair violated registry sequencing without logging graph payload contents.
            constexpr std::string_view conclusion_marker{"because conclusion "};
            constexpr std::string_view missing_suffix{" is not registered"};
            const auto conclusion_start = error.message.find(conclusion_marker);
            if (conclusion_start != std::string::npos) {
                const auto id_start = conclusion_start + conclusion_marker.size();
                const auto id_end = error.message.find(missing_suffix, id_start);
                if (id_end != std::string::npos) {
                    const core::HypothesisId missing_id{error.message.substr(id_start, id_end - id_start)};
                    std::optional<std::size_t> proposition_position;
                    std::optional<std::size_t> recipe_position;
                    for (std::size_t index = 0U; index < events.size(); ++index) {
                        if (const auto* proposition = std::get_if<core::HypothesisRecord>(&events[index]);
                            proposition != nullptr && proposition->id == missing_id)
                            proposition_position = index;
                        if (const auto* recipe = std::get_if<core::DerivationRecord>(&events[index]);
                            recipe != nullptr && recipe->conclusion == missing_id)
                            recipe_position = index;
                    }
                    error.message +=
                        " (planned proposition position=" +
                        (proposition_position ? std::to_string(*proposition_position) : "absent") +
                        ", recipe position=" + (recipe_position ? std::to_string(*recipe_position) : "absent") +
                        ", proposition in starting snapshot=" + (view->hypothesis(missing_id) ? "yes" : "no") + ")";
                }
            }
            return std::unexpected(std::move(error));
        }
        span.attribute(
            "recode.hypothesis.graph_node_count",
            static_cast<std::int64_t>(decompilation.varnode_provenance.size() + decompilation.pcode_provenance.size()));
        span.attribute("recode.hypothesis.graph_edge_count",
                       static_cast<std::int64_t>(std::accumulate(decompilation.pcode_provenance.begin(),
                                                                 decompilation.pcode_provenance.end(), std::size_t{},
                                                                 [](std::size_t total, const auto& operation) {
                                                                     return total + operation.input_varnodes.size() +
                                                                            operation.output_varnode.has_value() +
                                                                            operation.phi_inputs.size();
                                                                 })));
        span.result("committed");
        return FunctionGraphPublication{high_cfg_id,
                                        data_flow_id,
                                        std::move(condition_ids),
                                        std::move(edge_guard_ids),
                                        graph_records->abi_high_value_candidate_count,
                                        graph_records->abi_high_value_unmatched_slot_observation_count,
                                        graph_records->abi_high_value_binding_budget_exceeded,
                                        graph_records->abi_high_call_target_candidate_count,
                                        graph_records->abi_high_call_target_unmatched_raw_call_count,
                                        graph_records->abi_high_call_target_binding_budget_exceeded,
                                        call_target_ids.size(),
                                        call_endpoint_supports.size(),
                                        call_return_endpoint_supports.size(),
                                        incomplete_endpoint_graph_pair_count,
                                        incomplete_call_return_graph_pair_count,
                                        endpoint_budget_exceeded,
                                        graph_records->export_fingerprint,
                                        *revision};
    }

    /// Decodes one bounded instruction with the project-owned Sleigh instance.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode_instruction(const core::contracts::DecodeRequest& request) const {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed || !decoder_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable, "Sleigh decoder is not initialized"));
        return decoder_->decode(request);
    }

    /// Returns the processor register name for a project decoder storage range.
    /// @param space_name Address-space name to register or resolve.
    /// @param offset Register storage offset within the named address space.
    /// @param size Register storage width in bytes.
    [[nodiscard]] std::string register_name(std::string_view space_name, std::uint64_t offset,
                                            std::uint32_t size) const {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed || !decoder_)
            return {};
        return decoder_->register_name(space_name, offset, size);
    }

    /// Commits a complete canonical data-type snapshot through the event log.
    /// @param type Data type descriptor to validate, persist, or render.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision> upsert_data_type(core::DataTypeDescriptor type,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        // Type revisions are optimistic-concurrency revisions of the canonical
        // DTO, not the global event-log sequence. Native seeded types may have
        // a DTO revision ahead of the project command sequence.
        const auto requested_name = type.name;
        const auto current_type = projection_->data_type(type.id);
        type.revision = current_type ? current_type->revision + 1 : state_.revision.value + 1;
        type.name = requested_name;
        const auto correlation = core::CorrelationId{core::make_identifier("type", next_operation_++)};
        const auto event = core::events::type_state_changed(config_.id, type, correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits a type snapshot and its generated-file binding in one event batch.
    /// @param type Data type descriptor to validate, persist, or render.
    /// @param file Generated data-type file binding to create, update, or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision>
    upsert_data_type_with_file(core::DataTypeDescriptor type, std::optional<core::DataTypeFileBinding> file,
                               std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        const auto correlation = core::CorrelationId{core::make_identifier("type-batch", next_operation_++)};
        const auto count = file ? 2U : 1U;
        const auto requested_name = type.name;
        const auto current_type = projection_->data_type(type.id);
        type.revision = current_type ? current_type->revision + 1 : state_.revision.value + 1;
        type.name = requested_name;
        if (file) {
            const auto current_file = projection_->data_type_files();
            const auto existing =
                std::ranges::find_if(current_file, [&](const auto& candidate) { return candidate.id == file->id; });
            file->revision = existing == current_file.end() ? state_.revision.value + count : existing->revision + 1;
        }
        std::vector<core::events::EventDraft> events;
        events.push_back(core::events::type_state_changed(config_.id, type, correlation));
        if (file)
            events.push_back(core::events::type_file_state_changed(config_.id, *file, correlation));
        const auto committed = commit(events, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits an ordered generated type-file binding through the event log.
    /// @param file Generated data-type file binding to create, update, or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision>
    upsert_data_type_file(core::DataTypeFileBinding file, std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        file.revision = state_.revision.value + 1;
        const auto correlation = core::CorrelationId{core::make_identifier("type-file", next_operation_++)};
        const auto event = core::events::type_file_state_changed(config_.id, file, correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits a canonical data-type removal through the event log.
    /// @param type_id Stable type identity to resolve.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision> remove_data_type(std::string type_id,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        const auto correlation = core::CorrelationId{core::make_identifier("type-remove", next_operation_++)};
        const auto event = core::events::type_removed(config_.id, std::move(type_id), correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits a generated type-file removal through the event log.
    /// @param file_id Stable identity of the generated file to update or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision>
    remove_data_type_file(std::string file_id, std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        const auto correlation = core::CorrelationId{core::make_identifier("type-file-remove", next_operation_++)};
        const auto event = core::events::type_file_removed(config_.id, std::move(file_id), correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Loads the primary PE, materializes regions, decodes the entry body, and commits all state changes.
    [[nodiscard]] core::Result<LoadSummary> load_primary_binary() {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.load", operation_id, telemetry::SpanKind::internal, "project"};
        span.attribute("recode.program.id", config_.id.value());
        std::scoped_lock lock(mutex_);
        // Event drafts must pass through this session's coordinator so revision updates stay serialized.
        const auto commit_callback = [this](std::span<const core::events::EventDraft> drafts,
                                            std::optional<core::Revision> expected) {
            return commit(drafts, expected);
        };
        // Entry/export bodies use the decoder callback after the loader installs the project's Sleigh instance.
        const auto decode_entry_callback = [this](core::Address entry, const core::CorrelationId& correlation,
                                                  std::optional<core::Address> upper_bound) {
            return decode_entry(entry, correlation, upper_bound);
        };
        return project_loading::PrimaryBinaryLoader::load(config_, state_, next_operation_, loader_, workers_, image_,
                                                          decoder_, decompiler_, architecture_, projection_, span,
                                                          commit_callback, decode_entry_callback);
    }

    /// Starts analysis with the established complete native profile.
    [[nodiscard]] core::Result<AnalysisSummary> analyze() {
        return analyze_impl(std::nullopt);
    }

    /// Starts analysis with one caller-selected analyzer option profile.
    /// @param options Options that configure how this operation runs.
    [[nodiscard]] core::Result<AnalysisSummary> analyze(legacy::AnalysisOptions options) {
        return analyze_impl(std::move(options));
    }

    /// Runs the project analysis lifecycle and commits the selected analyzer results.
    /// @param selected_options Optional analysis settings selected by the caller.
    [[nodiscard]] core::Result<AnalysisSummary> analyze_impl(std::optional<legacy::AnalysisOptions> selected_options) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.analysis", operation_id, telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        std::scoped_lock lock(mutex_);
        // The coordinator borrows this callback so every analysis mutation uses the session commit lane.
        const auto commit_callback = [this](std::span<const core::events::EventDraft> drafts,
                                            std::optional<core::Revision> expected) {
            return commit(drafts, expected);
        };
        return project_analysis::AnalysisCoordinator::run(
            config_, state_, next_operation_, *log_, scheduler_, architecture_, projection_, image_, decoder_,
            std::move(selected_options), operation_id, span, commit_callback);
    }
    /// Queues native decompilation of one current function snapshot at the requested priority.
    ///
    /// `function` identifies the current snapshot; `priority` controls worker scheduling, and
    /// `wait_for_capacity` blocks only this caller while a full queue drains.
    /// It returns a task; a missing function snapshot produces a failed task.
    /// The request is queued as one worker operation and may outlive this method call.
    /// @param function Function identity or snapshot to process.
    /// @param priority Scheduling priority assigned to the work.
    /// @param wait_for_capacity Whether submission waits for queue capacity before returning.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::FunctionKey function,
              core::contracts::WorkPriority priority = core::contracts::WorkPriority::interactive,
              bool wait_for_capacity = false) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.decompile.prepare", operation_id, telemetry::SpanKind::internal, "project"};
        auto current = projection_->function_at(function.entry);
        if (!current || !decompiler_) {
            span.fail("No current function/decompiler is available");
            return submit_error<core::Result<core::Decompilation>>(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "No decoded function/decompiler is available"));
        }

        const auto hypothesis_view = projection_->hypothesis_query();
        const auto artifact_identity = config_.primary_artifact.sha256.empty()
                                           ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                           : config_.primary_artifact.sha256;
        const auto candidates = hypothesis_view->function_body_candidate_listing(artifact_identity, function.entry);
        std::vector<core::HypothesisId> exact_candidate_ids;
        for (const auto& candidate : candidates.candidates) {
            if (!candidate.eligible || candidate.body.entry != current->key.entry ||
                candidate.body.entry.space != current->key.entry.space ||
                candidate.body.body_ranges.size() != current->body.ranges().size())
                continue;
            const bool ranges_match = std::ranges::equal(
                candidate.body.body_ranges, current->body.ranges(), [](const auto& claim, const auto& projected) {
                    return projected.end.offset != std::numeric_limits<std::uint64_t>::max() &&
                           projected.start.space == projected.end.space && claim.start == projected.start.offset &&
                           claim.end_exclusive == projected.end.offset + 1U;
                });
            if (!ranges_match)
                continue;
            exact_candidate_ids.push_back(candidate.id);
        }
        std::optional<core::HypothesisId> exact_candidate;
        if (exact_candidate_ids.size() == 1U)
            exact_candidate = exact_candidate_ids.front();
        else if (candidates.selection.selected_candidate &&
                 std::ranges::contains(exact_candidate_ids, *candidates.selection.selected_candidate))
            exact_candidate = candidates.selection.selected_candidate;
        if (exact_candidate) {
            // Route the compatibility request through the candidate completion hook so native graph hypotheses are
            // committed from this one expensive decompilation result, never by scheduling a second decompiler pass.
            span.attribute("recode.hypothesis.candidate_decompile", true);
            span.attribute("recode.hypothesis.graph_publication", "same_decompilation_completion");
            return decompile_candidate(*exact_candidate, priority, wait_for_capacity);
        }

        core::contracts::DecompileRequest request;
        request.function = *current;
        request.read_revision = projection_->checkpoint();
        request.providers =
            core::contracts::ProviderContext{std::static_pointer_cast<const core::contracts::IPCodeDecoder>(decoder_),
                                             image_, projection_, architecture_};
        auto operation = std::make_shared<core::contracts::OperationControl>();
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.id", current->key.entity.value());
        span.attribute("recode.function.address", static_cast<std::int64_t>(current->key.entry.offset));
        span.result("queued");
        return decompiler_->decompile(std::move(request),
                                      core::contracts::OperationContext{config_.id, projection_->checkpoint(),
                                                                        operation->cancellation(), operation,
                                                                        operation_id},
                                      priority, wait_for_capacity);
    }

    /// Queues one supported body hypothesis without replacing the compatibility function projection.
    /// @param candidate_id Durable identity of an eligible FunctionBodyHypothesis.v1 record.
    /// @param priority Scheduling priority assigned to the candidate-specific work.
    /// @param wait_for_capacity Whether submission waits for queue capacity before returning.
    /// @return A task tagged with the exact body hypothesis, or a failed task when ownership/evidence is stale.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile_candidate(core::HypothesisId candidate_id,
                        core::contracts::WorkPriority priority = core::contracts::WorkPriority::interactive,
                        bool wait_for_capacity = false) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.decompile.candidate.prepare", operation_id, telemetry::SpanKind::internal,
                             "project"};
        const auto hypothesis_view = projection_->hypothesis_query();
        const auto eligible_values = hypothesis_view->eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        const auto candidate = hypothesis_view->hypothesis(candidate_id);
        if (!candidate || candidate->identity.kind != "FunctionBodyHypothesis.v1" || !eligible.contains(candidate_id)) {
            span.fail("Candidate body is missing or unsupported");
            return submit_error<core::Result<core::Decompilation>>(core::Error::make(
                core::DiagnosticCode::conflict, "The requested function-body candidate is not currently supported",
                "Refresh function candidates and select a supported body before decompiling it."));
        }

        const auto subject = core::decode_function_body_subject(candidate->identity.subject);
        const auto body = core::decode_function_body_hypothesis_payload(candidate->identity.payload_key);
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        if (!subject || !body || subject->resource_identity != artifact_key || subject->entry != body->entry ||
            candidate->identity.subject != core::function_body_subject(artifact_key, body->entry)) {
            span.fail("Candidate body subject or payload does not belong to the open primary artifact");
            return submit_error<core::Result<core::Decompilation>>(core::Error::make(
                core::DiagnosticCode::conflict,
                "The requested body candidate does not match the open artifact and its canonical entry",
                "Refresh analysis for the active artifact and retry with one of its candidate IDs."));
        }
        auto function = projection_->function_at(body->entry);
        if (!function || !decompiler_) {
            span.fail("No current function/decompiler is available for the candidate entry");
            return submit_error<core::Result<core::Decompilation>>(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "No decoded function/decompiler is available",
                "Load and analyze the primary binary before requesting candidate decompilation."));
        }

        function->body = {};
        for (const auto& range : body->body_ranges)
            function->body.add(core::AddressRange{core::Address{body->entry.space, range.start},
                                                  core::Address{body->entry.space, range.end_exclusive - 1U}});
        function->instruction_starts = body->instruction_starts;
        function->blocks.clear();
        function->signature.reset();
        function->variables.clear();
        function->stack_frame.reset();
        function->no_return = false;
        function->thunk_target.reset();
        function->external = false;
        function->source = "hypothesis:" + candidate_id.value();

        // Reusing a current decode is safe only when its exact bytes agree with the immutable candidate evidence.
        for (const auto& evidence : body->instruction_evidence)
            if (const auto decoded = projection_->instruction_at(core::Address{body->entry.space, evidence.start});
                decoded && decoded->bytes.values() != evidence.bytes) {
                span.fail("Candidate instruction bytes differ from the currently loaded artifact");
                return submit_error<core::Result<core::Decompilation>>(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "The candidate's decoder evidence no longer matches the loaded instruction bytes",
                    "Reload the matching artifact and refresh candidate analysis before decompiling."));
            }

        std::set<std::string> supported_names;
        for (const auto& name_id : hypothesis_view->function_name_candidates_at(artifact_key, body->entry))
            if (eligible.contains(name_id))
                if (const auto name = hypothesis_view->hypothesis(name_id);
                    name && name->identity.kind == "FunctionNameHypothesis.v1" &&
                    name->identity.required_references == std::vector<core::HypothesisId>{candidate_id} &&
                    !name->identity.payload_key.empty())
                    supported_names.insert(name->identity.payload_key);
        if (supported_names.size() == 1U)
            function->name = *supported_names.begin();
        else
            // A shared legacy name may belong to another body; use a stable generated spelling until one name is
            // supported uniquely by this exact candidate.
            function->name = "FUN_" + std::format("{:X}", body->entry.offset);
        const auto candidate_instructions = projection_->instructions_in(function->body);
        function->blocks = core::build_basic_blocks(*function, candidate_instructions);

        core::contracts::DecompileRequest request;
        request.function = std::move(*function);
        request.body_hypothesis = candidate_id;
        request.read_revision = hypothesis_view->revision();
        request.providers =
            core::contracts::ProviderContext{std::static_pointer_cast<const core::contracts::IPCodeDecoder>(decoder_),
                                             image_, projection_, architecture_};
        auto operation = std::make_shared<core::contracts::OperationControl>();
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.address", static_cast<std::int64_t>(body->entry.offset));
        span.attribute("recode.hypothesis.candidate_decompile", true);
        span.result("queued");
        const auto session = shared_from_this();
        const auto completion_handler = [session, candidate_id](core::Decompilation& result) -> core::Result<void> {
            // Commit graph records before a successful result resolves; a publication failure is diagnostic-only
            // because native C is still valid and must remain available to the all-functions source-tree batch.
            const auto publication = session->publish_candidate_graph_hypotheses(candidate_id, result);
            if (!publication) {
                // A graph export/storage edge case must not turn valid native C into a failed batch that suppresses all
                // files.
                result.graph_hypothesis_diagnostic = publication.error().message;
                telemetry::log(telemetry::Severity::warning, "project",
                               "Native decompilation completed but graph hypothesis publication failed",
                               std::array{telemetry::Field{"recode.function.id", result.function.entity.value()},
                                          telemetry::Field{"recode.function.address",
                                                           static_cast<std::int64_t>(result.function.entry.offset)},
                                          telemetry::Field{"recode.hypothesis.graph_publish_failed", true},
                                          telemetry::Field{"recode.result", std::string{"source_retained"}}});
                return {};
            }
            result.graph_hypothesis_diagnostic.reset();
            result.graph_hypotheses =
                core::DecompilationGraphHypotheses{publication->high_cfg,
                                                   publication->data_flow,
                                                   publication->condition_expressions.size(),
                                                   publication->edge_guards.size(),
                                                   std::string{core::abi_high_value_candidate_rule_version},
                                                   publication->abi_high_value_candidate_count,
                                                   publication->abi_high_value_unmatched_slot_observation_count,
                                                   publication->abi_high_value_binding_budget_exceeded,
                                                   std::string{core::abi_high_call_target_candidate_rule_version},
                                                   publication->abi_high_call_target_candidate_count,
                                                   publication->abi_high_call_target_unmatched_raw_call_count,
                                                   publication->abi_high_call_target_binding_budget_exceeded,
                                                   publication->call_target_hypothesis_count,
                                                   publication->abi_call_endpoint_hypothesis_count,
                                                   publication->abi_call_return_endpoint_hypothesis_count,
                                                   publication->abi_call_endpoint_incomplete_graph_pair_count,
                                                   publication->abi_call_return_endpoint_incomplete_graph_pair_count,
                                                   publication->abi_call_endpoint_binding_budget_exceeded,
                                                   publication->export_fingerprint,
                                                   publication->revision};
            return {};
        };
        return decompiler_->decompile(std::move(request),
                                      core::contracts::OperationContext{config_.id, hypothesis_view->revision(),
                                                                        operation->cancellation(), operation,
                                                                        operation_id},
                                      completion_handler, priority, wait_for_capacity);
    }

    /// Decompiles function keys in bounded worker-pool waves and preserves their input order.
    ///
    /// `functions` are submitted in order and `consume_wave` receives each bounded result span with its first index.
    /// It returns an error on submission, worker, or consumer failure after draining the active wave.
    /// The consumer span is valid only for its call, so no project-sized result vector is retained.
    /// @param functions Function identities or snapshots to decompile as one batch.
    /// @param consume_wave Callback that consumes one coalesced trigger wave.
    [[nodiscard]] core::Result<void> decompile_batch(std::span<const core::FunctionKey> functions,
                                                     const core::contracts::DecompilationBatchConsumer& consume_wave) {
        telemetry::Span span{"project.decompile.batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.decompiler.batch_function_count", static_cast<std::int64_t>(functions.size()));
        if (functions.empty()) {
            span.result("empty");
            return {};
        }
        if (!consume_wave) {
            span.fail("Batch result consumer is unavailable");
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Batch decompilation requires a result consumer"));
        }
        const auto wave_size = std::max<std::size_t>(1, std::min(workers_->worker_count(), workers_->queue_capacity()));
        span.attribute("recode.decompiler.batch_wave_size", static_cast<std::int64_t>(wave_size));
        std::size_t non_complete_count{};
        for (std::size_t offset = 0; offset < functions.size(); offset += wave_size) {
            const auto count = std::min(wave_size, functions.size() - offset);
            std::vector<core::contracts::Task<core::Result<core::Decompilation>>> tasks;
            tasks.reserve(count);
            std::optional<core::Error> submission_error;
            for (std::size_t index = 0; index < count; ++index) {
                try {
                    tasks.push_back(
                        decompile(functions[offset + index], core::contracts::WorkPriority::background, true));
                } catch (const std::exception& error) {
                    submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable, error.what());
                    break;
                } catch (...) {
                    submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Batch decompilation could not queue a worker task");
                    break;
                }
            }
            std::vector<core::Result<core::Decompilation>> wave_results;
            wave_results.reserve(tasks.size());
            for (const auto& task : tasks) {
                try {
                    auto result = task.get();
                    if (!result && !submission_error)
                        submission_error = result.error();
                    wave_results.push_back(std::move(result));
                } catch (const std::exception& error) {
                    if (!submission_error)
                        submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable, error.what());
                    wave_results.push_back(std::unexpected(*submission_error));
                } catch (...) {
                    if (!submission_error)
                        submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Batch decompilation worker raised an unknown exception");
                    wave_results.push_back(std::unexpected(*submission_error));
                }
            }
            // Shared futures retain their results until destruction, so release them before conversion/output work.
            tasks.clear();
            if (submission_error) {
                span.fail("A bounded batch failed to submit or decompile");
                return std::unexpected(std::move(*submission_error));
            }
            std::vector<core::Decompilation> completed_wave;
            completed_wave.reserve(wave_results.size());
            for (auto& result : wave_results) {
                completed_wave.push_back(std::move(*result));
                if (completed_wave.back().status != core::DecompilationStatus::complete)
                    ++non_complete_count;
            }
            auto consumed = consume_wave(offset, completed_wave);
            if (!consumed) {
                span.fail("Batch result consumer rejected a completed wave");
                return std::unexpected(consumed.error());
            }
        }
        span.attribute("recode.decompiler.batch_completed_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.decompiler.batch_non_complete_count", static_cast<std::int64_t>(non_complete_count));
        span.result(non_complete_count == 0 ? "completed" : "completed_with_non_complete_results");
        telemetry::log(
            telemetry::Severity::info, "decompiler", "Function decompilation batch returned all function results",
            std::array{
                telemetry::Field{"recode.decompiler.batch_function_count", static_cast<std::int64_t>(functions.size())},
                telemetry::Field{"recode.decompiler.batch_wave_size", static_cast<std::int64_t>(wave_size)},
                telemetry::Field{"recode.decompiler.batch_non_complete_count",
                                 static_cast<std::int64_t>(non_complete_count)}});
        return {};
    }

    /// Executes the command contract through the same project commit lane used by facade calls.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle(const core::contracts::CommandRequest& request) override {
        return std::visit([&](const auto& command) { return handle_command(command, request); }, request.payload);
    }

private:
    /// Constructs a session from already-open infrastructure components.
    /// @param config Durable project configuration used to open the session.
    /// @param workers Shared worker pool used to schedule asynchronous work.
    /// @param bus Event bus shared by the project sessions.
    /// @param log Append-only event log that persists project changes.
    /// @param projection_store SQLite projection store used by the project commit coordinator.
    /// @param projection Projection that receives committed event state.
    ProjectSession(ProjectConfig config, std::shared_ptr<workers::WorkerPool> workers,
                   std::shared_ptr<event_bus::EventBus> bus, std::shared_ptr<event_store::AppendOnlyLog> log,
                   std::shared_ptr<storage::SqliteProjectionStore> projection_store,
                   std::shared_ptr<projections::SoftwareModelProjection> projection)
        : config_(std::move(config)), workers_(std::move(workers)), bus_(std::move(bus)), log_(std::move(log)),
          projection_store_(std::move(projection_store)), projection_(std::move(projection)),
          coordinator_(log_, projection_, projection_store_, bus_),
          analyzer_registry_(std::make_shared<recode::runtime::analysis::AnalyzerRegistry>()),
          scheduler_(analyzer_registry_, workers_) {}

    /// Shadow-imports the latest replayed legacy function rows once, preserving deterministic IDs and exact mappings.
    /// @return Success when no current legacy rows need import or an atomic candidate/manifest batch commits.
    [[nodiscard]] core::Result<void> import_current_legacy_function_state() {
        telemetry::Span span{"project.migration.legacy_function_state", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        const auto functions = projection_->legacy_functions();
        if (functions.empty()) {
            span.result("no_legacy_functions");
            return {};
        }
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto migration_aggregate = "function-state:" + artifact_key;
        const auto prior_manifest = projection_->legacy_function_migration_manifest(migration_aggregate);
        if (prior_manifest) {
            if (prior_manifest->schema_version != 1U || prior_manifest->manifest_version != "1") {
                span.fail("Legacy migration manifest is malformed or uses an unsupported version");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "The current-function migration manifest is malformed or unsupported",
                                      "Restore a compatible project backup or open the project with a reader that "
                                      "supports this schema."));
            }
            if (prior_manifest->reducer_version != "legacy-current-function-import.v1" &&
                prior_manifest->reducer_version != "legacy-current-function-import.v2" &&
                prior_manifest->reducer_version != "legacy-current-function-import.v3" &&
                prior_manifest->reducer_version != legacy_function_import_reducer) {
                span.fail("Legacy migration manifest was produced by an unsupported reducer");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "The current-function migration manifest names an unsupported reducer",
                                      "Open the project with a reader that supports its recorded migration reducer."));
            }
            if (prior_manifest->import_status != "complete" && prior_manifest->import_status != "partial") {
                span.fail("Legacy migration manifest has an unknown import status");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "The current-function migration manifest has an unknown status"));
            }
            // Replay records the latest source and manifest sequence, avoiding a second full-history scan on open.
            const auto latest_source_sequence = std::max(projection_->latest_legacy_function_state_sequence(),
                                                         projection_->latest_legacy_type_state_sequence());
            if (prior_manifest->reducer_version == legacy_function_import_reducer &&
                latest_source_sequence <= prior_manifest->event_sequence) {
                span.result(prior_manifest->import_status == "complete" ? "already_imported" : "partial_unchanged");
                return {};
            }
        }

        const auto source_revision = projection_->checkpoint();
        const auto correlation = core::CorrelationId{
            "legacy-function-import:" +
            core::hypothesis_digest_hex(artifact_key + ":" + std::to_string(source_revision.value))};
        const auto current_hypotheses = projection_->hypothesis_query();
        const std::span<const std::string> previously_imported_type_ids =
            prior_manifest ? std::span<const std::string>{prior_manifest->data_type_ids}
                           : std::span<const std::string>{};
        const auto imported = project_analysis::LegacyAnalysisAdapter::import_current_function_state(
            config_, functions, projection_->instructions(), projection_->data_types(), *current_hypotheses,
            previously_imported_type_ids, correlation);
        if (!imported) {
            span.fail("Current legacy functions could not be encoded as shadow candidates");
            return std::unexpected(imported.error());
        }

        std::map<std::string, std::string> manifest_fields{
            {"manifest_version", "1"},
            {"reducer", std::string{legacy_function_import_reducer}},
            {"artifact_key", artifact_key},
            {"source_revision", std::to_string(source_revision.value)},
            {"authority.function_body",
             projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body) ==
                     core::contracts::SemanticAuthority::hypothesis
                 ? "hypothesis"
                 : "shadow"},
            {"authority.function_name",
             projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_name) ==
                     core::contracts::SemanticAuthority::hypothesis
                 ? "hypothesis"
                 : "shadow"},
            {"authority.function_prototype",
             projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_prototype) ==
                     core::contracts::SemanticAuthority::hypothesis
                 ? "hypothesis"
                 : "shadow"},
            {"authority.data_type",
             projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::data_type) ==
                     core::contracts::SemanticAuthority::hypothesis
                 ? "hypothesis"
                 : "shadow"},
            {"import_status",
             imported->skipped.empty() && imported->unresolved_type_reference_count == 0U ? "complete" : "partial"},
            {"mapping_count", std::to_string(imported->mappings.size())},
            {"data_type_mapping_count", std::to_string(imported->data_type_mappings.size())},
            {"unresolved_type_reference_count", std::to_string(imported->unresolved_type_reference_count)},
            {"withdrawn_support_count", std::to_string(imported->withdrawn_support_count)},
            {"skipped_count", std::to_string(imported->skipped.size())}};
        for (std::size_t index = 0; index < imported->mappings.size(); ++index) {
            const auto prefix = "mapping." + std::to_string(index) + ".";
            const auto& mapping = imported->mappings[index];
            manifest_fields.emplace(prefix + "legacy_entity", mapping.legacy_entity.value());
            manifest_fields.emplace(prefix + "entry_space", mapping.entry.space.name());
            manifest_fields.emplace(prefix + "entry_offset", std::to_string(mapping.entry.offset));
            manifest_fields.emplace(prefix + "body_hypothesis", mapping.body_candidate.value());
            manifest_fields.emplace(prefix + "name_hypothesis",
                                    mapping.name_candidate ? mapping.name_candidate->value() : "");
            manifest_fields.emplace(prefix + "prototype_hypothesis",
                                    mapping.prototype_candidate ? mapping.prototype_candidate->value() : "");
        }
        for (std::size_t index = 0; index < imported->skipped.size(); ++index) {
            const auto prefix = "skipped." + std::to_string(index) + ".";
            manifest_fields.emplace(prefix + "legacy_entity", imported->skipped[index].legacy_entity.value());
            manifest_fields.emplace(prefix + "reason", imported->skipped[index].reason);
        }
        for (std::size_t index = 0; index < imported->data_type_mappings.size(); ++index) {
            const auto prefix = "data_type_mapping." + std::to_string(index) + ".";
            const auto& mapping = imported->data_type_mappings[index];
            manifest_fields.emplace(prefix + "type_id", mapping.type_id);
            manifest_fields.emplace(prefix + "hypothesis", mapping.candidate.value());
        }
        for (std::size_t index = 0; index < imported->unresolved_type_ids.size(); ++index)
            manifest_fields.emplace("unresolved_type." + std::to_string(index) + ".type_id",
                                    imported->unresolved_type_ids[index]);

        auto drafts = std::move(imported->candidate_events);
        const auto manifest_payload = core::events::encode_fields(manifest_fields);
        const auto manifest_digest = core::hypothesis_digest_hex(manifest_payload);
        drafts.push_back(core::events::EventDraft{config_.id, "project-migration", "function-state:" + artifact_key,
                                                  std::string{legacy_function_migration_manifest_event_type}, 1,
                                                  correlation, std::nullopt, "legacy-migration",
                                                  "legacy-function-import.v2:" + manifest_digest, manifest_payload});
        span.attribute("recode.migration.source_revision", static_cast<std::int64_t>(source_revision.value));
        span.attribute("recode.migration.imported_function_count",
                       static_cast<std::int64_t>(imported->mappings.size()));
        const auto imported_prototype_count = static_cast<std::size_t>(std::ranges::count_if(
            imported->mappings, [](const auto& mapping) { return mapping.prototype_candidate.has_value(); }));
        span.attribute("recode.migration.imported_prototype_count",
                       static_cast<std::int64_t>(imported_prototype_count));
        span.attribute("recode.migration.imported_data_type_count",
                       static_cast<std::int64_t>(imported->data_type_mappings.size()));
        span.attribute("recode.migration.unresolved_type_reference_count",
                       static_cast<std::int64_t>(imported->unresolved_type_reference_count));
        span.attribute("recode.migration.withdrawn_support_count",
                       static_cast<std::int64_t>(imported->withdrawn_support_count));
        span.attribute("recode.migration.skipped_function_count", static_cast<std::int64_t>(imported->skipped.size()));
        const auto committed = commit(drafts, source_revision);
        if (!committed) {
            span.fail("Legacy function shadow-import commit failed");
            return std::unexpected(committed.error());
        }
        telemetry::log(
            telemetry::Severity::info, "project",
            "Imported the current legacy function and referenced type snapshots into shadow hypotheses",
            std::array{telemetry::Field{"recode.migration.import_status",
                                        imported->skipped.empty() && imported->unresolved_type_reference_count == 0U
                                            ? std::string{"complete"}
                                            : std::string{"partial"}},
                       telemetry::Field{"recode.migration.imported_function_count",
                                        static_cast<std::int64_t>(imported->mappings.size())},
                       telemetry::Field{"recode.migration.imported_prototype_count",
                                        static_cast<std::int64_t>(imported_prototype_count)},
                       telemetry::Field{"recode.migration.imported_data_type_count",
                                        static_cast<std::int64_t>(imported->data_type_mappings.size())},
                       telemetry::Field{"recode.migration.unresolved_type_reference_count",
                                        static_cast<std::int64_t>(imported->unresolved_type_reference_count)},
                       telemetry::Field{"recode.migration.withdrawn_support_count",
                                        static_cast<std::int64_t>(imported->withdrawn_support_count)},
                       telemetry::Field{"recode.migration.skipped_function_count",
                                        static_cast<std::int64_t>(imported->skipped.size())}});
        span.result(imported->skipped.empty() && imported->unresolved_type_reference_count == 0U ? "complete"
                                                                                                 : "partial");
        return {};
    }

    /// Appends drafts and applies them through the coordinator while updating lifecycle revision.
    /// @param drafts Event drafts to append and apply in one commit.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::contracts::AppendResult> commit(std::span<const core::events::EventDraft> drafts,
                                                                     std::optional<core::Revision> expected) {
        telemetry::Span span{"project.event_commit", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "event_bus"};
        span.attribute("recode.event.count", static_cast<std::int64_t>(drafts.size()));
        auto committed = coordinator_.commit(config_.id, drafts, expected);
        if (committed) {
            state_.revision = committed->committed_revision;
            span.result("ok");
        } else {
            span.fail("Project event batch commit failed");
        }
        return committed;
    }

    /// Decodes a bounded entry-point window using the canonical Sleigh service.
    /// @param entry Function entry address to decode.
    /// @param upper_bound Optional exclusive address bound for the decode range.
    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult> decode_entry(
        core::Address entry,
        const core::CorrelationId& /* Correlation identity attached to decoded instructions and emitted events. */,
        std::optional<core::Address> upper_bound) const {
        if (!decoder_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable, "Sleigh decoder is not initialized"));
        core::contracts::DecodeBatchResult result;
        // The x86-64 SLA requires the same processor context used by the
        // Sleigh contract tests; an empty context silently selects legacy
        // 16-bit decoding for a PE32+ image.
        const core::ProcessorContext context{{{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}}};
        std::set<core::Address> pending{entry};
        std::set<core::Address> visited;
        while (!pending.empty() && result.instructions.size() < 256U) {
            const auto address = *pending.begin();
            pending.erase(pending.begin());
            if (!visited.insert(address).second)
                continue;
            if (upper_bound && address >= *upper_bound)
                continue;
            auto bytes = image_->read(address, 16);
            if (!bytes)
                continue;
            core::contracts::DecodeRequest request{address, std::move(*bytes), context};
            auto decoded = decoder_->decode(request);
            if (!decoded)
                continue;
            result.instructions.push_back(std::move(*decoded));
            const auto& instruction = result.instructions.back();
            if (instruction.flow.terminal || instruction.length == 0)
                continue;
            const auto next = instruction.address + instruction.length;
            if (instruction.flow.has_fallthrough && (!upper_bound || next < upper_bound->offset))
                pending.insert(core::Address{entry.space, next});
            if (instruction.flow.target && (instruction.flow.kind == core::FlowKind::branch ||
                                            instruction.flow.kind == core::FlowKind::conditional_branch)) {
                const core::Address target{entry.space, instruction.flow.target->offset};
                if ((!upper_bound || target < *upper_bound) && target.offset >= entry.offset)
                    pending.insert(target);
            }
        }
        std::ranges::sort(result.instructions,
                          [](const auto& left, const auto& right) { return left.address < right.address; });
        return result;
    }

    /// Returns a completed task containing a deterministic error without exposing a null task.
    /// @param error Failure value to format or propagate.
    template <class T> [[nodiscard]] core::contracts::Task<T> submit_error(core::Error error) {
        auto submitted = workers_->submit(
            config_.id, core::contracts::WorkPriority::interactive,
            [error = std::move(error)](core::contracts::CancellationToken) { return T{std::unexpected(error)}; });
        if (!submitted)
            throw std::runtime_error(submitted.error().message);
        return std::move(*submitted);
    }

    /// Handles one typed command payload and maps the result into a response.
    /// @param request Typed request containing the caller's inputs for this operation.
    template <class Command>
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const Command& /* Command variant rejected when no specialized handler is available. */,
                   const core::contracts::CommandRequest& request) {
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::rejected,
                                                std::nullopt,
                                                {},
                                                std::nullopt,
                                                {core::Diagnostic{core::Severity::warning,
                                                                  core::DiagnosticCode::unsupported,
                                                                  "Command is not enabled by this project session",
                                                                  {},
                                                                  {}}}};
    }

    /// Dispatches the primary-load command through the lifecycle method.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse> handle_command(
        const core::contracts::LoadPrimaryBinary& /* Request to load the project's primary binary artifact. */,
        const core::contracts::CommandRequest& request) {
        auto loaded = load_primary_binary();
        if (!loaded)
            return std::unexpected(loaded.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{loaded->revision},
                                                {},
                                                loaded->revision,
                                                {}};
    }

    /// Dispatches the analysis-start command through the lifecycle method.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::StartAnalysis& /* Request to start the project's configured analysis run. */,
                   const core::contracts::CommandRequest& request) {
        auto summary = analyze();
        if (!summary)
            return std::unexpected(summary.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{summary->committed_revision},
                                                {},
                                                summary->committed_revision,
                                                {}};
    }

    /// Persists a user-selected body candidate and atomically cuts body reads to hypotheses for its resource.
    /// Names, prototypes, and types remain under their legacy authority until their own cuts are implemented.
    /// @param command Exact candidate ID and function entry selected by the user.
    /// @param request Typed request carrying the expected revision and durable command identity.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::SelectFunctionCandidate& command,
                   const core::contracts::CommandRequest& request) {
        telemetry::Span span{"project.hypothesis.function_selection", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto query = projection_->hypothesis_query();
        if (request.expected_revision && *request.expected_revision != query->revision()) {
            span.fail("Function selection request used a stale project revision");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "The project changed before the function candidate selection could be applied",
                "Refresh the project snapshot and retry the selection against its current revision."));
        }
        const auto body_subject = core::function_body_subject(artifact_key, command.function.entry);
        const auto candidates = query->function_body_candidates_at(artifact_key, command.function.entry);
        const auto eligible_values = query->eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        const auto candidate = query->hypothesis(command.candidate);
        if (command.candidate.empty() || !candidate || candidate->identity.kind != "FunctionBodyHypothesis.v1" ||
            candidate->identity.subject != body_subject || !eligible.contains(command.candidate) ||
            std::ranges::find(candidates, command.candidate) == candidates.end()) {
            span.fail("Selected function-body candidate is unavailable");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "The requested function-body candidate is missing, unsupported, or belongs to another entry",
                "Refresh the candidate list and select a currently supported candidate for this exact resource "
                "entry."));
        }
        const auto selected_before = query->function_body_selection_at(artifact_key, command.function.entry);
        const auto body_authority =
            projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body);
        if (selected_before.selected_candidate == command.candidate &&
            body_authority == core::contracts::SemanticAuthority::hypothesis) {
            span.result("unchanged");
            return core::contracts::CommandResponse{request.id,
                                                    core::contracts::CommandStatus::completed,
                                                    core::contracts::CommandResult{command.candidate.value()},
                                                    {},
                                                    query->revision(),
                                                    {}};
        }

        const core::ScopeRef scope{"resource:" + artifact_key};
        const auto preference_subject = core::function_selection_subject(artifact_key, command.function.entry);
        const auto preference =
            core::HypothesisRecord::create(core::HypothesisIdentity{"FunctionSelectionPreference.v1",
                                                                    preference_subject,
                                                                    command.candidate.value(),
                                                                    scope,
                                                                    {command.candidate}});
        const auto recipe = core::DerivationRecord::create(
            preference.id, "user-function-selection.v1:" + request.id.value(), {}, scope);
        std::vector<core::events::EventDraft> drafts;
        const auto eligible_derivations = query->eligible_derivations();
        for (const auto& old_preference : selected_before.preference_hypotheses)
            for (const auto& derivation_id : eligible_derivations) {
                const auto derivation = query->derivation(derivation_id);
                if (!derivation || derivation->conclusion != old_preference)
                    continue;
                for (const auto& activation_id : query->active_activations_of(derivation_id)) {
                    auto withdrawn = core::events::support_withdrawn(config_.id, activation_id, request.correlation,
                                                                     "user-selection");
                    if (!withdrawn) {
                        span.fail("Prior function selection could not be encoded for withdrawal");
                        return std::unexpected(withdrawn.error());
                    }
                    drafts.push_back(std::move(*withdrawn));
                }
            }

        // Historical preference records remain inspectable; only their active assertions are withdrawn.
        if (!query->hypothesis(preference.id)) {
            auto record_event =
                core::events::hypothesis_recorded(config_.id, preference, request.correlation, "user-selection");
            if (!record_event) {
                span.fail("Function selection preference failed validation");
                return std::unexpected(record_event.error());
            }
            drafts.push_back(std::move(*record_event));
        }
        if (!query->derivation(recipe.id)) {
            auto recipe_event =
                core::events::derivation_recorded(config_.id, recipe, request.correlation, "user-selection");
            if (!recipe_event) {
                span.fail("Function selection recipe failed validation");
                return std::unexpected(recipe_event.error());
            }
            drafts.push_back(std::move(*recipe_event));
        }
        const core::SupportActivationId activation_id{"user-function-selection:v1:" + request.id.value()};
        auto activation_event = core::events::support_activated(config_.id, recipe.id, activation_id,
                                                                request.correlation, "user-selection");
        if (!activation_event) {
            span.fail("Function selection activation failed validation");
            return std::unexpected(activation_event.error());
        }
        drafts.push_back(std::move(*activation_event));

        auto current = projection_->legacy_function_at(command.function.entry);
        if (!current) {
            // Candidate-only projects still need a compatibility anchor so the new body-authority read path can
            // resolve the selected entry after this atomic preference/cut commit.
            current.emplace();
            current->key = command.function;
            current->analysis_status = "candidate-selected";
        }
        {
            std::vector<std::string> candidate_names;
            for (const auto& name_id : query->function_name_candidates_at(artifact_key, command.function.entry))
                if (eligible.contains(name_id))
                    if (const auto name = query->hypothesis(name_id);
                        name && name->identity.kind == "FunctionNameHypothesis.v1" &&
                        name->identity.required_references == std::vector<core::HypothesisId>{candidate->id})
                        candidate_names.push_back(name->identity.payload_key);
            if (std::ranges::find(candidate_names, current->name) == candidate_names.end())
                // A name supported by another body cannot leak across selection; multiple owned names stay unresolved.
                current->name = candidate_names.size() == 1U ? candidate_names.front() : std::string{};
            const auto function_event = core::events::function_metadata_changed(
                config_.id, *current, request.correlation, "hypothesis-selection", request.id.value());
            drafts.push_back(function_event);
        }

        if (body_authority == core::contracts::SemanticAuthority::legacy) {
            auto authority_event = core::events::semantic_authority_changed(
                config_.id, artifact_key, core::contracts::SemanticKind::function_body, request.correlation,
                "user-selection", "function-body-authority:v1:" + request.id.value());
            if (!authority_event) {
                span.fail("Function-body authority cut failed validation");
                return std::unexpected(authority_event.error());
            }
            drafts.push_back(std::move(*authority_event));
        }

        const auto committed = commit(drafts, request.expected_revision);
        if (!committed) {
            span.fail("Function candidate selection commit failed");
            return std::unexpected(committed.error());
        }
        span.attribute("recode.hypothesis.selection_conflict_count",
                       static_cast<std::int64_t>(selected_before.conflicting_candidates.size()));
        span.attribute("recode.migration.function_body_authority_cut",
                       body_authority == core::contracts::SemanticAuthority::legacy);
        span.result("selected");
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{command.candidate.value()},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Persists a function rename in compatibility state and, when identifiable, as a body-owned name hypothesis.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::RenameFunction& command, const core::contracts::CommandRequest& request) {
        telemetry::Span span{"project.hypothesis.function_rename", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        auto current = projection_->function_at(command.function.entry);
        if (!current) {
            span.fail("Function rename target was not found");
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Cannot rename an unknown function"));
        }
        if (command.name.empty()) {
            span.fail("Function rename used an empty name");
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A function name cannot be empty",
                                                     "Provide a non-empty name and retry the rename."));
        }

        std::vector<core::events::EventDraft> drafts;
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto query = projection_->hypothesis_query();
        const auto eligible_values = query->eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        std::vector<core::FunctionBodyAddressRange> current_ranges;
        bool representable_ranges = true;
        for (const auto& range : current->body.ranges()) {
            if (range.start.space != current->key.entry.space || range.end.space != current->key.entry.space ||
                range.end.offset == std::numeric_limits<std::uint64_t>::max()) {
                representable_ranges = false;
                break;
            }
            current_ranges.push_back(core::FunctionBodyAddressRange{range.start.offset, range.end.offset + 1U});
        }

        std::vector<core::HypothesisRecord> body_candidates;
        if (representable_ranges && !current_ranges.empty())
            for (const auto& candidate_id : query->function_body_candidates_at(artifact_key, current->key.entry))
                if (eligible.contains(candidate_id))
                    if (const auto candidate = query->hypothesis(candidate_id);
                        candidate && candidate->identity.kind == "FunctionBodyHypothesis.v1") {
                        const auto payload =
                            core::decode_function_body_hypothesis_payload(candidate->identity.payload_key);
                        if (payload && payload->entry == current->key.entry && payload->body_ranges == current_ranges)
                            body_candidates.push_back(*candidate);
                    }

        std::optional<core::HypothesisRecord> selected_body;
        if (!body_candidates.empty()) {
            std::set<core::HypothesisId> current_name_owners;
            // A legacy name candidate can disambiguate equal body ranges that came from different decoder evidence.
            for (const auto& name_id : query->function_name_candidates_at(artifact_key, current->key.entry))
                if (const auto name = query->hypothesis(name_id);
                    name && name->identity.kind == "FunctionNameHypothesis.v1" &&
                    name->identity.payload_key == current->name && name->identity.required_references.size() == 1U &&
                    eligible.contains(name_id))
                    current_name_owners.insert(name->identity.required_references.front());

            std::vector<core::HypothesisRecord> name_matched_candidates;
            for (const auto& candidate : body_candidates)
                if (current_name_owners.contains(candidate.id))
                    name_matched_candidates.push_back(candidate);
            if (name_matched_candidates.size() == 1U)
                selected_body = name_matched_candidates.front();
            else if (body_candidates.size() == 1U)
                selected_body = body_candidates.front();
            else {
                span.fail("Rename target maps to multiple supported function bodies");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "The legacy function view does not identify one exact body candidate for this rename",
                    "Select the intended function-body candidate before assigning its name."));
            }
        }

        // Projects without a promoted candidate model keep the established durable function-event behavior.
        if (selected_body) {
            const auto name = core::HypothesisRecord::create(
                core::HypothesisIdentity{"FunctionNameHypothesis.v1",
                                         core::function_name_subject(artifact_key, current->key.entry),
                                         command.name,
                                         selected_body->identity.scope,
                                         {selected_body->id}});
            if (!query->hypothesis(name.id)) {
                auto name_event =
                    core::events::hypothesis_recorded(config_.id, name, request.correlation, command.source);
                if (!name_event) {
                    span.fail("Function name hypothesis failed validation");
                    return std::unexpected(name_event.error());
                }
                drafts.push_back(std::move(*name_event));
            }
            const auto recipe = core::DerivationRecord::create(name.id, "user-function-rename.v1:" + request.id.value(),
                                                               {}, selected_body->identity.scope);
            if (!query->derivation(recipe.id)) {
                auto recipe_event =
                    core::events::derivation_recorded(config_.id, recipe, request.correlation, command.source);
                if (!recipe_event) {
                    span.fail("Function name support recipe failed validation");
                    return std::unexpected(recipe_event.error());
                }
                drafts.push_back(std::move(*recipe_event));
            }
            const core::SupportActivationId activation_id{"user-function-rename:v1:" + request.id.value()};
            auto activation_event = core::events::support_activated(config_.id, recipe.id, activation_id,
                                                                    request.correlation, command.source);
            if (!activation_event) {
                span.fail("Function name support activation failed validation");
                return std::unexpected(activation_event.error());
            }
            drafts.push_back(std::move(*activation_event));
        }

        current->name = command.name;
        const auto body_authority =
            projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body);
        const auto draft = body_authority == core::contracts::SemanticAuthority::hypothesis
                               ? core::events::function_metadata_changed(config_.id, *current, request.correlation,
                                                                         command.source, request.id.value())
                               : core::events::function_state_changed(config_.id, *current, request.correlation,
                                                                      command.source, request.id.value());
        drafts.push_back(draft);
        const auto committed = commit(drafts, request.expected_revision);
        if (!committed) {
            span.fail("Function rename commit failed");
            return std::unexpected(committed.error());
        }
        span.attribute("recode.hypothesis.function_name_candidate_published", selected_body.has_value());
        span.result("renamed");
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{*current},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Persists a user-assigned function signature so subsequent decompilations receive the updated prototype.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::AssignFunctionSignature& command,
                   const core::contracts::CommandRequest& request) {
        auto current = projection_->function_at(command.function.entry);
        if (!current)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Cannot update an unknown function"));
        current->signature = command.signature;
        current->no_return = command.signature.no_return;
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto body_authority =
            projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body);
        const auto draft = body_authority == core::contracts::SemanticAuthority::hypothesis
                               ? core::events::function_metadata_changed(config_.id, *current, request.correlation,
                                                                         "user", request.id.value())
                               : core::events::function_state_changed(config_.id, *current, request.correlation, "user",
                                                                      request.id.value());
        const auto committed = commit(std::span{&draft, 1}, request.expected_revision);
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{*current},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Builds a hypothesis-ready proposal from a user function snapshot and exact retained decode bytes.
    /// @param function Function interpretation supplied to the user command.
    /// @param producer Stable command provenance attached to independent candidate support.
    /// @return Canonical pre-carving body proposal or a diagnostic when byte-level evidence is missing or conflicting.
    [[nodiscard]] core::Result<legacy::FunctionCandidateProposal>
    make_function_candidate_proposal(const core::FunctionSnapshot& function, std::string producer) const {
        if (function.body.empty() || function.instruction_starts.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A post-cut function body needs at least one body range and decoded instruction start",
                "Decode the intended function entry and include its exact instruction starts before creating it."));

        std::vector<legacy::AddressRange> ranges;
        ranges.reserve(function.body.ranges().size());
        for (const auto& range : function.body.ranges()) {
            if (range.start.space != function.key.entry.space || range.end.space != function.key.entry.space ||
                range.start.offset > range.end.offset || range.end.offset == std::numeric_limits<std::uint64_t>::max())
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "A post-cut function body contains an unrepresentable address range",
                                      "Keep every range in the function entry space and below the address-space end."));
            ranges.push_back(legacy::AddressRange{range.start.offset, range.end.offset});
        }

        auto starts = function.instruction_starts;
        std::ranges::sort(starts);
        starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
        std::set<std::uint64_t> requested_starts{starts.begin(), starts.end()};
        std::map<std::uint64_t, std::vector<std::uint8_t>> evidence_by_start;
        const auto add_evidence = [&](std::uint64_t start,
                                      const std::vector<std::uint8_t>& bytes) -> core::Result<void> {
            if (!requested_starts.contains(start) || bytes.empty())
                return {};
            const auto [found, inserted] = evidence_by_start.try_emplace(start, bytes);
            if (!inserted && found->second != bytes)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Available decoders disagree on exact bytes for a post-cut function instruction",
                    "Refresh the listing or select a body candidate whose instruction-byte evidence is consistent."));
            return {};
        };

        // Prefer committed listing rows, then reuse exact bytes already retained by supported body candidates.
        for (const auto& instruction : projection_->instructions())
            if (instruction.key.address.space == function.key.entry.space &&
                requested_starts.contains(instruction.key.address.offset) && instruction.length > 0U &&
                instruction.bytes.size() == instruction.length)
                if (const auto added = add_evidence(instruction.key.address.offset, instruction.bytes.values()); !added)
                    return std::unexpected(added.error());

        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto query = projection_->hypothesis_query();
        const auto eligible_values = query->eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        for (const auto& id : query->function_body_candidates_at(artifact_key, function.key.entry))
            if (eligible.contains(id))
                if (const auto record = query->hypothesis(id);
                    record && record->identity.kind == "FunctionBodyHypothesis.v1") {
                    const auto body = core::decode_function_body_hypothesis_payload(record->identity.payload_key);
                    if (!body || body->entry != function.key.entry)
                        continue;
                    for (const auto& evidence : body->instruction_evidence)
                        if (const auto added = add_evidence(evidence.start, evidence.bytes); !added)
                            return std::unexpected(added.error());
                }

        std::vector<core::FunctionInstructionEvidence> evidence;
        evidence.reserve(starts.size());
        for (const auto start : starts) {
            const auto bytes = evidence_by_start.find(start);
            if (bytes == evidence_by_start.end())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A post-cut function body is missing exact decoded bytes for an instruction start",
                    "Refresh the decoded listing or reuse a supported candidate that retains bytes for every start."));
            evidence.push_back(core::FunctionInstructionEvidence{start, bytes->second});
        }
        return legacy::FunctionCandidateProposal{
            function.key.entry.offset, function.name,       std::move(ranges),
            std::move(starts),         std::move(producer), "projected-listing-or-retained-candidate-bytes.v1",
            std::move(evidence)};
    }

    /// Routes a user-created body to hypotheses after its resource body-authority cut.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::CreateFunction& command, const core::contracts::CommandRequest& request) {
        telemetry::Span span{"project.hypothesis.function_create", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto body_authority =
            projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body);
        span.attribute("recode.semantic.function_body_authority",
                       body_authority == core::contracts::SemanticAuthority::hypothesis ? "hypothesis" : "legacy");
        std::vector<core::events::EventDraft> drafts;
        if (body_authority == core::contracts::SemanticAuthority::legacy) {
            drafts.push_back(core::events::function_state_changed(config_.id, command.function, request.correlation,
                                                                  "user", request.id.value()));
        } else {
            auto proposal =
                make_function_candidate_proposal(command.function, "user-create-function:" + request.id.value());
            if (!proposal) {
                span.fail("Post-cut function body did not carry complete candidate evidence");
                return std::unexpected(proposal.error());
            }
            const auto candidate_drafts = analysis::LegacyAnalysisAdapter::candidate_events(
                config_, std::span{&*proposal, 1U}, request.correlation);
            if (!candidate_drafts) {
                span.fail("Post-cut function candidate could not be encoded");
                return std::unexpected(candidate_drafts.error());
            }
            drafts.push_back(core::events::function_metadata_changed(config_.id, command.function, request.correlation,
                                                                     "user", request.id.value()));
            drafts.insert(drafts.end(), candidate_drafts->begin(), candidate_drafts->end());
            span.attribute("recode.hypothesis.function_candidate_event_count",
                           static_cast<std::int64_t>(candidate_drafts->size()));
        }
        const auto committed = commit(drafts, request.expected_revision);
        if (!committed) {
            span.fail("Function creation commit failed");
            return std::unexpected(committed.error());
        }
        span.result(body_authority == core::contracts::SemanticAuthority::hypothesis ? "candidate_added" : "created");
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{command.function},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Runs a selected decompilation synchronously when explicitly requested as an inline command.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::DecompileFunction& command, const core::contracts::CommandRequest& request) {
        auto result = decompile(command.function).get();
        if (!result)
            return std::unexpected(result.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::move(*result)},
                                                {},
                                                projection_->checkpoint(),
                                                {}};
    }

    /// Closes a session only after the command has passed through its owning project handler.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::CloseProject& /* Request to close this project session. */,
                   const core::contracts::CommandRequest& request) {
        close();
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::monostate{}},
                                                {},
                                                projection_->checkpoint(),
                                                {}};
    }

    /// The config associated with this project session.
    ProjectConfig config_;
    /// Mutex that protects the associated mutable state from concurrent access.
    mutable std::mutex mutex_;
    /// Serializes graph bundle commits from concurrent decompilation completions without serializing decompilation.
    mutable std::recursive_mutex graph_hypothesis_publication_mutex_;
    /// Mutable project state updated as events are committed.
    ProjectState state_;
    /// Worker pool that runs analysis and decompilation work for the project.
    std::shared_ptr<workers::WorkerPool> workers_;
    /// Event bus used to publish committed project changes.
    std::shared_ptr<event_bus::EventBus> bus_;
    /// Append-only event log that persists committed project changes.
    std::shared_ptr<event_store::AppendOnlyLog> log_;
    /// SQLite store that persists the current project projections.
    std::shared_ptr<storage::SqliteProjectionStore> projection_store_;
    /// Software-model projection updated by committed events.
    std::shared_ptr<projections::SoftwareModelProjection> projection_;
    /// Commit coordinator that serializes event and projection updates.
    projections::ProjectionCoordinator coordinator_;
    /// Registry used to look up project analyzers.
    std::shared_ptr<recode::runtime::analysis::AnalyzerRegistry> analyzer_registry_;
    /// Analysis scheduler that runs registered analyzers.
    recode::runtime::analysis::AnalysisScheduler scheduler_;
    /// PE loader used to materialize the primary binary.
    pe_service::PeLoaderService loader_;
    /// Binary image associated with the selected process or project.
    std::shared_ptr<pe_service::PeImage> image_;
    /// P-code decoder used to interpret instruction bytes.
    std::shared_ptr<sleigh_service::SleighService> decoder_;
    /// Decompiler service used to lift analyzed functions.
    std::shared_ptr<decompiler_service::DecompilerService> decompiler_;
    /// Architecture resolved for the active project image.
    std::shared_ptr<const core::ArchitectureDescription> architecture_;
    /// Next operation sequence number allocated by this project session.
    std::uint64_t next_operation_{1};
};

} // namespace recode::runtime::project
