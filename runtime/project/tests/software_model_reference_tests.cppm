// Module purpose: This module verifies that committed listing flow facts create replayable, queryable references and
// that a later instruction replacement removes only the old flow edges owned by that listing source.
module;

#include <gtest/gtest.h>

export module recode.runtime.project.software_model_reference_tests;

import recode.core;
import recode.core.events.code;
import recode.core.events.function;
import recode.runtime.projections.software_model;
import recode.runtime.storage.projection;
import std;

namespace recode::runtime::project::tests {
namespace {

namespace core = recode::core;
namespace projections = recode::runtime::projections;
namespace storage = recode::runtime::storage;

/// Creates a clean temporary directory for one SQLite-backed reference projection fixture.
/// @param suffix Stable short suffix separating independent reference scenarios.
/// @return Temporary directory path prepared for a projection database and its WAL files.
[[nodiscard]] std::filesystem::path reference_test_directory(std::string_view suffix) {
    const auto path = std::filesystem::temp_directory_path() / ("recode-project-reference-" + std::string{suffix});
    std::error_code error;
    std::filesystem::remove_all(path, error);
    std::filesystem::create_directories(path, error);
    return path;
}

/// Persists one event before reducing it so the model revision and its SQLite reference rows advance together.
/// @param store Open SQLite projection store that owns durable reference materialization.
/// @param projection In-memory entity projection advanced to the same committed event sequence.
/// @param event Durable event envelope being committed and reduced.
/// @return The first persistence or reducer error, or success after both state holders accept the event.
[[nodiscard]] core::Result<void> persist_and_apply(storage::SqliteProjectionStore& store,
                                                   projections::SoftwareModelProjection& projection,
                                                   const core::events::EventEnvelope& event) {
    if (const auto persisted = store.persist(event); !persisted)
        return std::unexpected(persisted.error());
    return projection.apply(event);
}

/// Builds a direct flow instruction for a reducer and replay test.
/// @param address Source address owning the instruction and its outgoing edges.
/// @param kind Decoded transfer kind used to derive the primary flow reference.
/// @param target Optional concrete branch or call destination; indirect transfers intentionally have none.
/// @param has_fallthrough Whether the decoded instruction also has an implicit sequential successor.
/// @param length Encoded instruction size retained as part of the durable listing fact.
/// @return Complete minimal listing value accepted by the durable listing event codec.
[[nodiscard]] core::Instruction make_listing(core::Address address, core::FlowKind kind,
                                              std::optional<core::Address> target, bool has_fallthrough,
                                              std::size_t length) {
    core::Instruction instruction;
    instruction.key = core::InstructionKey{
        core::EntityId{"reference-test-instruction-" + std::to_string(address.offset)}, address};
    instruction.length = length;
    instruction.mnemonic = kind == core::FlowKind::call ? "call" : "branch";
    instruction.assembly = instruction.mnemonic;
    instruction.flow.kind = kind;
    instruction.flow.target = std::move(target);
    instruction.flow.has_fallthrough = has_fallthrough;
    instruction.flow.terminal = !has_fallthrough;
    return instruction;
}

/// Converts a listing draft into the smallest committed-envelope shape the projection reducer consumes.
/// @param draft Serialized listing mutation whose payload must be replayed by the projection.
/// @param sequence Monotonic project event sequence assigned to this fixture row.
/// @return Envelope preserving the draft's event type, ownership, source, and payload.
[[nodiscard]] core::events::EventEnvelope commit_envelope(core::events::EventDraft draft, std::uint64_t sequence) {
    core::events::EventEnvelope event;
    event.event_id = core::EventId{"reference-test-event-" + std::to_string(sequence)};
    event.global_sequence = sequence;
    event.project = std::move(draft.project);
    event.aggregate_kind = std::move(draft.aggregate_kind);
    event.aggregate_id = std::move(draft.aggregate_id);
    event.event_type = std::move(draft.event_type);
    event.schema_version = draft.schema_version;
    event.created_at = sequence;
    event.correlation = std::move(draft.correlation);
    event.causation = std::move(draft.causation);
    event.source_service = std::move(draft.source_service);
    event.idempotency_key = std::move(draft.idempotency_key);
    event.payload_length = draft.payload.size();
    event.payload = std::move(draft.payload);
    return event;
}

/// Builds one stable analyzer-owned reference using the event schema's scoped row identity and provenance.
/// @param scope Resource identity whose producer set owns the row.
/// @param producer Stable analyzer namespace that owns the row.
/// @param source Source instruction address used by references_from queries.
/// @param target Concrete address or scalar value represented by the relation.
/// @param kind Semantic reference category returned to project-model consumers.
/// @param access Read/write direction retained for data references.
/// @param operand_index Optional zero-based source operand position.
/// @return Complete reference row ready for the analyzer reference-set event factory.
[[nodiscard]] core::Reference make_analyzer_reference(std::string_view scope, std::string_view producer,
                                                       core::Address source, core::Address target,
                                                       core::ReferenceKind kind, core::ReferenceAccess access,
                                                       std::optional<std::uint32_t> operand_index) {
    core::Reference reference;
    reference.source = std::move(source);
    reference.target = std::move(target);
    reference.kind = kind;
    reference.access = access;
    reference.operand_index = operand_index;
    reference.source_reference = reference.source == *reference.target;
    reference.provenance = core::events::analyzer_reference_provenance(scope, producer);
    reference.id = core::events::analyzer_reference_row_id(scope, producer, reference);
    return reference;
}

/// Verifies only direct branch/call facts are materialized by listing replay, with no inferred sequential fallthrough.
TEST(SoftwareModelReferenceProjection, ListingFlowReferencesUpdateAndReplayDeterministically) {
    const auto project = core::ProjectId{"listing-flow-reference-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto branch_source = core::Address{ram, 0x1000U};
    const auto call_source = core::Address{ram, 0x2000U};
    const auto first_listing = make_listing(branch_source, core::FlowKind::conditional_branch,
                                            core::Address{ram, 0x1010U}, true, 2U);
    const auto call_listing = make_listing(call_source, core::FlowKind::call, core::Address{ram, 0x3000U}, true, 5U);
    const auto replacement_listing = make_listing(branch_source, core::FlowKind::branch,
                                                  core::Address{ram, 0x1020U}, false, 2U);
    std::vector<core::events::EventEnvelope> history;
    history.push_back(commit_envelope(core::events::listing_state_changed(
                                          project, first_listing, core::CorrelationId{"reference-test-first"}),
                                      1U));
    history.push_back(commit_envelope(core::events::listing_state_changed(
                                          project, call_listing, core::CorrelationId{"reference-test-call"}),
                                      2U));
    history.push_back(commit_envelope(core::events::listing_state_changed(
                                          project, replacement_listing, core::CorrelationId{"reference-test-update"}),
                                      3U));

    const auto directory = reference_test_directory("listing-flow");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history[0]));
    auto branch_references = projection.references_from(branch_source);
    ASSERT_EQ(branch_references.size(), 1U);
    EXPECT_EQ(branch_references[0].kind, core::ReferenceKind::conditional_jump);
    EXPECT_EQ(branch_references[0].target, (core::Address{ram, 0x1010U}));
    EXPECT_TRUE(branch_references[0].primary);
    // The reverse lookup and bounded pages expose the same non-redundant committed rows as the outgoing query.
    const auto branch_target = core::Address{ram, 0x1010U};
    EXPECT_EQ(projection.reference_count_from(branch_source), 1U);
    EXPECT_EQ(projection.reference_count_to(branch_target), 1U);
    const auto incoming_branch_references = projection.references_to(branch_target);
    ASSERT_EQ(incoming_branch_references.size(), 1U);
    EXPECT_EQ(incoming_branch_references.front().source, branch_source);
    const auto outgoing_page = projection.references_from_page(branch_source, 0U, 1U);
    ASSERT_EQ(outgoing_page.total_count, 1U);
    ASSERT_EQ(outgoing_page.references.size(), 1U);
    EXPECT_EQ(outgoing_page.references.front().kind, core::ReferenceKind::conditional_jump);
    const auto incoming_page = projection.references_to_page(branch_target, 0U, 1U);
    ASSERT_EQ(incoming_page.total_count, 1U);
    ASSERT_EQ(incoming_page.references.size(), 1U);
    EXPECT_EQ(incoming_page.references.front().id, branch_references.front().id);
    const core::contracts::ProjectModelPartition branch_partition{
        core::contracts::ProjectModelPartitionKind::references_from, branch_source, {}};
    const auto initial_reference_fingerprint = projection.project_model_partition_fingerprint(branch_partition);
    ASSERT_TRUE(initial_reference_fingerprint);

    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history[1]));
    const auto call_references = projection.references_from(call_source);
    ASSERT_EQ(call_references.size(), 1U);
    EXPECT_EQ(call_references[0].kind, core::ReferenceKind::unconditional_call);
    EXPECT_EQ(call_references[0].target, (core::Address{ram, 0x3000U}));

    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history[2]));
    branch_references = projection.references_from(branch_source);
    ASSERT_EQ(branch_references.size(), 1U);
    EXPECT_EQ(branch_references.front().kind, core::ReferenceKind::unconditional_jump);
    EXPECT_EQ(branch_references.front().target, (core::Address{ram, 0x1020U}));
    EXPECT_EQ(projection.reference_count_to(branch_target), 0U);
    EXPECT_EQ(projection.references_to(core::Address{ram, 0x1020U}).front().source, branch_source);
    const auto updated_reference_fingerprint = projection.project_model_partition_fingerprint(branch_partition);
    ASSERT_TRUE(updated_reference_fingerprint);
    EXPECT_NE(*initial_reference_fingerprint, *updated_reference_fingerprint);
    const auto retained_call_references = projection.references_from(call_source);
    ASSERT_EQ(retained_call_references.size(), call_references.size());
    EXPECT_EQ(retained_call_references[0].id, call_references[0].id);

    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history[2]));
    EXPECT_EQ(projection.references_from(branch_source).size(), 1U);
    ASSERT_TRUE(projection.rebuild(history));
    const auto replayed_branch_references = projection.references_from(branch_source);
    ASSERT_EQ(replayed_branch_references.size(), 1U);
    EXPECT_EQ(replayed_branch_references.front().id, branch_references.front().id);
    EXPECT_EQ(replayed_branch_references.front().kind, branch_references.front().kind);
    EXPECT_EQ(replayed_branch_references.front().target, branch_references.front().target);
    EXPECT_EQ(projection.references_to(branch_references.front().target.value()).front().id,
              replayed_branch_references.front().id);
    const auto replayed_reference_fingerprint = projection.project_model_partition_fingerprint(branch_partition);
    ASSERT_TRUE(replayed_reference_fingerprint);
    EXPECT_EQ(*updated_reference_fingerprint, *replayed_reference_fingerprint);
    EXPECT_EQ(projection.references_from(call_source).size(), 1U);
}

/// Verifies a retained live-query facade opens current SQLite state without keeping a reader transaction across commits.
TEST(SoftwareModelReferenceProjection, LiveQueryFacadeReadsCurrentRowsAcrossProjectionCommits) {
    const auto project = core::ProjectId{"live-reference-reader-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto first_source = core::Address{ram, 0x7000U};
    const auto second_source = core::Address{ram, 0x7100U};
    const auto directory = reference_test_directory("live-reader");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};

    const auto first_event = commit_envelope(
        core::events::listing_state_changed(
            project, make_listing(first_source, core::FlowKind::branch, core::Address{ram, 0x7200U}, false, 2U),
            core::CorrelationId{"live-reader-first"}),
        1U);
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, first_event));
    const auto live_query = projection_store->reference_query();
    ASSERT_NE(live_query, nullptr);
    const auto first_page = live_query->page_from(first_source, 0U, 8U);
    ASSERT_TRUE(first_page);
    ASSERT_EQ(first_page->total_count, 1U);

    // A long-lived facade must not retain the writer connection or a read transaction that would pin stale rows.
    const auto second_event = commit_envelope(
        core::events::listing_state_changed(
            project, make_listing(second_source, core::FlowKind::call, core::Address{ram, 0x7300U}, true, 5U),
            core::CorrelationId{"live-reader-second"}),
        2U);
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, second_event));
    const auto second_page = live_query->page_from(second_source, 0U, 8U);
    ASSERT_TRUE(second_page);
    ASSERT_EQ(second_page->total_count, 1U);
    EXPECT_EQ(second_page->references.front().kind, core::ReferenceKind::unconditional_call);
}

/// Verifies schema-1 reference sets remain decodable with their original row identities and inferred metadata defaults.
TEST(SoftwareModelReferenceEvents, SchemaOneRowsRetainLegacyIdentityAndDefaultLocationMetadata) {
    constexpr std::string_view scope{"legacy-resource"};
    constexpr std::string_view producer{"legacy-reference-producer"};
    core::Reference reference;
    reference.source = core::Address{core::AddressSpaceId{"ram"}, 0x5000U};
    reference.target = core::Address{core::AddressSpaceId{"ram"}, 0x6000U};
    reference.kind = core::ReferenceKind::read;
    reference.access = core::ReferenceAccess::read;
    reference.provenance = core::events::analyzer_reference_provenance(scope, producer);
    reference.id = core::events::analyzer_reference_row_id_v1(scope, producer, reference);

    std::map<std::string, std::string> fields{
        {"payload_schema", "analyzer-reference-set.v1"},
        {"scope", std::string{scope}},
        {"producer_id", std::string{producer}},
        {"producer_version", "profile.v1"},
        {"read_set_fingerprint", "readset.v1"},
        {"reference_count", "1"},
    };
    // Prefix every row fact with its stable event index so the schema-1 decoder sees the original wire layout.
    const auto put = [&](std::string_view name, std::string value) {
        fields.emplace("reference.0." + std::string{name}, std::move(value));
    };
    put("id", reference.id.value());
    put("source_space", "ram");
    put("source_address", "20480");
    put("target_present", "1");
    put("target_space", "ram");
    put("target_address", "24576");
    put("target_entity", "");
    put("operand_index_present", "0");
    put("operand_index", "");
    put("kind", "read");
    put("primary", "0");
    put("source_reference", "0");
    put("flow_override_present", "0");
    put("flow_override_space", "");
    put("flow_override_address", "");
    put("flow_override_kind", "");
    put("flow_override_target_present", "0");
    put("flow_override_target_space", "");
    put("flow_override_target_address", "");
    put("stack_offset_present", "0");
    put("stack_offset", "");
    put("external", "0");
    put("entry_point", "0");
    put("access", "read");
    put("provenance", reference.provenance);

    const auto decoded = core::events::decode_analyzer_reference_set(
        core::events::analyzer_reference_set_state_changed_event_type, 1U, core::events::encode_fields(fields));
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    ASSERT_EQ(decoded->references.size(), 1U);
    EXPECT_EQ(decoded->references.front().id, reference.id);
    EXPECT_EQ(decoded->references.front().kind, core::ReferenceKind::read);
    EXPECT_EQ(decoded->references.front().origin, core::ReferenceOrigin::analysis);
    EXPECT_EQ(decoded->references.front().location_kind, core::ReferenceLocationKind::memory);
    EXPECT_FALSE(decoded->references.front().offset.has_value());
    EXPECT_FALSE(decoded->references.front().shift.has_value());
}

/// Verifies a function's durable identity remains queryable while its hot/cold ranges survive projection replay.
TEST(SoftwareModelFunctionProjection, PreservesDiscontiguousFunctionBodiesAcrossReplay) {
    const auto project = core::ProjectId{"discontiguous-function-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto entry = core::Address{ram, 0x2200U};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"discontiguous-function"}, entry};
    function.name = "qsort";
    function.namespace_name = "std::internal";
    function.body.add(core::AddressRange{entry, core::Address{ram, 0x244bU}});
    function.body.add(core::AddressRange{core::Address{ram, 0x2450U}, core::Address{ram, 0x2597U}});

    auto event = commit_envelope(core::events::function_state_changed(
                                     project, function, core::CorrelationId{"discontiguous-function-snapshot"}),
                                 1U);
    const auto fields = core::events::decode_fields(event.payload);
    EXPECT_EQ(fields.at("body_range_count"), "2");
    EXPECT_EQ(fields.at("body_range.0.start"), "8704");
    EXPECT_EQ(fields.at("body_range.0.end"), "9291");
    EXPECT_EQ(fields.at("body_range.1.start"), "9296");
    EXPECT_EQ(fields.at("body_range.1.end"), "9623");

    const std::vector<core::events::EventEnvelope> history{event};
    recode::runtime::projections::SoftwareModelProjection projection{project};
    ASSERT_TRUE(projection.apply(history.front()));
    const core::contracts::IProjectQuery& query = projection;
    const auto identity = query.function_at(entry);
    ASSERT_TRUE(identity.has_value());
    EXPECT_EQ(identity->key.entry, entry);
    EXPECT_EQ(identity->name, "qsort");
    const auto projected = projection.function_at(entry);
    ASSERT_TRUE(projected.has_value());
    EXPECT_EQ(projected->namespace_name, "std::internal");
    EXPECT_EQ(projected->body.ranges(), function.body.ranges());
    EXPECT_FALSE(projected->body.contains(core::Address{ram, 0x244cU}));
    ASSERT_TRUE(projection.rebuild(history));
    const auto replayed = projection.function_at(entry);
    ASSERT_TRUE(replayed.has_value());
    EXPECT_EQ(replayed->namespace_name, "std::internal");
    EXPECT_EQ(replayed->body.ranges(), function.body.ranges());
    EXPECT_FALSE(replayed->body.contains(core::Address{ram, 0x244cU}));
}

/// Verifies older function snapshots without indexed regions retain their historical contiguous-end fallback.
TEST(SoftwareModelFunctionProjection, ReadsLegacyFunctionBodyEndOnlyEvents) {
    const auto project = core::ProjectId{"legacy-function-end-only-project"};
    core::events::EventDraft draft{project,
                                   "function",
                                   "legacy-end-only-function",
                                   "FunctionStateChanged",
                                   1U,
                                   core::CorrelationId{"legacy-function-end-only"},
                                   std::nullopt,
                                   "legacy-test",
                                   "legacy-function-end-only-key",
                                   core::events::encode_fields({{"id", "legacy-end-only-function"},
                                                                {"space", "ram"},
                                                                {"entry", "4096"},
                                                                {"end", "4111"},
                                                                {"name", "legacy_function"}})};
    const auto event = commit_envelope(std::move(draft), 1U);
    recode::runtime::projections::SoftwareModelProjection projection{project};
    ASSERT_TRUE(projection.apply(event));
    const auto function = projection.function_at(core::Address{core::AddressSpaceId{"ram"}, 0x1000U});
    ASSERT_TRUE(function.has_value());
    ASSERT_EQ(function->body.ranges().size(), 1U);
    EXPECT_EQ(function->body.ranges().front().start.offset, 0x1000U);
    EXPECT_EQ(function->body.ranges().front().end.offset, 0x100fU);
}

/// Verifies complete analyzer reference replacements preserve independent listing and resource-scoped reference facts.
TEST(SoftwareModelReferenceProjection, AnalyzerReferenceSetsReplaceReplayAndFingerprintExactRows) {
    constexpr std::string_view producer{"legacy.data-scalar-reference-profile"};
    const auto project = core::ProjectId{"analyzer-reference-set-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto source = core::Address{ram, 0x1000U};
    const auto initial_data = make_analyzer_reference("resource-a", producer, source,
                                                      core::Address{ram, 0x4000U}, core::ReferenceKind::data,
                                                      core::ReferenceAccess::read, 0U);
    const auto initial_scalar = make_analyzer_reference("resource-a", producer, source,
                                                        core::Address{ram, 0x20U}, core::ReferenceKind::scalar,
                                                        core::ReferenceAccess::unspecified, 1U);
    const auto independent_resource = make_analyzer_reference(
        "resource-b", producer, source, core::Address{ram, 0x5000U}, core::ReferenceKind::data_indirect,
        core::ReferenceAccess::write, 2U);
    const auto replacement_data = make_analyzer_reference("resource-a", producer, source,
                                                          core::Address{ram, 0x4010U}, core::ReferenceKind::data,
                                                          core::ReferenceAccess::write, 0U);
    std::vector<core::events::EventEnvelope> history;
    history.push_back(commit_envelope(
        core::events::listing_state_changed(
            project, make_listing(source, core::FlowKind::branch, core::Address{ram, 0x2000U}, false, 5U),
            core::CorrelationId{"reference-set-listing"}),
        1U));
    const std::vector<core::Reference> first_set{initial_data, initial_scalar};
    const auto first_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-a", std::string{producer}, "legacy-reference-profile.v1:test-a", "readset-a", first_set,
        core::CorrelationId{"reference-set-first"});
    ASSERT_TRUE(first_draft) << (first_draft ? "" : first_draft.error().message);
    history.push_back(commit_envelope(std::move(*first_draft), 2U));
    const std::vector<core::Reference> second_scope_set{independent_resource};
    const auto second_scope_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-b", std::string{producer}, "legacy-reference-profile.v1:test-a", "readset-a",
        second_scope_set, core::CorrelationId{"reference-set-second-scope"});
    ASSERT_TRUE(second_scope_draft) << (second_scope_draft ? "" : second_scope_draft.error().message);
    history.push_back(commit_envelope(std::move(*second_scope_draft), 3U));

    const auto directory = reference_test_directory("analyzer-reference-sets");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};
    for (const auto& event : history)
        ASSERT_TRUE(persist_and_apply(*projection_store, projection, event));
    const auto source_partition = core::contracts::ProjectModelPartition{
        core::contracts::ProjectModelPartitionKind::references_from, source, {}};
    const auto initial_fingerprint = projection.project_model_partition_fingerprint(source_partition);
    ASSERT_TRUE(initial_fingerprint);
    const auto original_rows = projection.references_from(source);
    ASSERT_EQ(original_rows.size(), 4U);
    EXPECT_EQ(original_rows[0].kind, core::ReferenceKind::unconditional_jump);
    const auto initial_data_row = std::ranges::find(original_rows, initial_data.id, &core::Reference::id);
    ASSERT_NE(initial_data_row, original_rows.end());
    EXPECT_EQ(initial_data_row->kind, core::ReferenceKind::data);
    EXPECT_EQ(initial_data_row->access, core::ReferenceAccess::read);
    const auto initial_scalar_row = std::ranges::find(original_rows, initial_scalar.id, &core::Reference::id);
    ASSERT_NE(initial_scalar_row, original_rows.end());
    EXPECT_EQ(initial_scalar_row->kind, core::ReferenceKind::scalar);
    const auto independent_resource_row =
        std::ranges::find(original_rows, independent_resource.id, &core::Reference::id);
    ASSERT_NE(independent_resource_row, original_rows.end());
    EXPECT_EQ(independent_resource_row->kind, core::ReferenceKind::data_indirect);
    EXPECT_EQ(independent_resource_row->provenance, independent_resource.provenance);

    const std::vector<core::Reference> replacement_set{replacement_data};
    const auto replacement_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-a", std::string{producer}, "legacy-reference-profile.v1:test-b", "readset-b",
        replacement_set, core::CorrelationId{"reference-set-replacement"});
    ASSERT_TRUE(replacement_draft) << (replacement_draft ? "" : replacement_draft.error().message);
    history.push_back(commit_envelope(std::move(*replacement_draft), 4U));
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history.back()));
    const auto replaced_rows = projection.references_from(source);
    ASSERT_EQ(replaced_rows.size(), 3U);
    EXPECT_EQ(replaced_rows[0].kind, core::ReferenceKind::unconditional_jump);
    const auto replaced_analyzer_reference = std::ranges::find_if(replaced_rows, [&](const auto& reference) {
        return reference.id == replacement_data.id;
    });
    ASSERT_NE(replaced_analyzer_reference, replaced_rows.end());
    EXPECT_EQ(replaced_analyzer_reference->target, replacement_data.target);
    EXPECT_EQ(replaced_analyzer_reference->access, core::ReferenceAccess::write);
    EXPECT_TRUE(std::ranges::any_of(replaced_rows, [&](const auto& reference) {
        return reference.id == independent_resource.id;
    }));
    const auto replacement_fingerprint = projection.project_model_partition_fingerprint(source_partition);
    ASSERT_TRUE(replacement_fingerprint);
    EXPECT_NE(*initial_fingerprint, *replacement_fingerprint);

    // Applying an already committed replacement cannot duplicate rows, and replay must preserve its exact order and ID.
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history.back()));
    EXPECT_EQ(projection.references_from(source).size(), replaced_rows.size());
    ASSERT_TRUE(projection.rebuild(history));
    const auto replayed_rows = projection.references_from(source);
    ASSERT_EQ(replayed_rows.size(), replaced_rows.size());
    for (std::size_t index = 0; index < replaced_rows.size(); ++index) {
        EXPECT_EQ(replayed_rows[index].id, replaced_rows[index].id);
        EXPECT_EQ(replayed_rows[index].kind, replaced_rows[index].kind);
        EXPECT_EQ(replayed_rows[index].target, replaced_rows[index].target);
        EXPECT_EQ(replayed_rows[index].access, replaced_rows[index].access);
    }
    const auto replayed_fingerprint = projection.project_model_partition_fingerprint(source_partition);
    ASSERT_TRUE(replayed_fingerprint);
    EXPECT_EQ(*replacement_fingerprint, *replayed_fingerprint);

    // An empty successful set is authoritative: it removes only resource A's rows and keeps listing/resource B.
    const std::vector<core::Reference> empty_set;
    const auto empty_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-a", std::string{producer}, "legacy-reference-profile.v1:test-c", "readset-c", empty_set,
        core::CorrelationId{"reference-set-empty"});
    ASSERT_TRUE(empty_draft) << (empty_draft ? "" : empty_draft.error().message);
    history.push_back(commit_envelope(std::move(*empty_draft), 5U));
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history.back()));
    const auto empty_rows = projection.references_from(source);
    ASSERT_EQ(empty_rows.size(), 2U);
    EXPECT_EQ(empty_rows[0].kind, core::ReferenceKind::unconditional_jump);
    EXPECT_EQ(empty_rows[1].id, independent_resource.id);

    // Content changes without a recomputed stable row ID fail closed and leave the last good projection revision.
    auto malformed = core::events::decode_fields(history.back().payload);
    malformed["reference_count"] = "1";
    auto invalid_payload = core::events::encode_fields(malformed);
    auto invalid_event = history.back();
    invalid_event.event_id = core::EventId{"reference-set-malformed"};
    invalid_event.global_sequence = 6U;
    invalid_event.payload = std::move(invalid_payload);
    invalid_event.payload_length = invalid_event.payload.size();
    const auto revision_before_invalid = projection.current_revision();
    EXPECT_FALSE(projection.apply(invalid_event));
    EXPECT_EQ(projection.current_revision(), revision_before_invalid);
}

} // namespace
} // namespace recode::runtime::project::tests
