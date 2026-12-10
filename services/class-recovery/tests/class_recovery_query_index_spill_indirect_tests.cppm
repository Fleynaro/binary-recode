// Module purpose: Verify bounded semantic fact-page policies, including indirect-call text and process-wide eviction.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.query_index_spill_indirect_tests;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.service.class_recovery.query_index_spill;
import recode.observability.telemetry;

namespace recode::services::class_recovery::query_index_spill_indirect_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::services::class_recovery::SemanticMappedScratchArena;
using recode::services::class_recovery::SemanticQueryIndexSpillOptions;
using recode::services::class_recovery::spill_semantic_model_tables;
using recode::services::class_recovery::spill_semantic_node_identity_table;
namespace telemetry = recode::observability::telemetry;

/// Runs the shared model spill entry point with one authoritative indirect-call table.
/// @param targets Compact indirect-call facts to spill.
/// @param options Page size, cache, temporary-file, and mapped-storage policy for this case.
/// @return Aligned spill bytes or the exact typed spill failure.
[[nodiscard]] recode::core::Result<std::uint64_t> spill_targets(
    SemanticIndirectCallTargetFactTable& targets, const SemanticQueryIndexSpillOptions& options) {
    SemanticModelQueryIndex index;
    SemanticRowTable<SemanticTypeEvidence> type_evidence;
    SemanticRowTable<SemanticUseObservation> use_observations;
    SemanticRowTable<SemanticExactValueGroupRow> exact_value_groups;
    SemanticRowTable<std::uint32_t> exact_value_group_members;
    SemanticRowTable<SemanticDomainRow> semantic_domains;
    SemanticRowTable<std::uint32_t> semantic_domain_members;
    SemanticRowTable<SemanticDomainRuleKind> semantic_domain_rules;
    SemanticRowTable<SemanticPointsToFactRow> points_to_facts;
    SemanticRowTable<std::uint32_t> points_to_support_occurrences;
    SemanticRowTable<SemanticEscapeFact> escape_facts;
    SemanticRowTable<SemanticPendingDependency> pending_dependencies;
    return spill_semantic_model_tables(
        index, type_evidence, use_observations, exact_value_groups, exact_value_group_members,
        semantic_domains, semantic_domain_members, semantic_domain_rules, points_to_facts,
        points_to_support_occurrences, escape_facts, pending_dependencies, options, {},
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &targets);
}

/// Runs the shared spill path with only global-storage identity pages enabled.
/// @param identities Authoritative static-range identities to place in bounded pages.
/// @param options Page size, cache, temporary-file, and mapped-storage policy for this case.
/// @return Aligned mapped bytes or the exact typed spill failure.
[[nodiscard]] recode::core::Result<std::uint64_t> spill_global_storage(
    SemanticGlobalStorageIdentityTable& identities, const SemanticQueryIndexSpillOptions& options) {
    SemanticModelQueryIndex index;
    SemanticRowTable<SemanticTypeEvidence> type_evidence;
    SemanticRowTable<SemanticUseObservation> use_observations;
    SemanticRowTable<SemanticExactValueGroupRow> exact_value_groups;
    SemanticRowTable<std::uint32_t> exact_value_group_members;
    SemanticRowTable<SemanticDomainRow> semantic_domains;
    SemanticRowTable<std::uint32_t> semantic_domain_members;
    SemanticRowTable<SemanticDomainRuleKind> semantic_domain_rules;
    SemanticRowTable<SemanticPointsToFactRow> points_to_facts;
    SemanticRowTable<std::uint32_t> points_to_support_occurrences;
    SemanticRowTable<SemanticEscapeFact> escape_facts;
    SemanticRowTable<SemanticPendingDependency> pending_dependencies;
    return spill_semantic_model_tables(
        index, type_evidence, use_observations, exact_value_groups, exact_value_group_members,
        semantic_domains, semantic_domain_members, semantic_domain_rules, points_to_facts,
        points_to_support_occurrences, escape_facts, pending_dependencies, options, {},
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &identities);
}

/// Runs the shared spill path with only symbolic implicit-entry port facts and their address-space dictionary.
/// @param model Model whose row and dictionary segments are to be paged together.
/// @param options Page size, cache, temporary-file, and mapped-storage policy for this case.
/// @return Aligned spill bytes or the exact typed spill failure.
[[nodiscard]] recode::core::Result<std::uint64_t> spill_implicit_entry_ports(
    ProgramSemanticModel& model, const SemanticQueryIndexSpillOptions& options) {
    SemanticModelQueryIndex index;
    SemanticRowTable<SemanticTypeEvidence> type_evidence;
    SemanticRowTable<SemanticUseObservation> use_observations;
    SemanticRowTable<SemanticExactValueGroupRow> exact_value_groups;
    SemanticRowTable<std::uint32_t> exact_value_group_members;
    SemanticRowTable<SemanticDomainRow> semantic_domains;
    SemanticRowTable<std::uint32_t> semantic_domain_members;
    SemanticRowTable<SemanticDomainRuleKind> semantic_domain_rules;
    SemanticRowTable<SemanticPointsToFactRow> points_to_facts;
    SemanticRowTable<std::uint32_t> points_to_support_occurrences;
    SemanticRowTable<SemanticEscapeFact> escape_facts;
    SemanticRowTable<SemanticPendingDependency> pending_dependencies;
    return spill_semantic_model_tables(
        index, type_evidence, use_observations, exact_value_groups, exact_value_group_members,
        semantic_domains, semantic_domain_members, semantic_domain_rules, points_to_facts,
        points_to_support_occurrences, escape_facts, pending_dependencies, options, {},
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &model.implicit_entry_ports,
        nullptr, nullptr, &model.implicit_entry_port_address_spaces);
}

/// Runs the shared spill path with only the provider-owned external effect contracts populated.
[[nodiscard]] recode::core::Result<std::uint64_t> spill_external_effect_contracts(
    ProgramSemanticModel& model, const SemanticQueryIndexSpillOptions& options) {
    SemanticModelQueryIndex index;
    SemanticRowTable<SemanticTypeEvidence> type_evidence;
    SemanticRowTable<SemanticUseObservation> use_observations;
    SemanticRowTable<SemanticExactValueGroupRow> exact_value_groups;
    SemanticRowTable<std::uint32_t> exact_value_group_members;
    SemanticRowTable<SemanticDomainRow> semantic_domains;
    SemanticRowTable<std::uint32_t> semantic_domain_members;
    SemanticRowTable<SemanticDomainRuleKind> semantic_domain_rules;
    SemanticRowTable<SemanticPointsToFactRow> points_to_facts;
    SemanticRowTable<std::uint32_t> points_to_support_occurrences;
    SemanticRowTable<SemanticEscapeFact> escape_facts;
    SemanticRowTable<SemanticPendingDependency> pending_dependencies;
    return spill_semantic_model_tables(
        index, type_evidence, use_observations, exact_value_groups, exact_value_group_members,
        semantic_domains, semantic_domain_members, semantic_domain_rules, points_to_facts,
        points_to_support_occurrences, escape_facts, pending_dependencies, options, {},
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
        &model.external_lifetime_effect_contracts, &model.external_memory_no_write_contracts);
}

/// Creates long provider contract strings so tiny pages exercise both row and text-range eviction.
[[nodiscard]] std::pair<std::array<SemanticExternalLifetimeEffectContract, 2U>,
                        std::array<SemanticExternalMemoryNoWriteContract, 2U>>
make_external_effect_contract_fixtures() {
    return {{
                SemanticExternalLifetimeEffectContract{
                    "provider-lifetime-contract-with-a-long-versioned-identity-001",
                    Address{AddressSpaceId{"external-code-space-with-a-long-name-alpha"}, 0x1200U}, false},
                SemanticExternalLifetimeEffectContract{
                    "provider-lifetime-contract-with-a-long-versioned-identity-002",
                    Address{AddressSpaceId{"external-code-space-with-a-long-name-beta"}, 0x3400U}, true},
            },
            {
                SemanticExternalMemoryNoWriteContract{
                    "provider-no-write-contract-with-a-long-versioned-identity-001",
                    Address{AddressSpaceId{"external-no-write-space-with-a-long-name-alpha"}, 0x5600U}},
                SemanticExternalMemoryNoWriteContract{
                    "provider-no-write-contract-with-a-long-versioned-identity-002",
                    Address{AddressSpaceId{"external-no-write-space-with-a-long-name-beta"}, 0x7800U}},
            }};
}

/// Builds candidate addresses that exercise long, shared, and distinct interned address-space labels.
/// @return One indirect-call target fact suitable for page-boundary and deduplication checks.
[[nodiscard]] SemanticIndirectCallTargetFact make_indirect_target_fact() {
    SemanticIndirectCallTargetFact fact;
    fact.call_occurrence = 17U;
    fact.candidate_entries = {
        Address{AddressSpaceId{std::string{"register-file-space-with-a-long-name"}}, 0x1200U},
        Address{AddressSpaceId{std::string{"register-file-space-with-a-long-name"}}, 0x1210U},
        Address{AddressSpaceId{std::string{"memory-space-with-a-different-long-name"}}, 0x801200U}};
    fact.candidate_function_indexes = {4U, 9U};
    fact.residual_unknown = false;
    fact.expression_resolution_complete = true;
    return fact;
}

/// Adds an unreferenced-by-the-first-fact address-space dictionary entry to force sparse per-fact projection.
/// @return A second independent target fact with one distinct candidate address space.
[[nodiscard]] SemanticIndirectCallTargetFact make_second_indirect_target_fact() {
    SemanticIndirectCallTargetFact fact;
    fact.call_occurrence = 18U;
    fact.candidate_entries = {Address{AddressSpaceId{std::string{"third-unrelated-address-space-label"}}, 0x2200U}};
    fact.candidate_function_indexes = {11U};
    fact.residual_unknown = false;
    fact.expression_resolution_complete = true;
    return fact;
}

/// Exercises the early-spill path used after the build freezes durable node identities.
TEST(ClassRecoveryQueryIndexSpillTest, FinalizedNodeIdentityDirectoryRemainsReadableFromContiguousBacking) {
    SemanticNodeIndexTable identities;
    identities.push_back(SemanticNodeIndexEntry{
        0U, SemanticNodeKind::value, 19U, 1U, "stable-value-anchor", "value:register:19",
        SemanticIdentityStability::canonical});
    identities.push_back(SemanticNodeIndexEntry{
        0U, SemanticNodeKind::operation, 7U, 0U, "stable-operation-anchor", "operation:copy:7",
        SemanticIdentityStability::canonical});
    identities.sort();
    ASSERT_TRUE(identities.rebuild_occurrence_index());

    SemanticQueryIndexSpillOptions options;
    options.maximum_resident_bytes = 0U;
    options.page_back_node_identities = false;
    telemetry::SpanCaptureScope spans;
    const auto spill = spill_semantic_node_identity_table(identities, options);
    ASSERT_TRUE(spill) << (spill ? std::string{} : spill.error().message);
    EXPECT_GT(*spill, 0U);
    EXPECT_TRUE(identities.is_backed());
    EXPECT_FALSE(identities.is_paged_backed());
    EXPECT_EQ(identities.resident_capacity_bytes(), 0U);
    EXPECT_EQ(identities[0U].kind, SemanticNodeKind::operation);
    EXPECT_EQ(identities[0U].stable_anchor, "stable-operation-anchor");
    EXPECT_EQ(identities[0U].canonical_identity, "operation:copy:7");
    EXPECT_EQ(identities[1U].kind, SemanticNodeKind::value);
    EXPECT_EQ(identities[1U].canonical_identity, "value:register:19");

    const auto spill_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_index.spill";
    });
    ASSERT_NE(spill_span, spans.spans().end());
    const auto node_identity_count = std::ranges::find(
        spill_span->attributes, "class_recovery.query_index_spill.authoritative_occurrence_count",
        &telemetry::Field::key);
    ASSERT_NE(node_identity_count, spill_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&node_identity_count->value), nullptr);
    EXPECT_EQ(std::get<std::int64_t>(node_identity_count->value), 2);
}

/// Verifies interned address-space text pages are evicted safely and the existing opt-out remains exact.
/// @return No value; owning facts, held views, telemetry, and temporary-file cleanup remain correct.
TEST(ClassRecoveryQueryIndexSpillTest, IndirectCallAddressSpaceTextUsesBoundedFactPages) {
    telemetry::SpanCaptureScope spans;
    const auto temporary_directory = std::filesystem::temp_directory_path() /
        ("recode-class-recovery-indirect-call-text-pages-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    std::filesystem::create_directories(temporary_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error);

    const auto expected = make_indirect_target_fact();
    const auto second_expected = make_second_indirect_target_fact();
    {
        SemanticIndirectCallTargetFactTable targets;
        targets.push_back(expected);
        targets.push_back(second_expected);
        SemanticQueryIndexSpillOptions options;
        options.maximum_resident_bytes = 0U;
        options.maximum_spill_bytes = 64U * 1024U;
        options.temporary_directory = temporary_directory;
        options.page_size_bytes = 16U;
        options.maximum_page_cache_bytes = 16U;

        const auto spilled = spill_targets(targets, options);
        ASSERT_TRUE(spilled) << spilled.error().message;
        ASSERT_TRUE(targets.is_backed());
        EXPECT_TRUE(targets.text_segment().is_paged_backed());
        EXPECT_TRUE(targets.row_segment().is_paged_backed());
        EXPECT_EQ(targets.resident_capacity_bytes(), 0U);
        EXPECT_EQ(targets.text_segment().backed_bytes(),
                  std::string_view{"register-file-space-with-a-long-name"}.size() +
                      std::string_view{"memory-space-with-a-different-long-name"}.size() +
                      std::string_view{"third-unrelated-address-space-label"}.size());

        const auto held_view = targets.view(0U);
        ASSERT_EQ(held_view.candidate_entries.size(), expected.candidate_entries.size());
        ASSERT_EQ(targets.address_space_segment().size(), 3U);
        EXPECT_EQ(held_view.address_spaces.size(), 2U)
            << "A fact view retains only the address-space dictionary rows its own candidate entries use.";
        EXPECT_EQ(held_view.candidate_entry_at(0U), expected.candidate_entries[0U]);
        EXPECT_EQ(held_view.candidate_entry_at(2U), expected.candidate_entries[2U]);
        const auto actual = targets.get(0U);
        EXPECT_EQ(actual.call_occurrence, expected.call_occurrence);
        EXPECT_EQ(actual.candidate_function_indexes, expected.candidate_function_indexes);
        EXPECT_EQ(actual.candidate_entries, expected.candidate_entries);
        EXPECT_EQ(actual.residual_unknown, expected.residual_unknown);
        EXPECT_EQ(actual.expression_resolution_complete, expected.expression_resolution_complete);
        const auto second_actual = targets.get(1U);
        EXPECT_EQ(second_actual.call_occurrence, second_expected.call_occurrence);
        EXPECT_EQ(second_actual.candidate_entries, second_expected.candidate_entries);
        EXPECT_EQ(held_view.candidate_entry_at(0U), expected.candidate_entries[0U])
            << "The view owns selected address-space strings and survives later page-cache evictions.";

        const auto text_page_statistics = targets.text_segment().page_store_statistics();
        ASSERT_TRUE(text_page_statistics.has_value());
        EXPECT_EQ(text_page_statistics->maximum_resident_pages, 1U);
        EXPECT_LE(text_page_statistics->peak_resident_pages, 1U);
        EXPECT_GT(text_page_statistics->page_evictions, 0U);
        const auto captured_page_spans = spans.spans();
        const auto raw_fallback_span = std::ranges::find_if(captured_page_spans, [](const auto& span) {
            if (span.name != "class_recovery.query_index.spill.fact_page_file_copy")
                return false;
            const auto raw_blocks = std::ranges::find(
                span.attributes, "class_recovery.query_index_spill.fact_page_file.raw_extent_count",
                &telemetry::Field::key);
            return raw_blocks != span.attributes.end() &&
                   std::holds_alternative<std::int64_t>(raw_blocks->value) &&
                   std::get<std::int64_t>(raw_blocks->value) > 0;
        });
        EXPECT_NE(raw_fallback_span, captured_page_spans.end())
            << "Small incompressible semantic pages must keep their exact raw representation.";
    }
    EXPECT_TRUE(std::filesystem::is_empty(temporary_directory, filesystem_error));
    EXPECT_FALSE(filesystem_error);

    {
        SemanticIndirectCallTargetFactTable mapped_targets;
        mapped_targets.push_back(expected);
        mapped_targets.push_back(second_expected);
        SemanticQueryIndexSpillOptions options;
        options.maximum_resident_bytes = 0U;
        options.maximum_spill_bytes = 64U * 1024U;
        options.temporary_directory = temporary_directory;
        options.page_size_bytes = 16U;
        options.maximum_page_cache_bytes = 16U;
        options.page_back_indirect_call_targets = false;

        const auto spilled = spill_targets(mapped_targets, options);
        ASSERT_TRUE(spilled) << spilled.error().message;
        ASSERT_TRUE(mapped_targets.is_backed());
        EXPECT_FALSE(mapped_targets.text_segment().is_paged_backed());
        EXPECT_FALSE(mapped_targets.row_segment().is_paged_backed());
        const auto actual = mapped_targets.get(0U);
        EXPECT_EQ(actual.call_occurrence, expected.call_occurrence);
        EXPECT_EQ(actual.candidate_function_indexes, expected.candidate_function_indexes);
        EXPECT_EQ(actual.candidate_entries, expected.candidate_entries);
        EXPECT_EQ(actual.residual_unknown, expected.residual_unknown);
        EXPECT_EQ(actual.expression_resolution_complete, expected.expression_resolution_complete);
        const auto second_actual = mapped_targets.get(1U);
        EXPECT_EQ(second_actual.candidate_entries, second_expected.candidate_entries);
    }
    EXPECT_TRUE(std::filesystem::is_empty(temporary_directory, filesystem_error));
    EXPECT_FALSE(filesystem_error);
    std::filesystem::remove(temporary_directory, filesystem_error);
    EXPECT_FALSE(filesystem_error);

    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.query_index.spill")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.query_index_spill.page_backed_indirect_call_targets" &&
                   std::holds_alternative<bool>(field.value) && std::get<bool>(field.value);
        }) && std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.query_index_spill.page_backed_indirect_call_target_bytes" &&
                   std::holds_alternative<std::int64_t>(field.value) && std::get<std::int64_t>(field.value) > 0;
        });
    })) << "The page-family telemetry includes the indirect-call address-space text segment.";
}

/// Verifies a storage-only page policy uses the caller's exact page size and per-model cache limit.
/// @return No value; the selected identity and every nonempty segment use the requested one-frame cache.
TEST(ClassRecoveryQueryIndexSpillTest, SoleGlobalStorageFamilyHonorsConfiguredPageCache) {
    telemetry::SpanCaptureScope spans;
    const auto temporary_directory = std::filesystem::temp_directory_path() /
        ("recode-class-recovery-global-storage-only-pages-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    std::filesystem::create_directories(temporary_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error);

    {
        SemanticGlobalStorageIdentity identity;
        identity.stable_anchor = "storage-anchor-" + std::string(44U, 's');
        identity.canonical_identity = "canonical-range-" + std::string(52U, 'c');
        identity.memory_space = "address-space-" + std::string(24U, 'r');
        identity.absolute_start = 0x7ff60000U;
        identity.size_bytes = 16U;
        identity.access_operation_occurrences = {3U, 7U, 11U};

        SemanticGlobalStorageIdentityTable identities;
        identities.push_back(identity);
        SemanticQueryIndexSpillOptions options;
        options.maximum_resident_bytes = 0U;
        options.maximum_spill_bytes = 64U * 1024U;
        options.temporary_directory = temporary_directory;
        options.page_size_bytes = 16U;
        options.maximum_page_cache_bytes = 16U;
        options.page_back_query_postings = false;
        options.page_back_type_evidence = false;
        options.page_back_use_observations = false;
        options.page_back_pending_dependencies = false;
        options.page_back_points_to_facts = false;
        options.page_back_value_relation_indexes = false;
        options.page_back_escape_facts = false;
        options.page_back_field_observations = false;
        options.page_back_relation_facts = false;
        options.page_back_node_identities = false;
        options.page_back_memory_state_facts = false;
        options.page_back_context_rows = false;
        options.page_back_context_payloads = false;
        options.page_back_machine_data_read_rows = false;
        options.page_back_frontiers = false;
        options.page_back_indirect_call_targets = false;
        options.page_back_source_body_ranges = false;
        options.page_back_abstract_regions = false;
        options.page_back_cfg_edge_identities = false;
        options.page_back_implicit_entry_ports = false;
        options.page_back_function_manifests = false;
        options.page_back_program_data_manifest = false;
        options.page_back_semantic_tag_assignments = false;
        options.page_back_observed_layout_shape_rows = false;
        options.page_back_observed_layout_shape_payloads = false;
        options.page_back_object_group_rows = false;
        options.page_back_object_group_memberships = false;
        options.page_back_object_group_origin_text = false;
        options.page_back_virtual_table_metadata = false;
        options.page_back_virtual_table_metadata_text = false;

        const auto spilled = spill_global_storage(identities, options);
        ASSERT_TRUE(spilled) << spilled.error().message;
        ASSERT_GT(*spilled, 0U);
        ASSERT_EQ(identities.size(), 1U);
        ASSERT_TRUE(identities.is_backed());
        EXPECT_TRUE(identities.row_segment().is_paged_backed());
        EXPECT_TRUE(identities.string_segment().is_paged_backed());
        EXPECT_TRUE(identities.text_segment().is_paged_backed());
        EXPECT_TRUE(identities.access_segment().is_paged_backed());
        EXPECT_EQ(identities.get(0U), identity)
            << "All page-backed segments must reconstruct the canonical owning storage identity.";

        const auto page_statistics = identities.text_segment().page_store_statistics();
        ASSERT_TRUE(page_statistics.has_value());
        EXPECT_EQ(page_statistics->page_size_bytes, options.page_size_bytes);
        EXPECT_EQ(page_statistics->maximum_resident_pages, 1U);
        EXPECT_LE(page_statistics->resident_pages, 1U);

        const auto captured_spans = spans.spans();
        EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
                span.attributes, [](const telemetry::Field& attribute) {
                    return attribute.key == "class_recovery.query_index_spill.cross_provider_page_eviction_enabled" &&
                           std::get_if<bool>(&attribute.value) && *std::get_if<bool>(&attribute.value);
                });
        })) << "The page-policy telemetry must include this sole enabled family.";
    }

    EXPECT_TRUE(std::filesystem::is_empty(temporary_directory, filesystem_error));
    EXPECT_FALSE(filesystem_error);
    std::filesystem::remove(temporary_directory, filesystem_error);
    EXPECT_FALSE(filesystem_error);
}

/// Verifies symbolic input-port address-space dictionary bytes share the bounded policy with port rows.
/// @return No value; semantic storage queries, eviction, opt-out mapping, telemetry, and file cleanup remain exact.
TEST(ClassRecoveryQueryIndexSpillTest, ImplicitEntryAddressSpaceDictionaryUsesBoundedFactPages) {
    telemetry::SpanCaptureScope spans;
    const auto temporary_directory = std::filesystem::temp_directory_path() /
        ("recode-class-recovery-implicit-entry-space-pages-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    std::filesystem::create_directories(temporary_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error);

    {
        ProgramSemanticModel model;
        model.implicit_entry_port_address_spaces.assign({
            "register-space-with-a-long-stable-name",
            "stack-space-with-a-distinct-long-stable-name"});
        model.implicit_entry_ports.push_back(SemanticImplicitEntryPortFact{11U, 0U, 0x20U, 8U});
        model.implicit_entry_ports.push_back(SemanticImplicitEntryPortFact{12U, 1U, 0x80U, 4U});

        SemanticQueryIndexSpillOptions options;
        options.maximum_resident_bytes = 0U;
        options.maximum_spill_bytes = 64U * 1024U;
        options.temporary_directory = temporary_directory;
        options.page_size_bytes = 16U;
        options.maximum_page_cache_bytes = 16U;
        options.page_back_query_postings = false;
        options.page_back_type_evidence = false;
        options.page_back_use_observations = false;
        options.page_back_pending_dependencies = false;
        options.page_back_points_to_facts = false;
        options.page_back_value_relation_indexes = false;
        options.page_back_escape_facts = false;
        options.page_back_field_observations = false;
        options.page_back_relation_facts = false;
        options.page_back_node_identities = false;
        options.page_back_memory_state_facts = false;
        options.page_back_context_rows = false;
        options.page_back_context_payloads = false;
        options.page_back_machine_data_read_rows = false;
        options.page_back_frontiers = false;
        options.page_back_indirect_call_targets = false;
        options.page_back_source_body_ranges = false;
        options.page_back_abstract_regions = false;
        options.page_back_global_storage_identities = false;
        options.page_back_cfg_edge_identities = false;
        options.page_back_function_manifests = false;
        options.page_back_program_data_manifest = false;
        options.page_back_semantic_tag_assignments = false;
        options.page_back_observed_layout_shape_rows = false;
        options.page_back_observed_layout_shape_payloads = false;
        options.page_back_object_group_rows = false;
        options.page_back_object_group_memberships = false;
        options.page_back_object_group_origin_text = false;
        options.page_back_virtual_table_metadata = false;
        options.page_back_virtual_table_metadata_text = false;

        const auto spilled = spill_implicit_entry_ports(model, options);
        ASSERT_TRUE(spilled) << spilled.error().message;
        ASSERT_TRUE(model.implicit_entry_ports.is_paged_backed());
        ASSERT_TRUE(model.implicit_entry_port_address_spaces.is_paged_backed());
        EXPECT_EQ(model.implicit_entry_ports.capacity(), 0U);
        EXPECT_EQ(model.implicit_entry_port_address_spaces.resident_capacity_bytes(), 0U);
        EXPECT_EQ(model.implicit_entry_port_address_spaces.text_segment().backed_bytes(),
                  std::string_view{"register-space-with-a-long-stable-name"}.size() +
                      std::string_view{"stack-space-with-a-distinct-long-stable-name"}.size());

        const auto first_space_before_eviction = model.implicit_entry_port_address_spaces.get(0U);
        const auto second_space = model.implicit_entry_port_address_spaces.get(1U);
        const auto first_space_after_eviction = model.implicit_entry_port_address_spaces.get(0U);
        EXPECT_EQ(first_space_before_eviction, "register-space-with-a-long-stable-name");
        EXPECT_EQ(second_space, "stack-space-with-a-distinct-long-stable-name");
        EXPECT_EQ(first_space_after_eviction, first_space_before_eviction);

        const auto first_storage = semantic_implicit_entry_port_storage(model, 11U);
        ASSERT_TRUE(first_storage.has_value());
        EXPECT_EQ(first_storage->space.name(), "register-space-with-a-long-stable-name");
        EXPECT_EQ(first_storage->offset, 0x20U);
        EXPECT_EQ(first_storage->size, 8U);
        const auto second_storage = semantic_implicit_entry_port_storage(model, 12U);
        ASSERT_TRUE(second_storage.has_value());
        EXPECT_EQ(second_storage->space.name(), "stack-space-with-a-distinct-long-stable-name");
        EXPECT_EQ(second_storage->offset, 0x80U);
        EXPECT_EQ(second_storage->size, 4U);

        const auto text_page_statistics = model.implicit_entry_port_address_spaces.text_segment().page_store_statistics();
        ASSERT_TRUE(text_page_statistics.has_value());
        EXPECT_EQ(text_page_statistics->maximum_resident_pages, 1U);
        EXPECT_LE(text_page_statistics->peak_resident_pages, 1U);
        EXPECT_GT(text_page_statistics->page_evictions, 0U);
    }
    EXPECT_TRUE(std::filesystem::is_empty(temporary_directory, filesystem_error));
    EXPECT_FALSE(filesystem_error);

    {
        ProgramSemanticModel mapped_model;
        mapped_model.implicit_entry_port_address_spaces.assign({"register-space-mapped"});
        mapped_model.implicit_entry_ports.push_back(SemanticImplicitEntryPortFact{11U, 0U, 0x20U, 8U});
        SemanticQueryIndexSpillOptions options;
        options.maximum_resident_bytes = 0U;
        options.maximum_spill_bytes = 64U * 1024U;
        options.temporary_directory = temporary_directory;
        options.page_size_bytes = 16U;
        options.maximum_page_cache_bytes = 16U;
        options.page_back_implicit_entry_ports = false;

        const auto spilled = spill_implicit_entry_ports(mapped_model, options);
        ASSERT_TRUE(spilled) << spilled.error().message;
        ASSERT_TRUE(mapped_model.implicit_entry_ports.is_backed());
        ASSERT_TRUE(mapped_model.implicit_entry_port_address_spaces.is_backed());
        EXPECT_FALSE(mapped_model.implicit_entry_ports.is_paged_backed());
        EXPECT_FALSE(mapped_model.implicit_entry_port_address_spaces.is_paged_backed());
        const auto storage = semantic_implicit_entry_port_storage(mapped_model, 11U);
        ASSERT_TRUE(storage.has_value());
        EXPECT_EQ(storage->space.name(), "register-space-mapped");
    }
    EXPECT_TRUE(std::filesystem::is_empty(temporary_directory, filesystem_error));
    EXPECT_FALSE(filesystem_error);
    std::filesystem::remove(temporary_directory, filesystem_error);
    EXPECT_FALSE(filesystem_error);

    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.query_index.spill")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.query_index_spill.page_backed_implicit_entry_ports" &&
                   std::holds_alternative<bool>(field.value) && std::get<bool>(field.value);
        }) && std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.query_index_spill.page_backed_implicit_entry_port_bytes" &&
                   std::holds_alternative<std::int64_t>(field.value) && std::get<std::int64_t>(field.value) > 0;
        });
    })) << "The P10 summary includes the implicit-entry name descriptors and text arena.";
}

/// Verifies trusted external effect contracts use compact rows and bounded text pages without changing their meaning.
/// @return No value; paged and contiguous-backed models retain exact contract order, identity, and lifetime effect.
TEST(ClassRecoveryQueryIndexSpillTest, ExternalEffectContractsUseBoundedFactPages) {
    telemetry::SpanCaptureScope spans;
    const auto temporary_directory = std::filesystem::temp_directory_path() /
        ("recode-class-recovery-external-effect-contract-pages-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    std::filesystem::create_directories(temporary_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error);
    const auto [lifetime_expected, no_write_expected] = make_external_effect_contract_fixtures();

    {
        ProgramSemanticModel model;
        model.external_lifetime_effect_contracts.reserve(lifetime_expected.size());
        model.external_memory_no_write_contracts.reserve(no_write_expected.size());
        for (const auto& contract : lifetime_expected)
            model.external_lifetime_effect_contracts.push_back(contract);
        for (const auto& contract : no_write_expected)
            model.external_memory_no_write_contracts.push_back(contract);

        SemanticQueryIndexSpillOptions options;
        options.maximum_resident_bytes = 0U;
        options.maximum_spill_bytes = 64U * 1024U;
        options.temporary_directory = temporary_directory;
        options.page_size_bytes = 16U;
        options.maximum_page_cache_bytes = 16U;

        const auto spilled = spill_external_effect_contracts(model, options);
        ASSERT_TRUE(spilled) << spilled.error().message;
        ASSERT_TRUE(model.external_lifetime_effect_contracts.is_backed());
        ASSERT_TRUE(model.external_memory_no_write_contracts.is_backed());
        EXPECT_TRUE(model.external_lifetime_effect_contracts.row_segment().is_paged_backed());
        EXPECT_TRUE(model.external_lifetime_effect_contracts.text_segment().is_paged_backed());
        EXPECT_TRUE(model.external_memory_no_write_contracts.row_segment().is_paged_backed());
        EXPECT_TRUE(model.external_memory_no_write_contracts.text_segment().is_paged_backed());
        EXPECT_EQ(model.external_lifetime_effect_contracts.resident_capacity_bytes(), 0U);
        EXPECT_EQ(model.external_memory_no_write_contracts.resident_capacity_bytes(), 0U);
        EXPECT_EQ(model.external_lifetime_effect_contracts.payload_bytes(),
                  2U * sizeof(SemanticExternalEffectContractRow) +
                      lifetime_expected[0].contract_id.size() + lifetime_expected[0].target_entry.space.name().size() +
                      lifetime_expected[1].contract_id.size() + lifetime_expected[1].target_entry.space.name().size());
        EXPECT_EQ(model.external_memory_no_write_contracts.payload_bytes(),
                  2U * sizeof(SemanticExternalEffectContractRow) +
                      no_write_expected[0].contract_id.size() + no_write_expected[0].target_entry.space.name().size() +
                      no_write_expected[1].contract_id.size() + no_write_expected[1].target_entry.space.name().size());

        // Alternate reads across rows and text pages to force eviction, then confirm copy-out values remain stable.
        EXPECT_EQ(model.external_lifetime_effect_contracts.get(1U), lifetime_expected[1]);
        EXPECT_EQ(model.external_memory_no_write_contracts.get(1U), no_write_expected[1]);
        EXPECT_EQ(model.external_lifetime_effect_contracts.get(0U), lifetime_expected[0]);
        EXPECT_EQ(model.external_memory_no_write_contracts.get(0U), no_write_expected[0]);
        const auto lifetime_row_statistics =
            model.external_lifetime_effect_contracts.row_segment().page_store_statistics();
        const auto lifetime_text_statistics =
            model.external_lifetime_effect_contracts.text_segment().page_store_statistics();
        const auto no_write_row_statistics =
            model.external_memory_no_write_contracts.row_segment().page_store_statistics();
        const auto no_write_text_statistics =
            model.external_memory_no_write_contracts.text_segment().page_store_statistics();
        ASSERT_TRUE(lifetime_row_statistics.has_value());
        ASSERT_TRUE(lifetime_text_statistics.has_value());
        ASSERT_TRUE(no_write_row_statistics.has_value());
        ASSERT_TRUE(no_write_text_statistics.has_value());
        EXPECT_GT(lifetime_row_statistics->page_evictions + lifetime_text_statistics->page_evictions, 0U);
        EXPECT_GT(no_write_row_statistics->page_evictions + no_write_text_statistics->page_evictions, 0U);
        EXPECT_LE(lifetime_row_statistics->peak_resident_pages + lifetime_text_statistics->peak_resident_pages, 2U);
        EXPECT_LE(no_write_row_statistics->peak_resident_pages + no_write_text_statistics->peak_resident_pages, 2U);
    }
    EXPECT_TRUE(std::filesystem::is_empty(temporary_directory, filesystem_error));
    EXPECT_FALSE(filesystem_error);

    {
        ProgramSemanticModel mapped_model;
        mapped_model.external_lifetime_effect_contracts.reserve(lifetime_expected.size());
        mapped_model.external_memory_no_write_contracts.reserve(no_write_expected.size());
        for (const auto& contract : lifetime_expected)
            mapped_model.external_lifetime_effect_contracts.push_back(contract);
        for (const auto& contract : no_write_expected)
            mapped_model.external_memory_no_write_contracts.push_back(contract);

        SemanticQueryIndexSpillOptions options;
        options.maximum_resident_bytes = 0U;
        options.maximum_spill_bytes = 64U * 1024U;
        options.temporary_directory = temporary_directory;
        options.page_size_bytes = 16U;
        options.maximum_page_cache_bytes = 16U;
        options.page_back_external_effect_contracts = false;

        const auto spilled = spill_external_effect_contracts(mapped_model, options);
        ASSERT_TRUE(spilled) << spilled.error().message;
        ASSERT_TRUE(mapped_model.external_lifetime_effect_contracts.is_backed());
        ASSERT_TRUE(mapped_model.external_memory_no_write_contracts.is_backed());
        EXPECT_FALSE(mapped_model.external_lifetime_effect_contracts.row_segment().is_paged_backed());
        EXPECT_FALSE(mapped_model.external_lifetime_effect_contracts.text_segment().is_paged_backed());
        EXPECT_FALSE(mapped_model.external_memory_no_write_contracts.row_segment().is_paged_backed());
        EXPECT_FALSE(mapped_model.external_memory_no_write_contracts.text_segment().is_paged_backed());
        EXPECT_EQ(mapped_model.external_lifetime_effect_contracts.get(1U), lifetime_expected[1]);
        EXPECT_EQ(mapped_model.external_memory_no_write_contracts.get(1U), no_write_expected[1]);
    }
    EXPECT_TRUE(std::filesystem::is_empty(temporary_directory, filesystem_error));
    EXPECT_FALSE(filesystem_error);
    std::filesystem::remove(temporary_directory, filesystem_error);
    EXPECT_FALSE(filesystem_error);

    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.query_index.spill")
            return false;
        const auto has_positive_integer = [&span](std::string_view key) {
            return std::ranges::any_of(span.attributes, [key](const telemetry::Field& field) {
                const auto* value = std::get_if<std::int64_t>(&field.value);
                return field.key == key && value && *value > 0;
            });
        };
        const auto has_boolean = [&span](std::string_view key, bool expected) {
            return std::ranges::any_of(span.attributes, [key, expected](const telemetry::Field& field) {
                const auto* value = std::get_if<bool>(&field.value);
                return field.key == key && value && *value == expected;
            });
        };
        return has_boolean("class_recovery.query_index_spill.page_backed_external_lifetime_contracts", true) &&
            has_boolean("class_recovery.query_index_spill.page_backed_external_no_write_contracts", true) &&
            has_positive_integer("class_recovery.query_index_spill.page_backed_external_lifetime_contract_bytes") &&
            has_positive_integer("class_recovery.query_index_spill.page_backed_external_no_write_contract_bytes");
    })) << "The spill span must expose bounded backing for both contract families.";
}

/// Verifies process-wide page pressure evicts unpinned frames across live semantic spill providers.
/// @return No value; a later provider must evict and reload an earlier provider's row.
TEST(ClassRecoveryQueryIndexSpillTest, ReclaimsPageFramesAcrossLiveProviders) {
    telemetry::SpanCaptureScope spans;
    constexpr std::size_t page_size_bytes = 16U * 1024U * 1024U;
    constexpr std::size_t fact_page_copy_chunk_bytes = 1024U * 1024U;
    constexpr std::size_t provider_count = 5U;
    const auto temporary_directory = std::filesystem::temp_directory_path() /
        ("recode-class-recovery-cross-provider-page-cache-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto rows_per_provider =
        (page_size_bytes + sizeof(SemanticTypeEvidence) - 1U) / sizeof(SemanticTypeEvidence);
    {
        std::array<SemanticRowTable<SemanticTypeEvidence>, provider_count> evidence_tables;
        for (std::size_t provider_index = 0U; provider_index < provider_count; ++provider_index) {
            SemanticQueryIndexSpillOptions options;
            options.maximum_resident_bytes = 0U;
            options.maximum_spill_bytes = 32U * 1024U * 1024U;
            options.temporary_directory = temporary_directory;
            options.page_back_type_evidence = true;
            options.page_size_bytes = page_size_bytes;
            options.maximum_page_cache_bytes = page_size_bytes;

            SemanticModelQueryIndex index;
            index.type_evidence_by_occurrence.push_back(
                SemanticOccurrencePosting{static_cast<std::uint32_t>(provider_index), 0U});
            SemanticRowTable<SemanticTypeEvidence> evidence;
            evidence.reserve(rows_per_provider);
            for (std::size_t row_index = 0U; row_index < rows_per_provider; ++row_index) {
                evidence.push_back(SemanticTypeEvidence{
                    static_cast<std::uint32_t>(provider_index), SemanticTypeKind::integer, 32U,
                    static_cast<std::uint32_t>(row_index), SemanticEvidenceStrength::must,
                    std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
            }

            SemanticRowTable<SemanticUseObservation> use_observations;
            SemanticRowTable<SemanticExactValueGroupRow> exact_value_groups;
            SemanticRowTable<std::uint32_t> exact_value_group_members;
            SemanticRowTable<SemanticDomainRow> semantic_domains;
            SemanticRowTable<std::uint32_t> semantic_domain_members;
            SemanticRowTable<SemanticDomainRuleKind> semantic_domain_rules;
            SemanticRowTable<SemanticPointsToFactRow> points_to_facts;
            SemanticRowTable<std::uint32_t> points_to_support_occurrences;
            SemanticRowTable<SemanticEscapeFact> escape_facts;
            SemanticRowTable<SemanticPendingDependency> pending_dependencies;
            const auto spilled = spill_semantic_model_tables(
                index, evidence, use_observations, exact_value_groups, exact_value_group_members,
                semantic_domains, semantic_domain_members, semantic_domain_rules, points_to_facts,
                points_to_support_occurrences, escape_facts, pending_dependencies, options);
            ASSERT_TRUE(spilled) << spilled.error().message;
            ASSERT_TRUE(evidence.is_paged_backed());
            ASSERT_GE(evidence.backed_bytes(), page_size_bytes);
            const auto before_read = evidence.page_store_statistics();
            ASSERT_TRUE(before_read.has_value());
            ASSERT_EQ(before_read->maximum_resident_pages, 1U);

            evidence_tables[provider_index] = std::move(evidence);
            const auto first_row = evidence_tables[provider_index].read(0U);
            ASSERT_TRUE(first_row) << first_row.error().message;
            EXPECT_EQ(first_row->subject_occurrence, static_cast<std::uint32_t>(provider_index));
            EXPECT_EQ(first_row->provenance_occurrence, 0U);

            // Read a row that straddles or follows the first streamed-write boundary. The provenance ordinal varies
            // per row so this catches an offset error that a first-row-only check would miss.
            const auto row_after_copy_chunk_boundary = fact_page_copy_chunk_bytes / sizeof(SemanticTypeEvidence);
            ASSERT_LT(row_after_copy_chunk_boundary, rows_per_provider);
            const auto boundary_row = evidence_tables[provider_index].read(row_after_copy_chunk_boundary);
            ASSERT_TRUE(boundary_row) << boundary_row.error().message;
            EXPECT_EQ(boundary_row->subject_occurrence, static_cast<std::uint32_t>(provider_index));
            EXPECT_EQ(boundary_row->provenance_occurrence,
                      static_cast<std::uint32_t>(row_after_copy_chunk_boundary));
        }

        std::size_t resident_frames{};
        std::size_t observed_evictions{};
        for (const auto& evidence : evidence_tables) {
            const auto statistics = evidence.page_store_statistics();
            ASSERT_TRUE(statistics.has_value());
            resident_frames += statistics->resident_pages;
            observed_evictions += static_cast<std::size_t>(statistics->page_evictions);
        }
        EXPECT_EQ(resident_frames, 4U)
            << "The 64 MiB process cap retains four 16 MiB pages; admitting the fifth must evict another provider.";
        EXPECT_GE(observed_evictions, 1U);

        const auto final_row_index = rows_per_provider - 1U;
        const auto final_row = evidence_tables.back().read(final_row_index);
        ASSERT_TRUE(final_row) << final_row.error().message;
        EXPECT_EQ(final_row->subject_occurrence, static_cast<std::uint32_t>(provider_count - 1U));
        EXPECT_EQ(final_row->provenance_occurrence, static_cast<std::uint32_t>(final_row_index));

        const auto reloaded_row = evidence_tables.front().read(0U);
        ASSERT_TRUE(reloaded_row) << reloaded_row.error().message;
        EXPECT_EQ(reloaded_row->subject_occurrence, 0U)
            << "An evicted provider must reload the same authoritative fact from its temporary spill file.";
        std::size_t total_evictions_after_reload{};
        for (const auto& evidence : evidence_tables) {
            const auto statistics = evidence.page_store_statistics();
            ASSERT_TRUE(statistics.has_value());
            total_evictions_after_reload += static_cast<std::size_t>(statistics->page_evictions);
        }
        EXPECT_GE(total_evictions_after_reload, 2U);
    }

    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [page_size_bytes](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.query_index.spill.fact_page_file_copy")
            return false;
        const auto copied_bytes = std::ranges::find(
            span.attributes, "class_recovery.query_index_spill.fact_page_file.copied_bytes",
            &telemetry::Field::key);
        return copied_bytes != span.attributes.end() &&
               std::holds_alternative<std::int64_t>(copied_bytes->value) &&
               std::get<std::int64_t>(copied_bytes->value) >= static_cast<std::int64_t>(page_size_bytes);
    })) << "The multi-chunk fact-file test must copy at least 16 MiB through the bounded writer.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.query_index.spill.fact_page_file_copy")
            return false;
        const auto integer_attribute = [&](std::string_view name) -> std::optional<std::int64_t> {
            const auto field = std::ranges::find(span.attributes, name, &telemetry::Field::key);
            if (field == span.attributes.end())
                return std::nullopt;
            if (const auto* value = std::get_if<std::int64_t>(&field->value))
                return *value;
            return std::nullopt;
        };
        const auto logical_bytes =
            integer_attribute("class_recovery.query_index_spill.fact_page_file.logical_payload_bytes");
        const auto physical_bytes =
            integer_attribute("class_recovery.query_index_spill.fact_page_file.physical_payload_bytes");
        const auto compressed_blocks =
            integer_attribute("class_recovery.query_index_spill.fact_page_file.compressed_extent_count");
        const auto directory_bytes =
            integer_attribute("class_recovery.query_index_spill.fact_page_file.directory_bytes");
        return logical_bytes && physical_bytes && compressed_blocks && directory_bytes &&
               *logical_bytes > *physical_bytes && *compressed_blocks > 0 && *directory_bytes > 0;
    })) << "Repetitive authoritative rows must compress while keeping their bounded page directory observable.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.cross_provider_page_eviction_enabled" &&
                       std::holds_alternative<bool>(field.value) && std::get<bool>(field.value);
            });
    })) << "Spill spans must expose the process-wide page-reclamation policy.";
    constexpr auto expected_process_spill_limit = 16LL * 1024LL * 1024LL * 1024LL;
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.query_index.spill")
            return false;
        const auto limit = std::ranges::find(
            span.attributes, "class_recovery.query_index_spill.process_spill_limit_bytes",
            &telemetry::Field::key);
        return limit != span.attributes.end() && std::holds_alternative<std::int64_t>(limit->value) &&
               std::get<std::int64_t>(limit->value) == expected_process_spill_limit;
    })) << "The aggregate spill-file budget must admit the bounded dense L11 spill allowance.";

    std::error_code filesystem_error;
    EXPECT_TRUE(std::filesystem::is_empty(temporary_directory, filesystem_error))
        << "Destroying every table must close all registered providers and remove their spill files.";
    EXPECT_FALSE(filesystem_error);
    std::filesystem::remove(temporary_directory, filesystem_error);
    EXPECT_FALSE(filesystem_error);
}

/// Verifies mapped scratch allocations remain aligned, bounded, and tied to one build-scoped owner.
TEST(ClassRecoveryQueryIndexSpillTest, MappedScratchArenaUsesBoundedFileBackedExtents) {
    const auto temporary_directory = std::filesystem::temp_directory_path() /
        ("recode-class-recovery-mapped-scratch-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    std::filesystem::create_directories(temporary_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error);

    {
        auto created = SemanticMappedScratchArena::create(temporary_directory, 512U, 128U);
        ASSERT_TRUE(created) << created.error().message;
        auto arena = std::move(*created);
        EXPECT_EQ(arena->maximum_bytes(), 512U);
        EXPECT_EQ(arena->mapped_bytes(), 0U) << "Creating an arena must not allocate a scratch file eagerly.";

        void* first = nullptr;
        void* second = nullptr;
        try {
            first = arena->allocate(96U, 64U);
            second = arena->allocate(96U, 128U);
        } catch (const std::bad_alloc&) {
            FAIL() << "Two allocations that fit the configured aggregate mapping budget must succeed.";
        }
        ASSERT_NE(first, nullptr);
        ASSERT_NE(second, nullptr);
        EXPECT_EQ(reinterpret_cast<std::uintptr_t>(first) % 64U, 0U);
        EXPECT_EQ(reinterpret_cast<std::uintptr_t>(second) % 128U, 0U);
        EXPECT_EQ(arena->extent_count(), 2U)
            << "An allocation must never straddle two mappings; the next stable extent serves it whole.";
        EXPECT_EQ(arena->mapped_bytes(), 382U);
        EXPECT_EQ(arena->allocated_bytes(), 192U);

        EXPECT_THROW((void)arena->allocate(200U, 1U), std::bad_alloc)
            << "The mapped extent cap must be enforced before a third extent is created.";
        EXPECT_EQ(arena->mapped_bytes(), 382U);
    }

    EXPECT_TRUE(std::filesystem::is_empty(temporary_directory, filesystem_error))
        << "Destroying the build-scoped arena must close and remove its scratch mappings.";
    EXPECT_FALSE(filesystem_error);
    std::filesystem::remove(temporary_directory, filesystem_error);
    EXPECT_FALSE(filesystem_error);
}

/// Verifies PMR containers can use the arena while keeping their backing extent alive.
TEST(ClassRecoveryQueryIndexSpillTest, MappedScratchArenaSupportsStandardPolymorphicContainers) {
    const auto temporary_directory = std::filesystem::temp_directory_path() /
        ("recode-class-recovery-mapped-scratch-pmr-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    std::filesystem::create_directories(temporary_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error);

    {
        auto created = SemanticMappedScratchArena::create(temporary_directory, 64U * 1024U, 4096U);
        ASSERT_TRUE(created) << created.error().message;
        auto arena = std::move(*created);
        {
            std::pmr::vector<std::uint64_t> values{arena.get()};
            for (std::uint64_t value{}; value < 256U; ++value)
                values.push_back(value * 7U);
            ASSERT_EQ(values.size(), 256U);
            EXPECT_EQ(values.front(), 0U);
            EXPECT_EQ(values.back(), 1785U);
            EXPECT_GT(arena->allocated_bytes(), 0U);
            EXPECT_LE(arena->mapped_bytes(), arena->maximum_bytes());
        }
    }

    EXPECT_TRUE(std::filesystem::is_empty(temporary_directory, filesystem_error));
    EXPECT_FALSE(filesystem_error);
    std::filesystem::remove(temporary_directory, filesystem_error);
    EXPECT_FALSE(filesystem_error);
}

} // namespace recode::services::class_recovery::query_index_spill_indirect_tests
