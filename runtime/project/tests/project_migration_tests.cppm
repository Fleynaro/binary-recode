// Module purpose: This module tests project-open migration from replayed legacy function state, proving current-only
// import, exact byte preservation, deterministic manifests, and safe retry behavior.
module;

#include <gtest/gtest.h>

export module recode.runtime.project.migration_tests;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.event_store.log;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import std;

namespace recode::runtime::project::migration_tests {
namespace {

namespace core = recode::core;
namespace event_store = recode::runtime::event_store;
namespace project = recode::runtime::project;
namespace api = recode::runtime::api;

/// Creates one listing snapshot with stable address identity and exact machine-byte evidence.
/// @param address Address at which the instruction starts.
/// @param bytes Exact encoded instruction bytes retained by the legacy import.
/// @return Listing value suitable for the production ListingStateChanged event factory.
[[nodiscard]] core::Instruction make_instruction(core::Address address, std::vector<std::uint8_t> bytes) {
    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"migration-insn-" + std::to_string(address.offset)}, address};
    instruction.length = bytes.size();
    instruction.bytes = core::Bytes{std::move(bytes)};
    instruction.mnemonic = "fixture";
    instruction.assembly = "fixture instruction";
    instruction.provenance = "migration-test";
    return instruction;
}

/// Creates one historical or current legacy function revision with inclusive compatibility body bounds.
/// @param entity Stable legacy entity shared by sequential snapshots.
/// @param entry Space-aware entry address preserved by the legacy projection.
/// @param inclusive_end Last byte included by the compatibility snapshot.
/// @param name Function name written in this revision.
/// @param instruction_starts Decoder starts claimed by this function revision.
/// @return Function snapshot suitable for the production FunctionStateChanged event factory.
[[nodiscard]] core::FunctionSnapshot make_function(std::string entity, core::Address entry, std::uint64_t inclusive_end,
                                                   std::string name, std::vector<std::uint64_t> instruction_starts) {
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{std::move(entity)}, entry};
    function.name = std::move(name);
    function.body.add(core::AddressRange{entry, core::Address{entry.space, inclusive_end}});
    function.instruction_starts = std::move(instruction_starts);
    function.analysis_status = "legacy";
    return function;
}

/// Creates distinct historical prototype snapshots with complete parameter and ABI-storage evidence.
/// @param revision Integer suffix used to distinguish earlier revisions from the latest source snapshot.
/// @return Signature containing return type, calling convention, flags, documentation, and one stored parameter.
[[nodiscard]] core::FunctionSignature make_signature(std::uint32_t revision) {
    core::FunctionSignature signature;
    signature.comment = "legacy signature revision " + std::to_string(revision);
    if (revision == 3U)
        signature.comment += std::string{"|continued:\n"} + '\0' + "tail";
    signature.return_type = core::DataTypeId{"legacy-return-" + std::to_string(revision)};
    signature.return_storage.emplace_back("register", 0x20U + revision, 8U);
    signature.calling_convention = core::CallingConvention{"microsoft-x64", "windows-x64-v1"};
    signature.variadic = revision == 2U;
    signature.no_return = revision == 1U;
    signature.inline_hint = revision == 3U;
    signature.this_call = false;
    signature.source = "legacy-prototype-revision-" + std::to_string(revision);
    signature.parameters.push_back(
        core::FunctionParameter{"arg_" + std::to_string(revision),
                                core::DataTypeId{"legacy-argument-" + std::to_string(revision)},
                                {core::StorageLocation{"register", 1U, 8U}},
                                0U,
                                revision == 2U,
                                "parameter comment revision " + std::to_string(revision),
                                "parameter-stable-id"});
    return signature;
}

/// Creates one validated scalar descriptor referenced by a migration fixture's current signature.
/// @param type_id Stable descriptor identity that the current signature names.
/// @param name Display identifier retained in the immutable type payload.
/// @return Signed four-byte type descriptor with deterministic source metadata.
[[nodiscard]] core::DataTypeDescriptor make_data_type(std::string type_id, std::string name) {
    core::DataTypeDescriptor type;
    type.id = std::move(type_id);
    type.path = "/fixture/" + type.id;
    type.name = std::move(name);
    type.kind = core::DataTypeKind::signed_integer;
    type.size = 4U;
    type.alignment = 4U;
    type.signed_value = true;
    type.declaration = "int32_t";
    type.comment = "Current migration fixture descriptor";
    return type;
}

/// Recreates the production type hypothesis identity so migration tests can verify exact closure references.
/// @param resource_identity Stable artifact digest used to scope the imported descriptor.
/// @param type Complete current type descriptor whose canonical payload is retained.
/// @return Immutable DataType hypothesis with the production length-framed subject.
[[nodiscard]] core::HypothesisRecord expected_data_type_hypothesis(std::string_view resource_identity,
                                                                   const core::DataTypeDescriptor& type) {
    const auto subject =
        core::SubjectRef{"data-type.v1:" + std::to_string(resource_identity.size()) + ":" +
                         std::string{resource_identity} + ":" + std::to_string(type.id.size()) + ":" + type.id};
    return core::HypothesisRecord::create(
        core::HypothesisIdentity{"DataTypeHypothesis.v1",
                                 subject,
                                 core::events::encode_data_type(type),
                                 core::ScopeRef{"resource:" + std::string{resource_identity}},
                                 {}});
}

/// Creates an isolated project identity and artifact scope shared by one migration test.
/// @param project_id Stable test project identity.
/// @param directory Temporary event-log and projection directory.
/// @param artifact_id Stable artifact identity within the test project.
/// @param digest_character Repeated hexadecimal digit used as a valid deterministic artifact digest.
/// @return Project configuration with all migration identity inputs explicit.
[[nodiscard]] project::ProjectConfig make_config(std::string project_id, std::filesystem::path directory,
                                                 std::string artifact_id, char digest_character) {
    project::ProjectConfig config;
    config.id = core::ProjectId{std::move(project_id)};
    config.directory = std::move(directory);
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{std::move(artifact_id)}, "fixture.exe", "PE", "", 0, "test", "x86-64", true};
    config.primary_artifact.sha256 = std::string(64U, digest_character);
    return config;
}

/// Reads a complete project event history through the production append-only log reader.
/// @param config Project configuration whose event log is being inspected.
/// @return Ordered committed envelopes or the first event-log recovery/read diagnostic.
[[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
read_history(const project::ProjectConfig& config) {
    auto opened = event_store::AppendOnlyLog::open(config.directory / "events.log");
    if (!opened)
        return std::unexpected(opened.error());
    const auto history = (*opened)->read(config.id, core::Revision{1});
    (*opened)->close();
    if (!history)
        return std::unexpected(history.error());
    return history->events;
}

/// Opens one migrated project snapshot, runs its assertions, and closes workers before the next replay step.
/// @param config Durable project fixture whose current event head is being inspected.
/// @param inspect Assertions and reads that must share the facade opened at that snapshot.
void inspect_migration_project(const project::ProjectConfig& config,
                               const std::function<void(api::ProjectFacade&)>& inspect) {
    auto runtime = std::make_shared<project::RuntimeCore>();
    auto opened = api::ProjectFacade::open(runtime, config);
    if (!opened) {
        ADD_FAILURE() << opened.error().message;
        runtime->shutdown();
        return;
    }
    auto facade = std::move(*opened);
    inspect(*facade);
    facade->close();
    runtime->shutdown();
}

/// Writes a stable Markdown contract below the configured build report directory and compares its full source golden.
/// @param case_name Test-plan case slug used for the generated and fixed report filenames.
/// @param report Complete deterministic English report text for the scenario.
void compare_report(std::string_view case_name, const std::string& report) {
    const auto output = std::filesystem::path{RECODE_PROJECT_TEST_OUTPUT_DIR};
    std::error_code error;
    std::filesystem::create_directories(output, error);
    ASSERT_FALSE(error) << error.message();
    const auto generated_path = output / (std::string{case_name} + ".md");
    std::ofstream generated(generated_path, std::ios::binary | std::ios::trunc);
    ASSERT_TRUE(generated) << "Could not write generated report " << generated_path.string();
    generated.write(report.data(), static_cast<std::streamsize>(report.size()));
    generated.close();
    ASSERT_TRUE(generated) << "Could not finish generated report " << generated_path.string();

    const auto golden_path =
        std::filesystem::path{RECODE_PROJECT_TEST_SOURCE_DIR} / "reports" / (std::string{case_name} + ".md");
    // Migration reports are text contracts; text mode removes Git's Windows CRLF checkout conversion.
    std::ifstream golden(golden_path);
    ASSERT_TRUE(golden) << "Reviewed report baseline is missing: " << golden_path.string()
                        << "; generated report: " << generated_path.string();
    const std::string expected{std::istreambuf_iterator<char>{golden}, std::istreambuf_iterator<char>{}};
    EXPECT_EQ(report, expected) << "Complete migration report differs from its reviewed baseline. Generated report: "
                                << generated_path.string();
}

/// Counts and retains current-function migration manifests so tests can inspect the complete replay trace.
/// @param events Committed event sequence reconstructed from the project log.
/// @return Migration manifest envelopes in append order.
[[nodiscard]] std::vector<core::events::EventEnvelope>
migration_manifests(std::span<const core::events::EventEnvelope> events) {
    std::vector<core::events::EventEnvelope> result;
    for (const auto& event : events)
        if (event.event_type == "LegacyFunctionStateMigrationManifestRecorded")
            result.push_back(event);
    return result;
}

} // namespace

/// Verifies a rename after two earlier body revisions imports one exact current candidate and remains stable on replay.
TEST(ProjectRuntimeMigrationTest, CurrentFunctionMigrationImportsOnlyLatestSnapshotAcrossReopen) {
    const auto config = make_config("legacy-current-migration",
                                    std::filesystem::temp_directory_path() / "recode-legacy-current-migration",
                                    "migration-artifact", 'd');
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x1000U};
    const auto source_correlation = core::CorrelationId{"legacy-current-migration-seed"};
    const auto listing_a = make_instruction(entry, {0x55U, 0x48U});
    const auto listing_b = make_instruction(core::Address{entry.space, 0x1004U}, {0x89U, 0xe5U});
    auto revision_one = make_function("legacy-function-001", entry, 0x1001U, "old_name", {0x1000U});
    revision_one.signature = make_signature(1U);
    auto revision_two = make_function("legacy-function-001", entry, 0x1005U, "old_name", {0x1000U, 0x1004U});
    revision_two.signature = make_signature(2U);
    auto revision_three = make_function("legacy-function-001", entry, 0x1005U, "latest_name", {0x1000U, 0x1004U});
    revision_three.signature = make_signature(3U);
    const auto return_type = make_data_type("legacy-return-3", "signed_result");
    const auto parameter_type = make_data_type("legacy-argument-3", "signed_argument");
    const std::vector<core::events::EventDraft> source_events{
        core::events::listing_state_changed(config.id, listing_a, source_correlation),
        core::events::listing_state_changed(config.id, listing_b, source_correlation),
        core::events::type_state_changed(config.id, return_type, source_correlation),
        core::events::type_state_changed(config.id, parameter_type, source_correlation),
        core::events::function_state_changed(config.id, revision_one, source_correlation, "legacy-seed", "function-v1"),
        core::events::function_state_changed(config.id, revision_two, source_correlation, "legacy-seed", "function-v2"),
        core::events::function_state_changed(config.id, revision_three, source_correlation, "legacy-seed",
                                             "function-rename")};
    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    auto source_log = event_store::AppendOnlyLog::open(config.directory / "events.log");
    ASSERT_TRUE(source_log) << (source_log ? "" : source_log.error().message);
    const auto seeded = (*source_log)->append(config.id, source_events);
    ASSERT_TRUE(seeded) << (seeded ? "" : seeded.error().message);
    const auto source_revision = seeded->committed_revision.value;
    (*source_log)->close();
    source_log->reset();

    auto runtime = std::make_shared<project::RuntimeCore>();
    auto opened = api::ProjectFacade::open(runtime, config);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto facade = std::move(*opened);
    const auto entry_listing = facade->function_body_candidates_at(entry);
    ASSERT_EQ(entry_listing.candidates.size(), 1U);
    const auto candidate = entry_listing.candidates.front();
    EXPECT_TRUE(candidate.eligible);
    EXPECT_EQ(candidate.body.body_ranges, (std::vector<core::FunctionBodyAddressRange>{{0x1000U, 0x1006U}}));
    EXPECT_EQ(candidate.body.instruction_starts, (std::vector<std::uint64_t>{0x1000U, 0x1004U}));
    EXPECT_EQ(candidate.body.instruction_evidence,
              (std::vector<core::FunctionInstructionEvidence>{{0x1000U, {0x55U, 0x48U}}, {0x1004U, {0x89U, 0xe5U}}}));
    ASSERT_EQ(candidate.names.size(), 1U);
    EXPECT_TRUE(candidate.names.front().eligible);
    EXPECT_EQ(candidate.names.front().name, "latest_name");
    const auto prototype_subject = core::SubjectRef{
        "function-prototype.v1:" + core::function_body_subject(config.primary_artifact.sha256, entry).value()};
    const auto prototype_ids = facade->query()->hypothesis_query()->for_subject(prototype_subject);
    ASSERT_EQ(prototype_ids.size(), 1U) << "Earlier legacy prototype revisions must not become alternatives.";
    const auto migration_hypotheses = facade->query()->hypothesis_query();
    const auto prototype = migration_hypotheses->hypothesis(prototype_ids.front());
    ASSERT_TRUE(prototype);
    EXPECT_EQ(prototype->identity.kind, "FunctionPrototypeHypothesis.v1");
    const auto return_type_hypothesis = expected_data_type_hypothesis(config.primary_artifact.sha256, return_type);
    const auto parameter_type_hypothesis =
        expected_data_type_hypothesis(config.primary_artifact.sha256, parameter_type);
    auto expected_prototype_references =
        std::vector<core::HypothesisId>{candidate.id, return_type_hypothesis.id, parameter_type_hypothesis.id};
    std::ranges::sort(expected_prototype_references);
    EXPECT_EQ(prototype->identity.required_references, expected_prototype_references);
    for (const auto& [descriptor, expected] : std::array{std::pair{&return_type, &return_type_hypothesis},
                                                         std::pair{&parameter_type, &parameter_type_hypothesis}}) {
        const auto stored = migration_hypotheses->hypothesis(expected->id);
        ASSERT_TRUE(stored);
        EXPECT_EQ(stored->identity.kind, "DataTypeHypothesis.v1");
        EXPECT_EQ(stored->identity.subject, expected->identity.subject);
        EXPECT_EQ(stored->identity.payload_key, core::events::encode_data_type(*descriptor));
        const auto eligible_types = migration_hypotheses->eligible_hypotheses();
        EXPECT_NE(std::ranges::find(eligible_types, expected->id), eligible_types.end());
    }
    const auto prototype_fields = core::events::decode_fields(prototype->identity.payload_key);
    EXPECT_EQ(prototype_fields.at("payload_schema"), "function-prototype-hypothesis.v1");
    EXPECT_EQ(prototype_fields.at("comment"), std::string{"legacy signature revision 3|continued:\n"} + '\0' + "tail");
    EXPECT_EQ(prototype_fields.at("return_type"), "legacy-return-3");
    EXPECT_EQ(prototype_fields.at("type_reference_count"), "2");
    EXPECT_EQ(prototype_fields.at("type_reference.0.type_id"), "legacy-return-3");
    EXPECT_EQ(prototype_fields.at("type_reference.0.hypothesis_id"), return_type_hypothesis.id.value());
    EXPECT_EQ(prototype_fields.at("type_reference.0.state"), "resolved");
    EXPECT_EQ(prototype_fields.at("type_reference.1.type_id"), "legacy-argument-3");
    EXPECT_EQ(prototype_fields.at("type_reference.1.hypothesis_id"), parameter_type_hypothesis.id.value());
    EXPECT_EQ(prototype_fields.at("type_reference.1.state"), "resolved");
    EXPECT_EQ(prototype_fields.at("calling_convention"), "microsoft-x64");
    EXPECT_EQ(prototype_fields.at("compiler_spec_id"), "windows-x64-v1");
    EXPECT_EQ(prototype_fields.at("variadic"), "0");
    EXPECT_EQ(prototype_fields.at("no_return"), "0");
    EXPECT_EQ(prototype_fields.at("inline_hint"), "1");
    EXPECT_EQ(prototype_fields.at("this_call"), "0");
    EXPECT_EQ(prototype_fields.at("source"), "legacy-prototype-revision-3");
    EXPECT_EQ(prototype_fields.at("return_storage_count"), "1");
    EXPECT_EQ(prototype_fields.at("return_storage.0.space"), "register");
    EXPECT_EQ(prototype_fields.at("return_storage.0.offset"), "35");
    EXPECT_EQ(prototype_fields.at("return_storage.0.size"), "8");
    EXPECT_EQ(prototype_fields.at("parameter_count"), "1");
    EXPECT_EQ(prototype_fields.at("parameter.0.id"), "parameter-stable-id");
    EXPECT_EQ(prototype_fields.at("parameter.0.name"), "arg_3");
    EXPECT_EQ(prototype_fields.at("parameter.0.type"), "legacy-argument-3");
    EXPECT_EQ(prototype_fields.at("parameter.0.ordinal"), "0");
    EXPECT_EQ(prototype_fields.at("parameter.0.indirect"), "0");
    EXPECT_EQ(prototype_fields.at("parameter.0.comment"), "parameter comment revision 3");
    EXPECT_EQ(prototype_fields.at("parameter.0.storage_count"), "1");
    EXPECT_EQ(prototype_fields.at("parameter.0.storage.0.space"), "register");
    EXPECT_EQ(prototype_fields.at("parameter.0.storage.0.offset"), "1");
    EXPECT_EQ(prototype_fields.at("parameter.0.storage.0.size"), "8");
    const auto eligible_prototypes = migration_hypotheses->eligible_hypotheses();
    EXPECT_NE(std::ranges::find(eligible_prototypes, prototype->id), eligible_prototypes.end());
    const auto function = facade->query()->function_at(entry);
    ASSERT_TRUE(function);
    EXPECT_EQ(function->name, "latest_name");
    const auto inside_body = facade->query()->hypothesis_query()->function_body_candidates_containing(
        config.primary_artifact.sha256, core::Address{entry.space, 0x1001U});
    EXPECT_EQ(inside_body, (std::vector<core::HypothesisId>{candidate.id}));
    const auto first_migration_revision = facade->state().revision.value;
    facade->close();
    runtime->shutdown();
    facade.reset();
    runtime.reset();

    auto first_history_result = read_history(config);
    ASSERT_TRUE(first_history_result) << (first_history_result ? "" : first_history_result.error().message);
    const auto first_history = std::move(*first_history_result);
    const auto manifests = migration_manifests(first_history);
    ASSERT_EQ(manifests.size(), 1U);
    const auto fields = core::events::decode_fields(manifests.front().payload);
    EXPECT_EQ(fields.at("manifest_version"), "1");
    EXPECT_EQ(fields.at("reducer"), "legacy-current-function-import.v4");
    EXPECT_EQ(fields.at("source_revision"), std::to_string(source_revision));
    EXPECT_EQ(fields.at("import_status"), "complete");
    EXPECT_EQ(fields.at("authority.function_body"), "shadow");
    EXPECT_EQ(fields.at("authority.function_name"), "shadow");
    EXPECT_EQ(fields.at("authority.function_prototype"), "shadow");
    EXPECT_EQ(fields.at("authority.data_type"), "shadow");
    EXPECT_EQ(fields.at("mapping_count"), "1");
    EXPECT_EQ(fields.at("data_type_mapping_count"), "2");
    EXPECT_EQ(fields.at("unresolved_type_reference_count"), "0");
    EXPECT_EQ(fields.at("withdrawn_support_count"), "0");
    EXPECT_EQ(fields.at("skipped_count"), "0");
    EXPECT_EQ(fields.at("mapping.0.legacy_entity"), "legacy-function-001");
    EXPECT_EQ(fields.at("mapping.0.body_hypothesis"), candidate.id.value());
    EXPECT_EQ(fields.at("mapping.0.name_hypothesis"), candidate.names.front().id.value());
    EXPECT_EQ(fields.at("mapping.0.prototype_hypothesis"), prototype->id.value());
    EXPECT_EQ(fields.at("data_type_mapping.0.type_id"), "legacy-argument-3");
    EXPECT_EQ(fields.at("data_type_mapping.0.hypothesis"), parameter_type_hypothesis.id.value());
    EXPECT_EQ(fields.at("data_type_mapping.1.type_id"), "legacy-return-3");
    EXPECT_EQ(fields.at("data_type_mapping.1.hypothesis"), return_type_hypothesis.id.value());
    const auto migration_revision = first_history.back().global_sequence;

    auto reopened_runtime = std::make_shared<project::RuntimeCore>();
    auto reopened = api::ProjectFacade::open(reopened_runtime, config);
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    auto reopened_facade = std::move(*reopened);
    const auto replayed_listing = reopened_facade->function_body_candidates_at(entry);
    ASSERT_EQ(replayed_listing.candidates.size(), 1U);
    EXPECT_EQ(replayed_listing.candidates.front().id, candidate.id);
    ASSERT_EQ(replayed_listing.candidates.front().names.size(), 1U);
    EXPECT_EQ(replayed_listing.candidates.front().names.front().id, candidate.names.front().id);
    const auto replayed_prototype_ids = reopened_facade->query()->hypothesis_query()->for_subject(prototype_subject);
    EXPECT_EQ(replayed_prototype_ids, (std::vector<core::HypothesisId>{prototype->id}));
    const auto replayed_prototype = reopened_facade->query()->hypothesis_query()->hypothesis(prototype->id);
    ASSERT_TRUE(replayed_prototype);
    EXPECT_EQ(replayed_prototype->identity, prototype->identity);
    EXPECT_EQ(reopened_facade->state().revision.value, migration_revision);
    EXPECT_EQ(reopened_facade->state().revision.value, first_migration_revision);
    const auto replayed_revision = reopened_facade->state().revision.value;

    std::ostringstream report;
    report
        << "# MIG-01 / MIG-02 - Legacy current-function migration\n\n"
           "## 1. Scenario and contract\n\n"
           "A legacy function entity has three committed snapshots: an initial short body, a widened body, and a "
           "rename, each with a distinct signature. The shadow importer must materialize exactly the latest "
           "body/name/prototype interpretation, retain exact instruction bytes and ABI assignments, and replay "
           "deterministically. Historical snapshots remain history and do not become simultaneous alternatives. "
           "This test does not perform the per-kind authority cut.\n\n"
           "## 2. Inputs\n\n"
           "| Source sequence | Legacy event | Body end | Name / return type | Parameter type |\n"
           "|---:|---|---:|---|---|\n"
           "| 1-2 | ListingStateChanged | N/A | N/A | N/A |\n"
           "| 3-4 | TypeStateChanged | N/A | legacy-return-3 descriptor | legacy-argument-3 descriptor |\n"
           "| 5 | FunctionStateChanged | 0x1001 | old_name / legacy-return-1 | legacy-argument-1 |\n"
           "| 6 | FunctionStateChanged | 0x1005 | old_name / legacy-return-2 | legacy-argument-2 |\n"
           "| 7 | FunctionStateChanged | 0x1005 | latest_name / legacy-return-3 | legacy-argument-3 |\n\n"
           "Artifact identity uses the fixed fixture digest; code space is `ram`. Exact seeded bytes are `55 48` at "
           "`0x1000` and `89 e5` at `0x1004`. The importer selects only descriptors named by the current function "
           "snapshot and records exact type-hypothesis references in its prototype.\n\n"
           "## 3. Snapshot ledger\n\n"
           "| Step | Event head | State | Identity |\n|---|---:|---|---|\n| Seeded legacy history | "
        << source_revision
        << " | Three function revisions; two listing rows | `legacy-function-001` |\n| Shadow import | "
        << migration_revision << " | Candidate events and manifest committed | Body `" << candidate.id.value()
        << "` |\n| Reopened project | " << replayed_revision << " | Same IDs; no new event | Body `"
        << replayed_listing.candidates.front().id.value()
        << "` |\n\n"
           "## 4. Decoded CFG and matching High CFG\n\nNot applicable: migration preserves existing listing bytes and "
           "does not run a decompiler.\n\n"
           "## 5. DFG\n\nNot applicable: no data-flow graph is produced.\n\n"
           "## 6. Memory observations\n\nNot applicable: the fixture has no memory operations.\n\n"
           "## 7. Conditions and occurrences\n\nNot applicable: no branch or value conditions are inferred.\n\n"
           "## 8. Hypotheses and support graph\n\n"
           "| Role | ID | Payload or relation | Eligible |\n|---|---|---|---|\n| Current body | `"
        << candidate.id.value() << "` | `[0x1000, 0x1006)`; exact starts and bytes retained | yes |\n| Current name | `"
        << candidate.names.front().id.value()
        << "` | `latest_name`, owned by current body | yes |\n| Current prototype | `" << prototype->id.value()
        << "` | Return/parameter IDs, comments, flags, convention, and storage from revision 3; owned by current body "
           "| yes |\n| Return type | `"
        << return_type_hypothesis.id.value()
        << "` | Complete current signed integer descriptor | yes |\n| Parameter type | `"
        << parameter_type_hypothesis.id.value()
        << "` | Complete current signed integer descriptor | yes |\n\n"
           "The manifest records one function mapping, two direct type mappings, zero skipped or unresolved "
           "references, "
           "and `shadow` body/name/prototype/type authorities.\n\n"
           "## 9. SameType\n\nNot applicable: exact current descriptors are imported, but no cross-source equivalence "
           "relation "
           "is inferred.\n\n"
           "## 10. Recovered fields, layouts, prototypes, and tags\n\nOne current prototype is preserved as a "
           "body-owned hypothesis with exact ordered parameters, ABI storage, and mandatory direct return/parameter "
           "type references. Recursive type-graph linking, prototype resolution, fields, layouts, and tags remain "
           "pending.\n\n"
           "## 11. Resolution and selected outputs\n\nThe legacy compatibility query still returns `latest_name`. "
           "Candidate data is shadow-only; no hypothesis-backed compatibility resolver or writer cut is asserted.\n\n"
           "## 12. Query transcript\n\n"
           "| Query | Result |\n|---|---|\n| Exact-entry body candidates at `ram:0x1000` | 1 eligible candidate |\n| "
           "Candidate-owned names | 1 eligible name: `latest_name` |\n| Prototype subject candidates | 1 eligible "
           "revision-3 prototype |\n| Direct referenced types | 2 eligible descriptor hypotheses |\n| Prototype ABI "
           "storage | return register +0x23, argument register +0x1 |\n| "
           "Candidate evidence | Two exact instruction byte sequences |\n\n"
           "## 13. BEFORE / AFTER / DELTA\n\n"
           "| State | Body candidates | Names | Prototypes | DataTypes | Manifest |\n|---|---:|---|---|---|---|\n| "
           "Before import | 0 | "
           "0 | 0 | 0 | absent |\n| After import | 1 | latest_name | revision 3 | 2 current descriptors | complete, "
           "three mappings |\n| After reopen "
           "| "
           "1, same ID | latest_name, same ID | same revision-3 ID | unchanged; revision stable |\n\n"
           "Historical body/name/prototype snapshots were not imported as alternatives.\n\n"
           "## 14. Invariant and oracle results\n\n"
           "| Invariant | Expected | Observed |\n|---|---|---|\n| Current body interpretation count | 1 | 1 |\n| "
           "Body-end convention | half-open `0x1006` | half-open `0x1006` |\n| Exact decode evidence | both listing "
           "byte sequences | both preserved |\n| Prototype payload | all revision-3 signature fields | exact |\n| "
           "Mandatory prototype closure | body plus both current type IDs | exact |\n| "
           "Manifest mapping | source entity and two type IDs to current hypotheses | exact IDs match |\n| Replay "
           "identity and "
           "revision | "
           "unchanged | unchanged |\n| Historical alternatives | none imported | none present |\n";
    compare_report("legacy-current-function-migration", report.str());

    reopened_facade->close();
    reopened_runtime->shutdown();
    reopened_facade.reset();
    reopened_runtime.reset();
    std::filesystem::remove_all(config.directory, filesystem_error);
}

/// Verifies an older body/name-only reducer manifest upgrades once and imports its current prototype without rewriting
/// candidates.
TEST(ProjectRuntimeMigrationTest, PrototypeReducerUpgradeImportsOnlyTheMissingCurrentPrototype) {
    const auto config = make_config("legacy-prototype-upgrade",
                                    std::filesystem::temp_directory_path() / "recode-legacy-prototype-upgrade",
                                    "prototype-upgrade-artifact", 'f');
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x3200U};
    const auto source_correlation = core::CorrelationId{"legacy-prototype-upgrade-source"};
    const auto listing = make_instruction(entry, {0x48U, 0x89U});
    auto function = make_function("legacy-prototype-upgrade-function", entry, 0x3201U, "upgraded_name", {0x3200U});
    function.signature = make_signature(4U);
    const auto return_type = make_data_type("legacy-return-4", "upgrade_result");
    const auto parameter_type = make_data_type("legacy-argument-4", "upgrade_argument");
    const std::vector<core::events::EventDraft> source_events{
        core::events::listing_state_changed(config.id, listing, source_correlation),
        core::events::type_state_changed(config.id, return_type, source_correlation),
        core::events::type_state_changed(config.id, parameter_type, source_correlation),
        core::events::function_state_changed(config.id, function, source_correlation, "legacy-seed", "upgrade-source")};
    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    auto source_log = event_store::AppendOnlyLog::open(config.directory / "events.log");
    ASSERT_TRUE(source_log) << (source_log ? "" : source_log.error().message);
    const auto seeded = (*source_log)->append(config.id, source_events);
    ASSERT_TRUE(seeded) << (seeded ? "" : seeded.error().message);

    // Recreate the prior v1 body/name import so the test exercises an in-place reducer upgrade, not a fresh import.
    const std::string artifact_key = config.primary_artifact.sha256;
    const core::ScopeRef scope{"resource:" + artifact_key};
    core::FunctionBodyHypothesisPayload body_payload;
    body_payload.entry = entry;
    body_payload.body_ranges.push_back(core::FunctionBodyAddressRange{0x3200U, 0x3202U});
    body_payload.instruction_starts.push_back(0x3200U);
    body_payload.instruction_evidence.push_back(core::FunctionInstructionEvidence{0x3200U, {0x48U, 0x89U}});
    const auto encoded_body = core::encode_function_body_hypothesis_payload(body_payload);
    ASSERT_TRUE(encoded_body) << (encoded_body ? "" : encoded_body.error().message);
    const auto body = core::HypothesisRecord::create(core::HypothesisIdentity{
        "FunctionBodyHypothesis.v1", core::function_body_subject(artifact_key, entry), *encoded_body, scope, {}});
    const auto name =
        core::HypothesisRecord::create(core::HypothesisIdentity{"FunctionNameHypothesis.v1",
                                                                core::function_name_subject(artifact_key, entry),
                                                                "upgraded_name",
                                                                scope,
                                                                {body.id}});
    const auto producer_digest = core::hypothesis_digest_hex("legacy-current-function-import.v1");
    const auto decoder_digest = core::hypothesis_digest_hex("legacy-current-projection.v1");
    const auto body_recipe = core::DerivationRecord::create(
        body.id, "legacy-function-body.v1:producer:" + producer_digest + ":decoder:" + decoder_digest, {}, scope);
    const auto name_recipe = core::DerivationRecord::create(
        name.id, "legacy-function-name.v1:producer:" + producer_digest + ":decoder:" + decoder_digest, {body.id},
        scope);
    const auto body_activation = core::SupportActivationId{"legacy-analysis:v1:" + body_recipe.id.value()};
    const auto name_activation = core::SupportActivationId{"legacy-analysis:v1:" + name_recipe.id.value()};
    const auto body_record_event =
        core::events::hypothesis_recorded(config.id, body, source_correlation, "legacy-migration");
    const auto body_recipe_event =
        core::events::derivation_recorded(config.id, body_recipe, source_correlation, "legacy-migration");
    const auto body_activation_event = core::events::support_activated(config.id, body_recipe.id, body_activation,
                                                                       source_correlation, "legacy-migration");
    const auto name_record_event =
        core::events::hypothesis_recorded(config.id, name, source_correlation, "legacy-migration");
    const auto name_recipe_event =
        core::events::derivation_recorded(config.id, name_recipe, source_correlation, "legacy-migration");
    const auto name_activation_event = core::events::support_activated(config.id, name_recipe.id, name_activation,
                                                                       source_correlation, "legacy-migration");
    ASSERT_TRUE(body_record_event);
    ASSERT_TRUE(body_recipe_event);
    ASSERT_TRUE(body_activation_event);
    ASSERT_TRUE(name_record_event);
    ASSERT_TRUE(name_recipe_event);
    ASSERT_TRUE(name_activation_event);
    std::map<std::string, std::string> old_manifest_fields{
        {"manifest_version", "1"},
        {"reducer", "legacy-current-function-import.v1"},
        {"artifact_key", artifact_key},
        {"source_revision", std::to_string(seeded->committed_revision.value)},
        {"authority.function_body", "shadow"},
        {"authority.function_name", "shadow"},
        {"import_status", "complete"},
        {"mapping_count", "1"},
        {"skipped_count", "0"},
        {"mapping.0.legacy_entity", function.key.entity.value()},
        {"mapping.0.entry_space", entry.space.name()},
        {"mapping.0.entry_offset", std::to_string(entry.offset)},
        {"mapping.0.body_hypothesis", body.id.value()},
        {"mapping.0.name_hypothesis", name.id.value()}};
    const auto old_manifest_payload = core::events::encode_fields(old_manifest_fields);
    const auto old_manifest_digest = core::hypothesis_digest_hex(old_manifest_payload);
    const auto old_manifest_event =
        core::events::EventDraft{config.id,
                                 "project-migration",
                                 "function-state:" + artifact_key,
                                 std::string{project::legacy_function_migration_manifest_event_type},
                                 1,
                                 source_correlation,
                                 std::nullopt,
                                 "legacy-migration",
                                 "legacy-function-import.v1:" + old_manifest_digest,
                                 old_manifest_payload};
    const std::vector<core::events::EventDraft> old_shadow_events{
        *body_record_event, *body_recipe_event,     *body_activation_event, *name_record_event,
        *name_recipe_event, *name_activation_event, old_manifest_event};
    const auto old_shadow_commit = (*source_log)->append(config.id, old_shadow_events);
    ASSERT_TRUE(old_shadow_commit) << (old_shadow_commit ? "" : old_shadow_commit.error().message);
    (*source_log)->close();
    source_log->reset();
    const auto old_head = old_shadow_commit->committed_revision.value;

    auto runtime = std::make_shared<project::RuntimeCore>();
    auto opened = api::ProjectFacade::open(runtime, config);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto facade = std::move(*opened);
    const auto listing_after_upgrade = facade->function_body_candidates_at(entry);
    ASSERT_EQ(listing_after_upgrade.candidates.size(), 1U);
    EXPECT_EQ(listing_after_upgrade.candidates.front().id, body.id);
    ASSERT_EQ(listing_after_upgrade.candidates.front().names.size(), 1U);
    EXPECT_EQ(listing_after_upgrade.candidates.front().names.front().id, name.id);
    const auto prototype_subject =
        core::SubjectRef{"function-prototype.v1:" + core::function_body_subject(artifact_key, entry).value()};
    const auto prototype_ids = facade->query()->hypothesis_query()->for_subject(prototype_subject);
    ASSERT_EQ(prototype_ids.size(), 1U);
    const auto upgrade_hypotheses = facade->query()->hypothesis_query();
    const auto prototype = upgrade_hypotheses->hypothesis(prototype_ids.front());
    ASSERT_TRUE(prototype);
    const auto return_type_hypothesis = expected_data_type_hypothesis(artifact_key, return_type);
    const auto parameter_type_hypothesis = expected_data_type_hypothesis(artifact_key, parameter_type);
    auto expected_references =
        std::vector<core::HypothesisId>{body.id, return_type_hypothesis.id, parameter_type_hypothesis.id};
    std::ranges::sort(expected_references);
    EXPECT_EQ(prototype->identity.required_references, expected_references);
    const auto eligible_upgrade_hypotheses = upgrade_hypotheses->eligible_hypotheses();
    EXPECT_NE(std::ranges::find(eligible_upgrade_hypotheses, return_type_hypothesis.id),
              eligible_upgrade_hypotheses.end());
    EXPECT_NE(std::ranges::find(eligible_upgrade_hypotheses, parameter_type_hypothesis.id),
              eligible_upgrade_hypotheses.end());
    const auto upgraded_revision = facade->state().revision.value;
    facade->close();
    runtime->shutdown();
    facade.reset();
    runtime.reset();

    auto upgraded_history_result = read_history(config);
    ASSERT_TRUE(upgraded_history_result) << (upgraded_history_result ? "" : upgraded_history_result.error().message);
    const auto upgraded_history = std::move(*upgraded_history_result);
    const auto manifests = migration_manifests(upgraded_history);
    ASSERT_EQ(manifests.size(), 2U);
    EXPECT_EQ(core::events::decode_fields(manifests.front().payload).at("reducer"),
              "legacy-current-function-import.v1");
    const auto upgraded_fields = core::events::decode_fields(manifests.back().payload);
    EXPECT_EQ(upgraded_fields.at("reducer"), "legacy-current-function-import.v4");
    EXPECT_EQ(upgraded_fields.at("mapping.0.prototype_hypothesis"), prototype->id.value());
    EXPECT_EQ(upgraded_fields.at("data_type_mapping_count"), "2");
    EXPECT_EQ(upgraded_fields.at("unresolved_type_reference_count"), "0");
    EXPECT_EQ(upgraded_fields.at("withdrawn_support_count"), "0");
    EXPECT_EQ(upgraded_fields.at("import_status"), "complete");
    EXPECT_EQ(upgraded_history.back().global_sequence, upgraded_revision);
    ASSERT_EQ(upgraded_history.size() - manifests.front().global_sequence, 10U);
    const std::array<std::string_view, 10> upgrade_event_types{
        "HypothesisRecorded",         "DerivationRecorded",
        "HypothesisSupportActivated", "HypothesisRecorded",
        "DerivationRecorded",         "HypothesisSupportActivated",
        "HypothesisRecorded",         "DerivationRecorded",
        "HypothesisSupportActivated", project::legacy_function_migration_manifest_event_type};
    for (std::size_t index = 0; index < upgrade_event_types.size(); ++index)
        EXPECT_EQ(upgraded_history[manifests.front().global_sequence + index].event_type, upgrade_event_types[index]);

    auto reopened_runtime = std::make_shared<project::RuntimeCore>();
    auto reopened = api::ProjectFacade::open(reopened_runtime, config);
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    auto reopened_facade = std::move(*reopened);
    EXPECT_EQ(reopened_facade->state().revision.value, upgraded_revision);
    EXPECT_EQ(reopened_facade->query()->hypothesis_query()->for_subject(prototype_subject),
              (std::vector<core::HypothesisId>{prototype->id}));

    std::ostringstream report;
    report
        << "# MIG-08 - Legacy prototype reducer upgrade\n\n"
           "## 1. Scenario and contract\n\n"
           "A project already contains one complete body/name-only v1 shadow migration manifest while its current "
           "legacy function row includes a signature and two current DataType descriptors. The v4 reducer must notice "
           "the version change without a new source row, preserve the exact existing body/name candidates, import the "
           "current type and prototype closure, and commit the upgraded manifest atomically. A second reopen must be "
           "a no-op.\n\n"
           "## 2. Inputs\n\n"
           "The source snapshot is `legacy-prototype-upgrade-function` at `ram:0x3200`, body `[0x3200, 0x3202)`, "
           "with exact bytes `48 89`, name `upgraded_name`, signature revision 4, and present descriptors for both "
           "signature type IDs. The seeded v1 migration contains the same current body/name candidate IDs but no "
           "prototype or type mappings.\n\n"
           "## 3. Snapshot ledger\n\n"
           "| Step | Revision | State |\n|---|---:|---|\n| Seeded source and v1 import | "
        << old_head << " | One eligible body/name; prototype omitted by old reducer |\n| Reducer upgrade | "
        << upgraded_revision
        << " | Same body/name IDs plus current type/prototype closure and v4 manifest |\n| Reopen | "
        << reopened_facade->state().revision.value
        << " | Same prototype ID; no new events |\n\n"
           "## 4. Decoded CFG and matching High CFG\n\nNot applicable; migration does not run a decompiler.\n\n"
           "## 5. DFG\n\nNot applicable; no data-flow graph is produced.\n\n"
           "## 6. Memory observations\n\nNot applicable; the fixture has no memory operations.\n\n"
           "## 7. Conditions and occurrences\n\nNot applicable; no conditions are inferred.\n\n"
           "## 8. Hypotheses and support graph\n\n"
           "| Hypothesis | ID | Required owner |\n|---|---|---|\n| Existing body | `"
        << body.id.value() << "` | None |\n| Existing name | `" << name.id.value()
        << "` | current body |\n| Imported prototype | `" << prototype->id.value()
        << "` | current body plus both type hypotheses |\n| Return type | `" << return_type_hypothesis.id.value()
        << "` | exact descriptor |\n| Parameter type | `" << parameter_type_hypothesis.id.value()
        << "` | exact descriptor |\n\n"
           "The upgrade adds two descriptor records and their support, one prototype record and its body-premise "
           "recipe "
           "and activation, and a new manifest. It appends no body or name record.\n\n"
           "## 9. SameType\n\nNot applicable; exact type identities are linked, but no equivalence relation is "
           "inferred.\n\n"
           "## 10. Recovered fields, layouts, prototypes, and tags\n\nThe current function prototype is imported as a "
           "body-owned hypothesis with direct resolved type references. Recursive type relations, field/layout "
           "inference, "
           "and prototype resolution remain pending.\n\n"
           "## 11. Resolution and selected outputs\n\nThe legacy compatibility view is unchanged; no authority cut is "
           "claimed.\n\n"
           "## 12. Query transcript\n\nOne body candidate, one body-owned name, one eligible prototype, and two "
           "eligible type descriptors are visible after upgrade.\n\n"
           "## 13. BEFORE / AFTER / DELTA\n\n"
           "| State | Body | Name | Prototype | Types | Reducer |\n|---|---|---|---|---|---|\n| Before | existing | "
           "existing | "
           "absent | absent | v1 |\n| After | same ID | same ID | revision 4 | 2 current IDs | v4 |\n| Reopen | same "
           "ID | same ID | same ID | "
           "same IDs | v4, stable head |\n\n"
           "## 14. Invariant and oracle results\n\n"
           "| Invariant | Expected | Observed |\n|---|---|---|\n| Existing candidates rewritten | no | no new "
           "body/name events |\n| Prototype closure | body plus exact current type IDs | exact |\n| Migration event "
           "delta | 10 | "
           "six type events, three prototype events, and manifest |\n| Repeated open | no duplicate manifest | stable "
           "revision |\n";
    compare_report("legacy-prototype-reducer-upgrade", report.str());

    reopened_facade->close();
    reopened_runtime->shutdown();
    reopened_facade.reset();
    reopened_runtime.reset();
    std::filesystem::remove_all(config.directory, filesystem_error);
}

/// Verifies a v2 prototype is replaced by the v4 type closure and later type edits refresh only importer-owned support.
TEST(ProjectRuntimeMigrationTest, ReducerV4RefreshesTypeClosureAndWithdrawsSupersededImportSupport) {
    const auto config =
        make_config("legacy-type-refresh", std::filesystem::temp_directory_path() / "recode-legacy-type-refresh",
                    "type-refresh-artifact", 'a');
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x4200U};
    const core::CorrelationId source_correlation{"legacy-type-refresh-source"};
    const auto listing = make_instruction(entry, {0x48U, 0x89U});
    auto function = make_function("legacy-type-refresh-function", entry, 0x4201U, "refresh_name", {0x4200U});
    function.signature = make_signature(4U);
    const auto return_type = make_data_type("legacy-return-4", "refresh_result");
    const auto parameter_type = make_data_type("legacy-argument-4", "refresh_argument");
    const std::vector<core::events::EventDraft> source_events{
        core::events::listing_state_changed(config.id, listing, source_correlation),
        core::events::type_state_changed(config.id, return_type, source_correlation),
        core::events::type_state_changed(config.id, parameter_type, source_correlation),
        core::events::function_state_changed(config.id, function, source_correlation, "legacy-seed", "type-refresh")};
    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    auto source_log = event_store::AppendOnlyLog::open(config.directory / "events.log");
    ASSERT_TRUE(source_log) << (source_log ? "" : source_log.error().message);
    const auto source_commit = (*source_log)->append(config.id, source_events);
    ASSERT_TRUE(source_commit) << (source_commit ? "" : source_commit.error().message);

    // Seed the exact body/name rows and a representative v2 prototype whose support lacks type references.
    const std::string artifact_key = config.primary_artifact.sha256;
    const core::ScopeRef scope{"resource:" + artifact_key};
    core::FunctionBodyHypothesisPayload body_payload;
    body_payload.entry = entry;
    body_payload.body_ranges.push_back(core::FunctionBodyAddressRange{0x4200U, 0x4202U});
    body_payload.instruction_starts.push_back(0x4200U);
    body_payload.instruction_evidence.push_back(core::FunctionInstructionEvidence{0x4200U, {0x48U, 0x89U}});
    const auto encoded_body = core::encode_function_body_hypothesis_payload(body_payload);
    ASSERT_TRUE(encoded_body) << (encoded_body ? "" : encoded_body.error().message);
    const auto body = core::HypothesisRecord::create(core::HypothesisIdentity{
        "FunctionBodyHypothesis.v1", core::function_body_subject(artifact_key, entry), *encoded_body, scope, {}});
    const auto name =
        core::HypothesisRecord::create(core::HypothesisIdentity{"FunctionNameHypothesis.v1",
                                                                core::function_name_subject(artifact_key, entry),
                                                                "refresh_name",
                                                                scope,
                                                                {body.id}});
    const auto prototype_subject =
        core::SubjectRef{"function-prototype.v1:" + core::function_body_subject(artifact_key, entry).value()};
    const auto old_prototype = core::HypothesisRecord::create(
        core::HypothesisIdentity{"FunctionPrototypeHypothesis.v1",
                                 prototype_subject,
                                 core::events::encode_fields({{"payload_schema", "function-prototype-hypothesis.v1"},
                                                              {"return_type", function.signature->return_type.value()},
                                                              {"source", "legacy-v2-fixture"}}),
                                 scope,
                                 {body.id}});
    const auto producer_digest = core::hypothesis_digest_hex("legacy-current-function-import.v1");
    const auto decoder_digest = core::hypothesis_digest_hex("legacy-current-projection.v1");
    const auto body_recipe = core::DerivationRecord::create(
        body.id, "legacy-function-body.v1:producer:" + producer_digest + ":decoder:" + decoder_digest, {}, scope);
    const auto name_recipe = core::DerivationRecord::create(
        name.id, "legacy-function-name.v1:producer:" + producer_digest + ":decoder:" + decoder_digest, {body.id},
        scope);
    const auto old_prototype_recipe = core::DerivationRecord::create(
        old_prototype.id, "legacy-current-function-prototype-import.v1:" + body.id.value(), {body.id}, scope);
    const auto body_activation = core::SupportActivationId{"legacy-analysis:v1:" + body_recipe.id.value()};
    const auto name_activation = core::SupportActivationId{"legacy-analysis:v1:" + name_recipe.id.value()};
    const auto old_prototype_activation =
        core::SupportActivationId{"legacy-current-prototype:v1:" + old_prototype_recipe.id.value()};
    std::vector<core::events::EventDraft> old_shadow_events;
    for (const auto& record : std::array{body, name, old_prototype}) {
        const auto recorded =
            core::events::hypothesis_recorded(config.id, record, source_correlation, "legacy-migration");
        ASSERT_TRUE(recorded) << (recorded ? "" : recorded.error().message);
        old_shadow_events.push_back(*recorded);
    }
    for (const auto& recipe : std::array{body_recipe, name_recipe, old_prototype_recipe}) {
        const auto recorded =
            core::events::derivation_recorded(config.id, recipe, source_correlation, "legacy-migration");
        ASSERT_TRUE(recorded) << (recorded ? "" : recorded.error().message);
        old_shadow_events.push_back(*recorded);
    }
    for (const auto& [recipe, activation] :
         std::array{std::pair{&body_recipe, &body_activation}, std::pair{&name_recipe, &name_activation},
                    std::pair{&old_prototype_recipe, &old_prototype_activation}}) {
        const auto activated =
            core::events::support_activated(config.id, recipe->id, *activation, source_correlation, "legacy-migration");
        ASSERT_TRUE(activated) << (activated ? "" : activated.error().message);
        old_shadow_events.push_back(*activated);
    }
    const auto v2_manifest_fields =
        core::events::encode_fields({{"manifest_version", "1"},
                                     {"reducer", "legacy-current-function-import.v2"},
                                     {"artifact_key", artifact_key},
                                     {"source_revision", std::to_string(source_commit->committed_revision.value)},
                                     {"authority.function_body", "shadow"},
                                     {"authority.function_name", "shadow"},
                                     {"authority.function_prototype", "shadow"},
                                     {"import_status", "complete"},
                                     {"mapping_count", "1"},
                                     {"skipped_count", "0"},
                                     {"mapping.0.legacy_entity", function.key.entity.value()},
                                     {"mapping.0.entry_space", entry.space.name()},
                                     {"mapping.0.entry_offset", std::to_string(entry.offset)},
                                     {"mapping.0.body_hypothesis", body.id.value()},
                                     {"mapping.0.name_hypothesis", name.id.value()},
                                     {"mapping.0.prototype_hypothesis", old_prototype.id.value()}});
    const auto v2_manifest_digest = core::hypothesis_digest_hex(v2_manifest_fields);
    old_shadow_events.emplace_back(config.id, "project-migration", "function-state:" + artifact_key,
                                   std::string{project::legacy_function_migration_manifest_event_type}, 1,
                                   source_correlation, std::nullopt, "legacy-migration",
                                   "legacy-function-import.v2:" + v2_manifest_digest, v2_manifest_fields);
    const auto v2_commit = (*source_log)->append(config.id, old_shadow_events);
    ASSERT_TRUE(v2_commit) << (v2_commit ? "" : v2_commit.error().message);
    const auto v2_head = v2_commit->committed_revision.value;
    (*source_log)->close();
    source_log->reset();

    auto first_runtime = std::make_shared<project::RuntimeCore>();
    auto first_open = api::ProjectFacade::open(first_runtime, config);
    ASSERT_TRUE(first_open) << (first_open ? "" : first_open.error().message);
    auto first_facade = std::move(*first_open);
    const auto first_hypotheses = first_facade->query()->hypothesis_query();
    const auto type_record = expected_data_type_hypothesis(artifact_key, return_type);
    const auto parameter_record = expected_data_type_hypothesis(artifact_key, parameter_type);
    const auto first_prototype_ids = first_hypotheses->for_subject(prototype_subject);
    ASSERT_EQ(first_prototype_ids.size(), 2U);
    const auto first_prototype =
        std::ranges::find_if(first_prototype_ids, [&](const auto& id) { return id != old_prototype.id; });
    ASSERT_NE(first_prototype, first_prototype_ids.end());
    const auto first_prototype_record = first_hypotheses->hypothesis(*first_prototype);
    ASSERT_TRUE(first_prototype_record);
    auto first_expected_references = std::vector<core::HypothesisId>{body.id, type_record.id, parameter_record.id};
    std::ranges::sort(first_expected_references);
    EXPECT_EQ(first_prototype_record->identity.required_references, first_expected_references);
    const auto first_eligible = first_hypotheses->eligible_hypotheses();
    EXPECT_EQ(std::ranges::find(first_eligible, old_prototype.id), first_eligible.end());
    EXPECT_NE(std::ranges::find(first_eligible, *first_prototype), first_eligible.end());
    EXPECT_TRUE(first_hypotheses->active_activations_of(old_prototype_recipe.id).empty());
    const auto v4_revision = first_facade->state().revision.value;
    first_facade->close();
    first_runtime->shutdown();
    first_facade.reset();
    first_runtime.reset();

    auto updated_return_type = return_type;
    updated_return_type.name = "refreshed_result";
    updated_return_type.declaration = "signed_result_v2";
    updated_return_type.revision = 1U;
    const auto update_correlation = core::CorrelationId{"legacy-type-refresh-update"};
    const auto updated_type_event =
        core::events::type_state_changed(config.id, updated_return_type, update_correlation);
    auto update_log = event_store::AppendOnlyLog::open(config.directory / "events.log");
    ASSERT_TRUE(update_log) << (update_log ? "" : update_log.error().message);
    const auto type_update = (*update_log)->append(config.id, std::span{&updated_type_event, 1});
    ASSERT_TRUE(type_update) << (type_update ? "" : type_update.error().message);
    (*update_log)->close();
    update_log->reset();

    auto refreshed_runtime = std::make_shared<project::RuntimeCore>();
    auto refreshed_open = api::ProjectFacade::open(refreshed_runtime, config);
    ASSERT_TRUE(refreshed_open) << (refreshed_open ? "" : refreshed_open.error().message);
    auto refreshed_facade = std::move(*refreshed_open);
    const auto refreshed_hypotheses = refreshed_facade->query()->hypothesis_query();
    const auto updated_return_record = expected_data_type_hypothesis(artifact_key, updated_return_type);
    const auto return_type_ids = refreshed_hypotheses->for_subject(type_record.identity.subject);
    ASSERT_EQ(return_type_ids.size(), 2U);
    const auto refreshed_prototype_ids = refreshed_hypotheses->for_subject(prototype_subject);
    ASSERT_EQ(refreshed_prototype_ids.size(), 3U);
    std::optional<core::HypothesisRecord> refreshed_prototype;
    for (const auto& id : refreshed_prototype_ids) {
        const auto record = refreshed_hypotheses->hypothesis(id);
        ASSERT_TRUE(record);
        const auto fields = core::events::decode_fields(record->identity.payload_key);
        if (fields.contains("type_reference.0.hypothesis_id") &&
            fields.at("type_reference.0.hypothesis_id") == updated_return_record.id.value())
            refreshed_prototype = record;
    }
    ASSERT_TRUE(refreshed_prototype);
    auto refreshed_expected_references =
        std::vector<core::HypothesisId>{body.id, updated_return_record.id, parameter_record.id};
    std::ranges::sort(refreshed_expected_references);
    EXPECT_EQ(refreshed_prototype->identity.required_references, refreshed_expected_references);
    const auto refreshed_eligible = refreshed_hypotheses->eligible_hypotheses();
    EXPECT_NE(std::ranges::find(refreshed_eligible, updated_return_record.id), refreshed_eligible.end());
    EXPECT_EQ(std::ranges::find(refreshed_eligible, type_record.id), refreshed_eligible.end());
    EXPECT_NE(std::ranges::find(refreshed_eligible, refreshed_prototype->id), refreshed_eligible.end());
    EXPECT_EQ(std::ranges::find(refreshed_eligible, *first_prototype), refreshed_eligible.end());
    const auto first_prototype_derivation = core::DerivationRecord::create(
        *first_prototype, "legacy-current-function-prototype-import.v1:" + body.id.value(), {body.id}, scope);
    const auto old_type_derivation =
        core::DerivationRecord::create(type_record.id, "legacy-current-data-type-import.v1", {}, scope);
    EXPECT_TRUE(refreshed_hypotheses->active_activations_of(first_prototype_derivation.id).empty());
    EXPECT_TRUE(refreshed_hypotheses->active_activations_of(old_type_derivation.id).empty());
    const auto refreshed_revision = refreshed_facade->state().revision.value;
    refreshed_facade->close();
    refreshed_runtime->shutdown();
    refreshed_facade.reset();
    refreshed_runtime.reset();

    const auto history_result = read_history(config);
    ASSERT_TRUE(history_result) << (history_result ? "" : history_result.error().message);
    const auto history = std::move(*history_result);
    const auto manifests = migration_manifests(history);
    ASSERT_EQ(manifests.size(), 3U);
    EXPECT_EQ(core::events::decode_fields(manifests[0].payload).at("reducer"), "legacy-current-function-import.v2");
    EXPECT_EQ(core::events::decode_fields(manifests[1].payload).at("reducer"), "legacy-current-function-import.v4");
    const auto refreshed_fields = core::events::decode_fields(manifests.back().payload);
    EXPECT_EQ(refreshed_fields.at("reducer"), "legacy-current-function-import.v4");
    EXPECT_EQ(refreshed_fields.at("source_revision"), std::to_string(type_update->committed_revision.value));
    EXPECT_EQ(refreshed_fields.at("data_type_mapping_count"), "2");
    EXPECT_EQ(refreshed_fields.at("data_type_mapping.1.hypothesis"), updated_return_record.id.value());
    EXPECT_EQ(refreshed_fields.at("unresolved_type_reference_count"), "0");
    const auto before_close_head = history.back().global_sequence;
    EXPECT_EQ(before_close_head, refreshed_revision);
    EXPECT_LT(v2_head, v4_revision);
    EXPECT_LT(v4_revision, refreshed_revision);

    // Removing a descriptor must leave an explicit unresolved signature reference and retire its prior support.
    const auto removal_correlation = core::CorrelationId{"legacy-type-refresh-removal"};
    const auto removal_event = core::events::type_removed(config.id, return_type.id, removal_correlation);
    auto removal_log = event_store::AppendOnlyLog::open(config.directory / "events.log");
    ASSERT_TRUE(removal_log) << (removal_log ? "" : removal_log.error().message);
    const auto type_removal = (*removal_log)->append(config.id, std::span{&removal_event, 1});
    ASSERT_TRUE(type_removal) << (type_removal ? "" : type_removal.error().message);
    (*removal_log)->close();
    removal_log->reset();

    auto removed_runtime = std::make_shared<project::RuntimeCore>();
    auto removed_open = api::ProjectFacade::open(removed_runtime, config);
    ASSERT_TRUE(removed_open) << (removed_open ? "" : removed_open.error().message);
    auto removed_facade = std::move(*removed_open);
    const auto removed_hypotheses = removed_facade->query()->hypothesis_query();
    EXPECT_EQ(removed_hypotheses->for_subject(type_record.identity.subject).size(), 2U);
    const auto removed_prototype_ids = removed_hypotheses->for_subject(prototype_subject);
    ASSERT_EQ(removed_prototype_ids.size(), 4U);
    std::optional<core::HypothesisRecord> unresolved_prototype;
    for (const auto& id : removed_prototype_ids) {
        const auto record = removed_hypotheses->hypothesis(id);
        ASSERT_TRUE(record);
        const auto fields = core::events::decode_fields(record->identity.payload_key);
        if (fields.contains("type_reference.0.state") && fields.at("type_reference.0.state") == "missing")
            unresolved_prototype = record;
    }
    ASSERT_TRUE(unresolved_prototype);
    const auto unresolved_fields = core::events::decode_fields(unresolved_prototype->identity.payload_key);
    EXPECT_EQ(unresolved_fields.at("type_reference.0.hypothesis_id"), "");
    EXPECT_EQ(unresolved_fields.at("type_reference.1.state"), "resolved");
    auto unresolved_references = std::vector<core::HypothesisId>{body.id, parameter_record.id};
    std::ranges::sort(unresolved_references);
    EXPECT_EQ(unresolved_prototype->identity.required_references, unresolved_references);
    const auto removed_eligible = removed_hypotheses->eligible_hypotheses();
    EXPECT_EQ(std::ranges::find(removed_eligible, updated_return_record.id), removed_eligible.end());
    EXPECT_NE(std::ranges::find(removed_eligible, unresolved_prototype->id), removed_eligible.end());
    const auto updated_type_derivation =
        core::DerivationRecord::create(updated_return_record.id, "legacy-current-data-type-import.v1", {}, scope);
    const auto refreshed_prototype_derivation = core::DerivationRecord::create(
        refreshed_prototype->id, "legacy-current-function-prototype-import.v1:" + body.id.value(), {body.id}, scope);
    EXPECT_TRUE(removed_hypotheses->active_activations_of(updated_type_derivation.id).empty());
    EXPECT_TRUE(removed_hypotheses->active_activations_of(refreshed_prototype_derivation.id).empty());
    const auto removed_revision = removed_facade->state().revision.value;
    removed_facade->close();
    removed_runtime->shutdown();
    removed_facade.reset();
    removed_runtime.reset();

    const auto removal_history_result = read_history(config);
    ASSERT_TRUE(removal_history_result) << (removal_history_result ? "" : removal_history_result.error().message);
    const auto removal_history = std::move(*removal_history_result);
    const auto removal_manifests = migration_manifests(removal_history);
    ASSERT_EQ(removal_manifests.size(), 4U);
    const auto removed_fields = core::events::decode_fields(removal_manifests.back().payload);
    EXPECT_EQ(removed_fields.at("reducer"), "legacy-current-function-import.v4");
    EXPECT_EQ(removed_fields.at("source_revision"), std::to_string(type_removal->committed_revision.value));
    EXPECT_EQ(removed_fields.at("data_type_mapping_count"), "1");
    EXPECT_EQ(removed_fields.at("data_type_mapping.0.type_id"), "legacy-argument-4");
    EXPECT_EQ(removed_fields.at("unresolved_type_reference_count"), "1");
    EXPECT_EQ(removed_fields.at("withdrawn_support_count"), "2");
    EXPECT_EQ(removed_fields.at("import_status"), "partial");
    EXPECT_EQ(removal_history.back().global_sequence, removed_revision);

    auto final_runtime = std::make_shared<project::RuntimeCore>();
    auto final_open = api::ProjectFacade::open(final_runtime, config);
    ASSERT_TRUE(final_open) << (final_open ? "" : final_open.error().message);
    auto final_facade = std::move(*final_open);
    EXPECT_EQ(final_facade->state().revision.value, removed_revision);
    const auto final_history_result = read_history(config);
    ASSERT_TRUE(final_history_result) << (final_history_result ? "" : final_history_result.error().message);
    EXPECT_EQ(migration_manifests(*final_history_result).size(), 4U);

    std::ostringstream report;
    report
        << "# MIG-09 - Type-aware migration reducer refresh\n\n"
           "## 1. Scenario and contract\n\n"
           "A legacy v2 manifest already supports a body, name, and body-only prototype. The v4 importer must add "
           "the current descriptor closure, withdraw the superseded v2 prototype support, and later refresh the "
           "same type identity after a TypeStateChanged event. A later TypeRemoved event must leave the type ID "
           "explicitly unresolved and withdraw its old direct support. Stale type/prototype support must be withdrawn "
           "while the latest known closure remains eligible. Reopen after refresh must not append another manifest.\n\n"
           "## 2. Inputs\n\n"
           "The function is `legacy-type-refresh-function` at `ram:0x4200` with name `refresh_name`, one exact "
           "instruction (`48 89`), signature revision 4, and current `legacy-return-4` / `legacy-argument-4` "
           "descriptors. After v4 upgrade, the return descriptor changes name, declaration, and revision.\n\n"
           "## 3. Snapshot ledger\n\n"
           "| Step | Event head | State |\n|---|---:|---|\n| Seeded v2 source and manifest | "
        << v2_head << " | Body/name plus body-only prototype |\n| v4 closure upgrade | " << v4_revision
        << " | Two type hypotheses; body-owned prototype refreshed; old v2 support withdrawn |\n| Type edit and "
           "reimport | "
        << refreshed_revision
        << " | Updated return type/prototype eligible; prior import support withdrawn |\n| TypeRemoved and reimport | "
        << removed_revision
        << " | Return ID unresolved; removed type and old prototype supports inactive |\n| Reopen | "
        << final_facade->state().revision.value
        << " | Stable head and manifest count |\n\n"
           "## 4. Decoded CFG and matching High CFG\n\nNot applicable; migration preserves source bytes and does not "
           "decompile.\n\n"
           "## 5. DFG\n\nNot applicable.\n\n## 6. Memory observations\n\nNot applicable.\n\n"
           "## 7. Conditions and occurrences\n\nNot applicable.\n\n"
           "## 8. Hypotheses and support graph\n\nThe final prototype requires the current body, updated return "
           "descriptor, and unchanged parameter descriptor. The earlier v2 prototype and first v4 return/prototype "
           "assertions remain immutable history but are unsupported by this import after refresh.\n\n"
           "## 9. SameType\n\nNot inferred; stable type IDs are preserved as source identity, not equated across "
           "archives.\n\n"
           "## 10. Recovered fields, layouts, prototypes, and tags\n\nDirect current signature descriptors are "
           "imported "
           "and linked. Recursive field/layout relations and prototype resolution remain pending.\n\n"
           "## 11. Resolution and selected outputs\n\nThe compatibility view remains legacy-authoritative; no per-kind "
           "authority cut is asserted.\n\n"
           "## 12. Query transcript\n\nThe removed return-type subject retains two immutable IDs, neither eligible. "
           "The "
           "prototype subject retains four immutable IDs; its latest payload marks the return type missing, keeps the "
           "parameter type resolved, and remains body-owned.\n\n"
           "## 13. BEFORE / AFTER / DELTA\n\n"
           "| State | Types | Prototypes | Active stale support | Manifest |\n|---|---:|---:|---:|---:|\n"
           "| Before v4 | 0 | 1 body-only | not applicable | v2 |\n| After v4 | 2 | 2 total, 1 eligible | v2 withdrawn "
           "| v4 |\n"
           "| After type refresh | 3 total type IDs | 3 total, 1 eligible | prior type and prototype withdrawn | v4 |\n"
           "| After TypeRemoved | 3 historical IDs, 0 eligible return types | 4 total, 1 partial prototype eligible | "
           "removed type support withdrawn | v4 partial |\n"
           "| Reopen | unchanged | unchanged | unchanged | stable head |\n\n"
           "## 14. Invariant and oracle results\n\n"
           "| Invariant | Expected | Observed |\n|---|---|---|\n"
           "| Direct prototype closure | current body + current return and parameter types | exact |\n"
           "| Superseded importer support | withdrawn | stale type/prototype activation sets empty |\n"
           "| Type-event freshness | TypeStateChanged and TypeRemoved trigger reimport | both source revisions covered "
           "|\n"
           "| Missing direct type | unresolved in prototype and manifest | explicit missing state and partial status "
           "|\n"
           "| Repeated open | no new manifest | stable head; four manifests total |\n";
    compare_report("legacy-type-refresh-migration", report.str());

    final_facade->close();
    final_runtime->shutdown();
    final_facade.reset();
    final_runtime.reset();
    std::filesystem::remove_all(config.directory, filesystem_error);
}

/// Verifies recursive descriptor import, cycle termination, explicit nested holes, and stale-support ownership.
TEST(ProjectRuntimeMigrationTest, RecursiveTypeImportClosesCurrentGraphAndWithdrawsUnreachableTypes) {
    const auto config =
        make_config("legacy-recursive-types", std::filesystem::temp_directory_path() / "recode-legacy-recursive-types",
                    "recursive-type-artifact", '9');
    const auto artifact_key = config.primary_artifact.sha256;
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x5000U};
    core::DataTypeDescriptor recursive_node;
    recursive_node.id = "legacy-recursive-node";
    recursive_node.path = "/fixture/legacy-recursive-node";
    recursive_node.name = "recursive_node";
    recursive_node.kind = core::DataTypeKind::structure;
    recursive_node.size = 16U;
    recursive_node.alignment = 8U;
    recursive_node.declaration = "struct recursive_node";
    recursive_node.fields = {
        core::DataTypeField{"next", "next", "legacy-recursive-pointer", 0U, 8U, 0U, 0U, 0U,
                            "Recursive pointer returns to this descriptor."},
        core::DataTypeField{"value", "value", "legacy-leaf-scalar", 8U, 4U, 0U, 0U, 1U, "Nested scalar descriptor."},
        core::DataTypeField{"unknown", "unknown", "missing-nested-scalar", 12U, 4U, 0U, 0U, 2U,
                            "Intentionally absent child descriptor."}};
    core::DataTypeDescriptor recursive_pointer;
    recursive_pointer.id = "legacy-recursive-pointer";
    recursive_pointer.path = "/fixture/legacy-recursive-pointer";
    recursive_pointer.name = "recursive_node_pointer";
    recursive_pointer.kind = core::DataTypeKind::pointer;
    recursive_pointer.size = 8U;
    recursive_pointer.alignment = 8U;
    recursive_pointer.element_type = recursive_node.id;
    recursive_pointer.declaration = "recursive_node *";
    const auto leaf_type = make_data_type("legacy-leaf-scalar", "leaf_scalar");
    auto recursive_function = make_function("legacy-recursive-function", entry, 0x5001U, "recursive_name", {0x5000U});
    recursive_function.signature = make_signature(4U);
    recursive_function.signature->return_type = core::DataTypeId{recursive_node.id};
    recursive_function.signature->parameters.front().type = core::DataTypeId{recursive_pointer.id};

    const core::CorrelationId source_correlation{"legacy-recursive-type-source"};
    const std::vector<core::events::EventDraft> source_events{
        core::events::type_state_changed(config.id, recursive_node, source_correlation),
        core::events::type_state_changed(config.id, recursive_pointer, source_correlation),
        core::events::type_state_changed(config.id, leaf_type, source_correlation),
        core::events::listing_state_changed(config.id, make_instruction(entry, {0x48U, 0x8bU}), source_correlation),
        core::events::function_state_changed(config.id, recursive_function, source_correlation, "recursive-seed",
                                             "recursive-function-v1")};
    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    auto source_log = event_store::AppendOnlyLog::open(config.directory / "events.log");
    ASSERT_TRUE(source_log) << (source_log ? "" : source_log.error().message);
    const auto seeded = (*source_log)->append(config.id, source_events);
    ASSERT_TRUE(seeded) << (seeded ? "" : seeded.error().message);
    (*source_log)->close();
    source_log->reset();

    std::optional<core::HypothesisId> body_id;
    std::optional<core::HypothesisId> initial_node_id;
    std::optional<core::HypothesisId> initial_pointer_id;
    std::optional<core::HypothesisId> leaf_id;
    std::optional<core::HypothesisId> refreshed_node_id;
    std::optional<core::HypothesisId> final_prototype_id;
    std::optional<core::DerivationId> user_pointer_derivation;
    std::uint64_t first_revision = 0U;
    std::uint64_t second_revision = 0U;
    std::uint64_t third_revision = 0U;

    /// Checks that recursive closure walks the node/pointer cycle once and exposes the absent nested child.
    inspect_migration_project(config, [&](api::ProjectFacade& facade) {
        const auto candidates = facade.function_body_candidates_at(entry);
        ASSERT_EQ(candidates.candidates.size(), 1U);
        body_id = candidates.candidates.front().id;
        const auto query = facade.query()->hypothesis_query();
        const auto node_record = expected_data_type_hypothesis(artifact_key, recursive_node);
        const auto pointer_record = expected_data_type_hypothesis(artifact_key, recursive_pointer);
        const auto leaf_record = expected_data_type_hypothesis(artifact_key, leaf_type);
        initial_node_id = node_record.id;
        initial_pointer_id = pointer_record.id;
        leaf_id = leaf_record.id;
        for (const auto& record : {node_record, pointer_record, leaf_record}) {
            const auto candidate_ids = query->for_subject(record.identity.subject);
            ASSERT_EQ(candidate_ids.size(), 1U);
            EXPECT_EQ(candidate_ids.front(), record.id);
            const auto actual = query->hypothesis(record.id);
            ASSERT_TRUE(actual);
            EXPECT_EQ(actual->identity.payload_key, record.identity.payload_key);
        }
        auto missing_descriptor = make_data_type("missing-nested-scalar", "missing_nested_scalar");
        const auto missing_record = expected_data_type_hypothesis(artifact_key, missing_descriptor);
        EXPECT_TRUE(query->for_subject(missing_record.identity.subject).empty());

        const auto prototype_subject =
            core::SubjectRef{"function-prototype.v1:" + core::function_body_subject(artifact_key, entry).value()};
        const auto prototypes = query->for_subject(prototype_subject);
        ASSERT_EQ(prototypes.size(), 1U);
        const auto prototype = query->hypothesis(prototypes.front());
        ASSERT_TRUE(prototype);
        auto expected_references = std::vector<core::HypothesisId>{*body_id, node_record.id, pointer_record.id};
        std::ranges::sort(expected_references);
        EXPECT_EQ(prototype->identity.required_references, expected_references);
        const auto prototype_payload = core::events::decode_fields(prototype->identity.payload_key);
        EXPECT_EQ(prototype_payload.at("type_reference.0.state"), "resolved");
        EXPECT_EQ(prototype_payload.at("type_reference.1.state"), "resolved");
        first_revision = facade.state().revision.value;
    });
    ASSERT_TRUE(body_id);
    ASSERT_TRUE(initial_node_id);
    ASSERT_TRUE(initial_pointer_id);
    ASSERT_TRUE(leaf_id);
    auto first_history_result = read_history(config);
    ASSERT_TRUE(first_history_result) << (first_history_result ? "" : first_history_result.error().message);
    auto manifests = migration_manifests(*first_history_result);
    ASSERT_EQ(manifests.size(), 1U);
    auto manifest_fields = core::events::decode_fields(manifests.front().payload);
    EXPECT_EQ(manifest_fields.at("reducer"), "legacy-current-function-import.v4");
    EXPECT_EQ(manifest_fields.at("data_type_mapping_count"), "3");
    EXPECT_EQ(manifest_fields.at("unresolved_type_reference_count"), "1");
    EXPECT_EQ(manifest_fields.at("unresolved_type.0.type_id"), "missing-nested-scalar");
    EXPECT_EQ(manifest_fields.at("import_status"), "partial");

    auto complete_node = recursive_node;
    complete_node.fields.pop_back();
    complete_node.revision = 1U;
    const auto node_update =
        core::events::type_state_changed(config.id, complete_node, core::CorrelationId{"recursive-node-repaired"});
    auto update_log = event_store::AppendOnlyLog::open(config.directory / "events.log");
    ASSERT_TRUE(update_log) << (update_log ? "" : update_log.error().message);
    const auto updated = (*update_log)->append(config.id, std::span{&node_update, 1});
    ASSERT_TRUE(updated) << (updated ? "" : updated.error().message);
    (*update_log)->close();
    update_log->reset();

    /// Checks that resolving one missing child replaces the node claim and returns the graph to complete status.
    inspect_migration_project(config, [&](api::ProjectFacade& facade) {
        const auto query = facade.query()->hypothesis_query();
        const auto old_node_derivation = core::DerivationRecord::create(
            *initial_node_id, "legacy-current-data-type-import.v1", {}, core::ScopeRef{"resource:" + artifact_key});
        const auto current_node_record = expected_data_type_hypothesis(artifact_key, complete_node);
        refreshed_node_id = current_node_record.id;
        const auto node_ids =
            query->for_subject(expected_data_type_hypothesis(artifact_key, recursive_node).identity.subject);
        ASSERT_EQ(node_ids.size(), 2U);
        const auto eligible = query->eligible_hypotheses();
        EXPECT_EQ(std::ranges::find(eligible, *initial_node_id), eligible.end());
        EXPECT_NE(std::ranges::find(eligible, current_node_record.id), eligible.end());
        EXPECT_NE(std::ranges::find(eligible, *initial_pointer_id), eligible.end());
        EXPECT_NE(std::ranges::find(eligible, *leaf_id), eligible.end());
        EXPECT_TRUE(query->active_activations_of(old_node_derivation.id).empty());
        second_revision = facade.state().revision.value;
    });
    ASSERT_TRUE(refreshed_node_id);
    const auto second_history_result = read_history(config);
    ASSERT_TRUE(second_history_result) << (second_history_result ? "" : second_history_result.error().message);
    manifests = migration_manifests(*second_history_result);
    ASSERT_EQ(manifests.size(), 2U);
    manifest_fields = core::events::decode_fields(manifests.back().payload);
    EXPECT_EQ(manifest_fields.at("data_type_mapping_count"), "3");
    EXPECT_EQ(manifest_fields.at("unresolved_type_reference_count"), "0");
    EXPECT_FALSE(manifest_fields.contains("unresolved_type.0.type_id"));
    EXPECT_EQ(manifest_fields.at("import_status"), "complete");

    auto current_function = recursive_function;
    current_function.signature->return_type = core::DataTypeId{leaf_type.id};
    current_function.signature->parameters.front().type = core::DataTypeId{leaf_type.id};
    current_function.signature->comment = "Current signature no longer names the recursive graph.";
    const auto type_independent_evidence = core::CorrelationId{"independent-pointer-evidence"};
    const auto pointer_derivation = core::DerivationRecord::create(*initial_pointer_id, "user-type-evidence.v1", {},
                                                                   core::ScopeRef{"resource:" + artifact_key});
    user_pointer_derivation = pointer_derivation.id;
    const core::SupportActivationId user_pointer_activation{"user-type-evidence:recursive-pointer"};
    const auto pointer_recorded = core::events::derivation_recorded(config.id, pointer_derivation,
                                                                    type_independent_evidence, "migration-test-user");
    ASSERT_TRUE(pointer_recorded) << (pointer_recorded ? "" : pointer_recorded.error().message);
    const auto pointer_supported = core::events::support_activated(
        config.id, pointer_derivation.id, user_pointer_activation, type_independent_evidence, "migration-test-user");
    ASSERT_TRUE(pointer_supported) << (pointer_supported ? "" : pointer_supported.error().message);
    const auto function_update = core::events::function_state_changed(
        config.id, current_function, core::CorrelationId{"recursive-signature-updated"}, "recursive-seed",
        "recursive-function-v2");
    std::array source_updates{*pointer_recorded, *pointer_supported, function_update};
    auto signature_log = event_store::AppendOnlyLog::open(config.directory / "events.log");
    ASSERT_TRUE(signature_log) << (signature_log ? "" : signature_log.error().message);
    const auto signature_changed = (*signature_log)->append(config.id, source_updates);
    ASSERT_TRUE(signature_changed) << (signature_changed ? "" : signature_changed.error().message);
    (*signature_log)->close();
    signature_log->reset();

    /// Checks that signature change retires old reachable imports but preserves independent pointer support.
    inspect_migration_project(config, [&](api::ProjectFacade& facade) {
        const auto query = facade.query()->hypothesis_query();
        const auto node_subject = expected_data_type_hypothesis(artifact_key, recursive_node).identity.subject;
        const auto pointer_subject = expected_data_type_hypothesis(artifact_key, recursive_pointer).identity.subject;
        const auto node_ids = query->for_subject(node_subject);
        const auto pointer_ids = query->for_subject(pointer_subject);
        ASSERT_EQ(node_ids.size(), 2U);
        ASSERT_EQ(pointer_ids.size(), 1U);
        const auto eligible = query->eligible_hypotheses();
        EXPECT_EQ(std::ranges::find(eligible, node_ids.front()), eligible.end());
        EXPECT_EQ(std::ranges::find(eligible, node_ids.back()), eligible.end());
        EXPECT_NE(std::ranges::find(eligible, *initial_pointer_id), eligible.end());
        const auto pointer_derivation_after = query->derivation(*user_pointer_derivation);
        ASSERT_TRUE(pointer_derivation_after);
        const auto pointer_activations = query->active_activations_of(*user_pointer_derivation);
        EXPECT_EQ(pointer_activations, (std::vector<core::SupportActivationId>{user_pointer_activation}));
        const auto migration_pointer_derivation = core::DerivationRecord::create(
            *initial_pointer_id, "legacy-current-data-type-import.v1", {}, core::ScopeRef{"resource:" + artifact_key});
        EXPECT_TRUE(query->active_activations_of(migration_pointer_derivation.id).empty());

        const auto prototype_subject =
            core::SubjectRef{"function-prototype.v1:" + core::function_body_subject(artifact_key, entry).value()};
        const auto prototypes = query->for_subject(prototype_subject);
        ASSERT_EQ(prototypes.size(), 3U);
        const auto leaf_record = expected_data_type_hypothesis(artifact_key, leaf_type);
        std::optional<core::HypothesisRecord> selected_prototype;
        auto expected_references = std::vector<core::HypothesisId>{*body_id, leaf_record.id};
        std::ranges::sort(expected_references);
        for (const auto& prototype_id : prototypes) {
            const auto record = query->hypothesis(prototype_id);
            ASSERT_TRUE(record);
            if (record->identity.required_references == expected_references)
                selected_prototype = *record;
        }
        ASSERT_TRUE(selected_prototype);
        final_prototype_id = selected_prototype->id;
        EXPECT_NE(std::ranges::find(eligible, selected_prototype->id), eligible.end());
        for (const auto& prototype_id : prototypes)
            if (prototype_id != selected_prototype->id) {
                const auto prior_derivation = core::DerivationRecord::create(
                    prototype_id, "legacy-current-function-prototype-import.v1:" + body_id->value(), {*body_id},
                    core::ScopeRef{"resource:" + artifact_key});
                EXPECT_TRUE(query->active_activations_of(prior_derivation.id).empty());
            }
        third_revision = facade.state().revision.value;
    });
    ASSERT_TRUE(final_prototype_id);

    const auto third_history_result = read_history(config);
    ASSERT_TRUE(third_history_result) << (third_history_result ? "" : third_history_result.error().message);
    const auto third_history = std::move(*third_history_result);
    manifests = migration_manifests(third_history);
    ASSERT_EQ(manifests.size(), 3U);
    manifest_fields = core::events::decode_fields(manifests.back().payload);
    EXPECT_EQ(manifest_fields.at("data_type_mapping_count"), "1");
    EXPECT_EQ(manifest_fields.at("data_type_mapping.0.type_id"), leaf_type.id);
    EXPECT_EQ(manifest_fields.at("withdrawn_support_count"), "3");
    EXPECT_EQ(manifest_fields.at("import_status"), "complete");
    EXPECT_EQ(third_history.back().global_sequence, third_revision);
    EXPECT_LT(first_revision, second_revision);
    EXPECT_LT(second_revision, third_revision);

    /// Confirms another open does not rewrite a completed recursive type refresh.
    inspect_migration_project(
        config, [&](api::ProjectFacade& facade) { EXPECT_EQ(facade.state().revision.value, third_revision); });
    const auto stable_history = read_history(config);
    ASSERT_TRUE(stable_history) << (stable_history ? "" : stable_history.error().message);
    EXPECT_EQ(migration_manifests(*stable_history).size(), 3U);
    std::error_code remove_error;
    std::filesystem::remove_all(config.directory, remove_error);
    EXPECT_FALSE(remove_error) << remove_error.message();

    std::ostringstream report;
    report
        << "# MIG-10 - Recursive current DataType closure\n\n"
           "## 1. Scenario and contract\n\n"
           "A current function signature reaches a structure whose field references a pointer back to the same "
           "structure, a scalar child, and one deliberately missing child. Import must terminate on the cycle, "
           "record each reachable descriptor once, and name the unresolved child. A later type edit resolves the "
           "hole. A signature edit then makes the recursive nodes unreachable; migration support is withdrawn "
           "while independent support for the pointer remains live.\n\n"
           "## 2. Source descriptor graph\n\n"
           "| Source node | Reference | Expected handling |\n|---|---|---|\n"
           "| `legacy-recursive-node` | `legacy-recursive-pointer` field; `legacy-leaf-scalar` field; "
           "`missing-nested-scalar` field | Import node, pointer, and leaf; preserve missing ID in manifest |\n"
           "| `legacy-recursive-pointer` | `element_type=legacy-recursive-node` | Stop at visited node; no duplicate "
           "candidate |\n"
           "| Signature | Return node; parameter pointer | Prototype requires exact direct type hypotheses and body "
           "|\n\n"
           "## 3. Replay ledger\n\n"
           "| State | Revision | Mapped types | Unresolved IDs | Status |\n|---|---:|---:|---|---|\n"
           "| Initial import | "
        << first_revision << " | 3 | `missing-nested-scalar` | partial |\n| Type edit resolves field | "
        << second_revision << " | 3 | none | complete |\n| Signature drops recursive graph | " << third_revision
        << " | 1 | none | complete |\n| Stable reopen | " << third_revision
        << " | 1 | none | unchanged |\n\n"
           "## 4. Decoded CFG and matching High CFG\n\nNot applicable: this import validates source bytes but does not "
           "decompile the function.\n\n"
           "## 5. DFG\n\nNot applicable: no data-flow graph is produced.\n\n"
           "## 6. Memory observations\n\nNot applicable: the fixture contains no memory observations.\n\n"
           "## 7. Conditions and occurrences\n\nNot applicable: the type graph has no conditional evidence.\n\n"
           "## 8. Hypotheses and support graph\n\n"
           "| Role | Hypothesis ID | Initial state | After type repair | After signature edit |\n"
           "|---|---|---|---|---|\n"
           "| Function body | `"
        << body_id->value() << "` | eligible | eligible | eligible |\n| Recursive node, original | `"
        << initial_node_id->value() << "` | eligible | unsupported | unsupported |\n| Recursive node, repaired | `"
        << refreshed_node_id->value() << "` | absent | eligible | unsupported |\n| Recursive pointer | `"
        << initial_pointer_id->value() << "` | eligible | eligible | user-supported |\n| Nested scalar leaf | `"
        << leaf_id->value() << "` | eligible | eligible | eligible |\n| Current prototype | `"
        << final_prototype_id->value()
        << "` | absent | absent | eligible; body + leaf references |\n| Unresolved child | `missing-nested-scalar` | "
           "no candidate | resolved by source edit | not referenced |\n\n"
           "The final function signature names only the leaf descriptor. The previous prototype IDs remain immutable, "
           "but the importer-owned activation for each is withdrawn.\n\n"
           "## 9. SameType\n\nNot inferred: descriptor references preserve declared type IDs and do not assert "
           "equality between types.\n\n"
           "## 10. Recovered fields, layouts, prototypes, and tags\n\n"
           "| Object | Result |\n|---|---|\n"
           "| Descriptor payloads | Full current node, pointer, and leaf snapshots retained |\n"
           "| Prototype direct closure, initial | Body + recursive node + recursive pointer |\n"
           "| Prototype direct closure, final | Body + leaf scalar |\n"
           "| Inferred StructField/SameType/layout/tag hypotheses | none; the adapter only imports descriptors |\n\n"
           "## 11. Resolution and selected outputs\n\n"
           "The compatibility function snapshot remains legacy-authoritative. No per-kind authority cut or coherent "
           "prototype resolver is asserted.\n\n"
           "## 12. Query transcript\n\n"
           "| Snapshot | Type candidates | Prototype candidates | Key query result |\n|---|---:|---:|---|\n"
           "| Initial | 3 eligible | 1 eligible | Nested missing ID appears only in the partial manifest |\n"
           "| Repaired | 4 total, latest node/pointer/leaf eligible | 2 total, latest eligible | Missing ID cleared |\n"
           "| Signature update | 4 total, node unsupported and pointer independently supported | 3 total, latest "
           "eligible | "
           "Manifest contains only leaf mapping |\n\n"
           "## 13. BEFORE / AFTER / DELTA\n\n"
           "| Change | Immutable history | Support and current manifest |\n|---|---|---|\n"
           "| Initial import | Node/pointer/leaf hypotheses | 3 type mappings; 1 unresolved child; partial |\n"
           "| Remove missing field | Original and repaired node IDs both retained | Original node and first prototype "
           "support withdrawn; complete |\n"
           "| Change signature to leaf | Both node IDs, pointer, and prior prototypes retained | 3 importer "
           "activations withdrawn; independent pointer activation preserved |\n"
           "| Stable reopen | Same three manifests | No duplicate candidate or event |\n\n"
           "## 14. Invariant and oracle results\n\n"
           "| Invariant | Expected | Observed |\n|---|---|---|\n"
           "| Recursive cycle terminates | Each reachable descriptor mapped once | 3 mappings |\n"
           "| Missing nested child is explicit | ID recorded and status partial | `missing-nested-scalar` |\n"
           "| Type repair triggers reimport | Missing ID removed | Complete v4 manifest |\n"
           "| Unreachable prior imports are retracted | Importer tags removed | 3 withdrawals; prior prototypes "
           "inactive |\n"
           "| Independent support is preserved | User tag remains | Pointer eligible through user recipe |\n"
           "| Repeated open is event-stable | No new manifest | Three manifests remain |\n";
    compare_report("legacy-recursive-type-closure", report.str());
}

/// Proves the current-state importer is insensitive to source event ordering and keeps manifest rows canonical.
TEST(ProjectRuntimeMigrationTest, CurrentImportTraceIsStableAcrossSourceEventOrder) {
    const auto forward_config =
        make_config("legacy-migration-order", std::filesystem::temp_directory_path() / "recode-migration-order-forward",
                    "migration-order-artifact", 'f');
    auto reverse_config = forward_config;
    reverse_config.directory = std::filesystem::temp_directory_path() / "recode-migration-order-reverse";
    const core::Address first_entry{core::AddressSpaceId{"ram"}, 0x3000U};
    const core::Address second_entry{core::AddressSpaceId{"ram"}, 0x3100U};
    auto first_function = make_function("migration-order-first", first_entry, 0x3001U, "first_ordered_name", {0x3000U});
    first_function.signature = make_signature(1U);
    auto second_function =
        make_function("migration-order-second", second_entry, 0x3101U, "second_ordered_name", {0x3100U});
    second_function.signature = make_signature(2U);
    const auto first_return = make_data_type("legacy-return-1", "first_return_type");
    const auto first_parameter = make_data_type("legacy-argument-1", "first_parameter_type");
    const auto second_return = make_data_type("legacy-return-2", "second_return_type");
    const auto second_parameter = make_data_type("legacy-argument-2", "second_parameter_type");
    const auto source_correlation = core::CorrelationId{"migration-order-source"};
    const std::vector<core::events::EventDraft> source_events{
        core::events::type_state_changed(forward_config.id, first_return, source_correlation),
        core::events::type_state_changed(forward_config.id, first_parameter, source_correlation),
        core::events::type_state_changed(forward_config.id, second_return, source_correlation),
        core::events::type_state_changed(forward_config.id, second_parameter, source_correlation),
        core::events::listing_state_changed(forward_config.id, make_instruction(first_entry, {0x48U, 0x89U}),
                                            source_correlation),
        core::events::listing_state_changed(forward_config.id, make_instruction(second_entry, {0x48U, 0x8bU}),
                                            source_correlation),
        core::events::function_state_changed(forward_config.id, first_function, source_correlation, "migration-seed",
                                             "order-first-function"),
        core::events::function_state_changed(forward_config.id, second_function, source_correlation, "migration-seed",
                                             "order-second-function")};
    using TraceRow = std::vector<std::string>;
    std::vector<TraceRow> forward_trace;
    std::vector<TraceRow> reverse_trace;

    /// Opens one independently seeded project and captures exact migration records plus candidate query results.
    const auto capture_trace = [&](const project::ProjectConfig& config, bool reverse_source_order,
                                   std::vector<TraceRow>& trace) -> void {
        std::error_code filesystem_error;
        std::filesystem::remove_all(config.directory, filesystem_error);
        ASSERT_FALSE(filesystem_error) << filesystem_error.message();
        auto seed_events = source_events;
        if (reverse_source_order)
            std::ranges::reverse(seed_events);
        auto source_log = event_store::AppendOnlyLog::open(config.directory / "events.log");
        ASSERT_TRUE(source_log) << (source_log ? "" : source_log.error().message);
        const auto seeded = (*source_log)->append(config.id, seed_events);
        ASSERT_TRUE(seeded) << (seeded ? "" : seeded.error().message);
        (*source_log)->close();
        source_log->reset();

        auto runtime = std::make_shared<project::RuntimeCore>();
        auto opened = api::ProjectFacade::open(runtime, config);
        ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
        auto facade = std::move(*opened);
        std::vector<TraceRow> candidate_rows;
        for (const auto& entry : {first_entry, second_entry}) {
            const auto listing = facade->function_body_candidates_at(entry);
            EXPECT_EQ(listing.candidates.size(), 1U);
            for (const auto& candidate : listing.candidates) {
                candidate_rows.push_back({"candidate", entry.space.name(), std::to_string(entry.offset),
                                          candidate.id.value(), candidate.eligible ? "eligible" : "unsupported"});
                for (const auto& name : candidate.names)
                    candidate_rows.push_back({"name", entry.space.name(), std::to_string(entry.offset), name.id.value(),
                                              name.name, name.eligible ? "eligible" : "unsupported"});
            }
        }
        facade->close();
        runtime->shutdown();
        facade.reset();
        runtime.reset();

        const auto history = read_history(config);
        ASSERT_TRUE(history) << (history ? "" : history.error().message);
        std::size_t manifest_count = 0;
        for (const auto& event : *history) {
            if (event.global_sequence <= source_events.size())
                continue;
            trace.push_back({"event", event.event_id.value(), event.event_type, event.aggregate_kind,
                             event.aggregate_id, event.idempotency_key, event.payload});
            manifest_count += event.event_type == "LegacyFunctionStateMigrationManifestRecorded" ? 1U : 0U;
        }
        EXPECT_EQ(manifest_count, 1U);
        trace.insert(trace.end(), candidate_rows.begin(), candidate_rows.end());
        std::filesystem::remove_all(config.directory, filesystem_error);
        EXPECT_FALSE(filesystem_error) << filesystem_error.message();
    };

    capture_trace(forward_config, false, forward_trace);
    capture_trace(reverse_config, true, reverse_trace);
    ASSERT_FALSE(forward_trace.empty());
    ASSERT_FALSE(reverse_trace.empty());
    EXPECT_EQ(forward_trace, reverse_trace);
    EXPECT_EQ(std::ranges::count_if(forward_trace,
                                    [](const auto& row) { return !row.empty() && row.front() == "candidate"; }),
              2);
    EXPECT_EQ(
        std::ranges::count_if(forward_trace, [](const auto& row) { return !row.empty() && row.front() == "name"; }), 2);
    std::vector<std::string> observed_names;
    for (const auto& row : forward_trace)
        if (row.size() == 6U && row.front() == "name")
            observed_names.push_back(row[4]);
    std::ranges::sort(observed_names);
    EXPECT_EQ(observed_names, (std::vector<std::string>{"first_ordered_name", "second_ordered_name"}));

    // Length framing keeps the report digest unambiguous when payload fields contain separators or embedded NULs.
    std::string framed_trace;
    for (const auto& row : forward_trace) {
        for (const auto& field : row)
            framed_trace += std::to_string(field.size()) + ":" + field;
        framed_trace.push_back('\n');
    }
    const auto trace_digest = core::hypothesis_digest_hex(framed_trace);
    const auto event_count =
        std::ranges::count_if(forward_trace, [](const auto& row) { return !row.empty() && row.front() == "event"; });
    std::vector<std::vector<std::string>> manifest_mapping_rows;
    for (const auto& row : forward_trace)
        if (row.size() == 7U && row.front() == "event" && row[2] == "LegacyFunctionStateMigrationManifestRecorded") {
            const auto fields = core::events::decode_fields(row[6]);
            const auto mapping_count = static_cast<std::size_t>(std::stoull(fields.at("mapping_count")));
            for (std::size_t index = 0; index < mapping_count; ++index) {
                const auto prefix = "mapping." + std::to_string(index) + ".";
                manifest_mapping_rows.push_back(
                    {fields.at(prefix + "legacy_entity"), fields.at(prefix + "body_hypothesis"),
                     fields.at(prefix + "name_hypothesis"), fields.at(prefix + "prototype_hypothesis")});
            }
        }
    std::ranges::sort(manifest_mapping_rows, {}, [](const auto& row) { return row[0]; });
    ASSERT_EQ(manifest_mapping_rows.size(), 2U);
    for (const auto& mapping : manifest_mapping_rows)
        EXPECT_FALSE(mapping[3].empty());
    std::ostringstream report;
    report << "# MIG-02 - Source-order-independent current-state migration\n\n"
              "## 1. Scenario and contract\n\n"
              "Two independent project histories contain the same current functions, listings, and referenced type "
              "descriptors, but their eight source events are appended in opposite orders. The current-state importer "
              "must sort by stable semantic identity so the complete migration event sequence, manifest mapping, and "
              "candidate query output are identical.\n\n"
              "## 2. Source orders\n\n"
              "| Fixture | Seed order | Source events |\n|---|---|---:|\n"
              "| Forward | Types, listings, then functions | 8 |\n"
              "| Reverse | Functions, listings, then types | 8 |\n\n"
              "## 3. Migration trace comparison\n\n"
              "| Check | Result |\n|---|---|\n"
              "| Migration envelopes including the manifest | "
           << event_count
           << " |\n| Manifest count per project | 1 |\n| Candidate bodies | 2 |\n"
              "| Candidate-owned names | 2 |\n| Exact forward/reverse trace equality | pass |\n"
              "| Length-framed trace SHA-256 | `"
           << trace_digest
           << "` |\n\n"
              "## 4. Decoded CFG and matching High CFG\n\nNot applicable: source event order is permuted without "
              "running a decompiler.\n\n"
              "## 5. DFG\n\nNot applicable: no graph export is produced.\n\n"
              "## 6. Memory observations\n\nNot applicable: no memory observations are seeded or inferred.\n\n"
              "## 7. Conditions and occurrences\n\nNot applicable: the import fixture has no conditional evidence.\n\n"
              "## 8. Hypotheses and support graph\n\n"
              "| Legacy entity | Body hypothesis | Name hypothesis | Prototype hypothesis |\n"
              "|---|---|---|---|\n";
    for (const auto& mapping : manifest_mapping_rows)
        report << "| `" << mapping[0] << "` | `" << mapping[1] << "` | `" << mapping[2] << "` | `" << mapping[3]
               << "` |\n";
    report << "\nThe two body-owned names and prototypes refer to the exact body IDs in each manifest row.\n\n"
              "## 9. SameType\n\nNot inferred: descriptor IDs and payloads are imported without equality claims.\n\n"
              "## 10. Recovered fields, layouts, prototypes, and tags\n\n"
              "Both complete source prototypes are retained. No struct fields, layout, semantic tags, or SameType "
              "relations are inferred.\n\n"
              "## 11. Resolution and selected outputs\n\n"
              "The candidates remain shadow data; no per-kind authority cut or selected resolver is asserted.\n\n"
              "## 12. Query transcript\n\n"
              "| Entry | Body hypothesis | Name hypothesis | Name |\n|---|---|---|---|\n";
    for (std::size_t index = 0; index < forward_trace.size(); ++index) {
        const auto& row = forward_trace[index];
        if (row.size() == 5U && row.front() == "candidate") {
            const auto next = index + 1U;
            ASSERT_LT(next, forward_trace.size());
            const auto& name = forward_trace[next];
            ASSERT_EQ(name.size(), 6U);
            report << "| `" << row[1] << ":0x" << std::hex << std::stoull(row[2]) << std::dec << "` | `" << row[3]
                   << "` | `" << name[3] << "` | `" << name[4] << "` |\n";
        }
    }
    report << "\n## 13. BEFORE / AFTER / DELTA\n\n"
              "| Transition | Candidate state | Manifest state |\n|---|---|---|\n"
              "| Before migration | No hypothesis body/name/prototype candidates | Absent |\n"
              "| Forward source order | Two body/name/prototype candidates | One complete mapping |\n"
              "| Reverse source order | Same exact candidate IDs and payloads | Identical mapping bytes |\n\n"
              "## 14. Invariant and oracle results\n\n"
              "| Invariant | Expected | Observed |\n|---|---|---|\n"
              "| Current-only import | One interpretation per source entity | Two bodies and their current names |\n"
              "| Deterministic event ordering | Same exact migration records after source permutation | Equal |\n"
              "| Manifest mapping order | Stable entry/entity ordering | Equal manifest payload |\n"
              "| Stable candidate IDs | Independent of source sequence order | Equal body and name IDs |\n";
    compare_report("legacy-migration-order-determinism", report.str());
}

/// Verifies partial migration retries only when a new listing event supplies the missing exact bytes.
TEST(ProjectRuntimeMigrationTest, PartialImportResumesAfterSourceChangesWithoutDuplicateManifests) {
    const auto config = make_config("legacy-migration-resume",
                                    std::filesystem::temp_directory_path() / "recode-legacy-migration-resume",
                                    "migration-resume-artifact", 'e');
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x2200U};
    const auto function = make_function("legacy-resume-function", entry, 0x2201U, "resumed_name", {0x2200U});
    const auto source_event = core::events::function_state_changed(
        config.id, function, core::CorrelationId{"legacy-resume-function"}, "legacy-seed", "resume-function-v1");
    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    auto source_log = event_store::AppendOnlyLog::open(config.directory / "events.log");
    ASSERT_TRUE(source_log) << (source_log ? "" : source_log.error().message);
    const auto seeded = (*source_log)->append(config.id, std::span{&source_event, 1});
    ASSERT_TRUE(seeded) << (seeded ? "" : seeded.error().message);
    (*source_log)->close();
    source_log->reset();

    auto first_runtime = std::make_shared<project::RuntimeCore>();
    auto first_open = api::ProjectFacade::open(first_runtime, config);
    ASSERT_TRUE(first_open) << (first_open ? "" : first_open.error().message);
    auto first_facade = std::move(*first_open);
    EXPECT_TRUE(first_facade->function_body_candidates_at(entry).candidates.empty());
    const auto partial_revision = first_facade->state().revision.value;
    first_facade->close();
    first_runtime->shutdown();
    first_facade.reset();
    first_runtime.reset();

    auto unchanged_runtime = std::make_shared<project::RuntimeCore>();
    auto unchanged_open = api::ProjectFacade::open(unchanged_runtime, config);
    ASSERT_TRUE(unchanged_open) << (unchanged_open ? "" : unchanged_open.error().message);
    auto unchanged_facade = std::move(*unchanged_open);
    EXPECT_EQ(unchanged_facade->state().revision.value, partial_revision);
    EXPECT_TRUE(unchanged_facade->function_body_candidates_at(entry).candidates.empty());
    unchanged_facade->close();
    unchanged_runtime->shutdown();
    unchanged_facade.reset();
    unchanged_runtime.reset();

    auto repair_log = event_store::AppendOnlyLog::open(config.directory / "events.log");
    ASSERT_TRUE(repair_log) << (repair_log ? "" : repair_log.error().message);
    const auto listing = make_instruction(entry, {0x48U, 0x83U});
    const auto listing_event =
        core::events::listing_state_changed(config.id, listing, core::CorrelationId{"legacy-resume-listing"});
    const auto repaired = (*repair_log)->append(config.id, std::span{&listing_event, 1});
    ASSERT_TRUE(repaired) << (repaired ? "" : repaired.error().message);
    const auto repaired_source_revision = repaired->committed_revision.value;
    (*repair_log)->close();
    repair_log->reset();

    auto resumed_runtime = std::make_shared<project::RuntimeCore>();
    auto resumed_open = api::ProjectFacade::open(resumed_runtime, config);
    ASSERT_TRUE(resumed_open) << (resumed_open ? "" : resumed_open.error().message);
    auto resumed_facade = std::move(*resumed_open);
    const auto resumed_listing = resumed_facade->function_body_candidates_at(entry);
    ASSERT_EQ(resumed_listing.candidates.size(), 1U);
    const auto candidate = resumed_listing.candidates.front();
    ASSERT_EQ(candidate.names.size(), 1U);
    EXPECT_EQ(candidate.names.front().name, "resumed_name");
    EXPECT_EQ(candidate.body.instruction_evidence,
              (std::vector<core::FunctionInstructionEvidence>{{0x2200U, {0x48U, 0x83U}}}));
    const auto resumed_revision = resumed_facade->state().revision.value;
    resumed_facade->close();
    resumed_runtime->shutdown();
    resumed_facade.reset();
    resumed_runtime.reset();

    auto stable_runtime = std::make_shared<project::RuntimeCore>();
    auto stable_open = api::ProjectFacade::open(stable_runtime, config);
    ASSERT_TRUE(stable_open) << (stable_open ? "" : stable_open.error().message);
    auto stable_facade = std::move(*stable_open);
    const auto stable_listing = stable_facade->function_body_candidates_at(entry);
    ASSERT_EQ(stable_listing.candidates.size(), 1U);
    EXPECT_EQ(stable_listing.candidates.front().id, candidate.id);
    EXPECT_EQ(stable_facade->state().revision.value, resumed_revision);
    stable_facade->close();
    stable_runtime->shutdown();
    stable_facade.reset();
    stable_runtime.reset();

    auto history_result = read_history(config);
    ASSERT_TRUE(history_result) << (history_result ? "" : history_result.error().message);
    const auto history = std::move(*history_result);
    const auto manifests = migration_manifests(history);
    ASSERT_EQ(manifests.size(), 2U);
    const auto partial_fields = core::events::decode_fields(manifests.front().payload);
    const auto complete_fields = core::events::decode_fields(manifests.back().payload);
    EXPECT_EQ(partial_fields.at("reducer"), "legacy-current-function-import.v4");
    EXPECT_EQ(complete_fields.at("reducer"), "legacy-current-function-import.v4");
    EXPECT_EQ(partial_fields.at("import_status"), "partial");
    EXPECT_EQ(partial_fields.at("skipped_count"), "1");
    EXPECT_EQ(complete_fields.at("import_status"), "complete");
    EXPECT_EQ(complete_fields.at("source_revision"), std::to_string(repaired_source_revision));
    EXPECT_EQ(history.back().global_sequence, resumed_revision);

    std::ostringstream report;
    report << "# MIG-02 - Partial legacy function import and resume\n\n"
              "## 1. Scenario and contract\n\n"
              "A current legacy function snapshot references a decoded instruction whose listing bytes are absent at "
              "the first migration attempt. The importer must record a partial manifest without inventing decode "
              "evidence, expose no candidate, avoid appending another manifest on an unchanged reopen, and resume "
              "atomically when a later listing event supplies exact bytes.\n\n"
              "## 2. Inputs\n\n"
              "| Source event | State |\n|---|---|\n| FunctionStateChanged at `ram:0x2200` | Body `[0x2200, 0x2201]`, "
              "name `resumed_name`, start `0x2200` |\n| First import | Listing bytes missing; one explicit skip |\n| "
              "Repair event | Listing bytes `48 83` at `ram:0x2200` |\n\n"
              "No decoder, ABI, source prototype, or type declaration is seeded.\n\n"
              "## 3. Snapshot ledger\n\n"
              "| Step | Event head | Status | Candidate count |\n|---|---:|---|---:|\n| Legacy source before import | "
              "1 | Function row lacks byte evidence | 0 |\n| First open | "
           << partial_revision << " | Partial manifest; one skipped entity | 0 |\n| Unchanged reopen | "
           << partial_revision << " | No event appended; partial state retained | 0 |\n| Listing repair | "
           << repaired_source_revision << " | Exact bytes become available | 0 |\n| Resumed import | "
           << resumed_revision << " | Complete manifest and candidate batch | 1 |\n| Stable reopen | "
           << resumed_revision
           << " | Same candidate ID and revision | 1 |\n\n"
              "## 4. Decoded CFG and matching High CFG\n\nNot applicable: the supplied listing event repairs byte "
              "evidence but does not decompile the function.\n\n"
              "## 5. DFG\n\nNot applicable: no data-flow graph is produced.\n\n"
              "## 6. Memory observations\n\nNot applicable: no memory operations are present.\n\n"
              "## 7. Conditions and occurrences\n\nNot applicable: no control-flow conditions are inferred.\n\n"
              "## 8. Hypotheses and support graph\n\n"
              "| Role | ID | Payload or relation | Eligible |\n|---|---|---|---|\n| Current body | `"
           << candidate.id.value() << "` | `[0x2200, 0x2202)` with exact bytes `48 83` | yes |\n| Current name | `"
           << candidate.names.front().id.value()
           << "` | `resumed_name`, owned by current body | yes |\n\n"
              "The first manifest records one skip. The resumed manifest maps the source entity to deterministic "
              "body/name IDs.\n\n"
              "## 9. SameType\n\nNot applicable: no type relation is inferred.\n\n"
              "## 10. Recovered fields, layouts, prototypes, and tags\n\nNot applicable: only current function "
              "body/name facts are imported.\n\n"
              "## 11. Resolution and selected outputs\n\nThe compatibility function snapshot remains owned by the "
              "legacy projection. The candidate is shadow data; no writer cut is asserted.\n\n"
              "## 12. Query transcript\n\n"
              "| Query | First open | Reopen after repair | Stable reopen |\n|---|---|---|---|\n| Body candidates at "
              "`ram:0x2200` | empty | one eligible candidate | same candidate ID |\n| Exact instruction evidence | "
              "missing | `48 83` | `48 83` |\n\n"
              "## 13. BEFORE / AFTER / DELTA\n\n"
              "| Transition | Manifest count | Durable change |\n|---|---:|---|\n| Initial migration | 1 partial | One "
              "skip; no candidates |\n| Unchanged reopen | 1 partial | None |\n| Listing repair and resume | 2 total | "
              "Candidate/support batch and complete manifest |\n| Stable reopen | 2 total | None |\n\n"
              "## 14. Invariant and oracle results\n\n"
              "| Invariant | Expected | Observed |\n|---|---|---|\n| Missing byte evidence | Never invent a candidate "
              "| One skipped source entity |\n| Unchanged partial retry | No duplicate manifest | Revision unchanged "
              "|\n| New source listing event | Retry current snapshot | Import resumes |\n| Recovered decode evidence "
              "| Exact bytes from listing | `48 83` preserved |\n| Repeated complete open | Stable body ID and "
              "revision | Unchanged |\n| Manifest order | partial then complete | matches |\n";
    compare_report("legacy-function-migration-resume", report.str());

    std::filesystem::remove_all(config.directory, filesystem_error);
}

} // namespace recode::runtime::project::migration_tests
