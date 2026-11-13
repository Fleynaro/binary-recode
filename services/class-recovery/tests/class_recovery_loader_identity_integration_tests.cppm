// Module purpose: Exercise the supported PE loader output as the source of durable Program Semantic Model image
// identities, including relocation of the same loaded module between independent Global DFG generations.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.tests.loader_identity;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.binary;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.contracts.pe_loader;
import recode.core.pcode_opcode;
import recode.core.relocation;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.source_manifest;
import recode.service.global_dfg;
import recode.service.pe_loader;
import global_dfg.test_support;

namespace recode::services::class_recovery::tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::PcodeOpcode;
namespace telemetry = recode::observability::telemetry;
namespace global_dfg_tests = recode::services::global_dfg::tests;

/// Creates the smallest valid Low P-code body for checking durable function/value identities at a mapped PE entry.
/// @param entry Current absolute code address for the mapped image generation.
/// @param code_space Address-space name selected by the PE architecture model.
/// @return One return instruction whose identity is independent of process-local DFG allocation state.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput pe_entry_identity_fixture(std::uint64_t entry,
                                                                                         std::string code_space) {
    const std::string name{"pe_loader_identity_entry"};
    using global_dfg_tests::function_input;
    using global_dfg_tests::one_operation_instruction;
    using global_dfg_tests::operation;
    using global_dfg_tests::return_flow;
    using global_dfg_tests::storage;
    return function_input(name, code_space, entry,
                          {one_operation_instruction(name, code_space, entry,
                                                     operation(PcodeOpcode::return_op, std::nullopt,
                                                               {storage("const", 0U, 8U)}),
                                                     return_flow())});
}

/// Verifies actual PE loader identity facts feed module-relative semantic anchors across an ASLR-style base change.
TEST(ClassRecoveryLoaderIdentityIntegration, PeLoaderSourceIdentitySurvivesModuleRelocation) {
    telemetry::SpanCaptureScope spans;
    recode::services::pe_loader::PeLoaderService pe_loader;

    recode::core::BinaryArtifact artifact;
    artifact.id = recode::core::ArtifactId{"class-recovery-pe-loader-identity"};
    artifact.display_name = "Class Recovery PE loader identity fixture";
    artifact.format = "pe";
    artifact.locator = PE_LOADER_TEST_FIXTURE;
    artifact.primary = true;
    const auto loaded = pe_loader.load(artifact, {});
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    ASSERT_FALSE(loaded->artifact.sha256.empty());
    ASSERT_GT(loaded->details.image_size, 0U);
    ASSERT_LT(loaded->details.entry_point_rva, loaded->details.image_size);

    const auto image = pe_loader.open(PE_LOADER_TEST_FIXTURE);
    ASSERT_TRUE(image) << (image ? "" : image.error().message);
    const auto preferred_entry = loaded->details.image_base + loaded->details.entry_point_rva;
    ASSERT_TRUE((*image)->is_executable(Address{AddressSpaceId{"ram"}, preferred_entry}));

    constexpr std::uint64_t relocation_delta = 0x10000000U;
    ASSERT_LE(loaded->details.image_base,
              std::numeric_limits<std::uint64_t>::max() - relocation_delta - loaded->details.image_size);
    const auto relocated_base = loaded->details.image_base + relocation_delta;
    const std::array first_module{
        recode::services::class_recovery::PeModuleSourceInput{
            "primary-pe-instance", std::cref(*loaded),
            Address{loaded->architecture.code_space, loaded->details.image_base}},
    };
    const auto first_source_result = recode::services::class_recovery::build_pe_source_manifest(
        first_module, recode::services::class_recovery::PeModuleInventoryCoverage::exhaustive);
    ASSERT_TRUE(first_source_result) << (first_source_result ? "" : first_source_result.error().message);
    const auto first_source = *first_source_result;

    const std::array first_memory_module{
        recode::services::class_recovery::PeModuleMemorySourceInput{first_module.front(), std::cref(**image)},
    };
    const auto first_machine_data_result =
        recode::services::class_recovery::build_pe_machine_data_snapshot(first_memory_module);
    ASSERT_TRUE(first_machine_data_result)
        << (first_machine_data_result ? "" : first_machine_data_result.error().message);
    const auto first_machine_data = *first_machine_data_result;
    ASSERT_FALSE(first_machine_data.regions.empty());
    EXPECT_GT(first_machine_data.materialized_byte_count, 0U);

    const std::array relocated_module{
        recode::services::class_recovery::PeModuleSourceInput{
            "primary-pe-instance", std::cref(*loaded), Address{loaded->architecture.code_space, relocated_base}},
    };
    const auto relocated_source_result = recode::services::class_recovery::build_pe_source_manifest(
        relocated_module, recode::services::class_recovery::PeModuleInventoryCoverage::exhaustive);
    ASSERT_TRUE(relocated_source_result) << (relocated_source_result ? "" : relocated_source_result.error().message);
    const auto relocated_source = *relocated_source_result;
    const std::array relocated_memory_module{
        recode::services::class_recovery::PeModuleMemorySourceInput{relocated_module.front(), std::cref(**image)},
    };
    const auto relocated_machine_data_result =
        recode::services::class_recovery::build_pe_machine_data_snapshot(relocated_memory_module);
    ASSERT_TRUE(relocated_machine_data_result)
        << (relocated_machine_data_result ? "" : relocated_machine_data_result.error().message);
    const auto relocated_machine_data = *relocated_machine_data_result;
    ASSERT_EQ(first_machine_data.regions.size(), relocated_machine_data.regions.size());
    EXPECT_EQ(first_machine_data.materialized_byte_count, relocated_machine_data.materialized_byte_count);
    EXPECT_EQ(first_machine_data.relocations.size(), relocated_machine_data.relocations.size());
    for (std::size_t index = 0; index < first_machine_data.regions.size(); ++index) {
        EXPECT_EQ(first_machine_data.regions[index].start.offset + relocation_delta,
                  relocated_machine_data.regions[index].start.offset);
        EXPECT_EQ(first_machine_data.regions[index].bytes, relocated_machine_data.regions[index].bytes);
        EXPECT_EQ(first_machine_data.regions[index].read_only, relocated_machine_data.regions[index].read_only);
        EXPECT_EQ(first_machine_data.regions[index].executable, relocated_machine_data.regions[index].executable);
        EXPECT_EQ(first_machine_data.regions[index].readable, relocated_machine_data.regions[index].readable);
        EXPECT_EQ(first_machine_data.regions[index].memory_big_endian,
                  relocated_machine_data.regions[index].memory_big_endian);
        const auto source_region = std::ranges::find_if(loaded->memory_regions, [&](const auto& candidate) {
            return candidate.range.start == first_machine_data.regions[index].start;
        });
        ASSERT_NE(source_region, loaded->memory_regions.end());
        EXPECT_EQ(first_machine_data.regions[index].read_only, !source_region->permissions.writable);
        EXPECT_EQ(first_machine_data.regions[index].executable, source_region->permissions.executable);
        EXPECT_EQ(first_machine_data.regions[index].readable, source_region->permissions.readable);
    }
    for (std::size_t index = 0; index < first_machine_data.relocations.size(); ++index) {
        EXPECT_EQ(first_machine_data.relocations[index].place.offset + relocation_delta,
                  relocated_machine_data.relocations[index].place.offset);
        EXPECT_EQ(first_machine_data.relocations[index].width_bytes,
                  relocated_machine_data.relocations[index].width_bytes);
        EXPECT_EQ(first_machine_data.relocations[index].kind, relocated_machine_data.relocations[index].kind);
    }
    ASSERT_TRUE(recode::core::contracts::semantic_program_source_manifest_is_valid(first_source));
    ASSERT_TRUE(recode::core::contracts::semantic_program_source_manifest_is_valid(relocated_source));
    ASSERT_EQ(first_source.modules.front().image_content_id, relocated_source.modules.front().image_content_id);
    ASSERT_EQ(first_source.image_set_content_id, relocated_source.image_set_content_id);
    ASSERT_NE(first_source.modules.front().load_base, relocated_source.modules.front().load_base);

    auto first_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto relocated_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    const auto first_image_revision = first_global_dfg->replace_machine_data(
        first_machine_data.regions, first_machine_data.relocations);
    const auto relocated_image_revision = relocated_global_dfg->replace_machine_data(
        relocated_machine_data.regions, relocated_machine_data.relocations);
    ASSERT_TRUE(first_image_revision) << (first_image_revision ? "" : first_image_revision.error().message);
    ASSERT_TRUE(relocated_image_revision)
        << (relocated_image_revision ? "" : relocated_image_revision.error().message);
    const auto first_machine_manifest = first_global_dfg->get_machine_data_manifest(*first_image_revision);
    const auto relocated_machine_manifest =
        relocated_global_dfg->get_machine_data_manifest(*relocated_image_revision);
    ASSERT_TRUE(first_machine_manifest) << (first_machine_manifest ? "" : first_machine_manifest.error().message);
    ASSERT_TRUE(relocated_machine_manifest)
        << (relocated_machine_manifest ? "" : relocated_machine_manifest.error().message);
    ASSERT_EQ(first_machine_manifest->regions.size(), relocated_machine_manifest->regions.size());
    ASSERT_EQ(first_machine_manifest->mapped_byte_count, first_machine_data.materialized_byte_count);
    ASSERT_EQ(relocated_machine_manifest->mapped_byte_count, relocated_machine_data.materialized_byte_count);
    for (std::size_t index = 0; index < first_machine_manifest->regions.size(); ++index) {
        EXPECT_EQ(first_machine_manifest->regions[index].relocation_normalized_content_id,
                  relocated_machine_manifest->regions[index].relocation_normalized_content_id);
    }

    const auto first_nonempty_region = first_machine_data.regions.front();
    const auto read_size = static_cast<std::uint32_t>(std::min<std::size_t>(16U, first_nonempty_region.bytes.size()));
    const auto first_image_read = first_global_dfg->read_machine_data(
        first_nonempty_region.start, read_size,
        GlobalDfgMachineDataReadPolicy{read_size, *first_image_revision});
    ASSERT_TRUE(first_image_read) << (first_image_read ? "" : first_image_read.error().message);
    ASSERT_TRUE(first_image_read->complete);
    ASSERT_FALSE(first_image_read->chunks.empty());
    EXPECT_TRUE(std::ranges::equal(first_image_read->chunks.front().bytes,
                                   std::span<const std::uint8_t>{first_nonempty_region.bytes}.first(read_size)));

    std::size_t supported_base_relocation_count{};
    for (const auto& source_relocation : loaded->relocations) {
        const bool highlow = source_relocation.type == "IMAGE_REL_BASED_3" && source_relocation.width == 4U;
        const bool dir64 = source_relocation.type == "IMAGE_REL_BASED_10" && source_relocation.width == 8U;
        if (!highlow && !dir64)
            continue;
        ++supported_base_relocation_count;
        const auto mapped_relocation = std::ranges::find_if(
            first_machine_manifest->relocations, [&](const auto& relocation) {
                return relocation.place == source_relocation.target;
            });
        ASSERT_NE(mapped_relocation, first_machine_manifest->relocations.end());
        ASSERT_EQ(mapped_relocation->width_bytes, source_relocation.width);
        ASSERT_EQ(mapped_relocation->kind, GlobalDfgRelocationKind::absolute);
        ASSERT_TRUE(mapped_relocation->target);
        const auto source_pointer_bytes = (*image)->read(source_relocation.target, source_relocation.width);
        ASSERT_TRUE(source_pointer_bytes) << (source_pointer_bytes ? "" : source_pointer_bytes.error().message);
        std::uint64_t raw_pointer{};
        for (std::size_t index = 0; index < source_pointer_bytes->size(); ++index)
            raw_pointer |= static_cast<std::uint64_t>(source_pointer_bytes->values()[index]) << (index * 8U);
        const auto pointer_mask = source_relocation.width == 8U
                                      ? std::numeric_limits<std::uint64_t>::max()
                                      : ((std::uint64_t{1U} << (source_relocation.width * 8U)) - 1U);
        EXPECT_EQ(mapped_relocation->target->offset, raw_pointer & pointer_mask);

        const auto relocated_relocation = std::ranges::find_if(
            relocated_machine_manifest->relocations, [&](const auto& relocation) {
                return relocation.place.space == source_relocation.target.space &&
                       relocation.place.offset == source_relocation.target.offset + relocation_delta;
            });
        ASSERT_NE(relocated_relocation, relocated_machine_manifest->relocations.end());
        ASSERT_TRUE(relocated_relocation->target);
        EXPECT_EQ(relocated_relocation->width_bytes, source_relocation.width);
        EXPECT_EQ(relocated_relocation->kind, GlobalDfgRelocationKind::absolute);
        EXPECT_EQ(relocated_relocation->target->offset, (raw_pointer + relocation_delta) & pointer_mask);
    }
    EXPECT_GT(supported_base_relocation_count, 0U)
        << "The real PE fixture must exercise at least one supported HIGHLOW or DIR64 fixup.";

    const auto first_entry = loaded->details.image_base + loaded->details.entry_point_rva;
    const auto relocated_entry = relocated_base + loaded->details.entry_point_rva;
    const auto code_space = loaded->architecture.code_space.name();
    const auto first_graph = first_global_dfg->build_function(pe_entry_identity_fixture(first_entry, code_space));
    const auto relocated_graph =
        relocated_global_dfg->build_function(pe_entry_identity_fixture(relocated_entry, code_space));
    ASSERT_TRUE(first_graph) << (first_graph ? "" : first_graph.error().message);
    ASSERT_TRUE(relocated_graph) << (relocated_graph ? "" : relocated_graph.error().message);

    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto first_model = class_recovery->build(*first_global_dfg, "pe-loader-image-identity-v1", {}, first_source);
    const auto relocated_model =
        class_recovery->build(*relocated_global_dfg, "pe-loader-image-identity-v1", {}, relocated_source);
    ASSERT_TRUE(first_model) << (first_model ? "" : first_model.error().message);
    ASSERT_TRUE(relocated_model) << (relocated_model ? "" : relocated_model.error().message);
    ASSERT_EQ((*first_model)->functions.size(), 1U);
    ASSERT_EQ((*relocated_model)->functions.size(), 1U);
    EXPECT_EQ((*first_model)->functions.front().function_anchor,
              (*relocated_model)->functions.front().function_anchor);
    EXPECT_EQ((*first_model)->functions.front().function_content_id,
              (*relocated_model)->functions.front().function_content_id);
    EXPECT_EQ((*first_model)->model_id, (*relocated_model)->model_id);
    EXPECT_EQ((*first_model)->functions.front().module_relative_entry,
              std::optional<std::uint64_t>{loaded->details.entry_point_rva});
    EXPECT_EQ((*relocated_model)->functions.front().module_relative_entry,
              (*first_model)->functions.front().module_relative_entry);

    const auto& first_data = (*first_model)->data_manifest;
    const auto& relocated_data = (*relocated_model)->data_manifest;
    ASSERT_EQ(first_data.modules.size(), 1U);
    ASSERT_EQ(relocated_data.modules.size(), 1U);
    const auto& first_module_data = first_data.modules.front();
    const auto& relocated_module_data = relocated_data.modules.front();
    EXPECT_EQ(first_module_data.module_identity, "primary-pe-instance");
    EXPECT_EQ(relocated_module_data.module_identity, first_module_data.module_identity);
    EXPECT_EQ(first_module_data.image_size, loaded->details.image_size);
    EXPECT_EQ(relocated_module_data.image_size, first_module_data.image_size);
    EXPECT_EQ(first_module_data.covered_byte_count, first_machine_manifest->mapped_byte_count);
    EXPECT_EQ(relocated_module_data.covered_byte_count, relocated_machine_manifest->mapped_byte_count);
    EXPECT_EQ(first_module_data.region_count, first_machine_manifest->regions.size());
    EXPECT_EQ(relocated_module_data.region_count, relocated_machine_manifest->regions.size());
    EXPECT_EQ(first_module_data.relocation_count, first_machine_manifest->relocations.size());
    EXPECT_EQ(relocated_module_data.relocation_count, relocated_machine_manifest->relocations.size());
    EXPECT_EQ(first_module_data.complete_image_coverage, relocated_module_data.complete_image_coverage);
    EXPECT_EQ(first_module_data.identity_is_module_relative, relocated_module_data.identity_is_module_relative);
    EXPECT_EQ(first_module_data.relocation_normalized_content_id,
              relocated_module_data.relocation_normalized_content_id);
    EXPECT_EQ(first_data.all_modules_fully_covered, first_module_data.complete_image_coverage);
    EXPECT_EQ(first_data.all_modules_fully_covered, relocated_data.all_modules_fully_covered);
    const bool derived_identity_is_justified =
        (*first_model)->source_manifest.module_mapping_is_complete &&
        (*first_model)->source_manifest.target_architecture_identity.has_value() &&
        first_data.all_modules_fully_covered && first_module_data.identity_is_module_relative &&
        first_module_data.relocation_normalized_content_id.has_value();
    EXPECT_EQ(first_data.derived_image_set_content_id.has_value(), derived_identity_is_justified)
        << "A derived image-set identity requires complete inventory, architecture, exact byte coverage, and "
           "stable relocation equations.";
    EXPECT_EQ(first_data.derived_image_set_content_id.has_value(),
              relocated_data.derived_image_set_content_id.has_value());
    EXPECT_EQ(first_data.derived_image_set_content_id, relocated_data.derived_image_set_content_id);
    if (!first_module_data.complete_image_coverage || !first_module_data.identity_is_module_relative)
        EXPECT_FALSE(first_data.derived_image_set_content_id)
            << "Partial bytes or unresolved relocation semantics must not produce a derived full-image identity.";

    ASSERT_EQ(first_data.regions.size(), relocated_data.regions.size());
    for (std::size_t index = 0U; index < first_data.regions.size(); ++index) {
        const auto& first_region = first_data.regions[index];
        const auto& relocated_region = relocated_data.regions[index];
        EXPECT_EQ(first_region.absolute_start.offset + relocation_delta, relocated_region.absolute_start.offset);
        EXPECT_EQ(first_region.module_identity, relocated_region.module_identity);
        EXPECT_EQ(first_region.module_relative_start, relocated_region.module_relative_start);
        EXPECT_EQ(first_region.content_id, relocated_region.content_id);
        EXPECT_EQ(first_region.relocation_normalized_content_id, relocated_region.relocation_normalized_content_id);
    }

    const auto expect_all_node_anchors_equal = [](const auto& first, const auto& relocated) {
        ASSERT_EQ(first.occurrences.size(), relocated.occurrences.size());
        for (std::uint32_t occurrence = 0U; occurrence < first.occurrences.size(); ++occurrence) {
            const auto first_node = recode::core::contracts::stable_node_reference(first, occurrence);
            const auto relocated_node = recode::core::contracts::stable_node_reference(relocated, occurrence);
            ASSERT_TRUE(first_node);
            ASSERT_TRUE(relocated_node);
            EXPECT_EQ(first_node->function_anchor, relocated_node->function_anchor);
            EXPECT_EQ(first_node->function_content_id, relocated_node->function_content_id);
            EXPECT_EQ(first_node->kind, relocated_node->kind);
            EXPECT_EQ(first_node->node_anchor, relocated_node->node_anchor);
        }
    };
    expect_all_node_anchors_equal(**first_model, **relocated_model);

    // The module source map spans the image extent, while the exact machine-data inventory intentionally retains
    // only loader regions. Place a provider-supplied function in one of those image gaps to prove the RVA anchor does
    // not depend on a byte-region row at the function entry.
    std::vector<std::pair<std::uint64_t, std::uint64_t>> mapped_rva_ranges;
    mapped_rva_ranges.reserve(loaded->memory_regions.size());
    for (const auto& region : loaded->memory_regions) {
        const auto relative_start = region.range.start.offset - loaded->details.image_base;
        const auto relative_end = region.range.end.offset - loaded->details.image_base + 1U;
        mapped_rva_ranges.emplace_back(relative_start, relative_end);
    }
    std::ranges::sort(mapped_rva_ranges);
    std::optional<std::uint64_t> unmapped_rva;
    std::uint64_t covered_rva_end{};
    for (const auto& [range_start, range_end] : mapped_rva_ranges) {
        if (range_start > covered_rva_end) {
            unmapped_rva = covered_rva_end;
            break;
        }
        covered_rva_end = std::max(covered_rva_end, range_end);
    }
    if (!unmapped_rva && covered_rva_end < loaded->details.image_size)
        unmapped_rva = covered_rva_end;
    ASSERT_TRUE(unmapped_rva.has_value())
        << "The real PE fixture must contain at least one RVA absent from the exact memory-region inventory.";
    const auto gap_entry = loaded->details.image_base + *unmapped_rva;
    const auto relocated_gap_entry = relocated_base + *unmapped_rva;
    auto first_gap_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto relocated_gap_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    ASSERT_TRUE(first_gap_global_dfg->replace_machine_data(first_machine_data.regions,
                                                           first_machine_data.relocations));
    ASSERT_TRUE(relocated_gap_global_dfg->replace_machine_data(relocated_machine_data.regions,
                                                               relocated_machine_data.relocations));
    ASSERT_TRUE(first_gap_global_dfg->build_function(pe_entry_identity_fixture(gap_entry, code_space)));
    ASSERT_TRUE(relocated_gap_global_dfg->build_function(
        pe_entry_identity_fixture(relocated_gap_entry, code_space)));
    const auto first_gap_model =
        class_recovery->build(*first_gap_global_dfg, "pe-loader-image-gap-identity-v1", {}, first_source);
    const auto relocated_gap_model = class_recovery->build(
        *relocated_gap_global_dfg, "pe-loader-image-gap-identity-v1", {}, relocated_source);
    ASSERT_TRUE(first_gap_model) << (first_gap_model ? "" : first_gap_model.error().message);
    ASSERT_TRUE(relocated_gap_model) << (relocated_gap_model ? "" : relocated_gap_model.error().message);
    ASSERT_EQ((*first_gap_model)->functions.size(), 1U);
    ASSERT_EQ((*relocated_gap_model)->functions.size(), 1U);
    EXPECT_EQ((*first_gap_model)->functions.front().module_relative_entry, unmapped_rva);
    EXPECT_EQ((*relocated_gap_model)->functions.front().module_relative_entry, unmapped_rva);
    EXPECT_EQ((*first_gap_model)->functions.front().function_anchor,
              (*relocated_gap_model)->functions.front().function_anchor);
    expect_all_node_anchors_equal(**first_gap_model, **relocated_gap_model);

    const auto captured_spans = spans.spans();
    const auto has_span_result = [&](std::string_view span_name, std::string_view expected_result) {
        return std::ranges::any_of(captured_spans, [&](const auto& span) {
            if (span.name != span_name)
                return false;
            return std::ranges::any_of(span.attributes, [&](const auto& field) {
                if (field.key != "recode.result")
                    return false;
                const auto* value = std::get_if<std::string>(&field.value);
                return value && *value == expected_result;
            });
        });
    };
    EXPECT_TRUE(has_span_result("pe_loader.materialize_facts", "materialized"));
    EXPECT_TRUE(has_span_result("class_recovery.pe_machine_data.build", "complete") ||
                has_span_result("class_recovery.pe_machine_data.build", "partial_unknown_relocation_extent"));
    EXPECT_TRUE(has_span_result("class_recovery.pe_source_manifest.build", "built_exhaustive"));
    const auto source_manifest_span = std::ranges::find(captured_spans, "class_recovery.pe_source_manifest.build",
                                                        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(source_manifest_span, captured_spans.end());
    const auto input_module_count = std::ranges::find(source_manifest_span->attributes,
                                                      "class_recovery.source_manifest.input_module_count",
                                                      &telemetry::Field::key);
    ASSERT_NE(input_module_count, source_manifest_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&input_module_count->value), nullptr);
    EXPECT_EQ(std::get<std::int64_t>(input_module_count->value), 1);
    const auto exhaustive_inventory = std::ranges::find(source_manifest_span->attributes,
                                                        "class_recovery.source_manifest.inventory_is_exhaustive",
                                                        &telemetry::Field::key);
    ASSERT_NE(exhaustive_inventory, source_manifest_span->attributes.end());
    ASSERT_NE(std::get_if<bool>(&exhaustive_inventory->value), nullptr);
    EXPECT_TRUE(std::get<bool>(exhaustive_inventory->value));
    const auto build_span = std::ranges::find(captured_spans, "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, captured_spans.end());
    const auto module_count = std::ranges::find(build_span->attributes, "class_recovery.module_mapping_count",
                                                &telemetry::Field::key);
    ASSERT_NE(module_count, build_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&module_count->value), nullptr);
    EXPECT_EQ(std::get<std::int64_t>(module_count->value), 1);
    const auto complete_mapping = std::ranges::find(build_span->attributes,
                                                    "class_recovery.module_mapping_is_complete",
                                                    &telemetry::Field::key);
    ASSERT_NE(complete_mapping, build_span->attributes.end());
    ASSERT_NE(std::get_if<bool>(&complete_mapping->value), nullptr);
    EXPECT_TRUE(std::get<bool>(complete_mapping->value));
}

/// Verifies canonical image-set identity ignores provider ordering and generation-specific module bases.
TEST(ClassRecoveryLoaderIdentityIntegration, CompleteMultiModuleIdentityIgnoresOrderAndRebasing) {
    telemetry::SpanCaptureScope spans;
    recode::services::pe_loader::PeLoaderService pe_loader;
    recode::core::BinaryArtifact artifact;
    artifact.id = recode::core::ArtifactId{"class-recovery-pe-multimodule-identity"};
    artifact.display_name = "Class Recovery PE multi-module identity fixture";
    artifact.format = "pe";
    artifact.locator = PE_LOADER_TEST_FIXTURE;
    artifact.primary = true;
    const auto loaded = pe_loader.load(artifact, {});
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);

    constexpr std::uint64_t relocation_delta = 0x10000000U;
    const auto image_size = static_cast<std::uint64_t>(loaded->details.image_size);
    ASSERT_LE(loaded->details.image_base,
              std::numeric_limits<std::uint64_t>::max() - relocation_delta - image_size - 0x10000U);
    const auto second_base = loaded->details.image_base + image_size + 0x10000U;
    const std::array first_inputs{
        recode::services::class_recovery::PeModuleSourceInput{
            "module-alpha", std::cref(*loaded), Address{loaded->architecture.code_space, loaded->details.image_base}},
        recode::services::class_recovery::PeModuleSourceInput{
            "module-beta", std::cref(*loaded), Address{loaded->architecture.code_space, second_base}},
    };
    const auto first = recode::services::class_recovery::build_pe_source_manifest(
        first_inputs, recode::services::class_recovery::PeModuleInventoryCoverage::exhaustive);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);

    const auto rebased_beta_base = loaded->details.image_base + relocation_delta;
    const auto rebased_alpha_base = second_base + relocation_delta;
    const std::array reordered_rebased_inputs{
        recode::services::class_recovery::PeModuleSourceInput{
            "module-beta", std::cref(*loaded), Address{loaded->architecture.code_space, rebased_beta_base}},
        recode::services::class_recovery::PeModuleSourceInput{
            "module-alpha", std::cref(*loaded), Address{loaded->architecture.code_space, rebased_alpha_base}},
    };
    const auto rebased = recode::services::class_recovery::build_pe_source_manifest(
        reordered_rebased_inputs, recode::services::class_recovery::PeModuleInventoryCoverage::exhaustive);
    ASSERT_TRUE(rebased) << (rebased ? "" : rebased.error().message);

    ASSERT_EQ(first->modules.size(), 2U);
    ASSERT_EQ(rebased->modules.size(), 2U);
    EXPECT_EQ(first->image_set_content_id, rebased->image_set_content_id);
    EXPECT_EQ(first->target_architecture_identity, rebased->target_architecture_identity);
    EXPECT_NE(first->modules[0].load_base, rebased->modules[0].load_base);
    EXPECT_NE(first->modules[0].module_identity, rebased->modules[0].module_identity);
    EXPECT_EQ(first->modules[0].module_identity, "module-alpha");
    EXPECT_EQ(rebased->modules[0].module_identity, "module-beta");
}

/// Verifies both supported PE base-relocation formulas across upward and downward image-base changes.
TEST(ClassRecoveryLoaderIdentityIntegration, SupportedRelocationFormsUseWidthModularBaseDelta) {
    recode::services::pe_loader::PeLoaderService pe_loader;
    recode::core::BinaryArtifact artifact;
    artifact.id = recode::core::ArtifactId{"class-recovery-pe-relocation-widths"};
    artifact.display_name = "Class Recovery PE relocation-width fixture";
    artifact.format = "pe";
    artifact.locator = PE_LOADER_TEST_FIXTURE;
    artifact.primary = true;
    auto loaded_result = pe_loader.load(artifact, {});
    ASSERT_TRUE(loaded_result) << (loaded_result ? "" : loaded_result.error().message);
    auto loaded = std::move(*loaded_result);
    const auto image = pe_loader.open(PE_LOADER_TEST_FIXTURE);
    ASSERT_TRUE(image) << (image ? "" : image.error().message);

    const auto safe_region = std::ranges::find_if(loaded.memory_regions, [&](const auto& region) {
        const auto size = region.range.end.offset - region.range.start.offset + 1U;
        return size >= 24U && std::ranges::none_of(loaded.relocations, [&](const auto& relocation) {
                   return relocation.target.space == region.range.start.space &&
                          region.range.contains(relocation.target);
               });
    });
    ASSERT_NE(safe_region, loaded.memory_regions.end());

    const auto highlow_place = Address{safe_region->range.start.space, safe_region->range.start.offset + 1U};
    const auto dir64_place = Address{safe_region->range.start.space, safe_region->range.start.offset + 8U};
    const auto highlow_bytes = (*image)->read(highlow_place, 4U);
    const auto dir64_bytes = (*image)->read(dir64_place, 8U);
    ASSERT_TRUE(highlow_bytes) << (highlow_bytes ? "" : highlow_bytes.error().message);
    ASSERT_TRUE(dir64_bytes) << (dir64_bytes ? "" : dir64_bytes.error().message);
    const auto decode_little_endian = [](std::span<const std::uint8_t> bytes) {
        std::uint64_t value{};
        for (std::size_t index = 0U; index < bytes.size(); ++index)
            value |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
        return value;
    };
    const auto raw_highlow = decode_little_endian(highlow_bytes->view());
    const auto raw_dir64 = decode_little_endian(dir64_bytes->view());
    loaded.relocations.push_back(
        recode::core::Relocation{highlow_place, 4U, "IMAGE_REL_BASED_3", 0, "synthetic_highlow"});
    loaded.relocations.push_back(
        recode::core::Relocation{dir64_place, 8U, "IMAGE_REL_BASED_10", 0, "synthetic_dir64"});

    const auto preferred_base = static_cast<std::uint64_t>(loaded.details.image_base);
    const auto lower_base = preferred_base / 2U;
    constexpr std::uint64_t upward_delta = 0x10000000U;
    ASSERT_LE(preferred_base, std::numeric_limits<std::uint64_t>::max() - upward_delta -
                                  loaded.details.image_size);
    ASSERT_LE(lower_base, std::numeric_limits<std::uint64_t>::max() - loaded.details.image_size);

    const auto read_at_base = [&](std::uint64_t base) {
        const std::array input{
            recode::services::class_recovery::PeModuleMemorySourceInput{
                recode::services::class_recovery::PeModuleSourceInput{
                    "relocation-form-module", std::cref(loaded),
                    Address{loaded.architecture.data_space, base}},
                std::cref(**image)},
        };
        return recode::services::class_recovery::build_pe_machine_data_snapshot(input);
    };
    const std::array<std::uint64_t, 3U> bases{preferred_base, preferred_base + upward_delta, lower_base};
    for (const auto base : bases) {
        const auto snapshot = read_at_base(base);
        ASSERT_TRUE(snapshot) << (snapshot ? "" : snapshot.error().message);
        ASSERT_GE(snapshot->relocations.size(), 2U);
        const auto verify_relocation = [&](Address source_place, std::uint8_t width, std::uint64_t raw_value) {
            const auto mapped_place = Address{source_place.space,
                                              base + (source_place.offset - preferred_base)};
            const auto actual = std::ranges::find(snapshot->relocations, mapped_place,
                                                  &GlobalDfgMachineDataRelocation::place);
            ASSERT_NE(actual, snapshot->relocations.end());
            EXPECT_EQ(actual->width_bytes, width);
            EXPECT_EQ(actual->kind, GlobalDfgRelocationKind::absolute);
            ASSERT_TRUE(actual->target);
            const auto mask = width == 8U ? std::numeric_limits<std::uint64_t>::max()
                                          : ((std::uint64_t{1U} << (width * 8U)) - 1U);
            const auto expected = (raw_value + (base - preferred_base)) & mask;
            EXPECT_EQ(actual->target->offset, expected)
                << "Relocation target must use modulo arithmetic at the encoded field width.";
        };
        verify_relocation(highlow_place, 4U, raw_highlow);
        verify_relocation(dir64_place, 8U, raw_dir64);
    }
}

/// Verifies incomplete inventories retain per-module mappings but cannot claim one complete image-set identity.
TEST(ClassRecoveryLoaderIdentityIntegration, PartialInventoryDoesNotClaimImageSetIdentity) {
    recode::services::pe_loader::PeLoaderService pe_loader;
    recode::core::BinaryArtifact artifact;
    artifact.id = recode::core::ArtifactId{"class-recovery-pe-partial-identity"};
    artifact.display_name = "Class Recovery PE partial identity fixture";
    artifact.format = "pe";
    artifact.locator = PE_LOADER_TEST_FIXTURE;
    artifact.primary = true;
    const auto loaded = pe_loader.load(artifact, {});
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    const std::array partial_input{
        recode::services::class_recovery::PeModuleSourceInput{
            "known-module", std::cref(*loaded), Address{loaded->architecture.code_space, loaded->details.image_base}},
    };

    const auto partial = recode::services::class_recovery::build_pe_source_manifest(
        partial_input, recode::services::class_recovery::PeModuleInventoryCoverage::partial);
    ASSERT_TRUE(partial) << (partial ? "" : partial.error().message);
    EXPECT_FALSE(partial->module_mapping_is_complete);
    EXPECT_FALSE(partial->image_set_content_id);
    EXPECT_TRUE(partial->target_architecture_identity);
    EXPECT_EQ(partial->modules.size(), 1U);
}

/// Verifies opaque relocation extents never expose placeholder bytes as stable constants and materialization is capped.
TEST(ClassRecoveryLoaderIdentityIntegration, UnknownRelocationExtentQuarantinesBytesAndHonorsMemoryBudget) {
    telemetry::SpanCaptureScope spans;
    recode::services::pe_loader::PeLoaderService pe_loader;
    recode::core::BinaryArtifact artifact;
    artifact.id = recode::core::ArtifactId{"class-recovery-pe-unknown-relocation-extent"};
    artifact.display_name = "Class Recovery PE unknown relocation extent fixture";
    artifact.format = "pe";
    artifact.locator = PE_LOADER_TEST_FIXTURE;
    artifact.primary = true;
    const auto loaded_result = pe_loader.load(artifact, {});
    ASSERT_TRUE(loaded_result) << (loaded_result ? "" : loaded_result.error().message);
    auto loaded = *loaded_result;
    const auto image = pe_loader.open(PE_LOADER_TEST_FIXTURE);
    ASSERT_TRUE(image) << (image ? "" : image.error().message);

    const auto safe_region = std::ranges::find_if(loaded.memory_regions, [&](const auto& region) {
        const auto size = region.range.end.offset - region.range.start.offset + 1U;
        return size > 16U && std::ranges::none_of(loaded.relocations, [&](const auto& relocation) {
                   return relocation.target.space == region.range.start.space &&
                          region.range.contains(relocation.target);
               });
    });
    ASSERT_NE(safe_region, loaded.memory_regions.end());
    constexpr std::uint64_t unknown_place_delta = 8U;
    const auto known_unsupported_place = Address{safe_region->range.start.space,
                                                  safe_region->range.start.offset + 2U};
    const auto unknown_place = Address{safe_region->range.start.space,
                                       safe_region->range.start.offset + unknown_place_delta};
    loaded.relocations.push_back(recode::core::Relocation{
        known_unsupported_place, 2U, "IMAGE_REL_BASED_1", 7, "synthetic_known_width_unsupported_formula"});
    loaded.relocations.push_back(
        recode::core::Relocation{unknown_place, 0U, "IMAGE_REL_BASED_99", 0, "synthetic_unknown_extent"});

    const std::array source_module{
        recode::services::class_recovery::PeModuleMemorySourceInput{
            recode::services::class_recovery::PeModuleSourceInput{
                "unknown-extent-module", std::cref(loaded),
                Address{loaded.architecture.code_space, loaded.details.image_base}},
            std::cref(**image)},
    };
    const auto snapshot_result = recode::services::class_recovery::build_pe_machine_data_snapshot(source_module);
    ASSERT_TRUE(snapshot_result) << (snapshot_result ? "" : snapshot_result.error().message);
    const auto snapshot = *snapshot_result;
    EXPECT_EQ(snapshot.coverage,
              recode::services::class_recovery::PeMachineDataCoverage::partial_unknown_relocation_extent);
    EXPECT_EQ(snapshot.unknown_extent_relocation_count, 1U);
    EXPECT_GT(snapshot.omitted_unknown_extent_byte_count, 0U);
    const auto quarantined_region = std::ranges::find_if(snapshot.regions, [&](const auto& region) {
        return region.start == safe_region->range.start;
    });
    ASSERT_NE(quarantined_region, snapshot.regions.end());
    EXPECT_EQ(quarantined_region->bytes.size(), unknown_place_delta);
    const auto unresolved_formula = std::ranges::find_if(snapshot.relocations, [&](const auto& relocation) {
        return relocation.place == known_unsupported_place;
    });
    ASSERT_NE(unresolved_formula, snapshot.relocations.end());
    EXPECT_EQ(unresolved_formula->width_bytes, 2U);
    EXPECT_EQ(unresolved_formula->kind, GlobalDfgRelocationKind::unknown);
    EXPECT_FALSE(unresolved_formula->target)
        << "Known-width unsupported formulas remain explicit unknowns instead of exact absolute pointers.";
    EXPECT_EQ(unresolved_formula->addend, 7);

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    const auto revision = global_dfg->replace_machine_data(snapshot.regions, snapshot.relocations);
    ASSERT_TRUE(revision) << (revision ? "" : revision.error().message);
    const auto unknown_byte_read = global_dfg->read_machine_data(
        unknown_place, 1U, GlobalDfgMachineDataReadPolicy{1U, *revision});
    ASSERT_TRUE(unknown_byte_read) << (unknown_byte_read ? "" : unknown_byte_read.error().message);
    EXPECT_FALSE(unknown_byte_read->complete);
    EXPECT_EQ(unknown_byte_read->mapped_byte_count, 0U);
    EXPECT_TRUE(unknown_byte_read->relocations.empty());

    const auto over_budget = recode::services::class_recovery::build_pe_machine_data_snapshot(
        source_module, recode::services::class_recovery::PeMachineDataMaterializationPolicy{1U, 1U});
    ASSERT_FALSE(over_budget);
    EXPECT_EQ(over_budget.error().code, recode::core::DiagnosticCode::resource_unavailable);

    const auto captured_spans = spans.spans();
    const auto partial_build_span = std::ranges::find(captured_spans, "class_recovery.pe_machine_data.build",
                                                      &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(partial_build_span, captured_spans.end());
    EXPECT_TRUE(std::ranges::any_of(partial_build_span->attributes, [](const auto& field) {
        if (field.key != "recode.result")
            return false;
        const auto* value = std::get_if<std::string>(&field.value);
        return value && *value == "partial_unknown_relocation_extent";
    }));
}

/// Verifies malformed loader facts, incompatible architectures, duplicate identities, and overlapping maps are rejected.
TEST(ClassRecoveryLoaderIdentityIntegration, RejectsInvalidOrInconsistentLoaderModuleFacts) {
    recode::services::pe_loader::PeLoaderService pe_loader;
    recode::core::BinaryArtifact artifact;
    artifact.id = recode::core::ArtifactId{"class-recovery-pe-invalid-identity"};
    artifact.display_name = "Class Recovery PE invalid identity fixture";
    artifact.format = "pe";
    artifact.locator = PE_LOADER_TEST_FIXTURE;
    artifact.primary = true;
    const auto loaded = pe_loader.load(artifact, {});
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);

    EXPECT_FALSE(recode::services::class_recovery::build_pe_source_manifest(
        std::span<const recode::services::class_recovery::PeModuleSourceInput>{},
        recode::services::class_recovery::PeModuleInventoryCoverage::partial));

    auto invalid_digest = *loaded;
    invalid_digest.artifact.sha256 = "not-a-sha256";
    const std::array invalid_digest_input{
        recode::services::class_recovery::PeModuleSourceInput{
            "module", std::cref(invalid_digest),
            Address{invalid_digest.architecture.code_space, invalid_digest.details.image_base}},
    };
    const auto bad_digest = recode::services::class_recovery::build_pe_source_manifest(
        invalid_digest_input, recode::services::class_recovery::PeModuleInventoryCoverage::exhaustive);
    EXPECT_FALSE(bad_digest);
    const auto invalid_coverage = recode::services::class_recovery::build_pe_source_manifest(
        invalid_digest_input, static_cast<recode::services::class_recovery::PeModuleInventoryCoverage>(0xffU));
    EXPECT_FALSE(invalid_coverage);

    auto incompatible_architecture = *loaded;
    incompatible_architecture.architecture.compiler_spec_id += "-other";
    constexpr std::uint64_t image_gap = 0x10000U;
    const auto second_base = static_cast<std::uint64_t>(loaded->details.image_base) +
                             loaded->details.image_size + image_gap;
    const std::array mismatched_inputs{
        recode::services::class_recovery::PeModuleSourceInput{
            "module-one", std::cref(*loaded), Address{loaded->architecture.code_space, loaded->details.image_base}},
        recode::services::class_recovery::PeModuleSourceInput{
            "module-two", std::cref(incompatible_architecture),
            Address{incompatible_architecture.architecture.code_space, second_base}},
    };
    const auto mixed_architecture = recode::services::class_recovery::build_pe_source_manifest(
        mismatched_inputs, recode::services::class_recovery::PeModuleInventoryCoverage::exhaustive);
    EXPECT_FALSE(mixed_architecture);
    if (!mixed_architecture)
        EXPECT_EQ(mixed_architecture.error().code, recode::core::DiagnosticCode::conflict);

    const std::array duplicate_id_inputs{
        recode::services::class_recovery::PeModuleSourceInput{
            "same-module", std::cref(*loaded), Address{loaded->architecture.code_space, loaded->details.image_base}},
        recode::services::class_recovery::PeModuleSourceInput{
            "same-module", std::cref(*loaded), Address{loaded->architecture.code_space, second_base}},
    };
    EXPECT_FALSE(recode::services::class_recovery::build_pe_source_manifest(
        duplicate_id_inputs, recode::services::class_recovery::PeModuleInventoryCoverage::exhaustive));

    const std::array overlapping_inputs{
        recode::services::class_recovery::PeModuleSourceInput{
            "module-one", std::cref(*loaded), Address{loaded->architecture.code_space, loaded->details.image_base}},
        recode::services::class_recovery::PeModuleSourceInput{
            "module-two", std::cref(*loaded), Address{loaded->architecture.code_space, loaded->details.image_base}},
    };
    EXPECT_FALSE(recode::services::class_recovery::build_pe_source_manifest(
        overlapping_inputs, recode::services::class_recovery::PeModuleInventoryCoverage::exhaustive));
}

/// Exercises source-module lookup and machine-data aggregation at the validated manifest module-count limit.
TEST(ClassRecoveryLoaderIdentityIntegration, MaximumModuleManifestAggregatesMachineDataWithoutLosingOwnership) {
    constexpr std::size_t module_count = 4096U;
    constexpr std::uint64_t first_base = 0x100000U;
    constexpr std::uint64_t module_stride = 0x1000U;
    constexpr std::uint64_t image_size = 0x100U;
    constexpr std::uint64_t machine_data_rva = 0x10U;
    telemetry::SpanCaptureScope spans;

    SemanticProgramSourceManifest source_manifest;
    source_manifest.target_architecture_identity = "synthetic-x64";
    source_manifest.module_mapping_is_complete = true;
    source_manifest.modules.reserve(module_count);
    std::vector<GlobalDfgMachineDataRegion> data_regions;
    std::vector<GlobalDfgMachineDataRelocation> data_relocations;
    data_regions.reserve(module_count);
    data_relocations.reserve(module_count);

    for (std::size_t index = 0U; index < module_count; ++index) {
        const auto base = first_base + static_cast<std::uint64_t>(index) * module_stride;
        auto module_identity = std::string{"module-"} + std::to_string(index);
        source_manifest.modules.push_back(SemanticModuleImageMapping{
            module_identity, "synthetic-image-content", Address{AddressSpaceId{"ram"}, base}, image_size});

        std::vector<std::uint8_t> bytes(16U, static_cast<std::uint8_t>(index & 0xffU));
        const auto relocation_place = Address{AddressSpaceId{"ram"}, base + machine_data_rva};
        data_regions.push_back(GlobalDfgMachineDataRegion{relocation_place, std::move(bytes), true, false,
                                                          std::nullopt, true});
        data_relocations.push_back(GlobalDfgMachineDataRelocation{
            relocation_place, 8U, Address{AddressSpaceId{"ram"}, base + 0x80U}, 0,
            GlobalDfgRelocationKind::absolute});
    }

    ASSERT_TRUE(semantic_program_source_manifest_is_valid(source_manifest));
    ASSERT_EQ(source_manifest.modules.size(), module_count);
    for (std::size_t index = 0U; index < module_count; ++index) {
        const auto& module = source_manifest.modules[index];
        const auto* mapped = semantic_module_for_address(
            source_manifest, Address{module.load_base.space, module.load_base.offset + 0x80U});
        ASSERT_NE(mapped, nullptr);
        EXPECT_EQ(mapped->module_identity, module.module_identity);
    }
    EXPECT_EQ(semantic_module_for_address(source_manifest,
                                          Address{AddressSpaceId{"ram"}, first_base - 1U}), nullptr);
    EXPECT_EQ(semantic_module_for_address(source_manifest,
                                          Address{AddressSpaceId{"ram"},
                                                  first_base + static_cast<std::uint64_t>(module_count - 1U) *
                                                                   module_stride +
                                                               image_size}),
              nullptr);

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    ASSERT_TRUE(global_dfg->replace_machine_data(data_regions, data_relocations));
    ASSERT_TRUE(global_dfg->build_function(
        pe_entry_identity_fixture(first_base + 0xf0U, "ram")));
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto model = class_recovery->build(*global_dfg, "maximum-module-manifest-v1", {}, source_manifest);
    ASSERT_TRUE(model) << (model ? "" : model.error().message);

    const auto& data_manifest = (*model)->data_manifest;
    ASSERT_EQ(data_manifest.regions.size(), module_count);
    ASSERT_EQ(data_manifest.relocations.size(), module_count);
    ASSERT_EQ(data_manifest.modules.size(), module_count);
    EXPECT_FALSE(data_manifest.all_modules_fully_covered);
    EXPECT_FALSE(data_manifest.derived_image_set_content_id);
    for (std::size_t index = 0U; index < module_count; ++index) {
        const auto& module = data_manifest.modules[index];
        EXPECT_EQ(module.module_identity, source_manifest.modules[index].module_identity);
        EXPECT_EQ(module.image_size, image_size);
        EXPECT_EQ(module.covered_byte_count, 16U);
        EXPECT_EQ(module.region_count, 1U);
        EXPECT_EQ(module.relocation_count, 1U);
        EXPECT_FALSE(module.complete_image_coverage);
        EXPECT_FALSE(module.relocation_normalized_content_id);
        EXPECT_TRUE(module.identity_is_module_relative);
    }

    const auto captured_spans = spans.spans();
    const auto data_manifest_span = std::ranges::find(captured_spans, "class_recovery.build_machine_data_manifest",
                                                       &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(data_manifest_span, captured_spans.end());
    const auto module_count_attribute = std::ranges::find(
        data_manifest_span->attributes, "class_recovery.data_module_count", &telemetry::Field::key);
    ASSERT_NE(module_count_attribute, data_manifest_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&module_count_attribute->value), nullptr);
    EXPECT_EQ(std::get<std::int64_t>(module_count_attribute->value), static_cast<std::int64_t>(module_count));
}

} // namespace recode::services::class_recovery::tests
