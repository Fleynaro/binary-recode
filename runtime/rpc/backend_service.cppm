// Module Purpose: Routes JSON-RPC requests into project, analysis, debugger, and trace-recording services, and
// prepares bounded snapshot ABI candidates from analyzed metadata or identity-matched PDB procedure/member records.
// Snapshot target facts stay private here because only RPC orchestration combines project facts into recorder schemas.
// It owns transport-to-domain validation and serialization while coordinators and providers own runtime behavior.
export module recode.runtime.rpc.backend_service;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.observability.telemetry;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.protocol.methods;
import recode.runtime.rpc.service.listing_row;
import recode.runtime.rpc.service.listing;
import recode.runtime.rpc.service.functions;
import recode.runtime.rpc.service.types;
import recode.runtime.rpc.service.analysis;
import recode.runtime.rpc.service.events;
import recode.runtime.rpc.service.project;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.search;
import recode.runtime.rpc.service.source.type_rendering;
import recode.runtime.rpc.service.source.artifact_change_set;
import recode.runtime.rpc.service.source.generated_global_symbol;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.rpc.service.source.text_builder;
import recode.runtime.rpc.service.source.mutations;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.mapping;
import recode.runtime.rpc.service.source.resolution;
import recode.runtime.rpc.service.source.tree;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.snapshot_abi;
import recode.runtime.rpc.trace_recording;
import recode.runtime.rpc.analyzer_test_fixture;
import recode.service.debugger.win_ttd.recorder;
import recode.service.debugger.win_ttd;
import recode.service.test_snapshots.high_pcode_schema;
import recode.service.test_snapshots.snapshot_json;
import analyzer_pdb_universal;
import pe_loader;
import analyzer;
import std;

export namespace recode::runtime::rpc {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace api = recode::runtime::api;
namespace project = recode::runtime::project;
namespace telemetry = recode::observability::telemetry;
namespace trace_model = recode::core::trace_recording;
namespace ttd_recorder = recode::services::debugger::win_ttd::recorder;
namespace win_ttd = recode::services::debugger::win_ttd;
namespace test_snapshots = recode::services::test_snapshots;
namespace runtime_snapshot_abi = recode::runtime::rpc::snapshot_abi;
namespace pdb_universal = recode::pdb::universal;
// The PE loader intentionally exports the portable namespace `pe` at module scope.
namespace pe = ::pe;
namespace source = recode::runtime::rpc::service::source;
using recode::runtime::rpc::TraceRecordingCoordinator;
using recode::runtime::rpc::service::AnalysisRpcService;
using recode::runtime::rpc::service::EventsRpcService;
using recode::runtime::rpc::service::FunctionRpcContext;
using recode::runtime::rpc::service::FunctionRpcService;
using recode::runtime::rpc::service::HypothesisSnapshotLeaseRegistry;
using recode::runtime::rpc::service::listing_row_address;
using recode::runtime::rpc::service::ListingRow;
using recode::runtime::rpc::service::ListingRpcContext;
using recode::runtime::rpc::service::ListingRpcService;
using recode::runtime::rpc::service::ProjectRpcContext;
using recode::runtime::rpc::service::ProjectRpcService;
using recode::runtime::rpc::service::ProjectStatusSnapshot;
using recode::runtime::rpc::service::RuntimePatchArtifactService;
using recode::runtime::rpc::service::RuntimePatchFunctionSource;
using recode::runtime::rpc::service::RuntimePatchImplementation;
using recode::runtime::rpc::service::SearchRpcContext;
using recode::runtime::rpc::service::SearchRpcService;
using recode::runtime::rpc::service::TypeRpcContext;
using recode::runtime::rpc::service::TypeRpcService;
using recode::runtime::rpc::service::WorkspaceSnapshot;
using recode::runtime::rpc::service::source::ArtifactChangeSet;
using recode::runtime::rpc::service::source::GeneratedFunctionArtifact;
using recode::runtime::rpc::service::source::GeneratedGlobalSymbol;
using recode::runtime::rpc::service::source::GeneratedSourceRepository;
using recode::runtime::rpc::service::source::SourceResolutionContext;
using recode::runtime::rpc::service::source::SourceResolutionService;
using recode::runtime::rpc::service::source::TypeRendering;

} // namespace recode::runtime::rpc

namespace recode::runtime::rpc {
namespace {

namespace snapshot_facts {

/// Describes canonical analyzed type details needed while the RPC layer builds a snapshot schema.
/// This is kept private to backend orchestration because no service or provider consumes the unresolved ABI facts.
struct SnapshotAbiTypeFacts {
    /// Resolved primitive, aggregate, or pointer kind from the analyzed type graph.
    core::DataTypeKind kind{core::DataTypeKind::unknown};
    /// Exact argument or return width from the analyzed type catalog, in bytes.
    std::uint32_t size{};
    /// Signedness used when interpreting scalar bytes described by this type.
    bool signed_value{};
    /// Resolved immediate pointee kind used to size pointer-reachable objects.
    core::DataTypeKind pointee_kind{core::DataTypeKind::unknown};
    /// Immediate pointee width in bytes; schema preparation separately bounds discovered objects.
    std::uint32_t pointee_size{};
    /// Required alignment of the immediate pointee type when the analyzed descriptor provides it.
    std::uint32_t pointee_alignment{};
    /// Signedness used when interpreting scalar bytes reached through this pointer.
    bool pointee_signed{};
    /// Stable analyzed identity of the immediate pointee type.
    std::string pointee_fingerprint;
};

/// Supplies one same-image or imported function ABI candidate for a discovered call boundary.
struct SnapshotCallTargetFacts {
    /// Stable module-relative identity; imported targets use the caller image's import-slot RVA.
    core::SnapshotFunctionIdentity identity;
    /// Canonical callee signature whose storage locations describe supported arguments and returns.
    core::FunctionSignature signature;
    /// Resolved parameter facts in the callee signature's ordinal order.
    std::vector<SnapshotAbiTypeFacts> parameter_types;
    /// Resolved callee return facts, including void when the target has no return value.
    SnapshotAbiTypeFacts return_type;
    /// Original PE import module for imported targets; empty for same-image candidates.
    std::string external_module;
    /// Exact PE import symbol for imported targets; empty for same-image candidates.
    std::string external_symbol;
};

/// Bundles the analyzed function and candidate callee facts used only to prepare its snapshot schema.
struct SnapshotTargetFacts {
    /// Canonical analyzed function, including its stable project identity and signature.
    core::FunctionSnapshot function;
    /// Stable module-relative identity used to construct schema address selectors.
    core::SnapshotFunctionIdentity identity;
    /// Target architecture identifier required by the snapshot ABI schema.
    std::string architecture;
    /// Target pointer width in bits.
    std::uint8_t pointer_width{};
    /// Calling convention identifier from the analyzed function signature.
    std::string calling_convention;
    /// Resolved parameter facts in function signature ordinal order.
    std::vector<SnapshotAbiTypeFacts> parameter_types;
    /// Resolved function return facts, including void.
    SnapshotAbiTypeFacts return_type;
    /// Same-image and imported ABI candidates used to resolve callee schema boundaries.
    std::vector<SnapshotCallTargetFacts> call_targets;
    /// Backend-resolved directory where generated test snapshot artifacts are stored.
    std::filesystem::path snapshot_directory;
};

} // namespace snapshot_facts

/// Binds a supported PDB source spelling to the bounded ABI descriptor consumed by the TTD validator.
struct SnapshotPdbType {
    /// Synthetic stable identifier used only in the generated snapshot signature, never persisted as a project type.
    core::DataTypeId type_id;
    /// Width, signedness, and immediate pointee facts proven by the PDB spelling and type table.
    snapshot_facts::SnapshotAbiTypeFacts abi_type;
};

/// Removes source qualifiers and aggregate keywords that do not change a value's Windows x64 storage shape.
/// @param spelling Type spelling decoded from a bounded CodeView record.
/// @return A trimmed spelling with leading or trailing const/volatile and class/struct/enum keywords removed.
[[nodiscard]] std::string normalize_pdb_type_spelling(std::string_view spelling) {
    std::string result{spelling};
    const auto trim = [&] {
        const auto first = result.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            result.clear();
            return;
        }
        result.erase(0U, first);
        const auto last = result.find_last_not_of(" \t\r\n");
        result.erase(last + 1U);
    };
    trim();
    bool changed = true;
    // Remove only complete leading or trailing qualifiers and aggregate keywords; keep pointer punctuation intact.
    while (changed && !result.empty()) {
        changed = false;
        for (const auto prefix : {std::string_view{"const "}, std::string_view{"volatile "},
                                  std::string_view{"class "}, std::string_view{"struct "},
                                  std::string_view{"enum "}}) {
            if (result.starts_with(prefix)) {
                result.erase(0U, prefix.size());
                trim();
                changed = true;
                break;
            }
        }
        for (const auto suffix : {std::string_view{" const"}, std::string_view{" volatile"}}) {
            if (result.ends_with(suffix)) {
                result.erase(result.size() - suffix.size());
                trim();
                changed = true;
                break;
            }
        }
    }
    return result;
}

/// Resolves one PDB scalar or one-level pointer to a bounded ABI shape without guessing aggregate-by-value layout.
/// @param spelling Return or parameter type spelling from a CodeView member signature.
/// @param pdb Parsed PDB type table used only to size pointers to named aggregates.
/// @return A synthetic type identity and ABI facts, or no value for unknown, nested, function, or aggregate values.
[[nodiscard]] std::optional<SnapshotPdbType> snapshot_pdb_type(std::string_view spelling,
                                                               const pdb_universal::PdbFile& pdb) {
    auto normalized = normalize_pdb_type_spelling(spelling);
    const bool pointer = normalized.ends_with('*');
    std::string base = pointer ? normalize_pdb_type_spelling(
                                     std::string_view{normalized}.substr(0U, normalized.size() - 1U))
                               : normalized;
    if (base.empty() || base.find('*') != std::string::npos)
        return std::nullopt;

    // Windows x64 uses LLP64 widths, so `long` remains four bytes even though the target process is 64-bit.
    const auto scalar = [](std::string_view name) -> std::optional<snapshot_facts::SnapshotAbiTypeFacts> {
        using Kind = core::DataTypeKind;
        if (name == "void")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::void_type};
        if (name == "bool")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::boolean, .size = 1U};
        if (name == "char" || name == "signed char")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::signed_integer,
                                                              .size = 1U,
                                                              .signed_value = true};
        if (name == "unsigned char" || name == "byte")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::unsigned_integer, .size = 1U};
        if (name == "short" || name == "short int" || name == "signed short" || name == "signed short int")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::signed_integer,
                                                              .size = 2U,
                                                              .signed_value = true};
        if (name == "unsigned short" || name == "unsigned short int" || name == "wchar_t" ||
            name == "char16_t")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::unsigned_integer, .size = 2U};
        if (name == "int" || name == "signed" || name == "signed int" || name == "long" ||
            name == "long int" || name == "__int32")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::signed_integer,
                                                              .size = 4U,
                                                              .signed_value = true};
        if (name == "unsigned" || name == "unsigned int" || name == "unsigned long" ||
            name == "unsigned long int" || name == "unsigned __int32" || name == "char32_t")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::unsigned_integer, .size = 4U};
        if (name == "long long" || name == "long long int" || name == "__int64" || name == "int64_t")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::signed_integer,
                                                              .size = 8U,
                                                              .signed_value = true};
        if (name == "unsigned long long" || name == "unsigned __int64" || name == "uint64_t")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::unsigned_integer, .size = 8U};
        if (name == "float")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::floating_point, .size = 4U};
        if (name == "double")
            return snapshot_facts::SnapshotAbiTypeFacts{.kind = Kind::floating_point, .size = 8U};
        return std::nullopt;
    };

    if (pointer) {
        auto pointee = scalar(base);
        if (!pointee || pointee->kind == core::DataTypeKind::void_type) {
            // PDBs may list a zero-sized forward declaration before the complete type; choose only bounded layout
            // evidence so that pointer capture never silently falls back to an unknown-sized aggregate.
            const auto aggregate = std::ranges::find_if(pdb.types, [&](const pdb_universal::PdbType& candidate) {
                return candidate.name == base && candidate.size > 0U && candidate.size <= 64U * 1024U &&
                       (candidate.kind == "struct" || candidate.kind == "union" || candidate.kind == "enum");
            });
            if (aggregate == pdb.types.end())
                return std::nullopt;
            const auto kind = aggregate->kind == "struct" ? core::DataTypeKind::structure
                              : aggregate->kind == "union" ? core::DataTypeKind::union_type
                              : aggregate->kind == "enum"  ? core::DataTypeKind::enumeration
                                                             : core::DataTypeKind::unknown;
            if (kind == core::DataTypeKind::unknown)
                return std::nullopt;
            pointee = snapshot_facts::SnapshotAbiTypeFacts{.kind = kind, .size = aggregate->size};
        }
        if (pointee->size == 0U || pointee->size > 64U * 1024U)
            return std::nullopt;
        return SnapshotPdbType{
            .type_id = core::DataTypeId{"undefined8"},
            .abi_type = snapshot_facts::SnapshotAbiTypeFacts{
                .kind = core::DataTypeKind::pointer,
                .size = 8U,
                .pointee_kind = pointee->kind,
                .pointee_size = pointee->size,
                .pointee_alignment = std::has_single_bit(pointee->size) ? pointee->size : 1U,
                .pointee_signed = pointee->signed_value,
                .pointee_fingerprint = "pdb." + base,
            },
        };
    }

    if (auto value = scalar(base)) {
        if (value->kind != core::DataTypeKind::void_type && value->size == 0U)
            return std::nullopt;
        // Keep exact CodeView integer signedness in the snapshot fingerprint instead of reducing it to a width-only
        // `undefinedN` placeholder; these primitive identities are registered for every supported integer width.
        auto type_id = "undefined" + std::to_string(value->size);
        if (value->kind == core::DataTypeKind::signed_integer ||
            value->kind == core::DataTypeKind::unsigned_integer) {
            const auto prefix = value->kind == core::DataTypeKind::signed_integer ? "type.int" : "type.uint";
            type_id = std::string{prefix} + std::to_string(value->size);
        }
        return SnapshotPdbType{.type_id = core::DataTypeId{std::move(type_id)}, .abi_type = *value};
    }
    const auto named_type = std::ranges::find_if(pdb.types, [&](const pdb_universal::PdbType& candidate) {
        return candidate.name == base && candidate.kind == "enum" && candidate.size > 0U && candidate.size <= 8U;
    });
    if (named_type != pdb.types.end())
        return SnapshotPdbType{
            .type_id = core::DataTypeId{"undefined" + std::to_string(named_type->size)},
            .abi_type = snapshot_facts::SnapshotAbiTypeFacts{
                .kind = core::DataTypeKind::enumeration,
                .size = named_type->size,
            },
        };
    return std::nullopt;
}

/// Recovers bounded identity-matched same-image function ABIs from a sibling RSDS PDB.
/// @param binary PE image whose CodeView identity is authoritative for the selected PDB.
/// @param module Stable filename stored in snapshot function identities.
/// @param expected_image_base Preferred image base used by the canonical project view.
/// @param selected_entry Optional exact RVA to recover when only one root signature is needed.
/// @param selected_code_extent Optional output for the selected root's bounded code extent from PDB or PE metadata.
/// @param include_member_receiver Whether to materialize a PDB-sized receiver for a root or resolved direct call.
/// @return Bounded scalar/pointer direct and member call targets; malformed, missing, mismatched, or unsupported
/// records are omitted without changing the project model.
[[nodiscard]] std::vector<snapshot_facts::SnapshotCallTargetFacts>
snapshot_pdb_call_targets(const std::filesystem::path& binary, const std::string& module,
                          std::uint64_t expected_image_base,
                          std::optional<std::uint64_t> selected_entry = std::nullopt,
                          std::uint32_t* selected_code_extent = nullptr,
                          bool include_member_receiver = false) {
    auto image = pe::PeLoader::load_file(binary);
    if (!image || image->optional_header().image_base != expected_image_base)
        return {};
    if (selected_entry && selected_code_extent != nullptr) {
        // Exported/public PDB symbols can identify a root RVA without carrying a procedure type record or code size.
        // Prefer an exact PE exception-directory range when the function has unwind metadata.
        const auto runtime_function = std::ranges::find_if(image->exception_functions(), [&](const auto& candidate) {
            return candidate.begin_rva == *selected_entry && candidate.end_rva > candidate.begin_rva;
        });
        if (runtime_function != image->exception_functions().end())
            *selected_code_extent = runtime_function->end_rva - runtime_function->begin_rva;
    }
    const auto code_view_entry = std::ranges::find_if(image->debug_entries(), [](const auto& entry) {
        return entry.type == pe::DebugType::code_view && entry.code_view && entry.code_view->valid &&
               entry.code_view->signature == "RSDS" && entry.code_view->identifier.size() == 16U;
    });
    if (code_view_entry == image->debug_entries().end())
        return {};

    // Use only a sibling PDB selected by the embedded basename; opening an arbitrary path from the PE would turn
    // untrusted debug metadata into an unrestricted local-file read.
    const auto embedded_name = std::filesystem::path{code_view_entry->code_view->path}.filename();
    const auto pdb_path = binary.parent_path() /
                          (embedded_name.empty() ? binary.filename().replace_extension(".pdb") : embedded_name);
    std::error_code path_error;
    if (!std::filesystem::is_regular_file(pdb_path, path_error) || path_error)
        return {};
    const auto parsed = pdb_universal::PdbReader::parse(pdb_path);
    if (!parsed || parsed->identity.age != code_view_entry->code_view->age ||
        !std::ranges::equal(code_view_entry->code_view->identifier, parsed->identity.guid))
        return {};

    if (selected_entry && selected_code_extent != nullptr && *selected_code_extent == 0U) {
        // A leaf export may have only an S_PUB32 record and no unwind row. Bound its decode window by the next
        // executable PDB entry in the same PE section; exact procedure extents below replace this fallback when
        // available, while the decoder can still stop early on an undecodable padding byte.
        const auto& image_sections = image->sections();
        std::optional<std::uint16_t> root_section_number;
        for (std::size_t index = 0U; index < image_sections.size(); ++index) {
            const auto& section = image_sections[index];
            if ((section.characteristics & pe::section_characteristics::memory_execute) != 0U &&
                *selected_entry >= section.virtual_address &&
                *selected_entry - section.virtual_address < section.loaded_size) {
                root_section_number = static_cast<std::uint16_t>(index + 1U);
                break;
            }
        }
        if (root_section_number) {
            auto next_code_entry = std::numeric_limits<std::uint64_t>::max();
            for (const auto& symbol : parsed->symbols) {
                if (symbol.section != *root_section_number || (!symbol.function && symbol.kind != "public"))
                    continue;
                const auto& section = image_sections[symbol.section - 1U];
                if ((section.characteristics & pe::section_characteristics::memory_execute) == 0U ||
                    symbol.offset >= section.loaded_size)
                    continue;
                const auto candidate_rva = static_cast<std::uint64_t>(section.virtual_address) + symbol.offset;
                if (candidate_rva > *selected_entry)
                    next_code_entry = std::min(next_code_entry, candidate_rva);
            }
            if (next_code_entry != std::numeric_limits<std::uint64_t>::max() &&
                next_code_entry - *selected_entry <= 1024U * 1024U)
                *selected_code_extent = static_cast<std::uint32_t>(next_code_entry - *selected_entry);
        }
    }

    std::vector<snapshot_facts::SnapshotCallTargetFacts> call_targets;
    std::set<std::uint64_t> included_rvas;
    const auto& sections = image->sections();
    // Builds one bounded callable ABI row from `symbol`, `return_spelling`, and `parameter_spellings`;
    // `member_function` selects member ABI behavior, and `receiver_spelling` supplies the hidden receiver only when
    // `include_member_receiver` is true. Unsupported records or types leave the target list unchanged.
    auto append_target = [&](const pdb_universal::PdbSymbol& symbol, const std::string& return_spelling,
                             const std::vector<std::string>& parameter_spellings, bool member_function,
                             std::string_view receiver_spelling = {}) {
        // Exclude linker metadata and non-executable ranges before translating PDB section offsets into snapshot RVAs.
        if (!symbol.function || symbol.section == 0U || symbol.section > sections.size())
            return;
        const auto& section = sections[symbol.section - 1U];
        if ((section.characteristics & pe::section_characteristics::memory_execute) == 0U ||
            symbol.offset >= section.loaded_size ||
            (symbol.size != 0U && symbol.size > section.loaded_size - symbol.offset))
            return;
        const auto rva = static_cast<std::uint64_t>(section.virtual_address) + symbol.offset;
        if (selected_entry && rva != *selected_entry)
            return;
        if (selected_entry && selected_code_extent != nullptr && rva < image->optional_header().size_of_image &&
            symbol.size > 0U &&
            symbol.size <= image->optional_header().size_of_image - rva)
            *selected_code_extent = symbol.size;
        if (rva >= image->optional_header().size_of_image || included_rvas.contains(rva))
            return;

        auto return_type = snapshot_pdb_type(return_spelling, *parsed);
        if (!return_type)
            return;
        core::FunctionSignature signature;
        // LF_MFUNCTION proves the hidden receiver, while LF_PROCEDURE describes only explicit arguments.
        // Windows x64 uses one register convention for both source-level calling conventions.
        signature.calling_convention = core::CallingConvention{"windows-x64", {}};
        signature.this_call = member_function;
        signature.return_type = return_type->type_id;
        std::vector<snapshot_facts::SnapshotAbiTypeFacts> parameter_types;
        const bool explicit_member_receiver = member_function && include_member_receiver;
        parameter_types.reserve(parameter_spellings.size() + static_cast<std::size_t>(explicit_member_receiver));
        if (explicit_member_receiver) {
            const auto receiver_type = snapshot_pdb_type(receiver_spelling, *parsed);
            if (!receiver_type || receiver_type->abi_type.kind != core::DataTypeKind::pointer)
                return;
            signature.parameters.push_back(core::FunctionParameter{
                .name = "this",
                .type = receiver_type->type_id,
                .ordinal = 0U,
            });
            parameter_types.push_back(receiver_type->abi_type);
        }
        bool supported = true;
        for (std::size_t ordinal = 0U; ordinal < parameter_spellings.size(); ++ordinal) {
            const auto parameter_type = snapshot_pdb_type(parameter_spellings[ordinal], *parsed);
            if (!parameter_type || parameter_type->abi_type.kind == core::DataTypeKind::void_type) {
                supported = false;
                break;
            }
            signature.parameters.push_back(core::FunctionParameter{
                .name = std::format("arg{}", ordinal),
                .type = parameter_type->type_id,
                .ordinal = static_cast<std::uint32_t>(ordinal + static_cast<std::size_t>(explicit_member_receiver)),
            });
            parameter_types.push_back(parameter_type->abi_type);
        }
        if (!supported)
            return;
        // Prefer member evidence when aliases share an RVA; it is the only record that proves the implicit receiver.
        included_rvas.insert(rva);
        call_targets.push_back(snapshot_facts::SnapshotCallTargetFacts{
            .identity = {module, rva},
            .signature = std::move(signature),
            .parameter_types = std::move(parameter_types),
            .return_type = return_type->abi_type,
        });
    };

    // Resolve members first because an ordinary alias at the same RVA cannot express its hidden receiver.
    for (const auto& symbol : parsed->symbols) {
        if (call_targets.size() == 16384U)
            break;
        const auto member = parsed->member_function_signature(symbol.type_index);
        if (!member || member->class_type.empty() || member->variadic || member->has_this_adjustment)
            continue;
        append_target(symbol, member->return_type, member->parameter_types, true, member->this_type);
        if (selected_entry && !call_targets.empty())
            return call_targets;
    }
    for (const auto& symbol : parsed->symbols) {
        if (call_targets.size() == 16384U)
            break;
        // Do not reinterpret an unsupported member record as a normal procedure and lose its receiver contract.
        if (parsed->member_function_signature(symbol.type_index))
            continue;
        const auto procedure = parsed->procedure_abi_signature(symbol.type_index);
        if (!procedure || procedure->variadic)
            continue;
        append_target(symbol, procedure->return_type, procedure->parameter_types, false);
        if (selected_entry && !call_targets.empty())
            return call_targets;
    }
    return call_targets;
}

/// Describes allowlisted Kernel32 imports at their image-local IAT slots so replay can verify each API boundary.
/// @param binary PE image whose parsed import directory supplies the IAT slot and requested DLL/export names.
/// @param expected_image_base Preferred image base used by the canonical analysis view.
/// @return Bounded ABI candidates for supported Kernel32 APIs, or an empty vector when the PE identity is stale.
/// @post Imported identities retain the IAT RVA but no loaded-module name; replay resolves the forwarded export.
[[nodiscard]] std::vector<snapshot_facts::SnapshotCallTargetFacts>
snapshot_kernel_api_import_call_targets(const std::filesystem::path& binary, std::uint64_t expected_image_base) {
    auto image = pe::PeLoader::load_file(binary);
    if (!image || image->optional_header().image_base != expected_image_base)
        return {};

    const auto normalize_name = [](std::string value) {
        value = std::filesystem::path{std::move(value)}.filename().string();
        for (char& character : value)
            if (character >= 'A' && character <= 'Z')
                character = static_cast<char>(character - 'A' + 'a');
        return value;
    };
    std::vector<snapshot_facts::SnapshotCallTargetFacts> call_targets;
    std::set<std::uint64_t> included_iat_rvas;
    for (const auto& descriptor : image->imports()) {
        const auto imported_module = normalize_name(descriptor.dll_name);
        if (imported_module != "kernel32.dll" && imported_module != "kernelbase.dll")
            continue;
        for (const auto& symbol : descriptor.symbols) {
            if (symbol.name.empty() || symbol.iat_slot_rva >= image->optional_header().size_of_image ||
                !included_iat_rvas.insert(symbol.iat_slot_rva).second)
                continue;

            core::FunctionSignature signature;
            signature.calling_convention = core::CallingConvention{"windows-x64", {}};
            std::vector<snapshot_facts::SnapshotAbiTypeFacts> parameter_types;
            snapshot_facts::SnapshotAbiTypeFacts return_type{.kind = core::DataTypeKind::void_type};
            const auto add_parameter = [&](std::string name, std::string type_id,
                                           snapshot_facts::SnapshotAbiTypeFacts abi_type,
                                           std::uint64_t register_offset) {
                const auto ordinal = static_cast<std::uint32_t>(parameter_types.size());
                signature.parameters.push_back(core::FunctionParameter{
                    .name = std::move(name),
                    .type = core::DataTypeId{std::move(type_id)},
                    .storage = {core::StorageLocation{"register", register_offset, abi_type.size}},
                    .ordinal = ordinal,
                });
                parameter_types.push_back(std::move(abi_type));
            };
            const auto unsigned_4 = snapshot_facts::SnapshotAbiTypeFacts{
                .kind = core::DataTypeKind::unsigned_integer, .size = 4U};
            const auto unsigned_8 = snapshot_facts::SnapshotAbiTypeFacts{
                .kind = core::DataTypeKind::unsigned_integer, .size = 8U};
            const auto signed_4 = snapshot_facts::SnapshotAbiTypeFacts{
                .kind = core::DataTypeKind::signed_integer, .size = 4U, .signed_value = true};
            const auto normalized_symbol = normalize_name(symbol.name);
            if (normalized_symbol == "gettickcount" || normalized_symbol == "getcurrentprocessid" ||
                normalized_symbol == "getcurrentthreadid") {
                signature.return_type = core::DataTypeId{"undefined4"};
                signature.return_storage = {core::StorageLocation{"register", 0U, 4U}};
                return_type = unsigned_4;
            } else if (normalized_symbol == "gettickcount64") {
                signature.return_type = core::DataTypeId{"undefined8"};
                signature.return_storage = {core::StorageLocation{"register", 0U, 8U}};
                return_type = unsigned_8;
            } else if (normalized_symbol == "muldiv") {
                add_parameter("nNumber", "undefined4", signed_4, 8U);
                add_parameter("nNumerator", "undefined4", signed_4, 16U);
                add_parameter("nDenominator", "undefined4", signed_4, 32U);
                signature.return_type = core::DataTypeId{"undefined4"};
                signature.return_storage = {core::StorageLocation{"register", 0U, 4U}};
                return_type = signed_4;
            } else if (normalized_symbol == "getsystemtimeasfiletime") {
                // FILETIME has two DWORD fields, so its output extent remains exactly eight bytes.
                add_parameter("lpSystemTimeAsFileTime", "undefined8",
                              snapshot_facts::SnapshotAbiTypeFacts{
                                  .kind = core::DataTypeKind::pointer,
                                  .size = 8U,
                                  .pointee_kind = core::DataTypeKind::structure,
                                  .pointee_size = 8U,
                                  .pointee_alignment = 4U,
                                  .pointee_fingerprint = "type.FILETIME",
                              },
                              8U);
                signature.return_type = core::DataTypeId{"type.void"};
            } else if (normalized_symbol == "localalloc") {
                add_parameter("uFlags", "undefined4", unsigned_4, 8U);
                add_parameter("uBytes", "undefined8", unsigned_8, 16U);
                signature.return_type = core::DataTypeId{"undefined8"};
                signature.return_storage = {core::StorageLocation{"register", 0U, 8U}};
                return_type = snapshot_facts::SnapshotAbiTypeFacts{
                    .kind = core::DataTypeKind::pointer,
                    .size = 8U,
                    // Replay replaces this minimum byte view with the size proven by LocalAlloc's second argument.
                    .pointee_kind = core::DataTypeKind::unsigned_integer,
                    .pointee_size = 1U,
                    .pointee_alignment = 1U,
                    .pointee_fingerprint = "type.uint1",
                };
            } else {
                continue;
            }
            call_targets.push_back(snapshot_facts::SnapshotCallTargetFacts{
                .identity = {"", symbol.iat_slot_rva},
                .signature = std::move(signature),
                .parameter_types = std::move(parameter_types),
                .return_type = std::move(return_type),
                .external_module = descriptor.dll_name,
                .external_symbol = symbol.name,
            });
        }
    }
    return call_targets;
}

/// Resolves an analyzed image-relative entry against the module's actual TTD load base.
/// @param session Open replay session whose module list describes the trace's current process address space.
/// @param module_name Stable executable module basename stored with the analyzed function.
/// @param relative_entry PE image-relative entry from project analysis.
/// @return Runtime instruction address used for trace breakpoints and invocation discovery.
/// @errors Returns provider errors, resource_mismatch when the image is absent, or invalid_argument for an out-of-image
/// entry or address overflow.
[[nodiscard]] core::Result<core::Address>
resolve_snapshot_runtime_entry(core::contracts::IBaseDebugSession& session, std::string_view module_name,
                               std::uint64_t relative_entry) {
    const auto modules = session.modules();
    if (!modules)
        return std::unexpected(modules.error());
    const auto normalize = [](std::string value) {
        value = std::filesystem::path{std::move(value)}.filename().string();
        std::ranges::transform(value, value.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        return value;
    };
    const auto normalized_name = normalize(std::string{module_name});
    const auto module = std::ranges::find_if(*modules, [&](const auto& candidate) {
        return normalize(candidate.name) == normalized_name;
    });
    if (module == modules->end())
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                 "The selected executable module is not loaded in the TTD trace."));
    if (relative_entry >= module->size ||
        relative_entry > std::numeric_limits<std::uint64_t>::max() - module->base.offset)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "The analyzed function entry falls outside the loaded TTD module."));
    return core::Address{module->base.space, module->base.offset + relative_entry};
}

} // namespace
} // namespace recode::runtime::rpc

export namespace recode::runtime::rpc {
/// Adapts the native project facade and canonical projection to the frontend
/// RPC DTOs. Presentation indexes and marker state stay process-local, while
/// analytical rows always originate from the native query view. Separate
/// lifecycle, canonical-query, listing-presentation, and source-presentation
/// state bundles make those ownership boundaries explicit. The request gate
/// serializes RPC calls, while the state mutex also coordinates background
/// source generation and can be released during a gated lifecycle drain.
class BackendService final {
public:
    /// Starts one process-wide runtime core and selects debugger ownership and function-generation policy.
    /// @param debugger_hosting Worker-hosting mode used to create debugger sessions.
    /// @param function_generation_configuration Validated startup threshold loaded from the backend environment.
    explicit BackendService(
        DebuggerSessionHosting debugger_hosting = DebuggerSessionHosting::managed_workers,
        source::FunctionGenerationConfiguration function_generation_configuration = {})
        : function_generation_configuration_(std::move(function_generation_configuration)),
          runtime_(std::make_shared<project::RuntimeCore>()), debug_sessions_(debugger_hosting),
          trace_recording_(create_trace_recorder()),
          hypothesis_snapshot_leases_(std::make_shared<HypothesisSnapshotLeaseRegistry>()) {}

    /// Starts the standard backend with an explicitly resolved function-generation policy.
    /// @param function_generation_configuration Validated startup threshold loaded from the backend environment.
    explicit BackendService(source::FunctionGenerationConfiguration function_generation_configuration)
        : BackendService(DebuggerSessionHosting::managed_workers, std::move(function_generation_configuration)) {}

    /// Drains generated-source work and closes the active project before runtime services are destroyed.
    ~BackendService() {
        trace_recording_.shutdown();
        debug_sessions_.shutdown();
        std::unique_lock request_lock{request_mutex_};
        std::unique_lock state_lock{mutex_};
        close_project(state_lock);
    }

    /// Routes asynchronous core debug events to the shared stdio notification transport.
    /// @param publisher Event publisher used to notify runtime subscribers after commit.
    void set_debug_event_publisher(DebugSessionRegistry::EventPublisher publisher) {
        debug_sessions_.set_event_publisher(std::move(publisher));
    }

    /// Routes analysis snapshots to the JSON-RPC owner without coupling project services to a transport.
    /// @param publisher Callback that writes one progress notification through the active RPC server.
    void set_analysis_progress_publisher(std::function<void(JsonValue)> publisher) {
        analysis_progress_publisher_ = std::move(publisher);
    }

    /// Stops all core debugger threads while the RPC notification transport is still alive.
    void shutdown_debugger() noexcept {
        debug_sessions_.shutdown();
    }

    /// Stops an active recorder before telemetry and HTTP transports are shut down.
    void shutdown_trace_recording() noexcept {
        trace_recording_.shutdown();
    }

    /// Dispatches one validated method under request and state locks and returns its JSON result.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        std::unique_lock request_lock{request_mutex_, std::defer_lock};
        std::unique_lock lock{mutex_, std::defer_lock};
        {
            telemetry::Span lock_wait_span{"rpc.backend.lock_wait", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "rpc"};
            lock_wait_span.attribute("rpc.method", method.substr(0, 128U));
            const auto wait_started = std::chrono::steady_clock::now();
            try {
                request_lock.lock();
                lock.lock();
            } catch (...) {
                lock_wait_span.fail("Backend RPC dispatch lock could not be acquired");
                throw;
            }
            const auto waited = std::chrono::steady_clock::now() - wait_started;
            lock_wait_span.attribute(
                "recode.backend.dispatch.lock_wait_ms",
                static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(waited).count()));
            lock_wait_span.result("acquired");
        }
        telemetry::Span handler_span{"rpc.backend.handler", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "rpc"};
        const auto* method_metadata = recode::runtime::rpc::protocol::find_method(method);
        const bool debugger_prefix = method.starts_with("debug/");
        handler_span.attribute("recode.rpc.handler.method_class",
                               method_metadata != nullptr ? "catalogued" : debugger_prefix ? "debugger_prefix"
                                                                                           : "unknown");
        if (method_metadata != nullptr) {
            handler_span.attribute("rpc.method", method_metadata->name);
            const auto separator = method_metadata->name.find('/');
            handler_span.attribute("recode.rpc.handler.family",
                                   separator == std::string_view::npos ? method_metadata->name
                                                                       : method_metadata->name.substr(0U, separator));
        } else {
            handler_span.attribute("recode.rpc.handler.family", debugger_prefix ? "debug" : "unknown");
            handler_span.attribute("recode.rpc.handler.method_length", static_cast<std::int64_t>(method.size()));
            handler_span.attribute("recode.rpc.handler.method_truncated", method.size() > 128U);
        }
        // This guard completes the method-family span across the many direct-return routes without copying their
        // payloads. Exceptions are reported as handler failures while the outer RPC layer retains protocol details.
        struct HandlerCompletionGuard final {
            /// Span owning the duration and coarse outcome of the unlocked RPC handler body.
            telemetry::Span& span;
            /// Exception nesting depth captured immediately before method routing starts.
            int initial_exception_depth{std::uncaught_exceptions()};

            /// Records normal return or an escaping handler failure before the span is ended.
            ~HandlerCompletionGuard() {
                if (std::uncaught_exceptions() > initial_exception_depth)
                    span.fail("RPC method handler threw before returning");
                else
                    span.result("returned");
            }
        } handler_completion{handler_span};
        if (method.starts_with("traceRecorder/"))
            return trace_recording_rpc(method, params);
        if (method.starts_with("traceTestSnapshot/"))
            return schema_trace_test_snapshot_rpc(method, params);
        if (method.starts_with("runtimePatch/"))
            return runtime_patch_rpc(method, params);
        if (method.starts_with("debug/")) {
            auto result = debug_sessions_.handle(method, params);
            if (method == "debug/launch" || method == "debug/attach") {
                const auto session_id = result.at("session").at("sessionId").string();
                sync_listing_breakpoints_for_session(session_id);
            }
            return result;
        }
        if (method == "workspace/load")
            return ProjectRpcService::workspace_load(project_rpc_context(lock).current_workspace());
        if (method == "workspace/initialize")
            return ProjectRpcService::workspace_initialize(params, project_rpc_context(lock));
        if (method == "project/status")
            return ProjectRpcService::status(project_rpc_context(lock).current_project());
        if (method == "project/create")
            return ProjectRpcService::create(params, project_rpc_context(lock));
        if (method == "project/close")
            return ProjectRpcService::close(project_rpc_context(lock));
        if (method == "analysis/catalog")
            return AnalysisRpcService::catalog();
        if (method == "analysis/start")
            return analysis_start(params);
        if (method == "events/list")
            return EventsRpcService::list(params, project_state_.facade);
        if (method == "events/get")
            return EventsRpcService::get(params, project_state_.facade);
        if (method == "events/facets")
            return EventsRpcService::facets(project_state_.facade);
        if (method == "function/get")
            return function_rpc_service().function_get(params);
        if (method == "function/reports/generate")
            return function_rpc_service().function_reports_generate(params);
        if (method == "function/candidates")
            return function_rpc_service().function_candidates(params);
        if (method == "function/candidate/select")
            return function_rpc_service().function_candidate_select(params);
        if (method == "function/prototype/search")
            return function_rpc_service().function_prototype_search(params);
        if (method == "function/prototype/set")
            return function_rpc_service().function_prototype_set(params);
        if (method == "function/resolveAddress")
            return function_rpc_service().function_resolve_address(params);
        if (method == "cfg/get")
            return function_rpc_service().cfg_get(params);
        if (method == "highPcode/get")
            return function_rpc_service().high_pcode_get(params);
        if (method == "hypothesis/get")
            return function_rpc_service().hypothesis_get(params);
        if (method == "hypothesis/graph/neighborhood")
            return function_rpc_service().hypothesis_graph_neighborhood(params);
        if (method == "hypothesis/explain")
            return function_rpc_service().hypothesis_explain(params);
        if (method == "hypothesis/dependencies")
            return function_rpc_service().hypothesis_dependencies(params);
        if (method == "hypothesis/candidates")
            return function_rpc_service().hypothesis_candidates(params);
        if (method == "hypothesis/list")
            return function_rpc_service().hypothesis_list(params);
        if (method == "instructions/get")
            return function_rpc_service().instructions_get(params);
        if (method == "decompiler/get")
            return function_rpc_service().decompiler_get(params);
        if (method == "decompiler/candidateGet")
            return function_rpc_service().candidate_decompiler_get(params);
        if (method == "instruction/delete")
            return function_rpc_service().instruction_delete(params);
        if (method == "listing/info")
            return listing_rpc_service().listing_info(params);
        if (method == "listing/range")
            return listing_range(params);
        if (method == "listing/resolvePosition")
            return listing_rpc_service().listing_resolve_position(params);
        if (method == "listing/edges")
            return listing_rpc_service().listing_edges(params);
        if (method == "listing/bookmarks")
            return listing_rpc_service().listing_bookmarks();
        if (method == "listing/bookmark/create")
            return listing_rpc_service().bookmark_create(params);
        if (method == "listing/bookmark/update")
            return listing_rpc_service().bookmark_update(params);
        if (method == "listing/bookmark/delete")
            return listing_rpc_service().bookmark_delete(params);
        if (method == "listing/breakpoints")
            return listing_rpc_service().listing_breakpoints();
        if (method == "listing/breakpoint/set")
            return listing_rpc_service().breakpoint_set(params);
        if (method == "listing/settings/get")
            return listing_rpc_service().settings_get();
        if (method == "listing/settings/set")
            return listing_rpc_service().settings_set(params);
        if (method == "source/tree") {
            bool background_generation{};
            bool generate_all{};
            if (const auto* parameter = params.find("backgroundGeneration"); parameter != nullptr) {
                if (!parameter->is_boolean())
                    throw RpcError{-32602, "backgroundGeneration must be a boolean"};
                background_generation = parameter->boolean();
            }
            if (const auto* parameter = params.find("generateAll"); parameter != nullptr) {
                // This opt-in is intentionally separate from ordinary tree refreshes so a large project stays lazy.
                if (!parameter->is_boolean())
                    throw RpcError{-32602, "generateAll must be a boolean"};
                generate_all = parameter->boolean();
            }
            return source_tree(background_generation, generate_all);
        }
        if (method == "source/tree/status")
            return source_tree_status();
        if (method == "source/map")
            return source_map(params);
        if (method == "source/resolveAddress")
            return source_resolution_service().source_resolve_address(params);
        if (method == "source/resolveSymbol")
            return source_resolution_service().source_resolve_symbol(params);
        if (method == "source/renameSymbol")
            return source_mutation(params, "rename");
        if (method == "source/setSymbolType")
            return source_mutation(params, "type");
        if (method == "source/setEnumValue")
            return source_mutation(params, "value");
        if (method == "source/setBitFieldSize")
            return source_mutation(params, "bit-size");
        if (method == "source/setComment")
            return source_mutation(params, "comment");
        if (method == "source/refreshEntity")
            return refresh_source_entity(params);
        if (method == "types/get")
            return type_rpc_service().types_get();
        if (method == "type/get")
            return type_rpc_service().type_get(params);
        if (method == "type/create")
            return type_rpc_service().type_create(params);
        if (method == "type/update")
            return type_rpc_service().type_update(params);
        if (method == "type/delete")
            return type_rpc_service().type_delete(params);
        if (method == "type/file/list")
            return type_rpc_service().type_file_list(params);
        if (method == "type/file/create")
            return type_rpc_service().type_file_create(params);
        if (method == "type/file/update")
            return type_rpc_service().type_file_update(params);
        if (method == "type/file/delete")
            return type_rpc_service().type_file_delete(params);
        if (method == "type/impact")
            return type_rpc_service().type_impact(params);
        if (method == "search/global")
            return search_rpc_service().search_global(params);
        if (method == "search/delete")
            return search_rpc_service().search_delete(params);
        if (method == "function/dependencies")
            return search_rpc_service().function_dependencies(params);
        if (method == "symbol/references")
            return search_rpc_service().symbol_references(params);
        throw RpcError{-32601, "Unknown method: " + std::string(method)};
    }

private:
    /// Maximum number of instruction p-code responses retained in the backend cache.
    static constexpr std::size_t instruction_pcode_cache_limit = 4096U;

    /// Creates the Windows TTD adapter while keeping the backend service dependent on the generic recorder contract.
    [[nodiscard]] static std::shared_ptr<core::contracts::ITraceRecorder> create_trace_recorder() {
        auto recorder = ttd_recorder::create_win_ttd_recorder();
        if (!recorder)
            throw std::runtime_error(recorder.error().message);
        return std::move(*recorder);
    }

    /// Converts a UTF-8 RPC path to the current platform's filesystem representation.
    [[nodiscard]] static std::filesystem::path trace_path(std::string_view value) {
        return std::filesystem::u8path(value.begin(), value.end());
    }

    /// Checks canonical path containment before an RPC-supplied file is opened or generated state is written.
    /// @param parent Canonical directory that owns the permitted subtree.
    /// @param candidate Canonical file or directory to validate.
    /// @return True when candidate is strictly beneath parent and has no parent traversal component.
    [[nodiscard]] static bool path_is_within(const std::filesystem::path& parent,
                                             const std::filesystem::path& candidate) {
        const auto relative = candidate.lexically_relative(parent);
        if (relative.empty() || relative.is_absolute())
            return false;
        return std::ranges::none_of(relative, [](const auto& component) { return component == ".."; });
    }

    /// Computes a stable token representing the canonical function prototype and ABI layout.
    /// @param signature Canonical function signature including ordered ABI storage assignments.
    /// @return Stable FNV-1a token for the return type, parameter types, calling convention, and ABI shape.
    [[nodiscard]] static std::string prototype_fingerprint(const core::FunctionSignature& signature) {
        std::string normalized = "recode-snapshot-abi-v1|";
        const auto append = [&normalized](std::string_view value) {
            normalized += std::to_string(value.size());
            normalized.push_back(':');
            normalized.append(value);
            normalized.push_back('|');
        };
        const auto append_storage = [&append](const std::vector<core::StorageLocation>& storage) {
            append(std::to_string(storage.size()));
            for (const auto& location : storage) {
                append(location.space.name());
                append(std::to_string(location.offset));
                append(std::to_string(location.size));
            }
        };
        append(signature.return_type.value());
        append_storage(signature.return_storage);
        append(signature.calling_convention.name);
        append(signature.calling_convention.compiler_spec_id);
        append(signature.variadic ? "1" : "0");
        append(signature.this_call ? "1" : "0");
        append(signature.no_return ? "1" : "0");
        for (const auto& parameter : signature.parameters) {
            append(parameter.type.value());
            append(parameter.indirect ? "1" : "0");
            append_storage(parameter.storage);
        }
        std::uint64_t hash = 14695981039346656037ULL;
        for (const unsigned char byte : normalized) {
            hash ^= byte;
            hash *= 1099511628211ULL;
        }
        return std::format("fnv1a64:{:016x}", hash);
    }

    /// Resolves the selected finalized trace and rejects symlinks or files outside the project trace catalog.
    /// @param value UTF-8 trace path supplied by the VS Code trace picker.
    /// @return Canonical `.run` file path within the active project's `recode/traces` directory.
    /// @throws RpcError When the file is missing, unfinished, linked, or outside the project trace catalog.
    [[nodiscard]] std::filesystem::path validated_snapshot_trace(std::string_view value) const {
        if (!project_state_.facade)
            throw RpcError{-32001, "No project is open."};
        std::error_code error;
        const auto generated_root =
            std::filesystem::canonical(std::filesystem::path{project_state_.descriptor.rootPath} / "recode", error);
        if (error)
            throw RpcError{-32001, "The generated ReCode source root is unavailable."};
        const auto trace_root = generated_root / "traces";
        const auto trace_root_status = std::filesystem::symlink_status(trace_root, error);
        if (error || std::filesystem::is_symlink(trace_root_status) ||
            !std::filesystem::is_directory(trace_root_status))
            throw RpcError{-32602, "Snapshot traces must be stored under the project's recode/traces directory."};
        auto candidate = trace_path(value);
        auto extension = candidate.extension().string();
        std::ranges::transform(extension, extension.begin(),
                               [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        if (extension != ".run")
            throw RpcError{-32602, "Select a finalized .run trace file."};
        const auto candidate_status = std::filesystem::symlink_status(candidate, error);
        if (error || std::filesystem::is_symlink(candidate_status) ||
            !std::filesystem::is_regular_file(candidate_status))
            throw RpcError{-32602, "The selected trace must be a regular file and cannot be a symbolic link."};
        const auto canonical_root = std::filesystem::canonical(trace_root, error);
        if (error)
            throw RpcError{-32602, "The project's trace directory could not be resolved."};
        const auto canonical_candidate = std::filesystem::canonical(candidate, error);
        if (error || !path_is_within(canonical_root, canonical_candidate))
            throw RpcError{-32602, "The selected trace is outside the project's recode/traces directory."};
        return canonical_candidate;
    }

    /// Resolves schema-preparation facts from current backend analysis and an editable generated test folder.
    /// @param function Canonical analyzed function selected by stable backend identity.
    /// @param query Read-only canonical project view used to resolve parameter and return types.
    /// @param create_test_folder Whether the backend may create the implied generated `build/tests` directory.
    /// @return Validated snapshot target facts, or no value when bulk selection should skip a function without tests.
    /// @post Creates missing generated test directories only when `create_test_folder` is true.
    /// @throws RpcError When metadata is stale, a path escapes the function's generated tree, or filesystem access
    /// fails.
    [[nodiscard]] std::optional<snapshot_facts::SnapshotTargetFacts>
    trace_test_snapshot_target(const core::FunctionSnapshot& function,
                               const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                               bool create_test_folder) const {
        const auto generated_root = std::filesystem::path{project_state_.descriptor.rootPath} / "recode";
        const auto function_root =
            generated_root / "functions" / source::GeneratedSourceRepository::function_source_name(function);
        const auto build_root = function_root / "build";
        const auto test_root = build_root / "tests";
        std::error_code error;
        for (const auto& path : {function_root, build_root, test_root}) {
            const auto status = std::filesystem::symlink_status(path, error);
            if (!error && std::filesystem::is_symlink(status))
                throw RpcError{-32602, "Generated function test paths cannot contain symbolic links."};
            if (error == std::errc::no_such_file_or_directory) {
                error.clear();
                if (!create_test_folder)
                    return std::nullopt;
                continue;
            }
            if (error)
                throw RpcError{-32001, "Unable to inspect the generated function test folder."};
        }
        if (create_test_folder)
            std::filesystem::create_directories(test_root, error);
        if (error)
            throw RpcError{-32001, "Unable to create the generated function test folder."};
        const auto test_status = std::filesystem::symlink_status(test_root, error);
        if (error || std::filesystem::is_symlink(test_status) || !std::filesystem::is_directory(test_status))
            return std::nullopt;
        const auto canonical_generated = std::filesystem::canonical(generated_root, error);
        if (error)
            throw RpcError{-32001, "The generated ReCode source root is unavailable."};
        const auto canonical_tests = std::filesystem::canonical(test_root, error);
        if (error || !path_is_within(canonical_generated, canonical_tests))
            throw RpcError{-32602, "The generated function test folder resolves outside the ReCode source tree."};
        const auto resolved_signature = effective_function_signature(function);
        if (!resolved_signature)
            throw RpcError{-32602,
                           "The function has no analyzed prototype. Refresh its signature before creating tests."};
        auto signature = *resolved_signature;
        // The decompiler may retain a prototype while leaving its calling convention explicitly unknown. For this
        // Windows PE backend, that missing ABI fact has the same verified x64 default as an absent signature and must
        // not prevent schema preparation from deriving positional register storage.
        if ((signature.calling_convention.name.empty() || signature.calling_convention.name == "unknown") &&
            project_state_.descriptor.architecture == "x86-64")
            signature.calling_convention = core::CallingConvention{"windows-x64", {}};
        // Keep PDB-repaired ABI facts together so schema preparation does not reread mutable project metadata.
        auto snapshot_function = function;
        snapshot_function.signature = signature;
        // Resolve one ABI type and its immediate pointee so schema preparation can accept only explicitly bounded
        // pointer-to-scalar access; nested pointers and aggregates remain visible as unsupported types.
        const auto type_for = [&](std::string type_id) {
            snapshot_facts::SnapshotAbiTypeFacts result;
            for (std::size_t depth = 0; depth < 16U; ++depth) {
                const auto type = query->data_type(type_id);
                if (!type)
                    return result;
                if (type->kind == core::DataTypeKind::typedef_type && !type->element_type.empty()) {
                    type_id = type->element_type;
                    continue;
                }
                result.kind = type->kind;
                result.size = type->size;
                result.signed_value = type->signed_value;
                if (type->kind == core::DataTypeKind::pointer && !type->element_type.empty()) {
                    auto pointee_id = type->element_type;
                    for (std::size_t pointee_depth = 0; pointee_depth < 16U; ++pointee_depth) {
                        const auto pointee = query->data_type(pointee_id);
                        if (!pointee)
                            break;
                        if (pointee->kind == core::DataTypeKind::typedef_type && !pointee->element_type.empty()) {
                            pointee_id = pointee->element_type;
                            continue;
                        }
                        result.pointee_kind = pointee->kind;
                        result.pointee_size = pointee->size;
                        result.pointee_alignment = pointee->alignment;
                        result.pointee_signed = pointee->signed_value;
                        result.pointee_fingerprint = pointee_id;
                        break;
                    }
                }
                return result;
            }
            return result;
        };
        std::vector<snapshot_facts::SnapshotAbiTypeFacts> parameter_types;
        parameter_types.reserve(signature.parameters.size());
        for (const auto& parameter : signature.parameters)
            parameter_types.push_back(type_for(parameter.type.value()));

        const auto binary = std::filesystem::path{project_state_.descriptor.binaryPath};
        const auto module = binary.filename().string();
        if (function.key.entry.offset < query_state_.preferred_image_base)
            throw RpcError{-32602, "The function entry cannot be normalized to the analyzed image RVA."};
        const auto instruction_owner = query_state_.function_index_by_entry.find(function.key.entry);
        if (instruction_owner == query_state_.function_index_by_entry.end())
            throw RpcError{-32602, "The analyzed function instruction index is stale. Reload the project and retry."};
        std::vector<core::Instruction> instructions;
        for (const auto index : query_state_.function_instruction_indices[instruction_owner->second]) {
            if (index >= query_state_.instructions.size())
                throw RpcError{-32001, "The analyzed function instruction index is inconsistent."};
            auto instruction = query_state_.instructions[index];
            if (instruction.pcode.operations.empty() && project_state_.facade && !instruction.bytes.empty()) {
                const core::contracts::DecodeRequest decode_request{instruction.key.address, instruction.bytes,
                                                                    instruction_processor_context()};
                const auto decoded = project_state_.facade->decode_instruction(decode_request);
                if (decoded)
                    instruction = core::materialize_decoded_instruction(*decoded, instruction.key.address);
            }
            instructions.push_back(std::move(instruction));
        }

        auto snapshot_directory = test_root / "snapshots";
        std::filesystem::create_directories(snapshot_directory, error);
        if (error)
            throw RpcError{-32001, "Unable to create the generated snapshot output directory."};
        const auto snapshot_status = std::filesystem::symlink_status(snapshot_directory, error);
        if (error || std::filesystem::is_symlink(snapshot_status) || !std::filesystem::is_directory(snapshot_status))
            throw RpcError{-32602, "The snapshot output directory must be a regular generated test directory."};
        const auto canonical_snapshots = std::filesystem::canonical(snapshot_directory, error);
        if (error || !path_is_within(canonical_tests, canonical_snapshots))
            throw RpcError{-32602, "The snapshot output directory resolves outside its generated test folder."};
        // Snapshot ABI validation consumes the PE loader stable Sleigh language ID, not its display label.
        const auto snapshot_architecture = project_state_.descriptor.architecture == "x86-64"
                                               ? std::string{"x86:LE:64:default"}
                                               : project_state_.descriptor.architecture;
        const auto pointer_width = static_cast<std::uint8_t>(
            project_state_.descriptor.architecture.find("64") != std::string::npos ? 64U : 32U);
        auto return_type = type_for(signature.return_type.value());
        // A sibling PDB with matching PE identity can repair root argument types and omitted returns without
        // changing project metadata; exact-RVA symbols also expose pointer/scalar disagreements hidden by analysis.
        const auto same_snapshot_abi_type = [](const snapshot_facts::SnapshotAbiTypeFacts& left,
                                               const snapshot_facts::SnapshotAbiTypeFacts& right) {
            return left.kind == right.kind && left.size == right.size && left.signed_value == right.signed_value &&
                   left.pointee_kind == right.pointee_kind && left.pointee_size == right.pointee_size &&
                   left.pointee_alignment == right.pointee_alignment && left.pointee_signed == right.pointee_signed &&
                   left.pointee_fingerprint == right.pointee_fingerprint;
        };
        std::uint64_t function_rva{};
        std::uint32_t root_code_extent{};
        if (pointer_width == 64U && project_state_.descriptor.architecture == "x86-64") {
            telemetry::Span pdb_root_abi_span{"rpc.trace_test_snapshot.pdb_root_abi",
                                              telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
            function_rva = function.key.entry.offset - query_state_.preferred_image_base;
            const auto pdb_root = snapshot_pdb_call_targets(binary, module, query_state_.preferred_image_base,
                                                           function_rva, &root_code_extent, true);
            // A complete prototype assigned through function/prototype/set is the user's source contract; PDB's
            // width-only ABI must not downgrade a precise pointer or structure type back to undefinedN.
            const bool preserve_user_signature = signature.source == "user";
            bool recovered_root_return{};
            bool recovered_root_convention{};
            std::size_t recovered_root_parameter_count{};
            if (!preserve_user_signature && !pdb_root.empty() && pdb_root.front().parameter_types.size() ==
                                         pdb_root.front().signature.parameters.size()) {
                const auto& recovered = pdb_root.front();
                const bool can_recover_missing_root_parameters =
                    signature.parameters.empty() && !recovered.signature.parameters.empty();
                if (recovered.signature.parameters.size() == signature.parameters.size() ||
                    can_recover_missing_root_parameters) {
                    bool root_signature_changed{};
                    if (can_recover_missing_root_parameters) {
                        // An unanalyzed root may have an empty placeholder prototype; an exact-RVA PDB record is
                        // authoritative for its supported positional ABI and prevents the replay from dropping args.
                        signature.parameters = recovered.signature.parameters;
                        parameter_types = recovered.parameter_types;
                        recovered_root_parameter_count = parameter_types.size();
                        root_signature_changed = true;
                    }
                    // Exact-RVA PDB evidence is tied to the selected PE's RSDS identity, so it also repairs a
                    // resolved-but-wrong scalar classification such as a pointer-sized output parameter.
                    for (std::size_t ordinal = 0U; ordinal < parameter_types.size(); ++ordinal) {
                        if (same_snapshot_abi_type(parameter_types[ordinal], recovered.parameter_types[ordinal]))
                            continue;
                        parameter_types[ordinal] = recovered.parameter_types[ordinal];
                        signature.parameters[ordinal].type = recovered.signature.parameters[ordinal].type;
                        ++recovered_root_parameter_count;
                        root_signature_changed = true;
                    }
                    if (signature.calling_convention.name != recovered.signature.calling_convention.name ||
                        signature.this_call != recovered.signature.this_call) {
                        signature.calling_convention = recovered.signature.calling_convention;
                        signature.this_call = recovered.signature.this_call;
                        recovered_root_convention = true;
                        root_signature_changed = true;
                    }
                    if (signature.return_storage.empty() && !same_snapshot_abi_type(return_type, recovered.return_type)) {
                        const auto canonical_type_id = [&]() -> std::optional<core::DataTypeId> {
                            using Kind = core::DataTypeKind;
                            std::string candidate;
                            if (recovered.return_type.kind == Kind::signed_integer) {
                                if (recovered.return_type.size == 1U)
                                    candidate = "type.int1";
                                else if (recovered.return_type.size == 2U)
                                    candidate = "type.int2";
                                else if (recovered.return_type.size == 4U)
                                    candidate = "type.int4";
                                else if (recovered.return_type.size == 8U)
                                    candidate = "type.int8";
                            } else if (recovered.return_type.kind == Kind::unsigned_integer) {
                                if (recovered.return_type.size == 1U)
                                    candidate = "type.uint1";
                                else if (recovered.return_type.size == 2U)
                                    candidate = "type.uint2";
                                else if (recovered.return_type.size == 4U)
                                    candidate = "type.uint4";
                                else if (recovered.return_type.size == 8U)
                                    candidate = "type.uint8";
                            } else if (recovered.return_type.kind == Kind::floating_point) {
                                if (recovered.return_type.size == sizeof(float))
                                    candidate = "type.float4";
                                else if (recovered.return_type.size == sizeof(double))
                                    candidate = "type.float8";
                            } else if (recovered.return_type.kind == Kind::boolean) {
                                candidate = "type.bool";
                            }
                            if (candidate.empty())
                                return std::nullopt;
                            const auto resolved = query->data_type(candidate);
                            if (!resolved || resolved->kind != recovered.return_type.kind ||
                                resolved->size != recovered.return_type.size ||
                                resolved->signed_value != recovered.return_type.signed_value)
                                return std::nullopt;
                            return core::DataTypeId{candidate};
                        }();
                        signature.return_type = canonical_type_id.value_or(recovered.signature.return_type);
                        return_type = recovered.return_type;
                        recovered_root_return = true;
                        root_signature_changed = true;
                    }
                    if (root_signature_changed) {
                        snapshot_function.signature = signature;
                    }
                }
            }
            pdb_root_abi_span.attribute("recode.trace_test_snapshot.pdb_root_candidate_count",
                                        static_cast<std::int64_t>(pdb_root.size()));
            pdb_root_abi_span.attribute("recode.trace_test_snapshot.pdb_root_parameter_count",
                                        static_cast<std::int64_t>(recovered_root_parameter_count));
            const bool recovered_root_abi =
                recovered_root_return || recovered_root_convention || recovered_root_parameter_count != 0U;
            pdb_root_abi_span.result(preserve_user_signature ? "preserved_user_signature"
                                                              : recovered_root_abi ? "recovered"
                                                                                   : "no_compatible_root_abi");
        }
        if (root_code_extent > 0U && root_code_extent <= 1024U * 1024U && project_state_.facade) {
            telemetry::Span body_decode_span{"rpc.trace_test_snapshot.body_decode",
                                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
            body_decode_span.attribute("recode.trace_test_snapshot.code_extent_size",
                                       static_cast<std::int64_t>(root_code_extent));
            std::size_t decoded_instruction_count{};
            bool decoded_complete_body{};
            auto loaded_image = pe::PeLoader::load_file(binary);
            if (loaded_image && loaded_image->optional_header().image_base == query_state_.preferred_image_base &&
                function_rva < loaded_image->optional_header().size_of_image &&
                root_code_extent <= loaded_image->optional_header().size_of_image - function_rva &&
                function.key.entry.offset <= std::numeric_limits<std::uint64_t>::max() - root_code_extent) {
                // PDB-only analysis can create an exact function symbol without decoding its body. Fill that gap from
                // the PE's bounded PDB code extent so TTD call boundaries still have real Sleigh instructions.
                std::map<std::uint64_t, core::Instruction> body_instructions;
                for (const auto& instruction : instructions)
                    body_instructions.try_emplace(instruction.key.address.offset, instruction);
                const auto code_end_rva = function_rva + root_code_extent;
                auto cursor_rva = function_rva;
                while (cursor_rva < code_end_rva) {
                    const auto address = core::Address{
                        function.key.entry.space, query_state_.preferred_image_base + cursor_rva};
                    auto existing = body_instructions.find(address.offset);
                    if (existing != body_instructions.end() && existing->second.length > 0U &&
                        !existing->second.pcode.operations.empty() &&
                        existing->second.length <= code_end_rva - cursor_rva) {
                        cursor_rva += existing->second.length;
                        continue;
                    }

                    const auto available = std::min<std::uint64_t>(15U, code_end_rva - cursor_rva);
                    auto raw_bytes = loaded_image->read_memory(address.offset, available);
                    if (!raw_bytes)
                        break;
                    const core::contracts::DecodeRequest decode_request{
                        address, core::Bytes{std::move(*raw_bytes)}, instruction_processor_context()};
                    const auto decoded = project_state_.facade->decode_instruction(decode_request);
                    if (!decoded || decoded->length == 0U || decoded->length > available ||
                        decoded->length > code_end_rva - cursor_rva)
                        break;

                    auto materialized = core::materialize_decoded_instruction(*decoded, address);
                    if (existing == body_instructions.end())
                        body_instructions.emplace(address.offset, std::move(materialized));
                    else
                        existing->second = std::move(materialized);
                    cursor_rva += decoded->length;
                    ++decoded_instruction_count;
                }
                decoded_complete_body = cursor_rva == code_end_rva;
                instructions.clear();
                instructions.reserve(body_instructions.size());
                for (auto& [address, instruction] : body_instructions) {
                    static_cast<void>(address);
                    instructions.push_back(std::move(instruction));
                }
            }
            body_decode_span.attribute("recode.trace_test_snapshot.decoded_instruction_count",
                                       static_cast<std::int64_t>(decoded_instruction_count));
            body_decode_span.result(decoded_complete_body ? "complete" : "partial_or_unavailable");
        }
        // The SDK uses one positional Windows x64 name after any exact-RVA PDB repair establishes receiver metadata.
        const auto snapshot_calling_convention = runtime_snapshot_abi::normalize_windows_x64_calling_convention(
            pointer_width, signature.calling_convention.name, signature.this_call);
        std::vector<snapshot_facts::SnapshotCallTargetFacts> call_targets;
        std::set<std::uint64_t> included_callees;
        std::optional<std::vector<snapshot_facts::SnapshotCallTargetFacts>> pdb_snapshot_call_targets;
        // Direct and indirect call candidates need the same bounded receiver type as root functions. Parse the full
        // PDB lazily once because many snapshots have no imported member callees to normalize.
        const auto pdb_snapshot_target_for = [&](std::uint64_t relative_entry)
            -> const snapshot_facts::SnapshotCallTargetFacts* {
            // Resolves `relative_entry` to the cached, bounded TTD ABI projection. The returned pointer remains valid
            // until schema preparation finishes; unsupported or absent targets return null.
            telemetry::Span member_abi_span{"rpc.trace_test_snapshot.pdb_member_target",
                                            telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
            if (!pdb_snapshot_call_targets) {
                pdb_snapshot_call_targets = snapshot_pdb_call_targets(binary, module, query_state_.preferred_image_base,
                                                                      std::nullopt, nullptr, true);
                member_abi_span.attribute("recode.trace_test_snapshot.pdb_candidate_count",
                                          static_cast<std::int64_t>(pdb_snapshot_call_targets->size()));
            }
            const auto found = std::ranges::find_if(*pdb_snapshot_call_targets, [&](const auto& candidate) {
                return candidate.identity.relative_entry == relative_entry;
            });
            if (found == pdb_snapshot_call_targets->end()) {
                member_abi_span.result("no_supported_target");
                return nullptr;
            }
            if (!found->parameter_types.empty() && found->parameter_types.front().kind == core::DataTypeKind::pointer)
                member_abi_span.attribute("recode.trace_test_snapshot.pdb_receiver_extent",
                                          static_cast<std::int64_t>(found->parameter_types.front().pointee_size));
            member_abi_span.result("identity_matched");
            return &*found;
        };
        for (const auto& instruction : instructions) {
            const bool is_direct_call = instruction.flow.kind == core::FlowKind::call ||
                                        instruction.flow.kind == core::FlowKind::conditional_call;
            // Conditional exits can tail-delegate from multiple blocks; use body membership to distinguish those
            // boundaries from ordinary intra-function branches instead of relying on the highest decoded address.
            const bool is_direct_tail_jump = instruction.flow.kind == core::FlowKind::branch &&
                                             instruction.flow.terminal && !instruction.flow.has_fallthrough &&
                                             instruction.flow.target &&
                                             instruction.flow.target->space == function.key.entry.space &&
                                             !function.body.contains(*instruction.flow.target);
            if ((!is_direct_call && !is_direct_tail_jump) || !instruction.flow.target)
                continue;
            const auto callee = query->function_at(*instruction.flow.target);
            if (!callee || callee->key.entry.offset < query_state_.preferred_image_base)
                continue;
            const auto callee_rva = callee->key.entry.offset - query_state_.preferred_image_base;
            if (included_callees.contains(callee_rva))
                continue;
            // A direct callee can have a rendered/recovered C prototype without an analyzer-persisted signature.
            auto callee_signature = effective_function_signature(*callee).value_or(core::FunctionSignature{});
            std::vector<snapshot_facts::SnapshotAbiTypeFacts> callee_parameter_types;
            const auto* pdb_member_target = callee_signature.source == "pdb" && callee_signature.this_call
                                                ? pdb_snapshot_target_for(callee_rva)
                                                : nullptr;
            if (callee_signature.source == "pdb" && callee_signature.this_call && !pdb_member_target)
                continue;
            if (pdb_member_target) {
                // The canonical report signature describes `this` with an opaque named pointee. The identity-matched
                // PDB target keeps that receiver's bounded object extent for TTD's pointer proof.
                callee_signature = pdb_member_target->signature;
                callee_parameter_types = pdb_member_target->parameter_types;
            } else if (!callee_signature.parameters.empty()) {
                callee_parameter_types.reserve(callee_signature.parameters.size());
                for (const auto& parameter : callee_signature.parameters)
                    callee_parameter_types.push_back(type_for(parameter.type.value()));
            } else {
                // A direct callee without a recovered prototype is inspected only after a concrete caller instruction
                // identifies it; register reads before the first call can then recover the used Windows x64 slots.
                std::vector<core::Instruction> callee_instructions;
                if (const auto callee_owner = query_state_.function_index_by_entry.find(callee->key.entry);
                    callee_owner != query_state_.function_index_by_entry.end()) {
                    for (const auto index : query_state_.function_instruction_indices[callee_owner->second]) {
                        if (index >= query_state_.instructions.size())
                            continue;
                        auto callee_instruction = query_state_.instructions[index];
                        if (callee_instruction.pcode.operations.empty() && project_state_.facade &&
                            !callee_instruction.bytes.empty()) {
                            const core::contracts::DecodeRequest decode_request{
                                callee_instruction.key.address, callee_instruction.bytes,
                                instruction_processor_context()};
                            if (const auto decoded = project_state_.facade->decode_instruction(decode_request))
                                callee_instruction =
                                    core::materialize_decoded_instruction(*decoded, callee_instruction.key.address);
                        }
                        callee_instructions.push_back(std::move(callee_instruction));
                    }
                }
                const auto entry_parameters =
                    runtime_snapshot_abi::infer_windows_x64_entry_register_parameters(callee_instructions);
                for (std::size_t ordinal = 0U; ordinal < entry_parameters.size(); ++ordinal) {
                    if (!entry_parameters[ordinal])
                        break;
                    const auto evidence = *entry_parameters[ordinal];
                    if (evidence.value_size == 0U || evidence.value_size > sizeof(std::uint64_t))
                        break;
                    const auto location = runtime_snapshot_abi::locate_windows_x64_argument(
                        ordinal, evidence.floating_point, evidence.value_size,
                        runtime_snapshot_abi::WindowsX64ArgumentBoundary::pre_call);
                    if (!location || (location->kind !=
                                          runtime_snapshot_abi::WindowsX64ArgumentLocationKind::integer_register &&
                                      location->kind !=
                                          runtime_snapshot_abi::WindowsX64ArgumentLocationKind::floating_point_register))
                        break;
                    const auto type_id = "undefined" + std::to_string(evidence.value_size);
                    callee_signature.parameters.push_back(core::FunctionParameter{
                        .name = std::format("inferred_arg_{}", ordinal),
                        .type = core::DataTypeId{type_id},
                        .storage = {core::StorageLocation{"register", location->register_space_offset,
                                                          evidence.value_size}},
                        .ordinal = static_cast<std::uint32_t>(ordinal),
                    });
                    callee_parameter_types.push_back(snapshot_facts::SnapshotAbiTypeFacts{
                        .kind = evidence.floating_point ? core::DataTypeKind::floating_point
                                                        : core::DataTypeKind::unknown,
                        .size = evidence.value_size,
                    });
                }
                if (callee_signature.calling_convention.name.empty())
                    callee_signature.calling_convention.name = snapshot_calling_convention;
            }
            if (callee_parameter_types.size() != callee_signature.parameters.size())
                continue;
            const auto callee_return_type = pdb_member_target != nullptr
                                                ? pdb_member_target->return_type
                                                : type_for(callee_signature.return_type.value());
            included_callees.insert(callee_rva);
            call_targets.push_back(snapshot_facts::SnapshotCallTargetFacts{
                .identity = {module, callee_rva},
                .signature = std::move(callee_signature),
                .parameter_types = std::move(callee_parameter_types),
                .return_type = callee_return_type,
            });
        }
        const auto accepts_function_pointer = [](const auto& parameter) {
            return parameter.kind == core::DataTypeKind::pointer &&
                   parameter.pointee_kind == core::DataTypeKind::function_definition;
        };
        const bool root_accepts_callback = std::ranges::any_of(parameter_types, accepts_function_pointer);
        const bool direct_callee_accepts_callback = std::ranges::any_of(call_targets, [](const auto& candidate) {
            return std::ranges::any_of(candidate.parameter_types, [](const auto& parameter) {
                return parameter.kind == core::DataTypeKind::pointer &&
                       parameter.pointee_kind == core::DataTypeKind::function_definition;
            });
        });
        if (root_accepts_callback || direct_callee_accepts_callback) {
            telemetry::Span callback_abi_span{"rpc.trace_test_snapshot.pdb_callback_targets",
                                              telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
            // A callback can enter the target through an indirect call, so retain bounded PDB ABI candidates even
            // when no statically decoded direct destination identifies them.
            if (!pdb_snapshot_call_targets) {
                pdb_snapshot_call_targets = snapshot_pdb_call_targets(
                    binary, module, query_state_.preferred_image_base, std::nullopt, nullptr, true);
            }
            std::size_t appended_callback_target_count{};
            for (const auto& candidate : *pdb_snapshot_call_targets) {
                if (included_callees.insert(candidate.identity.relative_entry).second) {
                    call_targets.push_back(candidate);
                    ++appended_callback_target_count;
                }
            }
            callback_abi_span.attribute("recode.trace_test_snapshot.pdb_candidate_count",
                                        static_cast<std::int64_t>(pdb_snapshot_call_targets->size()));
            callback_abi_span.attribute("recode.trace_test_snapshot.callback_target_count",
                                        static_cast<std::int64_t>(appended_callback_target_count));
            callback_abi_span.result(pdb_snapshot_call_targets->empty() ? "no_candidates" : "loaded");
        }
        // PE imports have no analyzed function entry; include only APIs with an exact replay-side ABI adapter.
        for (auto imported_target : snapshot_kernel_api_import_call_targets(binary, query_state_.preferred_image_base)) {
            if (included_callees.insert(imported_target.identity.relative_entry).second)
                call_targets.push_back(std::move(imported_target));
        }
        // The decoder can retain fallthrough for unresolved targets; every decoded terminal BRANCHIND may delegate
        // from a conditional exit, with TTD supplying the concrete destination at the executed boundary.
        const bool contains_indirect_tail_jump = std::ranges::any_of(
            instructions, [](const core::Instruction& instruction) {
                return instruction.flow.kind == core::FlowKind::indirect_branch && instruction.flow.terminal &&
                       !instruction.flow.has_fallthrough &&
                       std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                           return operation.opcode == core::PcodeOpcode::branch_ind;
                       });
            });
        const bool contains_indirect_transfer =
            contains_indirect_tail_jump ||
            std::ranges::any_of(instructions, [](const core::Instruction& instruction) {
                return instruction.flow.kind == core::FlowKind::indirect_call ||
                       std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                           return operation.opcode == core::PcodeOpcode::call_ind;
                       });
            });
        const bool contains_unindexed_direct_target = std::ranges::any_of(
            instructions, [&](const core::Instruction& instruction) {
                const bool direct_call = instruction.flow.kind == core::FlowKind::call ||
                                         instruction.flow.kind == core::FlowKind::conditional_call;
                return direct_call && instruction.flow.target &&
                       instruction.flow.target->space == function.key.entry.space &&
                       !query->function_at(*instruction.flow.target);
            });
        if ((contains_indirect_transfer || contains_unindexed_direct_target) && pointer_width == 64U &&
            project_state_.descriptor.architecture == "x86-64") {
            telemetry::Span pdb_abi_span{"rpc.trace_test_snapshot.pdb_call_abi",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
            const auto pdb_call_targets = snapshot_pdb_call_targets(binary, module, query_state_.preferred_image_base);
            for (const auto& pdb_target : pdb_call_targets) {
                if (included_callees.insert(pdb_target.identity.relative_entry).second)
                    call_targets.push_back(pdb_target);
            }
            pdb_abi_span.attribute("recode.trace_test_snapshot.pdb_candidate_count",
                                   static_cast<std::int64_t>(pdb_call_targets.size()));
            pdb_abi_span.result(pdb_call_targets.empty() ? "no_supported_targets" : "identity_matched");
        }
        if (contains_indirect_transfer) {
            // TTD supplies the actual destination of an indirect CALL or terminal indirect JMP. Include same-image
            // function ABIs that are already analyzed plus identity-matched PDB members absent from the function
            // index. Do not decompile unrelated functions: lazy recovery of every possible indirect destination
            // delays a one-call snapshot and would turn uncertain metadata into guessed calling conventions.
            for (const auto& candidate : query_state_.functions) {
                if (candidate.key.entry.space != function.key.entry.space ||
                    candidate.key.entry.offset < query_state_.preferred_image_base)
                    continue;
                const auto candidate_rva = candidate.key.entry.offset - query_state_.preferred_image_base;
                if (included_callees.contains(candidate_rva))
                    continue;
                const auto qualified_name = candidate.namespace_name.empty()
                                                 ? candidate.name
                                                 : candidate.namespace_name + "::" + candidate.name;
                const auto first_scope = qualified_name.find("::");
                const auto second_scope = first_scope == std::string::npos
                                              ? std::string::npos
                                              : qualified_name.find("::", first_scope + 2U);
                const bool nested_qualified_name = second_scope != std::string::npos;
                if (candidate.signature && nested_qualified_name && !candidate.signature->this_call &&
                    candidate.signature->calling_convention.name != "__thiscall") {
                    const auto& source_signature = *candidate.signature;
                    const bool receiver_already_explicit =
                        !source_signature.parameters.empty() && source_signature.parameters.front().name == "this";
                    if (!receiver_already_explicit) {
                        // CodeView LF_MFUNCTIONs may use the unified x64 cdecl spelling while omitting their hidden
                        // receiver. Model that RCX object slot explicitly before validating remaining positional args.
                        auto member_signature = source_signature;
                        member_signature.this_call = true;
                        member_signature.calling_convention = core::CallingConvention{"__thiscall", {}};
                        std::vector<snapshot_facts::SnapshotAbiTypeFacts> member_parameter_types;
                        member_parameter_types.reserve(member_signature.parameters.size() + 1U);
                        member_parameter_types.push_back(snapshot_facts::SnapshotAbiTypeFacts{
                            .kind = core::DataTypeKind::pointer,
                            .size = 8U,
                            .pointee_kind = core::DataTypeKind::structure,
                            .pointee_size = 1U,
                            .pointee_alignment = 1U,
                            .pointee_fingerprint = "type.implicit_this",
                        });
                        member_signature.parameters.insert(member_signature.parameters.begin(),
                                                           core::FunctionParameter{
                                                               .name = "this",
                                                               .type = core::DataTypeId{"undefined8"},
                                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                                               .ordinal = 0U,
                                                           });
                        for (std::size_t ordinal = 1U; ordinal < member_signature.parameters.size(); ++ordinal) {
                            auto& parameter = member_signature.parameters[ordinal];
                            parameter.ordinal = static_cast<std::uint32_t>(ordinal);
                            // Source metadata often assigns explicit member arguments starting at RCX; the hidden
                            // receiver shifts them to RDX, R8, and R9 under the unified Windows x64 ABI.
                            parameter.storage.clear();
                            member_parameter_types.push_back(type_for(parameter.type.value()));
                        }
                        included_callees.insert(candidate_rva);
                        call_targets.push_back(snapshot_facts::SnapshotCallTargetFacts{
                            .identity = {module, candidate_rva},
                            .signature = std::move(member_signature),
                            .parameter_types = std::move(member_parameter_types),
                            .return_type = type_for(source_signature.return_type.value()),
                        });
                        continue;
                    }
                }
                if (!candidate.signature) {
                    // Recover only register evidence from the already indexed body of a qualified C++ method. This
                    // avoids decompiling unrelated candidates while giving virtual overrides a checked receiver ABI.
                    const auto candidate_owner = query_state_.function_index_by_entry.find(candidate.key.entry);
                    if (!nested_qualified_name || candidate_owner == query_state_.function_index_by_entry.end())
                        continue;
                    std::vector<core::Instruction> candidate_instructions;
                    for (const auto index : query_state_.function_instruction_indices[candidate_owner->second]) {
                        if (index < query_state_.instructions.size())
                            candidate_instructions.push_back(query_state_.instructions[index]);
                    }
                    if (candidate_instructions.empty())
                        continue;
                    const auto entry_parameters =
                        runtime_snapshot_abi::infer_windows_x64_entry_register_parameters(candidate_instructions);
                    core::FunctionSignature inferred_signature;
                    inferred_signature.calling_convention = core::CallingConvention{"__thiscall", {}};
                    inferred_signature.this_call = true;
                    inferred_signature.return_type = core::DataTypeId{"undefined8"};
                    inferred_signature.return_storage = {core::StorageLocation{"register", 0U, 8U}};
                    std::vector<snapshot_facts::SnapshotAbiTypeFacts> inferred_parameter_types;
                    inferred_signature.parameters.push_back(core::FunctionParameter{
                        .name = "this",
                        .type = core::DataTypeId{"undefined8"},
                        .storage = {core::StorageLocation{"register", 8U, 8U}},
                        .ordinal = 0U,
                    });
                    inferred_parameter_types.push_back(snapshot_facts::SnapshotAbiTypeFacts{
                        .kind = core::DataTypeKind::pointer,
                        .size = 8U,
                        .pointee_kind = core::DataTypeKind::structure,
                        .pointee_size = 1U,
                        .pointee_alignment = 1U,
                        .pointee_fingerprint = "type.implicit_this",
                    });
                    for (std::size_t ordinal = 1U; ordinal < entry_parameters.size(); ++ordinal) {
                        if (!entry_parameters[ordinal])
                            break;
                        const auto evidence = *entry_parameters[ordinal];
                        if (evidence.value_size == 0U || evidence.value_size > sizeof(std::uint64_t))
                            break;
                        const auto location = runtime_snapshot_abi::locate_windows_x64_argument(
                            ordinal, evidence.floating_point, evidence.value_size,
                            runtime_snapshot_abi::WindowsX64ArgumentBoundary::pre_call);
                        if (!location ||
                            (location->kind != runtime_snapshot_abi::WindowsX64ArgumentLocationKind::integer_register &&
                             location->kind != runtime_snapshot_abi::WindowsX64ArgumentLocationKind::floating_point_register))
                            break;
                        const auto type_id = "undefined" + std::to_string(evidence.value_size);
                        inferred_signature.parameters.push_back(core::FunctionParameter{
                            .name = std::format("inferred_arg_{}", ordinal),
                            .type = core::DataTypeId{type_id},
                            .storage = {core::StorageLocation{"register", location->register_space_offset,
                                                              evidence.value_size}},
                            .ordinal = static_cast<std::uint32_t>(inferred_signature.parameters.size()),
                        });
                        inferred_parameter_types.push_back(snapshot_facts::SnapshotAbiTypeFacts{
                            .kind = evidence.floating_point ? core::DataTypeKind::floating_point
                                                            : core::DataTypeKind::unknown,
                            .size = evidence.value_size,
                        });
                    }
                    included_callees.insert(candidate_rva);
                    call_targets.push_back(snapshot_facts::SnapshotCallTargetFacts{
                        .identity = {module, candidate_rva},
                        .signature = std::move(inferred_signature),
                        .parameter_types = std::move(inferred_parameter_types),
                        .return_type = snapshot_facts::SnapshotAbiTypeFacts{
                            .kind = core::DataTypeKind::unknown,
                            .size = 8U,
                        },
                    });
                    continue;
                }
                const auto* pdb_member_target = candidate.signature->source == "pdb" &&
                                                        candidate.signature->this_call
                                                    ? pdb_snapshot_target_for(candidate_rva)
                                                    : nullptr;
                if (candidate.signature->source == "pdb" && candidate.signature->this_call &&
                    !pdb_member_target)
                    continue;
                std::vector<snapshot_facts::SnapshotAbiTypeFacts> candidate_parameter_types;
                auto candidate_signature = *candidate.signature;
                if (pdb_member_target != nullptr) {
                    // Use the bounded snapshot PDB projection for member receivers; canonical signatures remain
                    // richer for reports, but their named forward declarations do not carry a proven object extent.
                    candidate_signature = pdb_member_target->signature;
                    candidate_parameter_types = pdb_member_target->parameter_types;
                } else {
                    candidate_parameter_types.reserve(candidate.signature->parameters.size());
                    for (const auto& parameter : candidate.signature->parameters)
                        candidate_parameter_types.push_back(type_for(parameter.type.value()));
                }
                included_callees.insert(candidate_rva);
                call_targets.push_back(snapshot_facts::SnapshotCallTargetFacts{
                    .identity = {module, candidate_rva},
                    .signature = std::move(candidate_signature),
                    .parameter_types = std::move(candidate_parameter_types),
                    .return_type = pdb_member_target != nullptr
                                       ? pdb_member_target->return_type
                                       : type_for(candidate.signature->return_type.value()),
                });
            }
        }
        return snapshot_facts::SnapshotTargetFacts{
            .function = std::move(snapshot_function),
            .identity =
                core::SnapshotFunctionIdentity{module, function.key.entry.offset - query_state_.preferred_image_base},
            .architecture = snapshot_architecture,
            .pointer_width = pointer_width,
            .calling_convention = snapshot_calling_convention,
            .parameter_types = std::move(parameter_types),
            .return_type = return_type,
            .call_targets = std::move(call_targets),
            .snapshot_directory = std::move(snapshot_directory)};
    }

    /// Converts a filesystem path to UTF-8 for stable frontend transport.
    [[nodiscard]] static std::string path_utf8(const std::filesystem::path& value) {
        const auto encoded = value.generic_u8string();
        return {reinterpret_cast<const char*>(encoded.data()), encoded.size()};
    }

    /// Parses provider-defined setting values as bounded opaque strings.
    [[nodiscard]] static trace_model::ProviderConfiguration trace_provider_configuration(const JsonValue* value) {
        trace_model::ProviderConfiguration configuration;
        if (value == nullptr || value->is_null())
            return configuration;
        if (!value->is_object())
            throw RpcError{-32602, "providerConfiguration must be an object."};
        for (const auto& [key, setting] : value->object()) {
            if (key.empty() || key.size() > 64U || !setting.is_string() || setting.string().size() > 32768U)
                throw RpcError{-32602, "Provider settings must have short keys and string values."};
            configuration.emplace(key, setting.string());
        }
        return configuration;
    }

    /// Parses a required array of bounded non-empty strings for arguments or module filters.
    [[nodiscard]] static std::vector<std::string> trace_string_array(const JsonValue& object, std::string_view key,
                                                                     bool allow_empty_values = true) {
        const auto* value = object.find(key);
        if (value == nullptr)
            return {};
        if (!value->is_array() || value->array().size() > 512U)
            throw RpcError{-32602, std::string(key) + " must be an array with at most 512 entries."};
        std::vector<std::string> result;
        result.reserve(value->array().size());
        for (const auto& item : value->array()) {
            if (!item.is_string() || item.string().size() > 32768U || (!allow_empty_values && item.string().empty()))
                throw RpcError{-32602, std::string(key) + " contains an invalid string entry."};
            result.push_back(item.string());
        }
        return result;
    }

    /// Parses an optional JSON integer without accepting fractional or string coercions.
    [[nodiscard]] static std::optional<std::int64_t> trace_optional_integer(const JsonValue& object,
                                                                            std::string_view key) {
        const auto* value = object.find(key);
        if (value == nullptr || value->is_null())
            return std::nullopt;
        if (!value->is_number())
            throw RpcError{-32602, std::string(key) + " must be an integer."};
        try {
            const auto parsed = value->integer();
            if (const auto* floating = std::get_if<double>(&value->storage());
                floating != nullptr && std::trunc(*floating) != *floating)
                throw RpcError{-32602, std::string(key) + " must be an integer."};
            return parsed;
        } catch (const RpcError&) {
            throw;
        } catch (...) {
            throw RpcError{-32602, std::string(key) + " is outside the supported integer range."};
        }
    }

    /// Parses an optional decimal uint64 field without losing precision in JSON numbers.
    [[nodiscard]] static std::optional<std::uint64_t> trace_optional_uint64(const JsonValue& object,
                                                                            std::string_view key) {
        const auto* value = object.find(key);
        if (value == nullptr || value->is_null())
            return std::nullopt;
        if (!value->is_string() || value->string().empty() || value->string().size() > 20U)
            throw RpcError{-32602, std::string(key) + " must be a decimal uint64 string."};
        std::uint64_t parsed{};
        const auto& text = value->string();
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed, 10);
        if (error != std::errc{} || end != text.data() + text.size())
            throw RpcError{-32602, std::string(key) + " must be a decimal uint64 string."};
        return parsed;
    }

    /// Converts a JSON recording request into the portable core model after enforcing DTO shape and range constraints.
    /// @param value Request object decoded from the traceRecorder RPC payload.
    /// @return A provider-neutral request with validated target, output, limits, and options.
    /// @throws RpcError When any required field is malformed or outside its supported range.
    [[nodiscard]] static trace_model::RecordingRequest parse_trace_recording_request(const JsonValue& value) {
        trace_model::RecordingRequest request;
        const auto& target = required_object(value, "target");
        const auto kind = required_string(target, "kind");
        if (kind == "launch") {
            trace_model::LaunchTarget launch;
            launch.executable = trace_path(required_string(target, "executable"));
            launch.arguments = trace_string_array(target, "arguments");
            if (const auto* directory = target.find("workingDirectory");
                directory != nullptr && !directory->is_null()) {
                if (!directory->is_string())
                    throw RpcError{-32602, "workingDirectory must be a string."};
                launch.working_directory = trace_path(directory->string());
            }
            if (const auto* inherit = target.find("inheritEnvironment"); inherit != nullptr) {
                if (!inherit->is_boolean())
                    throw RpcError{-32602, "inheritEnvironment must be a boolean."};
                launch.inherit_environment = inherit->boolean();
            }
            if (const auto* environment = target.find("environment"); environment != nullptr) {
                if (!environment->is_object() || environment->object().size() > 256U)
                    throw RpcError{-32602, "environment must be an object with at most 256 entries."};
                for (const auto& [key, entry] : environment->object()) {
                    if (key.empty() || key.find_first_of("=\r\n") != std::string::npos || !entry.is_string() ||
                        entry.string().size() > 32768U)
                        throw RpcError{-32602, "environment contains an invalid name or value."};
                    launch.environment.emplace(key, entry.string());
                }
            }
            request.target = std::move(launch);
        } else if (kind == "attach") {
            const auto process_id = trace_optional_integer(target, "processId");
            if (!process_id || *process_id <= 0 ||
                static_cast<std::uint64_t>(*process_id) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "processId must be a positive 32-bit integer."};
            request.target = trace_model::AttachTarget{static_cast<std::uint32_t>(*process_id)};
        } else {
            throw RpcError{-32602, "target.kind must be launch or attach."};
        }

        request.output_directory = trace_path(required_string(value, "outputDirectory"));
        request.trace_name = required_string(value, "traceName");
        const auto naming = required_string(value, "namingStrategy");
        if (naming == "explicit")
            request.naming_strategy = trace_model::OutputNamingStrategy::explicit_name;
        else if (naming == "numeric")
            request.naming_strategy = trace_model::OutputNamingStrategy::numeric_sequence;
        else if (naming == "timestamp")
            request.naming_strategy = trace_model::OutputNamingStrategy::timestamp;
        else
            throw RpcError{-32602, "namingStrategy must be explicit, numeric, or timestamp."};
        // Older Webview clients omit this optional retention preference, so the domain default removes the log.
        if (const auto* keep_log = value.find("keepDiagnosticLog"); keep_log != nullptr) {
            if (!keep_log->is_boolean())
                throw RpcError{-32602, "keepDiagnosticLog must be a boolean."};
            request.keep_diagnostic_log = keep_log->boolean();
        }
        const auto retention = required_string(value, "retentionMode");
        if (retention == "full")
            request.retention_mode = trace_model::RetentionMode::full;
        else if (retention == "rolling")
            request.retention_mode = trace_model::RetentionMode::rolling;
        else
            throw RpcError{-32602, "retentionMode must be full or rolling."};
        if (const auto duration = trace_optional_integer(value, "maximumDurationMs"); duration) {
            if (*duration < 0)
                throw RpcError{-32602, "maximumDurationMs cannot be negative."};
            if (*duration > 0)
                request.maximum_duration = std::chrono::milliseconds{*duration};
        }
        request.maximum_file_size_bytes = trace_optional_uint64(value, "maximumFileSizeBytes");
        if (const auto* children = value.find("recordChildren"); children != nullptr) {
            if (!children->is_boolean())
                throw RpcError{-32602, "recordChildren must be a boolean."};
            request.record_children = children->boolean();
        }
        request.module_filters = trace_string_array(value, "moduleFilters", false);
        request.provider_configuration = trace_provider_configuration(value.find("providerConfiguration"));
        return request;
    }

    /// Maps portable lifecycle states to stable camel-case JSON values.
    [[nodiscard]] static std::string_view trace_state_name(trace_model::RecordingState state) noexcept {
        switch (state) {
            case trace_model::RecordingState::idle:
                return "idle";
            case trace_model::RecordingState::preparing:
                return "preparing";
            case trace_model::RecordingState::launching:
                return "launching";
            case trace_model::RecordingState::attaching:
                return "attaching";
            case trace_model::RecordingState::initializing:
                return "initializing";
            case trace_model::RecordingState::recording:
                return "recording";
            case trace_model::RecordingState::stopping:
                return "stopping";
            case trace_model::RecordingState::finalizing:
                return "finalizing";
            case trace_model::RecordingState::completed:
                return "completed";
            case trace_model::RecordingState::failed:
                return "failed";
            case trace_model::RecordingState::cancelled:
                return "cancelled";
        }
        return "failed";
    }

    /// Maps portable completion reasons to stable JSON values.
    [[nodiscard]] static std::string_view trace_completion_reason_name(trace_model::CompletionReason reason) noexcept {
        switch (reason) {
            case trace_model::CompletionReason::unspecified:
                return "unspecified";
            case trace_model::CompletionReason::manual_stop:
                return "manualStop";
            case trace_model::CompletionReason::duration_limit_reached:
                return "durationLimitReached";
            case trace_model::CompletionReason::trace_size_limit_reached:
                return "traceSizeLimitReached";
            case trace_model::CompletionReason::target_exited:
                return "targetExited";
            case trace_model::CompletionReason::recorder_failed:
                return "recorderFailed";
            case trace_model::CompletionReason::cancelled:
                return "cancelled";
            case trace_model::CompletionReason::backend_shutdown:
                return "backendShutdown";
        }
        return "unspecified";
    }

    /// Maps provider health to stable, portable frontend status values.
    [[nodiscard]] static std::string_view trace_health_name(trace_model::ProviderHealth health) noexcept {
        switch (health) {
            case trace_model::ProviderHealth::ready:
                return "ready";
            case trace_model::ProviderHealth::not_found:
                return "notFound";
            case trace_model::ProviderHealth::requires_elevation:
                return "requiresElevation";
            case trace_model::ProviderHealth::invalid_configuration:
                return "invalidConfiguration";
            case trace_model::ProviderHealth::unsupported:
                return "unsupported";
        }
        return "unsupported";
    }

    /// Maps one capability support level to its stable frontend representation.
    [[nodiscard]] static std::string_view
    trace_capability_support_name(trace_model::CapabilitySupport support) noexcept {
        switch (support) {
            case trace_model::CapabilitySupport::native:
                return "native";
            case trace_model::CapabilitySupport::emulated:
                return "emulated";
            case trace_model::CapabilitySupport::unsupported:
                return "unsupported";
        }
        return "unsupported";
    }

    /// Maps capability input metadata to a small renderer vocabulary.
    [[nodiscard]] static std::string_view trace_capability_input_name(trace_model::CapabilityInputKind input) noexcept {
        switch (input) {
            case trace_model::CapabilityInputKind::none:
                return "none";
            case trace_model::CapabilityInputKind::toggle:
                return "toggle";
            case trace_model::CapabilityInputKind::number:
                return "number";
            case trace_model::CapabilityInputKind::choice:
                return "choice";
            case trace_model::CapabilityInputKind::path:
                return "path";
            case trace_model::CapabilityInputKind::token_list:
                return "tokenList";
        }
        return "none";
    }

    /// Serializes provider identity, health, capabilities, and optional companion output metadata.
    /// @param provider Provider description returned by the recorder implementation.
    /// @return Stable camel-case metadata for the Trace Recorder Webview contract.
    [[nodiscard]] static JsonValue trace_provider_json(const trace_model::ProviderMetadata& provider) {
        JsonValue::Array capabilities;
        for (const auto& capability : provider.capabilities) {
            JsonValue::Array choices;
            for (const auto& choice : capability.choices)
                choices.push_back(
                    object({{"value", choice.value}, {"label", choice.label}, {"description", choice.description}}));
            auto encoded = object({{"id", capability.id},
                                   {"group", capability.group},
                                   {"label", capability.label},
                                   {"description", capability.description},
                                   {"support", std::string{trace_capability_support_name(capability.support)}},
                                   {"inputKind", std::string{trace_capability_input_name(capability.input_kind)}},
                                   {"advanced", capability.advanced},
                                   {"choices", JsonValue{std::move(choices)}}});
            if (capability.minimum)
                encoded.object().emplace("minimum", *capability.minimum);
            if (capability.maximum)
                encoded.object().emplace("maximum", *capability.maximum);
            capabilities.push_back(std::move(encoded));
        }
        auto result = object({{"id", provider.id},
                              {"label", provider.label},
                              {"description", provider.description},
                              {"artifactExtension", provider.artifact_extension},
                              {"health", std::string{trace_health_name(provider.health)}},
                              {"healthMessage", provider.health_message},
                              {"capabilities", JsonValue{std::move(capabilities)}}});
        // Providers without a sidecar keep the older, smaller DTO and cannot expose a meaningless UI option.
        if (!provider.diagnostic_log_extension.empty())
            result.object().emplace("diagnosticLogExtension", provider.diagnostic_log_extension);
        return result;
    }

    /// Serializes a generic target without leaking provider command-line details.
    [[nodiscard]] static JsonValue trace_target_json(const trace_model::RecordingTarget& target) {
        if (const auto* launch = std::get_if<trace_model::LaunchTarget>(&target)) {
            JsonValue::Array arguments;
            for (const auto& argument : launch->arguments)
                arguments.emplace_back(argument);
            return object({{"kind", "launch"},
                           {"executable", path_utf8(launch->executable)},
                           {"arguments", JsonValue{std::move(arguments)}},
                           {"workingDirectory", path_utf8(launch->working_directory)}});
        }
        return object(
            {{"kind", "attach"},
             {"processId", static_cast<std::int64_t>(std::get<trace_model::AttachTarget>(target).process_id)}});
    }

    /// Serializes live progress and completed results for the recorder editor.
    [[nodiscard]] static JsonValue trace_snapshot_json(const trace_model::RecordingSnapshot& snapshot) {
        JsonValue::Array children;
        for (const auto& child : snapshot.child_traces)
            children.emplace_back(path_utf8(child));
        const auto started_at =
            snapshot.started_at.time_since_epoch().count() == 0
                ? std::int64_t{}
                : std::chrono::duration_cast<std::chrono::milliseconds>(snapshot.started_at.time_since_epoch()).count();
        auto target = trace_target_json(snapshot.target);
        if (snapshot.target_process_id)
            target.object().emplace("processId", static_cast<std::int64_t>(*snapshot.target_process_id));
        return object(
            {{"sessionId", snapshot.session_id},
             {"providerId", snapshot.provider_id},
             {"target", std::move(target)},
             {"state", std::string{trace_state_name(snapshot.state)}},
             {"outputTrace", path_utf8(snapshot.output_trace)},
             {"startedAtUnixMs", started_at},
             {"elapsedMs", snapshot.elapsed.count()},
             {"sizeBytes", std::to_string(snapshot.size_bytes)},
             {"maximumDurationMs",
              snapshot.maximum_duration ? JsonValue{snapshot.maximum_duration->count()} : JsonValue{}},
             {"maximumFileSizeBytes", snapshot.maximum_file_size_bytes
                                          ? JsonValue{std::to_string(*snapshot.maximum_file_size_bytes)}
                                          : JsonValue{}},
             {"retentionMode", snapshot.retention_mode == trace_model::RetentionMode::rolling ? "rolling" : "full"},
             {"completionReason", std::string{trace_completion_reason_name(snapshot.completion_reason)}},
             {"childTraces", JsonValue{std::move(children)}},
             {"diagnostic", snapshot.diagnostic}});
    }

    /// Returns provider RPC results while keeping the backend session coordinator as the lifecycle owner.
    [[nodiscard]] JsonValue trace_recording_rpc(std::string_view method, const JsonValue& params) {
        if (method == "traceRecorder/providers") {
            const auto configuration = trace_provider_configuration(params.find("providerConfiguration"));
            return object({{"provider", trace_provider_json(trace_recording_.metadata(configuration))}});
        }
        if (method == "traceRecorder/targets") {
            JsonValue::Array targets;
            if (!project_state_.descriptor.binaryPath.empty())
                targets.push_back(
                    object({{"path", project_state_.descriptor.binaryPath},
                            {"name", std::filesystem::path(project_state_.descriptor.binaryPath).filename().string()},
                            {"architecture", project_state_.descriptor.architecture},
                            {"source", "project"}}));
            const auto output_directory =
                project_state_.descriptor.rootPath.empty()
                    ? std::string{}
                    : path_utf8(trace_path(project_state_.descriptor.rootPath) / "recode" / "traces");
            return object({{"targets", JsonValue{std::move(targets)}}, {"defaultOutputDirectory", output_directory}});
        }
        if (method == "traceRecorder/processes") {
            const auto processes = trace_recording_.processes();
            if (!processes)
                throw RpcError{-32002, processes.error().message};
            JsonValue::Array values;
            values.reserve(processes->size());
            for (const auto& process : *processes)
                values.push_back(object({{"processId", static_cast<std::int64_t>(process.process_id)},
                                         {"name", process.name},
                                         {"executable", path_utf8(process.executable)},
                                         {"architecture", process.architecture},
                                         {"elevated", process.elevated ? JsonValue{*process.elevated} : JsonValue{}}}));
            return object({{"processes", JsonValue{std::move(values)}}});
        }
        if (method == "traceRecorder/validate" || method == "traceRecorder/start") {
            const auto& request_value = required_object(params, "request");
            auto request = parse_trace_recording_request(request_value);
            if (method == "traceRecorder/validate") {
                const auto prepared = trace_recording_.validate(std::move(request));
                if (!prepared)
                    throw_trace_recording_error(prepared.error());
                return object({{"valid", true}, {"outputTrace", path_utf8(prepared->output_trace)}});
            }
            core::contracts::OperationContext context;
            context.operation_id = telemetry::current_operation_id();
            const auto started = trace_recording_.start(std::move(request), std::move(context));
            if (!started)
                throw_trace_recording_error(started.error());
            return trace_snapshot_json(*started);
        }
        if (method == "traceRecorder/stop") {
            const auto session_id = required_string(params, "sessionId");
            const auto stopped = trace_recording_.stop(session_id);
            if (!stopped)
                throw_trace_recording_error(stopped.error());
            return trace_snapshot_json(*stopped);
        }
        if (method == "traceRecorder/status") {
            const auto snapshot = trace_recording_.snapshot();
            if (const auto* session_id = params.find("sessionId");
                session_id != nullptr && (!session_id->is_string() || (!session_id->string().empty() &&
                                                                       session_id->string() != snapshot.session_id)))
                throw RpcError{-32002, "The trace recording session is no longer available."};
            return trace_snapshot_json(snapshot);
        }
        throw RpcError{-32601, "Unknown trace recorder method: " + std::string(method)};
    }

    /// Creates an editable runtime-patch source or its isolated snapshot-test adapter through backend-owned paths.
    /// @param method Selects first-use editing or test-adapter creation.
    /// @param params Function identity and optional first-use implementation choice.
    /// @return Creation status and generated file paths for the VS Code client to open.
    /// @throws RpcError when project state, function identity, SDK assets, or filesystem operations are invalid.
    [[nodiscard]] JsonValue runtime_patch_rpc(std::string_view method, const JsonValue& params) {
        if (method != "runtimePatch/editFunction" && method != "runtimePatch/createTests")
            throw RpcError{-32601, "Unknown runtime-patch artifact method: " + std::string(method)};
        telemetry::Span span{"rpc.runtime_patch.artifact", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        span.attribute("rpc.method", method);
        std::string_view failure_stage{"project_state_validation"};
        try {
            if (!project_state_.facade || !project_state_.analyzed)
                throw RpcError{-32001, "Open and analyze a ReCode project before editing a runtime patch."};

            failure_stage = "request_validation";
            const auto function_id = required_string(params, "functionId");
            failure_stage = "source_tree_publish";
            static_cast<void>(source_tree());
            failure_stage = "function_lookup";
            const auto& function = find_function(function_id);
            failure_stage = "function_metadata";
            const auto metadata = function_metadata(function);
            failure_stage = "function_source_identity";
            const auto function_stem = GeneratedSourceRepository::function_source_name(function);
            const auto canonical_relative = GeneratedSourceRepository::function_source_relative_path(function, ".cpp");
            const auto header_relative = GeneratedSourceRepository::function_source_relative_path(function, ".h");
            const auto source_path =
                std::filesystem::path{project_state_.descriptor.rootPath} / "recode" / canonical_relative;
            const auto header_path =
                std::filesystem::path{project_state_.descriptor.rootPath} / "recode" / header_relative;
            // Large projects intentionally defer whole-tree generation, but this RPC needs the selected function's
            // canonical source immediately; materialize only that function through the existing interactive path.
            if (!std::filesystem::is_regular_file(source_path) || !std::filesystem::is_regular_file(header_path))
                static_cast<void>(refresh_source_entity(object({{"entityId", function_id}})));
            failure_stage = "canonical_source_open";
            std::ifstream source_file{source_path, std::ios::binary};
            if (!source_file)
                throw RpcError{-32001, "The canonical generated function source is missing: " + source_path.string()};
            failure_stage = "canonical_source_read";
            const std::string canonical_source{std::istreambuf_iterator<char>{source_file},
                                               std::istreambuf_iterator<char>{}};
            if (source_file.bad())
                throw RpcError{-32001, "Unable to read the canonical generated function source."};
            RuntimePatchFunctionSource source{
                .function_name = function.name.empty() ? function.key.entity.value() : function.name,
                .function_stem = function_stem,
                .canonical_header_relative_path = header_relative.generic_string(),
                .canonical_source = canonical_source,
                .entry_address = function.key.entry.offset,
                .preferred_image_base = query_state_.preferred_image_base,
                .module_name = std::filesystem::path{project_state_.descriptor.binaryPath}.filename().string(),
                .relative_entry = metadata.at("relativeEntry").string(),
                .prototype_fingerprint = metadata.at("prototypeFingerprint").string(),
                .return_type = metadata.at("returnType").string(),
            };
            failure_stage = "function_parameter_metadata";
            source.parameter_names.reserve(metadata.at("parameters").array().size());
            for (std::size_t index = 0; index < metadata.at("parameters").array().size(); ++index) {
                const auto serialized_name = metadata.at("parameters").array()[index].at("name").string();
                std::string identifier;
                // Decompiler parameter metadata can include declarator punctuation such as `*param_1`; the C++
                // definition needs only the final identifier token when constructing a trampoline call.
                for (std::size_t cursor = 0; cursor < serialized_name.size();) {
                    if (!std::isalpha(static_cast<unsigned char>(serialized_name[cursor])) &&
                        serialized_name[cursor] != '_') {
                        ++cursor;
                        continue;
                    }
                    const auto begin = cursor++;
                    while (cursor < serialized_name.size() &&
                           (std::isalnum(static_cast<unsigned char>(serialized_name[cursor])) ||
                            serialized_name[cursor] == '_'))
                        ++cursor;
                    identifier.assign(serialized_name, begin, cursor - begin);
                }
                if (identifier.empty())
                    identifier = "param_" + std::to_string(index);
                source.parameter_names.push_back(std::move(identifier));
            }
            failure_stage = "function_identity_list";
            source.function_addresses.reserve(query_state_.functions.size());
            for (const auto& candidate : query_state_.functions)
                source.function_addresses.emplace_back(candidate.name, candidate.key.entry.offset);

            failure_stage = "artifact_service";
            const auto project_root = std::filesystem::path{project_state_.descriptor.rootPath};
            const auto sdk_source_root = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "sdk" / "patch";
            JsonValue result;
            if (method == "runtimePatch/createTests") {
                result =
                    RuntimePatchArtifactService::create_tests(source, project_root, sdk_source_root, &failure_stage);
                span.attribute("recode.runtime_patch.created_source", result.at("createdSource").boolean());
                span.attribute("recode.runtime_patch.created_adapter", result.at("createdAdapter").boolean());
                span.result(result.at("createdAdapter").boolean() ? "created" : "preserved");
            } else {
                std::optional<RuntimePatchImplementation> implementation;
                std::string implementation_name;
                if (const auto* value = params.find("implementation"); value != nullptr) {
                    if (!value->is_string())
                        throw RpcError{-32602, "implementation must be 'replacement' or 'hook-only'."};
                    implementation_name = value->string();
                }
                if (implementation_name == "replacement")
                    implementation = RuntimePatchImplementation::replacement;
                else if (implementation_name == "hook-only")
                    implementation = RuntimePatchImplementation::hook_only;
                else if (!implementation_name.empty())
                    throw RpcError{-32602, "implementation must be 'replacement' or 'hook-only'."};
                result = RuntimePatchArtifactService::edit_function(source, project_root, sdk_source_root,
                                                                    implementation, &failure_stage);
                span.attribute("recode.runtime_patch.created_source", result.at("createdSource").boolean());
                span.result(result.at("status").string());
            }
            telemetry::log(
                telemetry::Severity::info, "runtime_patch", "Backend runtime-patch artifact operation completed",
                std::array{
                    telemetry::Field{"rpc.method", std::string{method}},
                    telemetry::Field{"recode.runtime_patch.created_source", result.at("createdSource").boolean()},
                    telemetry::Field{"recode.runtime_patch.created_adapter", method == "runtimePatch/createTests"
                                                                                 ? result.at("createdAdapter").boolean()
                                                                                 : false}});
            failure_stage = "complete";
            span.attribute("recode.runtime_patch.stage", failure_stage);
            return result;
        } catch (const RpcError& error) {
            span.attribute("recode.runtime_patch.failure_stage", failure_stage);
            span.attribute("rpc.error.code", error.code());
            span.attribute("recode.error.category", "rpc_error");
            span.fail("Runtime-patch artifact RPC failed");
            telemetry::log(
                telemetry::Severity::error, "runtime_patch", "Backend runtime-patch artifact operation failed",
                std::array{telemetry::Field{"rpc.method", std::string{method}},
                           telemetry::Field{"recode.error.category", std::string{"rpc_error"}},
                           telemetry::Field{"rpc.error.code", error.code()},
                           telemetry::Field{"recode.runtime_patch.failure_stage", std::string{failure_stage}}});
            throw;
        } catch (const std::exception& error) {
            span.attribute("recode.runtime_patch.failure_stage", failure_stage);
            span.attribute("rpc.error.code", std::int64_t{-32001});
            span.attribute("recode.error.category", "internal_error");
            span.fail("Runtime-patch artifact RPC failed");
            telemetry::log(
                telemetry::Severity::error, "runtime_patch", "Backend runtime-patch artifact operation failed",
                std::array{telemetry::Field{"rpc.method", std::string{method}},
                           telemetry::Field{"recode.error.category", std::string{"internal_error"}},
                           telemetry::Field{"rpc.error.code", std::int64_t{-32001}},
                           telemetry::Field{"recode.runtime_patch.failure_stage", std::string{failure_stage}}});
            throw RpcError{-32001, "Runtime-patch artifact creation failed: " + std::string(error.what())};
        }
    }

    /// Converts one typed ABI row into the width and pointer facts required by High-Pcode schema inference.
    /// @param type Stable project type identity attached to the function signature.
    /// @param abi Width, signedness, and immediate pointee facts recovered from project or PDB metadata.
    /// @param pointer_bytes Target pointer width used only when legacy ABI metadata omits a pointer width.
    /// @return Snapshot facts used for positional ABI bindings and pointer-reachable capture windows.
    [[nodiscard]] static test_snapshots::SnapshotSchemaValueFacts
    snapshot_schema_facts(std::string type, const snapshot_facts::SnapshotAbiTypeFacts& abi,
                          std::uint8_t pointer_bytes) {
        const bool pointer = abi.kind == core::DataTypeKind::pointer;
        const bool code_pointer = pointer && abi.pointee_kind == core::DataTypeKind::function_definition;
        const auto width = pointer && abi.size == 0U ? pointer_bytes : abi.size;
        return test_snapshots::SnapshotSchemaValueFacts{
            .type_id = type.empty() ? "unknown." + std::to_string(abi.size) : std::move(type),
            .width = width,
            .pointer = pointer && !code_pointer,
            .floating_point = abi.kind == core::DataTypeKind::floating_point,
            .pointee_is_array = abi.pointee_kind == core::DataTypeKind::array,
            .pointee_element_width = pointer && !code_pointer ? std::max(1U, abi.pointee_size) : 0U,
            .pointee_read = true,
            .pointee_write = true,
            .address_or_bytes = abi.kind == core::DataTypeKind::unknown && width == pointer_bytes,
            .code_pointer = code_pointer};
    }

    /// Builds the target and callee schema context from analyzed ABI facts plus one completed decompiler graph.
    /// @param target Existing generated-test target that supplies stable identity, ABI, and known callees.
    /// @param query Immutable project view used to validate data and image facts.
    /// @param operation_id Current RPC operation identity propagated into snapshot telemetry.
    /// @return Complete context required by `HighPcodeSnapshotService::prepare`.
    /// @errors Returns invalid_argument for incomplete ABI metadata and unsupported for non-x64 target images.
    [[nodiscard]] core::Result<test_snapshots::HighPcodeSnapshotContext>
    high_pcode_snapshot_context(const snapshot_facts::SnapshotTargetFacts& target,
                                const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                core::OperationId operation_id) const {
        const auto signature = target.function.signature;
        if (!signature)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Snapshot target has no resolved function signature."));
        if (target.pointer_width != 64U || target.architecture != "x86:LE:64:default")
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "High-Pcode snapshots currently require Windows x64 functions."));
        if (signature->parameters.size() != target.parameter_types.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "Snapshot ABI parameter metadata no longer matches the function prototype."));

        test_snapshots::HighPcodeSnapshotContext context;
        context.module = target.identity.module;
        context.image_base = query_state_.preferred_image_base;
        context.image_size = 0U;
        context.recording.operation_id = std::move(operation_id);
        context.recording.target_key = target.function.key.entity.value();
        context.recording.target = core::SnapshotAddressSelector{target.identity.module, {},
                                                                  target.identity.relative_entry};
        context.recording.abi = core::SnapshotAbiSchema{
            target.architecture,
            static_cast<std::uint8_t>(target.pointer_width / 8U),
            core::debugger::ByteOrder::little,
            signature->calling_convention.name.empty() || signature->calling_convention.name == "unknown"
                ? "windows-x64"
                : signature->calling_convention.name,
            "rsp"};
        context.recording.concurrency = core::SnapshotConcurrency::unchecked_shared;
        context.recording.limits.default_array_elements = 20U;
        context.recording.limits.maximum_memory_bytes = 1024U * 1024U;
        context.recording.limits.maximum_objects = 256U;
        context.recording.limits.maximum_calls = 4096U;
        context.recording.limits.maximum_path_steps = 64U;
        context.parameters.reserve(signature->parameters.size());
        for (std::size_t index = 0U; index < signature->parameters.size(); ++index) {
            const auto facts = snapshot_schema_facts(signature->parameters[index].type.value(),
                                                     target.parameter_types[index], context.recording.abi.pointer_bytes);
            if (facts.width == 0U || facts.width > 64U || facts.type_id.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "Snapshot target parameter has an unsupported ABI width or type."));
            context.parameters.push_back(facts);
        }
        const auto return_facts = snapshot_schema_facts(signature->return_type.value(), target.return_type,
                                                        context.recording.abi.pointer_bytes);
        if (target.return_type.kind != core::DataTypeKind::void_type && target.return_type.size != 0U) {
            if (return_facts.width > 64U || return_facts.type_id.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "Snapshot target return value has an unsupported ABI width or type."));
            context.result = return_facts;
        }

        const auto binary = std::filesystem::path{project_state_.descriptor.binaryPath};
        const auto image = pe::PeLoader::load_file(binary);
        if (image && image->optional_header().image_base == context.image_base)
            context.image_size = image->optional_header().size_of_image;
        if (context.image_size == 0U) {
            // The PE image size is preferred, but a valid analyzed memory map still bounds same-image global routes
            // when the binary file is no longer available beside the project.
            std::uint64_t image_end = context.image_base;
            for (const auto& region : query->memory_regions())
                if (region.range.start.space == target.function.key.entry.space &&
                    region.range.start.offset >= context.image_base)
                    image_end = std::max(image_end, region.range.end.offset);
            if (image_end > context.image_base)
                context.image_size = image_end - context.image_base;
        }

        std::set<std::uint64_t> seen_callee_addresses;
        for (const auto& candidate : target.call_targets) {
            if (candidate.identity.relative_entry > std::numeric_limits<std::uint64_t>::max() - context.image_base ||
                candidate.parameter_types.size() != candidate.signature.parameters.size())
                continue;
            const auto target_address = context.image_base + candidate.identity.relative_entry;
            if (!seen_callee_addresses.insert(target_address).second)
                continue;
            const bool imported = !candidate.external_module.empty() && !candidate.external_symbol.empty();
            const std::string identity_module = imported ? candidate.external_module : candidate.identity.module;
            if (identity_module.empty())
                continue;
            core::SnapshotAddressSelector identity;
            if (imported) {
                identity.module = identity_module;
                identity.symbol = identity_module + "!" + candidate.external_symbol;
            } else {
                identity.module = identity_module;
                identity.relative_address = candidate.identity.relative_entry;
            }
            std::vector<test_snapshots::SnapshotSchemaValueFacts> parameters;
            parameters.reserve(candidate.signature.parameters.size());
            bool supported = true;
            for (std::size_t index = 0U; index < candidate.signature.parameters.size(); ++index) {
                auto facts = snapshot_schema_facts(candidate.signature.parameters[index].type.value(),
                                                   candidate.parameter_types[index],
                                                   context.recording.abi.pointer_bytes);
                if (facts.width == 0U || facts.width > 64U || facts.type_id.empty()) {
                    supported = false;
                    break;
                }
                parameters.push_back(std::move(facts));
            }
            if (!supported)
                continue;
            std::optional<test_snapshots::SnapshotSchemaValueFacts> result;
            if (candidate.return_type.kind != core::DataTypeKind::void_type && candidate.return_type.size != 0U) {
                auto facts = snapshot_schema_facts(candidate.signature.return_type.value(), candidate.return_type,
                                                   context.recording.abi.pointer_bytes);
                if (facts.width == 0U || facts.width > 64U)
                    continue;
                result = std::move(facts);
            }
            context.callees.push_back(test_snapshots::HighPcodeSnapshotCallee{
                target_address,
                "callee." + std::to_string(candidate.identity.relative_entry),
                std::move(identity),
                std::move(parameters),
                std::move(result)});
        }
        return context;
    }

    /// Attaches completed High-Pcode graphs for known same-image callees that occur in the selected function body.
    /// @param context Mutable target schema context whose known callees will receive graph provenance when available.
    /// @param target Selected function metadata used to resolve the analyzed address space.
    /// @param decompilation Selected function graph used to restrict work to actual direct CALL targets.
    /// @param query Immutable project view used to resolve a callee entry to its current function identity.
    /// @return Number of callees whose complete graphs were attached; unresolved callees retain ABI-only schemas.
    /// @sideeffects Queues interactive decompilation work and records bounded telemetry for fallback cases.
    [[nodiscard]] std::size_t attach_snapshot_callee_decompilations(
        test_snapshots::HighPcodeSnapshotContext& context, const snapshot_facts::SnapshotTargetFacts& target,
        const core::Decompilation& decompilation,
        const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
        telemetry::Span span{"rpc.trace_test_snapshot.callee_decompilation", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        std::unordered_set<std::uint64_t> direct_targets;
        for (const auto& operation : decompilation.pcode_provenance) {
            if (operation.opcode_value != std::to_underlying(core::PcodeOpcode::call) &&
                operation.opcode_value != std::to_underlying(core::PcodeOpcode::call_ind))
                continue;
            if (operation.call_target_address) {
                direct_targets.insert(*operation.call_target_address);
            } else if (!operation.input_varnodes.empty()) {
                const auto target_value = std::ranges::find(decompilation.varnode_provenance,
                                                            operation.input_varnodes.front(),
                                                            &core::DecompilationVarnodeProvenance::create_index);
                if (target_value != decompilation.varnode_provenance.end() && target_value->space == "const")
                    direct_targets.insert(target_value->offset);
            }
        }
        std::size_t attached{};
        for (auto& callee : context.callees) {
            if (!direct_targets.contains(callee.pcode_target_address) ||
                callee.identity.module != context.module || callee.pcode_target_address == target.function.key.entry.offset)
                continue;
            const core::Address entry{target.function.key.entry.space, callee.pcode_target_address};
            const auto function = query->function_at(entry);
            if (!function || function->key == target.function.key)
                continue;
            auto task = project_state_.facade->decompile(function->key, core::contracts::WorkPriority::interactive,
                                                         false);
            if (!task.valid()) {
                telemetry::log(telemetry::Severity::warning, "rpc",
                               "Snapshot callee graph could not be queued; retaining its ABI-only schema",
                               std::array{telemetry::Field{"recode.snapshot.callee_rva",
                                                           static_cast<std::int64_t>(callee.identity.relative_address.value_or(0U))},
                                          telemetry::Field{"recode.snapshot.failure_stage",
                                                           std::string{"decompile_queue"}}});
                continue;
            }
            auto graph = task.get();
            if (!graph || graph->status != core::DecompilationStatus::complete || graph->pcode_provenance.empty()) {
                telemetry::log(telemetry::Severity::warning, "rpc",
                               "Snapshot callee graph is unavailable; retaining its ABI-only schema",
                               std::array{telemetry::Field{"recode.snapshot.callee_rva",
                                                           static_cast<std::int64_t>(callee.identity.relative_address.value_or(0U))},
                                          telemetry::Field{"recode.snapshot.failure_stage",
                                                           std::string{"decompile_incomplete"}}});
                continue;
            }
            callee.decompilation = std::make_shared<const core::Decompilation>(std::move(*graph));
            ++attached;
        }
        span.attribute("recode.test_snapshot.callee_decompiled_count", static_cast<std::int64_t>(attached));
        span.result(attached == 0U ? "abi_only" : "graphs_attached");
        return attached;
    }

    /// Prepares automatic capture routes from the function's completed High-Pcode graph.
    /// @param target Generated-test target supplying function, ABI, and known callee identities.
    /// @param query Immutable project view used while preparing data and callee schemas.
    /// @return Fully typed recording request ready for the debugger-independent snapshot service.
    /// @errors Returns queue, decompilation, schema-generation, or unsupported-target diagnostics.
    [[nodiscard]] core::Result<core::SnapshotRecordingRequest>
    prepare_high_pcode_snapshot_request(const snapshot_facts::SnapshotTargetFacts& target,
                                        const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
        auto decompile_task = project_state_.facade->decompile(
            target.function.key, core::contracts::WorkPriority::interactive, false);
        if (!decompile_task.valid())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::queue_full,
                "Decompiler could not queue the selected snapshot target."));
        auto decompiled = decompile_task.get();
        if (!decompiled)
            return std::unexpected(decompiled.error());

        test_snapshots::HighPcodeSnapshotService snapshot_service;
        auto context = high_pcode_snapshot_context(target, query, telemetry::current_operation_id());
        if (!context)
            return std::unexpected(context.error());
        static_cast<void>(attach_snapshot_callee_decompilations(*context, target, *decompiled, query));
        return snapshot_service.prepare(*decompiled, std::move(*context));
    }

    /// Reads and validates one user-selected schema file inside the target's own schema directory.
    /// @param target Generated-test target whose identity and ABI constrain the custom schema.
    /// @param filename Direct-child `.json` filename selected through the VS Code schema menu.
    /// @return Parsed request with the current RPC operation ID attached.
    /// @errors Returns invalid_argument for unsafe paths, malformed schemas, or target/ABI mismatches; I/O errors are
    /// returned when the selected file cannot be read safely.
    [[nodiscard]] core::Result<core::SnapshotRecordingRequest>
    read_custom_snapshot_schema(const snapshot_facts::SnapshotTargetFacts& target,
                                std::string_view filename) const {
        if (filename.empty() || filename.size() > 255U || filename == "." || filename == ".." ||
            filename.find_first_of("/\\:") != std::string_view::npos || !filename.ends_with(".json"))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Custom snapshot schema must be a direct-child JSON filename.",
                "Choose a schema from this function's build/tests/snapshots/schemas folder."));

        const auto schema_directory = target.snapshot_directory / "schemas";
        const auto schema_path = schema_directory / std::filesystem::path{filename};
        std::error_code error;
        const auto directory_status = std::filesystem::symlink_status(schema_directory, error);
        if (error || std::filesystem::is_symlink(directory_status) ||
            !std::filesystem::is_directory(directory_status))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "The selected function's snapshot schema directory is unavailable or unsafe.",
                "Create a regular build/tests/snapshots/schemas directory and retry."));
        const auto file_status = std::filesystem::symlink_status(schema_path, error);
        if (error || std::filesystem::is_symlink(file_status) || !std::filesystem::is_regular_file(file_status))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "The selected custom snapshot schema is not a regular file.",
                "Select an existing JSON schema directly inside build/tests/snapshots/schemas."));
        const auto canonical_directory = std::filesystem::canonical(schema_directory, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to resolve the custom snapshot schema directory."));
        const auto canonical_file = std::filesystem::canonical(schema_path, error);
        if (error || canonical_file.parent_path() != canonical_directory)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "The selected custom snapshot schema resolves outside its schema directory."));
        const auto size = std::filesystem::file_size(canonical_file, error);
        if (error || size > 4U * 1024U * 1024U)
            return std::unexpected(core::Error::make(
                error ? core::DiagnosticCode::io_failure : core::DiagnosticCode::invalid_argument,
                "The selected custom snapshot schema is unreadable or exceeds the 4 MiB limit."));
        std::ifstream input{canonical_file, std::ios::binary};
        if (!input.is_open())
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to open the selected custom snapshot schema."));
        const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
        if (input.bad())
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to read the complete custom snapshot schema."));

        auto parsed = test_snapshots::parse_snapshot_recording_schema(contents);
        if (!parsed)
            return std::unexpected(parsed.error());
        const auto same_module = std::ranges::equal(
            parsed->target.module, target.identity.module, [](char left, char right) {
                return std::tolower(static_cast<unsigned char>(left)) ==
                       std::tolower(static_cast<unsigned char>(right));
            });
        if (parsed->target_key != target.function.key.entity.value() || !same_module ||
            !parsed->target.symbol.empty() || parsed->target.relative_address != target.identity.relative_entry ||
            parsed->abi.architecture != target.architecture ||
            parsed->abi.pointer_bytes != target.pointer_width / 8U ||
            parsed->abi.byte_order != core::debugger::ByteOrder::little ||
            parsed->abi.calling_convention != target.calling_convention ||
            parsed->abi.stack_pointer_register != "rsp")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "The selected snapshot schema targets a different function or ABI.",
                "Use a schema generated for this function, or update its target identity and Windows x64 ABI fields."));
        parsed->operation_id = telemetry::current_operation_id();
        return std::move(*parsed);
    }

    /// Writes a snapshot and a relative link to its generated or user-selected schema. Generated schemas use a stable
    /// content address beneath `schemas/`, so repeat recordings reuse the same exact document.
    /// @param directory Canonical generated function snapshot directory validated by the target builder.
    /// @param operation_id Current operation identity used to avoid clobbering prior snapshots.
    /// @param ordinal One-based invocation order within this target and trace operation.
    /// @param request Prepared request whose routes explain the snapshot's memory/global identities.
    /// @param snapshot Validated portable invocation timeline returned by the recorder.
    /// @param custom_schema_filename Existing user schema selected from the target's `schemas` directory, if any.
    /// @return Relative snapshot filename suitable for the frontend response.
    /// @errors Returns serialization or I/O failure; a failed second commit removes the first artifact.
    [[nodiscard]] static core::Result<std::filesystem::path>
    write_schema_snapshot(const std::filesystem::path& directory, std::string_view operation_id,
                          std::uint64_t ordinal, const core::SnapshotRecordingRequest& request,
                          const core::SchemaFunctionSnapshot& snapshot,
                          std::optional<std::string_view> custom_schema_filename = std::nullopt) {
        std::string safe_operation;
        safe_operation.reserve(std::min<std::size_t>(operation_id.size(), 64U));
        for (const unsigned char character : operation_id) {
            if (safe_operation.size() == 64U)
                break;
            safe_operation.push_back(std::isalnum(character) || character == '_' || character == '-'
                                         ? static_cast<char>(character)
                                         : '_');
        }
        if (safe_operation.empty())
            safe_operation = "snapshot";
        auto filename = std::filesystem::path{
            std::format("snapshot-{}-{:06}.json", safe_operation, ordinal)};
        auto destination = directory / filename;
        const auto schema_directory = directory / "schemas";
        std::error_code error;
        std::filesystem::create_directories(schema_directory, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to create the snapshot schema directory."));
        const auto schema_directory_status = std::filesystem::symlink_status(schema_directory, error);
        if (error || std::filesystem::is_symlink(schema_directory_status) ||
            !std::filesystem::is_directory(schema_directory_status))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The snapshot schema directory must be a regular directory."));

        std::optional<std::string> serialized_schema;
        std::filesystem::path schema_filename;
        if (custom_schema_filename) {
            if (custom_schema_filename->empty() || custom_schema_filename->size() > 255U ||
                custom_schema_filename->find_first_of("/\\:") != std::string_view::npos ||
                !custom_schema_filename->ends_with(".json"))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Custom snapshot schema reference is not a safe JSON filename."));
            schema_filename = std::filesystem::path{*custom_schema_filename};
        } else {
            const auto encoded_schema = test_snapshots::serialize_snapshot_recording_schema(request);
            if (!encoded_schema)
                return std::unexpected(encoded_schema.error());
            serialized_schema = *encoded_schema;
            // Addressing by canonical content makes identical automatic analyses reuse one immutable file.
            std::uint64_t schema_hash = 14695981039346656037ULL;
            for (const unsigned char byte : *serialized_schema) {
                schema_hash ^= byte;
                schema_hash *= 1099511628211ULL;
            }
            schema_filename = std::filesystem::path{
                std::format("recording-schema-{:016x}.schema.json", schema_hash)};
        }
        const auto schema_destination = schema_directory / schema_filename;
        auto schema_temporary = schema_destination;
        schema_temporary += ".tmp";
        const auto schema_reference = (std::filesystem::path{"schemas"} / schema_filename).generic_string();
        const auto serialized_snapshot = test_snapshots::serialize_schema_function_snapshot(
            snapshot, schema_reference);
        if (!serialized_snapshot)
            return std::unexpected(serialized_snapshot.error());

        bool snapshot_exists = std::filesystem::exists(destination, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to check whether the snapshot artifact already exists."));
        if (snapshot_exists) {
            // Some direct in-process callers reuse the surrounding operation ID across tests. Keep the natural
            // operation/ordinal name when unique, then add a process-unique suffix without deleting prior records.
            static std::atomic_uint64_t collision_sequence{};
            for (std::uint32_t attempt = 0U; snapshot_exists && attempt < 1024U; ++attempt) {
                const auto suffix = collision_sequence.fetch_add(1U, std::memory_order_relaxed) + 1U;
                filename = std::filesystem::path{
                    std::format("snapshot-{}-{:06}-{:08}.json", safe_operation, ordinal, suffix)};
                destination = directory / filename;
                error.clear();
                snapshot_exists = std::filesystem::exists(destination, error);
                if (error)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::io_failure,
                        "Unable to check a collision-safe snapshot artifact name."));
            }
            if (snapshot_exists)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Could not allocate a unique snapshot filename after repeated operation ID collisions."));
        }
        const bool schema_exists = std::filesystem::exists(schema_destination, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to check whether the schema artifact already exists."));
        if (custom_schema_filename && !schema_exists)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The selected custom snapshot schema disappeared before commit."));
        if (schema_exists) {
            const auto schema_status = std::filesystem::symlink_status(schema_destination, error);
            if (error || std::filesystem::is_symlink(schema_status) ||
                !std::filesystem::is_regular_file(schema_status))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "The snapshot schema artifact must be a regular file."));
        }
        if (schema_exists && serialized_schema) {
            std::ifstream existing_schema{schema_destination, std::ios::binary};
            const std::string existing_contents{std::istreambuf_iterator<char>{existing_schema},
                                                std::istreambuf_iterator<char>{}};
            if (!existing_schema.good() && !existing_schema.eof())
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to read the existing snapshot schema artifact."));
            if (existing_contents != *serialized_schema)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A snapshot schema artifact with a different body already exists."));
        }

        // Build both complete temporary files before publishing either name so readers never discover partial JSON.
        auto temporary = destination;
        temporary += ".tmp";
        const auto write_temporary = [](const std::filesystem::path& path,
                                        std::string_view contents) -> core::Result<void> {
            std::ofstream output{path, std::ios::binary | std::ios::trunc};
            if (!output.is_open())
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to create a temporary snapshot artifact file."));
            output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
            output.flush();
            if (!output.good()) {
                output.close();
                std::error_code cleanup_error;
                std::filesystem::remove(path, cleanup_error);
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to write a complete snapshot artifact file."));
            }
            return {};
        };
        if (!schema_exists && serialized_schema) {
            const auto schema_written = write_temporary(schema_temporary, *serialized_schema);
            if (!schema_written)
                return std::unexpected(schema_written.error());
        }
        const auto snapshot_written = write_temporary(temporary, *serialized_snapshot);
        if (!snapshot_written) {
            if (!schema_exists)
                std::filesystem::remove(schema_temporary, error);
            return std::unexpected(snapshot_written.error());
        }

        if (!schema_exists && serialized_schema) {
            std::filesystem::rename(schema_temporary, schema_destination, error);
            if (error) {
                std::filesystem::remove(temporary, error);
                std::filesystem::remove(schema_temporary, error);
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to commit the complete snapshot schema artifact."));
            }
        }
        std::filesystem::rename(temporary, destination, error);
        if (error) {
            std::filesystem::remove(temporary, error);
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to commit the complete snapshot record artifact."));
        }
        return filename;
    }

    /// Creates snapshots by decompiling each selected function, preparing its High-Pcode schemas, and recording through
    /// a Windows TTD replay session.
    /// @param method RPC operation selecting one function or every function with an existing generated test project.
    /// @param params Project-owned trace path, optional function identity, and bounded invocation limit.
    /// @return Aggregate counts and stable per-function outcomes consumed by the existing frontend command.
    /// @throws RpcError When the project, trace, test project, or request parameters are invalid.
    [[nodiscard]] JsonValue schema_trace_test_snapshot_rpc(std::string_view method, const JsonValue& params) {
        if (method != "traceTestSnapshot/create" && method != "traceTestSnapshot/createAll")
            throw RpcError{-32601, "Unknown function snapshot method: " + std::string(method)};
        if (!project_state_.facade)
            throw RpcError{-32001, "No project is open."};
        telemetry::Span span{"rpc.trace_test_snapshot", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        const auto started = std::chrono::steady_clock::now();
        const auto trace = validated_snapshot_trace(required_string(params, "tracePath"));
        std::uint64_t invocation_limit{};
        if (const auto* limit = params.find("limit"); limit != nullptr) {
            if (!std::holds_alternative<std::int64_t>(limit->storage()) || limit->integer() < 0 ||
                limit->integer() > 100000)
                throw RpcError{-32602, "Snapshot invocation limit must be an integer from 0 through 100000."};
            invocation_limit = static_cast<std::uint64_t>(limit->integer());
        }
        std::optional<std::string> custom_schema_file;
        if (const auto* schema_file = params.find("schemaFile"); schema_file != nullptr) {
            if (method != "traceTestSnapshot/create" || params.find("functionIds") != nullptr ||
                !schema_file->is_string())
                throw RpcError{-32602, "schemaFile requires one functionId on traceTestSnapshot/create."};
            custom_schema_file = schema_file->string();
            if (custom_schema_file->empty() || custom_schema_file->size() > 255U ||
                custom_schema_file->find_first_of("/\\:") != std::string::npos ||
                !custom_schema_file->ends_with(".json"))
                throw RpcError{-32602,
                               "schemaFile must be a direct-child JSON filename in the selected function's schemas folder."};
        }
        span.attribute("recode.trace_test_snapshot.schema_mode", custom_schema_file ? "custom" : "high_pcode");
        const auto query = project_state_.facade->query();
        std::vector<const core::FunctionSnapshot*> functions;
        if (method == "traceTestSnapshot/create") {
            if (const auto* function_ids = params.find("functionIds"); function_ids != nullptr) {
                if (!function_ids->is_array() || function_ids->array().empty() || params.find("functionId") != nullptr)
                    throw RpcError{-32602,
                                   "Snapshot create requires either one functionId or a non-empty functionIds array."};
                std::set<std::string, std::less<>> unique_ids;
                functions.reserve(function_ids->array().size());
                for (const auto& function_id : function_ids->array()) {
                    if (!function_id.is_string() || function_id.string().empty() ||
                        !unique_ids.insert(function_id.string()).second)
                        throw RpcError{-32602, "Snapshot functionIds must contain unique non-empty strings."};
                    functions.push_back(std::addressof(find_function(function_id.string())));
                }
            } else {
                functions.push_back(std::addressof(find_function(required_string(params, "functionId"))));
            }
        } else {
            functions.reserve(query_state_.functions.size());
            for (const auto& function : query_state_.functions)
                functions.push_back(std::addressof(function));
        }

        JsonValue::Array targets;
        std::size_t targets_with_tests{};
        std::size_t targets_created{};
        std::size_t invocations_scanned{};
        std::size_t snapshots_created{};
        std::size_t invocations_unsupported{};
        std::size_t target_failures{};
        const auto maximum_invocations = invocation_limit == 0U ? 100000U : invocation_limit;
        for (const auto* function : functions) {
            // Single-target capture owns its output directory and does not require an SDK-generated test adapter; bulk
            // creation stays scoped to functions whose test output tree was already selected by the caller.
            auto target = trace_test_snapshot_target(*function, query, method == "traceTestSnapshot/create");
            if (!target) {
                if (method == "traceTestSnapshot/create")
                    throw RpcError{-32602, "Create tests for this editable function before generating snapshots."};
                continue;
            }
            ++targets_with_tests;
            JsonValue::Array diagnostics;
            std::vector<std::filesystem::path> snapshot_files;
            std::size_t target_invocations{};
            std::size_t target_snapshots{};
            std::string status{"no_invocations"};
            const auto append_error = [&](const core::Error& error) {
                diagnostics.push_back(object({{"code", static_cast<std::int64_t>(error.code)},
                                              {"message", error.message},
                                              {"remediation", error.remediation}}));
            };

            test_snapshots::HighPcodeSnapshotService snapshot_service;
            // Custom files already contain the complete prepared route graph, so only the automatic choice invokes
            // decompilation and High-Pcode schema derivation on this recording request.
            auto prepared = custom_schema_file ? read_custom_snapshot_schema(*target, *custom_schema_file)
                                               : prepare_high_pcode_snapshot_request(*target, query);
            if (!prepared) {
                append_error(prepared.error());
                status = prepared.error().code == core::DiagnosticCode::unsupported ? "unsupported" : "failed";
            } else {
                prepared->operation_id = telemetry::current_operation_id();
                const auto debugger = win_ttd::create_win_ttd();
                if (!debugger) {
                    append_error(debugger.error());
                    status = "failed";
                } else {
                    auto replay = (*debugger)->create_session();
                    if (!replay) {
                        append_error(replay.error());
                        status = "failed";
                    } else {
                        auto opened = (*replay)->open_trace(trace);
                        if (!opened) {
                            append_error(opened.error());
                            status = "failed";
                        } else {
                            // Resolve the selected analyzed function's RVA through the provider because trace-time
                            // module bases can differ from the preferred addresses stored in the project model.
                            const auto runtime_entry = resolve_snapshot_runtime_entry(
                                **replay, target->identity.module, target->identity.relative_entry);
                            if (!runtime_entry) {
                                append_error(runtime_entry.error());
                                status = "failed";
                            } else {
                                const auto& entry = *runtime_entry;
                                for (std::uint64_t ordinal = 1U; ordinal <= maximum_invocations; ++ordinal) {
                                    const auto current_ip = (*replay)->instruction_pointer();
                                    if (!current_ip) {
                                        append_error(current_ip.error());
                                        status = "failed";
                                        break;
                                    }
                                    if (*current_ip != entry) {
                                        const std::array breakpoint{entry};
                                        const auto stop = (*replay)->continue_to_breakpoint(breakpoint, true);
                                        if (!stop) {
                                            append_error(stop.error());
                                            status = "failed";
                                            break;
                                        }
                                        if (stop->reason == core::replay::StopReason::boundary)
                                            break;
                                        if (stop->reason != core::replay::StopReason::watchpoint) {
                                            append_error(core::Error::make(
                                                core::DiagnosticCode::resource_mismatch,
                                                "TTD stopped before the selected function entry."));
                                            status = "failed";
                                            break;
                                        }
                                    }
                                    auto active_threads = (*replay)->threads();
                                    if (!active_threads) {
                                        append_error(active_threads.error());
                                        status = "failed";
                                        break;
                                    }
                                    const auto target_thread = std::ranges::find_if(
                                        *active_threads, [&](const auto& thread) {
                                            return thread.instruction_pointer == entry;
                                        });
                                    if (target_thread == active_threads->end())
                                        continue;
                                    auto selected = (*replay)->select_thread(target_thread->id);
                                    if (!selected) {
                                        append_error(selected.error());
                                        status = "failed";
                                        break;
                                    }
                                    ++target_invocations;
                                    ++invocations_scanned;
                                    auto captured = snapshot_service.record(**replay, *prepared);
                                    if (!captured) {
                                        append_error(captured.error());
                                        status = captured.error().code == core::DiagnosticCode::unsupported
                                                     ? "unsupported"
                                                     : "failed";
                                        break;
                                    }
                                    const auto file = write_schema_snapshot(
                                        target->snapshot_directory,
                                        telemetry::current_operation_id().value(), ordinal, *prepared, *captured,
                                        custom_schema_file ? std::optional<std::string_view>{*custom_schema_file}
                                                           : std::nullopt);
                                    if (!file) {
                                        append_error(file.error());
                                        status = "failed";
                                        break;
                                    }
                                    snapshot_files.push_back(*file);
                                    ++target_snapshots;
                                    ++snapshots_created;
                                    status = "created";
                                }
                            }
                        }
                    }
                }
            }
            if (target_snapshots > 0U)
                ++targets_created;
            if (status == "failed")
                ++target_failures;
            if (status == "unsupported")
                ++invocations_unsupported;
            JsonValue::Array snapshot_paths;
            for (const auto& path : snapshot_files)
                snapshot_paths.push_back(path_utf8(path));
            targets.push_back(object({{"functionId", function->key.entity.value()},
                                      {"name", function->name},
                                      {"module", target->identity.module},
                                      {"relativeEntry", std::to_string(target->identity.relative_entry)},
                                      {"status", status},
                                      {"invocationsScanned", static_cast<std::int64_t>(target_invocations)},
                                      {"snapshotsCreated", static_cast<std::int64_t>(target_snapshots)},
                                      {"snapshotFiles", std::move(snapshot_paths)},
                                      {"diagnostics", std::move(diagnostics)}}));
        }

        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - started);
        span.attribute("recode.trace_test_snapshot.target_count", static_cast<std::int64_t>(targets.size()));
        span.attribute("recode.trace_test_snapshot.invocation_count", static_cast<std::int64_t>(invocations_scanned));
        span.attribute("recode.trace_test_snapshot.created_count", static_cast<std::int64_t>(snapshots_created));
        span.attribute("recode.trace_test_snapshot.unsupported_count",
                       static_cast<std::int64_t>(invocations_unsupported));
        span.attribute("recode.trace_test_snapshot.failed_target_count", static_cast<std::int64_t>(target_failures));
        const auto result_category = target_failures > 0U ? "partial_failure"
                                  : invocations_unsupported > 0U ? "unsupported"
                                  : invocations_scanned == 0U ? "no_invocations"
                                  : snapshots_created == 0U ? "no_snapshots"
                                                            : "ok";
        span.result(result_category);
        telemetry::log(target_failures > 0U || invocations_unsupported > 0U ? telemetry::Severity::warning
                                                                           : telemetry::Severity::info,
                       "trace_test_snapshot", "High-Pcode TTD snapshot recording completed",
                       std::array{telemetry::Field{"recode.trace_test_snapshot.result_category",
                                                   std::string{result_category}},
                                  telemetry::Field{"recode.trace_test_snapshot.created_count",
                                                   static_cast<std::int64_t>(snapshots_created)},
                                  telemetry::Field{"recode.trace_test_snapshot.failed_target_count",
                                                   static_cast<std::int64_t>(target_failures)}});
        return object({{"traceFile", path_utf8(trace.filename())},
                       {"targetsScanned", static_cast<std::int64_t>(functions.size())},
                       {"targetsWithTests", static_cast<std::int64_t>(targets_with_tests)},
                       {"targetsProcessed", static_cast<std::int64_t>(targets.size())},
                       {"targetsCreated", static_cast<std::int64_t>(targets_created)},
                       {"invocationsScanned", static_cast<std::int64_t>(invocations_scanned)},
                       {"snapshotsCreated", static_cast<std::int64_t>(snapshots_created)},
                       {"invocationsUnsupported", static_cast<std::int64_t>(invocations_unsupported)},
                       {"targetFailures", static_cast<std::int64_t>(target_failures)},
                       {"elapsedMs", elapsed.count()},
                       {"targets", JsonValue{std::move(targets)}}});
    }

    /// Maps a portable validation or provider error into a stable JSON-RPC failure response.
    [[noreturn]] static void throw_trace_recording_error(const core::Error& error) {
        std::int64_t code = -32000;
        if (error.code == core::DiagnosticCode::invalid_argument)
            code = -32602;
        else if (error.code == core::DiagnosticCode::conflict)
            code = -32009;
        else if (error.code == core::DiagnosticCode::unsupported ||
                 error.code == core::DiagnosticCode::resource_unavailable)
            code = -32002;
        throw RpcError{
            code, error.message,
            object({{"diagnosticCode", static_cast<std::int64_t>(error.code)}, {"remediation", error.remediation}})};
    }

    /// Converts a required JSON string member to a validated value.
    /// @param object JSON object from which the required field is read.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string required_string(const JsonValue& object, std::string_view key) {
        const auto* value = object.find(key);
        if (value == nullptr || !value->is_string() || value->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return value->string();
    }

    /// Returns a required object member and rejects non-object parameter bags.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static const JsonValue& required_object(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_object())
            throw RpcError{-32602, "Missing or invalid object parameter: " + std::string(key)};
        return *member;
    }

    /// Converts a user-supplied filesystem path to an absolute normalized wire path.
    /// @param value User-supplied filesystem path to normalize.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string absolute_path(std::string value, std::string_view key) {
        std::error_code error;
        const auto normalized = std::filesystem::absolute(std::filesystem::path(std::move(value)), error);
        if (error)
            throw RpcError{-32602, "Unable to normalize " + std::string(key) + ": " + error.message()};
        return normalized.lexically_normal().generic_string();
    }

    /// Formats a canonical address string accepted by the TypeScript client.
    /// @param address Program address to format for the RPC response.
    [[nodiscard]] static std::string address_string(const core::Address& address) {
        std::ostringstream output;
        output << "0x" << std::hex << std::uppercase << address.offset;
        return output.str();
    }

    /// Formats a provenance offset using the same canonical wire spelling as
    /// projected instruction addresses.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] static std::string address_string(std::uint64_t offset) {
        std::ostringstream output;
        output << "0x" << std::hex << std::uppercase << offset;
        return output.str();
    }

    /// Builds a stable rename identity for one address-backed global variable.
    /// @param space Address-space name used to construct a generated global-symbol identity.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] static std::string global_symbol_id(std::string_view space, std::uint64_t offset) {
        return "global." + std::string(space) + "." + address_string(offset);
    }

    /// Reads the latest durable entity timestamp, using zero for legacy or non-projected entities.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] std::uint64_t entity_last_modified(std::string_view id) const {
        if (!project_state_.facade)
            return 0;
        return project_state_.facade->query()->last_modified_at(id).value_or(0);
    }

    /// Returns the directly called projected functions in deterministic source
    /// order.  Native flow targets are used instead of display names so calls
    /// to renamed functions still include the correct stable header.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] std::vector<const core::FunctionSnapshot*>
    called_functions(const core::FunctionSnapshot& function) const {
        const auto function_index = query_state_.function_index_by_entry.find(function.key.entry);
        if (function_index == query_state_.function_index_by_entry.end())
            return {};
        std::set<std::size_t> callee_indices;
        for (const auto instruction_index : query_state_.function_instruction_indices[function_index->second]) {
            const auto& instruction = query_state_.instructions[instruction_index];
            const auto is_call = instruction.flow.kind == core::FlowKind::call ||
                                 instruction.flow.kind == core::FlowKind::conditional_call ||
                                 instruction.flow.kind == core::FlowKind::indirect_call ||
                                 instruction.flow.kind == core::FlowKind::branch ||
                                 instruction.flow.kind == core::FlowKind::conditional_branch;
            if (!is_call || !instruction.flow.target)
                continue;
            const auto callee = query_state_.function_index_by_entry.find(*instruction.flow.target);
            if (callee != query_state_.function_index_by_entry.end() &&
                query_state_.functions[callee->second].key.entity != function.key.entity)
                callee_indices.insert(callee->second);
        }
        std::vector<const core::FunctionSnapshot*> result;
        result.reserve(callee_indices.size());
        for (const auto index : callee_indices)
            result.push_back(&query_state_.functions[index]);
        std::ranges::sort(result, [](const auto* left, const auto* right) {
            return GeneratedSourceRepository::function_source_name(*left) <
                   GeneratedSourceRepository::function_source_name(*right);
        });
        return result;
    }

    /// Parses a hexadecimal or decimal frontend address into the RAM space.
    /// @param value Frontend address text to parse.
    [[nodiscard]] static core::Address parse_address(std::string_view value) {
        auto text = std::string(value);
        const auto separator = text.find(":0x");
        if (separator != std::string::npos)
            text = text.substr(separator + 1U);
        std::uint64_t result{};
        const int base = text.starts_with("0x") || text.starts_with("0X") ? 16 : 10;
        const auto begin = text.data() + (base == 16 ? 2 : 0);
        const auto [end, error] = std::from_chars(begin, text.data() + text.size(), result, base);
        if (error != std::errc{} || end != text.data() + text.size())
            throw RpcError{-32602, "Invalid address: " + std::string(value)};
        return core::Address{core::AddressSpaceId{"ram"}, result};
    }

    /// Serializes raw bytes as lowercase hexadecimal for instruction DTOs.
    /// @param bytes Instruction bytes to serialize as hexadecimal text.
    [[nodiscard]] static std::string bytes_string(std::span<const std::uint8_t> bytes) {
        std::string result;
        constexpr std::string_view digits = "0123456789ABCDEF";
        result.reserve(bytes.empty() ? 0U : bytes.size() * 3U - 1U);
        for (std::size_t index = 0; index < bytes.size(); ++index) {
            if (index != 0)
                result.push_back(' ');
            const auto byte = bytes[index];
            result.push_back(digits[byte >> 4U]);
            result.push_back(digits[byte & 0x0fU]);
        }
        return result;
    }

    /// Returns the decoded operand text, falling back to the native assembly
    /// string when the decoder has not populated operand records separately.
    /// @param instruction Decoded instruction to encode, inspect, or add to the function snapshot.
    [[nodiscard]] static std::string instruction_operands(const core::Instruction& instruction) {
        std::string operands;
        for (const auto& operand : instruction.operands) {
            if (operand.text.empty())
                continue;
            if (!operands.empty())
                operands += ", ";
            operands += operand.text;
        }
        if (!operands.empty() || instruction.assembly.empty())
            return operands;
        const auto assembly_start = instruction.assembly.find_first_not_of(" \t");
        if (assembly_start == std::string::npos)
            return {};
        const auto assembly = instruction.assembly.substr(assembly_start);
        const auto separator = assembly.find_first_of(" \t");
        if (separator != std::string::npos && assembly.substr(0, separator).size() == instruction.mnemonic.size() &&
            std::ranges::equal(
                assembly.substr(0, separator), instruction.mnemonic,
                [](unsigned char left, unsigned char right) { return std::toupper(left) == std::toupper(right); }))
            return assembly.substr(assembly.find_first_not_of(" \t", separator));
        return assembly;
    }

    /// Returns the largest inclusive range endpoint in a function body.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] static core::Address function_end(const core::FunctionSnapshot& function) {
        if (function.body.ranges().empty())
            return function.key.entry;
        return function.body.ranges().back().end;
    }

    /// Returns the active image identifier, or the stable empty-workspace ID.
    [[nodiscard]] const std::string& image_id() const noexcept {
        return query_state_.image_id;
    }

    /// Converts one native function snapshot into a frontend summary.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] JsonValue function_summary(const core::FunctionSnapshot& function) const {
        return object({
            {"id", function.key.entity.value()},
            {"name", function.name.empty() ? function.key.entity.value() : function.name},
            {"entry", address_string(function.key.entry)},
            {"end", address_string(function_end(function))},
            {"imageId", query_state_.image_id},
            {"callingConvention", function.signature ? function.signature->calling_convention.name : "unknown"},
            {"parameterCount",
             static_cast<std::int64_t>(function.signature ? function.signature->parameters.size() : 0U)},
            {"blockCount", static_cast<std::int64_t>(function.blocks.size())},
        });
    }

    /// Converts one native function into metadata used by source, listing, and prototype editing views.
    /// @param function Canonical function snapshot to describe.
    /// @return JSON metadata whose parameter names include active process-local rename overlays.
    [[nodiscard]] JsonValue function_metadata(const core::FunctionSnapshot& function) const {
        auto result = function_summary(function).object();
        auto signature = effective_function_signature(function);
        // Keep metadata reads consistent with source and source-map views for process-local parameter renames.
        if (signature)
            for (std::size_t index = 0; index < signature->parameters.size(); ++index) {
                const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                if (const auto rename = source_state_.variable_renames.find(parameter_id);
                    rename != source_state_.variable_renames.end())
                    signature->parameters[index].name = rename->second.second;
            }
        result.emplace("signature", signature ? function_signature_text(function.name, *signature) : function.name);
        result.emplace("returnType", signature ? type_name_for_id(signature->return_type.value()) : "unknown");
        result.emplace("namespace", function.namespace_name);
        if (signature) {
            result.emplace("prototypeFingerprint", prototype_fingerprint(*signature));
            result.emplace("module", std::filesystem::path{project_state_.descriptor.binaryPath}.filename().string());
            result.emplace("architecture", project_state_.descriptor.architecture);
            result.emplace("pointerWidth",
                           static_cast<std::int64_t>(
                               project_state_.descriptor.architecture.find("64") != std::string::npos ? 64 : 32));
            if (function.key.entry.offset >= query_state_.preferred_image_base)
                result.emplace("relativeEntry",
                               std::to_string(function.key.entry.offset - query_state_.preferred_image_base));
        }
        JsonValue::Array parameters;
        if (signature) {
            result["callingConvention"] = signature->calling_convention.name;
            result["parameterCount"] = static_cast<std::int64_t>(signature->parameters.size());
            for (std::size_t index = 0; index < signature->parameters.size(); ++index) {
                const auto& parameter = signature->parameters[index];
                parameters.push_back(
                    object({{"id", function.key.entity.value() + ".parameter." + std::to_string(index)},
                            {"name", parameter.name},
                            {"typeId", parameter.type.value()},
                            {"displayType", type_name_for_id(parameter.type.value())}}));
            }
            result.emplace("prototype", function_prototype_value(*signature));
        }
        result.emplace("parameters", std::move(parameters));
        JsonValue::Array locals;
        for (const auto& variable : function.variables)
            locals.push_back(object({{"id", variable.id.value()},
                                     {"name", variable.name},
                                     {"typeId", variable.type.value()},
                                     {"displayType", type_name_for_id(variable.type.value())}}));
        result.emplace("locals", std::move(locals));
        return JsonValue{std::move(result)};
    }

    /// Converts the canonical core signature into the shared type/function editor payload.
    /// @param signature Function signature to assign or inspect.
    [[nodiscard]] JsonValue function_prototype_value(const core::FunctionSignature& signature) const {
        JsonValue::Array parameters;
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            const auto& parameter = signature.parameters[index];
            const auto parameter_id = parameter.id.empty() ? "parameter." + std::to_string(index) : parameter.id;
            auto value = object({{"id", parameter_id},
                                 {"name", parameter.name},
                                 {"typeId", parameter.type.value()},
                                 {"displayType", type_name_for_id(parameter.type.value())},
                                 {"ordinal", static_cast<std::int64_t>(parameter.ordinal)},
                                 {"comment", parameter.comment}});
            if (parameter.storage.size() == 1) {
                const auto& storage = parameter.storage.front();
                const auto space = std::string(storage.space.name());
                const auto kind = space == "register" ? "register"
                                  : space == "stack"  ? "stack"
                                  : space == "ram"    ? "memory"
                                                      : "";
                if (kind[0] != '\0') {
                    const auto token = pcode_storage_token(storage);
                    value.object().emplace("storage", object({{"name", token}, {"kind", kind}, {"value", token}}));
                }
            }
            parameters.push_back(std::move(value));
        }
        return object(
            {{"returnTypeId", signature.return_type.value()},
             {"returnTypeName", type_name_for_id(signature.return_type.value())},
             {"parameters", std::move(parameters)},
             {"comment", signature.comment},
             {"callingConvention",
              signature.calling_convention.name.empty() ? std::string{"unknown"} : signature.calling_convention.name},
             {"compilerSpecId", signature.calling_convention.compiler_spec_id},
             {"varargs", signature.variadic},
             {"noReturn", signature.no_return},
             {"inline", signature.inline_hint},
             {"thisCall", signature.this_call}});
    }

    /// Produces a stable declaration string for listing metadata from the canonical signature.
    /// @param name Name to resolve, look up, or assign.
    /// @param signature Function signature to assign or inspect.
    [[nodiscard]] std::string function_signature_text(std::string_view name,
                                                      const core::FunctionSignature& signature) const {
        std::string text = source_type_spelling_for_id(signature.return_type.value()) + " " + std::string{name} + "(";
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            if (index != 0)
                text += ", ";
            const auto& parameter = signature.parameters[index];
            text += source_type_spelling_for_id(parameter.type.value()) + " " + parameter.name;
        }
        if (signature.variadic) {
            if (!signature.parameters.empty())
                text += ", ";
            text += "...";
        }
        if (signature.parameters.empty() && !signature.variadic)
            text += "void";
        text += ")";
        return text;
    }

    /// Converts one persisted native p-code operation into its interactive listing DTO.
    /// @param operation P-code operation to inspect or simplify.
    /// @param address Address spelling to include in the p-code response.
    /// @param sequence_index Zero-based P-code operation index within its instruction.
    [[nodiscard]] JsonValue pcode_operation(const core::PcodeOp& operation, std::string_view address,
                                            std::size_t sequence_index) const {
        JsonValue::Array varnodes;
        std::set<std::string> seen_tokens;
        std::map<std::tuple<std::string, std::uint64_t, std::uint32_t>, std::string> token_cache;
        const auto token_for = [this, &token_cache](const core::StorageLocation& location) -> const std::string& {
            const auto key = std::tuple{std::string(location.space.name()), location.offset, location.size};
            const auto [entry, inserted] = token_cache.try_emplace(key);
            if (inserted)
                entry->second = pcode_storage_token(location);
            return entry->second;
        };
        const bool memory_operation =
            operation.memory_space.has_value() && operation.inputs.size() >= 2 &&
            (operation.opcode == core::PcodeOpcode::load || operation.opcode == core::PcodeOpcode::store);
        const auto first_visible_input = memory_operation ? std::size_t{1} : std::size_t{0};
        const auto append_varnode = [&](const core::StorageLocation& location) {
            const auto& token = token_for(location);
            if (!seen_tokens.insert(token).second)
                return;
            const auto space = std::string(location.space.name());
            const auto kind = space == "register" ? "register"
                              : space == "unique" ? "unique"
                              : space == "const"  ? "constant"
                              : space == "ram"    ? "memory"
                              : space == "stack"  ? "stack"
                                                  : "other";
            varnodes.push_back(object({{"token", token},
                                       {"kind", kind},
                                       {"space", space},
                                       {"offset", address_string(location.offset)},
                                       {"size", static_cast<std::int64_t>(location.size)}}));
        };
        if (operation.output)
            append_varnode(*operation.output);
        for (std::size_t index = first_visible_input; index < operation.inputs.size(); ++index)
            append_varnode(operation.inputs[index]);

        std::string text;
        if (operation.output)
            text = token_for(*operation.output) + " = ";
        const bool indirect_call = operation.opcode == core::PcodeOpcode::call_ind && !operation.inputs.empty();
        text += indirect_call ? "CALL" : std::string(core::pcode_opcode_name(operation.opcode));
        if (indirect_call) {
            const auto& target = operation.inputs.front();
            const auto target_space = std::string(target.space.name());
            text += target_space == "const" || target_space == "ram" ? " *[ram]" : " *";
            text += token_for(target);
            for (std::size_t index = 1; index < operation.inputs.size(); ++index) {
                text += ", ";
                text += token_for(operation.inputs[index]);
            }
        } else if (memory_operation) {
            text += " ";
            text += operation.memory_space->name();
            text += "[";
            text += token_for(operation.inputs[1]);
            text += "]";
            for (std::size_t index = 2; index < operation.inputs.size(); ++index) {
                text += ", ";
                text += token_for(operation.inputs[index]);
            }
        } else {
            for (const auto& input : operation.inputs) {
                text += " ";
                text += token_for(input);
            }
        }
        return object({
            {"id", "pcode." + std::string(address) + "." + std::to_string(sequence_index)},
            {"text", std::move(text)},
            {"registers", JsonValue::Array{}},
            {"varnodes", std::move(varnodes)},
        });
    }

    /// Formats a storage location with Ghidra-style register, temporary, constant, and memory symbols.
    /// @param location Storage location to validate or encode.
    [[nodiscard]] std::string pcode_storage_token(const core::StorageLocation& location) const {
        const auto space = std::string(location.space.name());
        const auto hexadecimal_offset = std::format("0x{:x}", location.offset);
        if (space == "register") {
            if (project_state_.facade) {
                const auto name = project_state_.facade->register_name(space, location.offset, location.size);
                if (!name.empty())
                    return name;
            }
            return std::format("register[{}:{}]", hexadecimal_offset, location.size);
        }
        if (space == "unique")
            return std::format("$U{:x}:{}", location.offset, location.size);
        if (space == "const") {
            const auto value = location.offset <= 9 ? std::to_string(location.offset) : hexadecimal_offset;
            return std::format("{}:{}", value, location.size);
        }
        if (space == "ram")
            return std::format("ram[{}]:{}", hexadecimal_offset, location.size);
        return std::format("{}[{}]:{}", space, hexadecimal_offset, location.size);
    }

    /// Returns the default processor context shared with the project's x86 decode path.
    [[nodiscard]] core::ProcessorContext instruction_processor_context() const {
        if (project_state_.descriptor.architecture.find("64") != std::string::npos ||
            project_state_.descriptor.architecture.find("x64") != std::string::npos)
            return core::ProcessorContext{{{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}}};
        return core::ProcessorContext{{{"addrsize", 1}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 0}}};
    }

    /// Returns one instruction's stored or lazily decoded p-code, optionally bypassing the static-project cache.
    /// @param instruction Decoded instruction to encode, inspect, or add to the function snapshot.
    /// @param bypass_cache When true, decode supplied bytes afresh and do not read or update the PE-backed cache.
    /// @return Ordered interactive P-code operations for the supplied instruction bytes.
    [[nodiscard]] JsonValue::Array instruction_pcode(const core::Instruction& instruction,
                                                     bool bypass_cache = false) const {
        const auto key = address_string(instruction.key.address);
        if (!bypass_cache) {
            if (const auto cached = query_state_.instruction_pcode_cache.find(key);
                cached != query_state_.instruction_pcode_cache.end())
                return cached->second;
        }

        JsonValue::Array result;
        const auto append_operations = [&](const auto& operations) {
            for (std::size_t index = 0; index < operations.size(); ++index)
                result.push_back(pcode_operation(operations[index], key, index));
        };
        if (!instruction.pcode.operations.empty()) {
            append_operations(instruction.pcode.operations);
        } else if (project_state_.facade && !instruction.bytes.empty()) {
            const core::contracts::DecodeRequest request{instruction.key.address, instruction.bytes,
                                                         instruction_processor_context()};
            const auto decoded = project_state_.facade->decode_instruction(request);
            if (decoded) {
                append_operations(decoded->pcode);
            } else {
                telemetry::log(
                    telemetry::Severity::warning, "listing", "Instruction p-code could not be decoded",
                    std::array{telemetry::Field{"recode.error.code", std::string{"instruction_decode_failed"}}});
            }
        }

        if (!bypass_cache) {
            if (query_state_.instruction_pcode_cache.size() >= instruction_pcode_cache_limit) {
                query_state_.instruction_pcode_cache.erase(query_state_.instruction_pcode_cache_order.front());
                query_state_.instruction_pcode_cache_order.pop_front();
            }
            query_state_.instruction_pcode_cache_order.push_back(key);
            query_state_.instruction_pcode_cache.emplace(key, result);
        }
        return result;
    }

    /// Converts one instruction snapshot into the shared instruction DTO.
    /// @param instruction Decoded instruction to encode, inspect, or add to the function snapshot.
    /// @param owner Function whose block facts determine block-entry and block-ID presentation, when available.
    /// @param bypass_pcode_cache Whether the instruction came from runtime bytes and must avoid static P-code entries.
    /// @return The listing wire value, including current P-code and any direct flow target.
    [[nodiscard]] JsonValue instruction_value(const core::Instruction& instruction,
                                              const core::FunctionSnapshot* owner = nullptr,
                                              bool bypass_pcode_cache = false) const {
        auto pcode = instruction_pcode(instruction, bypass_pcode_cache);
        const core::BasicBlock* owning_block = nullptr;
        if (owner != nullptr)
            for (const auto& block : owner->blocks) {
                const bool lists_instruction =
                    std::ranges::find(block.instruction_starts, instruction.key.address.offset) !=
                    block.instruction_starts.end();
                const bool covers_instruction = block.ranges.contains(instruction.key.address);
                if (lists_instruction || covers_instruction) {
                    owning_block = &block;
                    break;
                }
            }
        return object({
            {"address", address_string(instruction.key.address)},
            {"bytes", bytes_string(instruction.bytes.view())},
            {"mnemonic", instruction.mnemonic},
            {"operands", instruction_operands(instruction)},
            {"blockId", owning_block == nullptr ? "block.unknown" : owning_block->id.value()},
            {"isBlockEntry", owning_block != nullptr &&
                                 (!owning_block->instruction_starts.empty()
                                      ? owning_block->instruction_starts.front() == instruction.key.address.offset
                                      : !owning_block->ranges.empty() &&
                                            owning_block->ranges.ranges().front().start == instruction.key.address)},
            {"isDeleted", false},
            {"pcode", std::move(pcode)},
        });
    }

    /// Converts one native function into a listing function metadata object.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] JsonValue listing_function(const core::FunctionSnapshot& function) const {
        return object({
            {"functionId", function.key.entity.value()},
            {"name", function.name},
            {"signature",
             function.signature ? function_signature_text(function.name, *function.signature) : function.name},
            {"callingConvention", function.signature ? function.signature->calling_convention.name : "unknown"},
            {"returnType", function.signature ? type_name_for_id(function.signature->return_type.value()) : "unknown"},
            {"xrefs", JsonValue::Array{}},
            {"parameters", JsonValue::Array{}},
            {"locals", JsonValue::Array{}},
        });
    }

    /// Refreshes indexed views from the canonical projection and optionally preserves unaffected source artifacts.
    /// @param preserve_source_artifacts Keeps cached generated source for unaffected functions after a scoped mutation.
    void refresh_model(bool preserve_source_artifacts = false) {
        query_state_.instructions.clear();
        query_state_.function_index_by_entry.clear();
        query_state_.instruction_index_by_address.clear();
        query_state_.function_instruction_indices.clear();
        query_state_.instruction_pcode_cache.clear();
        query_state_.instruction_pcode_cache_order.clear();
        query_state_.functions.clear();
        query_state_.symbols.clear();
        query_state_.listing_rows.clear();
        query_state_.instruction_positions.clear();
        if (!project_state_.facade)
            return;
        const auto query = project_state_.facade->query();
        if (!query)
            return;
        query_state_.functions = query->functions();
        for (auto& function : query_state_.functions) {
            if (const auto rename = source_state_.function_renames.find(function.key.entity.value());
                rename != source_state_.function_renames.end())
                function.name = rename->second.second;
            if (function.signature)
                for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
                    const auto id = function.key.entity.value() + ".parameter." + std::to_string(index);
                    if (const auto rename = source_state_.variable_renames.find(id);
                        rename != source_state_.variable_renames.end())
                        function.signature->parameters[index].name = rename->second.second;
                }
            for (auto& variable : function.variables)
                if (const auto rename = source_state_.variable_renames.find(variable.id.value());
                    rename != source_state_.variable_renames.end())
                    variable.name = rename->second.second;
        }
        query_state_.instructions = query->instructions();
        query_state_.symbols = query->symbols();
        std::ranges::sort(query_state_.functions,
                          [](const auto& left, const auto& right) { return left.key.entry < right.key.entry; });
        std::ranges::sort(query_state_.instructions,
                          [](const auto& left, const auto& right) { return left.key.address < right.key.address; });
        // Older persisted function events did not contain CFG fields, so recover their views from canonical flow facts.
        for (auto& function : query_state_.functions)
            if (function.blocks.empty())
                function.blocks = core::build_basic_blocks(function, query_state_.instructions);
        query_state_.function_instruction_indices.resize(query_state_.functions.size());
        for (std::size_t function_index = 0; function_index < query_state_.functions.size(); ++function_index) {
            const auto& function = query_state_.functions[function_index];
            query_state_.function_index_by_entry.emplace(function.key.entry, function_index);
            auto& owned_instructions = query_state_.function_instruction_indices[function_index];
            for (const auto& range : function.body.ranges()) {
                auto instruction = std::ranges::lower_bound(query_state_.instructions, range.start, {},
                                                            [](const auto& value) { return value.key.address; });
                while (instruction != query_state_.instructions.end() &&
                       instruction->key.address.space == range.start.space &&
                       instruction->key.address.offset <= range.end.offset) {
                    owned_instructions.push_back(
                        static_cast<std::size_t>(instruction - query_state_.instructions.begin()));
                    ++instruction;
                }
            }
        }
        for (std::size_t index = 0; index < query_state_.instructions.size(); ++index)
            query_state_.instruction_index_by_address.try_emplace(query_state_.instructions[index].key.address, index);
        if (!preserve_source_artifacts) {
            source_state_.repository.clear_artifacts();
            source_state_.materialized_function_ids.clear();
        }
        source_state_.repository.clear_generated_global_symbols();
        std::size_t next_function = 0;
        for (std::size_t instruction_index = 0; instruction_index < query_state_.instructions.size();
             ++instruction_index) {
            const auto& instruction = query_state_.instructions[instruction_index];
            while (next_function < query_state_.functions.size() &&
                   query_state_.functions[next_function].key.entry.offset <= instruction.key.address.offset) {
                query_state_.listing_rows.push_back(ListingRow{true, instruction_index, next_function});
                ++next_function;
            }
            query_state_.listing_rows.push_back(ListingRow{false, instruction_index, 0});
        }
        while (next_function < query_state_.functions.size()) {
            query_state_.listing_rows.push_back(ListingRow{true, query_state_.instructions.size(), next_function});
            ++next_function;
        }
        for (std::size_t symbol_index = 0; symbol_index < query_state_.symbols.size(); ++symbol_index) {
            const auto& symbol = query_state_.symbols[symbol_index];
            if (!symbol.address)
                continue;
            const auto covered = std::ranges::any_of(query_state_.instructions, [&](const auto& instruction) {
                const auto start = instruction.key.address.offset;
                const auto end = start + std::max<std::uint64_t>(instruction.length, 1U);
                return instruction.key.address.space == symbol.address->space && symbol.address->offset >= start &&
                       symbol.address->offset < end;
            });
            if (!covered)
                query_state_.listing_rows.push_back(
                    ListingRow{false, query_state_.instructions.size(), 0, true, symbol_index});
        }
        // The frontend scrolls by this logical stream, so every row must share one address order.
        // Headers remain immediately before their entry instruction at equal addresses.
        std::ranges::stable_sort(query_state_.listing_rows, [&](const auto& left, const auto& right) {
            const auto left_address =
                listing_row_address(left, query_state_.functions, query_state_.instructions, query_state_.symbols);
            const auto right_address =
                listing_row_address(right, query_state_.functions, query_state_.instructions, query_state_.symbols);
            if (left_address != right_address)
                return left_address < right_address;
            if (left.function_header != right.function_header)
                return left.function_header;
            return left.data_row < right.data_row;
        });
        query_state_.instruction_positions.assign(query_state_.instructions.size(), query_state_.listing_rows.size());
        for (std::size_t position = 0; position < query_state_.listing_rows.size(); ++position) {
            const auto& row = query_state_.listing_rows[position];
            if (!row.function_header && !row.data_row &&
                row.instruction_index < query_state_.instruction_positions.size())
                query_state_.instruction_positions[row.instruction_index] = position;
        }
        if (!query_state_.instructions.empty()) {
            query_state_.image_id = "image." + project_state_.descriptor.id;
            listing_state_.listing_version = query->current_revision().value;
        }
    }

    /// Evicts generated source for one function after a scoped edit changes its body or declaration.
    /// @param function_id Stable ID of the function whose source artifact must be regenerated.
    void invalidate_function_source_artifacts(std::string_view function_id) {
        source_state_.repository.invalidate_function(function_id);
        source_state_.materialized_function_ids.erase(std::string{function_id});
    }

    /// Evicts function artifacts whose canonical signatures or locals depend on a changed data type.
    /// @param changed_type_id Stable identity of the type whose declaration or layout has changed.
    void invalidate_function_source_artifacts_for_type(std::string_view changed_type_id) {
        telemetry::Span span{"source.type_dependents.invalidate", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        if (!project_state_.facade || changed_type_id.empty()) {
            span.result("no_project_or_type");
            return;
        }

        const auto types = project_state_.facade->query()->data_types();
        std::set<std::string> affected_types{std::string{changed_type_id}};
        bool expanded = true;
        while (expanded) {
            expanded = false;
            for (const auto& type : types) {
                if (affected_types.contains(type.id))
                    continue;
                const bool references_affected_type =
                    affected_types.contains(type.element_type) ||
                    std::ranges::any_of(type.fields, [&](const auto& field) {
                        return affected_types.contains(field.type_id);
                    }) ||
                    (type.function_signature &&
                     (affected_types.contains(type.function_signature->return_type) ||
                      std::ranges::any_of(type.function_signature->parameters, [&](const auto& parameter) {
                          return affected_types.contains(parameter.type_id);
                      })));
                if (references_affected_type)
                    expanded = affected_types.insert(type.id).second || expanded;
            }
        }

        /// Checks whether one type identity lies in the changed type's dependency closure.
        /// @param type_id Type identity referenced by a function signature or local variable.
        /// @return True when re-decompilation can observe the changed declaration or layout.
        const auto depends_on_changed_type = [&](std::string_view type_id) {
            return affected_types.contains(std::string{type_id});
        };
        std::size_t invalidated_count{};
        for (const auto& function : query_state_.functions) {
            const bool signature_depends =
                function.signature &&
                (depends_on_changed_type(function.signature->return_type.value()) ||
                 std::ranges::any_of(function.signature->parameters, [&](const auto& parameter) {
                     return depends_on_changed_type(parameter.type.value());
                 }));
            const bool local_depends = std::ranges::any_of(function.variables, [&](const auto& variable) {
                return depends_on_changed_type(variable.type.value());
            });
            if (!signature_depends && !local_depends)
                continue;
            invalidate_function_source_artifacts(function.key.entity.value());
            ++invalidated_count;
        }
        span.attribute("recode.source.type_dependents.invalidated_function_count",
                       static_cast<std::int64_t>(invalidated_count));
        span.result(invalidated_count == 0U ? "no_dependents" : "invalidated");
    }

    /// Writes the user-visible project descriptor after successful PE loading.
    void write_descriptor() {
        std::error_code error;
        std::filesystem::create_directories(std::filesystem::path(project_state_.descriptor.rootPath) / ".recode",
                                            error);
        if (error)
            throw RpcError{-32001, "Unable to create project metadata directory: " + error.message()};
        std::ofstream output(std::filesystem::path(project_state_.descriptor.rootPath) / ".recode" / "project.json",
                             std::ios::binary | std::ios::trunc);
        if (!output)
            throw RpcError{-32001, "Unable to write .recode/project.json"};
        JsonValue::Object descriptor_fields{
            {"id", project_state_.descriptor.id},
            {"name", project_state_.descriptor.name},
            {"rootPath", project_state_.descriptor.rootPath},
            {"binaryPath", project_state_.descriptor.binaryPath},
            {"architecture", project_state_.descriptor.architecture},
            {"compiler", project_state_.descriptor.compiler},
            {"analysisComplete", project_state_.analyzed},
        };
        // Persist the validated opt-in so a later folder activation recreates the same fixture profile.
        if (!project_state_.descriptor.fixtureProfile.empty())
            descriptor_fields.emplace("fixtureProfile", project_state_.descriptor.fixtureProfile);
        output << JsonValue{std::move(descriptor_fields)}.stringify();
    }

    /// Removes backend-owned generated files and records cleanup failures for the closing RPC.
    /// @param root_path Project-relative generated-source root to remove.
    void remove_generated_root(std::string_view root_path) noexcept {
        if (const auto failure = GeneratedSourceRepository::remove_generated_root(root_path))
            project_state_.cleanup_error = *failure;
    }

    /// Stops project source generation before releasing files and clears every project-scoped process-local value.
    /// @param state_lock Owned backend-state lock temporarily released while the worker drains; the request gate keeps
    /// concurrent RPC dispatch from observing the lifecycle transition.
    void close_project(std::unique_lock<std::mutex>& state_lock) noexcept {
        telemetry::Span span{"rpc.backend.project_close", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto previous_root = project_state_.descriptor.rootPath;
        ++source_state_.generation_epoch;
        source_state_.generation_pending = false;
        source_state_.generation_complete = false;
        source_state_.generation_worker_running = false;
        source_state_.generation_project_id.clear();
        source_state_.generation_errors.clear();
        source_state_.generation_completed_functions = 0U;
        source_state_.generation_total_functions = 0U;
        if (source_generation_worker_.joinable()) {
            span.attribute("recode.source.generation.worker_joined", true);
            source_generation_worker_.request_stop();
            const auto drain_started = std::chrono::steady_clock::now();
            try {
                // The worker may need the state lock to observe cancellation and release its retained project facade.
                // The request gate remains held, so no competing RPC can enter during this brief unlock.
                state_lock.unlock();
                source_generation_worker_.join();
                state_lock.lock();
            } catch (const std::exception& error) {
                if (!state_lock.owns_lock())
                    state_lock.lock();
                project_state_.cleanup_error =
                    "Unable to stop generated-source work before project cleanup: " + std::string{error.what()};
                span.attribute("recode.source.generation.drain_ms",
                               static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                             std::chrono::steady_clock::now() - drain_started)
                                                             .count()));
                span.fail(project_state_.cleanup_error);
                return;
            } catch (...) {
                if (!state_lock.owns_lock())
                    state_lock.lock();
                project_state_.cleanup_error = "Unable to stop generated-source work before project cleanup.";
                span.fail(project_state_.cleanup_error);
                return;
            }
            span.attribute("recode.source.generation.drain_ms",
                           static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                         std::chrono::steady_clock::now() - drain_started)
                                                         .count()));
        }
        hypothesis_snapshot_leases_->clear();
        clear_listing_breakpoints_from_debug_sessions();
        if (project_state_.facade)
            project_state_.facade->close();
        remove_generated_root(previous_root);
        project_state_.facade.reset();
        query_state_.functions.clear();
        query_state_.instructions.clear();
        query_state_.function_index_by_entry.clear();
        query_state_.instruction_index_by_address.clear();
        query_state_.function_instruction_indices.clear();
        query_state_.instruction_pcode_cache.clear();
        query_state_.instruction_pcode_cache_order.clear();
        query_state_.symbols.clear();
        query_state_.listing_rows.clear();
        query_state_.instruction_positions.clear();
        listing_state_.bookmarks.clear();
        listing_state_.breakpoints.clear();
        listing_state_.marker_sequence = 0;
        source_state_.repository.clear_artifacts();
        source_state_.materialized_function_ids.clear();
        source_state_.function_renames.clear();
        source_state_.variable_renames.clear();
        source_state_.global_renames.clear();
        source_state_.global_type_overrides.clear();
        source_state_.local_type_overrides.clear();
        source_state_.local_variable_type_bindings.clear();
        source_state_.local_type_signature_overrides.clear();
        source_state_.global_symbol_names.clear();
        source_state_.repository.clear_generated_global_symbols();
        source_state_.parameter_symbol_names.clear();
        source_state_.local_symbol_names.clear();
        source_state_.source_revision = 0;
        listing_state_.listing_version = 0;
        project_state_.descriptor = {};
        query_state_.preferred_image_base = 0;
        query_state_.image_id = "no-image";
        project_state_.analyzed = false;
        span.result("closed");
    }

    /// Validates one project descriptor, opens its binary, and initializes ordinary or explicitly selected fixture types.
    /// @param descriptor Untrusted JSON descriptor from project/create or workspace/initialize.
    /// @param state_lock Backend-state lock that protects the active-project transition and worker drain.
    /// @throws RpcError when a required field, optional fixture profile, binary, native open, load, or seed write fails.
    /// @post The descriptor and loaded image agree, and only an explicit profile may seed analyzer fixture types.
    void open_descriptor(JsonValue descriptor, std::unique_lock<std::mutex>& state_lock) {
        Descriptor next;
        next.id = required_string(descriptor, "id");
        next.name = required_string(descriptor, "name");
        next.rootPath = absolute_path(required_string(descriptor, "rootPath"), "rootPath");
        next.binaryPath = absolute_path(required_string(descriptor, "binaryPath"), "binaryPath");
        next.architecture = required_string(descriptor, "architecture");
        next.compiler = required_string(descriptor, "compiler");
        if (const auto* complete = descriptor.find("analysisComplete"); complete != nullptr) {
            if (!complete->is_boolean())
                throw RpcError{-32602, "analysisComplete must be boolean"};
            next.analysisComplete = complete->boolean();
        }
        // Reject unknown profiles instead of silently interpreting a typo as a request for ordinary-project behavior.
        if (const auto* fixture = descriptor.find("fixtureProfile"); fixture != nullptr) {
            if (!fixture->is_string() || fixture->string() != "test-analyzers-integration")
                throw RpcError{-32602, "fixtureProfile must be 'test-analyzers-integration' when provided."};
            next.fixtureProfile = fixture->string();
        }
        if (!std::filesystem::is_regular_file(next.binaryPath))
            throw RpcError{-32001, "Binary does not exist: " + next.binaryPath};
        close_project(state_lock);
        if (!project_state_.cleanup_error.empty()) {
            const auto failure = std::exchange(project_state_.cleanup_error, {});
            throw RpcError{-32001, failure};
        }
        project_state_.descriptor = next;
        core::BinaryArtifact artifact;
        artifact.id = core::ArtifactId{project_state_.descriptor.id + ".binary"};
        artifact.display_name = project_state_.descriptor.name;
        artifact.format = "PE";
        artifact.locator = project_state_.descriptor.binaryPath;
        artifact.byte_size = std::filesystem::file_size(project_state_.descriptor.binaryPath);
        artifact.architecture_hint = project_state_.descriptor.architecture;
        artifact.primary = true;
        project::ProjectConfig config;
        config.id = core::ProjectId{project_state_.descriptor.id};
        config.directory = std::filesystem::path(project_state_.descriptor.rootPath) / ".recode" / "runtime";
        config.primary_artifact = std::move(artifact);
        config.load_options.strict = true;
        config.load_options.parse_directories = true;
        config.promote_legacy_analysis = true;
        // Fresh user projects wait for Analyze; persisted ready projects and explicit test fixtures keep their
        // established load-triggered delta behavior for runtime integration coverage.
        config.automatic_analysis_enabled = project_state_.descriptor.analysisComplete ||
                                            !project_state_.descriptor.fixtureProfile.empty();
        auto opened = api::ProjectFacade::open(runtime_, std::move(config));
        if (!opened)
            throw RpcError{-32001, "Unable to open native project: " + opened.error().message};
        project_state_.facade = std::move(*opened);
        const auto loaded = project_state_.facade->load();
        if (!loaded) {
            project_state_.facade->close();
            project_state_.facade.reset();
            throw RpcError{-32001, "Unable to load PE image: " + loaded.error().message};
        }
        query_state_.preferred_image_base = loaded->preferred_image_base;
        project_state_.analyzed = false;
        ensure_builtin_type_projection();
        if (!project_state_.descriptor.fixtureProfile.empty()) {
            // Only the validated descriptor opt-in enables fixture data; executable names never select test behavior.
            telemetry::Span fixture_span{"rpc.project.fixture_seed", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "project"};
            fixture_span.attribute("recode.project.fixture_profile", project_state_.descriptor.fixtureProfile);
            const auto seeded = test_fixture::seed_analyzer_integration_fixture(*project_state_.facade);
            if (!seeded) {
                fixture_span.attribute("rpc.error.code", std::int64_t{-32001});
                fixture_span.attribute("recode.error.category", "fixture_seed_failed");
                fixture_span.fail("Explicit project fixture initialization failed");
                telemetry::log(telemetry::Severity::error, "project", "Project fixture initialization failed",
                               std::array{telemetry::Field{"recode.project.fixture_profile",
                                                           project_state_.descriptor.fixtureProfile},
                                          telemetry::Field{"rpc.error.code", std::int64_t{-32001}},
                                          telemetry::Field{"recode.error.category",
                                                           std::string{"fixture_seed_failed"}}});
                throw RpcError{-32001, seeded.error()};
            }
            fixture_span.result("seeded");
            telemetry::log(telemetry::Severity::info, "project", "Explicit project fixture initialized",
                           std::array{telemetry::Field{"recode.project.fixture_profile",
                                                       project_state_.descriptor.fixtureProfile}});
        }
        refresh_model();
        write_descriptor();
        if (project_state_.descriptor.analysisComplete)
            run_native_analysis();
    }

    /// Seeds only native primitive aliases for ordinary projects and migrates their generated header membership.
    /// Fixture-owned Player and analyzer-integration types are applied only through the explicit fixture profile.
    /// @throws RpcError when a primitive descriptor or its generated-header binding cannot be persisted.
    /// @post Existing primitive edits and header order are preserved; no fixture-only type is introduced here.
    void ensure_builtin_type_projection() {
        // Workspace initialization can reach this helper before a native project has opened.
        if (!project_state_.facade)
            return;
        const auto existing_types = project_state_.facade->query()->data_types();
        std::vector<core::DataTypeDescriptor> primitives;
        /// Constructs one primitive descriptor under the canonical primitives header.
        /// @param id Stable identity used by project events and type mutations.
        /// @param name C++ spelling rendered in generated declarations.
        /// @param kind Primitive classification, including unknown-width and void aliases.
        /// @param size Storage width in bytes; zero is reserved for the void alias.
        /// @return A detached descriptor with canonical alignment and file ownership.
        const auto make_primitive = [](std::string id, std::string name, core::DataTypeKind kind,
                                       std::uint32_t size) {
            core::DataTypeDescriptor type;
            type.id = std::move(id);
            type.name = std::move(name);
            type.kind = kind;
            type.size = size;
            type.alignment = size == 0 ? 1 : std::min<std::uint32_t>(size, 8);
            type.file_id = "type-file.primitives";
            return type;
        };
        /// Appends a fixed-width integer alias and derives its signedness from the semantic kind.
        /// @param id Stable identity used by project events and type mutations.
        /// @param name C++ spelling rendered in generated declarations.
        /// @param kind Signed or unsigned integer classification.
        /// @param size Storage width in bytes.
        /// @return Nothing; adds the completed alias to the local primitive batch.
        const auto add_integer = [&](std::string id, std::string name, core::DataTypeKind kind, std::uint32_t size) {
            auto type = make_primitive(std::move(id), std::move(name), kind, size);
            type.signed_value = kind == core::DataTypeKind::signed_integer;
            primitives.push_back(std::move(type));
        };
        add_integer("type.int1", "int1", core::DataTypeKind::signed_integer, 1);
        add_integer("type.uint1", "uint1", core::DataTypeKind::unsigned_integer, 1);
        add_integer("type.int2", "int2", core::DataTypeKind::signed_integer, 2);
        add_integer("type.uint2", "uint2", core::DataTypeKind::unsigned_integer, 2);
        add_integer("type.int4", "int4", core::DataTypeKind::signed_integer, 4);
        add_integer("type.uint4", "uint4", core::DataTypeKind::unsigned_integer, 4);
        add_integer("type.int8", "int8", core::DataTypeKind::signed_integer, 8);
        add_integer("type.uint8", "uint8", core::DataTypeKind::unsigned_integer, 8);
        primitives.push_back(make_primitive("type.uint32", "uint32_t", core::DataTypeKind::unsigned_integer, 4));
        primitives.push_back(make_primitive("type.uint64", "uint64_t", core::DataTypeKind::unsigned_integer, 8));
        /// Adds a width-preserving placeholder for native values whose signedness is unknown.
        /// @param name Canonical decompiler alias spelling, such as `undefined4`.
        /// @param size Storage width in bytes retained by generated declarations.
        /// @return Nothing; adds an unknown-kind alias to the local primitive batch.
        const auto add_unknown_width = [&](std::string_view name, std::uint32_t size) {
            primitives.push_back(make_primitive("type." + std::string{name}, std::string{name},
                                                 core::DataTypeKind::unknown, size));
        };
        add_unknown_width("undefined", 1);
        add_unknown_width("undefined1", 1);
        add_unknown_width("undefined2", 2);
        add_unknown_width("undefined4", 4);
        add_unknown_width("undefined8", 8);
        primitives.push_back(make_primitive("type.void", "void_t", core::DataTypeKind::void_type, 0));

        for (const auto& type : primitives) {
            // Preserve project-owned primitive edits and only migrate IDs that are absent from the stored project.
            if (std::ranges::any_of(existing_types, [&](const auto& existing) { return existing.id == type.id; }))
                continue;
            const auto result = project_state_.facade->upsert_data_type(type);
            // A partial migration would leave generated declarations inconsistent with project metadata.
            if (!result)
                throw RpcError{-32001, "Unable to seed native primitive type: " + result.error().message};
        }

        auto type_files = project_state_.facade->query()->data_type_files();
        auto primitive_file =
            std::ranges::find_if(type_files, [](const auto& file) { return file.id == "type-file.primitives"; });
        const bool create_binding = primitive_file == type_files.end();
        core::DataTypeFileBinding binding =
            create_binding ? core::DataTypeFileBinding{"type-file.primitives", "types/primitives.h", {}, true}
                           : *primitive_file;
        const auto migrated_types = project_state_.facade->query()->data_types();
        // Existing files keep their order; newly initialized primitive aliases are appended once.
        for (const auto& type : migrated_types) {
            if (type.file_id == binding.id &&
                std::ranges::find(binding.type_ids, type.id) == binding.type_ids.end())
                binding.type_ids.push_back(type.id);
        }
        if (create_binding || binding.type_ids != primitive_file->type_ids) {
            const auto result = project_state_.facade->upsert_data_type_file(std::move(binding));
            if (!result)
                throw RpcError{-32001, "Unable to initialize native primitive type file: " + result.error().message};
        }
    }

    /// Builds the narrow lifecycle adapter used by project and workspace endpoints.
    /// The caller holds the request gate and state lock for every callback invocation.
    /// @param state_lock Backend-state lock passed to callbacks that drain workers during a transition.
    [[nodiscard]] ProjectRpcContext project_rpc_context(std::unique_lock<std::mutex>& state_lock) {
        auto* state_lock_ptr = &state_lock;
        return ProjectRpcContext{
            .project_open = static_cast<bool>(project_state_.facade),
            .current_project =
                [this] {
                    const auto& descriptor = project_state_.descriptor;
                    return ProjectStatusSnapshot{static_cast<bool>(project_state_.facade),
                                                 project_state_.analyzed,
                                                 descriptor.id,
                                                 descriptor.name,
                                                 descriptor.rootPath,
                                                 descriptor.binaryPath,
                                                 descriptor.architecture,
                                                 descriptor.compiler};
                },
            .current_workspace =
                [this] {
                    JsonValue::Array functions;
                    for (const auto& function : query_state_.functions)
                        functions.push_back(function_summary(function));
                    return WorkspaceSnapshot{
                        .project =
                            ProjectStatusSnapshot{
                                static_cast<bool>(project_state_.facade), project_state_.analyzed,
                                project_state_.descriptor.id, project_state_.descriptor.name,
                                project_state_.descriptor.rootPath, project_state_.descriptor.binaryPath,
                                project_state_.descriptor.architecture, project_state_.descriptor.compiler},
                        .image_id = query_state_.image_id,
                        .image_name = project_state_.descriptor.name,
                        .architecture = project_state_.descriptor.architecture,
                        .image_base = first_address(),
                        .preferred_image_base = address_string(query_state_.preferred_image_base),
                        .image_end = last_address(),
                        .functions = std::move(functions),
                    };
                },
            .open_project = [this, state_lock_ptr](const JsonValue& descriptor) {
                open_descriptor(descriptor, *state_lock_ptr);
            },
            .close_project = [this, state_lock_ptr] { close_project(*state_lock_ptr); },
            .take_cleanup_error = [this] { return std::exchange(project_state_.cleanup_error, {}); },
            .source_tree = [this] { return source_tree(); },
            .source_tree_background = [this] { return source_tree(true); },
        };
    }

    /// Runs the established full profile for a project reopened as analyzed.
    void run_native_analysis() {
        run_native_analysis_impl(std::nullopt, true);
    }

    /// Runs the user-selected native analyzer profile after any load-triggered delta releases the single-run slot.
    /// @param options Options that configure how this operation runs.
    /// @param progress_handler Observer for selected-profile analyzer and project-publication milestones.
    /// @throws RpcError when the automatic delta does not release the run slot within 30 seconds or the selected
    /// analyzer profile fails.
    void run_native_analysis(legacy::AnalysisOptions options,
                             legacy::AnalysisProgressHandler progress_handler = {}) {
        // Project open schedules a native-only delta before the user's explicit analyzer selection can arrive.
        run_native_analysis_impl(std::move(options), true, std::move(progress_handler));
    }

    /// Waits for a queued automatic delta when requested, and retries one stale revision without changing the profile.
    /// @param options Options that configure how this operation runs.
    /// @param wait_for_automatic_delta Whether a load-triggered native delta may finish before this selected profile.
    /// @param progress_handler Observer forwarded to a manual selected-profile analysis run.
    /// @throws RpcError when analysis fails, or when an automatic delta does not release the run slot within 30 seconds.
    void run_native_analysis_impl(std::optional<legacy::AnalysisOptions> options, bool wait_for_automatic_delta,
                                  legacy::AnalysisProgressHandler progress_handler = {}) {
        if (!project_state_.facade)
            throw RpcError{-32001, "No project is open"};
        telemetry::Span span{"rpc.backend.native_analysis", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        const auto active_delta_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{30};
        std::size_t attempt_count{};
        bool stale_revision_retry_used{};
        bool automatic_delta_wait_logged{};
        for (;;) {
            ++attempt_count;
            auto analyzed = options ? project_state_.facade->analyze(*options, progress_handler)
                                    : project_state_.facade->analyze();
            if (analyzed)
                break;

            const auto& failure = analyzed.error().message;
            if (wait_for_automatic_delta && failure.find("Another project analysis run is still active") !=
                                                std::string::npos) {
                if (!automatic_delta_wait_logged) {
                    // Loading can enqueue a native hypothesis delta before the persisted ready-mode profile starts.
                    telemetry::log(telemetry::Severity::debug, "analysis",
                                   "Waiting for load-triggered native analysis before the ready-mode profile",
                                   std::array{telemetry::Field{"recode.analysis.retry_reason",
                                                               std::string{"automatic_delta_active"}}});
                    automatic_delta_wait_logged = true;
                }
                if (std::chrono::steady_clock::now() >= active_delta_deadline) {
                    span.attribute("recode.analysis.attempt_count", static_cast<std::int64_t>(attempt_count));
                    span.result("automatic_delta_timeout");
                    throw RpcError{-32001, "Native analysis timed out waiting for load-triggered analysis: " + failure};
                }
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
                continue;
            }
            if (!stale_revision_retry_used && failure.find("revision changed") != std::string::npos) {
                stale_revision_retry_used = true;
                continue;
            }
            span.attribute("recode.analysis.attempt_count", static_cast<std::int64_t>(attempt_count));
            span.fail("Native analysis failed");
            throw RpcError{-32001, "Native analysis failed: " + failure};
        }
        span.attribute("recode.analysis.attempt_count", static_cast<std::int64_t>(attempt_count));
        span.result(automatic_delta_wait_logged ? "completed_after_automatic_delta" : "completed");
        project_state_.analyzed = true;
        refresh_model();
        write_descriptor();
    }

    /// Executes selected native analyzers, then schedules function-source publication for the accepted result.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return Completed analysis lifecycle events after function-source publication has been queued.
    /// @throws RpcError when analyzer selection, native analysis, or initial source publication fails.
    [[nodiscard]] JsonValue analysis_start(const JsonValue& params) {
        return AnalysisRpcService::start(
            params, static_cast<bool>(project_state_.facade), listing_state_.listing_version,
            [this](legacy::AnalysisOptions options, legacy::AnalysisProgressHandler progress_handler) {
                run_native_analysis(std::move(options), progress_handler);
                if (progress_handler)
                    progress_handler(legacy::AnalysisProgressSnapshot{
                        .phase = legacy::AnalysisProgressPhase::finalizing,
                        .stage = "publishing_generated_source",
                        .message = "Scheduling generated function source for the completed analysis",
                    });
                // Analysis acceptance unlocks lifted function files; opening a project alone must leave them deferred.
                static_cast<void>(source_tree(true));
            },
            [this](JsonValue progress) {
                if (analysis_progress_publisher_)
                    analysis_progress_publisher_(std::move(progress));
            });
    }
    /// Finds a function by its stable projected ID.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] const core::FunctionSnapshot& find_function(std::string_view id) const {
        const auto iterator = std::ranges::find(query_state_.functions, id,
                                                [](const auto& function) { return function.key.entity.value(); });
        if (iterator == query_state_.functions.end())
            throw RpcError{-32602, "Unknown function: " + std::string(id)};
        return *iterator;
    }

    /// Builds the function endpoint collaborator with canonical snapshots and narrow mutation callbacks.
    [[nodiscard]] FunctionRpcService function_rpc_service() {
        return FunctionRpcService{FunctionRpcContext{
            .functions = query_state_.functions,
            .instructions = query_state_.instructions,
            .instruction_index_by_address = query_state_.instruction_index_by_address,
            .image_id = query_state_.image_id,
            .listing_version = listing_state_.listing_version,
            .facade = project_state_.facade,
            .find_function = [this](std::string_view id) -> const core::FunctionSnapshot& { return find_function(id); },
            .function_summary = [this](const core::FunctionSnapshot& function) { return function_summary(function); },
            .function_metadata = [this](const core::FunctionSnapshot& function) { return function_metadata(function); },
            .instruction_dto = [this](const core::Instruction& instruction) { return instruction_dto(instruction); },
            .low_pcode_operations = [this](const core::Instruction& instruction) {
                // Stored low P-Code is authoritative; decoding only fills older snapshots that retained bytes alone.
                if (!instruction.pcode.operations.empty())
                    return instruction.pcode.operations;
                if (!project_state_.facade || instruction.bytes.empty())
                    return std::vector<core::PcodeOp>{};
                const core::contracts::DecodeRequest request{instruction.key.address, instruction.bytes,
                                                             instruction_processor_context()};
                const auto decoded = project_state_.facade->decode_instruction(request);
                if (!decoded) {
                    // Keep one undecodable instruction local to its report while leaving a bounded diagnostic trace.
                    telemetry::log(telemetry::Severity::warning, "analysis",
                                   "Function report instruction has no decodable low P-Code",
                                   std::array{telemetry::Field{"recode.error.code",
                                                               std::string{"instruction_decode_failed"}}});
                    return std::vector<core::PcodeOp>{};
                }
                return decoded->pcode;
            },
            .parse_address = [](std::string_view address) { return parse_address(address); },
            .address_string = [](const core::Address& address) { return address_string(address); },
            .project_id = project_state_.descriptor.id,
            .variable_renames = source_state_.variable_renames,
            .parameter_symbol_names = source_state_.parameter_symbol_names,
            .source_revision = source_state_.source_revision,
            .generated_source =
                [this](const core::FunctionSnapshot& function, bool& cache_hit) {
                    return generated_function_artifact(function, nullptr, &cache_hit).source;
                },
            .source_version = [this] { return source_version(); },
            .high_pcode_artifact = [this](const core::FunctionSnapshot& function) -> const GeneratedFunctionArtifact& {
                return generated_function_artifact(function);
            },
            .recover_signature =
                [this](const core::FunctionSnapshot& function, std::string_view source) {
                    return function_signature_for_source(function, source);
                },
            .refresh_model = [this](bool preserve_source_artifacts) { refresh_model(preserve_source_artifacts); },
            .invalidate_function_source_artifacts =
                [this](std::string_view function_id) { invalidate_function_source_artifacts(function_id); },
            .type_mutation_result =
                [this](std::string id, std::uint64_t revision, std::string affected_type_id) {
                    return type_mutation_result(std::move(id), revision, std::move(affected_type_id));
                },
            .hypothesis_snapshot_leases = hypothesis_snapshot_leases_}};
    }

    /// Converts a native instruction to an instruction DTO with an owner.
    /// @param instruction Decoded instruction to encode, inspect, or add to the function snapshot.
    [[nodiscard]] JsonValue instruction_dto(const core::Instruction& instruction) const {
        const auto* owner = static_cast<const core::FunctionSnapshot*>(nullptr);
        for (const auto& function : query_state_.functions)
            if (function.body.contains(instruction.key.address)) {
                owner = &function;
                break;
            }
        return instruction_value(instruction, owner);
    }

    /// Builds search endpoints from canonical query values and narrow source, marker, and debugger callbacks.
    [[nodiscard]] SearchRpcService search_rpc_service() {
        return SearchRpcService{SearchRpcContext{
            .query = project_state_.facade ? project_state_.facade->query() : nullptr,
            .functions = query_state_.functions,
            .image_id = query_state_.image_id,
            .project_root = project_state_.descriptor.rootPath,
            .bookmarks = listing_state_.bookmarks,
            .breakpoints = listing_state_.breakpoints,
            .find_function = [this](std::string_view id) -> const core::FunctionSnapshot& { return find_function(id); },
            .address_string = [](const core::Address& address) { return address_string(address); },
            .type_name = [this](std::string_view id) { return type_name_for_id(id); },
            .generated_global_symbols = [this]() -> const std::map<std::string, GeneratedGlobalSymbol>& {
                // Rebuild the lightweight map from already-created artifacts so symbol lookup never triggers decompilation.
                if (source_state_.repository.generated_global_symbols().empty())
                    source_state_.repository.set_generated_global_symbols(collect_generated_global_symbols(true));
                return source_state_.repository.generated_global_symbols();
            },
            .source_map =
                [this](std::string_view path) { return source_map(object({{"documentPath", std::string{path}}})); },
            .generated_function_artifact = [this](const core::FunctionSnapshot& function)
                -> const GeneratedFunctionArtifact& { return generated_function_artifact(function); },
            .generated_function_source_map =
                [this](const core::FunctionSnapshot& function, std::string_view path) {
                    return generated_function_source_map(function, path);
                },
            .is_generated_global_symbol =
                [this](std::string_view id) {
                    if (source_state_.repository.generated_global_symbols().empty())
                        source_state_.repository.set_generated_global_symbols(collect_generated_global_symbols(true));
                    const std::string symbol_id{id};
                    return source_state_.global_symbol_names.contains(symbol_id) ||
                           source_state_.repository.generated_global_symbols().contains(symbol_id);
                },
            .live_sessions = [this] { return debug_sessions_.handle("debug/sessions", object({})); },
            .live_watchpoints =
                [this](std::string_view session_id) {
                    return debug_sessions_.handle("debug/session/watchpoints",
                                                  object({{"sessionId", std::string{session_id}}}));
                },
            .remove_watchpoint =
                [this](std::string_view session_id, std::uint64_t watchpoint_id) {
                    static_cast<void>(
                        debug_sessions_.handle("debug/session/watchpoint/remove",
                                               object({{"sessionId", std::string{session_id}},
                                                       {"watchpointId", static_cast<std::int64_t>(watchpoint_id)}})));
                },
            .synchronize_listing_address = [this](std::string_view address,
                                                  bool enabled) { synchronize_listing_address(address, enabled); }}};
    }

    /// Builds listing endpoints from canonical snapshots, process-local state, and bounded callbacks.
    [[nodiscard]] ListingRpcService listing_rpc_service() {
        return ListingRpcService{ListingRpcContext{
            query_state_.functions, query_state_.instructions, query_state_.symbols, query_state_.listing_rows,
            query_state_.instruction_positions, query_state_.instruction_index_by_address,
            query_state_.image_id, listing_state_.listing_version,
            listing_state_.bookmarks, listing_state_.breakpoints, listing_state_.settings,
            listing_state_.marker_sequence, listing_state_.service_timestamp,
            [this](const JsonValue& params) { validate_image(params); },
            [](std::string_view value) { return parse_address(value); },
            [](const core::Address& value) { return address_string(value); },
            [this](const core::FunctionSnapshot& function) { return listing_function(function); },
            [this](const core::Instruction& instruction, const core::FunctionSnapshot* owner) {
                return instruction_value(instruction, owner);
            },
            [this](std::string_view address, bool enabled, std::optional<std::string_view> session, bool one_shot) {
                synchronize_listing_address(address, enabled, session, one_shot);
            }}};
    }

    /// Identifies the loaded module that belongs to the analyzed PE for one explicitly selected debugger session.
    /// @param session_id Stable debugger-session identity supplied with the runtime listing request.
    /// @return Module metadata whose base and size bound every runtime address used by this listing page.
    /// @throws RpcError When the session is not stopped or does not contain the analyzed executable.
    [[nodiscard]] JsonValue debug_image_module(std::string_view session_id) {
        if (project_state_.descriptor.binaryPath.empty() || query_state_.preferred_image_base == 0U)
            throw RpcError{-32002, "The analyzed image has no runtime address mapping."};

        const auto session_state = debug_sessions_.handle(
            "debug/session/state", object({{"sessionId", std::string{session_id}}}));
        const auto& session = session_state.at("session");
        const auto kind = session.at("kind").string();
        if ((kind != "live" && kind != "trace") || session.at("state").string() != "stopped")
            throw RpcError{-32002, "Runtime listing overlays require a stopped live or trace session."};
        const auto modules = debug_sessions_.handle(
            "debug/session/modules", object({{"sessionId", std::string{session_id}}}));
        /// Canonicalizes Windows and DbgEng path spellings before checking module ownership.
        const auto normalized_path = [this](std::string_view value) {
            auto path = std::filesystem::path{value}.lexically_normal().generic_string();
            std::ranges::replace(path, '\\', '/');
            return lower(std::move(path));
        };
        const auto expected_path = normalized_path(project_state_.descriptor.binaryPath);
        const std::filesystem::path project_path{project_state_.descriptor.binaryPath};
        const auto expected_filename = lower(project_path.filename().generic_string());
        const auto expected_module_name = lower(project_path.stem().generic_string());
        const JsonValue* matching_module = nullptr;
        for (const auto& module : modules.array()) {
            if (const auto* path = module.find("path"); path != nullptr && path->is_string() &&
                normalized_path(path->string()) == expected_path) {
                matching_module = &module;
                break;
            }
        }

        if (matching_module == nullptr) {
            // Some providers report only a module basename; qualify it against the selected session's process image.
            const auto* process_state = session_state.find("process");
            const auto* process_image = process_state == nullptr ? nullptr : process_state->find("image");
            if (process_image != nullptr && process_image->is_string()) {
                if (normalized_path(process_image->string()) == expected_path) {
                    for (const auto& module : modules.array()) {
                        const std::filesystem::path module_path{module.at("path").string()};
                        if (module_path.has_parent_path() ||
                            lower(module_path.filename().generic_string()) != expected_filename ||
                            lower(module.at("name").string()) != expected_module_name)
                            continue;
                        matching_module = &module;
                        break;
                    }
                }
            }
        }

        if (matching_module == nullptr)
            throw RpcError{-32002, "The selected debugger session does not contain the analyzed executable."};
        const auto size = matching_module->at("size").integer();
        if (size <= 0)
            throw RpcError{-32002, "The analyzed executable has no valid mapped runtime size."};
        const auto base = parse_address(matching_module->at("base").string());
        const auto unsigned_size = static_cast<std::uint64_t>(size);
        if (unsigned_size - 1U > std::numeric_limits<std::uint64_t>::max() - base.offset)
            throw RpcError{-32002, "The analyzed executable runtime range overflows the address space."};
        return *matching_module;
    }

    /// Decodes a debugger memory response without assuming that a partial transfer contains the full request.
    /// @param encoded Hexadecimal byte sequence returned by the selected debugger session.
    /// @return Exact transferred bytes in address order.
    /// @throws RpcError When the debugger response is malformed.
    [[nodiscard]] static std::vector<std::uint8_t> parse_runtime_bytes(std::string_view encoded) {
        // The debugger RPC contract prefixes every hexadecimal memory buffer with `0x`; accept it before scanning digits.
        if (encoded.starts_with("0x") || encoded.starts_with("0X"))
            encoded.remove_prefix(2U);
        std::vector<std::uint8_t> result;
        result.reserve(encoded.size() / 2U);
        int high_nibble = -1;
        for (const auto character : encoded) {
            if (std::isspace(static_cast<unsigned char>(character)) != 0)
                continue;
            /// Converts one accepted hexadecimal digit while rejecting every other non-whitespace byte.
            const auto nibble = [](char value) -> int {
                if (value >= '0' && value <= '9')
                    return value - '0';
                if (value >= 'a' && value <= 'f')
                    return value - 'a' + 10;
                if (value >= 'A' && value <= 'F')
                    return value - 'A' + 10;
                return -1;
            }(character);
            if (nibble < 0)
                throw RpcError{-32001, "Debugger memory response contained malformed hexadecimal bytes."};
            if (high_nibble < 0) {
                high_nibble = nibble;
            } else {
                result.push_back(static_cast<std::uint8_t>((high_nibble << 4) | nibble));
                high_nibble = -1;
            }
        }
        if (high_nibble >= 0)
            throw RpcError{-32001, "Debugger memory response contained an incomplete byte."};
        return result;
    }

    /// Formats one runtime data value from its canonical type descriptor and current target bytes.
    /// @param type_id Canonical type identity attached to the listing value.
    /// @param type_kind Listing category used when a symbol has no stored type descriptor.
    /// @param bytes Exact bytes read from the selected target session.
    /// @return A bounded scalar spelling, an aggregate-empty value, or hexadecimal bytes when type facts are absent.
    [[nodiscard]] std::string runtime_data_value(std::string_view type_id, std::string_view type_kind,
                                                std::span<const std::uint8_t> bytes) const {
        if (bytes.empty())
            return {};
        if (type_kind == "string") {
            std::string result{"\""};
            for (const auto byte : bytes) {
                if (byte == 0U)
                    break;
                // Escape delimiters and non-printable bytes so runtime strings stay a single readable listing value.
                if (byte == static_cast<std::uint8_t>('"') || byte == static_cast<std::uint8_t>('\\')) {
                    result.push_back('\\');
                    result.push_back(static_cast<char>(byte));
                } else if (byte >= 0x20U && byte <= 0x7eU) {
                    result.push_back(static_cast<char>(byte));
                } else {
                    result += std::format("\\x{:02x}", byte);
                }
                if (result.size() >= 512U) {
                    result += "...";
                    break;
                }
            }
            result.push_back('"');
            return result;
        }
        // Runtime scalar bytes use target little-endian order, matching PE and Windows process memory.
        const auto raw_hex = [&] {
            if (bytes.size() > sizeof(std::uint64_t))
                return std::string{"0x"} + bytes_string(bytes);
            std::uint64_t value{};
            for (std::size_t index = 0; index < bytes.size(); ++index)
                value |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
            return std::format("0x{:x}", value);
        };
        // Scalar formatting is deliberately limited to eight bytes; larger values remain a hexadecimal byte string.
        const auto raw_integer = [&]() -> std::optional<std::uint64_t> {
            if (bytes.empty() || bytes.size() > sizeof(std::uint64_t))
                return std::nullopt;
            std::uint64_t value{};
            for (std::size_t index = 0; index < bytes.size(); ++index)
                value |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
            return value;
        };

        auto type = project_state_.facade && !type_id.empty()
                        ? project_state_.facade->query()->data_type(type_id)
                        : std::optional<core::DataTypeDescriptor>{};
        std::set<std::string> visited_types;
        // Typedef chains are presentation aliases; the terminal descriptor carries the storage interpretation.
        while (type && type->kind == core::DataTypeKind::typedef_type &&
               !type->element_type.empty() && visited_types.insert(type->id).second)
            type = project_state_.facade->query()->data_type(type->element_type);

        const auto numeric = raw_integer();
        if (type && type->kind == core::DataTypeKind::structure)
            return {};
        if (type && type->kind == core::DataTypeKind::union_type)
            return {};
        if (type && type->kind == core::DataTypeKind::boolean && numeric)
            return *numeric == 0U ? "false" : "true";
        if (type && type->kind == core::DataTypeKind::floating_point && numeric && bytes.size() == 4U)
            return std::format("{:.6g}", std::bit_cast<float>(static_cast<std::uint32_t>(*numeric)));
        if (type && type->kind == core::DataTypeKind::floating_point && numeric && bytes.size() == 8U)
            return std::format("{:.6g}", std::bit_cast<double>(*numeric));
        if (type && type->kind == core::DataTypeKind::pointer && numeric)
            return address_string(core::Address{core::AddressSpaceId{"ram"}, *numeric});
        if (type && type->kind == core::DataTypeKind::enumeration && numeric) {
            // Sign-extend only widths below 64 bits; an enum's declared signedness controls its wire value.
            const auto value = type->signed_value && bytes.size() < sizeof(std::uint64_t) &&
                                       (bytes.back() & 0x80U) != 0U
                                   ? static_cast<std::int64_t>(*numeric | (~std::uint64_t{} << (bytes.size() * 8U)))
                                   : static_cast<std::int64_t>(*numeric);
            const auto member = std::ranges::find(type->enum_values, value, &core::DataTypeEnumValue::value);
            if (member != type->enum_values.end())
                return member->name;
            return std::to_string(value);
        }
        if (type && type->kind == core::DataTypeKind::signed_integer && numeric) {
            // Extend the target's most significant stored bit to preserve negative signed globals.
            const auto value = bytes.size() < sizeof(std::uint64_t) && (bytes.back() & 0x80U) != 0U
                                   ? static_cast<std::int64_t>(*numeric | (~std::uint64_t{} << (bytes.size() * 8U)))
                                   : static_cast<std::int64_t>(*numeric);
            return std::to_string(value);
        }
        if (type && type->kind == core::DataTypeKind::unsigned_integer && numeric)
            return std::to_string(*numeric);
        if (!type && type_kind == "pointer" && numeric && (bytes.size() == 4U || bytes.size() == 8U))
            return address_string(core::Address{core::AddressSpaceId{"ram"}, *numeric});
        return raw_hex();
    }

    /// Maps a canonical project data type to the listing's coarser display category.
    /// @param kind Canonical data-type kind assigned by analysis or a user type edit.
    /// @return Listing category used by the existing data-row renderer.
    [[nodiscard]] static std::string listing_data_type_kind(core::DataTypeKind kind) {
        switch (kind) {
            case core::DataTypeKind::pointer:
                return "pointer";
            case core::DataTypeKind::array:
                return "array";
            case core::DataTypeKind::structure:
            case core::DataTypeKind::union_type:
                return "struct";
            case core::DataTypeKind::enumeration:
                return "enum";
            case core::DataTypeKind::typedef_type:
                return "typedef";
            case core::DataTypeKind::void_type:
            case core::DataTypeKind::boolean:
            case core::DataTypeKind::signed_integer:
            case core::DataTypeKind::unsigned_integer:
            case core::DataTypeKind::floating_point:
            case core::DataTypeKind::function_definition:
            case core::DataTypeKind::unknown:
                return "primitive";
        }
        return "primitive";
    }

    /// Builds stable child rows for a typed aggregate without materializing generated source.
    /// @param type_id Canonical type identity assigned to the global object.
    /// @param depth Current aggregate nesting depth, capped to protect malformed cyclic type graphs.
    /// @return Direct structure or union fields with recursively represented aggregate children.
    [[nodiscard]] JsonValue::Array listing_data_fields(std::string_view type_id, std::size_t depth = 0U) const {
        JsonValue::Array fields;
        // A malformed or recursive descriptor must not let a viewport request expand an unbounded type graph.
        if (depth >= 8U || !project_state_.facade)
            return fields;
        const auto type = project_state_.facade->query()->data_type(type_id);
        if (!type || (type->kind != core::DataTypeKind::structure && type->kind != core::DataTypeKind::union_type))
            return fields;
        fields.reserve(type->fields.size());
        for (const auto& field : type->fields) {
            auto children = listing_data_fields(field.type_id, depth + 1U);
            fields.push_back(object({{"id", field.id},
                                     {"name", field.name},
                                     {"typeId", field.type_id},
                                     {"typeName", type_name_for_id(field.type_id)},
                                     {"offset", static_cast<std::int64_t>(field.offset)},
                                     {"bytes", ""},
                                     {"value", ""},
                                     {"children", JsonValue{std::move(children)}}}));
        }
        return fields;
    }

    /// Rebuilds child values from their parent runtime byte slice while retaining stable field identities.
    /// @param children Nested listing fields to update in place.
    /// @param parent_bytes Runtime bytes for the containing aggregate.
    void update_runtime_data_fields(JsonValue::Array& children,
                                    std::span<const std::uint8_t> parent_bytes) const {
        for (auto& child : children) {
            const auto offset_value = child.at("offset").integer();
            if (offset_value < 0 || static_cast<std::uint64_t>(offset_value) >= parent_bytes.size())
                continue;
            const auto offset = static_cast<std::size_t>(offset_value);
            std::size_t declared_size{};
            if (project_state_.facade) {
                const auto& type_id = child.at("typeId").string();
                const auto type = project_state_.facade->query()->data_type(type_id);
                if (type)
                    declared_size = type->size;
            }
            if (declared_size == 0U) {
                // Legacy fields may lack resolvable types; their existing serialized byte text still bounds the read.
                const auto& previous_bytes = child.at("bytes").string();
                bool inside_byte{};
                for (const auto character : previous_bytes) {
                    if (std::isxdigit(static_cast<unsigned char>(character)) != 0) {
                        if (!inside_byte) {
                            ++declared_size;
                            inside_byte = true;
                        }
                    } else {
                        inside_byte = false;
                    }
                }
            }
            if (declared_size == 0U)
                continue;
            const auto available_size = std::min(declared_size, parent_bytes.size() - offset);
            const auto field_bytes = parent_bytes.subspan(offset, available_size);
            auto& fields = child.object();
            fields["bytes"] = bytes_string(field_bytes);
            const auto runtime_value = runtime_data_value(child.at("typeId").string(), {}, field_bytes);
            fields["runtimeValue"] = runtime_value;
            if (auto* nested = child.find("children"); nested != nullptr && nested->is_array())
                update_runtime_data_fields(nested->array(), field_bytes);
        }
    }

    /// Re-decodes one static listing page from the explicitly selected debugger session.
    /// @param params Image and bounded page request, optionally carrying a debugger session identity.
    /// @return Static rows when no session is selected, otherwise the same rows overlaid with session memory facts.
    /// @throws RpcError When the session cannot be mapped to this image or a debugger memory request fails.
    [[nodiscard]] JsonValue listing_range(const JsonValue& params) {
        auto response = listing_rpc_service().listing_range(params);
        const auto* session_parameter = params.find("debugSessionId");
        if (session_parameter == nullptr)
            return response;
        if (!session_parameter->is_string() || session_parameter->string().empty() ||
            session_parameter->string().size() > 256U)
            throw RpcError{-32602, "debugSessionId must be a non-empty debugger session identity."};

        telemetry::Span span{"rpc.listing.runtime_overlay", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        span.attribute("recode.listing.runtime_overlay", true);
        auto session_id = session_parameter->string();
        std::string_view failure_stage{"module_resolution"};
        try {
            const auto module = debug_image_module(session_id);
            const auto runtime_base = parse_address(module.at("base").string()).offset;
            const auto module_size = static_cast<std::uint64_t>(module.at("size").integer());
            const auto image_base = query_state_.preferred_image_base;
            const auto maximum_read_size = static_cast<std::size_t>(1024U * 1024U);
            const auto maximum_span_size = static_cast<std::size_t>(64U * 1024U);
            const auto coalesce_gap = std::uint64_t{32U};

            /// Associates one bounded session-memory read with its canonical row and decode address.
            struct RuntimeListingTarget final {
                /// Index into the response's listing row array.
                std::size_t entry_index{};
                /// Runtime virtual address from which this target's bytes are read.
                std::uint64_t runtime_address{};
                /// Static preferred-image address passed to Sleigh for relative operand formatting.
                core::Address static_address;
                /// Maximum number of bytes needed to render this row.
                std::size_t size{};
                /// Whether the row must be decoded as a machine instruction.
                bool instruction{};
            };

            /// Coalesces nearby session reads without crossing a bounded transport request size.
            struct RuntimeListingSpan final {
                /// First runtime address covered by this read.
                std::uint64_t start{};
                /// Exclusive runtime address after the final byte covered by this read.
                std::uint64_t end{};
                /// Target indexes whose byte ranges are covered by this span.
                std::vector<std::size_t> target_indexes;
            };

            auto& entries = response.at("entries").array();
            failure_stage = "listing_metadata";
            const auto data_objects = project_state_.facade ? project_state_.facade->query()->data_objects()
                                                            : std::vector<core::DataObject>{};
            for (auto& entry : entries) {
                const auto* kind = entry.find("kind");
                const auto* address = entry.find("address");
                if (kind == nullptr || !kind->is_string() || kind->string() != "data" || address == nullptr ||
                    !address->is_string())
                    continue;
                const auto static_address = parse_address(address->string());
                const auto data_object = std::ranges::find_if(data_objects, [&](const auto& candidate) {
                    return candidate.range.start == static_address;
                });
                if (data_object == data_objects.end())
                    continue;
                auto type_id = data_object->type.value();
                if (static_address.space.name() == "ram") {
                    const auto global_id = global_symbol_id(static_address.space.name(), static_address.offset);
                    if (const auto override = source_state_.global_type_overrides.find(global_id);
                        override != source_state_.global_type_overrides.end())
                        type_id = override->second;
                }
                const auto type = project_state_.facade->query()->data_type(type_id);
                if (!type)
                    continue;

                // A PE data descriptor supplies the object's real storage width and type; symbol rows alone only name its address.
                auto& fields = entry.object();
                fields["dataTypeId"] = type_id;
                fields["dataTypeName"] = type_name_for_id(type_id);
                fields["dataTypeKind"] = data_object->string_value ? "string" : listing_data_type_kind(type->kind);
                if (type->size > 0U)
                    fields["byteLength"] = static_cast<std::int64_t>(type->size);
                auto children = listing_data_fields(type_id);
                fields["expandable"] = !children.empty();
                fields["children"] = JsonValue{std::move(children)};
            }

            failure_stage = "target_planning";
            std::vector<RuntimeListingTarget> targets;
            targets.reserve(entries.size());
            for (std::size_t entry_index = 0U; entry_index < entries.size(); ++entry_index) {
                auto& entry = entries[entry_index];
                const auto* kind = entry.find("kind");
                const auto* address = entry.find("address");
                if (kind == nullptr || !kind->is_string() || address == nullptr || !address->is_string())
                    continue;
                const bool instruction = kind->string() == "instruction";
                if (!instruction && kind->string() != "data")
                    continue;
                const auto static_address = parse_address(address->string());
                if (static_address.offset < image_base)
                    continue;
                // Convert preferred-image VA to RVA, then relocate that RVA using this session's own module base.
                const auto rva = static_address.offset - image_base;
                if (rva >= module_size || rva > (std::numeric_limits<std::uint64_t>::max)() - runtime_base)
                    continue;
                // Sleigh needs at most the architecture's maximum instruction width; data uses its declared type width.
                auto size = instruction ? std::size_t{15U}
                                        : static_cast<std::size_t>(std::max<std::int64_t>(
                                              0, entry.at("byteLength").integer()));
                if (!instruction && project_state_.facade) {
                    const auto type_id = entry.find("dataTypeId");
                    if (type_id != nullptr && type_id->is_string()) {
                        const auto type = project_state_.facade->query()->data_type(type_id->string());
                        if (type && type->size > 0U)
                            size = std::max(size, static_cast<std::size_t>(type->size));
                    }
                    if (const auto* type_kind = entry.find("dataTypeKind");
                        type_kind != nullptr && type_kind->is_string() && type_kind->string() == "pointer") {
                        const auto pointer_size = project_state_.descriptor.architecture.find("64") != std::string::npos
                                                      ? std::size_t{8U}
                                                      : std::size_t{4U};
                        size = std::max(size, pointer_size);
                    }
                }
                size = std::min(size, maximum_span_size);
                size = std::min(size, static_cast<std::size_t>(module_size - rva));
                if (size == 0U)
                    continue;
                targets.push_back(RuntimeListingTarget{entry_index, runtime_base + rva, static_address, size,
                                                       instruction});
            }

            std::ranges::sort(targets, {}, &RuntimeListingTarget::runtime_address);
            std::vector<RuntimeListingSpan> spans;
            for (std::size_t target_index = 0U; target_index < targets.size(); ++target_index) {
                const auto& target = targets[target_index];
                const auto end = target.runtime_address + target.size;
                // Nearby addresses share one backend memory request, but the span limit prevents a page from becoming unbounded.
                const bool joins_previous = !spans.empty() &&
                    (target.runtime_address <= spans.back().end ||
                     target.runtime_address - spans.back().end <= coalesce_gap) &&
                    end - spans.back().start <= maximum_span_size;
                if (!joins_previous) {
                    spans.push_back(RuntimeListingSpan{target.runtime_address, end, {target_index}});
                } else {
                    spans.back().end = std::max(spans.back().end, end);
                    spans.back().target_indexes.push_back(target_index);
                }
            }

            span.attribute("recode.listing.runtime_overlay.memory_read_count",
                           static_cast<std::int64_t>(spans.size()));
            std::size_t updated_rows{};
            std::size_t fallback_rows{};
            // A single decoder or type-formatting failure must not discard live bytes already read for the page.
            const auto show_runtime_data_bytes = [](JsonValue& entry,
                                                    std::span<const std::uint8_t> runtime_bytes) {
                auto& fields = entry.object();
                fields["bytes"] = bytes_string(runtime_bytes);
                fields["byteLength"] = static_cast<std::int64_t>(runtime_bytes.size());
                fields["runtimeValue"] = std::string{"0x"} + bytes_string(runtime_bytes);
                fields["runtimeOverlay"] = true;
            };
            // Raw instruction fallback keeps modified bytes visible without pairing them with PE assembly or P-code.
            const auto show_runtime_instruction_byte = [this](JsonValue& entry,
                                                              std::span<const std::uint8_t> runtime_bytes) {
                const auto first_byte = runtime_bytes.first(1U);
                auto& fields = entry.object();
                fields["bytes"] = bytes_string(first_byte);
                fields["byteLength"] = std::int64_t{1};
                fields["mnemonic"] = "DB";
                fields["operands"] = runtime_data_value({}, {}, first_byte);
                fields["pcode"] = JsonValue::Array{};
                fields.erase("branchTarget");
                fields.erase("branchKind");
                fields["runtimeOverlay"] = true;
            };
            for (const auto& read_span : spans) {
                const auto size = static_cast<std::size_t>(read_span.end - read_span.start);
                if (size == 0U || size > maximum_read_size)
                    continue;
                failure_stage = "memory_read";
                const auto memory = debug_sessions_.handle(
                    "debug/session/memory/read",
                    object({{"sessionId", session_id},
                            {"address", address_string(core::Address{core::AddressSpaceId{"ram"}, read_span.start})},
                            {"size", static_cast<std::int64_t>(size)}}));
                failure_stage = "memory_response";
                const auto transferred = memory.at("transferredSize").integer();
                if (transferred <= 0)
                    continue;
                const auto bytes = parse_runtime_bytes(memory.at("hexBytes").string());
                // Honor both debugger-reported and decoded byte counts because process reads can stop at a page boundary.
                const auto transferred_size = std::min(static_cast<std::size_t>(transferred), bytes.size());
                for (const auto target_index : read_span.target_indexes) {
                    const auto& target = targets[target_index];
                    const auto offset = static_cast<std::size_t>(target.runtime_address - read_span.start);
                    if (offset >= transferred_size)
                        continue;
                    const auto available_size = std::min(target.size, transferred_size - offset);
                    const auto runtime_bytes = std::span<const std::uint8_t>{bytes}.subspan(offset, available_size);
                    if (runtime_bytes.empty())
                        continue;
                    auto& entry = entries[target.entry_index];
                    if (!target.instruction) {
                        try {
                            auto& fields = entry.object();
                            fields["bytes"] = bytes_string(runtime_bytes);
                            fields["byteLength"] = static_cast<std::int64_t>(runtime_bytes.size());
                            fields["runtimeValue"] =
                                runtime_data_value(entry.at("dataTypeId").string(),
                                                   entry.at("dataTypeKind").string(), runtime_bytes);
                            if (auto* children = entry.find("children"); children != nullptr && children->is_array())
                                update_runtime_data_fields(children->array(), runtime_bytes);
                            fields["runtimeOverlay"] = true;
                        } catch (const std::exception&) {
                            // Preserve target bytes as hex when a type descriptor cannot format this data row.
                            show_runtime_data_bytes(entry, runtime_bytes);
                            ++fallback_rows;
                        }
                        ++updated_rows;
                        continue;
                    }

                    try {
                        const core::contracts::DecodeRequest decode_request{
                            target.static_address, core::Bytes{std::vector<std::uint8_t>{runtime_bytes.begin(),
                                                                                        runtime_bytes.end()}},
                            instruction_processor_context()};
                        const auto decoded = project_state_.facade
                                                 ? project_state_.facade->decode_instruction(decode_request)
                                                 : core::Result<core::DecodedInstruction>{std::unexpected(
                                                       core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                                         "The project decoder is unavailable."))};
                        if (!decoded || decoded->length == 0U || decoded->length > runtime_bytes.size()) {
                            // A hook may contain undecodable bytes, so show those bytes instead of stale PE decode facts.
                            show_runtime_instruction_byte(entry, runtime_bytes);
                            ++fallback_rows;
                            ++updated_rows;
                            continue;
                        }

                        auto live_instruction = core::materialize_decoded_instruction(*decoded, target.static_address);
                        // Static function ownership remains useful for stable block presentation, while decode facts are live.
                        const auto owner = std::ranges::find_if(query_state_.functions, [&](const auto& function) {
                            return function.body.contains(target.static_address);
                        });
                        const auto live_value = instruction_value(
                            live_instruction,
                            owner == query_state_.functions.end() ? nullptr : &*owner,
                            true);
                        auto& live_fields = live_value.object();
                        auto& entry_fields = entry.object();
                        for (const auto field : {"bytes", "mnemonic", "operands", "pcode", "blockId", "isBlockEntry"})
                            entry_fields[field] = live_fields.at(field);
                        entry_fields["byteLength"] = static_cast<std::int64_t>(decoded->length);
                        entry_fields["runtimeOverlay"] = true;
                        if (const auto* branch_target = live_value.find("branchTarget"); branch_target != nullptr)
                            entry_fields["branchTarget"] = *branch_target;
                        else
                            entry_fields.erase("branchTarget");
                        if (const auto* branch_kind = live_value.find("branchKind"); branch_kind != nullptr)
                            entry_fields["branchKind"] = *branch_kind;
                        else
                            entry_fields.erase("branchKind");
                    } catch (const std::exception&) {
                        // Decoder exceptions are row-local; keep the rest of this session's listing useful.
                        show_runtime_instruction_byte(entry, runtime_bytes);
                        ++fallback_rows;
                    }
                    ++updated_rows;
                }
            }
            response.object()["debugSessionId"] = session_id;
            span.attribute("recode.listing.runtime_overlay.row_count", static_cast<std::int64_t>(updated_rows));
            span.attribute("recode.listing.runtime_overlay.fallback_row_count",
                           static_cast<std::int64_t>(fallback_rows));
            span.result(fallback_rows == 0U ? "ok" : "partial");
            telemetry::log(fallback_rows == 0U ? telemetry::Severity::debug : telemetry::Severity::warning,
                           "listing", fallback_rows == 0U ? "Runtime listing page overlaid"
                                                         : "Runtime listing page used raw-byte fallbacks",
                           std::array{telemetry::Field{"recode.listing.runtime_overlay.row_count",
                                                       static_cast<std::int64_t>(updated_rows)},
                                      telemetry::Field{"recode.listing.runtime_overlay.memory_read_count",
                                                       static_cast<std::int64_t>(spans.size())},
                                      telemetry::Field{"recode.listing.runtime_overlay.fallback_row_count",
                                                       static_cast<std::int64_t>(fallback_rows)}});
            return response;
        } catch (const RpcError& error) {
            span.attribute("recode.listing.runtime_overlay.failure_stage", failure_stage);
            span.attribute("recode.error.code", error.code());
            span.fail("Runtime listing overlay could not read and decode the selected session");
            telemetry::log(telemetry::Severity::error, "listing", "Runtime listing overlay failed",
                           std::array{telemetry::Field{"recode.error.category",
                                                       std::string{"runtime_listing_overlay"}},
                                      telemetry::Field{"recode.listing.runtime_overlay.failure_stage",
                                                       std::string{failure_stage}},
                                      telemetry::Field{"recode.error.code", error.code()}});
            throw;
        } catch (const std::exception& error) {
            span.attribute("recode.listing.runtime_overlay.failure_stage", failure_stage);
            span.exception("std.exception", error.what());
            telemetry::log(telemetry::Severity::error, "listing", "Runtime listing overlay threw an exception",
                           std::array{telemetry::Field{"recode.error.category",
                                                       std::string{"runtime_listing_overlay"}},
                                      telemetry::Field{"recode.listing.runtime_overlay.failure_stage",
                                                       std::string{failure_stage}}});
            throw;
        } catch (...) {
            span.attribute("recode.listing.runtime_overlay.failure_stage", failure_stage);
            span.exception("unknown", "Runtime listing overlay threw a non-standard exception");
            telemetry::log(telemetry::Severity::error, "listing", "Runtime listing overlay threw a non-standard exception",
                           std::array{telemetry::Field{"recode.error.category",
                                                       std::string{"runtime_listing_overlay"}},
                                      telemetry::Field{"recode.listing.runtime_overlay.failure_stage",
                                                       std::string{failure_stage}}});
            throw;
        }
    }

    /// Installs or removes one persisted static listing breakpoint in every matching live process session.
    /// @param static_address Static address to synchronize with the debugger listing.
    /// @param enabled Whether the selected breakpoint or watchpoint should be enabled.
    /// @param only_session Optional debugger session identity used to restrict synchronization.
    /// @param one_shot Whether the breakpoint should be removed after its first hit.
    void synchronize_listing_address(std::string_view static_address, bool enabled,
                                     std::optional<std::string_view> only_session = std::nullopt,
                                     bool one_shot = false) noexcept {
        if (query_state_.preferred_image_base == 0U || project_state_.descriptor.binaryPath.empty())
            return;
        JsonValue sessions;
        try {
            sessions = debug_sessions_.handle("debug/sessions", object({}));
        } catch (...) {
            return;
        }
        const auto normalized_project =
            lower(std::filesystem::path(project_state_.descriptor.binaryPath).lexically_normal().generic_string());
        const std::filesystem::path project_path{project_state_.descriptor.binaryPath};
        const auto project_filename = lower(project_path.filename().generic_string());
        const auto project_module_name = lower(project_path.stem().generic_string());
        core::Address static_target;
        try {
            static_target = parse_address(static_address);
        } catch (...) {
            return;
        }
        std::optional<JsonValue> host_processes;
        for (const auto& session : sessions.array()) {
            const auto session_id = session.at("sessionId").string();
            if (only_session && session_id != *only_session)
                continue;
            if (session.at("kind").string() != "live")
                continue;
            JsonValue::Array runtime_addresses;
            try {
                const auto modules =
                    debug_sessions_.handle("debug/session/modules", object({{"sessionId", session_id}}));
                if (enabled) {
                    const JsonValue* matching_module = nullptr;
                    for (const auto& module : modules.array()) {
                        const auto module_path =
                            std::filesystem::path(module.at("path").string()).lexically_normal().generic_string();
                        if (lower(module_path) == normalized_project) {
                            matching_module = &module;
                            break;
                        }
                    }
                    if (matching_module == nullptr) {
                        if (!host_processes)
                            host_processes = debug_sessions_.handle("debug/processes", object({}));
                        const auto state =
                            debug_sessions_.handle("debug/session/state", object({{"sessionId", session_id}}));
                        const auto* process_state = state.find("process");
                        const auto* process_id = process_state == nullptr ? nullptr : process_state->find("id");
                        const auto process = process_id == nullptr || !process_id->is_string()
                                                 ? host_processes->array().end()
                                                 : std::ranges::find_if(host_processes->array(), [&](const auto& item) {
                                                       return item.at("id").string() == process_id->string();
                                                   });
                        if (process != host_processes->array().end()) {
                            const auto normalized_process = lower(std::filesystem::path(process->at("image").string())
                                                                      .lexically_normal()
                                                                      .generic_string());
                            if (normalized_process == normalized_project) {
                                /// A basename-only DbgEng module is trusted only after the session PID resolves to the
                                /// exact analyzed executable path; this avoids cross-mapping another same-named image.
                                for (const auto& module : modules.array()) {
                                    const std::filesystem::path module_path{module.at("path").string()};
                                    if (module_path.has_parent_path() ||
                                        lower(module_path.filename().generic_string()) != project_filename ||
                                        lower(module.at("name").string()) != project_module_name)
                                        continue;
                                    matching_module = &module;
                                    break;
                                }
                            }
                        }
                    }
                    if (matching_module != nullptr && static_target.offset >= query_state_.preferred_image_base) {
                        const auto module_base = parse_address(matching_module->at("base").string());
                        const auto module_size = static_cast<std::uint64_t>(matching_module->at("size").integer());
                        const auto rva = static_target.offset - query_state_.preferred_image_base;
                        if (rva < module_size && rva <= std::numeric_limits<std::uint64_t>::max() - module_base.offset)
                            runtime_addresses.emplace_back(address_string(module_base.offset + rva));
                    }
                }
                static_cast<void>(debug_sessions_.handle(
                    "debug/session/breakpoints/set",
                    object({{"sessionId", session_id},
                            {"groupId", "listing:" + std::string{static_address}},
                            {"breakpoints", [&] {
                                 JsonValue::Array desired;
                                 for (const auto& runtime_address : runtime_addresses)
                                     desired.push_back(object({{"address", runtime_address}, {"oneShot", one_shot}}));
                                 return desired;
                             }()}})));
            } catch (const std::exception& error) {
                telemetry::log(telemetry::Severity::warning, "debugger", "Listing breakpoint synchronization failed",
                               std::array{telemetry::Field{"recode.debugger.session", session_id},
                                          telemetry::Field{"recode.error.type", std::string{error.what()}}});
            } catch (...) {
                telemetry::log(telemetry::Severity::warning, "debugger", "Listing breakpoint synchronization failed",
                               std::array{telemetry::Field{"recode.debugger.session", session_id}});
            }
        }
    }

    /// Replays all persisted listing breakpoints after a matching live session starts.
    /// @param session_id Debugger session identity to look up or update.
    void sync_listing_breakpoints_for_session(std::string_view session_id) noexcept {
        for (const auto& breakpoint : listing_state_.breakpoints)
            synchronize_listing_address(breakpoint.at("address").string(), true, session_id,
                                        breakpoint.find("oneShot") != nullptr && breakpoint.at("oneShot").boolean());
    }

    /// Removes persisted listing-owned engine breakpoints before the analyzed project mapping is cleared.
    void clear_listing_breakpoints_from_debug_sessions() noexcept {
        for (const auto& breakpoint : listing_state_.breakpoints)
            synchronize_listing_address(breakpoint.at("address").string(), false);
    }

    /// Adapts canonical query values and backend renderers to the generated source-tree publisher.
    /// @param background_generation Starts/reuses nonblocking materialization instead of awaiting missing functions.
    /// @param generate_all Explicitly bypasses the automatic project-size limit for full function generation.
    /// @return Canonical generated file inventory and current function-generation progress.
    [[nodiscard]] JsonValue source_tree(bool background_generation = false, bool generate_all = false) {
        telemetry::Span span{"source.tree", telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        if (!project_state_.facade) {
            span.result("no_project");
            return object({{"rootRelativePath", "recode"},
                           {"rootPath", ""},
                           {"sourceVersion", std::int64_t{0}},
                           {"generationPending", false},
                           {"generation", object({{"state", "idle"},
                                                  {"completedFunctions", std::int64_t{0}},
                                                  {"totalFunctions", std::int64_t{0}},
                                                  {"errors", JsonValue::Array{}}})},
                           {"removedFiles", JsonValue::Array{}},
                           {"files", JsonValue::Array{}}});
        }

        // Source generation follows accepted analysis; opening a binary alone must leave lifted function files absent.
        const bool function_generation_allowed = project_state_.analyzed;
        const auto source_generatable_function_count = static_cast<std::size_t>(std::ranges::count_if(
            query_state_.functions, &source::GeneratedSourceRepository::is_source_generatable));
        span.attribute("recode.source.tree.analysis_complete", function_generation_allowed);
        span.attribute("recode.source.tree.source_generatable_function_count",
                       static_cast<std::int64_t>(source_generatable_function_count));
        const auto functions_to_publish = function_generation_allowed
                                               ? std::span<const core::FunctionSnapshot>{query_state_.functions}
                                               : std::span<const core::FunctionSnapshot>{};

        const auto query = project_state_.facade->query();
        const auto types = query->data_types();
        const auto current_source_version = source_version();
        const auto project_id = project_state_.descriptor.id;
        const auto generated_root = std::filesystem::path(project_state_.descriptor.rootPath) / "recode";
        // Ordinary reads never launch a whole-project pass above the limit; the command opts in through generateAll.
        const bool full_function_generation_allowed =
            source::should_generate_all_functions(
                source_generatable_function_count, generate_all,
                function_generation_configuration_.automatic_full_generation_limit);
        const bool background_generation_allowed = background_generation && full_function_generation_allowed;
        span.attribute("recode.source.tree.generate_all_requested", generate_all);
        span.attribute("recode.source.tree.full_generation_allowed", full_function_generation_allowed);
        span.attribute("recode.source.tree.generation_limit_source",
                       source::function_generation_limit_source_name(function_generation_configuration_.source));
        span.attribute("recode.source.tree.generation_limit_invalid_override",
                       function_generation_configuration_.invalid_override);
        const bool manifest_current =
            function_generation_allowed && source::GeneratedSourceRepository::has_current_function_manifest(
                                              generated_root, current_source_version, query_state_.functions);
        if (source_state_.generation_project_id != project_id) {
            source_state_.materialized_function_ids.clear();
            if (source_state_.generation_worker_running) {
                ++source_state_.generation_epoch;
                if (source_generation_worker_.joinable())
                    source_generation_worker_.request_stop();
                source_state_.generation_project_id = project_id;
                source_state_.generation_pending = true;
                source_state_.generation_complete = false;
                source_state_.generation_source_version = current_source_version;
                source_state_.generation_completed_functions = 0U;
                source_state_.generation_total_functions = source_generatable_function_count;
                source_state_.generation_errors.clear();
                source_state_.generation_repair_attempts = 0U;
            } else {
                source_state_.generation_project_id = project_id;
                source_state_.generation_pending = false;
                source_state_.generation_complete = false;
                source_state_.generation_source_version = 0U;
                source_state_.generation_completed_functions = 0U;
                source_state_.generation_total_functions = 0U;
                source_state_.generation_errors.clear();
                source_state_.generation_repair_attempts = 0U;
            }
        }
        const auto bindings = query->data_type_files();
        std::vector<source::SourceTreeTypeFile> type_files;
        type_files.reserve(bindings.size());
        for (const auto& binding : bindings) {
            std::vector<core::DataTypeDescriptor> bound_types;
            for (const auto& type_id : binding.type_ids) {
                const auto iterator = std::ranges::find(types, type_id, [](const auto& type) { return type.id; });
                if (iterator != types.end() && iterator->kind != core::DataTypeKind::pointer &&
                    iterator->kind != core::DataTypeKind::array)
                    bound_types.push_back(*iterator);
            }
            type_files.push_back(source::SourceTreeTypeFile{binding, std::move(bound_types)});
        }

        if (manifest_current && !source_state_.generation_worker_running) {
            source_state_.generation_pending = false;
            source_state_.generation_complete = true;
            source_state_.generation_source_version = current_source_version;
            source_state_.generation_completed_functions = source_generatable_function_count;
            source_state_.generation_total_functions = source_generatable_function_count;
            source_state_.generation_errors.clear();
            source_state_.generation_repair_attempts = 0U;
            for (const auto& function : query_state_.functions) {
                if (source::GeneratedSourceRepository::is_source_generatable(function))
                    source_state_.materialized_function_ids.insert(function.key.entity.value());
            }
        }

        std::vector<core::FunctionSnapshot> pending_functions;
        std::vector<core::FunctionKey> pending_keys;
        std::size_t cached_function_artifact_count{};
        std::size_t materialized_function_file_count{};
        pending_functions.reserve(query_state_.functions.size());
        pending_keys.reserve(query_state_.functions.size());
        for (const auto& function : query_state_.functions) {
            // Provider entries without an owned body remain visible to function queries but cannot be lifted to C++.
            if (!source::GeneratedSourceRepository::is_source_generatable(function))
                continue;
            if (function_generation_allowed &&
                (manifest_current || source_state_.materialized_function_ids.contains(function.key.entity.value()))) {
                ++materialized_function_file_count;
                continue;
            }
            if (function_generation_allowed &&
                source_state_.repository.contains_artifact(source_artifact_cache_key(function))) {
                ++cached_function_artifact_count;
                continue;
            }
            pending_functions.push_back(function);
            pending_keys.push_back(function.key);
        }

        if (function_generation_allowed && background_generation_allowed && !source_state_.generation_pending &&
            !source_state_.generation_complete && pending_keys.empty()) {
            source_state_.generation_complete = true;
            source_state_.generation_source_version = current_source_version;
            source_state_.generation_completed_functions = source_generatable_function_count;
            source_state_.generation_total_functions = source_generatable_function_count;
        }
        const bool generation_revision_matches =
            source_state_.generation_complete && source_state_.generation_source_version == current_source_version &&
            (!generate_all || source_state_.generation_errors.empty());
        if (function_generation_allowed && background_generation_allowed && !manifest_current &&
            !source_state_.generation_worker_running && !generation_revision_matches && !pending_keys.empty()) {
            if (source_generation_worker_.joinable() &&
                source_generation_worker_.get_id() != std::this_thread::get_id())
                source_generation_worker_.join();
            if (!source_state_.generation_pending || source_state_.generation_source_version != current_source_version)
                ++source_state_.generation_epoch;
            source_state_.generation_project_id = project_state_.descriptor.id;
            source_state_.generation_pending = true;
            source_state_.generation_complete = false;
            if (source_state_.generation_source_version != current_source_version)
                source_state_.generation_repair_attempts = 0U;
            source_state_.generation_source_version = current_source_version;
            source_state_.generation_completed_functions = source_generatable_function_count - pending_keys.size();
            source_state_.generation_total_functions = source_generatable_function_count;
            source_state_.generation_errors.clear();
            source_state_.generation_worker_running = true;
            try {
                start_function_source_generation(project_state_.facade, std::move(pending_functions),
                                                 source_state_.generation_epoch,
                                                 telemetry::capture_context(telemetry::current_operation_id()));
            } catch (const std::exception& error) {
                source_state_.generation_pending = false;
                source_state_.generation_complete = true;
                source_state_.generation_worker_running = false;
                source_state_.generation_errors.push_back(
                    source::SourceTreeGenerationError{"background-worker", error.what()});
            }
        }

        const bool defer_function_materialization =
            !function_generation_allowed || !full_function_generation_allowed || source_state_.generation_pending ||
            (background_generation_allowed && !source_state_.generation_complete) ||
            !source_state_.generation_errors.empty();
        const bool synchronous_generation = function_generation_allowed && full_function_generation_allowed &&
                                            !defer_function_materialization && !manifest_current;
        const auto generation_state =
            !function_generation_allowed ? std::string{"idle"}
            : source_state_.generation_pending
                ? source_state_.generation_worker_running ? std::string{"running"} : std::string{"queued"}
            : !source_state_.generation_errors.empty()                                        ? std::string{"partial"}
            : source_state_.generation_complete || manifest_current || synchronous_generation ? std::string{"complete"}
                                                                                              : std::string{"idle"};
        const source::SourceTreeGenerationStatus generation{
            generation_state,
            !function_generation_allowed ? 0U
            : synchronous_generation     ? source_generatable_function_count
                                          : source_state_.generation_completed_functions,
            !function_generation_allowed ? 0U
            : synchronous_generation     ? source_generatable_function_count
                                          : source_state_.generation_total_functions,
            source_state_.generation_errors};
        // These bounded counts make cache misses visible without attaching function IDs or source contents to telemetry.
        span.attribute("recode.source.tree.function_count",
                       static_cast<std::int64_t>(query_state_.functions.size()));
        span.attribute("recode.source.tree.source_generatable_function_count",
                       static_cast<std::int64_t>(source_generatable_function_count));
        span.attribute("recode.source.tree.pending_function_count", static_cast<std::int64_t>(pending_keys.size()));
        span.attribute("recode.source.tree.reusable_function_count",
                       static_cast<std::int64_t>(source_generatable_function_count - pending_keys.size()));
        span.attribute("recode.source.tree.generation_mode",
                       !function_generation_allowed      ? "deferred_until_analysis"
                       : !full_function_generation_allowed ? "deferred_over_function_limit"
                       : source_state_.generation_pending ? "background"
                       : synchronous_generation         ? "synchronous"
                                                        : "cached");
        const source::SourceTreeContext context{
            .project_root = std::filesystem::path(project_state_.descriptor.rootPath),
            .source_version = current_source_version,
            .type_files = std::span<const source::SourceTreeTypeFile>{type_files},
            .functions = functions_to_publish,
            .function_materialization_pending = defer_function_materialization,
            .function_files_are_current = function_generation_allowed && manifest_current,
            .cached_function_artifact_count = cached_function_artifact_count,
            .materialized_function_file_count = materialized_function_file_count,
            .generation_candidate_count = pending_keys.size(),
            .allow_single_missing_artifact_repair = function_generation_allowed && background_generation_allowed &&
                                                    source_state_.generation_complete &&
                                                    source_state_.generation_errors.empty(),
            .function_generation = generation,
            .render_type_file =
                [this](const auto& bound_types, std::string_view relative_path) {
                    return generated_type_file(bound_types, relative_path);
                },
            .prepare_function_artifacts =
                [this, &pending_functions, &pending_keys, defer_function_materialization, manifest_current] {
                    if (defer_function_materialization || manifest_current || !source_state_.generation_errors.empty())
                        return;
                    if (pending_keys.empty())
                        return;
                    const auto completed = project_state_.facade->decompile_batch(
                        pending_keys,
                        [this, &pending_functions](std::size_t offset, std::span<const core::Decompilation> results) {
                            if (offset > pending_functions.size() || results.size() > pending_functions.size() - offset)
                                return core::Result<void>{
                                    std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                                      "Decompiler returned a malformed batch range"))};
                            for (std::size_t index = 0; index < results.size(); ++index)
                                static_cast<void>(
                                    generated_function_artifact(pending_functions[offset + index], &results[index]));
                            return core::Result<void>{};
                        });
                    if (!completed)
                        throw RpcError{-32001, "Batch decompilation failed: " + completed.error().message};
                },
            .function_artifact = [this](const auto& function) -> const GeneratedFunctionArtifact& {
                return generated_function_artifact(function);
            },
            .function_artifact_available =
                [this, function_generation_allowed](const auto& function) {
                    return function_generation_allowed &&
                           source_state_.repository.contains_artifact(source_artifact_cache_key(function));
                },
            .function_files_materialized =
                [this, function_generation_allowed](const auto& function) {
                    return function_generation_allowed &&
                           source_state_.materialized_function_ids.contains(function.key.entity.value());
                },
            .render_function_header =
                [this](const auto& function, const auto& artifact) {
                    return generated_function_header(function, artifact.source, artifact.signature);
                },
            .prepare_global_source =
                [this, defer_function_materialization, manifest_current] {
                    auto symbols = collect_generated_global_symbols(defer_function_materialization || manifest_current);
                    source_state_.repository.set_generated_global_symbols(symbols);
                    return generated_global_file(symbols);
                }};
        const auto tree = source::GeneratedSourceTreeService::publish(context);
        if (function_generation_allowed && manifest_current) {
            for (const auto& function : query_state_.functions) {
                if (source::GeneratedSourceRepository::is_source_generatable(function))
                    source_state_.materialized_function_ids.insert(function.key.entity.value());
            }
        } else if (function_generation_allowed) {
            // The publisher writes every cached artifact it reports as materialized, including artifacts queried before
            // startup generation; record that fact so later projection refreshes cannot lose file inventory state.
            for (const auto& function : query_state_.functions)
                if (source::GeneratedSourceRepository::is_source_generatable(function) &&
                    source_state_.repository.contains_artifact(source_artifact_cache_key(function)))
                    source_state_.materialized_function_ids.insert(function.key.entity.value());
        }
        if (function_generation_allowed && !defer_function_materialization && !manifest_current &&
            source_state_.generation_errors.empty()) {
            source_state_.generation_pending = false;
            source_state_.generation_complete = true;
            source_state_.generation_source_version = current_source_version;
            source_state_.generation_completed_functions = source_generatable_function_count;
            source_state_.generation_total_functions = source_generatable_function_count;
            for (const auto& function : query_state_.functions)
                if (source::GeneratedSourceRepository::is_source_generatable(function))
                    source_state_.materialized_function_ids.insert(function.key.entity.value());
        }
        span.result(generation_state);
        return tree;
    }

    /// Returns lightweight asynchronous generated-source progress without rendering or scanning the source tree.
    /// @return Current queue state, attempted function count, and bounded per-function failures.
    [[nodiscard]] JsonValue source_tree_status() {
        JsonValue::Array errors;
        for (const auto& error : source_state_.generation_errors)
            errors.push_back(object({{"functionId", error.function_id}, {"message", error.message}}));
        const auto state = source_state_.generation_pending
                               ? source_state_.generation_worker_running ? "running" : "queued"
                           : !source_state_.generation_errors.empty() ? "partial"
                           : source_state_.generation_complete        ? "complete"
                                                                      : "idle";
        return object({{"state", state},
                       {"completedFunctions", static_cast<std::int64_t>(source_state_.generation_completed_functions)},
                       {"totalFunctions", static_cast<std::int64_t>(source_state_.generation_total_functions)},
                       {"errors", std::move(errors)}});
    }

    /// Runs a small batch of native decompilations outside the backend request lock and publishes each file under it.
    /// @param facade Stable project facade retained for the lifetime of this generation pass.
    /// @param functions Function snapshots whose missing source/header artifacts must be generated.
    /// @param generation_epoch Token used to discard late work after a project replacement.
    /// @param parent_context Captured RPC trace context propagated into the background worker.
    void start_function_source_generation(std::shared_ptr<api::ProjectFacade> facade,
                                          std::vector<core::FunctionSnapshot> functions, std::uint64_t generation_epoch,
                                          telemetry::ContextSnapshot parent_context) {
        source_generation_worker_ = std::jthread([this, facade = std::move(facade), functions = std::move(functions),
                                                  generation_epoch, parent_context = std::move(parent_context)](
                                                     std::stop_token stop) mutable {
            telemetry::ContextScope context_scope{parent_context};
            telemetry::Span span{"source.functions.background_generation", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "source", &parent_context};
            constexpr std::size_t generation_batch_width{2U};
            for (std::size_t offset = 0U; offset < functions.size() && !stop.stop_requested();
                 offset += generation_batch_width) {
                const auto count = std::min(generation_batch_width, functions.size() - offset);
                using DecompileTask = core::contracts::Task<core::Result<core::Decompilation>>;
                std::vector<std::pair<std::size_t, DecompileTask>> tasks;
                tasks.reserve(count);
                bool discard_completed_batch{};
                for (std::size_t index = 0U; index < count; ++index) {
                    const auto function_index = offset + index;
                    try {
                        tasks.emplace_back(function_index,
                                           facade->decompile(functions[function_index].key,
                                                             core::contracts::WorkPriority::background));
                    } catch (const std::exception& error) {
                        std::unique_lock lock{mutex_};
                        if (source_state_.generation_epoch != generation_epoch || stop.stop_requested()) {
                            discard_completed_batch = true;
                            break;
                        }
                        if (source_state_.generation_errors.size() < 100U)
                            source_state_.generation_errors.push_back(source::SourceTreeGenerationError{
                                functions[function_index].key.entity.value(),
                                std::string{"Unable to queue background function decompilation: "} + error.what()});
                        ++source_state_.generation_completed_functions;
                    } catch (...) {
                        std::unique_lock lock{mutex_};
                        if (source_state_.generation_epoch != generation_epoch || stop.stop_requested()) {
                            discard_completed_batch = true;
                            break;
                        }
                        if (source_state_.generation_errors.size() < 100U)
                            source_state_.generation_errors.push_back(
                                source::SourceTreeGenerationError{functions[function_index].key.entity.value(),
                                                                  "Unable to queue background function decompilation"});
                        ++source_state_.generation_completed_functions;
                    }
                }

                for (auto& [function_index, task] : tasks) {
                    std::optional<core::Result<core::Decompilation>> decompilation;
                    std::string task_exception;
                    try {
                        decompilation.emplace(task.get());
                    } catch (const std::exception& error) {
                        task_exception = std::string{"Background function decompilation threw: "} + error.what();
                    } catch (...) {
                        task_exception = "Background function decompilation threw an unknown exception";
                    }
                    if (stop.stop_requested()) {
                        discard_completed_batch = true;
                        continue;
                    }
                    std::unique_lock lock{mutex_};
                    if (source_state_.generation_epoch != generation_epoch) {
                        discard_completed_batch = true;
                        continue;
                    }
                    const auto& function = functions[function_index];
                    if (!task_exception.empty() || !*decompilation) {
                        if (source_state_.generation_errors.size() < 100U)
                            source_state_.generation_errors.push_back(source::SourceTreeGenerationError{
                                function.key.entity.value(),
                                task_exception.empty() ? decompilation->error().message : task_exception});
                        ++source_state_.generation_completed_functions;
                        continue;
                    }
                    try {
                        const auto& artifact = generated_function_artifact(function, &**decompilation);
                        const auto generated_root =
                            std::filesystem::path(project_state_.descriptor.rootPath) / "recode";
                        const auto source_path =
                            generated_root /
                            source::GeneratedSourceRepository::function_source_relative_path(function, ".cpp");
                        const auto header_path =
                            generated_root /
                            source::GeneratedSourceRepository::function_source_relative_path(function, ".h");
                        std::error_code error;
                        source::GeneratedSourceRepository::write_generated(source_path, artifact.source, error);
                        source::GeneratedSourceRepository::write_generated(
                            header_path, generated_function_header(function, artifact.source, artifact.signature),
                            error);
                        source_state_.materialized_function_ids.insert(function.key.entity.value());
                        ++source_state_.generation_completed_functions;
                    } catch (const std::exception& error) {
                        if (source_state_.generation_errors.size() < 100U)
                            source_state_.generation_errors.push_back(
                                source::SourceTreeGenerationError{function.key.entity.value(), error.what()});
                        ++source_state_.generation_completed_functions;
                    }
                }

                // Drain every launched task before releasing the worker-running state; destroying outstanding
                // task handles may join their decompilers and must never happen while a new RPC joins this worker.
                if (discard_completed_batch || stop.stop_requested()) {
                    std::unique_lock lock{mutex_};
                    source_state_.generation_worker_running = false;
                    if (source_state_.generation_epoch == generation_epoch) {
                        source_state_.generation_pending = false;
                        source_state_.generation_complete = false;
                    }
                    return;
                }

                // Update global declarations only at a batch boundary to avoid repeated full-cache scans.
                if (!stop.stop_requested()) {
                    std::unique_lock lock{mutex_};
                    if (source_state_.generation_epoch != generation_epoch || stop.stop_requested()) {
                        source_state_.generation_worker_running = false;
                        return;
                    }
                    try {
                        const auto symbols = collect_generated_global_symbols(true);
                        source_state_.repository.set_generated_global_symbols(symbols);
                        const auto global_path = std::filesystem::path(project_state_.descriptor.rootPath) / "recode" /
                                                 source::GeneratedSourceRepository::global_header_relative_path();
                        std::error_code error;
                        source::GeneratedSourceRepository::write_generated(global_path, generated_global_file(symbols),
                                                                           error);
                    } catch (const std::exception& error) {
                        if (source_state_.generation_errors.size() < 100U)
                            source_state_.generation_errors.push_back(
                                source::SourceTreeGenerationError{"global-file", error.what()});
                    }
                }
            }

            std::unique_lock lock{mutex_};
            if (source_state_.generation_epoch != generation_epoch || stop.stop_requested()) {
                source_state_.generation_worker_running = false;
                return;
            }
            std::vector<core::FunctionSnapshot> missing_artifacts;
            const auto source_generatable_function_count = static_cast<std::size_t>(std::ranges::count_if(
                query_state_.functions, &source::GeneratedSourceRepository::is_source_generatable));
            for (const auto& function : query_state_.functions) {
                if (!source::GeneratedSourceRepository::is_source_generatable(function))
                    continue;
                const auto& function_id = function.key.entity.value();
                const bool already_failed =
                    std::ranges::any_of(source_state_.generation_errors,
                                        [&](const auto& failure) { return failure.function_id == function_id; });
                if (!already_failed && !source_state_.materialized_function_ids.contains(function_id) &&
                    !source_state_.repository.contains_artifact(source_artifact_cache_key(function)))
                    missing_artifacts.push_back(function);
            }
            if (!missing_artifacts.empty() && source_state_.generation_repair_attempts == 0U) {
                // Requeue only cache misses after an analysis/projection refresh raced the initial inventory.
                source_state_.generation_repair_attempts = 1U;
                source_state_.generation_pending = true;
                source_state_.generation_complete = false;
                source_state_.generation_worker_running = false;
                source_state_.generation_source_version = source_version();
                source_state_.generation_completed_functions = source_generatable_function_count - missing_artifacts.size();
                source_state_.generation_total_functions = source_generatable_function_count;
                span.attribute("recode.source.generation.repair_function_count",
                               static_cast<std::int64_t>(missing_artifacts.size()));
                span.result("repairing_missing_artifacts");
                return;
            }
            if (!missing_artifacts.empty())
                for (const auto& function : missing_artifacts)
                    if (source_state_.generation_errors.size() < 100U)
                        source_state_.generation_errors.push_back(source::SourceTreeGenerationError{
                            function.key.entity.value(),
                            "The decompilation batch completed without a cached or materialized source artifact"});
            source_state_.generation_pending = false;
            source_state_.generation_complete = true;
            source_state_.generation_worker_running = false;
            source_state_.generation_source_version = source_version();
            const auto failures = source_state_.generation_errors.size();
            span.attribute("recode.source.generation.function_count", static_cast<std::int64_t>(functions.size()));
            span.attribute("recode.source.generation.failure_count", static_cast<std::int64_t>(failures));
            const auto outcome = failures == 0U ? "complete" : "partial";
            span.result(outcome);
            // One aggregate lifecycle record shows whether background generation completed or degraded without
            // turning per-function identities or failures into high-cardinality log fields.
            telemetry::log(failures == 0U ? telemetry::Severity::info : telemetry::Severity::warning, "source",
                           "Background generated-source pass finished",
                           std::array{telemetry::Field{"recode.source.generation.outcome", outcome},
                                      telemetry::Field{"recode.source.generation.function_count",
                                                       static_cast<std::int64_t>(functions.size())},
                                      telemetry::Field{"recode.source.generation.failure_count",
                                                       static_cast<std::int64_t>(failures)}});
            try {
                static_cast<void>(source_tree(true));
            } catch (const std::exception& error) {
                source_state_.generation_errors.push_back(
                    source::SourceTreeGenerationError{"source-tree-finalize", error.what()});
                span.fail("Background source-tree finalization failed");
            }
        });
    }
    /// Builds synchronous type lookups for generated-source rendering from the current canonical query.
    [[nodiscard]] source::GeneratedSourceTextContext generated_source_text_context() const {
        const auto query = project_state_.facade ? project_state_.facade->query() : nullptr;
        return source::GeneratedSourceTextContext{
            .data_type_files = query ? query->data_type_files() : std::vector<core::DataTypeFileBinding>{},
            .find_type =
                [query](std::string_view id) {
                    return query ? query->data_type(id) : std::optional<core::DataTypeDescriptor>{};
                },
            .source_type_spelling = [this](std::string_view id) { return source_type_spelling_for_id(id); },
            .source_type_declaration =
                [this](std::string_view id, std::string declarator) {
                    return source_type_declaration_for_id(id, std::move(declarator));
                }};
    }

    /// Renders all types bound to one readonly header in stable binding order.
    /// @param types Data type descriptors to validate or render.
    /// @param relative_path Project-relative path to use for the generated file.
    [[nodiscard]] std::string generated_type_file(const std::vector<core::DataTypeDescriptor>& types,
                                                  std::string_view relative_path) const {
        return source::GeneratedSourceTextBuilder::render_type_file(types, relative_path,
                                                                    generated_source_text_context());
    }

    /// Renders all discovered globals and imports the generated headers for their canonical types.
    /// @param symbols Symbols to resolve, index, or include in the result.
    [[nodiscard]] std::string generated_global_file(const std::map<std::string, GeneratedGlobalSymbol>& symbols) const {
        return source::GeneratedSourceTextBuilder::render_global_file(symbols, generated_source_text_context());
    }

    /// Maps the storage width of an untyped global to its generated unsigned primitive type.
    /// @param size Width of the global value in bytes.
    [[nodiscard]] static std::string primitive_global_type_id(std::uint32_t size) {
        switch (size) {
            case 1:
                return "type.uint1";
            case 2:
                return "type.uint2";
            case 4:
                return "type.uint4";
            case 8:
                return "type.uint8";
            default:
                return {};
        }
    }

    /// Maps each global name and declared type separately while preserving the global's editable type range.
    /// @param symbols Symbols to resolve, index, or include in the result.
    [[nodiscard]] JsonValue::Array
    generated_global_source_entries(const std::map<std::string, GeneratedGlobalSymbol>& symbols) const {
        JsonValue::Array entries;
        const auto source = generated_global_file(symbols);
        std::vector<std::string> lines;
        std::size_t line_start = 0;
        while (line_start <= source.size()) {
            const auto line_end = source.find('\n', line_start);
            lines.push_back(
                source.substr(line_start, line_end == std::string::npos ? std::string::npos : line_end - line_start));
            if (line_end == std::string::npos)
                break;
            line_start = line_end + 1U;
        }
        for (const auto& [id, symbol] : symbols) {
            const auto marker = "// <recode-global id=\"" + id + "\">";
            // The marker immediately precedes the editable declaration in generated_global_file.
            const auto marker_line =
                std::ranges::find_if(lines, [&](const auto& candidate) { return candidate == marker; });
            if (marker_line == lines.end())
                continue;
            const auto declaration_index = static_cast<std::size_t>(std::distance(lines.begin(), marker_line)) + 1U;
            if (declaration_index >= lines.size())
                continue;
            const auto declaration = std::string_view{lines[declaration_index]};
            const auto name_position = find_identifier(declaration, symbol.name);
            if (!name_position)
                continue;
            const auto line = static_cast<std::uint32_t>(declaration_index);
            entries.push_back(
                object({{"range", source_range(line, static_cast<std::uint32_t>(*name_position), line,
                                               static_cast<std::uint32_t>(*name_position + symbol.name.size()))},
                        {"entityType", "global"},
                        {"entityId", id},
                        {"name", symbol.name},
                        {"editTarget", "name"}}));

            auto type_id = symbol.type_id.empty() ? primitive_global_type_id(symbol.size) : symbol.type_id;
            if (type_id.empty())
                type_id = "type.uint1";
            auto type = project_state_.facade ? project_state_.facade->query()->data_type(type_id) : std::nullopt;
            if (!type)
                continue;
            const auto outer_type_kind = type->kind;
            std::set<std::string> visited;
            while ((type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) &&
                   visited.insert(type->id).second) {
                type = project_state_.facade->query()->data_type(type->element_type);
                if (!type)
                    break;
            }
            if (!type)
                continue;
            const auto type_position = find_identifier(declaration.substr(0, *name_position), type->name);
            if (!type_position)
                continue;
            entries.push_back(
                object({{"range", source_range(line, static_cast<std::uint32_t>(*type_position), line,
                                               static_cast<std::uint32_t>(*type_position + type->name.size()))},
                        {"entityType", "global"},
                        {"entityId", id},
                        {"name", symbol.name},
                        {"typeId", type_id},
                        {"typeKind", type_wire_kind(outer_type_kind)},
                        {"editTarget", "type"}}));
            // Keep the referenced type identity separate from the global's editable type token for navigation.
            entries.push_back(
                object({{"range", source_range(line, static_cast<std::uint32_t>(*type_position), line,
                                               static_cast<std::uint32_t>(*type_position + type->name.size()))},
                        {"entityType", "type"},
                        {"entityId", type->id},
                        {"name", type->name},
                        {"typeId", type_id}}));
        }
        return entries;
    }

    /// Collects stable global declarations from cached artifacts, or decompiles the full inventory for sync operations.
    /// @param cached_only When true, skip functions without an artifact so startup lookup never schedules
    /// decompilation.
    [[nodiscard]] std::map<std::string, GeneratedGlobalSymbol>
    collect_generated_global_symbols(bool cached_only = false) const {
        std::map<std::string, GeneratedGlobalSymbol> symbols;
        for (const auto& function : query_state_.functions) {
            // PE placeholders remain queryable but cannot contribute references to generated globals until a body exists.
            if (!source::GeneratedSourceRepository::is_source_generatable(function))
                continue;
            const GeneratedFunctionArtifact* artifact{};
            if (cached_only) {
                artifact = source_state_.repository.find_artifact(source_artifact_cache_key(function));
                if (artifact == nullptr)
                    continue;
            } else {
                artifact = &generated_function_artifact(function);
            }
            for (const auto& source_symbol : artifact->globals) {
                auto symbol = source_symbol;
                if (const auto type = source_state_.global_type_overrides.find(symbol.id);
                    type != source_state_.global_type_overrides.end())
                    symbol.type_id = type->second;
                else if (symbol.type_id.empty())
                    symbol.type_id = primitive_global_type_id(symbol.size);
                const auto [existing, inserted] = symbols.try_emplace(symbol.id, std::move(symbol));
                if (!inserted) {
                    if (const auto type = source_state_.global_type_overrides.find(source_symbol.id);
                        type != source_state_.global_type_overrides.end())
                        existing->second.type_id = type->second;
                    else if (!source_symbol.type_id.empty())
                        existing->second.type_id = source_symbol.type_id;
                }
            }
        }
        return symbols;
    }

    /// Converts a half-open source range into the wire representation shared by
    /// the extension host and WebView.
    /// @param start_line One-based starting line of the source range.
    /// @param start_character Zero-based starting character within the source line.
    /// @param end_line One-based ending line of the source range.
    /// @param end_character Zero-based ending character within the source line.
    [[nodiscard]] static JsonValue source_range(std::uint32_t start_line, std::uint32_t start_character,
                                                std::uint32_t end_line, std::uint32_t end_character) {
        return object({{"startLine", static_cast<std::int64_t>(start_line)},
                       {"startCharacter", static_cast<std::int64_t>(start_character)},
                       {"endLine", static_cast<std::int64_t>(end_line)},
                       {"endCharacter", static_cast<std::int64_t>(end_character)}});
    }

    /// Renders editable function and parameter documentation as stable single-line C++ comments.
    /// @param signature Function signature to assign or inspect.
    [[nodiscard]] static std::string function_comment_text(const core::FunctionSignature& signature) {
        /// Replaces source line breaks so one model comment always occupies one generated line.
        const auto single_line = [](std::string_view value) {
            std::string result{value};
            for (auto& character : result)
                if (character == '\r' || character == '\n')
                    character = ' ';
            return result;
        };
        std::string result;
        if (!signature.comment.empty())
            result += "// Function comment: " + single_line(signature.comment) + "\n";
        for (const auto& parameter : signature.parameters)
            if (!parameter.comment.empty())
                result += "// Parameter comment (" + parameter.name + "): " + single_line(parameter.comment) + "\n";
        return result;
    }

    /// Adds exact comment-line source-map targets for function and parameter comment editing.
    /// @param entries Entries to serialize, compare, or retrieve from the collection.
    /// @param function Function identity or snapshot to process.
    /// @param signature Function signature to assign or inspect.
    /// @param source Source text to inspect or transform.
    void append_function_comment_entries(JsonValue::Array& entries, const core::FunctionSnapshot& function,
                                         const core::FunctionSignature& signature, std::string_view source) const {
        /// Adds one exact generated comment range with the identity used by source/setComment.
        const auto append = [&](std::string line, std::string_view entity_type, std::string_view entity_id,
                                std::string_view name, std::string_view comment, std::size_t& search_start) {
            for (auto& character : line)
                if (character == '\r' || character == '\n')
                    character = ' ';
            const auto offset = source.find(line, search_start);
            if (offset == std::string_view::npos)
                return;
            search_start = offset + line.size();
            const auto [start_line, start_character] = source_position(source, offset);
            const auto [end_line, end_character] = source_position(source, offset + line.size());
            entries.push_back(object({{"range", source_range(start_line, start_character, end_line, end_character)},
                                      {"entityType", std::string{entity_type}},
                                      {"entityId", std::string{entity_id}},
                                      {"name", std::string{name}},
                                      {"editTarget", "comment"},
                                      {"comment", std::string{comment}}}));
        };
        std::size_t search_start = 0;
        if (!signature.comment.empty())
            append("// Function comment: " + signature.comment, "function", function.key.entity.value(), function.name,
                   signature.comment, search_start);
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            const auto& parameter = signature.parameters[index];
            if (parameter.comment.empty())
                continue;
            const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
            append("// Parameter comment (" + parameter.name + "): " + parameter.comment, "parameter", parameter_id,
                   parameter.name, parameter.comment, search_start);
        }
    }

    /// Replaces identifier tokens without changing strings or longer names.
    /// @param source Source text to inspect or transform.
    /// @param old_name Current name to replace.
    /// @param new_name Replacement name to assign.
    [[nodiscard]] static std::string replace_identifier(std::string source, std::string_view old_name,
                                                        std::string_view new_name) {
        if (old_name.empty() || old_name == new_name)
            return source;
        std::size_t cursor = 0;
        while ((cursor = source.find(old_name, cursor)) != std::string::npos) {
            const auto is_identifier = [](char character) {
                return std::isalnum(static_cast<unsigned char>(character)) || character == '_';
            };
            const bool left_boundary = cursor == 0 || !is_identifier(source[cursor - 1]);
            const auto end = cursor + old_name.size();
            const bool right_boundary = end == source.size() || !is_identifier(source[end]);
            if (left_boundary && right_boundary) {
                source.replace(cursor, old_name.size(), new_name);
                cursor += new_name.size();
            } else {
                cursor = end;
            }
        }
        return source;
    }

    /// Returns a stable per-function cache key; source mutations erase or invalidate the affected cached entries.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] std::string source_artifact_cache_key(const core::FunctionSnapshot& function) const {
        return function.key.entity.value() + ":source";
    }

    /// Finds the closest earlier comparison instruction for a conditional branch at one address.
    /// The lookup borrows query indexes protected by the backend request lock and returns a wire-formatted address.
    /// @param function Function identity or snapshot to process.
    /// @param address Address of the instruction whose preceding branch is inspected.
    [[nodiscard]] std::optional<std::string> preceding_branch_condition_address(const core::FunctionSnapshot& function,
                                                                                std::uint64_t address) const {
        const auto current =
            query_state_.instruction_index_by_address.find(core::Address{function.key.entry.space, address});
        if (current == query_state_.instruction_index_by_address.end())
            return std::nullopt;
        const auto& branch = query_state_.instructions[current->second];
        if (!branch.mnemonic.starts_with("J") && !branch.mnemonic.starts_with("B"))
            return std::nullopt;
        const auto function_index = query_state_.function_index_by_entry.find(function.key.entry);
        if (function_index == query_state_.function_index_by_entry.end())
            return std::nullopt;
        std::optional<std::size_t> previous;
        for (const auto instruction_index : query_state_.function_instruction_indices[function_index->second]) {
            const auto& candidate = query_state_.instructions[instruction_index];
            if (candidate.key.address.offset < address &&
                (candidate.mnemonic == "CMP" || candidate.mnemonic == "TEST" || candidate.mnemonic == "TST") &&
                (!previous || candidate.key.address.offset > query_state_.instructions[*previous].key.address.offset))
                previous = instruction_index;
        }
        if (!previous)
            return std::nullopt;
        return address_string(query_state_.instructions[*previous].key.address);
    }

    /// Returns a cached function artifact, obtaining native decompilation only on a cache miss.
    /// Artifact transformation is delegated to `GeneratedFunctionArtifactBuilder`; cache ownership stays here.
    /// @param cache_hit Optionally receives whether this lookup returned an existing artifact.
    /// @param function Function identity or snapshot to process.
    /// @param supplied_decompilation Optional precomputed decompilation to reuse for source generation.
    [[nodiscard]] const GeneratedFunctionArtifact&
    generated_function_artifact(const core::FunctionSnapshot& function,
                                const core::Decompilation* supplied_decompilation = nullptr,
                                bool* cache_hit = nullptr) const {
        if (cache_hit != nullptr)
            *cache_hit = false;
        const auto cache_key = source_artifact_cache_key(function);
        if (const auto* cached = source_state_.repository.find_artifact(cache_key); cached != nullptr) {
            if (cache_hit != nullptr)
                *cache_hit = true;
            return *cached;
        }
        if (!project_state_.facade)
            throw RpcError{-32001, "No project is open"};
        std::vector<core::VariableDescription> local_variable_overrides;
        const std::string local_prefix = function.key.entity.value() + ".local.";
        for (const auto& [symbol_id, variable] : source_state_.local_variable_type_bindings)
            if (symbol_id.starts_with(local_prefix))
                local_variable_overrides.push_back(variable);
        const bool requires_native_local_type_overrides = !local_variable_overrides.empty();
        std::optional<core::FunctionSignature> local_type_signature_override;
        if (!function.signature) {
            // A later explicit prototype is authoritative; only use the session snapshot while the model still lacks
            // a canonical ABI so local type locks cannot replace a user's newer signature.
            if (const auto preserved = source_state_.local_type_signature_overrides.find(function.key.entity.value());
                preserved != source_state_.local_type_signature_overrides.end())
                local_type_signature_override = preserved->second;
        }
        const core::Decompilation* result = supplied_decompilation;
        std::optional<core::Decompilation> owned_decompilation;
        if (!result || requires_native_local_type_overrides) {
            // Batch callers do not yet carry per-function source overlays, so an edited local gets one request-local
            // native pass instead of reusing output that predates its type lock.
            auto task = project_state_.facade->decompile(function.key, core::contracts::WorkPriority::interactive, false,
                                                          std::move(local_variable_overrides),
                                                          std::move(local_type_signature_override));
            if (!task.valid())
                throw RpcError{-32001, "Decompiler task could not be queued for " + function.key.entity.value()};
            auto decompiled = task.get();
            if (!decompiled)
                throw RpcError{-32001, "Decompiler failed for " + function.key.entity.value() + ": " +
                                           decompiled.error().message};
            owned_decompilation.emplace(std::move(*decompiled));
            result = &*owned_decompilation;
        }

        const auto query = project_state_.facade->query();
        const auto data_types = query->data_types();
        const auto data_objects = query->data_objects();
        const auto symbols = query->symbols();
        const source::GeneratedFunctionArtifactBuildContext context{
            .data_types = std::span<const core::DataTypeDescriptor>{data_types},
            .data_objects = std::span<const core::DataObject>{data_objects},
            .symbols = std::span<const core::Symbol>{symbols},
            .variable_renames = source_state_.variable_renames,
            .global_renames = source_state_.global_renames,
            .function_renames = source_state_.function_renames,
            .global_type_overrides = source_state_.global_type_overrides,
            .local_type_overrides = source_state_.local_type_overrides,
            .local_variable_type_bindings = source_state_.local_variable_type_bindings,
            .global_symbol_names = source_state_.global_symbol_names,
            .parameter_symbol_names = source_state_.parameter_symbol_names,
            .local_symbol_names = source_state_.local_symbol_names,
            .signature_for_source =
                [this](const auto& target, std::string_view source_text) {
                    return function_signature_for_source(target, source_text);
                },
            .render_function_declaration =
                [this](const auto& target, std::string_view source_text, const auto& signature) {
                    return source::GeneratedSourceTextBuilder::render_function_declaration(
                        target, source_text, signature, generated_source_text_context());
                },
            .type_name = [this](std::string_view type_id) { return type_name_for_id(type_id); },
            .called_functions = [this](const auto& target) { return called_functions(target); },
            .function_source_relative_path =
                [](const auto& target, std::string_view extension) {
                    return GeneratedSourceRepository::function_source_relative_path(target, extension);
                },
            .function_source_name =
                [](const auto& target) { return GeneratedSourceRepository::function_source_name(target); },
            .preceding_branch_condition_address =
                [this](const auto& target, std::uint64_t address) {
                    return preceding_branch_condition_address(target, address);
                },
            .append_declaration_entries =
                [this](auto& entries, const auto& target, const auto& signature, std::string_view source_text,
                       std::size_t search_start) {
                    if (signature)
                        append_function_comment_entries(entries, target, *signature, source_text);
                    append_function_prototype_name_entry(entries, target, source_text, search_start);
                    append_function_signature_type_entries(entries, target, source_text, signature, search_start, true);
                    append_function_prototype_range_entry(entries, target, source_text, search_start);
                }};
        auto artifact = source::GeneratedFunctionArtifactBuilder::build(function, *result, context);
        return source_state_.repository.get_or_create_artifact(cache_key, [&] { return std::move(artifact); });
    }

    /// Adds exact declaration-token source-map entries so generated C++ parameter names resolve to stable IDs.
    /// @param entries Source-map entries to extend; this method appends one entry for each mapped parameter name.
    /// @param function Function that owns the parameter identities.
    /// @param source Generated declaration text used to calculate the token ranges.
    /// @param signature Signature whose parameter order and types define stable ordinal IDs.
    void append_function_parameter_name_entries(JsonValue::Array& entries, const core::FunctionSnapshot& function,
                                                std::string_view source,
                                                const std::optional<core::FunctionSignature>& signature) const {
        if (!signature || signature->parameters.empty())
            return;
        const auto name_offset = source.find(function.name);
        if (name_offset == std::string_view::npos)
            return;
        const auto open = source.find('(', name_offset + function.name.size());
        const auto close = open == std::string_view::npos ? std::string_view::npos : source.find(')', open + 1U);
        if (open == std::string_view::npos || close == std::string_view::npos)
            return;

        auto segment_start = open + 1U;
        for (std::size_t index = 0; index < signature->parameters.size(); ++index) {
            const auto comma = source.find(',', segment_start);
            const auto segment_end = comma == std::string_view::npos || comma > close ? close : comma;
            const auto segment = source.substr(segment_start, segment_end - segment_start);
            const auto& parameter = signature->parameters[index];
            const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
            const auto rename = source_state_.variable_renames.find(parameter_id);
            const auto& effective_name =
                rename == source_state_.variable_renames.end() ? parameter.name : rename->second.second;
            if (const auto name_position = find_identifier(segment, effective_name)) {
                const auto [start_line, start_character] = source_position(source, segment_start + *name_position);
                const auto [end_line, end_character] =
                    source_position(source, segment_start + *name_position + effective_name.size());
                entries.push_back(object({{"range", source_range(start_line, start_character, end_line, end_character)},
                                          {"entityType", "parameter"},
                                          {"entityId", parameter_id},
                                          {"name", effective_name},
                                          {"typeId", parameter.type.value()},
                                          {"ownerTypeId", function.key.entity.value()}}));
            }
            segment_start = segment_end + 1U;
        }
    }

    /// Produces the readonly declaration header corresponding to one generated function implementation.
    /// @param function Function identity or snapshot to process.
    /// @param source Source text to inspect or transform.
    /// @param signature Function signature to assign or inspect.
    [[nodiscard]] std::string generated_function_header(const core::FunctionSnapshot& function, std::string_view source,
                                                        const std::optional<core::FunctionSignature>& signature) const {
        return source::GeneratedSourceTextBuilder::render_function_header(function, source, signature,
                                                                          generated_source_text_context());
    }

    /// Creates a source-map DTO for a known function document without searching every function path.
    /// @param function Function identity or snapshot to process.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param include_high_pcode_source_nodes Whether the response includes source-node mappings for high P-code.
    [[nodiscard]] JsonValue generated_function_source_map(const core::FunctionSnapshot& function, std::string_view path,
                                                          bool include_high_pcode_source_nodes = false) const {
        JsonValue::Array entries;
        JsonValue::Array mappings;
        JsonValue::Array coverage_mappings;
        const auto& artifact = generated_function_artifact(function);
        if (std::filesystem::path(path).extension() == ".h") {
            const auto header = generated_function_header(function, artifact.source, artifact.signature);
            const auto comments = artifact.signature ? function_comment_text(*artifact.signature) : std::string{};
            const auto comments_offset = comments.empty() ? std::string::npos : header.find(comments);
            const auto declaration_search_start =
                comments_offset == std::string::npos ? 0U : comments_offset + comments.size();
            if (artifact.signature) {
                append_function_comment_entries(entries, function, *artifact.signature, header);
            }
            append_function_prototype_name_entry(entries, function, header, declaration_search_start);
            append_function_signature_type_entries(entries, function, header, artifact.signature,
                                                   declaration_search_start, true);
            append_function_prototype_range_entry(entries, function, header, declaration_search_start);
        } else {
            entries = artifact.entries;
            // Refresh the declaration parameter ranges from the signature snapshot as a stable F2 fallback.
            append_function_parameter_name_entries(entries, function, artifact.source,
                                                   artifact.signature ? artifact.signature : function.signature);
            mappings = artifact.instruction_mappings;
            coverage_mappings = artifact.instruction_coverage_mappings;
        }
        JsonValue::Object response{{"documentPath", std::string{path}},
                                   {"sourceVersion", static_cast<std::int64_t>(source_version())},
                                   {"entries", std::move(entries)},
                                   {"instructionMappings", std::move(mappings)},
                                   {"instructionCoverageMappings", std::move(coverage_mappings)}};
        if (include_high_pcode_source_nodes && std::filesystem::path(path).extension() == ".cpp")
            response.emplace("highPcodeSourceNodes", artifact.high_pcode_source_nodes);
        return JsonValue{std::move(response)};
    }

    /// Builds one source-map response through the source-mapping service while borrowing canonical project snapshots.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue source_map(const JsonValue& params) const {
        const auto path = required_string(params, "documentPath");
        const auto* include_high_pcode_source_nodes = params.find("includeHighPcodeSourceNodes");
        if (include_high_pcode_source_nodes != nullptr && !include_high_pcode_source_nodes->is_boolean())
            throw RpcError{-32602, "includeHighPcodeSourceNodes must be boolean"};

        const auto query = project_state_.facade ? project_state_.facade->query() : nullptr;
        const auto data_type_files = query ? query->data_type_files() : std::vector<core::DataTypeFileBinding>{};
        const source::SourceMappingContext context{
            .project_root = project_state_.descriptor.rootPath,
            .source_version = source_version(),
            .project_open = query != nullptr,
            .data_type_files = std::span<const core::DataTypeFileBinding>{data_type_files},
            .functions = std::span<const core::FunctionSnapshot>{query_state_.functions},
            .find_type =
                [query](std::string_view type_id) {
                    return query ? query->data_type(type_id) : std::optional<core::DataTypeDescriptor>{};
                },
            .render_type_file =
                [this](const auto& types, std::string_view relative_path) {
                    return generated_type_file(types, relative_path);
                },
            .global_entries =
                [this] {
                    if (source_state_.repository.generated_global_symbols().empty())
                        source_state_.repository.set_generated_global_symbols(collect_generated_global_symbols(true));
                    return generated_global_source_entries(source_state_.repository.generated_global_symbols());
                },
            .function_entries =
                [this](const auto& function, std::string_view document_path, bool include_pcode) {
                    return generated_function_source_map(function, document_path, include_pcode);
                }};
        return source::SourceMappingService::map(
            path, include_high_pcode_source_nodes != nullptr && include_high_pcode_source_nodes->boolean(), context);
    }
    /// Builds source resolution from canonical snapshots and narrow generation/mapping callbacks.
    [[nodiscard]] SourceResolutionService source_resolution_service() {
        return SourceResolutionService{SourceResolutionContext{
            .query = project_state_.facade ? project_state_.facade->query() : nullptr,
            .functions = query_state_.functions,
            .instruction_index_by_address = query_state_.instruction_index_by_address,
            .function_instruction_indices = query_state_.function_instruction_indices,
            .project_root = project_state_.descriptor.rootPath,
            .parse_address = [](std::string_view address) { return parse_address(address); },
            .address_string = [](const core::Address& address) { return address_string(address); },
            .generated_function_artifact = [this](const core::FunctionSnapshot& function)
                -> const GeneratedFunctionArtifact& { return generated_function_artifact(function); },
            .source_map =
                [this](std::string_view path) { return source_map(object({{"documentPath", std::string{path}}})); },
            .render_type_file = [this](const std::vector<core::DataTypeDescriptor>& types,
                                       std::string_view path) { return generated_type_file(types, path); },
            .type_wire_kind = [](core::DataTypeKind kind) { return type_wire_kind(kind); },
            .source_type_spelling = [this](std::string_view id) { return source_type_spelling_for_id(id); }}};
    }

    /// Uses a signature preserved before a local type edit, or recovers one from generated C when analysis has not
    /// projected it yet.
    /// @param function Function identity or snapshot to process.
    /// @param source Source text to inspect or transform.
    /// @return The preserved or recovered function ABI, or no value when no usable prototype exists.
    [[nodiscard]] std::optional<core::FunctionSignature>
    function_signature_for_source(const core::FunctionSnapshot& function, std::string_view source) const {
        if (function.signature)
            return function.signature;
        if (const auto preserved = source_state_.local_type_signature_overrides.find(function.key.entity.value());
            preserved != source_state_.local_type_signature_overrides.end()) {
            auto signature = preserved->second;
            for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
                const auto symbol_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                if (const auto rename = source_state_.variable_renames.find(symbol_id);
                    rename != source_state_.variable_renames.end())
                    signature.parameters[index].name = rename->second.second;
            }
            return signature;
        }
        if (!project_state_.facade || source.empty())
            return std::nullopt;

        // The native decompiler can retain an address-derived token such as `FUN_...`
        // after a user rename, so recover the declarator from its body boundary instead
        // of assuming the current analysis name appears in generated C.
        const auto body_open = source.find('{');
        if (body_open == std::string_view::npos)
            return std::nullopt;
        const auto close = source.rfind(')', body_open);
        if (close == std::string_view::npos)
            return std::nullopt;
        std::size_t open = std::string_view::npos;
        std::size_t parenthesis_depth = 0;
        for (auto cursor = close + 1U; cursor > 0U;) {
            const auto character = source[--cursor];
            if (character == ')')
                ++parenthesis_depth;
            else if (character == '(' && --parenthesis_depth == 0U) {
                open = cursor;
                break;
            }
        }
        if (open == std::string_view::npos)
            return std::nullopt;
        auto name_end = open;
        while (name_end > 0U && std::isspace(static_cast<unsigned char>(source[name_end - 1U])))
            --name_end;
        auto name_offset = name_end;
        while (name_offset > 0U) {
            const auto character = static_cast<unsigned char>(source[name_offset - 1U]);
            if (!std::isalnum(character) && character != '_' && character != ':' && character != '~')
                break;
            --name_offset;
        }
        if (name_offset == name_end)
            return std::nullopt;
        const auto line_start = source.rfind('\n', name_offset);
        auto return_type =
            std::string(source.substr(line_start == std::string_view::npos ? 0U : line_start + 1U,
                                      name_offset - (line_start == std::string_view::npos ? 0U : line_start + 1U)));
        const auto trim = [](std::string& text) {
            const auto first = text.find_first_not_of(" \t\r\n");
            if (first == std::string::npos) {
                text.clear();
                return;
            }
            const auto last = text.find_last_not_of(" \t\r\n");
            text = text.substr(first, last - first + 1U);
        };
        trim(return_type);
        // Ghidra places convention markers such as `__thiscall` before the result type in some declarations.
        // Remove ABI and storage modifiers before matching the remaining spelling to the project's type table.
        /// Recognizes ABI/storage words that are not part of a return type's canonical spelling.
        /// @param token One whitespace-delimited declaration token preceding the function name.
        /// @return True when the token should be removed before type lookup.
        const auto is_return_declaration_modifier = [](std::string_view token) {
            constexpr std::array modifiers{
                std::string_view{"__cdecl"},      std::string_view{"__stdcall"},   std::string_view{"__fastcall"},
                std::string_view{"__thiscall"},  std::string_view{"__vectorcall"}, std::string_view{"__ptr64"},
                std::string_view{"__unaligned"}, std::string_view{"__restrict"},  std::string_view{"static"},
                std::string_view{"extern"},      std::string_view{"inline"},     std::string_view{"register"},
            };
            return std::ranges::find(modifiers, token) != modifiers.end();
        };
        std::string type_spelling;
        for (std::size_t cursor = 0; cursor < return_type.size();) {
            const auto token_start = return_type.find_first_not_of(" \t\r\n", cursor);
            if (token_start == std::string::npos)
                break;
            const auto token_end = return_type.find_first_of(" \t\r\n", token_start);
            const auto token = std::string_view{return_type}.substr(
                token_start, token_end == std::string::npos ? return_type.size() - token_start : token_end - token_start);
            if (!is_return_declaration_modifier(token)) {
                if (!type_spelling.empty())
                    type_spelling.push_back(' ');
                type_spelling.append(token);
            }
            if (token_end == std::string::npos)
                break;
            cursor = token_end + 1U;
        }
        return_type = std::move(type_spelling);
        const auto normalize = [](std::string_view spelling) {
            std::string normalized;
            for (const auto character : spelling)
                if (!std::isspace(static_cast<unsigned char>(character)))
                    normalized.push_back(character);
            return normalized;
        };
        std::map<std::string, core::DataTypeId> type_ids_by_spelling;
        for (const auto& candidate : project_state_.facade->query()->data_types())
            type_ids_by_spelling.try_emplace(normalize(source_type_spelling_for_id(candidate.id)),
                                             core::DataTypeId{candidate.id});
        const auto resolve_type = [&](std::string_view spelling) -> std::optional<core::DataTypeId> {
            const auto resolved = type_ids_by_spelling.find(normalize(spelling));
            return resolved == type_ids_by_spelling.end() ? std::nullopt
                                                          : std::optional<core::DataTypeId>{resolved->second};
        };
        const auto resolve_return_type = [&](std::string spelling) -> std::optional<core::DataTypeId> {
            while (!spelling.empty()) {
                if (const auto type_id = resolve_type(spelling))
                    return *type_id;
                if (spelling == "void")
                    return core::DataTypeId{"type.void"};
                const auto separator = spelling.find_last_of(" \t");
                if (separator == std::string::npos)
                    break;
                spelling.resize(separator);
                trim(spelling);
            }
            return std::nullopt;
        };
        const auto return_type_id = resolve_return_type(return_type);
        if (!return_type_id)
            return std::nullopt;
        core::FunctionSignature signature;
        signature.return_type = *return_type_id;
        auto cursor = open + 1U;
        std::uint32_t ordinal = 0;
        while (cursor < close) {
            const auto comma = source.find(',', cursor);
            const auto segment_end = comma == std::string_view::npos || comma > close ? close : comma;
            std::string parameter(source.substr(cursor, segment_end - cursor));
            trim(parameter);
            if (!parameter.empty() && parameter != "void") {
                const auto separator = parameter.find_last_of(" \t");
                const auto parameter_name = separator == std::string::npos ? "param_" + std::to_string(ordinal + 1U)
                                                                           : parameter.substr(separator + 1U);
                auto parameter_type = separator == std::string::npos ? parameter : parameter.substr(0, separator);
                trim(parameter_type);
                const auto parameter_type_id = resolve_type(parameter_type);
                if (!parameter_type_id)
                    return std::nullopt;
                signature.parameters.push_back(
                    core::FunctionParameter{parameter_name, *parameter_type_id, {}, ordinal, false});
                ++ordinal;
            }
            if (segment_end == close)
                break;
            cursor = segment_end + 1U;
        }
        return signature;
    }

    /// Resolves the same analyzed-or-decompiled prototype for metadata and snapshot schema preparation.
    /// @param function Canonical analyzed function whose ABI is required by a consumer.
    /// @return Stored signature, recovered signature from decompiler C, or no value when neither is available.
    /// @throws Exceptions propagated by the project's decompiler future when source recovery fails unexpectedly.
    [[nodiscard]] std::optional<core::FunctionSignature>
    effective_function_signature(const core::FunctionSnapshot& function) const {
        if (function.signature || !project_state_.facade)
            return function.signature;
        const auto decompiled = project_state_.facade->decompile(function.key).get();
        if (!decompiled || decompiled->c_source.empty())
            return std::nullopt;
        return function_signature_for_source(function, decompiled->c_source);
    }

    /// Adds the exact function-name token as a prototype-edit target without claiming adjacent tokens.
    /// @param entries Entries to serialize, compare, or retrieve from the collection.
    /// @param function Function identity or snapshot to process.
    /// @param source Source text to inspect or transform.
    /// @param search_start Initial replay position for the search.
    void append_function_prototype_name_entry(JsonValue::Array& entries, const core::FunctionSnapshot& function,
                                              std::string_view source, std::size_t search_start = 0U) const {
        const auto name_offset = source.find(function.name, search_start);
        if (name_offset == std::string_view::npos)
            return;
        const auto [start_line, start_character] = source_position(source, name_offset);
        const auto [end_line, end_character] = source_position(source, name_offset + function.name.size());
        entries.push_back(object({{"range", source_range(start_line, start_character, end_line, end_character)},
                                  {"entityType", "function"},
                                  {"entityId", function.key.entity.value()},
                                  {"name", function.name},
                                  {"editTarget", "prototype"}}));
    }

    /// Adds a fallback prototype target over the declaration after exact parameter/type ranges are recorded.
    /// @param entries Entries to serialize, compare, or retrieve from the collection.
    /// @param function Function identity or snapshot to process.
    /// @param source Source text to inspect or transform.
    /// @param search_start Initial replay position for the search.
    void append_function_prototype_range_entry(JsonValue::Array& entries, const core::FunctionSnapshot& function,
                                               std::string_view source, std::size_t search_start = 0U) const {
        const auto name_offset = source.find(function.name, search_start);
        if (name_offset == std::string_view::npos)
            return;
        const auto line_start = source.rfind('\n', name_offset);
        const auto declaration_start = line_start == std::string_view::npos ? 0U : line_start + 1U;
        const auto open = source.find('(', name_offset + function.name.size());
        const auto close = open == std::string_view::npos ? std::string_view::npos : source.find(')', open + 1U);
        const auto declaration_end =
            close == std::string_view::npos ? std::string_view::npos : source.find_first_of(";{", close + 1U);
        if (declaration_end == std::string_view::npos || declaration_start >= declaration_end)
            return;
        const auto [start_line, start_character] = source_position(source, declaration_start);
        const auto [end_line, end_character] = source_position(source, declaration_end);
        entries.push_back(object({{"range", source_range(start_line, start_character, end_line, end_character)},
                                  {"entityType", "function"},
                                  {"entityId", function.key.entity.value()},
                                  {"name", function.name},
                                  {"editTarget", "prototype"}}));
    }

    /// Converts a byte offset in generated ASCII source to a zero-based line/character pair.
    /// @param source Source text to inspect or transform.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] static std::pair<std::uint32_t, std::uint32_t> source_position(std::string_view source,
                                                                                 std::size_t offset) {
        const auto bounded_offset = std::min(offset, source.size());
        const auto line_start = source.rfind('\n', bounded_offset);
        const auto line = static_cast<std::uint32_t>(std::count(source.begin(), source.begin() + bounded_offset, '\n'));
        const auto character = bounded_offset - (line_start == std::string_view::npos ? 0U : line_start + 1U);
        return {line, static_cast<std::uint32_t>(character)};
    }

    /// Maps generated function return and parameter types, optionally including declaration parameter names.
    /// search_start skips leading implementation includes, while include_parameter_names is used for standalone
    /// headers and function implementations.
    /// @param entries Entries to serialize, compare, or retrieve from the collection.
    /// @param function Function identity or snapshot to process.
    /// @param source Source text to inspect or transform.
    /// @param signature Function signature to assign or inspect.
    /// @param search_start Initial replay position for the search.
    /// @param include_parameter_names Whether parameter names are included in the generated signature type.
    void append_function_signature_type_entries(JsonValue::Array& entries, const core::FunctionSnapshot& function,
                                                std::string_view source,
                                                const std::optional<core::FunctionSignature>& signature,
                                                std::size_t search_start = 0U,
                                                bool include_parameter_names = false) const {
        if (!project_state_.facade || !signature)
            return;
        const auto function_id = function.key.entity.value();
        const auto name_offset = source.find(function.name, search_start);
        if (name_offset == std::string_view::npos)
            return;
        const auto open = source.find('(', name_offset + function.name.size());
        const auto close = open == std::string_view::npos ? std::string_view::npos : source.find(')', open + 1U);
        if (open == std::string_view::npos || close == std::string_view::npos)
            return;

        std::vector<std::size_t> line_starts{0U};
        for (std::size_t offset = 0; offset < source.size(); ++offset)
            if (source[offset] == '\n')
                line_starts.push_back(offset + 1U);
        const auto position = [&line_starts](std::size_t offset) {
            const auto iterator = std::upper_bound(line_starts.begin(), line_starts.end(), offset);
            const auto line = static_cast<std::uint32_t>(std::distance(line_starts.begin(), iterator) - 1);
            return std::pair{line, static_cast<std::uint32_t>(offset - line_starts[line])};
        };
        const auto range_for = [&](std::size_t start, std::size_t end) {
            const auto [start_line, start_character] = position(start);
            const auto [end_line, end_character] = position(end);
            return source_range(start_line, start_character, end_line, end_character);
        };
        const auto type_token = [&](std::string_view type_id) -> std::optional<std::string> {
            if (type_id == "type.void")
                return "void";
            std::set<std::string> visited;
            auto type = project_state_.facade->query()->data_type(type_id);
            while (type && (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) &&
                   visited.insert(type->id).second)
                type = project_state_.facade->query()->data_type(type->element_type);
            if (!type)
                return std::nullopt;
            return type->name;
        };
        const auto make_entry = [&](std::size_t start, std::size_t end, std::string_view type_id,
                                    std::string_view owner_id, std::string_view parameter_id = {},
                                    std::string_view symbol_name = {}) {
            const auto token = type_token(type_id);
            if (!token)
                return;
            auto entry = object({{"range", range_for(start, end)},
                                 {"entityType", "type"},
                                 {"entityId", std::string{type_id}},
                                 {"name", symbol_name.empty() ? *token : std::string{symbol_name}},
                                 {"typeId", std::string{type_id}},
                                 {"ownerTypeId", std::string{owner_id}},
                                 {"editTarget", "type"}})
                             .object();
            if (!parameter_id.empty())
                entry.emplace("fieldId", std::string{parameter_id});
            entries.emplace_back(JsonValue{std::move(entry)});
        };

        const auto declaration_start = source.rfind('\n', name_offset);
        const auto return_start = declaration_start == std::string_view::npos ? 0U : declaration_start + 1U;
        const auto return_type = type_token(signature->return_type.value());
        if (return_type) {
            const auto declaration_prefix = source.substr(return_start, name_offset - return_start);
            if (const auto token_start = find_identifier(declaration_prefix, *return_type))
                make_entry(return_start + *token_start, return_start + *token_start + return_type->size(),
                           signature->return_type.value(), function_id, {}, *return_type);
        }

        auto segment_start = open + 1U;
        for (std::size_t index = 0; index < signature->parameters.size(); ++index) {
            const auto& parameter = signature->parameters[index];
            const auto comma = source.find(',', segment_start);
            const auto segment_end = comma == std::string_view::npos || comma > close ? close : comma;
            const auto segment = source.substr(segment_start, segment_end - segment_start);
            const auto name_position = find_identifier(segment, parameter.name);
            const auto token = type_token(parameter.type.value());
            const auto parameter_id = function_id + ".parameter." + std::to_string(index);
            if (include_parameter_names && name_position) {
                entries.push_back(object({{"range", range_for(segment_start + *name_position,
                                                              segment_start + *name_position + parameter.name.size())},
                                          {"entityType", "parameter"},
                                          {"entityId", parameter_id},
                                          {"name", parameter.name},
                                          {"typeId", parameter.type.value()},
                                          {"ownerTypeId", function_id}}));
            }
            if (name_position && token) {
                if (const auto type_position = find_identifier(segment.substr(0, *name_position), *token)) {
                    make_entry(segment_start + *type_position, segment_start + *type_position + token->size(),
                               parameter.type.value(), function_id, parameter_id, parameter.name);
                }
            }
            segment_start = segment_end + 1U;
        }
    }

    /// Materializes only the requested analyzed function so a listing click does not wait for the full source tree.
    /// @param params JSON-RPC request containing the stable function `entityId`.
    /// @return Mutation-shaped paths for the generated function implementation and declaration header.
    /// @throws RpcError when the project is unanalyzed, the function is unknown, or either file cannot be written.
    [[nodiscard]] JsonValue refresh_source_entity(const JsonValue& params) {
        const auto entity_id = required_string(params, "entityId");
        const auto function = std::ranges::find(
            query_state_.functions, entity_id,
            [](const core::FunctionSnapshot& candidate) { return candidate.key.entity.value(); });
        if (function == query_state_.functions.end())
            return source_mutation(params, "refresh");
        if (!project_state_.facade || !project_state_.analyzed)
            throw RpcError{-32001, "Analyze the project before generating function source."};

        telemetry::Span span{"source.function.materialize", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.materialization.scope", "single_function");
        try {
            // A targeted editor request uses the interactive decompiler path and publishes this function immediately;
            // the project-wide source worker may continue filling the rest of the tree at background priority.
            const auto& artifact = generated_function_artifact(*function);
            const auto generated_root = std::filesystem::path{project_state_.descriptor.rootPath} / "recode";
            const auto source_relative =
                source::GeneratedSourceRepository::function_source_relative_path(*function, ".cpp");
            const auto header_relative =
                source::GeneratedSourceRepository::function_source_relative_path(*function, ".h");
            const auto source_path = generated_root / source_relative;
            const auto header_path = generated_root / header_relative;
            std::error_code source_error;
            source::GeneratedSourceRepository::write_generated(source_path, artifact.source, source_error);
            if (source_error)
                throw RpcError{-32001, "Unable to materialize generated function source: " + source_error.message()};
            std::error_code header_error;
            source::GeneratedSourceRepository::write_generated(
                header_path, generated_function_header(*function, artifact.source, artifact.signature), header_error);
            if (header_error)
                throw RpcError{-32001, "Unable to materialize generated function header: " + header_error.message()};

            source_state_.materialized_function_ids.insert(entity_id);
            span.attribute("recode.source.materialization.file_count", std::int64_t{2});
            span.result("materialized");
            telemetry::log(telemetry::Severity::info, "source",
                           "Generated source for one selected function is ready",
                           std::array{telemetry::Field{"recode.source.materialization.scope",
                                                       std::string{"single_function"}},
                                      telemetry::Field{"recode.source.materialization.file_count",
                                                       std::int64_t{2}}});
            return object({{"entityId", entity_id},
                           {"changedFiles", JsonValue::Array{source_relative.generic_string(),
                                                             header_relative.generic_string()}},
                           {"removedFiles", JsonValue::Array{}},
                           {"invalidatedFiles", JsonValue::Array{}},
                           {"sourceVersion", static_cast<std::int64_t>(source_version())}});
        } catch (const std::exception&) {
            span.fail("Selected function source could not be materialized");
            throw;
        }
    }

    /// Builds a lock-scoped context and delegates generated-source edits to the mutation coordinator.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param operation P-code operation or JSON operation value to inspect.
    [[nodiscard]] JsonValue source_mutation(const JsonValue& params, std::string_view operation) {
        return source::SourceMutationCoordinator::apply(
            params, operation,
            source::SourceMutationContext{
                .facade = project_state_.facade,
                .project_id = project_state_.descriptor.id,
                .functions = query_state_.functions,
                .variable_renames = source_state_.variable_renames,
                .global_renames = source_state_.global_renames,
                .function_renames = source_state_.function_renames,
                .global_symbol_names = source_state_.global_symbol_names,
                .parameter_symbol_names = source_state_.parameter_symbol_names,
                .local_symbol_names = source_state_.local_symbol_names,
                .global_type_overrides = source_state_.global_type_overrides,
                .local_type_overrides = source_state_.local_type_overrides,
                .local_variable_type_bindings = source_state_.local_variable_type_bindings,
                .local_type_signature_overrides = source_state_.local_type_signature_overrides,
                .source_revision = source_state_.source_revision,
                .repository = source_state_.repository,
                .refresh_model = [this](bool preserve_source_artifacts) { refresh_model(preserve_source_artifacts); },
                .invalidate_function_source_artifacts =
                    [this](std::string_view function_id) { invalidate_function_source_artifacts(function_id); },
                .materialize_function_source = [this](std::string_view function_id) {
                    // Local type edits must publish their affected function without waiting for the project worker.
                    return refresh_source_entity(object({{"entityId", std::string{function_id}}}));
                },
                .generated_function_artifact = [this](const auto& function) -> const GeneratedFunctionArtifact& {
                    return generated_function_artifact(function);
                },
                .function_signature_for_source =
                    [this](const auto& function, std::string_view source_text) {
                        return function_signature_for_source(function, source_text);
                    },
                .build_type_mutation_result =
                    [this](std::string entity_id, std::uint64_t revision, std::string affected_type_id) {
                        return type_mutation_result(std::move(entity_id), revision, std::move(affected_type_id));
                    },
                .integer_bitfield_type_width =
                    [this](std::string_view type_id, std::set<std::string>& active_types) {
                        return type_rpc_service().integer_bitfield_type_width(type_id, active_types);
                    },
                .source_version = [this] { return source_version(); },
                .source_tree = [this] { return source_tree(); },
                .source_artifact_cache_key =
                    [this](const auto& function) { return source_artifact_cache_key(function); },
                .find_identifier = [](std::string_view text, std::string_view identifier,
                                      std::size_t start) { return find_identifier(text, identifier, start); }});
    }
    /// Converts a canonical type kind to the frontend wire spelling.
    /// @param kind Data-type category to serialize for the RPC response.
    [[nodiscard]] static std::string type_wire_kind(core::DataTypeKind kind) {
        return TypeRendering::wire_kind(kind);
    }

    /// Finds one complete identifier token without matching a substring inside another identifier.
    /// @param line Source line or log line to process.
    /// @param token Cancellation token or authentication token associated with the operation.
    /// @param start The start input used to identify or retrieve the requested value.
    [[nodiscard]] static std::optional<std::size_t> find_identifier(std::string_view line, std::string_view token,
                                                                    std::size_t start = 0) {
        return TypeRendering::find_identifier(line, token, start);
    }

    /// Resolves a stable data-type ID to the unparenthesized spelling emitted in generated source.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] std::string source_type_spelling_for_id(std::string_view id) const {
        const auto resolver = [this](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
            return project_state_.facade ? project_state_.facade->query()->data_type(type_id) : std::nullopt;
        };
        return TypeRendering::source_spelling(id, resolver);
    }

    /// Produces a valid C++ declarator for arrays and pointers while preserving the caller's stable source name.
    /// @param id Stable ID of the data type being declared.
    /// @param declarator Name or abstract declarator to place in the generated declaration.
    /// @return A C++ declaration such as `uint32_t values[4]` or `uint32_t (*pointer)[4]`.
    [[nodiscard]] std::string source_type_declaration_for_id(std::string_view id, std::string declarator) const {
        const auto resolver = [this](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
            return project_state_.facade ? project_state_.facade->query()->data_type(type_id) : std::nullopt;
        };
        return TypeRendering::source_declaration(id, std::move(declarator), resolver);
    }

    /// Resolves a stable data-type ID to the complete C++ spelling used by DTOs.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] std::string type_name_for_id(std::string_view id) const {
        const auto resolver = [this](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
            return project_state_.facade ? project_state_.facade->query()->data_type(type_id) : std::nullopt;
        };
        return TypeRendering::display_name(id, resolver);
    }

    /// Converts a canonical generated-file binding to its complete wire DTO.
    /// Builds the type service with the current project and narrow rendering/source-tree callbacks.
    [[nodiscard]] TypeRpcService type_rpc_service() {
        return TypeRpcService{TypeRpcContext{
            project_state_.facade, project_state_.descriptor.rootPath, listing_state_.marker_sequence,
            [this](std::string_view id) { return type_name_for_id(id); },
            [this](std::string_view id) { return entity_last_modified(id); }, [this] { return source_tree(); },
            [this](std::string_view id) { invalidate_function_source_artifacts_for_type(id); }}};
    }

    /// Shapes source-mutation responses through the type service's shared impact and DTO mapping.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    /// @param revision Project revision associated with the requested operation.
    /// @param affected_type_id Stable identity of the data type affected by the mutation.
    [[nodiscard]] JsonValue type_mutation_result(std::string entity_id, std::uint64_t revision,
                                                 std::string affected_type_id = {}) {
        return type_rpc_service().type_mutation_result(std::move(entity_id), revision, std::move(affected_type_id));
    }

    /// Validates an image ID parameter against the loaded image.
    /// @param params JSON-RPC parameter object supplied by the caller.
    void validate_image(const JsonValue& params) const {
        if (required_string(params, "imageId") != query_state_.image_id)
            throw RpcError{-32602, "Unknown image ID"};
    }

    /// Lowercases ASCII search text deterministically.
    /// @param value ASCII search text to normalize to lowercase.
    [[nodiscard]] static std::string lower(std::string value) {
        std::ranges::transform(value, value.begin(),
                               [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        return value;
    }

    /// Returns the first projected instruction address or zero for an empty image.
    [[nodiscard]] std::string first_address() const {
        return query_state_.listing_rows.empty()
                   ? "0x0"
                   : address_string(listing_row_address(query_state_.listing_rows.front(), query_state_.functions,
                                                        query_state_.instructions, query_state_.symbols));
    }

    /// Returns the last projected instruction address or zero for an empty image.
    [[nodiscard]] std::string last_address() const {
        return query_state_.listing_rows.empty()
                   ? "0x0"
                   : address_string(listing_row_address(query_state_.listing_rows.back(), query_state_.functions,
                                                        query_state_.instructions, query_state_.symbols));
    }

    /// Returns a monotonic generated-source version that advances for canonical project revisions and process-local
    /// source overlays. Adding the local counter ensures an overlay still invalidates the manifest when the project
    /// already has a numerically larger persisted revision.
    [[nodiscard]] std::uint64_t source_version() const {
        const auto canonical =
            project_state_.facade ? project_state_.facade->query()->current_revision().value : std::uint64_t{};
        const auto maximum = std::numeric_limits<std::uint64_t>::max();
        if (source_state_.source_revision > maximum - canonical)
            return maximum;
        return canonical + source_state_.source_revision;
    }

    /// Stores the frontend project identity while the runtime facade owns project resources.
    struct Descriptor final {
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
        /// Whether initial analysis has completed for the current project revision.
        bool analysisComplete{};
    };

    /// Groups project lifecycle values that are replaced or cleared together after open and close transitions.
    struct ProjectLifecycleState final {
        /// Public API facade through which project operations are invoked.
        std::shared_ptr<api::ProjectFacade> facade;
        /// Analyzer metadata used to select and schedule the implementation.
        Descriptor descriptor;
        /// Last cleanup diagnostic retained after a project close failure.
        std::string cleanup_error;
        /// Whether the current project has completed its initial analysis pass.
        bool analyzed{};
    };

    /// Keeps canonical query snapshots and their address indexes coherent under the backend request lock.
    struct QueryIndexState final {
        /// Projected function records owned or indexed by this value.
        std::vector<core::FunctionSnapshot> functions;
        /// Decoded instructions that make up the represented function or range.
        std::vector<core::Instruction> instructions;
        /// Canonical symbol snapshots indexed by name and address for RPC queries.
        std::vector<core::Symbol> symbols;
        /// Projected listing rows returned for the requested range.
        std::vector<ListingRow> listing_rows;
        /// Instruction locations indexed for listing lookup.
        std::vector<std::size_t> instruction_positions;
        /// Map from function entry addresses to their positions in the function vector.
        std::map<core::Address, std::size_t> function_index_by_entry;
        /// Map from instruction addresses to their positions in the instruction vector.
        std::map<core::Address, std::size_t> instruction_index_by_address;
        /// Mapping from function identities to their listing instruction positions.
        std::vector<std::vector<std::size_t>> function_instruction_indices;
        /// Identity of the binary image loaded into the project.
        std::string image_id{"no-image"};
        /// Preferred image base recorded for this query index state.
        std::uint64_t preferred_image_base{};
        /// Cached instruction p-code responses indexed by address text.
        mutable std::map<std::string, JsonValue::Array> instruction_pcode_cache;
        /// Cache-key insertion order used to evict the oldest instruction p-code response.
        mutable std::deque<std::string> instruction_pcode_cache_order;
    };

    /// Owns UI-facing listing markers, settings, and stable service timestamps independently of canonical facts.
    struct ListingPresentationState final {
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

    /// Owns process-local naming overlays and generated source artifacts layered over canonical project data.
    struct SourcePresentationState final {
        /// Generated-source repository that owns artifact caching and lookup.
        GeneratedSourceRepository repository;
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
        /// Resolved global names indexed by symbol identity.
        mutable std::map<std::string, std::string> global_symbol_names;
        /// Stable symbol names assigned to function parameters.
        mutable std::map<std::string, std::string> parameter_symbol_names;
        /// Stable symbol names assigned to function locals.
        mutable std::map<std::string, std::string> local_symbol_names;
        /// Revision from which the generated source was produced.
        std::uint64_t source_revision{};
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
        std::set<std::string> materialized_function_ids;
    };

    /// Immutable startup policy for automatic full-source generation.
    source::FunctionGenerationConfiguration function_generation_configuration_;
    /// Shared runtime services used by the project session.
    std::shared_ptr<project::RuntimeCore> runtime_;
    /// Debugger session registry owned by this backend service.
    DebugSessionRegistry debug_sessions_;
    /// Coordinator that owns the active or most recent trace-recording session.
    TraceRecordingCoordinator trace_recording_;
    /// Process-local read-epoch leases shared across temporary per-request RPC service values.
    std::shared_ptr<HypothesisSnapshotLeaseRegistry> hypothesis_snapshot_leases_;
    /// Transport callback for best-effort analysis lifecycle updates.
    std::function<void(JsonValue)> analysis_progress_publisher_;
    /// Current project lifecycle and facade state.
    ProjectLifecycleState project_state_;
    /// Canonical function, instruction, symbol, and address indexes for RPC queries.
    QueryIndexState query_state_;
    /// Frontend listing markers and display settings.
    ListingPresentationState listing_state_;
    /// Generated-source repository and process-local naming overlays.
    SourcePresentationState source_state_;
    /// Mutex that protects the associated mutable state from concurrent access.
    /// Serializes RPC lifecycles while a project transition releases the state mutex to drain background work.
    mutable std::mutex request_mutex_;
    mutable std::mutex mutex_;
    /// Background worker for generated function sources; decompilation runs without the backend request lock.
    std::jthread source_generation_worker_;
};

} // namespace recode::runtime::rpc
