// Module purpose: This module owns the runtime hypothesis registry: compact process-local handles, stable-ID
// deduplication, ownership and interval indexes, immutable derivation recipes, support activation/withdrawal, and a
// grounded eligibility view. Project events rebuild its state through copy-on-write projection epochs; legacy function
// and type snapshots remain compatibility adapters rather than a migrated semantic authority.
export module recode.runtime.hypotheses.store;

import std;
import recode.core;
import recode.core.condition_expression;
import recode.runtime.hypotheses.field_lift_validation;
import recode.runtime.telemetry;

export namespace recode::runtime::hypotheses {

/// Identifies a row in one registry epoch without becoming a durable semantic identity.
struct HypothesisHandle {
    /// Dense zero-based slot assigned by the owning registry.
    std::uint32_t slot{};
    /// Registry epoch that must match before the slot can be resolved.
    std::uint64_t epoch{};

    /// Compares handles as snapshot-local values.
    friend bool operator==(const HypothesisHandle&, const HypothesisHandle&) = default;
};

/// Provides a consistent, read-only registry epoch while preventing concurrent writers from publishing partial views.
class HypothesisReadView;

/// Owns immutable hypotheses and proof recipes while keeping support lifecycle separate from semantic identity.
/// The registry uses one writer lock and immutable-copy reads; handles are valid only for their captured epoch.
class HypothesisStore final {
private:
    /// Stores one body interval in the resource/space index with its prefix maximum for backward pruning.
    struct FunctionBodyIntervalIndexEntry final {
        /// Half-open body interval that makes the candidate visible at covered addresses.
        core::FunctionBodyAddressRange range;
        /// Immutable candidate identity returned by interval queries.
        core::HypothesisId hypothesis_id;
        /// Greatest end among this and all earlier starts, enabling safe backward-query termination.
        std::uint64_t prefix_max_end_exclusive{};
    };

    /// Partitions interval postings by exact resource identity and address-space name.
    using FunctionBodyIntervalPartition = std::pair<std::string, std::string>;

    /// Identifies one producer's independently replaceable publication partition.
    using ProducerPublicationKey = std::pair<std::string, std::string>;

    /// Retains the last completed producer output even after individual support tags later become ineligible.
    struct ProducerPublicationState final {
        /// Semantic rule/build/configuration version of the last completed run.
        std::string producer_version;
        /// Fingerprint of the complete input read set used by that run.
        std::string read_set_fingerprint;
        /// Exact support tags emitted by that run, ordered by derivation identity.
        std::vector<core::events::HypothesisSupportActivation> activations;
    };

    /// Counts proof-closure work already visited by one eligibility computation without repeating the query.
    struct GroundedSupportSummary final {
        /// Active recipes considered before scope filtering.
        std::size_t active_recipe_count{};
        /// Recipes without a live support activation.
        std::size_t inactive_recipe_count{};
        /// Active recipes excluded by the requested scope.
        std::size_t scope_filtered_recipe_count{};
        /// Whether the caller restricted support to one exact applicability scope.
        bool scope_filter_applied{};
        /// Active scoped recipes whose conclusion row was absent from the pinned registry epoch.
        std::size_t missing_conclusion_count{};
        /// In-scope active recipes that ground a conclusion without dependencies.
        std::size_t root_recipe_count{};
        /// Dependency edges visited while building the grounded closure.
        std::size_t dependency_edge_count{};
        /// Recipes left with at least one dependency outside the grounded closure.
        std::size_t remaining_unsatisfied_recipe_count{};
        /// Total mandatory dependencies remaining across ungrounded recipes.
        std::size_t remaining_unsatisfied_dependency_count{};
        /// Number of unique grounded conclusions after the queue reaches its fixed point.
        std::size_t grounded_conclusion_count{};
        /// Capped root conclusion identities included only when hypothesis TRACE is enabled.
        std::vector<std::string> root_samples;
        /// Capped ungrounded recipe identities included only when hypothesis TRACE is enabled.
        std::vector<std::string> unsatisfied_recipe_samples;
    };

public:
    /// Acquires one stable registry view for multi-query operations such as local resolution.
    /// @return Move-only view that holds the registry's shared lock until it is destroyed.
    [[nodiscard]] HypothesisReadView read_view() const;

    /// Clones the complete immutable registry state for transactional projection staging.
    /// @return Independent registry with identical records, support tags, indexes, and handle epoch.
    [[nodiscard]] std::shared_ptr<HypothesisStore> clone() const {
        auto result = std::make_shared<HypothesisStore>();
        std::shared_lock lock(mutex_);
        result->hypotheses_ = hypotheses_;
        result->slots_by_id_ = slots_by_id_;
        result->by_subject_ = by_subject_;
        result->by_kind_ = by_kind_;
        result->same_type_by_occurrence_ = same_type_by_occurrence_;
        result->abi_endpoints_by_node_ = abi_endpoints_by_node_;
        result->function_entry_types_by_node_ = function_entry_types_by_node_;
        result->function_body_intervals_ = function_body_intervals_;
        result->required_users_ = required_users_;
        result->derivations_ = derivations_;
        result->derivation_slots_ = derivation_slots_;
        result->derivations_by_conclusion_ = derivations_by_conclusion_;
        result->recipe_dependents_ = recipe_dependents_;
        result->activation_derivations_ = activation_derivations_;
        result->active_activations_ = active_activations_;
        result->withdrawn_activations_ = withdrawn_activations_;
        result->producer_publication_sets_ = producer_publication_sets_;
        result->producer_activation_owners_ = producer_activation_owners_;
        result->handle_epoch_ = handle_epoch_;
        return result;
    }

    /// Registers an immutable proposition or returns the handle of an identical existing proposition.
    /// @param record Proposition whose canonical identity and required owners are validated before publication.
    /// @return Stable registry handle, or a diagnostic for malformed identity, collision, missing owner, or capacity
    /// exhaustion.
    [[nodiscard]] core::Result<HypothesisHandle> add_hypothesis(core::HypothesisRecord record) {
        telemetry::Span span{"hypothesis.registry.add", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        // Stable IDs are useful trace metadata for finding one proposition across replay and queries; raw payloads stay
        // private.
        const auto telemetry_kind = record.identity.kind.substr(0U, 128U);
        const auto telemetry_payload_bytes = static_cast<std::int64_t>(record.identity.payload_key.size());
        const auto telemetry_owner_count = static_cast<std::int64_t>(record.identity.required_references.size());
        const auto telemetry_id = record.id.value();
        const auto telemetry_subject = record.identity.subject.value();
        const auto telemetry_scope = record.identity.scope.value();
        span.attribute("recode.hypothesis.kind", telemetry_kind);
        span.attribute("recode.hypothesis.id", telemetry_id);
        span.attribute("recode.hypothesis.subject", telemetry_subject);
        span.attribute("recode.hypothesis.scope", telemetry_scope);
        span.attribute("recode.hypothesis.payload_bytes", telemetry_payload_bytes);
        span.attribute("recode.hypothesis.required_owner_count", telemetry_owner_count);
        if (telemetry::enabled(telemetry::Severity::trace, "hypothesis")) {
            std::vector<telemetry::Field> fields{
                telemetry::Field{"recode.hypothesis.id", telemetry_id},
                telemetry::Field{"recode.hypothesis.kind", telemetry_kind},
                telemetry::Field{"recode.hypothesis.subject", telemetry_subject},
                telemetry::Field{"recode.hypothesis.scope", telemetry_scope},
                telemetry::Field{"recode.hypothesis.payload_bytes", telemetry_payload_bytes},
                telemetry::Field{"recode.hypothesis.required_owner_count", telemetry_owner_count}};
            constexpr std::size_t maximum_logged_owners = 16U;
            const auto owner_count = std::min(record.identity.required_references.size(), maximum_logged_owners);
            for (std::size_t index = 0U; index < owner_count; ++index)
                fields.emplace_back("recode.hypothesis.required_owner." + std::to_string(index),
                                    record.identity.required_references[index].value());
            fields.emplace_back("recode.hypothesis.required_owner_list_truncated",
                                record.identity.required_references.size() > maximum_logged_owners);
            telemetry::log(telemetry::Severity::trace, "hypothesis", "Hypothesis registration validation started",
                           fields);
        }
        std::unique_lock lock(mutex_);

        if (record.id.empty() || record.identity.kind.empty() || record.identity.subject.empty()) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "A hypothesis requires a stable ID, kind, and subject",
                                                 "Provide a versioned kind name and stable subject anchor.");
            span.fail("Hypothesis identity is incomplete");
            return std::unexpected(error);
        }
        std::ranges::sort(record.identity.required_references);
        record.identity.required_references.erase(
            std::unique(record.identity.required_references.begin(), record.identity.required_references.end()),
            record.identity.required_references.end());
        const auto expected_key = core::canonical_hypothesis_key(record.identity);
        if (record.canonical_key != expected_key) {
            const auto error =
                core::Error::make(core::DiagnosticCode::event_corrupt,
                                  "A hypothesis record's stored canonical key disagrees with its decoded fields",
                                  "Regenerate the record from its decoded fields or inspect the persisted event.");
            span.fail("Hypothesis canonical key verification failed");
            return std::unexpected(error);
        }
        std::optional<core::FunctionBodySubject> body_subject;
        std::optional<core::FunctionBodyHypothesisPayload> body_payload;
        std::optional<core::HighControlFlowGraphPayload> high_cfg_payload;
        std::optional<core::FunctionDataFlowGraphPayload> data_flow_payload;
        std::optional<core::ConditionExpressionExtraction> condition_expression_payload;
        std::optional<core::ConditionEdgeGuardHypothesisPayload> condition_edge_guard_payload;
        std::optional<core::CallTargetHypothesisPayload> call_target_payload;
        std::optional<core::AbiCallEndpointBindingHypothesisPayload> call_endpoint_payload;
        std::optional<core::AbiCallReturnEndpointBindingHypothesisPayload> call_return_endpoint_payload;
        std::optional<core::TypeAggregateHypothesisPayload> type_aggregate_payload;
        std::optional<core::SameTypeHypothesisPayload> same_type_payload;
        if (record.identity.kind == core::struct_field_hypothesis_kind) {
            const auto payload = core::decode_struct_field_hypothesis_payload(record.identity.payload_key);
            const auto typed_record = core::validate_struct_field_hypothesis_record(record);
            if (!payload || !typed_record) {
                span.fail("StructField proposition failed typed payload or stable-owner validation");
                return std::unexpected(!payload ? payload.error() : typed_record.error());
            }
            const auto context = payload->condition_context.value();
            if (context.starts_with(core::abi_call_endpoint_pointee_same_type_context_prefix)) {
                const core::HypothesisId endpoint_id{
                    context.substr(core::abi_call_endpoint_pointee_same_type_context_prefix.size())};
                const auto endpoint_slot = slots_by_id_.find(endpoint_id);
                if (endpoint_id.empty() || endpoint_slot == slots_by_id_.end() ||
                    hypotheses_[endpoint_slot->second].identity.kind != core::abi_call_endpoint_hypothesis_kind ||
                    hypotheses_[endpoint_slot->second].identity.scope != record.identity.scope) {
                    span.fail("Call-scoped StructField has no registered exact ABI endpoint");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI-derived field proposition must follow its exact scoped call endpoint"));
                }
                const auto& endpoint_record = hypotheses_[endpoint_slot->second];
                const auto endpoint =
                    core::decode_abi_call_endpoint_hypothesis_payload(endpoint_record.identity.payload_key);
                const auto graph_slot =
                    endpoint ? slots_by_id_.find(endpoint->callee_data_flow_id) : slots_by_id_.end();
                if (!endpoint || graph_slot == slots_by_id_.end() ||
                    hypotheses_[graph_slot->second].identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                    hypotheses_[graph_slot->second].identity.scope != record.identity.scope) {
                    span.fail("Call-scoped StructField is missing its exact scoped callee DFG");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI-derived field proposition must use the endpoint's exact callee graph"));
                }
                const auto graph =
                    core::decode_function_data_flow_graph_payload(hypotheses_[graph_slot->second].identity.payload_key);
                if (!graph) {
                    span.fail("Call-scoped StructField DFG failed typed decoding");
                    return std::unexpected(graph.error());
                }
                if (const auto reproduced = core::validate_abi_call_endpoint_struct_field_hypothesis_against_graph(
                        record, endpoint_id, *endpoint, *graph, record.identity.scope);
                    !reproduced) {
                    span.fail("Call-scoped StructField failed exact access and pointee re-derivation");
                    return std::unexpected(reproduced.error());
                }
            }
        }
        if (record.identity.kind == core::array_field_hypothesis_kind) {
            const auto payload = core::decode_array_field_hypothesis_payload(record.identity.payload_key);
            const auto typed_record = core::validate_array_field_hypothesis_record(record);
            if (!payload || !typed_record) {
                span.fail("ArrayField proposition failed typed payload or stable-subject validation");
                return std::unexpected(!payload ? payload.error() : typed_record.error());
            }
            const auto context = payload->condition_context.value();
            if (context.starts_with(core::abi_call_endpoint_pointee_same_type_context_prefix)) {
                const core::HypothesisId endpoint_id{
                    context.substr(core::abi_call_endpoint_pointee_same_type_context_prefix.size())};
                const auto endpoint_slot = slots_by_id_.find(endpoint_id);
                if (endpoint_id.empty() || endpoint_slot == slots_by_id_.end() ||
                    hypotheses_[endpoint_slot->second].identity.kind != core::abi_call_endpoint_hypothesis_kind ||
                    hypotheses_[endpoint_slot->second].identity.scope != record.identity.scope) {
                    span.fail("ArrayField proposition has no registered exact ABI endpoint");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI-derived array proposition must follow its exact scoped call endpoint"));
                }
                const auto& endpoint_record = hypotheses_[endpoint_slot->second];
                const auto endpoint =
                    core::decode_abi_call_endpoint_hypothesis_payload(endpoint_record.identity.payload_key);
                const auto graph_slot = endpoint ? slots_by_id_.find(endpoint->callee_data_flow_id) : slots_by_id_.end();
                if (!endpoint || graph_slot == slots_by_id_.end() ||
                    hypotheses_[graph_slot->second].identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                    hypotheses_[graph_slot->second].identity.scope != record.identity.scope) {
                    span.fail("ArrayField proposition lacks its exact scoped callee DFG");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI-derived array proposition must use the endpoint's exact callee DFG"));
                }
                const auto graph = core::decode_function_data_flow_graph_payload(
                    hypotheses_[graph_slot->second].identity.payload_key);
                if (!graph) {
                    span.fail("ArrayField endpoint DFG failed typed decoding");
                    return std::unexpected(graph.error());
                }
                if (const auto reproduced = core::validate_abi_call_endpoint_array_field_hypothesis_against_graph(
                        record, endpoint_id, *endpoint, *graph, record.identity.scope);
                    !reproduced) {
                    span.fail("ArrayField proposition failed exact endpoint access and pointee re-derivation");
                    return std::unexpected(reproduced.error());
                }
            } else if (context.starts_with(core::function_entry_array_field_context_prefix)) {
                const auto owners = core::decode_function_entry_array_field_context(payload->condition_context);
                if (!owners) {
                    span.fail("Function-entry ArrayField context failed typed owner decoding");
                    return std::unexpected(owners.error());
                }
                const auto body_slot = slots_by_id_.find(owners->first);
                const auto graph_slot = slots_by_id_.find(owners->second);
                if (body_slot == slots_by_id_.end() || graph_slot == slots_by_id_.end() ||
                    hypotheses_[body_slot->second].identity.kind != "FunctionBodyHypothesis.v1" ||
                    hypotheses_[graph_slot->second].identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                    hypotheses_[body_slot->second].identity.scope != record.identity.scope ||
                    hypotheses_[graph_slot->second].identity.scope != record.identity.scope ||
                    hypotheses_[graph_slot->second].identity.subject != hypotheses_[body_slot->second].identity.subject ||
                    !std::ranges::contains(hypotheses_[graph_slot->second].identity.required_references,
                                           hypotheses_[body_slot->second].id)) {
                    span.fail("Function-entry ArrayField has no exact scoped body and DFG owners");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A function-entry array proposition requires its exact same-scope body and DFG"));
                }
                const auto& body_record = hypotheses_[body_slot->second];
                const auto& graph_record = hypotheses_[graph_slot->second];
                const auto cfg_owner = std::ranges::find_if(graph_record.identity.required_references,
                                                             [&](const auto& reference) {
                    const auto slot = slots_by_id_.find(reference);
                    return slot != slots_by_id_.end() &&
                           hypotheses_[slot->second].identity.kind == core::high_control_flow_graph_hypothesis_kind;
                });
                if (cfg_owner == graph_record.identity.required_references.end()) {
                    span.fail("Function-entry ArrayField DFG has no exact CFG owner");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A function-entry array proposition requires the DFG's exact CFG owner"));
                }
                const auto& cfg_record = hypotheses_[slots_by_id_.at(*cfg_owner)];
                if (cfg_record.identity.scope != record.identity.scope ||
                    cfg_record.identity.subject != body_record.identity.subject) {
                    span.fail("Function-entry ArrayField CFG owner has a different scope or body subject");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A function-entry array proposition must use its body's same-scope CFG"));
                }
                const auto body =
                    core::decode_function_body_hypothesis_payload(body_record.identity.payload_key);
                const auto graph =
                    core::decode_function_data_flow_graph_payload(graph_record.identity.payload_key);
                const auto cfg = core::decode_high_control_flow_graph_payload(cfg_record.identity.payload_key);
                if (!body || !graph || !cfg) {
                    span.fail("Function-entry ArrayField owner payload failed typed decoding");
                    return std::unexpected(!body ? body.error() : !graph ? graph.error() : cfg.error());
                }
                if (const auto reproduced = core::validate_function_entry_array_field_hypothesis_against_graph(
                        record, body_record.id, *body, graph_record.id, *cfg, *graph, record.identity.scope);
                    !reproduced) {
                    span.fail("Function-entry ArrayField failed exact ABI-slot access re-derivation");
                    return std::unexpected(reproduced.error());
                }
            } else {
                span.fail("ArrayField proposition is outside its registered producer contexts");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "An array-field proposition requires an exact endpoint or function-entry producer context"));
            }
        }
        if (record.identity.kind == core::type_aggregate_hypothesis_kind) {
            const auto decoded = core::decode_type_aggregate_hypothesis_payload(record.identity.payload_key);
            if (!decoded || record.identity.required_references != decoded->field_hypothesis_ids) {
                span.fail("TypeAggregate proposition payload or exact field-owner list failed validation");
                return std::unexpected(
                    decoded
                        ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                            "A TypeAggregate must require exactly its named StructField propositions")
                        : decoded.error());
            }
            type_aggregate_payload = *decoded;
            span.attribute("recode.hypothesis.aggregate.field_count",
                           static_cast<std::int64_t>(decoded->field_hypothesis_ids.size()));
            span.attribute("recode.hypothesis.aggregate.completeness", "partial");
        }
        if (record.identity.kind == core::same_type_hypothesis_kind) {
            const auto decoded = core::decode_same_type_hypothesis_record(record, false);
            if (!decoded) {
                span.fail("SameType proposition failed typed identity validation");
                return std::unexpected(decoded.error());
            }
            same_type_payload = decoded->payload;
            const auto context = same_type_payload->condition_context.value();
            if (context.starts_with(core::abi_call_endpoint_pointee_same_type_context_prefix)) {
                const core::HypothesisId endpoint_id{
                    context.substr(core::abi_call_endpoint_pointee_same_type_context_prefix.size())};
                const auto endpoint_slot = slots_by_id_.find(endpoint_id);
                if (endpoint_id.empty() || endpoint_slot == slots_by_id_.end() ||
                    hypotheses_[endpoint_slot->second].identity.kind != core::abi_call_endpoint_hypothesis_kind) {
                    span.fail("Call-scoped SameType has no registered ABI endpoint");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI pointee SameType relation must be registered after its exact call endpoint"));
                }
                const auto& endpoint_record = hypotheses_[endpoint_slot->second];
                const auto endpoint =
                    core::decode_abi_call_endpoint_hypothesis_payload(endpoint_record.identity.payload_key);
                const auto caller_body_slot =
                    endpoint ? slots_by_id_.find(endpoint->caller_body_id) : slots_by_id_.end();
                const auto caller_graph_slot =
                    endpoint ? slots_by_id_.find(endpoint->caller_data_flow_id) : slots_by_id_.end();
                const auto callee_graph_slot =
                    endpoint ? slots_by_id_.find(endpoint->callee_data_flow_id) : slots_by_id_.end();
                if (!endpoint || caller_body_slot == slots_by_id_.end() || caller_graph_slot == slots_by_id_.end() ||
                    callee_graph_slot == slots_by_id_.end() ||
                    hypotheses_[caller_body_slot->second].identity.kind != "FunctionBodyHypothesis.v1" ||
                    hypotheses_[caller_graph_slot->second].identity.kind !=
                        core::function_data_flow_graph_hypothesis_kind ||
                    hypotheses_[callee_graph_slot->second].identity.kind !=
                        core::function_data_flow_graph_hypothesis_kind ||
                    hypotheses_[caller_body_slot->second].identity.scope != record.identity.scope ||
                    hypotheses_[caller_graph_slot->second].identity.scope != record.identity.scope ||
                    hypotheses_[callee_graph_slot->second].identity.scope != record.identity.scope ||
                    endpoint_record.identity.scope != record.identity.scope) {
                    span.fail("Call-scoped SameType is missing its exact endpoint owners or scope");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI pointee SameType relation must use its exact endpoint, caller body, and scoped DFGs"));
                }
                const auto caller_body = core::decode_function_body_hypothesis_payload(
                    hypotheses_[caller_body_slot->second].identity.payload_key);
                const auto caller_graph = core::decode_function_data_flow_graph_payload(
                    hypotheses_[caller_graph_slot->second].identity.payload_key);
                const auto callee_graph = core::decode_function_data_flow_graph_payload(
                    hypotheses_[callee_graph_slot->second].identity.payload_key);
                if (!caller_body || !caller_graph || !callee_graph) {
                    span.fail("Call-scoped SameType owner payload failed typed decoding");
                    return std::unexpected(!caller_body    ? caller_body.error()
                                           : !caller_graph ? caller_graph.error()
                                                           : callee_graph.error());
                }
                const auto caller_expected = core::derive_abi_call_endpoint_caller_pointee_same_type(
                    endpoint_id, *endpoint, endpoint->caller_body_id, *caller_body, *caller_graph,
                    record.identity.scope);
                const auto callee_expected = core::derive_abi_call_endpoint_pointee_same_type(
                    endpoint_id, *endpoint, *callee_graph, record.identity.scope);
                if (!caller_expected || !callee_expected) {
                    span.fail("Call-scoped SameType pointer-use re-derivation failed");
                    return std::unexpected(!caller_expected ? caller_expected.error() : callee_expected.error());
                }
                /// Matches one independently recomputed side against the immutable SameType proposition.
                /// @param expected Optional relation derived from the exact caller or callee graph evidence.
                /// @return True only when both the canonical bytes and typed identity are exactly the published row.
                const auto matches_record = [&](const auto& expected) {
                    return expected.has_value() && expected->hypothesis.canonical_key == record.canonical_key &&
                           expected->hypothesis.identity == record.identity;
                };
                if (!matches_record(*caller_expected) && !matches_record(*callee_expected)) {
                    span.fail("Call-scoped SameType failed exact caller- or callee-side pointer-use re-derivation");
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::resource_mismatch,
                                          "An ABI pointee SameType payload differs from the exact endpoint evidence"));
                }
            }
        }
        if (record.identity.kind == "FunctionBodyHypothesis.v1") {
            const auto decoded_subject = core::decode_function_body_subject(record.identity.subject);
            if (!decoded_subject) {
                span.fail("Function-body subject validation failed");
                return std::unexpected(decoded_subject.error());
            }
            const auto decoded_payload = core::decode_function_body_hypothesis_payload(record.identity.payload_key);
            if (!decoded_payload) {
                span.fail("Function-body payload validation failed");
                return std::unexpected(decoded_payload.error());
            }
            if (decoded_subject->entry != decoded_payload->entry) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A function-body hypothesis payload entry disagrees with its stable subject",
                    "Regenerate the candidate from its canonical resource, address-space, and entry fields.");
                span.fail("Function-body subject and payload disagree");
                return std::unexpected(error);
            }
            body_subject = *decoded_subject;
            body_payload = *decoded_payload;
        }
        if (record.identity.kind == core::high_control_flow_graph_hypothesis_kind) {
            const auto decoded = core::decode_high_control_flow_graph_payload(record.identity.payload_key);
            if (!decoded || record.identity.required_references.size() != 1U) {
                span.fail("High CFG payload or exact owner validation failed");
                return std::unexpected(
                    decoded ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                "A High CFG must reference exactly one function-body hypothesis")
                            : decoded.error());
            }
            high_cfg_payload = *decoded;
        }
        if (record.identity.kind == core::function_data_flow_graph_hypothesis_kind) {
            const auto decoded = core::decode_function_data_flow_graph_payload(record.identity.payload_key);
            if (!decoded || record.identity.required_references.size() != 2U) {
                span.fail("DFG payload or exact owner validation failed");
                return std::unexpected(
                    decoded ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                "A DFG must reference one body and one exact High CFG hypothesis")
                            : decoded.error());
            }
            data_flow_payload = *decoded;
        }
        if (record.identity.kind == core::condition_expression_hypothesis_kind) {
            const auto decoded = core::decode_condition_expression_extraction(record.identity.payload_key);
            if (!decoded || record.identity.required_references.size() != 1U ||
                record.identity.required_references.front() != decoded->graph_id) {
                span.fail("Condition-expression payload or exact DFG reference validation failed");
                return std::unexpected(
                    decoded ? core::Error::make(
                                  core::DiagnosticCode::event_corrupt,
                                  "A condition expression must reference exactly the DFG named in its payload")
                            : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                "A condition-expression hypothesis contains an invalid typed payload"));
            }
            condition_expression_payload = *decoded;
        }
        if (record.identity.kind == core::condition_edge_guard_hypothesis_kind) {
            const auto decoded = core::decode_condition_edge_guard_payload(record.identity.payload_key);
            std::vector<core::HypothesisId> expected_references;
            if (decoded) {
                expected_references = {decoded->cfg_id, decoded->dfg_id};
                if (decoded->condition_hypothesis_id)
                    expected_references.push_back(*decoded->condition_hypothesis_id);
                std::ranges::sort(expected_references);
            }
            if (!decoded || record.identity.required_references != expected_references) {
                span.fail("Condition edge guard payload or exact graph references failed validation");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A condition edge guard must reference exactly its CFG, DFG, and optional source condition"));
            }
            condition_edge_guard_payload = *decoded;
        }
        if (record.identity.kind == core::call_target_hypothesis_kind) {
            const auto decoded = core::decode_call_target_hypothesis_payload(record.identity.payload_key);
            if (!decoded || record.identity.required_references != core::call_target_required_references(*decoded) ||
                record.identity.subject != core::call_target_subject(decoded->caller_body_id, decoded->call_site,
                                                                     decoded->raw_call_observation_index,
                                                                     decoded->high_operation_id,
                                                                     decoded->high_target_value_id)) {
                span.fail("Call-target proposition payload, subject, or exact owner references failed validation");
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "A call-target hypothesis must identify its canonical "
                                                         "callsite subject and exact caller/target owners"));
            }
            call_target_payload = *decoded;
        }
        if (record.identity.kind == core::abi_call_endpoint_hypothesis_kind) {
            const auto decoded = core::decode_abi_call_endpoint_hypothesis_payload(record.identity.payload_key);
            if (!decoded ||
                record.identity.required_references != core::abi_call_endpoint_required_references(*decoded) ||
                record.identity.subject !=
                    core::abi_call_endpoint_subject(decoded->call_target_hypothesis_id, decoded->candidate.profile_id,
                                                    decoded->candidate.ordinal, decoded->candidate.value_class)) {
                span.fail(
                    "ABI call-endpoint proposition payload, subject, or exact owner references failed validation");
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "An ABI call-endpoint hypothesis must identify its canonical "
                                                         "call-target and ABI-position subject"));
            }
            call_endpoint_payload = *decoded;
        }
        if (record.identity.kind == core::abi_call_return_endpoint_hypothesis_kind) {
            const auto decoded = core::decode_abi_call_return_endpoint_hypothesis_payload(record.identity.payload_key);
            if (!decoded ||
                record.identity.required_references != core::abi_call_return_endpoint_required_references(*decoded) ||
                record.identity.subject !=
                    core::abi_call_return_endpoint_subject(decoded->call_target_hypothesis_id, decoded->candidate)) {
                span.fail("ABI call-return proposition payload, subject, or exact owners failed validation");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A call-return endpoint must identify its canonical direct-call and return-use subject"));
            }
            call_return_endpoint_payload = *decoded;
        }
        if (record.identity.kind == "FunctionNameHypothesis.v1" ||
            record.identity.kind == "FunctionSelectionPreference.v1") {
            const auto decoded_subject = record.identity.kind == "FunctionNameHypothesis.v1"
                                             ? core::decode_function_name_subject(record.identity.subject)
                                             : core::decode_function_selection_subject(record.identity.subject);
            if (!decoded_subject || record.identity.required_references.size() != 1U) {
                span.fail("Function candidate owner validation failed");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A function name or selection preference must identify one canonical function-body owner"));
            }

            // Name and selection facts are scoped to one exact body candidate, so they cannot float between
            // overlapping alternatives after discovery or support withdrawal.
            const auto owner_slot = slots_by_id_.find(record.identity.required_references.front());
            if (owner_slot != slots_by_id_.end()) {
                const auto& owner = hypotheses_[owner_slot->second];
                const bool selection_preference = record.identity.kind == "FunctionSelectionPreference.v1";
                const auto expected_subject =
                    core::function_body_subject(decoded_subject->resource_identity, decoded_subject->entry);
                if (owner.identity.kind != "FunctionBodyHypothesis.v1" || owner.identity.subject != expected_subject ||
                    owner.identity.scope != record.identity.scope ||
                    (selection_preference && record.identity.payload_key != owner.id.value())) {
                    span.fail("Function candidate owner did not match its entry or scope");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A function name or selection preference disagrees with its exact body owner or resource scope",
                        "Use the canonical entry subject and reference the body hypothesis for that same resource."));
                }
            }
        }
        if (const auto existing = slots_by_id_.find(record.id); existing != slots_by_id_.end()) {
            const auto& stored = hypotheses_[existing->second];
            if (stored.canonical_key != expected_key) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict, "A stable hypothesis ID maps to different canonical content",
                    "Keep both records quarantined and investigate the identity digest or event payload.");
                span.fail("Hypothesis ID collision rejected");
                telemetry::log(
                    telemetry::Severity::error, "hypothesis", "Rejected a hypothesis ID collision",
                    std::array{
                        telemetry::Field{"recode.hypothesis.id", telemetry_id},
                        telemetry::Field{"recode.hypothesis.kind", telemetry_kind},
                        telemetry::Field{"recode.hypothesis.subject", telemetry_subject},
                        telemetry::Field{"recode.error.code",
                                         static_cast<std::int64_t>(core::DiagnosticCode::conflict)},
                        telemetry::Field{"recode.error.message",
                                         std::string{"Stable hypothesis ID maps to different canonical content"}}});
                return std::unexpected(error);
            }
            span.attribute("recode.hypothesis.registration_outcome", "duplicate");
            span.result("duplicate");
            telemetry::log(
                telemetry::Severity::debug, "hypothesis", "Reused an existing immutable hypothesis",
                std::array{telemetry::Field{"recode.hypothesis.kind", telemetry_kind},
                           telemetry::Field{"recode.hypothesis.id", telemetry_id},
                           telemetry::Field{"recode.hypothesis.subject", telemetry_subject},
                           telemetry::Field{"recode.hypothesis.scope", telemetry_scope},
                           telemetry::Field{"recode.hypothesis.payload_bytes", telemetry_payload_bytes},
                           telemetry::Field{"recode.hypothesis.required_owner_count", telemetry_owner_count}});
            return HypothesisHandle{existing->second, handle_epoch_};
        }

        if (core::hypothesis_id_for(expected_key) != record.id) {
            const auto error =
                core::Error::make(core::DiagnosticCode::event_corrupt,
                                  "A hypothesis record has an ID that does not match its canonical content",
                                  "Regenerate the record from its decoded fields or inspect the persisted event.");
            span.fail("Hypothesis identity verification failed");
            return std::unexpected(error);
        }
        for (const auto& owner : record.identity.required_references) {
            if (!slots_by_id_.contains(owner)) {
                const auto error =
                    core::Error::make(core::DiagnosticCode::resource_mismatch,
                                      "A hypothesis requires an owner or reference that is not registered",
                                      "Register the exact referenced hypothesis before publishing this record.");
                span.fail("Required hypothesis reference is missing");
                return std::unexpected(error);
            }
        }
        if (type_aggregate_payload) {
            std::vector<core::HypothesisRecord> field_records;
            field_records.reserve(type_aggregate_payload->field_hypothesis_ids.size());
            for (const auto& field_id : type_aggregate_payload->field_hypothesis_ids) {
                const auto& field_record = hypotheses_[slots_by_id_.at(field_id)];
                if (field_record.identity.kind != core::struct_field_hypothesis_kind) {
                    span.fail("TypeAggregate field owner has the wrong hypothesis kind");
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::resource_mismatch,
                                          "An aggregate can require only typed StructField hypotheses"));
                }
                field_records.push_back(field_record);
            }
            if (const auto valid = core::validate_type_aggregate_hypothesis_record({record, field_records}); !valid) {
                span.fail("TypeAggregate fields failed scope, unconditionality, route, or overlap validation");
                return std::unexpected(valid.error());
            }
        }
        if (high_cfg_payload) {
            const auto& owner = hypotheses_[slots_by_id_.at(record.identity.required_references.front())];
            if (owner.identity.kind != "FunctionBodyHypothesis.v1" ||
                owner.identity.subject != record.identity.subject || owner.identity.scope != record.identity.scope) {
                span.fail("High CFG mandatory function owner is inconsistent");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A High CFG must have the exact function-body candidate as its sole mandatory owner"));
            }
        }
        if (data_flow_payload) {
            const core::HypothesisRecord* body_owner{};
            const core::HypothesisRecord* cfg_owner{};
            for (const auto& reference : record.identity.required_references) {
                const auto& owner = hypotheses_[slots_by_id_.at(reference)];
                if (owner.identity.kind == "FunctionBodyHypothesis.v1")
                    body_owner = &owner;
                else if (owner.identity.kind == core::high_control_flow_graph_hypothesis_kind)
                    cfg_owner = &owner;
            }
            if (body_owner == nullptr || cfg_owner == nullptr ||
                body_owner->identity.subject != record.identity.subject ||
                cfg_owner->identity.subject != record.identity.subject ||
                body_owner->identity.scope != record.identity.scope ||
                cfg_owner->identity.scope != record.identity.scope ||
                cfg_owner->identity.required_references != std::vector<core::HypothesisId>{body_owner->id}) {
                span.fail("DFG mandatory function or High CFG owner is inconsistent");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::resource_mismatch,
                                      "A DFG must require the same exact function body that owns its High CFG"));
            }
            const auto cfg_payload = core::decode_high_control_flow_graph_payload(cfg_owner->identity.payload_key);
            if (!cfg_payload) {
                span.fail("DFG High CFG owner payload is invalid");
                return std::unexpected(cfg_payload.error());
            }
            if (const auto paired = core::validate_high_pcode_graph_bundle(*cfg_payload, *data_flow_payload); !paired) {
                span.fail("DFG payload does not match its exact High CFG owner");
                return std::unexpected(paired.error());
            }
        }
        if (condition_expression_payload) {
            const auto& reference = record.identity.required_references.front();
            const auto& owner = hypotheses_[slots_by_id_.at(reference)];
            if (owner.identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                owner.identity.subject != record.identity.subject || owner.identity.scope != record.identity.scope) {
                span.fail("Condition expression does not belong to the exact subject-scoped DFG");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A condition-expression hypothesis must be owned by one DFG with the same subject and scope"));
            }
            const auto owner_graph = core::decode_function_data_flow_graph_payload(owner.identity.payload_key);
            if (!owner_graph) {
                span.fail("Condition-expression DFG owner payload is invalid");
                return std::unexpected(owner_graph.error());
            }
            if (const auto observations =
                    core::validate_condition_expression_against_graph(*condition_expression_payload, *owner_graph);
                !observations) {
                span.fail("Condition expression references observations absent from its DFG owner");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A condition expression references a value, LOAD, or width absent from its exact DFG owner"));
            }
        }
        if (condition_edge_guard_payload) {
            const auto& guard = *condition_edge_guard_payload;
            const auto cfg_slot = slots_by_id_.find(guard.cfg_id);
            const auto dfg_slot = slots_by_id_.find(guard.dfg_id);
            if (cfg_slot == slots_by_id_.end() || dfg_slot == slots_by_id_.end()) {
                span.fail("Condition edge guard graph owners are unavailable");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A condition edge guard must be owned by its already registered exact CFG and DFG"));
            }
            const auto& cfg_owner = hypotheses_[cfg_slot->second];
            const auto& dfg_owner = hypotheses_[dfg_slot->second];
            if (cfg_owner.identity.kind != core::high_control_flow_graph_hypothesis_kind ||
                dfg_owner.identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                cfg_owner.identity.subject != record.identity.subject ||
                dfg_owner.identity.subject != record.identity.subject ||
                cfg_owner.identity.scope != record.identity.scope ||
                dfg_owner.identity.scope != record.identity.scope ||
                std::ranges::find(dfg_owner.identity.required_references, guard.cfg_id) ==
                    dfg_owner.identity.required_references.end()) {
                span.fail("Condition edge guard is not tied to the same exact subject-scoped graph pair");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A condition edge guard must reference a CFG and DFG paired under the same function candidate"));
            }
            const auto cfg = core::decode_high_control_flow_graph_payload(cfg_owner.identity.payload_key);
            const auto dfg = core::decode_function_data_flow_graph_payload(dfg_owner.identity.payload_key);
            if (!cfg || !dfg || !core::validate_high_pcode_graph_bundle(*cfg, *dfg) ||
                std::ranges::count(cfg->edges, guard.edge) != 1) {
                span.fail("Condition edge guard does not match one exact native CFG edge");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A condition edge guard must match exactly one edge in its validated CFG/DFG graph pair"));
            }

            std::optional<core::ConditionExpressionExtraction> source_condition;
            if (guard.condition_hypothesis_id) {
                const auto condition_slot = slots_by_id_.find(*guard.condition_hypothesis_id);
                if (condition_slot == slots_by_id_.end()) {
                    span.fail("Condition edge guard source condition is unavailable");
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                             "A condition edge guard requires its exact "
                                                             "source-condition hypothesis to be registered first"));
                }
                const auto& condition_owner = hypotheses_[condition_slot->second];
                if (condition_owner.identity.kind != core::condition_expression_hypothesis_kind ||
                    condition_owner.identity.subject != record.identity.subject ||
                    condition_owner.identity.scope != record.identity.scope) {
                    span.fail("Condition edge guard source reference has the wrong hypothesis kind or scope");
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                             "A condition edge guard's optional source must be a "
                                                             "condition hypothesis for the same subject"));
                }
                const auto decoded = core::decode_condition_expression_extraction(condition_owner.identity.payload_key);
                if (!decoded || decoded->graph_id != guard.dfg_id || !guard.edge.branch_condition_value ||
                    decoded->condition_value != *guard.edge.branch_condition_value) {
                    span.fail("Condition edge guard source value does not match the captured CBRANCH input");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A condition edge guard source must describe the exact DFG value consumed by this edge"));
                }
                source_condition = *decoded;
            }
            if ((guard.edge.condition_state == core::DecompilationHighControlFlowConditionState::cbranch &&
                 guard.edge.branch_condition_value.has_value() != guard.condition_hypothesis_id.has_value()) ||
                (guard.edge.condition_state != core::DecompilationHighControlFlowConditionState::cbranch &&
                 guard.condition_hypothesis_id)) {
                span.fail("Condition edge guard source-condition association is incomplete or unrelated");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A source-condition hypothesis is required exactly when a captured CBRANCH value has one"));
            }
            const auto expected_context = core::ConditionContextRef{"intra-function:" + guard.dfg_id.value()};
            if (guard.summary.context != expected_context) {
                span.fail("Condition edge guard uses a context outside its owning function DFG");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "An intraprocedural edge guard must use the deterministic context of its exact DFG"));
            }
            const auto normalized = core::derive_condition_edge_guard(
                guard.edge, source_condition ? &*source_condition : nullptr, expected_context);
            if (!normalized || normalized->summary != guard.summary) {
                span.fail("Persisted condition edge guard disagrees with native polarity normalization");
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "A condition edge guard summary must be reproducible from its "
                                                         "exact source condition and raw flags"));
            }
        }
        if (call_target_payload) {
            const auto& target = *call_target_payload;
            const auto caller_slot = slots_by_id_.find(target.caller_body_id);
            const auto graph_slot = slots_by_id_.find(target.caller_data_flow_id);
            const auto target_slot = slots_by_id_.find(target.target_body_id);
            if (caller_slot == slots_by_id_.end() || graph_slot == slots_by_id_.end() ||
                target_slot == slots_by_id_.end()) {
                span.fail("Call-target candidate owners are unavailable");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A call-target hypothesis requires its registered caller body, caller DFG, and target body"));
            }

            const auto& caller_record = hypotheses_[caller_slot->second];
            const auto& graph_record = hypotheses_[graph_slot->second];
            const auto& target_record = hypotheses_[target_slot->second];
            if (caller_record.identity.kind != "FunctionBodyHypothesis.v1" ||
                graph_record.identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                target_record.identity.kind != "FunctionBodyHypothesis.v1" ||
                caller_record.identity.subject != graph_record.identity.subject ||
                caller_record.identity.scope != record.identity.scope ||
                graph_record.identity.scope != record.identity.scope ||
                target_record.identity.scope != record.identity.scope ||
                std::ranges::find(graph_record.identity.required_references, target.caller_body_id) ==
                    graph_record.identity.required_references.end()) {
                span.fail("Call-target candidate owners do not identify one scoped caller graph and target body");
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                         "A call-target hypothesis must use the DFG owned by its "
                                                         "caller body and a target in the same scope"));
            }

            const auto caller_subject = core::decode_function_body_subject(caller_record.identity.subject);
            const auto caller_body = core::decode_function_body_hypothesis_payload(caller_record.identity.payload_key);
            const auto target_subject = core::decode_function_body_subject(target_record.identity.subject);
            const auto target_body = core::decode_function_body_hypothesis_payload(target_record.identity.payload_key);
            const auto graph = core::decode_function_data_flow_graph_payload(graph_record.identity.payload_key);
            if (!caller_subject || !caller_body || !target_subject || !target_body || !graph ||
                caller_subject->resource_identity != target_subject->resource_identity ||
                target_subject->entry != target.target_entry || target_body->entry != target.target_entry ||
                target_record.identity.subject !=
                    core::function_body_subject(caller_subject->resource_identity, target.target_entry)) {
                span.fail("Call-target body candidates disagree with the target entry or resource");
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                         "A direct call-target hypothesis must name a body candidate "
                                                         "at the exact same-resource target entry"));
            }
            if (const auto valid =
                    core::validate_call_target_hypothesis_against_graph(target, caller_record.id, *caller_body, *graph);
                !valid) {
                span.fail("Call-target proposition is not justified by the exact caller graph observations");
                return std::unexpected(valid.error());
            }
        }
        if (call_endpoint_payload) {
            const auto& endpoint = *call_endpoint_payload;
            const auto target_slot = slots_by_id_.find(endpoint.call_target_hypothesis_id);
            const auto caller_slot = slots_by_id_.find(endpoint.caller_body_id);
            const auto caller_graph_slot = slots_by_id_.find(endpoint.caller_data_flow_id);
            const auto callee_slot = slots_by_id_.find(endpoint.callee_body_id);
            const auto callee_graph_slot = slots_by_id_.find(endpoint.callee_data_flow_id);
            if (target_slot == slots_by_id_.end() || caller_slot == slots_by_id_.end() ||
                caller_graph_slot == slots_by_id_.end() || callee_slot == slots_by_id_.end() ||
                callee_graph_slot == slots_by_id_.end()) {
                span.fail("ABI endpoint proposition owners are unavailable");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "An ABI endpoint hypothesis requires its call-target relation, both bodies, and both DFGs first"));
            }

            // A persisted endpoint joins two DFG-local observations, so every body, graph, and direct-target owner
            // must describe the same scoped caller/callee pair before graph-local candidate indices are interpreted.
            const auto& target_record = hypotheses_[target_slot->second];
            const auto& caller_record = hypotheses_[caller_slot->second];
            const auto& caller_graph_record = hypotheses_[caller_graph_slot->second];
            const auto& callee_record = hypotheses_[callee_slot->second];
            const auto& callee_graph_record = hypotheses_[callee_graph_slot->second];
            const auto target_payload =
                target_record.identity.kind == core::call_target_hypothesis_kind
                    ? core::decode_call_target_hypothesis_payload(target_record.identity.payload_key)
                    : core::Result<core::CallTargetHypothesisPayload>{std::unexpected(
                          core::Error::make(core::DiagnosticCode::resource_mismatch,
                                            "The endpoint target owner is not a call-target relation"))};
            const auto caller_subject = core::decode_function_body_subject(caller_record.identity.subject);
            const auto caller_body = core::decode_function_body_hypothesis_payload(caller_record.identity.payload_key);
            const auto caller_graph =
                core::decode_function_data_flow_graph_payload(caller_graph_record.identity.payload_key);
            const auto callee_subject = core::decode_function_body_subject(callee_record.identity.subject);
            const auto callee_body = core::decode_function_body_hypothesis_payload(callee_record.identity.payload_key);
            const auto callee_graph =
                core::decode_function_data_flow_graph_payload(callee_graph_record.identity.payload_key);
            const auto has_body_owner = [](const core::HypothesisRecord& graph, const core::HypothesisId& body_id) {
                return std::ranges::find(graph.identity.required_references, body_id) !=
                       graph.identity.required_references.end();
            };
            if (!target_payload || !caller_subject || !caller_body || !caller_graph || !callee_subject ||
                !callee_body || !callee_graph || caller_record.identity.kind != "FunctionBodyHypothesis.v1" ||
                caller_graph_record.identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                callee_record.identity.kind != "FunctionBodyHypothesis.v1" ||
                callee_graph_record.identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                target_record.identity.scope != record.identity.scope ||
                caller_record.identity.scope != record.identity.scope ||
                caller_graph_record.identity.scope != record.identity.scope ||
                callee_record.identity.scope != record.identity.scope ||
                callee_graph_record.identity.scope != record.identity.scope ||
                caller_graph_record.identity.subject != caller_record.identity.subject ||
                callee_graph_record.identity.subject != callee_record.identity.subject ||
                !has_body_owner(caller_graph_record, endpoint.caller_body_id) ||
                !has_body_owner(callee_graph_record, endpoint.callee_body_id) ||
                target_payload->caller_body_id != endpoint.caller_body_id ||
                target_payload->caller_data_flow_id != endpoint.caller_data_flow_id ||
                target_payload->target_body_id != endpoint.callee_body_id ||
                caller_subject->resource_identity != callee_subject->resource_identity ||
                target_payload->target_entry != callee_subject->entry || callee_body->entry != callee_subject->entry) {
                span.fail("ABI endpoint owners do not form one scoped direct-call graph boundary");
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                         "An ABI endpoint must join exact caller/callee bodies and "
                                                         "graphs selected by its direct-call relation"));
            }
            if (const auto valid = core::validate_abi_call_endpoint_hypothesis_against_graphs(
                    endpoint, target_record.id, *target_payload, caller_record.id, caller_graph_record.id, *caller_body,
                    *caller_graph, callee_record.id, callee_graph_record.id, *callee_body, *callee_graph);
                !valid) {
                span.fail("ABI endpoint candidate is not reproduced by its exact caller and callee graph owners");
                return std::unexpected(valid.error());
            }
        }
        if (call_return_endpoint_payload) {
            const auto& endpoint = *call_return_endpoint_payload;
            const auto target_slot = slots_by_id_.find(endpoint.call_target_hypothesis_id);
            const auto caller_slot = slots_by_id_.find(endpoint.caller_body_id);
            const auto caller_graph_slot = slots_by_id_.find(endpoint.caller_data_flow_id);
            const auto callee_slot = slots_by_id_.find(endpoint.callee_body_id);
            const auto callee_graph_slot = slots_by_id_.find(endpoint.callee_data_flow_id);
            if (target_slot == slots_by_id_.end() || caller_slot == slots_by_id_.end() ||
                caller_graph_slot == slots_by_id_.end() || callee_slot == slots_by_id_.end() ||
                callee_graph_slot == slots_by_id_.end()) {
                span.fail("ABI call-return proposition owners are unavailable");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A call-return endpoint requires its target relation, both bodies, and both DFGs first"));
            }

            // A return association is scoped to one exact callsite and both immutable graph versions; register
            // storage alone cannot keep the endpoint applicable when either body candidate or graph is withdrawn.
            const auto& target_record = hypotheses_[target_slot->second];
            const auto& caller_record = hypotheses_[caller_slot->second];
            const auto& caller_graph_record = hypotheses_[caller_graph_slot->second];
            const auto& callee_record = hypotheses_[callee_slot->second];
            const auto& callee_graph_record = hypotheses_[callee_graph_slot->second];
            const auto target_payload =
                target_record.identity.kind == core::call_target_hypothesis_kind
                    ? core::decode_call_target_hypothesis_payload(target_record.identity.payload_key)
                    : core::Result<core::CallTargetHypothesisPayload>{std::unexpected(
                          core::Error::make(core::DiagnosticCode::resource_mismatch,
                                            "The return endpoint target owner is not a call-target relation"))};
            const auto caller_subject = core::decode_function_body_subject(caller_record.identity.subject);
            const auto caller_body = core::decode_function_body_hypothesis_payload(caller_record.identity.payload_key);
            const auto caller_graph =
                core::decode_function_data_flow_graph_payload(caller_graph_record.identity.payload_key);
            const auto callee_subject = core::decode_function_body_subject(callee_record.identity.subject);
            const auto callee_body = core::decode_function_body_hypothesis_payload(callee_record.identity.payload_key);
            const auto callee_graph =
                core::decode_function_data_flow_graph_payload(callee_graph_record.identity.payload_key);
            const auto has_body_owner = [](const core::HypothesisRecord& graph, const core::HypothesisId& body_id) {
                return std::ranges::find(graph.identity.required_references, body_id) !=
                       graph.identity.required_references.end();
            };
            if (!target_payload || !caller_subject || !caller_body || !caller_graph || !callee_subject ||
                !callee_body || !callee_graph || caller_record.identity.kind != "FunctionBodyHypothesis.v1" ||
                caller_graph_record.identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                callee_record.identity.kind != "FunctionBodyHypothesis.v1" ||
                callee_graph_record.identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                target_record.identity.scope != record.identity.scope ||
                caller_record.identity.scope != record.identity.scope ||
                caller_graph_record.identity.scope != record.identity.scope ||
                callee_record.identity.scope != record.identity.scope ||
                callee_graph_record.identity.scope != record.identity.scope ||
                caller_graph_record.identity.subject != caller_record.identity.subject ||
                callee_graph_record.identity.subject != callee_record.identity.subject ||
                !has_body_owner(caller_graph_record, endpoint.caller_body_id) ||
                !has_body_owner(callee_graph_record, endpoint.callee_body_id) ||
                target_payload->caller_body_id != endpoint.caller_body_id ||
                target_payload->caller_data_flow_id != endpoint.caller_data_flow_id ||
                target_payload->target_body_id != endpoint.callee_body_id ||
                caller_subject->resource_identity != callee_subject->resource_identity ||
                target_payload->target_entry != callee_subject->entry || callee_body->entry != callee_subject->entry) {
                span.fail("ABI call-return owners do not form one scoped direct-call boundary");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A return endpoint must join exact caller/callee body and graph owners selected by its target"));
            }
            if (const auto valid = core::validate_abi_call_return_endpoint_hypothesis_against_graphs(
                    endpoint, target_record.id, *target_payload, caller_record.id, caller_graph_record.id, *caller_body,
                    *caller_graph, callee_record.id, callee_graph_record.id, *callee_body, *callee_graph);
                !valid) {
                span.fail("ABI call-return endpoint is not reproduced by exact owned graphs");
                return std::unexpected(valid.error());
            }
        }
        if (hypotheses_.size() >= std::numeric_limits<std::uint32_t>::max()) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The hypothesis registry exhausted its 32-bit handle slots",
                                                 "Start a new registry epoch or use a wider slot representation.");
            span.fail("Hypothesis handle capacity exhausted");
            return std::unexpected(error);
        }

        const auto slot = static_cast<std::uint32_t>(hypotheses_.size());
        const auto id = record.id;
        const auto subject = record.identity.subject;
        const auto kind = record.identity.kind;
        hypotheses_.push_back(std::move(record));
        slots_by_id_.emplace(id, slot);
        auto& subject_candidates = by_subject_[subject];
        subject_candidates.insert(std::ranges::lower_bound(subject_candidates, id), id);
        auto& kind_candidates = by_kind_[kind];
        kind_candidates.insert(std::ranges::lower_bound(kind_candidates, id), id);
        if (same_type_payload) {
            const std::array<core::TypeOccurrenceRef, 2> endpoints{same_type_payload->left, same_type_payload->right};
            for (std::size_t endpoint_index = 0; endpoint_index < endpoints.size(); ++endpoint_index) {
                // A reflexive relation has one endpoint posting; duplicating it would duplicate route work.
                if (endpoint_index == 1U && endpoints[endpoint_index] == endpoints[0])
                    continue;
                auto& incident = same_type_by_occurrence_[endpoints[endpoint_index]];
                const auto insertion = std::ranges::lower_bound(incident, id);
                if (insertion == incident.end() || *insertion != id)
                    incident.insert(insertion, id);
            }
        }
        if (data_flow_payload) {
            const auto& stored_graph = hypotheses_[slot];
            const auto body_owner =
                std::ranges::find_if(stored_graph.identity.required_references, [&](const auto& reference) {
                    const auto owner = slots_by_id_.find(reference);
                    return owner != slots_by_id_.end() &&
                           hypotheses_[owner->second].identity.kind == "FunctionBodyHypothesis.v1";
                });
            if (body_owner != stored_graph.identity.required_references.end()) {
                for (const auto& candidate : data_flow_payload->abi_high_value_candidates) {
                    if (candidate.slot_observation_index >=
                        data_flow_payload->abi_register_inputs.register_slot_observations.size())
                        continue;
                    const auto& slot = data_flow_payload->abi_register_inputs
                                           .register_slot_observations[candidate.slot_observation_index];
                    if (slot.site != core::AbiRegisterSlotObservationSite::function_entry_input)
                        continue;
                    const core::NodeRef node{stored_graph.id, candidate.high_value_id};
                    const core::TypeOccurrenceRef occurrence{
                        core::abi_call_endpoint_callee_type_subject(*body_owner, slot.profile_id, slot.ordinal,
                                                                    slot.value_class),
                        core::TypeInterpretationLevel::pointee};
                    auto& occurrences = function_entry_types_by_node_[node];
                    const auto insertion = std::ranges::lower_bound(occurrences, occurrence);
                    if (insertion == occurrences.end() || *insertion != occurrence)
                        occurrences.insert(insertion, occurrence);
                }
            }
        }
        if (call_endpoint_payload) {
            std::vector<core::NodeRef> endpoint_nodes{core::NodeRef{call_endpoint_payload->callee_data_flow_id,
                                                                    call_endpoint_payload->candidate.callee_value_id}};
            if (call_endpoint_payload->candidate.caller_value_id)
                endpoint_nodes.push_back(core::NodeRef{call_endpoint_payload->caller_data_flow_id,
                                                       *call_endpoint_payload->candidate.caller_value_id});
            std::ranges::sort(endpoint_nodes);
            endpoint_nodes.erase(std::unique(endpoint_nodes.begin(), endpoint_nodes.end()), endpoint_nodes.end());
            for (const auto& node : endpoint_nodes) {
                auto& endpoints = abi_endpoints_by_node_[node];
                const auto insertion = std::ranges::lower_bound(endpoints, id);
                if (insertion == endpoints.end() || *insertion != id)
                    endpoints.insert(insertion, id);
            }
        }
        for (const auto& owner : hypotheses_.back().identity.required_references) {
            auto& owned_children = required_users_[owner];
            const auto insertion = std::ranges::lower_bound(owned_children, id);
            if (insertion == owned_children.end() || *insertion != id)
                owned_children.insert(insertion, id);
        }
        if (body_subject && body_payload)
            index_function_body_locked(*body_subject, *body_payload, id);

        span.attribute("recode.hypothesis.registration_outcome", "inserted");
        span.attribute("recode.hypothesis.registry_size", static_cast<std::int64_t>(hypotheses_.size()));
        span.result("inserted");
        telemetry::log(telemetry::Severity::info, "hypothesis", "Registered an immutable hypothesis",
                       std::array{telemetry::Field{"recode.hypothesis.kind", telemetry_kind},
                                  telemetry::Field{"recode.hypothesis.id", telemetry_id},
                                  telemetry::Field{"recode.hypothesis.subject", telemetry_subject},
                                  telemetry::Field{"recode.hypothesis.scope", telemetry_scope},
                                  telemetry::Field{"recode.hypothesis.payload_bytes", telemetry_payload_bytes},
                                  telemetry::Field{"recode.hypothesis.required_owner_count", telemetry_owner_count},
                                  telemetry::Field{"recode.hypothesis.registry_size",
                                                   static_cast<std::int64_t>(hypotheses_.size())}});
        return HypothesisHandle{slot, handle_epoch_};
    }

    /// Registers one immutable sufficient recipe; alternative recipes remain independently queryable.
    /// @param record AND-recipe that supports its conclusion when all references are eligible.
    /// @return Stable recipe identity, or a diagnostic for missing hypotheses, cycles, identity mismatch, or capacity
    /// exhaustion.
    [[nodiscard]] core::Result<core::DerivationId> add_derivation(core::DerivationRecord record) {
        telemetry::Span span{"hypothesis.registry.derivation.add", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        span.attribute("recode.hypothesis.derivation_id", record.id.value());
        span.attribute("recode.hypothesis.conclusion_id", record.conclusion.value());
        span.attribute("recode.hypothesis.recipe_key", record.recipe_key.substr(0U, 128U));
        span.attribute("recode.hypothesis.scope", record.scope.value());
        span.attribute("recode.hypothesis.premise_count", static_cast<std::int64_t>(record.premises.size()));
        if (telemetry::enabled(telemetry::Severity::trace, "hypothesis")) {
            std::vector<telemetry::Field> fields{
                telemetry::Field{"recode.hypothesis.derivation_id", record.id.value()},
                telemetry::Field{"recode.hypothesis.conclusion_id", record.conclusion.value()},
                telemetry::Field{"recode.hypothesis.recipe_key", record.recipe_key.substr(0U, 128U)},
                telemetry::Field{"recode.hypothesis.scope", record.scope.value()},
                telemetry::Field{"recode.hypothesis.premise_count", static_cast<std::int64_t>(record.premises.size())}};
            constexpr std::size_t maximum_logged_premises = 16U;
            const auto premise_count = std::min(record.premises.size(), maximum_logged_premises);
            for (std::size_t index = 0U; index < premise_count; ++index)
                fields.emplace_back("recode.hypothesis.premise." + std::to_string(index),
                                    record.premises[index].value());
            fields.emplace_back("recode.hypothesis.premise_list_truncated",
                                record.premises.size() > maximum_logged_premises);
            telemetry::log(telemetry::Severity::trace, "hypothesis", "Derivation validation started", fields);
        }
        // The bounded family label describes reducer behavior; detailed identity is separate metadata and payloads stay
        // private.
        if (record.recipe_key.starts_with(core::struct_field_same_type_lift_rule_version))
            span.attribute("recode.hypothesis.recipe_family", "same_type_struct_field_lift");
        if (record.recipe_key.starts_with(core::type_aggregate_observed_fields_rule_version))
            span.attribute("recode.hypothesis.recipe_family", "partial_type_aggregate_fields");
        if (record.recipe_key.starts_with(core::type_aggregate_same_type_fields_rule_version))
            span.attribute("recode.hypothesis.recipe_family", "partial_type_aggregate_same_type_routes");
        if (record.recipe_key.starts_with(core::type_aggregate_complete_enumeration_rule_version))
            span.attribute("recode.hypothesis.recipe_family", "complete_type_aggregate_enumeration");
        if (record.recipe_key.starts_with(core::type_aggregate_complete_same_type_rule_version))
            span.attribute("recode.hypothesis.recipe_family", "complete_type_aggregate_same_type_routes");
        if (record.recipe_key.starts_with(core::type_aggregate_same_type_route_rule_version))
            span.attribute("recode.hypothesis.recipe_family", "type_aggregate_same_type_route");
        std::unique_lock lock(mutex_);

        if (record.id.empty() || record.conclusion.empty() || record.recipe_key.empty()) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument, "A derivation requires an ID, conclusion, and recipe key",
                "Provide a stable producer/rule/build key for this sufficient recipe.");
            span.fail("Derivation identity is incomplete");
            return std::unexpected(error);
        }
        std::ranges::sort(record.premises);
        record.premises.erase(std::unique(record.premises.begin(), record.premises.end()), record.premises.end());
        if (!slots_by_id_.contains(record.conclusion)) {
            const auto error =
                core::Error::make(core::DiagnosticCode::resource_mismatch,
                                  "Derivation " + record.id.value() + " cannot be registered because conclusion " +
                                      record.conclusion.value() + " is not registered",
                                  "Register the immutable proposition before adding its support recipe.");
            span.fail("Derivation conclusion is missing");
            return std::unexpected(error);
        }
        for (const auto& premise : record.premises) {
            if (premise.empty() || !slots_by_id_.contains(premise)) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_mismatch, "A derivation premise is missing or has an empty identity",
                    "Register every evidence hypothesis before publishing the recipe.");
                span.fail("Derivation premise is missing");
                return std::unexpected(error);
            }
        }

        if (const auto existing = derivation_slots_.find(record.id); existing != derivation_slots_.end()) {
            if (derivations_[existing->second] != record) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict, "A stable derivation ID maps to different recipe content",
                    "Keep both records quarantined and inspect the durable recipe payload.");
                span.fail("Derivation ID collision rejected");
                return std::unexpected(error);
            }
            span.result("duplicate");
            telemetry::log(
                telemetry::Severity::debug, "hypothesis", "Reused an identical derivation recipe",
                std::array{telemetry::Field{"recode.hypothesis.derivation_id", record.id.value()},
                           telemetry::Field{"recode.hypothesis.conclusion_id", record.conclusion.value()},
                           telemetry::Field{"recode.hypothesis.recipe_key", record.recipe_key.substr(0U, 128U)},
                           telemetry::Field{"recode.hypothesis.premise_count",
                                            static_cast<std::int64_t>(record.premises.size())}});
            return record.id;
        }
        if (core::derivation_id_for(record.conclusion, record.recipe_key, record.premises, record.scope) != record.id) {
            const auto error =
                core::Error::make(core::DiagnosticCode::event_corrupt,
                                  "A derivation record has an ID that does not match its canonical content",
                                  "Regenerate the recipe from its decoded fields or inspect the persisted event.");
            span.fail("Derivation identity verification failed");
            return std::unexpected(error);
        }

        const auto conclusion_slot = slots_by_id_.find(record.conclusion);
        const auto& conclusion_record = hypotheses_[conclusion_slot->second];
        if (conclusion_record.identity.kind == core::type_aggregate_hypothesis_kind) {
            const auto payload = core::decode_type_aggregate_hypothesis_payload(conclusion_record.identity.payload_key);
            if (!payload) {
                span.fail("TypeAggregate payload failed typed decoding during recipe validation");
                return std::unexpected(payload.error());
            }
            std::vector<core::HypothesisRecord> field_records;
            field_records.reserve(payload->field_hypothesis_ids.size());
            for (const auto& field_id : payload->field_hypothesis_ids)
                field_records.push_back(hypotheses_[slots_by_id_.at(field_id)]);
            std::vector<core::HypothesisRecord> relation_records;
            for (const auto& premise : record.premises) {
                if (std::ranges::find(payload->field_hypothesis_ids, premise) != payload->field_hypothesis_ids.end())
                    continue;
                const auto relation_slot = slots_by_id_.find(premise);
                if (relation_slot == slots_by_id_.end())
                    continue;
                relation_records.push_back(hypotheses_[relation_slot->second]);
            }
            const auto expected = core::create_type_aggregate_support_derivation(
                core::TypeAggregateSupportInput{conclusion_record, field_records, relation_records});
            if (!expected || *expected != record) {
                span.fail("TypeAggregate derivation does not reproduce its exact field and SameType route evidence");
                return std::unexpected(
                    expected ? core::Error::make(
                                   core::DiagnosticCode::resource_mismatch,
                                   "An aggregate recipe must require its exact fields and one valid SameType route set")
                             : expected.error());
            }
        } else if (record.recipe_key.starts_with(core::type_aggregate_observed_fields_rule_version) ||
                   record.recipe_key.starts_with(core::type_aggregate_same_type_fields_rule_version) ||
                   record.recipe_key.starts_with(core::type_aggregate_complete_enumeration_rule_version) ||
                   record.recipe_key.starts_with(core::type_aggregate_complete_same_type_rule_version) ||
                   (record.recipe_key.starts_with(core::type_aggregate_same_type_route_rule_version) &&
                    conclusion_record.identity.kind != core::same_type_hypothesis_kind)) {
            span.fail("TypeAggregate support rule concluded a different hypothesis kind");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "A partial aggregate support rule can conclude only a TypeAggregateHypothesis proposition"));
        }
        if (conclusion_record.identity.kind == core::same_type_hypothesis_kind) {
            const auto relation = core::decode_same_type_hypothesis_record(conclusion_record, false);
            if (!relation) {
                span.fail("SameType derivation conclusion failed typed decoding");
                return std::unexpected(relation.error());
            }
            if (record.recipe_key.starts_with(core::type_aggregate_same_type_route_rule_version)) {
                std::vector<core::HypothesisRecord> route_records;
                route_records.reserve(record.premises.size());
                for (const auto& premise : record.premises)
                    route_records.push_back(hypotheses_[slots_by_id_.at(premise)]);
                const auto expected = core::create_type_aggregate_same_type_route_derivation(
                    core::TypeAggregateSameTypeRouteInput{conclusion_record, route_records});
                if (!expected || *expected != record) {
                    span.fail("Transitive SameType route recipe failed exact endpoint and premise validation");
                    return std::unexpected(expected
                                               ? core::Error::make(
                                                     core::DiagnosticCode::resource_mismatch,
                                                     "A transitive SameType route recipe differs from its exact graph")
                                               : expected.error());
                }
            }
            const auto context = relation->payload.condition_context.value();
            if (context.starts_with(core::abi_call_endpoint_pointee_same_type_context_prefix)) {
                const core::HypothesisId endpoint_id{
                    context.substr(core::abi_call_endpoint_pointee_same_type_context_prefix.size())};
                const auto endpoint_slot = slots_by_id_.find(endpoint_id);
                if (endpoint_id.empty() || endpoint_slot == slots_by_id_.end() ||
                    hypotheses_[endpoint_slot->second].identity.kind != core::abi_call_endpoint_hypothesis_kind) {
                    span.fail("Call-scoped SameType derivation has no exact ABI endpoint premise");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI pointee SameType recipe requires its registered call endpoint and callee DFG"));
                }
                const auto endpoint = core::decode_abi_call_endpoint_hypothesis_payload(
                    hypotheses_[endpoint_slot->second].identity.payload_key);
                const auto caller_body_slot =
                    endpoint ? slots_by_id_.find(endpoint->caller_body_id) : slots_by_id_.end();
                const auto caller_graph_slot =
                    endpoint ? slots_by_id_.find(endpoint->caller_data_flow_id) : slots_by_id_.end();
                const auto callee_graph_slot =
                    endpoint ? slots_by_id_.find(endpoint->callee_data_flow_id) : slots_by_id_.end();
                if (!endpoint || caller_body_slot == slots_by_id_.end() || caller_graph_slot == slots_by_id_.end() ||
                    callee_graph_slot == slots_by_id_.end() ||
                    hypotheses_[caller_body_slot->second].identity.kind != "FunctionBodyHypothesis.v1" ||
                    hypotheses_[caller_graph_slot->second].identity.kind !=
                        core::function_data_flow_graph_hypothesis_kind ||
                    hypotheses_[callee_graph_slot->second].identity.kind !=
                        core::function_data_flow_graph_hypothesis_kind ||
                    hypotheses_[caller_body_slot->second].identity.scope != conclusion_record.identity.scope ||
                    hypotheses_[caller_graph_slot->second].identity.scope != conclusion_record.identity.scope ||
                    hypotheses_[callee_graph_slot->second].identity.scope != conclusion_record.identity.scope ||
                    hypotheses_[endpoint_slot->second].identity.scope != conclusion_record.identity.scope) {
                    span.fail("Call-scoped SameType derivation lacks its exact endpoint body or DFG owners");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI pointee SameType recipe must require its exact endpoint, body, and DFG owners"));
                }
                const auto caller_body = core::decode_function_body_hypothesis_payload(
                    hypotheses_[caller_body_slot->second].identity.payload_key);
                const auto caller_graph = core::decode_function_data_flow_graph_payload(
                    hypotheses_[caller_graph_slot->second].identity.payload_key);
                const auto callee_graph = core::decode_function_data_flow_graph_payload(
                    hypotheses_[callee_graph_slot->second].identity.payload_key);
                if (!caller_body || !caller_graph || !callee_graph) {
                    span.fail("Call-scoped SameType derivation owner failed typed decoding");
                    return std::unexpected(!caller_body    ? caller_body.error()
                                           : !caller_graph ? caller_graph.error()
                                                           : callee_graph.error());
                }
                // Producer versions choose the graph side; this keeps equal call contexts from conflating evidence.
                const auto expected =
                    record.recipe_key.starts_with(core::abi_call_endpoint_caller_pointee_same_type_rule_version)
                        ? core::derive_abi_call_endpoint_caller_pointee_same_type(
                              endpoint_id, *endpoint, endpoint->caller_body_id, *caller_body, *caller_graph,
                              conclusion_record.identity.scope)
                    : record.recipe_key.starts_with(core::abi_call_endpoint_pointee_same_type_rule_version)
                        ? core::derive_abi_call_endpoint_pointee_same_type(endpoint_id, *endpoint, *callee_graph,
                                                                           conclusion_record.identity.scope)
                        : core::Result<std::optional<core::AbiCallEndpointPointeeSameType>>{
                              std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                                "Unknown call-scoped SameType producer version"))};
                if (!expected || !expected->has_value() || (**expected).hypothesis.id != record.conclusion ||
                    (**expected).derivation != record) {
                    span.fail("Call-scoped SameType recipe failed exact endpoint-side evidence validation");
                    return std::unexpected(
                        expected ? core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "An ABI pointee SameType recipe differs from its exact "
                                                     "endpoint-side pointer-use rule")
                                 : expected.error());
                }
            } else if (record.recipe_key.starts_with(core::abi_call_endpoint_pointee_same_type_rule_version) ||
                       record.recipe_key.starts_with(core::abi_call_endpoint_caller_pointee_same_type_rule_version)) {
                span.fail("ABI pointee SameType producer was used outside its reserved call context");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "The ABI pointee SameType producer requires its exact endpoint-scoped condition context"));
            }
        }
        if (conclusion_record.identity.kind == core::array_field_hypothesis_kind) {
            const bool endpoint_array_recipe =
                record.recipe_key.starts_with(core::abi_call_endpoint_array_field_rule_version);
            const bool function_entry_array_recipe =
                record.recipe_key.starts_with(core::function_entry_array_field_rule_version) ||
                record.recipe_key.starts_with(core::function_entry_array_path_guard_rule_version);
            if (!endpoint_array_recipe && !function_entry_array_recipe) {
                span.fail("ArrayField conclusion was supported by an unregistered producer rule");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "An ArrayFieldHypothesis proposition accepts only a registered endpoint or function-entry recipe"));
            }
            const auto payload = core::decode_array_field_hypothesis_payload(conclusion_record.identity.payload_key);
            if (!payload || !core::validate_array_field_hypothesis_record(conclusion_record)) {
                span.fail("ArrayField derivation conclusion failed typed decoding or identity validation");
                return std::unexpected(
                    payload ? core::validate_array_field_hypothesis_record(conclusion_record).error()
                            : payload.error());
            }
            const auto context = payload->condition_context.value();
            if (endpoint_array_recipe) {
                if (!context.starts_with(core::abi_call_endpoint_pointee_same_type_context_prefix)) {
                    span.fail("ArrayField recipe is outside its exact endpoint context");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An array-field producer recipe requires its endpoint-scoped condition context"));
                }
                const core::HypothesisId endpoint_id{
                    context.substr(core::abi_call_endpoint_pointee_same_type_context_prefix.size())};
                const auto endpoint_slot = slots_by_id_.find(endpoint_id);
                if (endpoint_id.empty() || endpoint_slot == slots_by_id_.end() ||
                    hypotheses_[endpoint_slot->second].identity.kind != core::abi_call_endpoint_hypothesis_kind ||
                    hypotheses_[endpoint_slot->second].identity.scope != conclusion_record.identity.scope) {
                    span.fail("ArrayField recipe has no registered exact endpoint premise");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI array-field recipe requires its exact scoped endpoint and callee graph"));
                }
                const auto endpoint = core::decode_abi_call_endpoint_hypothesis_payload(
                    hypotheses_[endpoint_slot->second].identity.payload_key);
                const auto graph_slot = endpoint ? slots_by_id_.find(endpoint->callee_data_flow_id) : slots_by_id_.end();
                if (!endpoint || graph_slot == slots_by_id_.end() ||
                    hypotheses_[graph_slot->second].identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                    hypotheses_[graph_slot->second].identity.scope != conclusion_record.identity.scope) {
                    span.fail("ArrayField recipe has no exact scoped callee DFG");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI array-field recipe must cite the endpoint's retained callee graph"));
                }
                const auto graph = core::decode_function_data_flow_graph_payload(
                    hypotheses_[graph_slot->second].identity.payload_key);
                if (!graph) {
                    span.fail("ArrayField derivation graph failed typed decoding");
                    return std::unexpected(graph.error());
                }
                if (const auto reproduced = core::validate_abi_call_endpoint_array_field_derivation_against_graph(
                        conclusion_record, record, endpoint_id, *endpoint, *graph, conclusion_record.identity.scope);
                    !reproduced) {
                    span.fail("ArrayField derivation failed exact access-site validation");
                    return std::unexpected(reproduced.error());
                }
            } else if (function_entry_array_recipe) {
                if (!context.starts_with(core::function_entry_array_field_context_prefix)) {
                    span.fail("Function-entry ArrayField recipe is outside its body/DFG context");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A function-entry array recipe requires its exact body and DFG context"));
                }
                const auto owners = core::decode_function_entry_array_field_context(payload->condition_context);
                if (!owners) {
                    span.fail("Function-entry ArrayField recipe context failed typed decoding");
                    return std::unexpected(owners.error());
                }
                const auto body_slot = slots_by_id_.find(owners->first);
                const auto graph_slot = slots_by_id_.find(owners->second);
                if (body_slot == slots_by_id_.end() || graph_slot == slots_by_id_.end() ||
                    hypotheses_[body_slot->second].identity.kind != "FunctionBodyHypothesis.v1" ||
                    hypotheses_[graph_slot->second].identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                    hypotheses_[body_slot->second].identity.scope != conclusion_record.identity.scope ||
                    hypotheses_[graph_slot->second].identity.scope != conclusion_record.identity.scope ||
                    hypotheses_[graph_slot->second].identity.subject != hypotheses_[body_slot->second].identity.subject ||
                    !std::ranges::contains(hypotheses_[graph_slot->second].identity.required_references,
                                           hypotheses_[body_slot->second].id)) {
                    span.fail("Function-entry ArrayField recipe lacks its exact scoped body and DFG premises");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A function-entry array recipe must cite its same-scope body and exact DFG"));
                }
                const auto& body_record = hypotheses_[body_slot->second];
                const auto& graph_record = hypotheses_[graph_slot->second];
                const auto cfg_owner = std::ranges::find_if(graph_record.identity.required_references,
                                                             [&](const auto& reference) {
                    const auto slot = slots_by_id_.find(reference);
                    return slot != slots_by_id_.end() &&
                           hypotheses_[slot->second].identity.kind == core::high_control_flow_graph_hypothesis_kind;
                });
                if (cfg_owner == graph_record.identity.required_references.end()) {
                    span.fail("Function-entry ArrayField recipe DFG has no exact CFG owner");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A function-entry array recipe requires its DFG's exact CFG owner"));
                }
                const auto& cfg_record = hypotheses_[slots_by_id_.at(*cfg_owner)];
                if (cfg_record.identity.scope != conclusion_record.identity.scope ||
                    cfg_record.identity.subject != body_record.identity.subject) {
                    span.fail("Function-entry ArrayField recipe CFG owner has a different scope or body subject");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A function-entry array recipe must use the body's same-scope CFG"));
                }
                const auto body = core::decode_function_body_hypothesis_payload(body_record.identity.payload_key);
                const auto graph = core::decode_function_data_flow_graph_payload(graph_record.identity.payload_key);
                const auto cfg = core::decode_high_control_flow_graph_payload(cfg_record.identity.payload_key);
                if (!body || !graph || !cfg) {
                    span.fail("Function-entry ArrayField recipe owner payload failed typed decoding");
                    return std::unexpected(!body ? body.error() : !graph ? graph.error() : cfg.error());
                }
                if (const auto reproduced = core::validate_function_entry_array_field_derivation_against_graph(
                        conclusion_record, record, body_record.id, *body, graph_record.id, *cfg, *graph,
                        conclusion_record.identity.scope);
                    !reproduced) {
                    span.fail("Function-entry ArrayField recipe failed exact access-site validation");
                    return std::unexpected(reproduced.error());
                }
            }
        } else if (record.recipe_key.starts_with(core::function_entry_array_field_rule_version) ||
                   record.recipe_key.starts_with(core::function_entry_array_path_guard_rule_version)) {
            span.fail("Function-entry ArrayField producer does not conclude an array-field hypothesis");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "The function-entry array producer can conclude only an ArrayFieldHypothesis proposition"));
        } else if (record.recipe_key.starts_with(core::abi_call_endpoint_array_field_rule_version)) {
            span.fail("ABI ArrayField producer does not conclude an array-field hypothesis");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "The ABI array-field rule can conclude only an ArrayFieldHypothesis proposition"));
        }

        if (conclusion_record.identity.kind == core::struct_field_hypothesis_kind) {
            const auto field_payload =
                core::decode_struct_field_hypothesis_payload(conclusion_record.identity.payload_key);
            if (!field_payload) {
                span.fail("StructField derivation conclusion failed typed decoding");
                return std::unexpected(field_payload.error());
            }
            const auto context = field_payload->condition_context.value();
            if (context.starts_with(core::abi_call_endpoint_pointee_same_type_context_prefix)) {
                const core::HypothesisId endpoint_id{
                    context.substr(core::abi_call_endpoint_pointee_same_type_context_prefix.size())};
                const auto endpoint_slot = slots_by_id_.find(endpoint_id);
                if (endpoint_id.empty() || endpoint_slot == slots_by_id_.end() ||
                    hypotheses_[endpoint_slot->second].identity.kind != core::abi_call_endpoint_hypothesis_kind ||
                    hypotheses_[endpoint_slot->second].identity.scope != conclusion_record.identity.scope) {
                    span.fail("Call-scoped StructField derivation lacks its exact endpoint premise");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "An ABI field recipe requires its exact scoped call endpoint and callee graph"));
                }
                const auto endpoint = core::decode_abi_call_endpoint_hypothesis_payload(
                    hypotheses_[endpoint_slot->second].identity.payload_key);
                const auto graph_slot =
                    endpoint ? slots_by_id_.find(endpoint->callee_data_flow_id) : slots_by_id_.end();
                if (!endpoint || graph_slot == slots_by_id_.end() ||
                    hypotheses_[graph_slot->second].identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                    hypotheses_[graph_slot->second].identity.scope != conclusion_record.identity.scope) {
                    span.fail("Call-scoped StructField derivation lacks its exact callee DFG");
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::resource_mismatch,
                                          "An ABI field recipe must cite the endpoint's retained callee graph"));
                }
                const auto graph =
                    core::decode_function_data_flow_graph_payload(hypotheses_[graph_slot->second].identity.payload_key);
                if (!graph) {
                    span.fail("Call-scoped StructField derivation graph failed typed decoding");
                    return std::unexpected(graph.error());
                }
                if (const auto reproduced = core::validate_abi_call_endpoint_struct_field_derivation_against_graph(
                        conclusion_record, record, endpoint_id, *endpoint, *graph, conclusion_record.identity.scope);
                    !reproduced) {
                    span.fail("Call-scoped StructField recipe failed exact access-site validation");
                    return std::unexpected(reproduced.error());
                }
            } else if (record.recipe_key.starts_with(core::function_entry_struct_field_rule_version) ||
                       record.recipe_key.starts_with(core::function_entry_phi_struct_field_rule_version)) {
                const bool guarded_phi_recipe =
                    record.recipe_key.starts_with(core::function_entry_phi_struct_field_rule_version);
                if ((!guarded_phi_recipe && !context.empty()) ||
                    (guarded_phi_recipe &&
                     (!context.starts_with(core::function_entry_phi_struct_field_context_prefix) ||
                      !field_payload->guard_expression ||
                      field_payload->guard_precision != core::GuardPrecision::exact)) ||
                    record.premises.size() != 2U) {
                    span.fail("Function-entry StructField recipe has invalid guard context or owner premises");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A function-entry field recipe requires its exact guard context and body/DFG evidence"));
                }
                const auto body_owner = std::ranges::find_if(record.premises, [&](const auto& premise) {
                    const auto slot = slots_by_id_.find(premise);
                    return slot != slots_by_id_.end() &&
                           hypotheses_[slot->second].identity.kind == "FunctionBodyHypothesis.v1";
                });
                const auto graph_owner = std::ranges::find_if(record.premises, [&](const auto& premise) {
                    const auto slot = slots_by_id_.find(premise);
                    return slot != slots_by_id_.end() &&
                           hypotheses_[slot->second].identity.kind == core::function_data_flow_graph_hypothesis_kind;
                });
                if (body_owner == record.premises.end() || graph_owner == record.premises.end()) {
                    span.fail("Function-entry StructField recipe does not name its exact body and DFG owners");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A function-entry field recipe must cite one body and its exact data-flow graph"));
                }
                const auto& body_record = hypotheses_[slots_by_id_.at(*body_owner)];
                const auto& graph_record = hypotheses_[slots_by_id_.at(*graph_owner)];
                if (body_record.identity.scope != conclusion_record.identity.scope ||
                    graph_record.identity.scope != conclusion_record.identity.scope ||
                    graph_record.identity.subject != body_record.identity.subject ||
                    !std::ranges::contains(graph_record.identity.required_references, body_record.id)) {
                    span.fail("Function-entry field owner scope or graph/body relation is inconsistent");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A function-entry field must use the exact same-scope body that owns its DFG"));
                }
                const auto body_payload =
                    core::decode_function_body_hypothesis_payload(body_record.identity.payload_key);
                const auto graph_payload =
                    core::decode_function_data_flow_graph_payload(graph_record.identity.payload_key);
                const auto cfg_owner =
                    std::ranges::find_if(graph_record.identity.required_references, [&](const auto& owner) {
                        const auto slot = slots_by_id_.find(owner);
                        return slot != slots_by_id_.end() &&
                               hypotheses_[slot->second].identity.kind == core::high_control_flow_graph_hypothesis_kind;
                    });
                if (!body_payload || !graph_payload || cfg_owner == graph_record.identity.required_references.end()) {
                    span.fail("Function-entry field body, DFG, or exact CFG payload is unavailable");
                    return std::unexpected(!body_payload ? body_payload.error()
                                           : !graph_payload
                                               ? graph_payload.error()
                                               : core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                                   "The field DFG has no exact CFG owner"));
                }
                const auto& cfg_record = hypotheses_[slots_by_id_.at(*cfg_owner)];
                const auto cfg_payload = core::decode_high_control_flow_graph_payload(cfg_record.identity.payload_key);
                if (!cfg_payload) {
                    span.fail("Function-entry field CFG payload failed typed decoding");
                    return std::unexpected(cfg_payload.error());
                }
                if (const auto reproduced = core::validate_function_entry_struct_field_derivation_against_graph(
                        conclusion_record, record, body_record.id, *body_payload, graph_record.id, *cfg_payload,
                        *graph_payload, conclusion_record.identity.scope);
                    !reproduced) {
                    span.fail("Function-entry StructField recipe failed exact access-site validation");
                    return std::unexpected(reproduced.error());
                }
            } else if (record.recipe_key.starts_with(core::struct_field_same_type_lift_rule_version)) {
                if (record.premises.size() != 2U) {
                    span.fail("SameType StructField lift has invalid evidence cardinality");
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::resource_mismatch,
                                          "A field lift requires exactly one source field and one SameType premise"));
                }
                const auto first_slot = slots_by_id_.find(record.premises[0]);
                const auto second_slot = slots_by_id_.find(record.premises[1]);
                if (first_slot == slots_by_id_.end() || second_slot == slots_by_id_.end()) {
                    span.fail("SameType StructField lift premise is not registered");
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                             "A field-lift premise must be registered before its "
                                                             "derivation"));
                }
                if (const auto valid = validate_struct_field_lift_recipe(
                        conclusion_record, record, hypotheses_[first_slot->second], hypotheses_[second_slot->second]);
                    !valid) {
                    span.fail("SameType StructField lift does not reproduce its typed evidence");
                    return std::unexpected(valid.error());
                }
            } else if (record.recipe_key.starts_with(core::abi_call_endpoint_struct_field_rule_version)) {
                span.fail("ABI StructField producer was used outside its reserved endpoint context");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::resource_mismatch,
                                      "An ABI field producer recipe requires the exact endpoint-scoped context"));
            }
        } else if (record.recipe_key.starts_with(core::abi_call_endpoint_struct_field_rule_version)) {
            span.fail("ABI StructField producer does not conclude a field hypothesis");
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_mismatch,
                                  "The ABI field producer rule can conclude only a StructFieldHypothesis proposition"));
        } else if (record.recipe_key.starts_with(core::function_entry_struct_field_rule_version) ||
                   record.recipe_key.starts_with(core::function_entry_phi_struct_field_rule_version)) {
            span.fail("Function-entry StructField producer does not conclude a field hypothesis");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "The function-entry field producer can conclude only a StructFieldHypothesis proposition"));
        } else if (record.recipe_key.starts_with(core::struct_field_same_type_lift_rule_version)) {
            span.fail("SameType StructField lift does not conclude a field hypothesis");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "A SameType field-lift recipe can conclude only a StructFieldHypothesis proposition"));
        }

        const auto dependencies = dependencies_for_locked(record);
        for (const auto& dependency : dependencies) {
            if (dependency == record.conclusion || reaches_locked(dependency, record.conclusion)) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Derivation recipe `" + record.recipe_key.substr(0U, 128U) +
                        "` would introduce a circular proof dependency",
                    "Break the proof cycle with independent evidence or publish a grounded summary.");
                span.fail("Circular derivation rejected");
                return std::unexpected(error);
            }
        }
        if (derivations_.size() >= std::numeric_limits<std::uint32_t>::max()) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The derivation registry exhausted its 32-bit handle slots",
                                                 "Start a new registry epoch or use a wider slot representation.");
            span.fail("Derivation capacity exhausted");
            return std::unexpected(error);
        }

        const auto slot = static_cast<std::uint32_t>(derivations_.size());
        derivation_slots_.emplace(record.id, slot);
        auto& conclusion_index = derivations_by_conclusion_[record.conclusion];
        // Keep the conclusion index ordered at insertion so every bounded page has stable identity order on replay.
        /// Projects the dense storage slot to its stable key for the standard binary-search contract.
        /// @param existing_slot Slot already present in this conclusion's index.
        /// @return Stable immutable derivation ID stored at that slot.
        const auto project_id = [this](std::uint32_t existing_slot) -> const core::DerivationId& {
            return derivations_[existing_slot].id;
        };
        const auto insertion = std::ranges::lower_bound(conclusion_index, record.id, std::ranges::less{}, project_id);
        conclusion_index.insert(insertion, slot);
        // Index each recipe once per distinct evidence hypothesis and keep its stable order for direct pages.
        const std::set<core::HypothesisId> unique_premises{record.premises.begin(), record.premises.end()};
        for (const auto& premise : unique_premises) {
            auto& dependent_recipes = recipe_dependents_[premise];
            const auto insertion = std::ranges::lower_bound(dependent_recipes, record.id);
            if (insertion == dependent_recipes.end() || *insertion != record.id)
                dependent_recipes.insert(insertion, record.id);
        }
        derivations_.push_back(std::move(record));
        span.result("inserted");
        telemetry::log(
            telemetry::Severity::info, "hypothesis", "Registered a sufficient derivation recipe",
            std::array{
                telemetry::Field{"recode.hypothesis.derivation_id", derivations_.back().id.value()},
                telemetry::Field{"recode.hypothesis.conclusion_id", derivations_.back().conclusion.value()},
                telemetry::Field{"recode.hypothesis.recipe_key", derivations_.back().recipe_key.substr(0U, 128U)},
                telemetry::Field{"recode.hypothesis.scope", derivations_.back().scope.value()},
                telemetry::Field{"recode.hypothesis.premise_count", static_cast<std::int64_t>(dependencies.size())},
                telemetry::Field{"recode.hypothesis.validation_dependency_count",
                                 static_cast<std::int64_t>(dependencies.size())}});
        return derivations_.back().id;
    }

    /// Activates an immutable support recipe under one assertion tag.
    /// @param derivation_id Existing sufficient recipe to make visible.
    /// @param activation_id New durable-intent identity supplied by the publishing command or producer run.
    /// @return True when a new activation was published; false for an idempotent retry of an active tag.
    [[nodiscard]] core::Result<bool> activate(const core::DerivationId& derivation_id,
                                              const core::SupportActivationId& activation_id) {
        telemetry::Span span{"hypothesis.registry.activate", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        span.attribute("recode.hypothesis.derivation_id", derivation_id.value());
        span.attribute("recode.hypothesis.activation_id", activation_id.value());
        std::unique_lock lock(mutex_);
        if (activation_id.empty() || !derivation_slots_.contains(derivation_id)) {
            const auto error =
                core::Error::make(core::DiagnosticCode::resource_mismatch,
                                  "A support activation requires an existing recipe and a non-empty tag",
                                  "Publish the derivation first and provide a fresh stable activation ID.");
            span.fail("Support activation target is missing");
            telemetry::log(telemetry::Severity::warning, "hypothesis", "Support activation target is unavailable",
                           std::array{telemetry::Field{"recode.hypothesis.derivation_id", derivation_id.value()},
                                      telemetry::Field{"recode.hypothesis.activation_id", activation_id.value()},
                                      telemetry::Field{"recode.error.code", static_cast<std::int64_t>(error.code)},
                                      telemetry::Field{"recode.error.message", error.message},
                                      telemetry::Field{"recode.error.remediation", error.remediation}});
            return std::unexpected(error);
        }
        if (const auto prior = activation_derivations_.find(activation_id); prior != activation_derivations_.end()) {
            if (prior->second != derivation_id) {
                const auto error = core::Error::make(core::DiagnosticCode::conflict,
                                                     "A support activation ID is already bound to another recipe",
                                                     "Use a unique activation ID for each independent assertion.");
                span.fail("Support activation ID collision rejected");
                telemetry::log(
                    telemetry::Severity::error, "hypothesis",
                    "Support activation identity collides with another recipe",
                    std::array{telemetry::Field{"recode.hypothesis.derivation_id", derivation_id.value()},
                               telemetry::Field{"recode.hypothesis.activation_id", activation_id.value()},
                               telemetry::Field{"recode.hypothesis.existing_derivation_id", prior->second.value()},
                               telemetry::Field{"recode.error.code", static_cast<std::int64_t>(error.code)},
                               telemetry::Field{"recode.error.message", error.message},
                               telemetry::Field{"recode.error.remediation", error.remediation}});
                return std::unexpected(error);
            }
            if (withdrawn_activations_.contains(activation_id)) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict, "A withdrawn support activation cannot be replayed as new evidence",
                    "Publish a new activation ID for a new causal assertion.");
                span.fail("Withdrawn support activation replay rejected");
                telemetry::log(telemetry::Severity::warning, "hypothesis",
                               "A withdrawn support activation was replayed as new evidence",
                               std::array{telemetry::Field{"recode.hypothesis.derivation_id", derivation_id.value()},
                                          telemetry::Field{"recode.hypothesis.activation_id", activation_id.value()},
                                          telemetry::Field{"recode.error.code", static_cast<std::int64_t>(error.code)},
                                          telemetry::Field{"recode.error.message", error.message},
                                          telemetry::Field{"recode.error.remediation", error.remediation}});
                return std::unexpected(error);
            }
            span.result("duplicate");
            telemetry::log(telemetry::Severity::debug, "hypothesis", "Support activation retry was idempotent",
                           std::array{telemetry::Field{"recode.hypothesis.derivation_id", derivation_id.value()},
                                      telemetry::Field{"recode.hypothesis.activation_id", activation_id.value()}});
            return false;
        }
        activation_derivations_.emplace(activation_id, derivation_id);
        active_activations_[derivation_id].insert(activation_id);
        span.result("activated");
        telemetry::log(telemetry::Severity::info, "hypothesis", "Activated a derivation support recipe",
                       std::array{telemetry::Field{"recode.hypothesis.derivation_id", derivation_id.value()},
                                  telemetry::Field{"recode.hypothesis.activation_id", activation_id.value()},
                                  telemetry::Field{"recode.hypothesis.active_recipe_count",
                                                   static_cast<std::int64_t>(active_activations_.size())}});
        return true;
    }

    /// Withdraws one observed activation tag without deleting its hypothesis or immutable recipe.
    /// @param activation_id Support assertion whose active visibility is being withdrawn.
    /// @return True when a previously active assertion was withdrawn; false for an idempotent repeated withdrawal.
    [[nodiscard]] core::Result<bool> withdraw(const core::SupportActivationId& activation_id) {
        telemetry::Span span{"hypothesis.registry.withdraw", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        span.attribute("recode.hypothesis.activation_id", activation_id.value());
        std::unique_lock lock(mutex_);
        const auto found = activation_derivations_.find(activation_id);
        if (activation_id.empty() || found == activation_derivations_.end()) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_mismatch, "The support activation to withdraw is not known",
                "Refresh the snapshot and provide an activation observed by this registry.");
            span.fail("Support activation is unknown");
            telemetry::log(telemetry::Severity::warning, "hypothesis", "Unknown support activation withdrawal",
                           std::array{telemetry::Field{"recode.hypothesis.activation_id", activation_id.value()},
                                      telemetry::Field{"recode.error.code", static_cast<std::int64_t>(error.code)},
                                      telemetry::Field{"recode.error.message", error.message},
                                      telemetry::Field{"recode.error.remediation", error.remediation}});
            return std::unexpected(error);
        }
        if (withdrawn_activations_.contains(activation_id)) {
            span.result("duplicate");
            telemetry::log(telemetry::Severity::debug, "hypothesis", "Support withdrawal retry was idempotent",
                           std::array{telemetry::Field{"recode.hypothesis.activation_id", activation_id.value()},
                                      telemetry::Field{"recode.hypothesis.derivation_id", found->second.value()}});
            return false;
        }
        withdrawn_activations_.insert(activation_id);
        auto& active = active_activations_.at(found->second);
        active.erase(activation_id);
        if (active.empty())
            active_activations_.erase(found->second);
        span.result("withdrawn");
        telemetry::log(telemetry::Severity::info, "hypothesis", "Withdrew one derivation activation",
                       std::array{telemetry::Field{"recode.hypothesis.activation_id", activation_id.value()},
                                  telemetry::Field{"recode.hypothesis.derivation_id", found->second.value()},
                                  telemetry::Field{"recode.hypothesis.active_recipe_count",
                                                   static_cast<std::int64_t>(active_activations_.size())}});
        return true;
    }

    /// Replaces every support assertion owned by one completed producer/scope run as one staged registry mutation.
    /// @param publication Exact complete output, producer semantics, scope, and read-set fingerprint to install.
    /// @return True when the stored completed set changed; false for an identical still-active publication.
    /// @errors Rejects missing recipes, scope mismatch, reused/foreign activation IDs, and tag churn for retained
    /// output.
    [[nodiscard]] core::Result<bool>
    replace_producer_publication_set(const core::events::HypothesisProducerPublicationSet& publication) {
        telemetry::Span span{"hypothesis.registry.replace_producer_publication_set", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        span.attribute("recode.hypothesis.producer.id", publication.producer_id);
        span.attribute("recode.hypothesis.producer.version", publication.producer_version);
        span.attribute("recode.hypothesis.scope", publication.scope.value());
        span.attribute("recode.hypothesis.read_set_fingerprint", publication.read_set_fingerprint);
        span.attribute("recode.hypothesis.producer.output_count",
                       static_cast<std::int64_t>(publication.activations.size()));
        telemetry::log(
            telemetry::Severity::debug, "hypothesis", "Producer publication reconciliation started",
            std::array{telemetry::Field{"recode.hypothesis.producer.id", publication.producer_id},
                       telemetry::Field{"recode.hypothesis.producer.version", publication.producer_version},
                       telemetry::Field{"recode.hypothesis.scope", publication.scope.value()},
                       telemetry::Field{"recode.hypothesis.read_set_fingerprint", publication.read_set_fingerprint},
                       telemetry::Field{"recode.hypothesis.producer.output_count",
                                        static_cast<std::int64_t>(publication.activations.size())}});
        if (telemetry::enabled(telemetry::Severity::trace, "hypothesis")) {
            constexpr std::size_t maximum_logged_publication_entries = 32U;
            const auto logged_count = std::min(publication.activations.size(), maximum_logged_publication_entries);
            for (std::size_t index = 0U; index < logged_count; ++index) {
                const auto& activation = publication.activations[index];
                telemetry::log(
                    telemetry::Severity::trace, "hypothesis", "Producer proposed an output activation",
                    std::array{telemetry::Field{"recode.hypothesis.producer.id", publication.producer_id},
                               telemetry::Field{"recode.hypothesis.scope", publication.scope.value()},
                               telemetry::Field{"recode.hypothesis.derivation_id", activation.derivation_id.value()},
                               telemetry::Field{"recode.hypothesis.activation_id", activation.activation_id.value()},
                               telemetry::Field{"recode.hypothesis.output_index", static_cast<std::int64_t>(index)}});
            }
            if (publication.activations.size() > logged_count)
                telemetry::log(telemetry::Severity::trace, "hypothesis",
                               "Producer output activation trace reached its bounded item limit",
                               std::array{telemetry::Field{"recode.hypothesis.producer.id", publication.producer_id},
                                          telemetry::Field{"recode.hypothesis.unlogged_output_count",
                                                           static_cast<std::int64_t>(publication.activations.size() -
                                                                                     logged_count)}});
        }
        if (publication.producer_id.empty() || publication.producer_version.empty() ||
            publication.scope.value().empty() || publication.read_set_fingerprint.empty()) {
            span.fail("Completed producer publication identity is incomplete");
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A completed producer publication requires producer, version, scope, and read-set fingerprint");
            telemetry::log(
                telemetry::Severity::warning, "hypothesis", "Incomplete producer publication rejected",
                std::array{telemetry::Field{"recode.hypothesis.producer.id", publication.producer_id},
                           telemetry::Field{"recode.hypothesis.producer.version", publication.producer_version},
                           telemetry::Field{"recode.hypothesis.scope", publication.scope.value()},
                           telemetry::Field{"recode.hypothesis.producer.output_count",
                                            static_cast<std::int64_t>(publication.activations.size())},
                           telemetry::Field{"recode.error.code", static_cast<std::int64_t>(error.code)},
                           telemetry::Field{"recode.error.message", error.message}});
            return std::unexpected(error);
        }

        auto proposed = publication.activations;
        std::ranges::sort(proposed, {}, &core::events::HypothesisSupportActivation::derivation_id);
        std::set<core::SupportActivationId> proposed_activation_ids;
        for (std::size_t index = 0; index < proposed.size(); ++index) {
            if (proposed[index].derivation_id.empty() || proposed[index].activation_id.empty() ||
                (index > 0U && proposed[index - 1U].derivation_id == proposed[index].derivation_id) ||
                !proposed_activation_ids.insert(proposed[index].activation_id).second) {
                span.fail("Completed producer publication contains malformed or duplicate output");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A producer publication must contain unique non-empty activations for unique derivations"));
            }
        }

        const ProducerPublicationKey key{publication.producer_id, publication.scope.value()};
        std::unique_lock lock(mutex_);
        const auto previous = producer_publication_sets_.find(key);
        const auto prior_activation_for =
            [&](const core::DerivationId& derivation) -> const core::events::HypothesisSupportActivation* {
            if (previous == producer_publication_sets_.end())
                return nullptr;
            const auto found = std::ranges::lower_bound(previous->second.activations, derivation, {},
                                                        &core::events::HypothesisSupportActivation::derivation_id);
            return found != previous->second.activations.end() && found->derivation_id == derivation ? &*found
                                                                                                     : nullptr;
        };

        std::size_t retained_count{};
        for (const auto& activation : proposed) {
            const auto derivation_slot = derivation_slots_.find(activation.derivation_id);
            if (derivation_slot == derivation_slots_.end()) {
                span.fail("Completed producer publication references a missing derivation");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::resource_mismatch,
                                      "A completed producer publication can activate only registered derivations"));
            }
            if (derivations_[derivation_slot->second].scope != publication.scope) {
                span.fail("Completed producer publication crosses its declared scope");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A producer publication may contain only derivations from its exact declared scope"));
            }

            const auto* prior = prior_activation_for(activation.derivation_id);
            const bool prior_tag_is_live = prior != nullptr && !withdrawn_activations_.contains(prior->activation_id) &&
                                           activation_derivations_.contains(prior->activation_id) &&
                                           activation_derivations_.at(prior->activation_id) == activation.derivation_id;
            if (prior != nullptr && prior_tag_is_live && prior->activation_id != activation.activation_id) {
                span.fail("A retained producer output changed its live activation identity");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "A retained derivation must keep its existing producer activation during replacement",
                    "Reuse the live activation tag for unchanged output and create fresh tags only for new output."));
            }
            if (prior != nullptr && prior->activation_id == activation.activation_id && !prior_tag_is_live) {
                span.fail("A completed producer publication attempted to reuse a retired activation");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::conflict,
                                      "A retired producer activation cannot be revived by a later completed run",
                                      "Create a fresh activation ID for newly supported output."));
            }

            const auto existing_tag = activation_derivations_.find(activation.activation_id);
            if (existing_tag != activation_derivations_.end()) {
                const bool is_retained = prior_tag_is_live && prior->activation_id == activation.activation_id &&
                                         existing_tag->second == activation.derivation_id;
                if (!is_retained) {
                    span.fail("Completed producer publication attempted to claim an existing activation tag");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "A producer publication cannot claim a user, foreign-producer, or retired activation tag",
                        "Use a fresh activation identity owned by this producer/scope."));
                }
                ++retained_count;
            } else if (withdrawn_activations_.contains(activation.activation_id) ||
                       producer_activation_owners_.contains(activation.activation_id)) {
                span.fail("Completed producer publication attempted to reuse a historical activation tag");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::conflict,
                                      "A historical producer activation identity cannot be reused after retirement",
                                      "Create a fresh activation ID for newly supported output."));
            }

            if (const auto owner = producer_activation_owners_.find(activation.activation_id);
                owner != producer_activation_owners_.end() && owner->second != key) {
                span.fail("Completed producer publication attempted to cross producer or scope ownership");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "A producer activation tag is permanently bound to its original producer and scope"));
            }
        }

        const bool identical_set = previous != producer_publication_sets_.end() &&
                                   previous->second.producer_version == publication.producer_version &&
                                   previous->second.read_set_fingerprint == publication.read_set_fingerprint &&
                                   previous->second.activations == proposed && retained_count == proposed.size();
        if (identical_set) {
            span.result("unchanged");
            telemetry::log(
                telemetry::Severity::debug, "hypothesis",
                "Producer publication is unchanged at the current read-set fingerprint",
                std::array{
                    telemetry::Field{"recode.hypothesis.producer.id", publication.producer_id},
                    telemetry::Field{"recode.hypothesis.producer.version", publication.producer_version},
                    telemetry::Field{"recode.hypothesis.scope", publication.scope.value()},
                    telemetry::Field{"recode.hypothesis.read_set_fingerprint", publication.read_set_fingerprint},
                    telemetry::Field{"recode.hypothesis.producer.output_count",
                                     static_cast<std::int64_t>(proposed.size())},
                    telemetry::Field{"recode.hypothesis.retained_count", static_cast<std::int64_t>(retained_count)}});
            return false;
        }

        std::set<core::SupportActivationId> retained_tags;
        for (const auto& activation : proposed)
            if (const auto* prior = prior_activation_for(activation.derivation_id);
                prior != nullptr && prior->activation_id == activation.activation_id &&
                !withdrawn_activations_.contains(prior->activation_id))
                retained_tags.insert(activation.activation_id);

        std::size_t withdrawn_count{};
        if (previous != producer_publication_sets_.end()) {
            for (const auto& prior : previous->second.activations) {
                if (retained_tags.contains(prior.activation_id) || withdrawn_activations_.contains(prior.activation_id))
                    continue;
                withdrawn_activations_.insert(prior.activation_id);
                auto active = active_activations_.find(prior.derivation_id);
                if (active != active_activations_.end()) {
                    active->second.erase(prior.activation_id);
                    if (active->second.empty())
                        active_activations_.erase(active);
                }
                ++withdrawn_count;
            }
        }

        std::size_t activated_count{};
        for (const auto& activation : proposed) {
            if (retained_tags.contains(activation.activation_id))
                continue;
            activation_derivations_.emplace(activation.activation_id, activation.derivation_id);
            active_activations_[activation.derivation_id].insert(activation.activation_id);
            producer_activation_owners_.emplace(activation.activation_id, key);
            ++activated_count;
        }
        producer_publication_sets_.insert_or_assign(
            key, ProducerPublicationState{publication.producer_version, publication.read_set_fingerprint, proposed});
        span.attribute("recode.hypothesis.producer.retained_count", static_cast<std::int64_t>(retained_count));
        span.attribute("recode.hypothesis.producer.activated_count", static_cast<std::int64_t>(activated_count));
        span.attribute("recode.hypothesis.producer.withdrawn_count", static_cast<std::int64_t>(withdrawn_count));
        span.result("replaced");
        telemetry::log(
            telemetry::Severity::info, "hypothesis", "Replaced a completed producer publication set",
            std::array{
                telemetry::Field{"recode.hypothesis.producer.output_count", static_cast<std::int64_t>(proposed.size())},
                telemetry::Field{"recode.hypothesis.producer.id", publication.producer_id},
                telemetry::Field{"recode.hypothesis.producer.version", publication.producer_version},
                telemetry::Field{"recode.hypothesis.scope", publication.scope.value()},
                telemetry::Field{"recode.hypothesis.read_set_fingerprint", publication.read_set_fingerprint},
                telemetry::Field{"recode.hypothesis.producer.retained_count",
                                 static_cast<std::int64_t>(retained_count)},
                telemetry::Field{"recode.hypothesis.producer.activated_count",
                                 static_cast<std::int64_t>(activated_count)},
                telemetry::Field{"recode.hypothesis.producer.withdrawn_count",
                                 static_cast<std::int64_t>(withdrawn_count)}});
        return true;
    }

    /// Returns a copied proposition by its stable semantic ID.
    /// @param id Stable identity of the immutable proposition to retrieve.
    [[nodiscard]] std::optional<core::HypothesisRecord> get(const core::HypothesisId& id) const {
        std::shared_lock lock(mutex_);
        const auto found = slots_by_id_.find(id);
        return found == slots_by_id_.end() ? std::nullopt
                                           : std::optional<core::HypothesisRecord>{hypotheses_[found->second]};
    }

    /// Copies a bounded payload range and small identity fields without copying the complete record payload.
    /// @param id Stable hypothesis identity whose payload is being read.
    /// @param byte_offset First payload byte represented by the returned slice.
    /// @param max_bytes Maximum number of payload bytes copied by this call.
    /// @return One exact byte slice, or no value for an unknown identity, invalid offset, or empty budget.
    [[nodiscard]] std::optional<core::HypothesisPayloadSlice>
    payload_slice(const core::HypothesisId& id, std::size_t byte_offset, std::size_t max_bytes) const {
        if (max_bytes == 0U)
            return std::nullopt;
        std::shared_lock lock(mutex_);
        const auto found = slots_by_id_.find(id);
        if (found == slots_by_id_.end())
            return std::nullopt;
        const auto& record = hypotheses_[found->second];
        const auto& payload = record.identity.payload_key;
        if (byte_offset > payload.size())
            return std::nullopt;

        auto chunk_bytes = payload.substr(byte_offset, max_bytes);
        const auto has_more = byte_offset + chunk_bytes.size() < payload.size();
        return core::HypothesisPayloadSlice{record.id,
                                            record.identity.kind,
                                            record.identity.subject,
                                            record.identity.scope,
                                            record.identity.required_references,
                                            payload.size(),
                                            byte_offset,
                                            std::move(chunk_bytes),
                                            has_more};
    }

    /// Builds one bounded typed CFG/DFG page while borrowing the immutable stored payload under a read lock.
    /// @param id Stable graph hypothesis whose native records are requested.
    /// @param section Graph collection to page from the stored CFG or DFG payload.
    /// @param offset Zero-based item offset in deterministic graph/operand order.
    /// @param limit Positive page size, bounded by the portable graph decoder.
    /// @return Typed graph page or a diagnostic for a missing identity, invalid section, or corrupt stored payload.
    [[nodiscard]] core::Result<core::HighPcodeGraphPage> graph_page(const core::HypothesisId& id,
                                                                    core::HighPcodeGraphSection section,
                                                                    std::size_t offset, std::size_t limit) const {
        std::shared_lock lock(mutex_);
        const auto found = slots_by_id_.find(id);
        if (found == slots_by_id_.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "The requested graph hypothesis does not exist"));
        const auto& record = hypotheses_[found->second];
        return core::page_high_pcode_graph_payload(record.identity.kind, record.identity.payload_key, section, offset,
                                                   limit, id.value());
    }

    /// Resolves a registry handle only while its captured epoch is current.
    /// @param handle Snapshot-local dense handle to validate and resolve.
    [[nodiscard]] std::optional<core::HypothesisRecord> get(HypothesisHandle handle) const {
        std::shared_lock lock(mutex_);
        if (handle.epoch != handle_epoch_ || handle.slot >= hypotheses_.size())
            return std::nullopt;
        return hypotheses_[handle.slot];
    }

    /// Returns a copied immutable recipe by its stable derivation identity.
    /// @param id Stable identity of the sufficient recipe to retrieve.
    [[nodiscard]] std::optional<core::DerivationRecord> get_derivation(const core::DerivationId& id) const {
        std::shared_lock lock(mutex_);
        const auto found = derivation_slots_.find(id);
        return found == derivation_slots_.end() ? std::nullopt
                                                : std::optional<core::DerivationRecord>{derivations_[found->second]};
    }

    /// Returns every registered alternative for one stable subject in deterministic ID order.
    /// @param subject Stable question anchor whose candidate propositions are requested.
    [[nodiscard]] std::vector<core::HypothesisId> for_subject(const core::SubjectRef& subject) const {
        std::shared_lock lock(mutex_);
        return indexed_ids_locked(by_subject_, subject);
    }

    /// Returns all historical body candidates whose half-open claims contain one exact resource address.
    /// @param resource_identity Stable resource partition used in the candidate's body subject.
    /// @param address Space-aware program address tested against the candidate's body intervals.
    /// @return Candidate IDs in deterministic order; callers query eligibility independently.
    [[nodiscard]] std::vector<core::HypothesisId>
    function_body_candidates_containing(std::string_view resource_identity, const core::Address& address) const {
        std::shared_lock lock(mutex_);
        return function_body_candidates_containing_locked(function_body_intervals_, resource_identity, address);
    }

    /// Returns every registered proposition of one stable kind in deterministic ID order.
    /// @param kind Versioned hypothesis kind name whose rows are requested.
    [[nodiscard]] std::vector<core::HypothesisId> of_kind(std::string_view kind) const {
        std::shared_lock lock(mutex_);
        const auto found = by_kind_.find(std::string{kind});
        if (found == by_kind_.end())
            return {};
        auto result = found->second;
        std::ranges::sort(result);
        return result;
    }

    /// Returns hypotheses that have an exact ownership or mandatory-reference edge from the supplied owner.
    /// @param owner Stable hypothesis whose owned hypotheses are requested.
    [[nodiscard]] std::vector<core::HypothesisId> required_users_of(const core::HypothesisId& owner) const {
        std::shared_lock lock(mutex_);
        return indexed_ids_locked(required_users_, owner);
    }

    /// Returns immutable recipes that use the supplied hypothesis as evidence, not as an owner reference.
    /// @param premise Evidence hypothesis whose recipe dependents are requested.
    [[nodiscard]] std::vector<core::DerivationId> recipe_dependents_of(const core::HypothesisId& premise) const {
        std::shared_lock lock(mutex_);
        const auto found = recipe_dependents_.find(premise);
        if (found == recipe_dependents_.end())
            return {};
        auto result = found->second;
        std::ranges::sort(result);
        return result;
    }

    /// Returns one bounded page of sufficient recipes concluding a proposition, including inactive history.
    /// @param conclusion Immutable hypothesis whose alternative proofs are requested.
    /// @param offset Zero-based recipe position in the stable conclusion index.
    /// @param limit Maximum recipe IDs copied; must be between 1 and 64.
    /// @return Derivation IDs in stable order, independent of registry insertion order.
    [[nodiscard]] core::Result<core::SupportingDerivationPage>
    supporting_derivations(const core::HypothesisId& conclusion, std::size_t offset, std::size_t limit) const {
        if (limit == 0U || limit > 64U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A support recipe page limit must be from 1 through 64"));
        std::shared_lock lock(mutex_);
        const auto found = derivations_by_conclusion_.find(conclusion);
        const auto total = found == derivations_by_conclusion_.end() ? 0U : found->second.size();
        if (offset > total)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A support recipe page offset is out of range"));
        core::SupportingDerivationPage page{offset, total, {}};
        if (found == derivations_by_conclusion_.end())
            return page;
        const auto count = std::min(limit, total - offset);
        page.derivation_ids.reserve(count);
        for (std::size_t index = offset; index < offset + count; ++index)
            page.derivation_ids.push_back(derivations_[found->second[index]].id);
        return page;
    }

    /// Returns a bounded direct dependency page while holding one consistent registry read lock.
    /// @param id Owner, conclusion, or premise that anchors the requested relation.
    /// @param mode Selects owned children, recipes concluding the ID, or recipes using it as evidence.
    /// @param offset Zero-based stable position in the selected relation index.
    /// @param limit Maximum references copied; must be between 1 and 64.
    /// @return Typed dependency references, or a diagnostic for invalid page bounds.
    [[nodiscard]] core::Result<core::HypothesisDependencyPage>
    hypothesis_dependencies(const core::HypothesisId& id, core::HypothesisDependencyMode mode, std::size_t offset,
                            std::size_t limit) const;

    /// Returns one bounded subject-local proposition page through a scoped registry read lease.
    /// @param subject Stable question anchor whose alternatives are requested.
    /// @param kind Optional exact versioned-kind filter.
    /// @param scope Optional exact applicability-scope filter.
    /// @param offset Zero-based position in stable filtered identity order.
    /// @param limit Maximum summaries copied; values must be between 1 and 64.
    /// @return Candidate summaries with current grounded-support status or a diagnostic for invalid bounds.
    [[nodiscard]] core::Result<core::HypothesisCandidatePage>
    hypothesis_candidates(const core::SubjectRef& subject, const std::optional<std::string>& kind,
                          const std::optional<core::ScopeRef>& scope, std::size_t offset, std::size_t limit) const;

    /// Returns the currently active assertion tags attached to one immutable recipe.
    /// @param derivation_id Stable recipe identity whose live activations are requested.
    [[nodiscard]] std::vector<core::SupportActivationId>
    active_activations_of(const core::DerivationId& derivation_id) const {
        std::shared_lock lock(mutex_);
        const auto found = active_activations_.find(derivation_id);
        if (found == active_activations_.end())
            return {};
        return {found->second.begin(), found->second.end()};
    }

    /// Resolves a durable activation tag to the immutable recipe that owns its lifecycle.
    /// @param activation_id Assertion tag observed in an activation or withdrawal event.
    /// @return The registered recipe, or no value when the tag is not known to this registry.
    [[nodiscard]] std::optional<core::DerivationRecord>
    derivation_for_activation(const core::SupportActivationId& activation_id) const {
        std::shared_lock lock(mutex_);
        const auto activation = activation_derivations_.find(activation_id);
        if (activation == activation_derivations_.end())
            return std::nullopt;
        const auto recipe = derivation_slots_.find(activation->second);
        return recipe == derivation_slots_.end() ? std::nullopt
                                                 : std::optional<core::DerivationRecord>{derivations_[recipe->second]};
    }

    /// Computes the least grounded support closure so unsupported cycles never justify themselves.
    /// @return Stable hypothesis IDs that have at least one active sufficient recipe and all mandatory references.
    [[nodiscard]] std::vector<core::HypothesisId> eligible_hypotheses() const {
        telemetry::Span span{"hypothesis.registry.eligibility", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        std::shared_lock lock(mutex_);
        GroundedSupportSummary summary;
        auto result = eligible_hypotheses_locked(nullptr, &summary);
        annotate_grounded_support_summary(span, summary);
        span.attribute("recode.hypothesis.eligible_count", static_cast<std::int64_t>(result.size()));
        span.result("evaluated");
        return result;
    }

    /// Counts the bounded work surface needed to compute an eligibility-backed model view.
    /// @param stop_after Maximum work-item count the caller is prepared to inspect.
    /// @return Exact count when it is at most `stop_after`, otherwise `stop_after + 1` as an over-budget sentinel.
    /// @sideeffects None; the registry is only inspected under a shared lock.
    [[nodiscard]] std::size_t bounded_query_work_item_count(std::size_t stop_after) const {
        std::shared_lock lock(mutex_);
        std::size_t count{};
        const auto account = [&](std::size_t amount) {
            if (amount > stop_after - std::min(count, stop_after)) {
                count = stop_after == std::numeric_limits<std::size_t>::max() ? stop_after : stop_after + 1U;
                return false;
            }
            count += amount;
            return true;
        };
        if (!account(hypotheses_.size()) || !account(derivations_.size()) || !account(active_activations_.size()))
            return count;
        // Eligibility walks each proof input and mandatory owner; count those links so a small registry with one
        // pathological high-fan-in recipe cannot bypass the page work cap.
        for (const auto& hypothesis : hypotheses_)
            if (!account(hypothesis.identity.required_references.size()))
                return count;
        for (const auto& derivation : derivations_)
            if (!account(derivation.premises.size()))
                return count;
        return count;
    }

    /// Returns all active recipes whose complete AND-input set is eligible under the current registry state.
    /// @return Stable recipe IDs that are active and fully grounded in the current registry epoch.
    [[nodiscard]] std::vector<core::DerivationId> eligible_derivations() const {
        telemetry::Span span{"hypothesis.registry.eligible_derivations", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        std::shared_lock lock(mutex_);
        GroundedSupportSummary summary;
        auto result = eligible_derivations_locked(&summary);
        annotate_grounded_support_summary(span, summary);
        span.attribute("recode.hypothesis.eligible_recipe_count", static_cast<std::int64_t>(result.size()));
        span.result("evaluated");
        return result;
    }

    /// Invalidates every outstanding dense handle while preserving stable IDs and semantic rows.
    /// @return Success after advancing the snapshot epoch, or a diagnostic if the epoch cannot advance safely.
    [[nodiscard]] core::Result<void> advance_handle_epoch() {
        telemetry::Span span{"hypothesis.registry.handle_epoch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        std::unique_lock lock(mutex_);
        if (handle_epoch_ == std::numeric_limits<std::uint64_t>::max()) {
            span.fail("Hypothesis handle epoch is exhausted");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "The hypothesis handle epoch is exhausted",
                "Create a fresh registry snapshot before allocating more handles."));
        }
        ++handle_epoch_;
        span.attribute("recode.hypothesis.handle_epoch", static_cast<std::int64_t>(handle_epoch_));
        span.result("advanced");
        return {};
    }

private:
    /// Allows a read view to query several indexes under the single lock it owns.
    friend class HypothesisReadView;

    /// Inserts each validated half-open range and repairs prefix maxima after its sorted insertion point.
    /// @param subject Canonical body subject whose resource and address space partition the index.
    /// @param payload Validated body payload containing normalized, non-overlapping intervals.
    /// @param id Immutable candidate identity attached to every indexed interval.
    void index_function_body_locked(const core::FunctionBodySubject& subject,
                                    const core::FunctionBodyHypothesisPayload& payload, const core::HypothesisId& id) {
        auto& entries = function_body_intervals_[{subject.resource_identity, subject.entry.space.name()}];
        for (const auto& range : payload.body_ranges) {
            const auto position =
                std::lower_bound(entries.begin(), entries.end(), range.start,
                                 [](const auto& entry, std::uint64_t start) { return entry.range.start < start; });
            const auto index = static_cast<std::size_t>(position - entries.begin());
            entries.insert(position, FunctionBodyIntervalIndexEntry{range, id, range.end_exclusive});
            for (std::size_t current = index; current < entries.size(); ++current) {
                const auto prior_max = current == 0U ? 0U : entries[current - 1U].prefix_max_end_exclusive;
                entries[current].prefix_max_end_exclusive = std::max(prior_max, entries[current].range.end_exclusive);
            }
        }
    }

    /// Reads one point from sorted interval postings and stops when all earlier ranges end before that point.
    /// @param index Resource/space interval postings with prefix maximum ends maintained by the writer.
    /// @param resource_identity Exact resource partition requested by the caller.
    /// @param address Address whose containing body candidates are requested.
    /// @return Sorted unique candidate IDs containing the address under half-open range semantics.
    [[nodiscard]] static std::vector<core::HypothesisId> function_body_candidates_containing_locked(
        const std::map<FunctionBodyIntervalPartition, std::vector<FunctionBodyIntervalIndexEntry>>& index,
        std::string_view resource_identity, const core::Address& address) {
        const auto partition = index.find({std::string{resource_identity}, address.space.name()});
        if (partition == index.end())
            return {};

        const auto& entries = partition->second;
        auto candidate =
            std::upper_bound(entries.begin(), entries.end(), address.offset,
                             [](std::uint64_t offset, const auto& entry) { return offset < entry.range.start; });
        std::vector<core::HypothesisId> result;
        while (candidate != entries.begin()) {
            --candidate;
            if (candidate->prefix_max_end_exclusive <= address.offset)
                break;
            if (candidate->range.start <= address.offset && address.offset < candidate->range.end_exclusive)
                result.push_back(candidate->hypothesis_id);
        }
        std::ranges::sort(result);
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

    /// Returns IDs from one secondary index after sorting for deterministic API behavior.
    /// @param index Secondary identity index maintained by the registry writer.
    /// @param key Lookup key whose indexed proposition identities are requested.
    [[nodiscard]] static std::vector<core::HypothesisId>
    indexed_ids_locked(const std::map<core::SubjectRef, std::vector<core::HypothesisId>>& index,
                       const core::SubjectRef& key) {
        const auto found = index.find(key);
        if (found == index.end())
            return {};
        auto result = found->second;
        std::ranges::sort(result);
        return result;
    }

    /// Returns IDs from the required-reference reverse index after sorting for deterministic API behavior.
    /// @param index Reverse ownership index maintained by the registry writer.
    /// @param key Lookup key whose required users are requested.
    [[nodiscard]] static std::vector<core::HypothesisId>
    indexed_ids_locked(const std::map<core::HypothesisId, std::vector<core::HypothesisId>>& index,
                       const core::HypothesisId& key) {
        const auto found = index.find(key);
        if (found == index.end())
            return {};
        auto result = found->second;
        std::ranges::sort(result);
        return result;
    }

    /// Builds the complete dependency set from one recipe's evidence premises and its target's mandatory owners.
    /// @param derivation Immutable recipe whose target-owner and proof dependencies are being combined.
    [[nodiscard]] std::vector<core::HypothesisId>
    dependencies_for_locked(const core::DerivationRecord& derivation) const {
        auto result = derivation.premises;
        const auto target = slots_by_id_.find(derivation.conclusion);
        if (target != slots_by_id_.end()) {
            const auto& owners = hypotheses_[target->second].identity.required_references;
            result.insert(result.end(), owners.begin(), owners.end());
        }
        std::ranges::sort(result);
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

    /// Tests whether existing required-reference or recipe edges lead from a dependency to a target.
    /// @param start Hypothesis from which the existing dependency graph is traversed.
    /// @param target Hypothesis whose reachability would complete a proof cycle.
    [[nodiscard]] bool reaches_locked(const core::HypothesisId& start, const core::HypothesisId& target) const {
        std::vector<core::HypothesisId> pending{start};
        std::set<core::HypothesisId> visited;
        while (!pending.empty()) {
            auto current = std::move(pending.back());
            pending.pop_back();
            if (current == target)
                return true;
            if (!visited.insert(current).second)
                continue;
            const auto slot = slots_by_id_.find(current);
            if (slot != slots_by_id_.end()) {
                const auto& owners = hypotheses_[slot->second].identity.required_references;
                pending.insert(pending.end(), owners.begin(), owners.end());
            }
            if (const auto recipes = derivations_by_conclusion_.find(current);
                recipes != derivations_by_conclusion_.end())
                for (const auto recipe_slot : recipes->second) {
                    const auto& premises = derivations_[recipe_slot].premises;
                    pending.insert(pending.end(), premises.begin(), premises.end());
                }
        }
        return false;
    }

    /// Copies bounded aggregate closure counts to the span that owns the eligibility query.
    /// @param span Query span that already represents the caller's useful operation boundary.
    /// @param summary Counts collected during the same closure traversal.
    /// @sideeffects Adds bounded counters and, only when TRACE is enabled, capped identity samples.
    void annotate_grounded_support_summary(telemetry::Span& span, const GroundedSupportSummary& summary) const {
        span.attribute("recode.hypothesis.eligibility.active_recipe_count",
                       static_cast<std::int64_t>(summary.active_recipe_count));
        span.attribute("recode.hypothesis.eligibility.inactive_recipe_count",
                       static_cast<std::int64_t>(summary.inactive_recipe_count));
        span.attribute("recode.hypothesis.eligibility.scope_filtered_recipe_count",
                       static_cast<std::int64_t>(summary.scope_filtered_recipe_count));
        span.attribute("recode.hypothesis.eligibility.scope_filter_applied", summary.scope_filter_applied);
        span.attribute("recode.hypothesis.eligibility.missing_conclusion_count",
                       static_cast<std::int64_t>(summary.missing_conclusion_count));
        span.attribute("recode.hypothesis.eligibility.root_recipe_count",
                       static_cast<std::int64_t>(summary.root_recipe_count));
        span.attribute("recode.hypothesis.eligibility.dependency_edge_count",
                       static_cast<std::int64_t>(summary.dependency_edge_count));
        span.attribute("recode.hypothesis.eligibility.grounded_conclusion_count",
                       static_cast<std::int64_t>(summary.grounded_conclusion_count));
        span.attribute("recode.hypothesis.eligibility.remaining_unsatisfied_recipe_count",
                       static_cast<std::int64_t>(summary.remaining_unsatisfied_recipe_count));
        span.attribute("recode.hypothesis.eligibility.remaining_unsatisfied_dependency_count",
                       static_cast<std::int64_t>(summary.remaining_unsatisfied_dependency_count));
        if (summary.remaining_unsatisfied_recipe_count > 0U)
            span.attribute("recode.hypothesis.eligibility.unsatisfied_reason",
                           "mandatory_dependencies_not_grounded");
        if (!telemetry::enabled(telemetry::Severity::trace, "hypothesis"))
            return;

        /// Joins the already capped identity samples without turning individual IDs into metric dimensions.
        const auto join_samples = [](const std::vector<std::string>& samples) {
            std::string result;
            for (const auto& sample : samples) {
                if (!result.empty())
                    result.push_back(',');
                result.append(sample);
            }
            return result;
        };
        constexpr std::size_t maximum_samples = 16U;
        const auto sampled_count = summary.root_samples.size() + summary.unsatisfied_recipe_samples.size();
        const auto observed_count = summary.root_recipe_count + summary.remaining_unsatisfied_recipe_count;
        span.attribute("recode.hypothesis.eligibility.root_samples", join_samples(summary.root_samples));
        span.attribute("recode.hypothesis.eligibility.unsatisfied_recipe_samples",
                       join_samples(summary.unsatisfied_recipe_samples));
        span.attribute("recode.hypothesis.eligibility.trace_sample_suppressed_count",
                       static_cast<std::int64_t>(observed_count > sampled_count ? observed_count - sampled_count : 0U));
        span.attribute("recode.hypothesis.eligibility.trace_sample_limit", static_cast<std::int64_t>(maximum_samples));
    }

    /// Computes grounded eligibility with a queue, respecting recipe scope, AND-premises, and OR alternatives.
    /// @param requested_scope Optional applicability context; null preserves the registry-wide compatibility view.
    /// @param summary Optional output populated from this same traversal to avoid diagnostic-only recomputation.
    /// @return Sorted hypotheses whose active proof closure is valid in the requested scope.
    [[nodiscard]] std::vector<core::HypothesisId>
    eligible_hypotheses_locked(const core::ScopeRef* requested_scope = nullptr,
                               GroundedSupportSummary* summary = nullptr) const {
        std::unordered_map<core::HypothesisId, std::vector<std::uint32_t>> recipes_by_dependency;
        std::unordered_map<std::uint32_t, std::size_t> remaining_dependencies;
        std::vector<core::HypothesisId> pending_hypotheses;
        std::set<core::HypothesisId> eligible;
        GroundedSupportSummary collected_summary;
        constexpr std::size_t maximum_trace_samples = 16U;
        collected_summary.scope_filter_applied = requested_scope != nullptr;

        const auto make_eligible = [&](const core::HypothesisId& id, auto& queue, auto& values) {
            if (values.insert(id).second)
                queue.push_back(id);
        };

        // A root support grounds its conclusion; every other active recipe waits until all AND-inputs are grounded.
        for (std::size_t slot = 0; slot < derivations_.size(); ++slot) {
            const auto& derivation = derivations_[slot];
            const auto active = active_activations_.find(derivation.id);
            if (active == active_activations_.end() || active->second.empty()) {
                ++collected_summary.inactive_recipe_count;
                continue;
            }
            ++collected_summary.active_recipe_count;
            if (requested_scope != nullptr) {
                const auto conclusion_slot = slots_by_id_.find(derivation.conclusion);
                if (conclusion_slot == slots_by_id_.end()) {
                    ++collected_summary.missing_conclusion_count;
                    continue;
                }
                const auto& conclusion = hypotheses_[conclusion_slot->second];
                const auto proposition_out_of_scope =
                    !conclusion.identity.scope.empty() && conclusion.identity.scope != *requested_scope;
                const auto recipe_out_of_scope = !derivation.scope.empty() && derivation.scope != *requested_scope;
                if (proposition_out_of_scope || recipe_out_of_scope) {
                    ++collected_summary.scope_filtered_recipe_count;
                    continue;
                }
            }
            const auto dependencies = dependencies_for_locked(derivation);
            if (dependencies.empty()) {
                ++collected_summary.root_recipe_count;
                if (collected_summary.root_samples.size() < maximum_trace_samples)
                    collected_summary.root_samples.push_back(derivation.conclusion.value());
                make_eligible(derivation.conclusion, pending_hypotheses, eligible);
                continue;
            }
            collected_summary.dependency_edge_count += dependencies.size();
            remaining_dependencies.emplace(static_cast<std::uint32_t>(slot), dependencies.size());
            for (const auto& dependency : dependencies)
                recipes_by_dependency[dependency].push_back(static_cast<std::uint32_t>(slot));
        }

        // Newly grounded propositions discharge each recipe input once and may ground another proposition.
        for (std::size_t head = 0; head < pending_hypotheses.size(); ++head) {
            const auto waiting = recipes_by_dependency.find(pending_hypotheses[head]);
            if (waiting == recipes_by_dependency.end())
                continue;
            for (const auto recipe_slot : waiting->second) {
                auto& remaining = remaining_dependencies.at(recipe_slot);
                if (remaining == 0)
                    continue;
                --remaining;
                if (remaining == 0)
                    make_eligible(derivations_[recipe_slot].conclusion, pending_hypotheses, eligible);
            }
        }

        // Remaining counts are the exact unsatisfied edges left after the same queue reaches its fixed point.
        for (std::size_t slot = 0; slot < derivations_.size(); ++slot) {
            const auto remaining = remaining_dependencies.find(static_cast<std::uint32_t>(slot));
            if (remaining == remaining_dependencies.end() || remaining->second == 0U)
                continue;
            ++collected_summary.remaining_unsatisfied_recipe_count;
            collected_summary.remaining_unsatisfied_dependency_count += remaining->second;
            if (collected_summary.unsatisfied_recipe_samples.size() < maximum_trace_samples)
                collected_summary.unsatisfied_recipe_samples.push_back(derivations_[slot].id.value());
        }

        std::vector<core::HypothesisId> result{eligible.begin(), eligible.end()};
        std::ranges::sort(result);
        collected_summary.grounded_conclusion_count = result.size();
        if (summary != nullptr)
            *summary = std::move(collected_summary);
        return result;
    }

    /// Computes active recipes whose complete dependency set is grounded without acquiring another lock.
    /// @param summary Optional aggregate counts from the shared support-closure traversal.
    [[nodiscard]] std::vector<core::DerivationId>
    eligible_derivations_locked(GroundedSupportSummary* summary = nullptr) const {
        const auto eligible_values = eligible_hypotheses_locked(nullptr, summary);
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        std::vector<core::DerivationId> result;
        for (const auto& derivation : derivations_) {
            const auto active = active_activations_.find(derivation.id);
            if (active == active_activations_.end() || active->second.empty() ||
                !eligible.contains(derivation.conclusion))
                continue;
            const auto dependencies = dependencies_for_locked(derivation);
            if (std::ranges::all_of(dependencies,
                                    [&](const auto& dependency) { return eligible.contains(dependency); }))
                result.push_back(derivation.id);
        }
        std::ranges::sort(result);
        return result;
    }

    /// Shared mutex protecting immutable-copy reads and the single-writer registry mutations.
    mutable std::shared_mutex mutex_;
    /// Immutable proposition rows stored in dense slots for compact runtime references.
    std::vector<core::HypothesisRecord> hypotheses_;
    /// Stable proposition IDs mapped to dense slots.
    std::unordered_map<core::HypothesisId, std::uint32_t> slots_by_id_;
    /// Candidate proposition IDs indexed by stable subject anchor.
    std::map<core::SubjectRef, std::vector<core::HypothesisId>> by_subject_;
    /// SameType proposition IDs indexed at both stable type-occurrence endpoints.
    std::map<core::TypeOccurrenceRef, std::vector<core::HypothesisId>> same_type_by_occurrence_;
    /// ABI endpoint propositions indexed by exact caller/callee DFG value pairs for NodeRef field queries.
    std::map<core::NodeRef, std::vector<core::HypothesisId>> abi_endpoints_by_node_;
    /// Stable pointee type occurrences indexed from exact function-entry ABI values in each DFG.
    std::map<core::NodeRef, std::vector<core::TypeOccurrenceRef>> function_entry_types_by_node_;
    /// Half-open function-body postings partitioned by resource and address space with backward-query pruning.
    std::map<FunctionBodyIntervalPartition, std::vector<FunctionBodyIntervalIndexEntry>> function_body_intervals_;
    /// Proposition IDs indexed by versioned kind name.
    std::map<std::string, std::vector<core::HypothesisId>> by_kind_;
    /// Reverse index from required owner/reference to exact dependent propositions.
    std::map<core::HypothesisId, std::vector<core::HypothesisId>> required_users_;
    /// Immutable sufficient derivation recipes stored in dense slots.
    std::vector<core::DerivationRecord> derivations_;
    /// Stable derivation IDs mapped to dense recipe slots.
    std::unordered_map<core::DerivationId, std::uint32_t> derivation_slots_;
    /// Recipe slots indexed by the proposition they can support.
    std::map<core::HypothesisId, std::vector<std::uint32_t>> derivations_by_conclusion_;
    /// Reverse index from evidence premise to recipes that consume it.
    std::map<core::HypothesisId, std::vector<core::DerivationId>> recipe_dependents_;
    /// Immutable activation IDs mapped to the recipe they asserted.
    std::map<core::SupportActivationId, core::DerivationId> activation_derivations_;
    /// Currently active assertion IDs grouped by derivation recipe.
    std::map<core::DerivationId, std::set<core::SupportActivationId>> active_activations_;
    /// Retired assertion IDs retained so retry cannot silently reactivate old evidence.
    std::set<core::SupportActivationId> withdrawn_activations_;
    /// Last complete publication keyed by stable producer namespace and exact scope.
    std::map<ProducerPublicationKey, ProducerPublicationState> producer_publication_sets_;
    /// Permanent ownership index preventing one producer/scope from claiming another run's activation identity.
    std::map<core::SupportActivationId, ProducerPublicationKey> producer_activation_owners_;
    /// Snapshot epoch required for a dense handle to resolve.
    std::uint64_t handle_epoch_{1};
};

/// Keeps multiple registry queries on one coherent state while blocking writers for its lifetime.
/// A view is move-only and must not outlive the store it borrows; callers should keep it short-lived because a
/// long-running analysis would delay support publication and withdrawal.
class HypothesisReadView final {
public:
    /// Prevents accidental copies from obscuring which object owns the registry read lock.
    HypothesisReadView(const HypothesisReadView&) = delete;
    /// Prevents copy assignment from replacing an in-flight registry lease.
    HypothesisReadView& operator=(const HypothesisReadView&) = delete;
    /// Transfers the single lock lease without opening a gap for a registry writer.
    HypothesisReadView(HypothesisReadView&&) noexcept = default;
    /// Transfers the single lock lease without opening a gap for a registry writer.
    HypothesisReadView& operator=(HypothesisReadView&&) noexcept = default;

    /// Returns a copied proposition from the locked registry epoch.
    /// @param id Stable semantic identity of the requested proposition.
    /// @return A copy when the proposition exists in this epoch.
    [[nodiscard]] std::optional<core::HypothesisRecord> get(const core::HypothesisId& id) const {
        const auto found = store_->slots_by_id_.find(id);
        return found == store_->slots_by_id_.end()
                   ? std::nullopt
                   : std::optional<core::HypothesisRecord>{store_->hypotheses_[found->second]};
    }

    /// Returns a copied recipe from the locked registry epoch.
    /// @param id Stable identity of the requested sufficient recipe.
    /// @return A copy when the recipe exists in this epoch.
    [[nodiscard]] std::optional<core::DerivationRecord> get_derivation(const core::DerivationId& id) const {
        const auto found = store_->derivation_slots_.find(id);
        return found == store_->derivation_slots_.end()
                   ? std::nullopt
                   : std::optional<core::DerivationRecord>{store_->derivations_[found->second]};
    }

    /// Returns one bounded page of proof alternatives while retaining this view's registry lock.
    /// @param conclusion Immutable hypothesis whose supporting recipes are requested.
    /// @param offset Zero-based recipe position in the stable conclusion index.
    /// @param limit Maximum recipe IDs copied; must be between 1 and 64.
    /// @return Derivation IDs in stable order, including recipes without active support.
    [[nodiscard]] core::Result<core::SupportingDerivationPage>
    supporting_derivations(const core::HypothesisId& conclusion, std::size_t offset, std::size_t limit) const {
        if (limit == 0U || limit > 64U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A support recipe page limit must be from 1 through 64"));
        const auto found = store_->derivations_by_conclusion_.find(conclusion);
        const auto total = found == store_->derivations_by_conclusion_.end() ? 0U : found->second.size();
        if (offset > total)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A support recipe page offset is out of range"));
        core::SupportingDerivationPage page{offset, total, {}};
        if (found == store_->derivations_by_conclusion_.end())
            return page;
        const auto count = std::min(limit, total - offset);
        page.derivation_ids.reserve(count);
        for (std::size_t index = offset; index < offset + count; ++index)
            page.derivation_ids.push_back(store_->derivations_[found->second[index]].id);
        return page;
    }

    /// Pages direct ownership and proof dependency indexes from this immutable read lease.
    /// @param id Owner, conclusion, or evidence premise whose direct links are requested.
    /// @param mode Selects owned children, concluding recipes, or evidence-consuming recipes.
    /// @param offset Zero-based stable position in the relation-specific index.
    /// @param limit Maximum references copied; values outside 1 through 64 are rejected.
    /// @return Typed references in stable identity order or a diagnostic for invalid mode/bounds.
    [[nodiscard]] core::Result<core::HypothesisDependencyPage>
    hypothesis_dependencies(const core::HypothesisId& id, core::HypothesisDependencyMode mode, std::size_t offset,
                            std::size_t limit) const {
        if (limit == 0U || limit > 64U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A hypothesis dependency page limit must be from 1 through 64"));
        core::HypothesisDependencyPage page{mode, offset, 0U, {}};
        if (mode == core::HypothesisDependencyMode::ownership) {
            const auto found = store_->required_users_.find(id);
            page.total_items = found == store_->required_users_.end() ? 0U : found->second.size();
            if (offset > page.total_items)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A hypothesis dependency page offset is out of range"));
            if (found != store_->required_users_.end()) {
                const auto count = std::min(limit, page.total_items - offset);
                page.items.reserve(count);
                for (std::size_t index = offset; index < offset + count; ++index)
                    page.items.emplace_back(core::OwnedHypothesisDependency{found->second[index]});
            }
            return page;
        }
        if (mode == core::HypothesisDependencyMode::premises) {
            const auto found = store_->derivations_by_conclusion_.find(id);
            page.total_items = found == store_->derivations_by_conclusion_.end() ? 0U : found->second.size();
            if (offset > page.total_items)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A hypothesis dependency page offset is out of range"));
            if (found != store_->derivations_by_conclusion_.end()) {
                const auto count = std::min(limit, page.total_items - offset);
                page.items.reserve(count);
                for (std::size_t index = offset; index < offset + count; ++index)
                    page.items.emplace_back(
                        core::PremiseRecipeDependency{store_->derivations_[found->second[index]].id});
            }
            return page;
        }
        if (mode == core::HypothesisDependencyMode::dependents) {
            const auto found = store_->recipe_dependents_.find(id);
            page.total_items = found == store_->recipe_dependents_.end() ? 0U : found->second.size();
            if (offset > page.total_items)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A hypothesis dependency page offset is out of range"));
            if (found != store_->recipe_dependents_.end()) {
                const auto count = std::min(limit, page.total_items - offset);
                page.items.reserve(count);
                for (std::size_t index = offset; index < offset + count; ++index) {
                    const auto& derivation_id = found->second[index];
                    const auto slot = store_->derivation_slots_.find(derivation_id);
                    if (slot == store_->derivation_slots_.end())
                        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                                 "The premise index refers to a missing recipe"));
                    page.items.emplace_back(
                        core::PremiseDependentDependency{derivation_id, store_->derivations_[slot->second].conclusion});
                }
            }
            return page;
        }
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::invalid_argument, "The hypothesis dependency mode is invalid"));
    }

    /// Returns one bounded subject-local candidate page while retaining the captured registry read lease.
    /// @param subject Stable question anchor whose alternatives are requested.
    /// @param kind Optional exact versioned-kind filter.
    /// @param scope Optional exact applicability-scope filter.
    /// @param offset Zero-based position in stable filtered ID order.
    /// @param limit Maximum summaries copied; values outside 1 through 64 are rejected.
    /// @return Summaries and matching count, including current grounded-support eligibility.
    [[nodiscard]] core::Result<core::HypothesisCandidatePage>
    hypothesis_candidates(const core::SubjectRef& subject, const std::optional<std::string>& kind,
                          const std::optional<core::ScopeRef>& scope, std::size_t offset, std::size_t limit) const {
        telemetry::Span span{"hypothesis.read_view.candidates", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        span.attribute("recode.hypothesis.subject", subject.value());
        span.attribute("recode.hypothesis.candidate.kind_filter", kind ? *kind : "any");
        span.attribute("recode.hypothesis.candidate.scope_filter", scope ? scope->value() : "any");
        span.attribute("recode.hypothesis.candidate.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.hypothesis.candidate.limit", static_cast<std::int64_t>(limit));
        /// Retains the typed error on this query span while preserving the existing result-based API contract.
        const auto fail = [&span](core::Error error, std::string_view stage)
            -> core::Result<core::HypothesisCandidatePage> {
            span.fail(error, stage);
            return std::unexpected(std::move(error));
        };
        if (subject.value().empty() || (kind && kind->empty()) || (scope && scope->value().empty()))
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "A hypothesis candidate subject or filter must not be empty"),
                        "validate_filters");
        if (limit == 0U || limit > 64U)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "A hypothesis candidate page limit must be from 1 through 64"),
                        "validate_limit");

        core::HypothesisCandidatePage page{subject, offset, 0U, {}};
        const auto found = store_->by_subject_.find(subject);
        if (found == store_->by_subject_.end()) {
            if (offset != 0U)
                return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                              "A hypothesis candidate page offset is out of range"),
                            "validate_offset");
            span.result("no_candidates");
            return page;
        }

        /// Resolves one indexed identity and applies only the optional semantic summary filters.
        /// @param id Stable proposition identity from the subject's sorted posting list.
        /// @return Whether the row matches, or a diagnostic if the index invariant is broken.
        const auto matches_filter = [&](const core::HypothesisId& id) -> core::Result<bool> {
            const auto slot = store_->slots_by_id_.find(id);
            if (slot == store_->slots_by_id_.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "The subject index refers to a missing hypothesis"));
            const auto& identity = store_->hypotheses_[slot->second].identity;
            return (!kind || identity.kind == *kind) && (!scope || identity.scope == *scope);
        };

        for (const auto& id : found->second) {
            const auto matches = matches_filter(id);
            if (!matches)
                return fail(matches.error(), "validate_subject_index");
            page.total_items += static_cast<std::size_t>(*matches);
        }
        if (offset > page.total_items)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "A hypothesis candidate page offset is out of range"),
                        "validate_offset");

        const auto count = std::min(limit, page.total_items - offset);
        if (count == 0U) {
            span.attribute("recode.hypothesis.candidate.total_count", static_cast<std::int64_t>(page.total_items));
            span.attribute("recode.hypothesis.candidate.returned_count", std::int64_t{0});
            span.result("empty_page");
            return page;
        }

        // Candidate support can depend on recipes and owners outside this subject, so compute the complete grounded
        // set once and project it onto this bounded subject page.
        HypothesisStore::GroundedSupportSummary support_summary;
        const auto eligible = store_->eligible_hypotheses_locked(nullptr, &support_summary);
        store_->annotate_grounded_support_summary(span, support_summary);
        page.candidates.reserve(count);
        std::size_t matching_index = 0U;
        for (const auto& id : found->second) {
            const auto matches = matches_filter(id);
            if (!matches)
                return fail(matches.error(), "validate_subject_index");
            if (!*matches)
                continue;
            if (matching_index >= offset && page.candidates.size() < count) {
                const auto slot = store_->slots_by_id_.find(id);
                if (slot == store_->slots_by_id_.end())
                    return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                  "The subject index refers to a missing hypothesis"),
                                "resolve_page_identity");
                const auto& record = store_->hypotheses_[slot->second];
                page.candidates.push_back(core::HypothesisCandidateSummary{
                    record.id, record.identity.kind, record.identity.subject, record.identity.scope,
                    record.identity.required_references, record.identity.payload_key.size(),
                    std::ranges::binary_search(eligible, id)});
            }
            ++matching_index;
            if (page.candidates.size() == count)
                break;
        }
        span.attribute("recode.hypothesis.candidate.total_count", static_cast<std::int64_t>(page.total_items));
        span.attribute("recode.hypothesis.candidate.returned_count",
                       static_cast<std::int64_t>(page.candidates.size()));
        span.result("paged");
        return page;
    }

    /// Resolves one active ABI argument binding to access-only candidates in its exact callee graph.
    /// @param endpoint_id Stable supported ABI endpoint identity used as the query origin.
    /// @param offset First stable access position requested from the exact endpoint graph.
    /// @param limit Maximum rows copied, from one through 256.
    /// @return Bounded graph-scoped memory observations, or a diagnostic for unsupported ownership or page bounds.
    [[nodiscard]] core::Result<core::AbiCallEndpointFieldAccessPage>
    abi_call_endpoint_field_accesses(const core::HypothesisId& endpoint_id, std::size_t offset,
                                     std::size_t limit) const {
        telemetry::Span span{"hypothesis.abi_endpoint_field_access", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        const auto query = [&]() -> core::Result<core::AbiCallEndpointFieldAccessPage> {
            if (endpoint_id.empty() || limit == 0U || limit > 256U)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "An ABI endpoint field page requires an ID and a limit from one through 256"));
            const auto endpoint_record = get(endpoint_id);
            if (!endpoint_record || endpoint_record->identity.kind != core::abi_call_endpoint_hypothesis_kind)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "The requested field query identity is not an ABI endpoint"));
            HypothesisStore::GroundedSupportSummary support_summary;
            const auto eligible = store_->eligible_hypotheses_locked(nullptr, &support_summary);
            store_->annotate_grounded_support_summary(span, support_summary);
            if (!std::ranges::binary_search(eligible, endpoint_id))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::resource_mismatch,
                                      "An unsupported ABI endpoint cannot answer a current field query"));

            const auto endpoint =
                core::decode_abi_call_endpoint_hypothesis_payload(endpoint_record->identity.payload_key);
            if (!endpoint)
                return std::unexpected(endpoint.error());
            if (endpoint_record->identity.required_references !=
                    core::abi_call_endpoint_required_references(*endpoint) ||
                endpoint_record->identity.subject !=
                    core::abi_call_endpoint_subject(endpoint->call_target_hypothesis_id, endpoint->candidate.profile_id,
                                                    endpoint->candidate.ordinal, endpoint->candidate.value_class))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "An ABI endpoint has a noncanonical subject or owner set"));

            const auto callee_body = get(endpoint->callee_body_id);
            const auto callee_graph_record = get(endpoint->callee_data_flow_id);
            if (!callee_body || callee_body->identity.kind != "FunctionBodyHypothesis.v1" || !callee_graph_record ||
                callee_graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind ||
                endpoint_record->identity.scope != callee_body->identity.scope ||
                endpoint_record->identity.scope != callee_graph_record->identity.scope ||
                std::ranges::find(callee_graph_record->identity.required_references, endpoint->callee_body_id) ==
                    callee_graph_record->identity.required_references.end() ||
                callee_graph_record->identity.subject != callee_body->identity.subject)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                         "An ABI endpoint does not own its exact callee body and DFG"));

            const auto graph = core::decode_function_data_flow_graph_payload(callee_graph_record->identity.payload_key);
            if (!graph)
                return std::unexpected(graph.error());
            // One DFG is the whole search partition; no other functions or endpoint subjects are scanned.
            const auto observations =
                core::derive_abi_call_endpoint_field_accesses(endpoint_id, *endpoint, *graph, 100'000U);
            if (!observations)
                return std::unexpected(observations.error());
            core::AbiCallEndpointFieldAccessPage page{endpoint_id,
                                                      offset,
                                                      observations->candidates.size(),
                                                      {},
                                                      observations->unresolved_address_access_count,
                                                      observations->evidence_complete,
                                                      observations->budget_exceeded};
            if (page.budget_exceeded) {
                page.total_items = 0U;
                return page;
            }
            if (offset > page.total_items)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "An ABI endpoint field page offset is out of range"));
            const auto count = std::min(limit, page.total_items - offset);
            page.candidates.reserve(count);
            for (std::size_t index = offset; index < offset + count; ++index)
                page.candidates.push_back(observations->candidates[index]);
            return page;
        }();
        if (!query) {
            span.fail("The pinned ABI endpoint field query was rejected");
            return std::unexpected(query.error());
        }
        span.attribute("recode.field_access.candidate_count", static_cast<std::int64_t>(query->candidates.size()));
        span.attribute("recode.field_access.total_items", static_cast<std::int64_t>(query->total_items));
        span.attribute("recode.field_access.offset", static_cast<std::int64_t>(query->offset));
        span.attribute("recode.field_access.unresolved_address_count",
                       static_cast<std::int64_t>(query->unresolved_address_access_count));
        span.attribute("recode.field_access.evidence_complete", query->evidence_complete);
        span.attribute("recode.field_access.budget_exceeded", query->budget_exceeded);
        span.result(query->evidence_complete ? "complete" : "incomplete");
        return query;
    }

    /// Resolves field candidates through supported type routes while keeping exact query scope and context isolated.
    /// @param target Stable type occurrence, supported call endpoint, or graph-local SSA node to use as the root.
    /// @param options Exact applicability and caller context plus explicit traversal and page budgets.
    /// @return Typed supported fields with every live recipe, activation, and SameType proof route retained.
    [[nodiscard]] core::Result<core::StructFieldQueryPage>
    struct_fields(core::StructFieldQueryTarget target, const core::StructFieldQueryOptions& options) const {
        telemetry::Span span{"hypothesis.registry.struct_fields", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        span.attribute("recode.hypothesis.field.requested_offset", static_cast<std::int64_t>(options.offset));
        span.attribute("recode.hypothesis.field.requested_limit", static_cast<std::int64_t>(options.limit));
        span.attribute("recode.hypothesis.field.maximum_type_states",
                       static_cast<std::int64_t>(options.maximum_type_states));
        span.attribute("recode.hypothesis.field.maximum_routes_per_type",
                       static_cast<std::int64_t>(options.maximum_routes_per_type));
        span.attribute("recode.hypothesis.field.maximum_context_roots",
                       static_cast<std::int64_t>(options.maximum_context_roots));
        span.attribute("recode.hypothesis.field.condition_context_present", !options.condition_context.empty());
        span.attribute("recode.hypothesis.field.scope_present", !options.scope.empty());
        const auto target_kind = std::holds_alternative<core::TypeOccurrenceRef>(target) ? "type_occurrence"
                                : std::holds_alternative<core::HypothesisId>(target)  ? "abi_endpoint"
                                                                                      : "dfg_node";
        span.attribute("recode.hypothesis.field.target_kind", target_kind);
        bool root_contexts_truncated_summary{};
        std::size_t root_count_summary{};
        std::string effective_scope_summary;
        const auto query = [&]() -> core::Result<core::StructFieldQueryPage> {
            if (options.limit == 0U || options.limit > 256U || options.maximum_type_states == 0U ||
                options.maximum_type_states > core::same_type_query_max_states ||
                options.maximum_routes_per_type == 0U ||
                options.maximum_routes_per_type > core::same_type_query_max_routes_per_target ||
                options.maximum_context_roots == 0U ||
                options.maximum_context_roots > core::maximum_struct_field_query_context_roots) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A field query needs a page limit from 1 through 256 and valid type, route, and context budgets"));
            }

            struct QueryRoot final {
                /// Type occurrence whose connected hypotheses may contribute fields.
                core::TypeOccurrenceRef occurrence;
                /// Context that must match any context-sensitive relation or field reached from this root.
                core::ConditionContextRef context;
            };
            std::vector<QueryRoot> roots;
            bool root_contexts_truncated{};
            auto effective_scope = options.scope;
            std::optional<std::set<core::HypothesisId>> eligible_cache;
            HypothesisStore::GroundedSupportSummary eligibility_summary;
            const auto eligible_hypotheses = [&]() -> const std::set<core::HypothesisId>& {
                if (!eligible_cache) {
                    const auto eligible_values =
                        store_->eligible_hypotheses_locked(&effective_scope, &eligibility_summary);
                    eligible_cache.emplace(eligible_values.begin(), eligible_values.end());
                    store_->annotate_grounded_support_summary(span, eligibility_summary);
                }
                return *eligible_cache;
            };
            const auto add_endpoint_root = [&](const core::HypothesisRecord& endpoint_record,
                                               bool caller_node) -> core::Result<void> {
                const auto endpoint =
                    core::decode_abi_call_endpoint_hypothesis_payload(endpoint_record.identity.payload_key);
                if (!endpoint)
                    return std::unexpected(endpoint.error());
                const auto subject = caller_node ? core::abi_call_endpoint_subject(endpoint->call_target_hypothesis_id,
                                                                                   endpoint->candidate.profile_id,
                                                                                   endpoint->candidate.ordinal,
                                                                                   endpoint->candidate.value_class)
                                                 : core::abi_call_endpoint_callee_type_subject(
                                                       endpoint->callee_body_id, endpoint->candidate.profile_id,
                                                       endpoint->candidate.ordinal, endpoint->candidate.value_class);
                const core::ConditionContextRef context{
                    std::string{core::abi_call_endpoint_pointee_same_type_context_prefix} + endpoint_record.id.value()};
                if (!options.condition_context.empty() && options.condition_context != context)
                    return {};
                roots.push_back(
                    QueryRoot{core::TypeOccurrenceRef{subject, core::TypeInterpretationLevel::pointee}, context});
                return {};
            };

            if (const auto* occurrence = std::get_if<core::TypeOccurrenceRef>(&target)) {
                if (occurrence->subject.empty() || !core::is_valid_type_interpretation_level(occurrence->level))
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "A field query type occurrence is invalid"));
                roots.push_back(QueryRoot{*occurrence, options.condition_context});
            } else if (const auto* endpoint_id = std::get_if<core::HypothesisId>(&target)) {
                const auto endpoint_record = get(*endpoint_id);
                if (!endpoint_record || endpoint_record->identity.kind != core::abi_call_endpoint_hypothesis_kind)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                             "A field query endpoint must be an ABI argument binding"));
                if (effective_scope.empty())
                    effective_scope = endpoint_record->identity.scope;
                if (endpoint_record->identity.scope != effective_scope)
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::resource_mismatch,
                                          "The endpoint is outside the requested field-query scope"));
                if (!eligible_hypotheses().contains(*endpoint_id))
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::resource_mismatch,
                                          "A field query endpoint must be a currently supported ABI argument binding"));
                if (const auto added = add_endpoint_root(*endpoint_record, false); !added)
                    return std::unexpected(added.error());
            } else {
                const auto& node = std::get<core::NodeRef>(target);
                if (node.data_flow_id.empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "A field query NodeRef needs an exact DFG identity"));
                const auto graph_record = get(node.data_flow_id);
                if (!graph_record || graph_record->identity.kind != core::function_data_flow_graph_hypothesis_kind)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                             "A field query NodeRef must name an exact DFG"));
                if (effective_scope.empty())
                    effective_scope = graph_record->identity.scope;
                if (graph_record->identity.scope != effective_scope ||
                    !eligible_hypotheses().contains(node.data_flow_id))
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::resource_mismatch,
                                          "A field query NodeRef must name a supported DFG in scope"));
                const auto graph = core::decode_function_data_flow_graph_payload(graph_record->identity.payload_key);
                if (!graph)
                    return std::unexpected(graph.error());
                if (std::ranges::find(graph->values, node.value_id, &core::HighPcodeValue::id) == graph->values.end())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "A field query NodeRef names no value in its exact DFG"));

                const auto endpoint_index = store_->abi_endpoints_by_node_.find(node);
                if (endpoint_index != store_->abi_endpoints_by_node_.end()) {
                    for (const auto& endpoint_id : endpoint_index->second) {
                        if (!eligible_hypotheses().contains(endpoint_id))
                            continue;
                        const auto endpoint_record = get(endpoint_id);
                        if (!endpoint_record || endpoint_record->identity.scope != effective_scope)
                            continue;
                        if (roots.size() >= options.maximum_context_roots) {
                            root_contexts_truncated = true;
                            break;
                        }
                        const auto endpoint =
                            core::decode_abi_call_endpoint_hypothesis_payload(endpoint_record->identity.payload_key);
                        if (!endpoint)
                            return std::unexpected(endpoint.error());
                        const auto is_caller = endpoint->caller_data_flow_id == node.data_flow_id &&
                                               endpoint->candidate.caller_value_id == node.value_id;
                        if (const auto added = add_endpoint_root(*endpoint_record, is_caller); !added)
                            return std::unexpected(added.error());
                    }
                }
                const auto entry_type_index = store_->function_entry_types_by_node_.find(node);
                if (entry_type_index != store_->function_entry_types_by_node_.end()) {
                    for (const auto& occurrence : entry_type_index->second) {
                        if (roots.size() >= options.maximum_context_roots) {
                            root_contexts_truncated = true;
                            break;
                        }
                        roots.push_back(QueryRoot{occurrence, options.condition_context});
                    }
                }
                if (roots.empty())
                    roots.push_back(QueryRoot{
                        core::TypeOccurrenceRef{core::node_type_subject(node), core::TypeInterpretationLevel::pointee},
                        options.condition_context});
            }
            if (roots.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                         "No exact type occurrence is available for this field query"));
            const auto& eligible_set = eligible_hypotheses();

            struct CollectedField final {
                /// Immutable typed member proposition returned by the query.
                core::StructFieldCandidate candidate;
                /// Route keys suppress duplicates when several endpoint mappings reach the same type context.
                std::set<std::pair<core::ConditionContextRef, std::vector<core::HypothesisId>>> route_keys;
            };
            std::map<core::HypothesisId, CollectedField> collected;
            bool complete = !root_contexts_truncated;
            bool enumeration_complete = !root_contexts_truncated;
            bool field_budget_exhausted{};
            std::optional<std::string> incomplete_reason =
                root_contexts_truncated ? std::optional<std::string>{"the NodeRef caller-context budget was exhausted"}
                                        : std::nullopt;
            for (const auto& root : roots) {
                if (field_budget_exhausted)
                    break;
                core::SameTypeQueryOptions type_options{effective_scope, root.context, options.maximum_type_states,
                                                        options.maximum_routes_per_type};
                type_options.allow_context_composition = options.allow_context_composition;
                const auto same_types = related_types(root.occurrence, type_options);
                if (!same_types)
                    return std::unexpected(same_types.error());
                if (!same_types->complete) {
                    complete = false;
                    enumeration_complete = false;
                    if (!incomplete_reason)
                        incomplete_reason = same_types->incomplete_reason;
                }

                std::map<core::SubjectRef, std::vector<core::SameTypeProofRoute>> reachable;
                reachable[root.occurrence.subject].push_back(core::SameTypeProofRoute{});
                for (const auto& route : same_types->related)
                    if (route.target.level == root.occurrence.level)
                        reachable[route.target.subject].insert(reachable[route.target.subject].end(),
                                                               route.routes.begin(), route.routes.end());

                for (const auto& [type_subject, routes] : reachable) {
                    if (field_budget_exhausted)
                        break;
                    const auto candidates = store_->by_subject_.find(type_subject);
                    if (candidates == store_->by_subject_.end())
                        continue;
                    for (const auto& field_id : candidates->second) {
                        const auto field_slot = store_->slots_by_id_.find(field_id);
                        if (field_slot == store_->slots_by_id_.end())
                            return std::unexpected(
                                core::Error::make(core::DiagnosticCode::event_corrupt,
                                                  "The field subject index references a missing ID"));
                        const auto& field_record = store_->hypotheses_[field_slot->second];
                        if (field_record.identity.kind != core::struct_field_hypothesis_kind ||
                            field_record.identity.scope != effective_scope || !eligible_set.contains(field_id))
                            continue;
                        const auto payload =
                            core::decode_struct_field_hypothesis_payload(field_record.identity.payload_key);
                        if (!payload)
                            return std::unexpected(payload.error());
                        // A field from a later static callsite is visible only when its exact context occurs on a
                        // retained SameType route; it cannot leak merely because the caller requested composition.
                        std::vector<const core::SameTypeProofRoute*> compatible_routes;
                        compatible_routes.reserve(routes.size());
                        for (const auto& route : routes) {
                            if (payload->condition_context.empty() || payload->condition_context == root.context ||
                                (options.allow_context_composition &&
                                 std::ranges::contains(route.relation_contexts, payload->condition_context)))
                                compatible_routes.push_back(&route);
                        }
                        if (compatible_routes.empty())
                            continue;

                        auto found = collected.find(field_id);
                        if (found == collected.end()) {
                            if (collected.size() >= core::maximum_struct_field_query_candidates) {
                                field_budget_exhausted = true;
                                complete = false;
                                enumeration_complete = false;
                                if (!incomplete_reason)
                                    incomplete_reason = "the field candidate result budget was exhausted";
                                break;
                            }
                            CollectedField entry{core::StructFieldCandidate{field_record, *payload, {}, {}}, {}};
                            found = collected.emplace(field_id, std::move(entry)).first;
                        } else if (found->second.candidate.record.canonical_key != field_record.canonical_key ||
                                   found->second.candidate.payload != *payload) {
                            return std::unexpected(
                                core::Error::make(core::DiagnosticCode::conflict,
                                                  "One field hypothesis ID resolved to inconsistent typed payloads"));
                        }
                        for (const auto* route : compatible_routes) {
                            const auto route_key = std::pair{root.context, route->relation_ids};
                            if (!found->second.route_keys.insert(route_key).second)
                                continue;
                            found->second.candidate.type_routes.push_back(
                                core::StructFieldTypeRoute{root.context, *route});
                        }
                    }
                }
            }

            // Keep the root fan-out and inferred scope visible when an endpoint or graph node supplies the context.
            root_contexts_truncated_summary = root_contexts_truncated;
            root_count_summary = roots.size();
            effective_scope_summary = effective_scope.value();

            for (auto& [field_id, entry] : collected) {
                const auto recipes = store_->derivations_by_conclusion_.find(field_id);
                if (recipes == store_->derivations_by_conclusion_.end())
                    continue;
                for (const auto recipe_slot : recipes->second) {
                    const auto& derivation = store_->derivations_[recipe_slot];
                    if ((!derivation.scope.empty() && derivation.scope != effective_scope) ||
                        !std::ranges::all_of(derivation.premises,
                                             [&](const auto& premise) { return eligible_set.contains(premise); }) ||
                        !std::ranges::all_of(entry.candidate.record.identity.required_references,
                                             [&](const auto& owner) { return eligible_set.contains(owner); }))
                        continue;
                    const auto active = store_->active_activations_.find(derivation.id);
                    if (active == store_->active_activations_.end() || active->second.empty())
                        continue;
                    entry.candidate.supports.push_back(
                        core::StructFieldSupport{derivation, {active->second.begin(), active->second.end()}});
                }
                std::ranges::sort(entry.candidate.supports, {}, [](const auto& support) -> const core::DerivationId& {
                    return support.derivation.id;
                });
            }

            // Invalid paging must fail before query-wide canonical bytes are serialized and hashed.
            if (options.offset > collected.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A field query page offset is out of range"));

            std::optional<std::string> enumeration_fingerprint;
            if (enumeration_complete) {
                // This token represents only which immutable field propositions the query can currently enumerate.
                // Keeping proof rows out lets a caller distinguish membership changes from evidence-strength changes.
                std::string canonical_enumeration;
                bool can_fingerprint = true;
                /// Appends one length-framed enumeration component within its bounded fingerprint budget.
                /// @param destination Canonical byte buffer whose size is advanced only when the component fits.
                /// @param value Exact stable input or field-identity bytes to append.
                /// @return True when the complete framed value fits the configured fingerprint ceiling.
                const auto append_enumeration_component = [](std::string& destination, std::string_view value) {
                    const auto length = std::to_string(value.size());
                    const auto overhead = length.size() + 1U;
                    if (overhead > core::maximum_struct_field_query_fingerprint_bytes ||
                        destination.size() > core::maximum_struct_field_query_fingerprint_bytes - overhead ||
                        value.size() >
                            core::maximum_struct_field_query_fingerprint_bytes - destination.size() - overhead)
                        return false;
                    destination.append(length);
                    destination.push_back(':');
                    destination.append(value);
                    return true;
                };
                /// Encodes the stable variant-specific query root without process-local registry handles.
                /// @param destination Canonical buffer receiving the exact query-target identity components.
                /// @return True when the target and every component fit the enumeration fingerprint budget.
                const auto append_target_identity = [&](std::string& destination) {
                    return std::visit(
                        [&](const auto& selected_target) {
                            using TargetType = std::remove_cvref_t<decltype(selected_target)>;
                            if constexpr (std::is_same_v<TargetType, core::TypeOccurrenceRef>) {
                                return append_enumeration_component(destination, "type-occurrence") &&
                                       append_enumeration_component(destination, selected_target.subject.value()) &&
                                       append_enumeration_component(
                                           destination, core::type_interpretation_level_name(selected_target.level));
                            } else if constexpr (std::is_same_v<TargetType, core::HypothesisId>) {
                                return append_enumeration_component(destination, "abi-endpoint") &&
                                       append_enumeration_component(destination, selected_target.value());
                            } else {
                                return append_enumeration_component(destination, "dfg-node") &&
                                       append_enumeration_component(destination,
                                                                    selected_target.data_flow_id.value()) &&
                                       append_enumeration_component(destination,
                                                                    std::to_string(selected_target.value_id));
                            }
                        },
                        target);
                };
                can_fingerprint =
                    append_enumeration_component(canonical_enumeration, "struct-fields-enumeration-sha256-v1") &&
                    append_target_identity(canonical_enumeration) &&
                    append_enumeration_component(canonical_enumeration, effective_scope.value()) &&
                    append_enumeration_component(canonical_enumeration, options.condition_context.value()) &&
                    append_enumeration_component(canonical_enumeration,
                                                 options.allow_context_composition ? "true" : "false") &&
                    append_enumeration_component(canonical_enumeration, std::to_string(collected.size()));
                for (const auto& [field_id, entry] : collected) {
                    if (!can_fingerprint)
                        break;
                    can_fingerprint =
                        append_enumeration_component(canonical_enumeration, field_id.value()) &&
                        append_enumeration_component(canonical_enumeration, entry.candidate.record.canonical_key);
                }
                if (can_fingerprint) {
                    try {
                        enumeration_fingerprint =
                            "struct-fields-enumeration-sha256-v1-" + core::hypothesis_digest_hex(canonical_enumeration);
                    } catch (const std::exception&) {
                        return std::unexpected(
                            core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "Unable to compute the bounded structure-field enumeration fingerprint"));
                    }
                } else {
                    enumeration_complete = false;
                    if (!incomplete_reason)
                        incomplete_reason = "the field-query enumeration fingerprint byte budget was exhausted";
                }
            }

            std::optional<std::string> read_set_fingerprint;
            if (complete) {
                // The aggregate consumer needs a stable token for every exact field, route, and sufficient proof it
                // read. Page slicing must not change that token, because each page belongs to one logical query.
                std::string canonical_read_set;
                std::set<core::HypothesisId> relation_ids;
                std::map<core::HypothesisId, std::vector<std::string>> field_route_keys;
                std::size_t route_key_bytes{};
                bool can_fingerprint = true;
                // Frames each value before concatenation so distinct read sets cannot share an ambiguous byte string.
                // @param destination Canonical buffer whose bounded size is advanced only on success.
                // @param value Exact canonical component to append without normalization.
                // @return True when the framed component fits this canonical buffer's byte ceiling.
                const auto append_component = [](std::string& destination, std::string_view value) {
                    const auto length = std::to_string(value.size());
                    const auto overhead = length.size() + 1U;
                    if (overhead > core::maximum_struct_field_query_fingerprint_bytes ||
                        destination.size() > core::maximum_struct_field_query_fingerprint_bytes - overhead ||
                        value.size() >
                            core::maximum_struct_field_query_fingerprint_bytes - destination.size() - overhead)
                        return false;
                    destination.append(length);
                    destination.push_back(':');
                    destination.append(value);
                    return true;
                };
                // @param destination Canonical buffer receiving one stable identifier component.
                // @param id Strongly typed identifier exposing its stable serialized value.
                // @return True when the identifier fits the fingerprint budget.
                const auto append_id = [&](std::string& destination, const auto& id) {
                    return append_component(destination, id.value());
                };
                // @param destination Canonical buffer receiving the decimal representation.
                // @param value Nonnegative count or index to encode independently of platform width.
                // @return True when the framed number fits the fingerprint budget.
                const auto append_number = [&](std::string& destination, std::size_t value) {
                    return append_component(destination, std::to_string(value));
                };
                // @param destination Canonical buffer receiving one exact support recipe.
                // @param derivation Immutable conclusion, rule, scope, and premise record to include.
                // @return True when the complete derivation fits the fingerprint budget.
                const auto append_derivation = [&](std::string& destination, const core::DerivationRecord& derivation) {
                    if (!append_id(destination, derivation.id) || !append_id(destination, derivation.conclusion) ||
                        !append_component(destination, derivation.recipe_key) ||
                        !append_component(destination, derivation.scope.value()) ||
                        !append_number(destination, derivation.premises.size()))
                        return false;
                    for (const auto& premise : derivation.premises)
                        if (!append_id(destination, premise))
                            return false;
                    return true;
                };
                // @param destination Canonical buffer receiving the active support assertions.
                // @param activations Stable activation IDs already sorted by the registry's set representation.
                // @return True when the full active assertion set fits the fingerprint budget.
                const auto append_activation_ids = [&](std::string& destination, const auto& activations) {
                    if (!append_number(destination, activations.size()))
                        return false;
                    for (const auto& activation : activations)
                        if (!append_id(destination, activation))
                            return false;
                    return true;
                };
                // Encodes route precision by its persisted name so enum reordering cannot alter canonical identity.
                // @param destination Canonical buffer receiving one stable precision token.
                // @param precision Precision claim attached to this SameType route.
                // @return True when a known precision value fits the fingerprint budget.
                const auto append_precision = [&](std::string& destination, core::GuardPrecision precision) {
                    switch (precision) {
                        case core::GuardPrecision::exact:
                            return append_component(destination, "exact");
                        case core::GuardPrecision::necessary_overapproximation:
                            return append_component(destination, "necessary_overapproximation");
                        case core::GuardPrecision::unknown:
                            return append_component(destination, "unknown");
                    }
                    return false;
                };

                can_fingerprint = append_component(canonical_read_set, "recode.struct-field-read-set.v1") &&
                                  append_component(canonical_read_set, effective_scope.value()) &&
                                  append_component(canonical_read_set, options.condition_context.value()) &&
                                  append_component(canonical_read_set, options.allow_context_composition ? "1" : "0");
                if (can_fingerprint) {
                    can_fingerprint = std::visit(
                        [&](const auto& exact_target) {
                            using Target = std::remove_cvref_t<decltype(exact_target)>;
                            if constexpr (std::is_same_v<Target, core::TypeOccurrenceRef>) {
                                return append_component(canonical_read_set, "type-occurrence") &&
                                       append_component(canonical_read_set, exact_target.subject.value()) &&
                                       append_component(canonical_read_set,
                                                        core::type_interpretation_level_name(exact_target.level));
                            } else if constexpr (std::is_same_v<Target, core::HypothesisId>) {
                                return append_component(canonical_read_set, "abi-endpoint") &&
                                       append_id(canonical_read_set, exact_target);
                            } else {
                                return append_component(canonical_read_set, "dfg-node") &&
                                       append_id(canonical_read_set, exact_target.data_flow_id) &&
                                       append_component(canonical_read_set, std::to_string(exact_target.value_id));
                            }
                        },
                        target);
                }
                if (can_fingerprint)
                    can_fingerprint = append_number(canonical_read_set, collected.size());

                for (const auto& [field_id, entry] : collected) {
                    static_cast<void>(field_id);
                    for (const auto& type_route : entry.candidate.type_routes) {
                        std::string route_key;
                        bool route_valid = append_component(route_key, type_route.condition_context.value()) &&
                                           append_number(route_key, type_route.proof.relation_ids.size());
                        for (std::size_t index = 0U; route_valid && index < type_route.proof.relation_ids.size();
                             ++index) {
                            route_valid = append_id(route_key, type_route.proof.relation_ids[index]);
                            relation_ids.insert(type_route.proof.relation_ids[index]);
                            if (index < type_route.proof.relation_contexts.size())
                                route_valid =
                                    route_valid &&
                                    append_component(route_key, type_route.proof.relation_contexts[index].value());
                        }
                        route_valid =
                            route_valid && append_number(route_key, type_route.proof.guard_expressions.size());
                        for (const auto& guard : type_route.proof.guard_expressions)
                            if (route_valid)
                                route_valid = append_id(route_key, guard);
                        route_valid = route_valid && append_precision(route_key, type_route.proof.precision);
                        if (!route_valid) {
                            can_fingerprint = false;
                            break;
                        }
                        const auto route_key_size = route_key.size();
                        if (route_key_size > core::maximum_struct_field_query_fingerprint_bytes - route_key_bytes) {
                            can_fingerprint = false;
                            break;
                        }
                        route_key_bytes += route_key_size;
                        field_route_keys[entry.candidate.record.id].push_back(std::move(route_key));
                    }
                    if (!can_fingerprint)
                        break;
                }

                if (can_fingerprint) {
                    for (auto& [field_id, routes] : field_route_keys) {
                        static_cast<void>(field_id);
                        std::ranges::sort(routes);
                    }
                }

                if (can_fingerprint) {
                    can_fingerprint = append_number(canonical_read_set, relation_ids.size());
                }
                for (const auto& relation_id : relation_ids) {
                    if (!can_fingerprint)
                        break;
                    const auto relation_slot = store_->slots_by_id_.find(relation_id);
                    if (relation_slot == store_->slots_by_id_.end())
                        return std::unexpected(
                            core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "A field-query route references a missing SameType proposition"));
                    const auto& relation_record = store_->hypotheses_[relation_slot->second];
                    if (!append_id(canonical_read_set, relation_id) ||
                        !append_component(canonical_read_set, relation_record.canonical_key)) {
                        can_fingerprint = false;
                        break;
                    }

                    std::vector<std::size_t> live_recipes;
                    const auto recipe_index = store_->derivations_by_conclusion_.find(relation_id);
                    if (recipe_index != store_->derivations_by_conclusion_.end()) {
                        for (const auto recipe_slot : recipe_index->second) {
                            const auto& derivation = store_->derivations_[recipe_slot];
                            if ((!derivation.scope.empty() && derivation.scope != effective_scope) ||
                                !std::ranges::all_of(
                                    derivation.premises,
                                    [&](const auto& premise) { return eligible_set.contains(premise); }) ||
                                !std::ranges::all_of(relation_record.identity.required_references,
                                                     [&](const auto& owner) { return eligible_set.contains(owner); }))
                                continue;
                            const auto active = store_->active_activations_.find(derivation.id);
                            if (active != store_->active_activations_.end() && !active->second.empty())
                                live_recipes.push_back(recipe_slot);
                        }
                    }
                    std::ranges::sort(live_recipes, {}, [&](std::size_t recipe_slot) -> const core::DerivationId& {
                        return store_->derivations_[recipe_slot].id;
                    });
                    if (!append_number(canonical_read_set, live_recipes.size())) {
                        can_fingerprint = false;
                        break;
                    }
                    for (const auto recipe_slot : live_recipes) {
                        const auto& derivation = store_->derivations_[recipe_slot];
                        if (!append_derivation(canonical_read_set, derivation) ||
                            !append_activation_ids(canonical_read_set, store_->active_activations_.at(derivation.id))) {
                            can_fingerprint = false;
                            break;
                        }
                    }
                }

                if (can_fingerprint) {
                    for (const auto& [field_id, entry] : collected) {
                        if (!append_component(canonical_read_set, entry.candidate.record.canonical_key) ||
                            !append_number(canonical_read_set, entry.candidate.supports.size())) {
                            can_fingerprint = false;
                            break;
                        }
                        for (const auto& support : entry.candidate.supports)
                            if (!append_derivation(canonical_read_set, support.derivation) ||
                                !append_activation_ids(canonical_read_set, support.active_activations)) {
                                can_fingerprint = false;
                                break;
                            }
                        const auto route_keys = field_route_keys.find(field_id);
                        const auto route_count = route_keys == field_route_keys.end() ? 0U : route_keys->second.size();
                        if (can_fingerprint)
                            can_fingerprint = append_number(canonical_read_set, route_count);
                        if (route_keys != field_route_keys.end())
                            for (const auto& route_key : route_keys->second)
                                if (can_fingerprint)
                                    can_fingerprint = append_component(canonical_read_set, route_key);
                        if (!can_fingerprint)
                            break;
                    }
                }

                if (can_fingerprint) {
                    try {
                        read_set_fingerprint =
                            "struct-fields-readset-sha256-v1-" + core::hypothesis_digest_hex(canonical_read_set);
                    } catch (const std::exception&) {
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Unable to compute the bounded structure-field query read-set fingerprint"));
                    }
                } else {
                    complete = false;
                    if (!incomplete_reason)
                        incomplete_reason = "the field-query read-set fingerprint byte budget was exhausted";
                }
            }

            core::StructFieldQueryPage page{std::move(target),
                                            options.offset,
                                            collected.size(),
                                            {},
                                            complete,
                                            enumeration_complete,
                                            std::move(incomplete_reason),
                                            std::move(read_set_fingerprint),
                                            std::move(enumeration_fingerprint)};
            const auto count = std::min(options.limit, page.total_items - page.offset);
            page.fields.reserve(count);
            auto iterator = collected.begin();
            std::ranges::advance(iterator, static_cast<std::ptrdiff_t>(page.offset));
            for (std::size_t index = 0U; index < count; ++index, ++iterator)
                page.fields.push_back(std::move(iterator->second.candidate));
            return page;
        }();
        if (!query) {
            span.attribute("recode.hypothesis.field.failure_code", core::diagnostic_code_name(query.error().code));
            span.fail(query.error(), "field_query_validation_or_traversal");
            return std::unexpected(query.error());
        }
        span.attribute("recode.hypothesis.field.effective_scope", effective_scope_summary);
        span.attribute("recode.hypothesis.field.root_count", static_cast<std::int64_t>(root_count_summary));
        span.attribute("recode.hypothesis.field.root_contexts_truncated", root_contexts_truncated_summary);
        span.attribute("recode.hypothesis.field.page_offset", static_cast<std::int64_t>(query->offset));
        span.attribute("recode.hypothesis.field.page_returned_count", static_cast<std::int64_t>(query->fields.size()));
        span.attribute("recode.hypothesis.field.candidate_count", static_cast<std::int64_t>(query->fields.size()));
        span.attribute("recode.hypothesis.field.total_items", static_cast<std::int64_t>(query->total_items));
        span.attribute("recode.hypothesis.field.complete", query->complete);
        span.attribute("recode.hypothesis.field.enumeration_complete", query->enumeration_complete);
        span.attribute("recode.hypothesis.field.read_set_fingerprint_available",
                       query->read_set_fingerprint.has_value());
        span.attribute("recode.hypothesis.field.enumeration_fingerprint_available",
                       query->enumeration_fingerprint.has_value());
        if (query->incomplete_reason)
            span.attribute("recode.hypothesis.field.incomplete_reason", *query->incomplete_reason);
        span.attribute(
            "recode.hypothesis.field.read_set_fingerprint_bytes",
            static_cast<std::int64_t>(query->read_set_fingerprint ? query->read_set_fingerprint->size() : 0U));
        span.result(!query->complete               ? "read_set_incomplete"
                    : !query->enumeration_complete ? "enumeration_token_unavailable"
                                                   : "complete");
        return query;
    }

    /// Returns every registered candidate for one subject in deterministic ID order.
    /// @param subject Stable question anchor whose candidate identities are requested.
    /// @return Sorted candidate IDs visible in this registry epoch.
    [[nodiscard]] std::vector<core::HypothesisId> for_subject(const core::SubjectRef& subject) const {
        return HypothesisStore::indexed_ids_locked(store_->by_subject_, subject);
    }

    /// Traverses the supported same-level relation component using only this read lease and indexed endpoints.
    /// @param source Stable type occurrence whose connected relations are requested.
    /// @param options Scope, guard context, and explicit traversal budgets.
    /// @return Reachable routes at this exact registry state, with any component/route truncation reported.
    [[nodiscard]] core::Result<core::SameTypeQueryResult>
    related_types(const core::TypeOccurrenceRef& source, const core::SameTypeQueryOptions& options) const;

    /// Returns candidates covering a space-aware address using the exact interval index in this epoch.
    /// @param resource_identity Stable resource partition used by candidate subjects.
    /// @param address Program address tested against half-open body intervals.
    /// @return Sorted unique candidate IDs; lifecycle eligibility is queried separately.
    [[nodiscard]] std::vector<core::HypothesisId>
    function_body_candidates_containing(std::string_view resource_identity, const core::Address& address) const {
        return HypothesisStore::function_body_candidates_containing_locked(store_->function_body_intervals_,
                                                                           resource_identity, address);
    }

    /// Computes grounded hypotheses from the stable support activation state.
    /// @return Sorted hypotheses supported by at least one complete active proof.
    [[nodiscard]] std::vector<core::HypothesisId> eligible_hypotheses() const {
        telemetry::Span span{"hypothesis.read_view.eligibility", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        HypothesisStore::GroundedSupportSummary summary;
        auto result = store_->eligible_hypotheses_locked(nullptr, &summary);
        store_->annotate_grounded_support_summary(span, summary);
        span.attribute("recode.hypothesis.eligible_count", static_cast<std::int64_t>(result.size()));
        span.result("evaluated");
        return result;
    }

    /// Computes active recipes whose entire AND-input set is grounded in this epoch.
    /// @return Sorted IDs for active and fully grounded sufficient recipes.
    [[nodiscard]] std::vector<core::DerivationId> eligible_derivations() const {
        telemetry::Span span{"hypothesis.read_view.eligible_derivations", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        HypothesisStore::GroundedSupportSummary summary;
        auto result = store_->eligible_derivations_locked(&summary);
        store_->annotate_grounded_support_summary(span, summary);
        span.attribute("recode.hypothesis.eligible_recipe_count", static_cast<std::int64_t>(result.size()));
        span.result("evaluated");
        return result;
    }

    /// Returns active assertion tags for a recipe without releasing the shared epoch lock.
    /// @param derivation_id Stable recipe identity whose active support tags are requested.
    /// @return Sorted activation IDs currently attached to the recipe.
    [[nodiscard]] std::vector<core::SupportActivationId>
    active_activations_of(const core::DerivationId& derivation_id) const {
        const auto found = store_->active_activations_.find(derivation_id);
        if (found == store_->active_activations_.end())
            return {};
        return {found->second.begin(), found->second.end()};
    }

    /// Returns only live assertions from the last completed producer/scope set under this read lease.
    /// @param producer_id Stable producer namespace recorded by the completed publication event.
    /// @param scope Exact resource partition whose prior output is being reconciled.
    /// @return Active derivation/tag pairs in deterministic derivation order; retired tags are excluded.
    [[nodiscard]] std::vector<std::pair<core::DerivationId, core::SupportActivationId>>
    producer_publication_activations(std::string_view producer_id, const core::ScopeRef& scope) const {
        const auto publication = store_->producer_publication_sets_.find({std::string{producer_id}, scope.value()});
        if (publication == store_->producer_publication_sets_.end())
            return {};
        std::vector<std::pair<core::DerivationId, core::SupportActivationId>> result;
        result.reserve(publication->second.activations.size());
        for (const auto& activation : publication->second.activations) {
            const auto active = store_->active_activations_.find(activation.derivation_id);
            if (active != store_->active_activations_.end() && active->second.contains(activation.activation_id))
                result.emplace_back(activation.derivation_id, activation.activation_id);
        }
        return result;
    }

    /// Resolves an assertion tag while this read view holds the exact registry epoch.
    /// @param activation_id Durable support tag whose recipe owner is requested.
    /// @return The immutable recipe, or no value when this snapshot never observed the tag.
    [[nodiscard]] std::optional<core::DerivationRecord>
    derivation_for_activation(const core::SupportActivationId& activation_id) const {
        const auto activation = store_->activation_derivations_.find(activation_id);
        if (activation == store_->activation_derivations_.end())
            return std::nullopt;
        const auto recipe = store_->derivation_slots_.find(activation->second);
        return recipe == store_->derivation_slots_.end()
                   ? std::nullopt
                   : std::optional<core::DerivationRecord>{store_->derivations_[recipe->second]};
    }

private:
    /// Acquires the registry lock before exposing any indexed or eligibility data.
    /// @param store Registry borrowed for this view's lifetime.
    explicit HypothesisReadView(const HypothesisStore& store) : store_(&store), lock_(store.mutex_) {}

    /// Registry whose immutable rows and indexes remain stable while this view owns its lock.
    const HypothesisStore* store_;
    /// Shared lock defining the exact state observed by all view queries.
    std::shared_lock<std::shared_mutex> lock_;

    friend class HypothesisStore;
};

/// Acquires a move-only shared-lock view that keeps related reads on one registry state.
/// @return Read view borrowing this store until the view is destroyed.
inline HypothesisReadView HypothesisStore::read_view() const {
    return HypothesisReadView{*this};
}

/// Keeps the public store query consistent with multi-query consumers by delegating through a scoped read lease.
/// @param id Owner, conclusion, or premise that anchors the requested relation.
/// @param mode Selects owned children, recipes concluding the ID, or recipes using it as evidence.
/// @param offset Zero-based stable position in the selected relation index.
/// @param limit Maximum references copied; must be between 1 and 64.
/// @return Typed dependency references, or a diagnostic for invalid page bounds.
inline core::Result<core::HypothesisDependencyPage>
HypothesisStore::hypothesis_dependencies(const core::HypothesisId& id, core::HypothesisDependencyMode mode,
                                         std::size_t offset, std::size_t limit) const {
    auto view = read_view();
    return view.hypothesis_dependencies(id, mode, offset, limit);
}

/// Keeps subject candidate summaries and support eligibility within one registry state.
/// @param subject Stable question anchor whose alternatives are requested.
/// @param kind Optional exact versioned-kind filter.
/// @param scope Optional exact applicability-scope filter.
/// @param offset Zero-based position in stable filtered identity order.
/// @param limit Maximum summaries copied; values must be between 1 and 64.
/// @return Candidate summaries with current grounded-support status or a diagnostic for invalid bounds.
inline core::Result<core::HypothesisCandidatePage>
HypothesisStore::hypothesis_candidates(const core::SubjectRef& subject, const std::optional<std::string>& kind,
                                       const std::optional<core::ScopeRef>& scope, std::size_t offset,
                                       std::size_t limit) const {
    auto view = read_view();
    return view.hypothesis_candidates(subject, kind, scope, offset, limit);
}

/// Resolves the supported SameType component from one immutable registry state before enumerating proof routes.
/// @param source Stable type occurrence whose connected relations are requested.
/// @param options Applicability scope, exact guard context, and route/state budgets.
/// @return Deterministic scoped routes or a diagnostic when indexed identities are corrupt or limits are invalid.
core::Result<core::SameTypeQueryResult>
HypothesisReadView::related_types(const core::TypeOccurrenceRef& source,
                                  const core::SameTypeQueryOptions& options) const {
    telemetry::Span span{"hypothesis.registry.same_type_query", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "hypothesis"};
    span.attribute("recode.hypothesis.same_type.context_composition", options.allow_context_composition);
    if (source.subject.empty() || !core::is_valid_type_interpretation_level(source.level) ||
        options.maximum_states == 0U || options.maximum_states > core::same_type_query_max_states ||
        options.maximum_routes_per_target == 0U ||
        options.maximum_routes_per_target > core::same_type_query_max_routes_per_target) {
        span.fail("SameType query limits or source are invalid");
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::invalid_argument,
                              "A SameType query needs a stable source and supported nonzero state/route budgets"));
    }

    // Recompute support under this requested scope so a scoped recipe cannot lend support elsewhere.
    HypothesisStore::GroundedSupportSummary support_summary;
    const auto eligible = store_->eligible_hypotheses_locked(&options.scope, &support_summary);
    store_->annotate_grounded_support_summary(span, support_summary);
    std::map<core::HypothesisId, core::SupportedSameTypeRelation> component_relations;
    std::deque<core::TypeOccurrenceRef> pending{source};
    std::set<core::TypeOccurrenceRef> admitted_occurrences{source};
    bool component_complete = true;
    std::optional<std::string> component_incomplete_reason;

    while (!pending.empty()) {
        auto current = std::move(pending.front());
        pending.pop_front();
        const auto incident = store_->same_type_by_occurrence_.find(current);
        if (incident == store_->same_type_by_occurrence_.end())
            continue;
        for (const auto& relation_id : incident->second) {
            if (!std::ranges::binary_search(eligible, relation_id))
                continue;
            const auto slot = store_->slots_by_id_.find(relation_id);
            if (slot == store_->slots_by_id_.end()) {
                span.fail("SameType endpoint index references a missing proposition");
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "A SameType endpoint index references a missing identity"));
            }
            const auto& record = store_->hypotheses_[slot->second];
            auto decoded = core::decode_same_type_hypothesis_record(record);
            if (!decoded) {
                span.fail("Indexed SameType proposition failed typed decoding");
                return std::unexpected(decoded.error());
            }
            const auto& payload = decoded->payload;
            // Composition must collect the connected scoped component first; the path query then enforces the requested
            // starting context on the first contextual edge while preserving every later edge's context.
            if ((!decoded->scope.empty() && decoded->scope != options.scope) ||
                (!options.allow_context_composition && !payload.condition_context.empty() &&
                 payload.condition_context != options.condition_context) ||
                payload.left.level != source.level)
                continue;

            std::optional<core::TypeOccurrenceRef> neighbor;
            if (payload.left == current)
                neighbor = payload.right;
            else if (payload.right == current)
                neighbor = payload.left;
            else {
                span.fail("SameType endpoint index does not match its decoded payload");
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "A SameType endpoint index disagrees with its payload"));
            }
            if (!component_relations.contains(relation_id)) {
                if (component_relations.size() >= core::same_type_query_max_relations) {
                    component_complete = false;
                    if (!component_incomplete_reason)
                        component_incomplete_reason = "the SameType component relation-row budget was exhausted";
                    continue;
                }
                decoded->supported = true;
                component_relations.emplace(relation_id, std::move(*decoded));
            }
            if (*neighbor == current || admitted_occurrences.contains(*neighbor))
                continue;
            if (admitted_occurrences.size() >= options.maximum_states) {
                component_complete = false;
                if (!component_incomplete_reason)
                    component_incomplete_reason = "the SameType component expansion budget was exhausted";
                continue;
            }
            admitted_occurrences.insert(*neighbor);
            pending.push_back(std::move(*neighbor));
        }
    }

    std::vector<core::SupportedSameTypeRelation> relations;
    relations.reserve(component_relations.size());
    for (auto& [relation_id, relation] : component_relations) {
        static_cast<void>(relation_id);
        relations.push_back(std::move(relation));
    }
    auto result = core::query_same_type_relations(source, options, relations);
    if (!result) {
        span.fail("SameType route evaluation failed");
        return std::unexpected(result.error());
    }
    if (!component_complete) {
        result->complete = false;
        if (!result->incomplete_reason)
            result->incomplete_reason = std::move(component_incomplete_reason);
    }
    span.attribute("recode.hypothesis.same_type.relation_count", static_cast<std::int64_t>(relations.size()));
    span.attribute("recode.hypothesis.same_type.occurrence_count",
                   static_cast<std::int64_t>(admitted_occurrences.size()));
    span.attribute("recode.hypothesis.same_type.route_state_count", static_cast<std::int64_t>(result->states_examined));
    span.result(result->complete ? "complete" : "partial");
    telemetry::log(telemetry::Severity::info, "hypothesis",
                   result->complete ? "Enumerated scoped SameType proof routes"
                                    : "Returned a partial scoped SameType route view",
                   std::array{telemetry::Field{"recode.hypothesis.same_type.relation_count",
                                               static_cast<std::int64_t>(relations.size())},
                              telemetry::Field{"recode.hypothesis.same_type.occurrence_count",
                                               static_cast<std::int64_t>(admitted_occurrences.size())},
                              telemetry::Field{"recode.hypothesis.same_type.complete", result->complete}});
    return result;
}

} // namespace recode::runtime::hypotheses
