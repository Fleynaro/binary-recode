// Module purpose: This module owns the runtime hypothesis registry: compact process-local handles, stable-ID
// deduplication, ownership and interval indexes, immutable derivation recipes, support activation/withdrawal, and a
// grounded eligibility view. Project events rebuild its state through copy-on-write projection epochs; legacy function
// and type snapshots remain compatibility adapters rather than a migrated semantic authority.
export module recode.runtime.hypotheses.store;

import std;

import recode.core;
import recode.observability.telemetry;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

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
        return register_hypothesis(std::move(record), false);
    }

    /// Restores an immutable proposition from a durable event, including retired kinds kept for old-project replay.
    /// @param record Persisted proposition whose identity and required owners are checked before publication.
    /// @return Stable registry handle, or a diagnostic for malformed identity, collision, missing owner, or capacity
    /// exhaustion.
    [[nodiscard]] core::Result<HypothesisHandle> replay_hypothesis(core::HypothesisRecord record) {
        return register_hypothesis(std::move(record), true);
    }

private:
    /// Registers a validated proposition while limiting retired kinds to durable history restoration.
    /// @param record Proposition whose canonical identity and required owners are checked before publication.
    /// @param is_event_replay Whether this registration is restoring an already-committed event.
    /// @return Stable registry handle, or a diagnostic for malformed identity, collision, missing owner, or capacity
    /// exhaustion.
    [[nodiscard]] core::Result<HypothesisHandle> register_hypothesis(core::HypothesisRecord record,
                                                                     bool is_event_replay) {
        telemetry::Span span{"hypothesis.registry.add", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        const auto telemetry_kind = record.identity.kind.substr(0U, 128U);
        span.attribute("recode.hypothesis.kind", telemetry_kind);
        span.attribute("recode.hypothesis.id", record.id.value());
        span.attribute("recode.hypothesis.subject", record.identity.subject.value());
        span.attribute("recode.hypothesis.scope", record.identity.scope.value());
        span.attribute("recode.hypothesis.payload_bytes", static_cast<std::int64_t>(record.identity.payload_key.size()));
        std::unique_lock lock(mutex_);

        if (record.id.empty() || record.identity.kind.empty() || record.identity.subject.empty()) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "A hypothesis requires a stable ID, kind, and subject",
                                                 "Provide a versioned kind name and stable subject anchor.");
            span.fail("Hypothesis identity is incomplete");
            return std::unexpected(error);
        }
        if (!is_event_replay && core::is_history_only_hypothesis_kind(record.identity.kind)) {
            // Current registration is the write boundary; replay alone retains these IDs for later old events.
            const auto error = core::Error::make(
                core::DiagnosticCode::unsupported,
                "A history-only hypothesis kind cannot be added to the current project model",
                "Use a currently supported producer; history-only rows are accepted only while replaying existing events.");
            span.fail("History-only hypothesis kind rejected for new registration");
            return std::unexpected(error);
        }
        std::ranges::sort(record.identity.required_references);
        record.identity.required_references.erase(
            std::unique(record.identity.required_references.begin(), record.identity.required_references.end()),
            record.identity.required_references.end());
        const auto expected_key = core::canonical_hypothesis_key(record.identity);
        if (record.canonical_key != expected_key) {
            const auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "A hypothesis record's stored canonical key disagrees with its decoded fields",
                "Regenerate the record from its decoded fields or inspect the persisted event.");
            span.fail("Hypothesis canonical key verification failed");
            return std::unexpected(error);
        }

        std::optional<core::FunctionBodySubject> body_subject;
        std::optional<core::FunctionBodyHypothesisPayload> body_payload;
        std::optional<core::CallTargetHypothesisPayload> call_target_payload;
        if (record.identity.kind == "FunctionBodyHypothesis.v1") {
            const auto decoded_subject = core::decode_function_body_subject(record.identity.subject);
            const auto decoded_payload = core::decode_function_body_hypothesis_payload(record.identity.payload_key);
            if (!decoded_subject || !decoded_payload || decoded_subject->entry != decoded_payload->entry) {
                const auto error = !decoded_subject ? decoded_subject.error()
                                   : !decoded_payload ? decoded_payload.error()
                                                       : core::Error::make(
                                                             core::DiagnosticCode::event_corrupt,
                                                             "A function-body payload entry disagrees with its stable subject");
                span.fail("Function-body subject or payload validation failed");
                return std::unexpected(error);
            }
            body_subject = *decoded_subject;
            body_payload = *decoded_payload;
        } else if (record.identity.kind == core::struct_field_hypothesis_kind) {
            // Retained field propositions stay typed at the registry boundary after graph-derived field producers
            // are removed, so malformed payloads cannot enter the generic list as valid fields.
            if (const auto valid = core::validate_struct_field_hypothesis_record(record); !valid) {
                span.fail("Structure-field proposition failed typed validation");
                return std::unexpected(valid.error());
            }
        } else if (record.identity.kind == core::call_target_hypothesis_kind) {
            const auto decoded = core::decode_call_target_hypothesis_payload(record.identity.payload_key);
            if (!decoded || record.identity.required_references != core::call_target_required_references(*decoded) ||
                record.identity.subject != core::call_target_subject(
                                               decoded->caller_body_id, decoded->call_site,
                                               decoded->raw_call_observation_index, decoded->high_operation_id,
                                               decoded->high_target_value_id)) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A call-target hypothesis must contain its canonical payload, callsite subject, and exact owners");
                span.fail("Call-target identity validation failed");
                return std::unexpected(error);
            }
            call_target_payload = *decoded;
        }

        for (const auto& owner : record.identity.required_references) {
            if (!slots_by_id_.contains(owner)) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A hypothesis requires an owner or reference that is not registered",
                    "Register the exact referenced hypothesis before publishing this record.");
                span.fail("Required hypothesis reference is missing");
                return std::unexpected(error);
            }
        }

        if (call_target_payload) {
            // The removed DFG codec cannot be re-run here, so retain its stable owner shape and body/resource checks.
            // This keeps historical CallTarget rows verifiable without treating a deleted graph as current evidence.
            const auto& target = *call_target_payload;
            const auto& caller_record = hypotheses_[slots_by_id_.at(target.caller_body_id)];
            const auto& graph_record = hypotheses_[slots_by_id_.at(target.caller_data_flow_id)];
            const auto& target_record = hypotheses_[slots_by_id_.at(target.target_body_id)];
            const bool graph_owns_caller =
                std::ranges::contains(graph_record.identity.required_references, target.caller_body_id);
            const bool graph_has_retired_cfg_owner = std::ranges::any_of(
                graph_record.identity.required_references, [&](const auto& owner_id) {
                    const auto owner_slot = slots_by_id_.find(owner_id);
                    if (owner_slot == slots_by_id_.end())
                        return false;
                    const auto& owner = hypotheses_[owner_slot->second];
                    return owner.identity.kind == core::retired_high_control_flow_graph_kind &&
                           owner.identity.subject == caller_record.identity.subject &&
                           owner.identity.scope == record.identity.scope &&
                           std::ranges::contains(owner.identity.required_references, target.caller_body_id);
                });
            const auto caller_subject = core::decode_function_body_subject(caller_record.identity.subject);
            const auto caller_payload = core::decode_function_body_hypothesis_payload(caller_record.identity.payload_key);
            const auto target_subject = core::decode_function_body_subject(target_record.identity.subject);
            const auto target_payload = core::decode_function_body_hypothesis_payload(target_record.identity.payload_key);
            const bool call_site_in_caller_body =
                caller_payload && std::ranges::any_of(caller_payload->body_ranges, [&](const auto& range) {
                    return range.start <= target.call_site.offset && target.call_site.offset < range.end_exclusive;
                });
            if (caller_record.identity.kind != "FunctionBodyHypothesis.v1" ||
                graph_record.identity.kind != core::retired_function_data_flow_graph_kind ||
                target_record.identity.kind != "FunctionBodyHypothesis.v1" ||
                graph_record.identity.required_references.size() != 2U || !graph_owns_caller ||
                !graph_has_retired_cfg_owner || caller_record.identity.subject != graph_record.identity.subject ||
                caller_record.identity.scope != record.identity.scope || graph_record.identity.scope != record.identity.scope ||
                target_record.identity.scope != record.identity.scope || !caller_subject || !caller_payload ||
                !target_subject || !target_payload || !call_site_in_caller_body ||
                caller_subject->resource_identity != target_subject->resource_identity ||
                target_subject->entry != target.target_entry || target_payload->entry != target.target_entry ||
                target_record.identity.subject !=
                    core::function_body_subject(caller_subject->resource_identity, target.target_entry)) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A call-target hypothesis must reference matching body candidates and their scoped historical caller graph");
                span.fail("Call-target body and graph ownership validation failed");
                return std::unexpected(error);
            }
        }

        if (record.identity.kind == "FunctionNameHypothesis.v1" ||
            record.identity.kind == "FunctionSelectionPreference.v1") {
            const bool selection_preference = record.identity.kind == "FunctionSelectionPreference.v1";
            const auto decoded_subject = selection_preference
                                             ? core::decode_function_selection_subject(record.identity.subject)
                                             : core::decode_function_name_subject(record.identity.subject);
            if (!decoded_subject || record.identity.required_references.size() != 1U) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A function name or selection preference must identify one canonical function-body owner");
                span.fail("Function candidate owner validation failed");
                return std::unexpected(error);
            }

            // Candidate-specific names and selections must remain attached to the exact body they describe, even
            // when another body overlaps the same entry or becomes the selected candidate later.
            const auto owner_slot = slots_by_id_.find(record.identity.required_references.front());
            if (owner_slot == slots_by_id_.end()) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A function name or selection preference requires its exact body candidate owner");
                span.fail("Function candidate body owner is missing");
                return std::unexpected(error);
            }
            const auto& owner = hypotheses_[owner_slot->second];
            const auto expected_subject =
                core::function_body_subject(decoded_subject->resource_identity, decoded_subject->entry);
            if (owner.identity.kind != "FunctionBodyHypothesis.v1" || owner.identity.subject != expected_subject ||
                owner.identity.scope != record.identity.scope ||
                (selection_preference && record.identity.payload_key != owner.id.value())) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A function name or selection preference disagrees with its exact body owner or resource scope",
                    "Use the canonical entry subject and reference the body hypothesis for that same resource.");
                span.fail("Function candidate owner did not match its entry or scope");
                return std::unexpected(error);
            }
        }

        if (record.identity.kind == core::type_aggregate_hypothesis_kind) {
            const auto payload = core::decode_type_aggregate_hypothesis_payload(record.identity.payload_key);
            if (!payload || record.identity.required_references != payload->field_hypothesis_ids) {
                const auto error = payload ? core::Error::make(
                                                core::DiagnosticCode::event_corrupt,
                                                "A type aggregate must own exactly its listed field propositions")
                                           : payload.error();
                span.fail("TypeAggregate payload or owners failed validation");
                return std::unexpected(error);
            }
            std::vector<core::HypothesisRecord> field_records;
            field_records.reserve(payload->field_hypothesis_ids.size());
            for (const auto& field_id : payload->field_hypothesis_ids) {
                const auto& field = hypotheses_[slots_by_id_.at(field_id)];
                if (field.identity.kind != core::struct_field_hypothesis_kind) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A type aggregate can own only structure-field propositions");
                    span.fail("TypeAggregate field owner has an unsupported kind");
                    return std::unexpected(error);
                }
                field_records.push_back(field);
            }
            if (const auto valid = core::validate_type_aggregate_hypothesis_record({record, field_records}); !valid) {
                span.fail("TypeAggregate members failed typed validation");
                return std::unexpected(valid.error());
            }
        }

        if (const auto existing = slots_by_id_.find(record.id); existing != slots_by_id_.end()) {
            const auto& prior = hypotheses_[existing->second];
            if (prior.canonical_key != record.canonical_key || prior.identity != record.identity) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict, "A stable hypothesis ID maps to different canonical content",
                    "Keep both records quarantined and inspect the immutable identity fields.");
                span.fail("Hypothesis ID collision rejected");
                return std::unexpected(error);
            }
            span.result("duplicate");
            return HypothesisHandle{existing->second, handle_epoch_};
        }
        if (core::hypothesis_id_for(expected_key) != record.id) {
            const auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "A hypothesis record ID does not match its immutable fields",
                "Regenerate the record from its decoded fields or inspect the persisted event.");
            span.fail("Hypothesis ID verification failed");
            return std::unexpected(error);
        }
        if (hypotheses_.size() >= std::numeric_limits<std::uint32_t>::max()) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The hypothesis registry exhausted its 32-bit handle slots",
                                                 "Start a new registry epoch or use a wider slot representation.");
            span.fail("Hypothesis handle capacity exhausted");
            return std::unexpected(error);
        }

        // Stable key indexes keep generic list pages deterministic across insert order and event replay.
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
        return HypothesisHandle{slot, handle_epoch_};
    }

public:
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

        const auto& conclusion_record = hypotheses_[slots_by_id_.at(record.conclusion)];
        // Aggregate recipes encode one exact conjunction over the fields named by their immutable payload; accepting
        // arbitrary recipes here would let partial membership survive without every required member.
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
            const auto expected = core::create_type_aggregate_support_derivation({conclusion_record, field_records});
            if (!expected || *expected != record) {
                const auto error = expected
                                       ? core::Error::make(
                                             core::DiagnosticCode::resource_mismatch,
                                             "A TypeAggregate recipe must require its exact field set")
                                       : expected.error();
                span.fail("TypeAggregate derivation does not reproduce its exact field membership");
                return std::unexpected(error);
            }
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
        return found == slots_by_id_.end() || core::is_retired_hypothesis_kind(hypotheses_[found->second].identity.kind)
                   ? std::nullopt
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
        if (found == slots_by_id_.end() || core::is_retired_hypothesis_kind(hypotheses_[found->second].identity.kind))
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


    /// Resolves a registry handle only while its captured epoch is current.
    /// @param handle Snapshot-local dense handle to validate and resolve.
    [[nodiscard]] std::optional<core::HypothesisRecord> get(HypothesisHandle handle) const {
        std::shared_lock lock(mutex_);
        if (handle.epoch != handle_epoch_ || handle.slot >= hypotheses_.size())
            return std::nullopt;
        if (core::is_retired_hypothesis_kind(hypotheses_[handle.slot].identity.kind))
            return std::nullopt;
        return hypotheses_[handle.slot];
    }

    /// Returns a copied immutable recipe by its stable derivation identity.
    /// @param id Stable identity of the sufficient recipe to retrieve.
    [[nodiscard]] std::optional<core::DerivationRecord> get_derivation(const core::DerivationId& id) const {
        std::shared_lock lock(mutex_);
        const auto found = derivation_slots_.find(id);
        return found == derivation_slots_.end() || !is_public_derivation_locked(derivations_[found->second])
                   ? std::nullopt
                   : std::optional<core::DerivationRecord>{derivations_[found->second]};
    }

    /// Returns every registered alternative for one stable subject in deterministic ID order.
    /// @param subject Stable question anchor whose candidate propositions are requested.
    [[nodiscard]] std::vector<core::HypothesisId> for_subject(const core::SubjectRef& subject) const {
        std::shared_lock lock(mutex_);
        auto result = indexed_ids_locked(by_subject_, subject);
        std::erase_if(result, [&](const auto& id) { return !is_public_hypothesis_locked(id); });
        return result;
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
        if (core::is_retired_hypothesis_kind(kind))
            return {};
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
        if (!is_public_hypothesis_locked(owner))
            return {};
        auto result = indexed_ids_locked(required_users_, owner);
        std::erase_if(result, [&](const auto& id) { return !is_public_hypothesis_locked(id); });
        return result;
    }

    /// Returns immutable recipes that use the supplied hypothesis as evidence, not as an owner reference.
    /// @param premise Evidence hypothesis whose recipe dependents are requested.
    [[nodiscard]] std::vector<core::DerivationId> recipe_dependents_of(const core::HypothesisId& premise) const {
        std::shared_lock lock(mutex_);
        const auto found = recipe_dependents_.find(premise);
        if (!is_public_hypothesis_locked(premise) || found == recipe_dependents_.end())
            return {};
        auto result = found->second;
        std::erase_if(result, [&](const auto& id) {
            const auto slot = derivation_slots_.find(id);
            return slot == derivation_slots_.end() || !is_public_derivation_locked(derivations_[slot->second]);
        });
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
        std::vector<std::uint32_t> visible_slots;
        if (is_public_hypothesis_locked(conclusion) && found != derivations_by_conclusion_.end()) {
            std::ranges::copy_if(found->second, std::back_inserter(visible_slots), [&](const auto slot) {
                return is_public_derivation_locked(derivations_[slot]);
            });
        }
        const auto total = visible_slots.size();
        if (offset > total)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A support recipe page offset is out of range"));
        core::SupportingDerivationPage page{offset, total, {}};
        if (visible_slots.empty())
            return page;
        const auto count = std::min(limit, total - offset);
        page.derivation_ids.reserve(count);
        for (std::size_t index = offset; index < offset + count; ++index)
            page.derivation_ids.push_back(derivations_[visible_slots[index]].id);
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
        const auto recipe = derivation_slots_.find(derivation_id);
        if (recipe == derivation_slots_.end() || !is_public_derivation_locked(derivations_[recipe->second]))
            return {};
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
        return recipe == derivation_slots_.end() || !is_public_derivation_locked(derivations_[recipe->second])
                   ? std::nullopt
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

    /// Checks whether a registered row is part of the current public hypothesis model.
    /// @param id Stable hypothesis identity looked up in the registry index.
    /// @return True only when the row exists and its kind has not been retired.
    [[nodiscard]] bool is_public_hypothesis_locked(const core::HypothesisId& id) const {
        const auto found = slots_by_id_.find(id);
        return found != slots_by_id_.end() &&
               !core::is_retired_hypothesis_kind(hypotheses_[found->second].identity.kind);
    }

    /// Checks whether a recipe can be exposed without revealing a retired conclusion or evidence row.
    /// @param derivation Immutable recipe whose conclusion and evidence references are checked.
    /// @return True when every hypothesis referenced by the recipe belongs to the public model.
    [[nodiscard]] bool is_public_derivation_locked(const core::DerivationRecord& derivation) const {
        const auto conclusion = slots_by_id_.find(derivation.conclusion);
        return conclusion != slots_by_id_.end() && is_public_hypothesis_locked(derivation.conclusion) &&
               std::ranges::all_of(derivation.premises,
                                   [&](const auto& premise) { return is_public_hypothesis_locked(premise); }) &&
               std::ranges::all_of(hypotheses_[conclusion->second].identity.required_references,
                                   [&](const auto& owner) { return is_public_hypothesis_locked(owner); });
    }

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
            // Retired rows remain indexed for replay but cannot ground themselves or any dependent conclusion.
            if (!is_public_hypothesis_locked(id))
                return;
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
            if (!is_public_hypothesis_locked(derivation.conclusion))
                continue;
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
        return found == store_->slots_by_id_.end() || !store_->is_public_hypothesis_locked(id)
                   ? std::nullopt
                   : std::optional<core::HypothesisRecord>{store_->hypotheses_[found->second]};
    }

    /// Returns a copied recipe from the locked registry epoch.
    /// @param id Stable identity of the requested sufficient recipe.
    /// @return A copy when the recipe exists in this epoch.
    [[nodiscard]] std::optional<core::DerivationRecord> get_derivation(const core::DerivationId& id) const {
        const auto found = store_->derivation_slots_.find(id);
        return found == store_->derivation_slots_.end() ||
                       !store_->is_public_derivation_locked(store_->derivations_[found->second])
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
        std::vector<std::uint32_t> visible_slots;
        if (store_->is_public_hypothesis_locked(conclusion) && found != store_->derivations_by_conclusion_.end()) {
            std::ranges::copy_if(found->second, std::back_inserter(visible_slots), [&](const auto slot) {
                return store_->is_public_derivation_locked(store_->derivations_[slot]);
            });
        }
        const auto total = visible_slots.size();
        if (offset > total)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A support recipe page offset is out of range"));
        core::SupportingDerivationPage page{offset, total, {}};
        if (visible_slots.empty())
            return page;
        const auto count = std::min(limit, total - offset);
        page.derivation_ids.reserve(count);
        for (std::size_t index = offset; index < offset + count; ++index)
            page.derivation_ids.push_back(store_->derivations_[visible_slots[index]].id);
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
        std::vector<core::HypothesisDependencyPageItem> visible_items;
        if (!store_->is_public_hypothesis_locked(id)) {
            if (offset != 0U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A hypothesis dependency page offset is out of range"));
            return page;
        }
        if (mode == core::HypothesisDependencyMode::ownership) {
            const auto found = store_->required_users_.find(id);
            if (found != store_->required_users_.end())
                for (const auto& child_id : found->second)
                    if (store_->is_public_hypothesis_locked(child_id))
                        visible_items.emplace_back(core::OwnedHypothesisDependency{child_id});
        } else if (mode == core::HypothesisDependencyMode::premises) {
            const auto found = store_->derivations_by_conclusion_.find(id);
            if (found != store_->derivations_by_conclusion_.end())
                for (const auto slot : found->second) {
                    const auto& derivation = store_->derivations_[slot];
                    if (store_->is_public_derivation_locked(derivation))
                        visible_items.emplace_back(core::PremiseRecipeDependency{derivation.id});
                }
        } else if (mode == core::HypothesisDependencyMode::dependents) {
            const auto found = store_->recipe_dependents_.find(id);
            if (found != store_->recipe_dependents_.end()) {
                for (const auto& derivation_id : found->second) {
                    const auto slot = store_->derivation_slots_.find(derivation_id);
                    if (slot == store_->derivation_slots_.end())
                        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                                 "The premise index refers to a missing recipe"));
                    const auto& derivation = store_->derivations_[slot->second];
                    if (store_->is_public_derivation_locked(derivation))
                        visible_items.emplace_back(
                            core::PremiseDependentDependency{derivation_id, derivation.conclusion});
                }
            }
        } else {
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "The hypothesis dependency mode is invalid"));
        }

        page.total_items = visible_items.size();
        if (offset > page.total_items)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A hypothesis dependency page offset is out of range"));
        const auto count = std::min(limit, page.total_items - offset);
        page.items.insert(page.items.end(), visible_items.begin() + static_cast<std::ptrdiff_t>(offset),
                          visible_items.begin() + static_cast<std::ptrdiff_t>(offset + count));
        return page;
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
            if (core::is_retired_hypothesis_kind(identity.kind))
                return false;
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

    /// Returns every registered candidate for one subject in deterministic ID order.
    /// @param subject Stable question anchor whose candidate identities are requested.
    /// @return Sorted candidate IDs visible in this registry epoch.
    [[nodiscard]] std::vector<core::HypothesisId> for_subject(const core::SubjectRef& subject) const {
        auto result = HypothesisStore::indexed_ids_locked(store_->by_subject_, subject);
        std::erase_if(result, [&](const auto& id) { return !store_->is_public_hypothesis_locked(id); });
        return result;
    }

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
        const auto recipe = store_->derivation_slots_.find(derivation_id);
        if (recipe == store_->derivation_slots_.end() ||
            !store_->is_public_derivation_locked(store_->derivations_[recipe->second]))
            return {};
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
            const auto recipe = store_->derivation_slots_.find(activation.derivation_id);
            if (active != store_->active_activations_.end() && active->second.contains(activation.activation_id) &&
                recipe != store_->derivation_slots_.end() &&
                store_->is_public_derivation_locked(store_->derivations_[recipe->second]))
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
        return recipe == store_->derivation_slots_.end() ||
                       !store_->is_public_derivation_locked(store_->derivations_[recipe->second])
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

} // namespace recode::runtime::hypotheses
