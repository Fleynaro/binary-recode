// Module purpose: This suite challenges class recovery where pointer provenance is easy to overstate.
// It verifies an overwritten self-link remains a distinct nested object path and that a common raw allocator does
// not merge incompatible pointee layouts. Each Low P-code fixture receives both a DFG/traversal report and a
// separate source-oracle/evidence/layout report, making recovery decisions inspectable without source type hints.
module;

#include <gtest/gtest.h>

export module global_dfg.simple_class_recovery.boundary_integration_tests;

import std;
import recode.core.address;
import recode.core.contracts.global_dfg;
import global_dfg.simple_class_recovery.contracts;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.global_dfg;
import global_dfg.simple_class_recovery;
import recode.test_report_snapshots;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::global_dfg::tests {

using namespace recode::core;
using namespace recode::core::contracts;
using namespace recode::services::global_dfg::simple_class_recovery;
namespace report = recode::services::global_dfg::report;
namespace telemetry = recode::observability::telemetry;

/// Creates one decoded instruction holding a single canonical Low P-code operation.
/// @param name Function identity retained in the instruction key.
/// @param entry Function entry used as the base of this instruction address.
/// @param displacement Byte offset of this instruction from entry.
/// @param low_operation Machine-level operation and operands consumed by graph construction.
/// @param flow Optional decoded control transfer associated with this instruction.
/// @return Portable instruction snapshot that does not contain source-level type metadata.
[[nodiscard]] Instruction recovery_instruction(std::string_view name, std::uint64_t entry,
                                               std::uint64_t displacement, PcodeOp low_operation,
                                               FlowInfo flow = {}) {
    return one_operation_instruction(name, "ram", entry + displacement, std::move(low_operation), std::move(flow));
}

/// Creates the raw direct call used to connect a caller graph to a target graph.
/// @param name Function identity retained in the instruction key.
/// @param entry Caller entry address.
/// @param displacement Call instruction offset from entry.
/// @param target Target function entry embedded in both Low P-code and decoded flow.
/// @return Portable direct-call instruction snapshot.
[[nodiscard]] Instruction recovery_call(std::string_view name, std::uint64_t entry,
                                        std::uint64_t displacement, std::uint64_t target) {
    FlowInfo flow;
    flow.kind = FlowKind::call;
    flow.target = Address{AddressSpaceId{"ram"}, target};
    flow.has_fallthrough = true;
    return recovery_instruction(name, entry, displacement,
                                operation(PcodeOpcode::call, std::nullopt, {storage("const", target)}), flow);
}

/// Creates a raw terminal return with no fabricated result-register operand.
/// @param name Function identity retained in the instruction key.
/// @param entry Function entry address.
/// @param displacement Return instruction offset from entry.
/// @return Portable Low P-code RETURN instruction snapshot.
[[nodiscard]] Instruction recovery_return(std::string_view name, std::uint64_t entry,
                                          std::uint64_t displacement) {
    return recovery_instruction(name, entry, displacement,
                                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                return_flow());
}

/// Finds a local SSA result for one exact machine output range.
/// @param graph Immutable graph whose output values are searched.
/// @param output Register or unique-space storage written by the local operation.
/// @return Matching operation-output iterator or graph.values.end().
[[nodiscard]] std::vector<GlobalDfgValue>::const_iterator recovery_output(const GlobalDfgLocalGraph& graph,
                                                                          const StorageLocation& output) {
    return std::ranges::find_if(graph.values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == output;
    });
}

/// Verifies that a call-input result resolves to one constant through only local COPY definitions.
/// @param result Caller-to-callee input binding returned by the service.
/// @param graph Caller graph that owns any persistent input producer IDs.
/// @param expected Constant expected at this call site.
/// @return True when at least one complete alternative reaches the expected constant without arithmetic folding.
[[nodiscard]] bool recovery_input_reaches_constant(const GlobalDfgResolutionResult& result,
                                                   const GlobalDfgLocalGraph& graph,
                                                   std::uint64_t expected) {
    for (const auto& alternative : result.alternatives) {
        if (alternative.value.constant_value == expected)
            return true;
        if (alternative.value.function != std::optional<FunctionKey>{graph.function} ||
            alternative.value.graph_version != graph.graph_version || !alternative.value.value_id)
            continue;
        auto value = std::ranges::find(graph.values, *alternative.value.value_id, &GlobalDfgValue::id);
        std::set<GlobalDfgId> visited;
        while (value != graph.values.end() && visited.insert(value->id).second &&
               value->kind == GlobalDfgValueKind::operation_output && value->defining_operation) {
            const auto operation = std::ranges::find(graph.operations, *value->defining_operation,
                                                      &GlobalDfgOperation::id);
            if (operation == graph.operations.end() || operation->low_pcode.opcode != PcodeOpcode::copy ||
                operation->inputs.size() != 1U)
                break;
            value = std::ranges::find(graph.values, operation->inputs.front(), &GlobalDfgValue::id);
        }
        if (value != graph.values.end() && value->kind == GlobalDfgValueKind::constant &&
            value->constant_value == expected)
            return true;
    }
    return false;
}

/// Writes a deterministic evidence/layout report through the shared Markdown snapshot policy.
/// @param name Stable report filename stem, separate from the ordinary DFG report name.
/// @param source_model Independent commented C-like oracle shown only to the human reviewer.
/// @param result Machine-derived class-recovery evidence and aggregate types.
/// @param conclusion Test-specific interpretation of the evidence boundary.
/// @return No value; GoogleTest records generated-report write or snapshot mismatch failures.
void verify_recovery_boundary_report(std::string_view name, std::string_view source_model,
                                     const GlobalDfgClassRecoveryResult& result, std::string_view conclusion) {
    std::ostringstream output;
    output << "# Class recovery boundary: " << name << "\n\n"
           << "## Independent source-model oracle\n\n"
           << "This sketch explains the fixture; it is not parsed by the analyzer.\n\n"
           << "```c\n" << source_model << "\n```\n\n"
           << "## Recovered layouts\n\n"
           << "| Type identity | Contributing families | Field offset | Width | Reads | Writes | Pointer target |\n"
           << "|---|---|---:|---:|---:|---:|---|\n";
    for (const auto& type : result.types) {
        const std::string families = type.contributing_families.empty()
                                         ? "none"
                                         : std::accumulate(std::next(type.contributing_families.begin()),
                                                           type.contributing_families.end(),
                                                           type.contributing_families.front(),
                                                           [](std::string left, const std::string& right) {
                                                               return left + ", " + right;
                                                           });
        if (type.fields.empty())
            output << "| " << type.type_id << " | " << families << " | - | - | 0 | 0 | - |\n";
        for (const auto& field : type.fields)
            output << "| " << type.type_id << " | " << families << " | 0x" << std::hex << field.offset << std::dec
                   << " | " << field.width_bytes << " | " << field.read_count << " | " << field.write_count << " | "
                   << field.pointer_target_type_id.value_or("-") << " |\n";
    }
    output << "\n## Field evidence\n\n"
           << "| Function | Field offset | Width | Access | Pointer chain | Discriminator values | Context incomplete |\n"
           << "|---|---:|---:|---|---|---|---|\n";
    for (const auto& evidence : result.evidence) {
        std::string chain;
        for (const auto offset : evidence.pointer_chain) {
            if (!chain.empty())
                chain += " -> ";
            std::ostringstream part;
            part << "0x" << std::hex << offset;
            chain += part.str();
        }
        if (chain.empty())
            chain = "root object";
        std::string discriminators;
        for (const auto value : evidence.discriminator_values) {
            if (!discriminators.empty())
                discriminators += ", ";
            discriminators += std::to_string(value);
        }
        output << "| " << evidence.function.entity.value() << " | 0x" << std::hex << evidence.field_offset << std::dec
               << " | " << evidence.access_width_bytes << " | " << (evidence.is_write ? "write" : "read")
               << " | " << chain << " | " << (discriminators.empty() ? "none" : discriminators) << " | "
               << (evidence.context_incomplete ? "yes" : "no") << " |\n";
    }
    output << "\n## Recovery status\n\n"
           << "- Incomplete: **" << (result.incomplete ? "yes" : "no") << "**\n"
           << "- Visited states: **" << result.visited_states << "**\n"
           << "- Target snapshot revision: **" << result.target_snapshot_version << "**\n"
           << "- Incomplete reasons: **";
    if (result.incomplete_reasons.empty())
        output << "none";
    else
        for (std::size_t index = 0U; index < result.incomplete_reasons.size(); ++index)
            output << (index == 0U ? "" : ", ") << result.incomplete_reasons[index];
    output << "**\n\n## Boundary conclusion\n\n" << conclusion << "\n\n"
           << "```mermaid\nflowchart LR\n";
    std::size_t type_index = 0U;
    for (const auto& type : result.types) {
        const auto node = "T" + std::to_string(type_index++);
        output << node << "[\"" << type.type_id << "\\n" << type.fields.size() << " observed fields\"]\n";
        for (const auto& field : type.fields)
            if (field.pointer_target_type_id) {
                const auto target = std::ranges::find(result.types, *field.pointer_target_type_id,
                                                      &GlobalDfgRecoveredType::type_id);
                if (target != result.types.end()) {
                    const auto target_index = static_cast<std::size_t>(target - result.types.begin());
                    output << node << " -->|offset 0x" << std::hex << field.offset << std::dec << "| T"
                           << target_index << "\n";
                }
            }
    }
    if (result.types.empty())
        output << "Empty[\"no recovered layout\"]\n";
    output << "```\n";
    const auto report_text = output.str();
    const auto category = std::filesystem::path{report::report_category_for_name(name)};
    const auto report_name = std::string{name} + ".md";
    const auto generated_path = std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_REPORT_PATH} / category / report_name;
    const auto snapshot_path =
        std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_GOLDEN_REPORT_PATH} / category / report_name;
    const auto snapshot = recode::tests::report_snapshots::verify_or_rewrite(generated_path, snapshot_path, report_text);
    EXPECT_TRUE(snapshot.success) << snapshot.message;
}

/// Creates one class-recovery candidate pinned to the graph revision built for its fixture.
/// @param family Opaque grouping key for this machine-level candidate layout.
/// @param graph Immutable graph owning the receiver expression and field accesses.
/// @param base Exact first-argument storage used as the candidate object pointer.
/// @param end_exclusive One-past-last field offset included in the scan.
/// @return Revision-pinned class-recovery candidate.
[[nodiscard]] GlobalDfgClassRecoveryCandidate recovery_candidate(std::string family,
                                                                 const GlobalDfgLocalGraph& graph,
                                                                 StorageLocation base,
                                                                 std::int64_t end_exclusive = 0x100) {
    return GlobalDfgClassRecoveryCandidate{std::move(family), graph.function, std::move(base), 0,
                                           end_exclusive, graph.graph_version};
}

/// Verifies an overwritten self-link remains an inter-object pointer path in both DFG traversal and recovered layout.
/// The method first stores `this`, then replaces that field with a distinct argument before following it.
TEST(GlobalDfgClassRecoveryBoundary, OverwrittenSelfLinkKeepsDistinctObjectProvenance) {
    constexpr std::uint64_t constructor_entry = 0x22000U;
    constexpr std::uint64_t method_entry = 0x22100U;
    constexpr std::uint64_t caller_entry = 0x22200U;
    constexpr std::uint64_t object_p = 0x13000U;
    constexpr std::uint64_t object_q = 0x14000U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto tag_address = storage("unique", 0x20U, 8U);
    const auto tag = storage("unique", 0x28U, 4U);
    const auto condition = storage("unique", 0x30U, 1U);
    const auto link_address = storage("unique", 0x38U, 8U);
    const auto linked_pointer = storage("unique", 0x40U, 8U);
    const auto nested_address = storage("unique", 0x48U, 8U);
    const auto nested_value = storage("unique", 0x50U, 4U);
    const std::string constructor_name{"overwrite_link_constructor"};
    const auto constructor = function_input(
        constructor_name, "ram", constructor_entry,
        {recovery_instruction(constructor_name, constructor_entry, 0U,
                              operation(PcodeOpcode::int_add, tag_address, {rcx, storage("const", 4U, 8U)})),
         recovery_instruction(constructor_name, constructor_entry, 1U,
                              operation(PcodeOpcode::store, std::nullopt,
                                        {storage("const", 1U), tag_address, storage("const", 1U, 4U)},
                                        memory_space("ram"))),
         recovery_instruction(constructor_name, constructor_entry, 2U,
                              operation(PcodeOpcode::int_add, link_address, {rcx, storage("const", 0x28U, 8U)})),
         recovery_instruction(constructor_name, constructor_entry, 3U,
                              operation(PcodeOpcode::store, std::nullopt,
                                        {storage("const", 1U), link_address, rcx}, memory_space("ram"))),
         recovery_return(constructor_name, constructor_entry, 4U)});
    const std::string method_name{"overwrite_link_method"};
    const auto method = function_input(
        method_name, "ram", method_entry,
        {recovery_instruction(method_name, method_entry, 0U,
                              operation(PcodeOpcode::int_add, tag_address, {rcx, storage("const", 4U, 8U)})),
         recovery_instruction(method_name, method_entry, 1U,
                              operation(PcodeOpcode::load, tag,
                                        {storage("const", 1U), tag_address}, memory_space("ram"))),
         recovery_instruction(method_name, method_entry, 2U,
                              operation(PcodeOpcode::int_equal, condition, {tag, storage("const", 1U, 4U)})),
         recovery_instruction(method_name, method_entry, 3U,
                              operation(PcodeOpcode::cbranch, std::nullopt,
                                        {storage("const", method_entry + 5U), condition}),
                              conditional_flow("ram", method_entry + 5U)),
         recovery_return(method_name, method_entry, 4U),
         recovery_instruction(method_name, method_entry, 5U,
                              operation(PcodeOpcode::int_add, link_address, {rcx, storage("const", 0x28U, 8U)})),
         recovery_instruction(method_name, method_entry, 6U,
                              operation(PcodeOpcode::store, std::nullopt,
                                        {storage("const", 1U), link_address, rcx}, memory_space("ram"))),
         recovery_instruction(method_name, method_entry, 7U,
                              operation(PcodeOpcode::store, std::nullopt,
                                        {storage("const", 1U), link_address, rdx}, memory_space("ram"))),
         recovery_instruction(method_name, method_entry, 8U,
                              operation(PcodeOpcode::load, linked_pointer,
                                        {storage("const", 1U), link_address}, memory_space("ram"))),
         recovery_instruction(method_name, method_entry, 9U,
                              operation(PcodeOpcode::int_add, nested_address,
                                        {linked_pointer, storage("const", 0x50U, 8U)})),
         recovery_instruction(method_name, method_entry, 10U,
                              operation(PcodeOpcode::load, nested_value,
                                        {storage("const", 1U), nested_address}, memory_space("ram"))),
         recovery_instruction(method_name, method_entry, 11U,
                              operation(PcodeOpcode::copy, rax, {nested_value})),
         recovery_return(method_name, method_entry, 12U)});
    const std::string caller_name{"overwrite_link_caller"};
    const auto caller = function_input(
        caller_name, "ram", caller_entry,
        {recovery_instruction(caller_name, caller_entry, 0U,
                              operation(PcodeOpcode::copy, rcx, {storage("const", object_p, 8U)})),
         recovery_call(caller_name, caller_entry, 1U, constructor_entry),
         recovery_instruction(caller_name, caller_entry, 2U,
                              operation(PcodeOpcode::copy, rcx, {storage("const", object_p, 8U)})),
         recovery_instruction(caller_name, caller_entry, 3U,
                              operation(PcodeOpcode::copy, rdx, {storage("const", object_q, 8U)})),
         recovery_call(caller_name, caller_entry, 4U, method_entry),
         recovery_return(caller_name, caller_entry, 5U)});

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto constructor_graph = service.build_function(constructor);
    const auto method_graph = service.build_function(method);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(constructor_graph);
    ASSERT_TRUE(method_graph);
    ASSERT_TRUE(caller_graph);
    const auto field_read = std::ranges::find_if((*method_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x50;
    });
    ASSERT_NE(field_read, (*method_graph)->memory_accesses.end());
    GlobalDfgClassRecoveryAnalyzer analyzer{service};
    const std::vector<GlobalDfgClassRecoveryCandidate> candidates{
        recovery_candidate("overwrite-link-family", **constructor_graph, rcx),
        recovery_candidate("overwrite-link-family", **method_graph, rcx)};
    const auto recovered = analyzer.recover(candidates);
    ASSERT_TRUE(recovered) << (recovered ? "" : recovered.error().message);
    const auto nested_evidence = std::ranges::find_if(recovered->evidence, [&](const auto& evidence) {
        return evidence.function == method.function.key && evidence.field_offset == 0x50 && !evidence.is_write;
    });
    ASSERT_NE(nested_evidence, recovered->evidence.end());
    EXPECT_EQ(nested_evidence->pointer_chain, (std::vector<std::int64_t>{0x28}))
        << "The later q STORE owns p->link, so the child field remains relative to the pointed-to object.";
    const auto root_layout = std::ranges::find_if(recovered->types, [](const auto& type) {
        return !type.nested_pointer_target && type.type_id == "recovered:overwrite-link-family";
    });
    ASSERT_NE(root_layout, recovered->types.end());
    EXPECT_FALSE(std::ranges::any_of(root_layout->fields, [](const auto& field) {
        return field.offset == 0x50;
    })) << "The nested object's +0x50 field must not be flattened into p's root layout.";
    const auto nested_layout = std::ranges::find_if(recovered->types, [](const auto& type) {
        return type.nested_pointer_target &&
               std::ranges::find(type.contributing_families, "overwrite-link-family") !=
                   type.contributing_families.end();
    });
    ASSERT_NE(nested_layout, recovered->types.end());
    EXPECT_TRUE(std::ranges::any_of(nested_layout->fields, [](const auto& field) {
        return field.offset == 0x50 && field.width_bytes == 4U;
    })) << "The +0x50 read belongs in a separate nested layout reached through p->link.";
    const auto recovered_link = std::ranges::find_if(root_layout->fields, [](const auto& field) {
        return field.offset == 0x28 && field.width_bytes == 8U;
    });
    ASSERT_NE(recovered_link, root_layout->fields.end());
    ASSERT_TRUE(recovered_link->pointer_target_type_id);
    EXPECT_EQ(*recovered_link->pointer_target_type_id, nested_layout->type_id)
        << "The overwritten link should target its observed child layout, not p's self type.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.class_recovery.run" && span.outcome == "ok";
    }));

    const auto linked_value = recovery_output(**method_graph, linked_pointer);
    ASSERT_NE(linked_value, (*method_graph)->values.end());
    ASSERT_TRUE(linked_value->defining_operation);
    const auto link_read = std::ranges::find_if((*method_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x28;
    });
    ASSERT_NE(link_read, (*method_graph)->memory_accesses.end());
    std::vector<const GlobalDfgMemoryAccess*> method_link_stores;
    for (const auto& access : (*method_graph)->memory_accesses)
        if (access.is_write && access.normalized_offset == 0x28)
            method_link_stores.push_back(&access);
    ASSERT_EQ(method_link_stores.size(), 2U);
    const auto link_read_ref = GlobalDfgNodeRef{method.function.key, (*method_graph)->graph_version,
                                                link_read->operation, true};
    const auto self_store_ref = GlobalDfgNodeRef{method.function.key, (*method_graph)->graph_version,
                                                method_link_stores[0]->operation, true};
    const auto replacement_store_ref = GlobalDfgNodeRef{method.function.key, (*method_graph)->graph_version,
                                                        method_link_stores[1]->operation, true};
    const auto link_backward = service.backward_slice(
        GlobalDfgSliceOrigin{method.function.key, linked_value->id, false, (*method_graph)->graph_version});
    const auto nested_data_value = recovery_output(**method_graph, nested_value);
    ASSERT_NE(nested_data_value, (*method_graph)->values.end());
    const auto nested_backward = service.backward_slice(
        GlobalDfgSliceOrigin{method.function.key, nested_data_value->id, false, (*method_graph)->graph_version});
    const auto has_memory_source = [&](const GlobalDfgSliceResult& slice, const GlobalDfgNodeRef& source) {
        return std::ranges::any_of(slice.edges, [&](const auto& edge) {
            return edge.dependency == source && edge.dependent == link_read_ref &&
                   edge.kind == GlobalDfgEdgeKind::memory_content;
        });
    };
    EXPECT_TRUE(has_memory_source(link_backward, replacement_store_ref))
        << "The last exact STORE of q must supply the link LOAD's memory contents.";
    EXPECT_FALSE(has_memory_source(link_backward, self_store_ref))
        << "The earlier p-to-self STORE is killed before the link LOAD and must not survive as a dependency.";
    const auto constructor_self_store = std::ranges::find_if(
        (*constructor_graph)->memory_accesses, [](const auto& access) {
            return access.is_write && access.normalized_offset == 0x28;
        });
    ASSERT_NE(constructor_self_store, (*constructor_graph)->memory_accesses.end());
    const auto constructor_self_ref = GlobalDfgNodeRef{constructor.function.key, (*constructor_graph)->graph_version,
                                                       constructor_self_store->operation, true};
    EXPECT_FALSE(has_memory_source(link_backward, constructor_self_ref))
        << "A constructor's older self-link must not be projected through the later q overwrite.";
    EXPECT_TRUE(has_memory_source(nested_backward, replacement_store_ref))
        << "The final nested-field value must traverse through the q link into its actual producer.";
    EXPECT_FALSE(has_memory_source(nested_backward, self_store_ref))
        << "The final field slice must preserve the same overwrite kill as the intermediate pointer slice.";
    report::verify_function_report(
        service, "OverwrittenSelfLinkKeepsDistinctObjectProvenanceGlobalDfg",
        "The constructor stores the object itself in field +0x28. A later method stores that self-link again, "
        "overwrites it with a distinct q pointer, loads the current link, and reads q+0x50.",
        {{caller, *caller_graph, {{"register:0x8:8", "RCX_object_p"}, {"register:0x10:8", "RDX_object_q"}},
          R"c(uint32_t overwrite_link_caller(void) {
    Object *p = (Object *)0x13000;
    Object *q = (Object *)0x14000;
    return overwrite_link_method(p, q);
})c"},
         {constructor, *constructor_graph, {{"register:0x8:8", "RCX_this"}},
          R"c(void overwrite_link_constructor(Object *p) {
    p->type = 1;
    p->link = p;
})c"},
         {method, *method_graph, {{"register:0x8:8", "RCX_this"}, {"register:0x10:8", "RDX_other"}},
          R"c(uint32_t overwrite_link_method(Object *p, Object *q) {
    if (p->type == 1) {
        p->link = p;
        p->link = q;
        return p->link->field_0x50;
    }
    return 0;
})c"}},
        {"The later STORE, rather than the earlier self-link, supplies the pointer used by the +0x50 read."}, false,
        {}, {}, {{method.function.key, linked_value->id, false, (*method_graph)->graph_version},
                 {method.function.key, nested_data_value->id, false, (*method_graph)->graph_version}},
        false, {},
        report::GlobalDfgReportRoots{std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_REPORT_PATH},
                                     std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_GOLDEN_REPORT_PATH}});
    verify_recovery_boundary_report(
        "OverwrittenSelfLinkKeepsDistinctObjectProvenanceClassRecovery",
        "struct Object {\n"
        "    unsigned int type;\n"
        "    unsigned char reserved[0x24];\n"
        "    Object *link;\n"
        "};\n"
        "struct Other {\n"
        "    unsigned char reserved[0x50];\n"
        "    unsigned int field_0x50;\n"
        "};\n"
        "void overwrite_link_constructor(Object *p);\n"
        "uint32_t overwrite_link_method(Object *p, Other *q);",
        *recovered,
        "The method's +0x50 read must retain pointer path +0x28 after the link is overwritten by q; treating the "
        "constructor's earlier self-link as a permanent identity is incorrect.");
}

/// Verifies identical allocator call targets do not force two incompatible nested layouts into one recovered type.
/// One parent observes a four-byte child field at +0x20 while the other observes an eight-byte field there.
TEST(GlobalDfgClassRecoveryBoundary, CommonAllocatorDoesNotEstablishNestedTypeIdentity) {
    constexpr std::uint64_t allocator_entry = 0x23000U;
    constexpr std::uint64_t small_entry = 0x23100U;
    constexpr std::uint64_t large_entry = 0x23200U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto allocated = storage("unique", 0x20U, 8U);
    const auto parent_field_address = storage("unique", 0x28U, 8U);
    const auto loaded_child = storage("unique", 0x30U, 8U);
    const auto small_field_address = storage("unique", 0x38U, 8U);
    const auto small_field = storage("unique", 0x40U, 4U);
    const auto second_field_address = storage("unique", 0x48U, 8U);
    const auto second_field = storage("unique", 0x50U, 4U);
    const auto wide_field_address = storage("unique", 0x58U, 8U);
    const auto wide_field = storage("unique", 0x60U, 8U);
    const std::string allocator_name{"opaque_raw_allocator"};
    const auto allocator_size = storage("unique", 0x70U, 8U);
    const auto allocator_result = storage("unique", 0x68U, 8U);
    const auto allocator = function_input(
        allocator_name, "ram", allocator_entry,
        {recovery_instruction(allocator_name, allocator_entry, 0U,
                              operation(PcodeOpcode::copy, allocator_size, {rcx})),
         recovery_instruction(allocator_name, allocator_entry, 1U,
                              operation(PcodeOpcode::copy, rax, {allocator_result})),
         recovery_return(allocator_name, allocator_entry, 2U)});
    const auto build_parent = [&](std::string name, std::uint64_t entry, bool wide) {
        const auto saved_self = storage("unique", entry + 0x80U, 8U);
        std::vector<Instruction> instructions;
        // Preserve the receiver in a Low P-code temporary because RCX is volatile across the allocator call.
        instructions.push_back(recovery_instruction(name, entry, 0U,
            operation(PcodeOpcode::copy, saved_self, {rcx})));
        instructions.push_back(recovery_instruction(name, entry, 1U,
            operation(PcodeOpcode::copy, rcx, {storage("const", wide ? 0x40U : 0x30U, 8U)})));
        instructions.push_back(recovery_call(name, entry, 2U, allocator_entry));
        instructions.push_back(recovery_instruction(name, entry, 3U,
            operation(PcodeOpcode::copy, allocated, {rax})));
        instructions.push_back(recovery_instruction(name, entry, 4U,
            operation(PcodeOpcode::int_add, parent_field_address, {saved_self, storage("const", 0x10U, 8U)})));
        instructions.push_back(recovery_instruction(name, entry, 5U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U), parent_field_address, allocated}, memory_space("ram"))));
        instructions.push_back(recovery_instruction(name, entry, 6U,
            operation(PcodeOpcode::load, loaded_child,
                      {storage("const", 1U), parent_field_address}, memory_space("ram"))));
        if (wide) {
            instructions.push_back(recovery_instruction(name, entry, 7U,
                operation(PcodeOpcode::int_add, wide_field_address,
                          {loaded_child, storage("const", 0x20U, 8U)})));
            instructions.push_back(recovery_instruction(name, entry, 8U,
                operation(PcodeOpcode::load, wide_field,
                          {storage("const", 1U), wide_field_address}, memory_space("ram"))));
            instructions.push_back(recovery_instruction(name, entry, 9U,
                operation(PcodeOpcode::int_add, second_field_address,
                          {loaded_child, storage("const", 0x30U, 8U)})));
            instructions.push_back(recovery_instruction(name, entry, 10U,
                operation(PcodeOpcode::load, second_field,
                          {storage("const", 1U), second_field_address}, memory_space("ram"))));
        } else {
            instructions.push_back(recovery_instruction(name, entry, 7U,
                operation(PcodeOpcode::int_add, small_field_address,
                          {loaded_child, storage("const", 0x20U, 8U)})));
            instructions.push_back(recovery_instruction(name, entry, 8U,
                operation(PcodeOpcode::load, small_field,
                          {storage("const", 1U), small_field_address}, memory_space("ram"))));
            instructions.push_back(recovery_instruction(name, entry, 9U,
                operation(PcodeOpcode::int_add, second_field_address,
                          {loaded_child, storage("const", 0x30U, 8U)})));
            instructions.push_back(recovery_instruction(name, entry, 10U,
                operation(PcodeOpcode::load, second_field,
                          {storage("const", 1U), second_field_address}, memory_space("ram"))));
        }
        const auto return_source = wide ? wide_field : small_field;
        instructions.push_back(recovery_instruction(
            name, entry, 11U,
            operation(wide ? PcodeOpcode::copy : PcodeOpcode::int_zext, rax, {return_source})));
        instructions.push_back(recovery_return(name, entry, 12U));
        return function_input(std::move(name), "ram", entry, std::move(instructions));
    };
    const auto small = build_parent("small_allocation_parent", small_entry, false);
    const auto large = build_parent("large_allocation_parent", large_entry, true);

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto allocator_graph = service.build_function(allocator);
    const auto small_graph = service.build_function(small);
    const auto large_graph = service.build_function(large);
    ASSERT_TRUE(allocator_graph);
    ASSERT_TRUE(small_graph);
    ASSERT_TRUE(large_graph);
    const auto small_allocator_call = std::ranges::find_if((*small_graph)->call_boundaries, [&](const auto& call) {
        return call.direct_target == allocator_entry;
    });
    const auto large_allocator_call = std::ranges::find_if((*large_graph)->call_boundaries, [&](const auto& call) {
        return call.direct_target == allocator_entry;
    });
    ASSERT_NE(small_allocator_call, (*small_graph)->call_boundaries.end());
    ASSERT_NE(large_allocator_call, (*large_graph)->call_boundaries.end());
    const auto small_size = service.resolve_call_input(
        small_allocator_call->id, GlobalDfgLocation{rcx, false, {}});
    const auto large_size = service.resolve_call_input(
        large_allocator_call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(small_size);
    ASSERT_TRUE(large_size);
    ASSERT_FALSE(small_size->has_unresolved_remainder) << small_size->incomplete_reason;
    ASSERT_FALSE(large_size->has_unresolved_remainder) << large_size->incomplete_reason;
    EXPECT_TRUE(recovery_input_reaches_constant(*small_size, **small_graph, 0x30U));
    EXPECT_TRUE(recovery_input_reaches_constant(*large_size, **large_graph, 0x40U));
    GlobalDfgClassRecoveryAnalyzer analyzer{service};
    const std::vector<GlobalDfgClassRecoveryCandidate> candidates{
        recovery_candidate("family-small-parent", **small_graph,
                           storage("unique", small_entry + 0x80U, 8U)),
        recovery_candidate("family-large-parent", **large_graph,
                           storage("unique", large_entry + 0x80U, 8U))};
    const auto recovered = analyzer.recover(candidates);
    ASSERT_TRUE(recovered) << (recovered ? "" : recovered.error().message);
    const auto small_parent = std::ranges::find_if(recovered->types, [](const auto& type) {
        return !type.nested_pointer_target && type.type_id == "recovered:family-small-parent";
    });
    const auto large_parent = std::ranges::find_if(recovered->types, [](const auto& type) {
        return !type.nested_pointer_target && type.type_id == "recovered:family-large-parent";
    });
    ASSERT_NE(small_parent, recovered->types.end());
    ASSERT_NE(large_parent, recovered->types.end());
    const auto* small_parent_type = &*small_parent;
    const auto* large_parent_type = &*large_parent;
    const auto small_pointer = std::ranges::find_if(small_parent_type->fields, [](const auto& field) {
        return field.offset == 0x10 && field.width_bytes == 8U;
    });
    const auto large_pointer = std::ranges::find_if(large_parent_type->fields, [](const auto& field) {
        return field.offset == 0x10 && field.width_bytes == 8U;
    });
    ASSERT_NE(small_pointer, small_parent_type->fields.end());
    ASSERT_NE(large_pointer, large_parent_type->fields.end());
    ASSERT_TRUE(small_pointer->pointer_target_type_id);
    ASSERT_TRUE(large_pointer->pointer_target_type_id);
    EXPECT_NE(small_pointer->pointer_target_type_id, large_pointer->pointer_target_type_id)
        << "A shared raw allocator does not prove the two parent fields point to the same source type.";
    const auto small_target_iterator = std::ranges::find(recovered->types, *small_pointer->pointer_target_type_id,
                                                         &GlobalDfgRecoveredType::type_id);
    const auto large_target_iterator = std::ranges::find(recovered->types, *large_pointer->pointer_target_type_id,
                                                         &GlobalDfgRecoveredType::type_id);
    ASSERT_NE(small_target_iterator, recovered->types.end());
    ASSERT_NE(large_target_iterator, recovered->types.end());
    const auto* small_target = &*small_target_iterator;
    const auto* large_target = &*large_target_iterator;
    EXPECT_NE(std::ranges::find_if(small_target->fields, [](const auto& field) {
                  return field.offset == 0x20 && field.width_bytes == 4U;
              }), small_target->fields.end());
    EXPECT_NE(std::ranges::find_if(large_target->fields, [](const auto& field) {
                  return field.offset == 0x20 && field.width_bytes == 8U;
              }), large_target->fields.end());
    EXPECT_NE(std::ranges::find_if(small_target->fields, [](const auto& field) {
                  return field.offset == 0x30 && field.width_bytes == 4U;
              }), small_target->fields.end());
    EXPECT_NE(std::ranges::find_if(large_target->fields, [](const auto& field) {
                  return field.offset == 0x30 && field.width_bytes == 4U;
              }), large_target->fields.end());
    EXPECT_FALSE(recovered->incomplete)
        << "The selected receiver and all child-field addresses are fully modeled in this fixture.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.class_recovery.aggregate";
    }));

    const auto small_field_value = recovery_output(**small_graph, small_field);
    const auto large_field_value = recovery_output(**large_graph, wide_field);
    ASSERT_NE(small_field_value, (*small_graph)->values.end());
    ASSERT_NE(large_field_value, (*large_graph)->values.end());
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_output";
    })) << "Pointee identity must be based on the allocator's resolved output effect, not its direct target address.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_input";
    })) << "The different allocator size requests must remain bound to their individual call sites.";
    verify_recovery_boundary_report(
        "CommonAllocatorDoesNotEstablishNestedTypeIdentityClassRecovery",
        "struct SmallChild {\n"
        "    unsigned char reserved[0x20];\n"
        "    unsigned int field_0x20;\n"
        "    unsigned char reserved_0x24[0x0c];\n"
        "    unsigned int field_0x30;\n"
        "};\n"
        "struct LargeChild {\n"
        "    unsigned char reserved[0x20];\n"
        "    unsigned long long field_0x20;\n"
        "    unsigned char reserved_0x28[0x08];\n"
        "    unsigned int field_0x30;\n"
        "};\n"
        "struct SmallParent {\n"
        "    unsigned char reserved[0x10];\n"
        "    SmallChild *child;\n"
        "};\n"
        "struct LargeParent {\n"
        "    unsigned char reserved[0x10];\n"
        "    LargeChild *child;\n"
        "};\n"
        "void *opaque_raw_allocator(size_t byte_count);",
        *recovered,
        "The common allocator receives size requests 0x30 and 0x40, but neither its shared target nor those "
        "arguments establish pointee identity. Preserve both observed widths at +0x20 in separate layouts.");
    report::verify_function_report(
        service, "CommonAllocatorDoesNotEstablishNestedTypeIdentityGlobalDfg",
        "Two unrelated parent families call one raw allocator with size requests 0x30 and 0x40, store its result "
        "at +0x10, then read conflicting child widths at +0x20 and a compatible field at +0x30.",
        {{allocator, *allocator_graph, {{"register:0x0:8", "RAX"}},
          R"c(void *opaque_raw_allocator(size_t byte_count) { return unknown_allocator_result; })c"},
         {small, *small_graph, {{"register:0x8:8", "RCX_parent"}, {"register:0x0:8", "RAX"}},
          R"c(uint32_t small_parent(void *self) {
    void *saved_self = self;
    saved_self->child = opaque_raw_allocator(0x30);
    uint32_t observed_other = *(uint32_t *)((uint8_t *)saved_self->child + 0x30);
    return saved_self->child->small_value_0x20;
})c"},
         {large, *large_graph, {{"register:0x8:8", "RCX_parent"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t large_parent(void *self) {
    void *saved_self = self;
    saved_self->child = opaque_raw_allocator(0x40);
    uint32_t observed_other = *(uint32_t *)((uint8_t *)saved_self->child + 0x30);
    return saved_self->child->wide_value_0x20;
})c"}},
        {"Both parents reference one allocator target, but the resulting nested field widths remain incompatible.",
         "The recovered target identities stay separate unless machine evidence proves a shared object constructor."},
        false, {}, {},
        {{small.function.key, small_field_value->id, false, (*small_graph)->graph_version},
         {large.function.key, large_field_value->id, false, (*large_graph)->graph_version}},
        false, {},
        report::GlobalDfgReportRoots{std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_REPORT_PATH},
                                     std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_GOLDEN_REPORT_PATH}});
}

} // namespace recode::services::global_dfg::tests
