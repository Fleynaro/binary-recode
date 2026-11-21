// Module Purpose: Owns RPC-only snapshot target facts and conservative PE/PDB ABI discovery used by trace snapshot preparation.
// It isolates image identity checks, bounded type recovery, import allowlisting, and runtime-entry resolution from the backend composition root.
export module recode.runtime.rpc.service.snapshot_targets;

import recode.core;
import recode.runtime.rpc.snapshot_abi;
import analyzer_pdb_universal;
import pe_loader;
import std;

export namespace recode::runtime::rpc::service::snapshot_facts {
namespace core = recode::core;


/// Describes canonical analyzed type details needed while the RPC layer builds a snapshot schema.
/// This RPC-only evidence stays separate from core contracts because snapshot schema preparation is its only consumer.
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
    /// Target-function argument whose runtime function pointer supplies an indirect CALL destination.
    std::optional<std::size_t> call_target_parameter_index;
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

}

export namespace recode::runtime::rpc::service::snapshot_targets {
namespace core = recode::core;
namespace pdb_universal = recode::pdb::universal;
namespace runtime_snapshot_abi = recode::runtime::rpc::snapshot_abi;
namespace pe = ::pe;
namespace snapshot_facts = recode::runtime::rpc::service::snapshot_facts;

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

/// Retains the one PE image and matching sibling PDB used by one snapshot RPC request.
/// A request handles one analyzed image, so this cache keeps at most one parsed PE and one parsed PDB alive. It
/// replaces repeated per-target parses without adding a project-wide index or persistent storage.
class SnapshotPdbCatalog final {
public:
    /// Creates an empty lazy catalog bound to the image identity selected by project analysis.
    /// @param binary PE artifact whose embedded CodeView identity selects the only permitted sibling PDB.
    /// @param expected_image_base Preferred base associated with the active project.
    SnapshotPdbCatalog(std::filesystem::path binary, std::uint64_t expected_image_base)
        : binary_(std::move(binary)), expected_image_base_(expected_image_base) {}

    /// Returns the image only after one checked parse confirms the project's preferred image base.
    /// @return Borrowed immutable image, or empty after a missing, invalid, or mismatched PE.
    [[nodiscard]] const pe::LoadedPeImage* image() {
        if (!image_load_attempted_) {
            image_load_attempted_ = true;
            auto loaded = pe::PeLoader::load_file(binary_);
            if (loaded && loaded->optional_header().image_base == expected_image_base_)
                image_.emplace(std::move(*loaded));
        }
        return image_ ? std::addressof(*image_) : nullptr;
    }

    /// Returns the PDB whose RSDS GUID and age exactly match the cached PE image.
    /// @return Borrowed parsed PDB, or empty after one missing, invalid, or mismatched attempt.
    [[nodiscard]] const pdb_universal::PdbFile* pdb() {
        if (pdb_load_attempted_)
            return pdb_ ? std::addressof(*pdb_) : nullptr;
        pdb_load_attempted_ = true;
        const auto* loaded_image = image();
        if (!loaded_image)
            return nullptr;
        const auto code_view_entry = std::ranges::find_if(loaded_image->debug_entries(), [](const auto& entry) {
            return entry.type == pe::DebugType::code_view && entry.code_view && entry.code_view->valid &&
                   entry.code_view->signature == "RSDS" && entry.code_view->identifier.size() == 16U;
        });
        if (code_view_entry == loaded_image->debug_entries().end())
            return nullptr;

        // Use only a sibling PDB selected by the embedded basename; opening an arbitrary path from the PE would turn
        // untrusted debug metadata into an unrestricted local-file read.
        const auto embedded_name = std::filesystem::path{code_view_entry->code_view->path}.filename();
        const auto pdb_path = binary_.parent_path() /
                              (embedded_name.empty() ? binary_.filename().replace_extension(".pdb") : embedded_name);
        std::error_code path_error;
        if (!std::filesystem::is_regular_file(pdb_path, path_error) || path_error)
            return nullptr;
        ++pdb_parse_attempt_count_;
        auto parsed = pdb_universal::PdbReader::parse(pdb_path);
        if (!parsed || parsed->identity.age != code_view_entry->code_view->age ||
            !std::ranges::equal(code_view_entry->code_view->identifier, parsed->identity.guid))
            return nullptr;
        pdb_.emplace(std::move(*parsed));
        return std::addressof(*pdb_);
    }

    /// Reports the bounded number of PE file parses attempted by this request.
    [[nodiscard]] std::size_t image_load_attempt_count() const noexcept {
        return image_load_attempted_ ? 1U : 0U;
    }

    /// Reports the bounded number of matching-PDB parser calls made by this request.
    [[nodiscard]] std::size_t pdb_parse_attempt_count() const noexcept { return pdb_parse_attempt_count_; }

private:
    /// One artifact path shared by every selected target in the RPC request.
    std::filesystem::path binary_;
    /// PE identity expected by the active canonical project view.
    std::uint64_t expected_image_base_{};
    /// Cached parsed image; at most one image is retained until request completion.
    std::optional<pe::LoadedPeImage> image_;
    /// Cached parsed PDB; at most one PDB is retained until request completion.
    std::optional<pdb_universal::PdbFile> pdb_;
    /// Whether the one lazy PE file-load attempt has already run.
    bool image_load_attempted_{};
    /// Whether the one lazy sibling-PDB resolution attempt has already run.
    bool pdb_load_attempted_{};
    /// Count of actual PDB parser calls, excluding missing or identity-mismatched sibling files.
    std::size_t pdb_parse_attempt_count_{};
};

/// Recovers bounded identity-matched same-image function ABIs from the request's cached sibling RSDS PDB.
/// @param catalog Request-scoped PE/PDB catalog bound to the active project image.
/// @param module Stable filename stored in snapshot function identities.
/// @param expected_image_base Preferred image base used by the canonical project view.
/// @param selected_entry Optional exact RVA to recover when only one root signature is needed.
/// @param selected_code_extent Optional output for the selected root's bounded code extent from PDB or PE metadata.
/// @param include_member_receiver Whether to materialize a PDB-sized receiver for a root or resolved direct call.
/// @return Bounded scalar/pointer direct and member call targets; malformed, missing, mismatched, or unsupported
/// records are omitted without changing the project model.
[[nodiscard]] std::vector<snapshot_facts::SnapshotCallTargetFacts>
snapshot_pdb_call_targets(SnapshotPdbCatalog& catalog, const std::string& module,
                          std::uint64_t expected_image_base,
                          std::optional<std::uint64_t> selected_entry = std::nullopt,
                          std::uint32_t* selected_code_extent = nullptr,
                          bool include_member_receiver = false) {
    const auto* image = catalog.image();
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
    const auto* parsed = catalog.pdb();
    if (!parsed)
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

    // Resolve member records first because ordinary aliases cannot express member identity or a hidden receiver.
    for (const auto& symbol : parsed->symbols) {
        if (call_targets.size() == 16384U)
            break;
        const auto member = parsed->member_function_signature(symbol.type_index);
        if (!member || member->class_type.empty() || member->variadic || member->has_this_adjustment)
            continue;
        append_target(symbol, member->return_type, member->parameter_types, member->has_this_pointer,
                      member->this_type);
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
/// @param image Parsed PE image whose import directory supplies the IAT slot and requested DLL/export names.
/// @param expected_image_base Preferred image base used by the canonical analysis view.
/// @return Bounded ABI candidates for supported Kernel32 APIs, or an empty vector when the PE identity is stale.
/// @post Imported identities retain the IAT RVA but no loaded-module name; replay resolves the forwarded export.
[[nodiscard]] std::vector<snapshot_facts::SnapshotCallTargetFacts>
snapshot_kernel_api_import_call_targets(const pe::LoadedPeImage* image, std::uint64_t expected_image_base) {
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
/// @param source_module_name Original input-image basename retained as the project name when a migration staging path
/// renames the copied primary executable.
/// @param relative_entry PE image-relative entry from project analysis.
/// @return Runtime instruction address used for trace breakpoints and invocation discovery.
/// @errors Returns provider errors, resource_mismatch when the image is absent, or invalid_argument for an out-of-image
/// entry or address overflow.
[[nodiscard]] core::Result<core::Address>
resolve_snapshot_runtime_entry(std::span<const core::debugger::Module> modules, std::string_view module_name,
                               std::string_view source_module_name, std::uint64_t relative_entry);

[[nodiscard]] core::Result<core::Address>
resolve_snapshot_runtime_entry(core::contracts::IBaseDebugSession& session, std::string_view module_name,
                               std::string_view source_module_name, std::uint64_t relative_entry) {
    const auto modules = session.modules();
    if (!modules)
        return std::unexpected(modules.error());
    return resolve_snapshot_runtime_entry(std::span<const core::debugger::Module>{*modules}, module_name,
                                          source_module_name, relative_entry);
}

/// Resolves an image-relative function entry against a caller-supplied trace module inventory.
/// This overload keeps migration-alias matching independently testable without constructing a debugger provider.
/// @param modules Modules active at the TTD cursor.
/// @param module_name Stable primary executable basename from the analyzed function identity.
/// @param source_module_name Original source executable basename retained for migrated projects.
/// @param relative_entry PE image-relative function entry.
/// @return The rebased runtime address or a bounded identity/range diagnostic.
[[nodiscard]] core::Result<core::Address>
resolve_snapshot_runtime_entry(std::span<const core::debugger::Module> modules, std::string_view module_name,
                               std::string_view source_module_name, std::uint64_t relative_entry) {
    const auto normalize = [](std::string_view value) {
        std::string name{value};
        std::ranges::replace(name, '\\', '/');
        const auto separator = name.find_last_of('/');
        if (separator != std::string::npos)
            name.erase(0U, separator + 1U);
        std::ranges::transform(name, name.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        return name;
    };
    const auto find_unique = [&](std::string_view name) -> const core::debugger::Module* {
        if (name.empty())
            return nullptr;
        const auto normalized_name = normalize(name);
        const core::debugger::Module* match{};
        for (const auto& candidate : modules) {
            if (normalize(candidate.name) != normalized_name && normalize(candidate.path) != normalized_name)
                continue;
            if (match != nullptr)
                return nullptr;
            match = std::addressof(candidate);
        }
        return match;
    };
    const auto* module = find_unique(module_name);
    if (module == nullptr)
        module = find_unique(source_module_name);
    if (module == nullptr)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                 "The selected executable module is not uniquely loaded in the TTD trace."));
    if (relative_entry >= module->size ||
        relative_entry > std::numeric_limits<std::uint64_t>::max() - module->base.offset)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "The analyzed function entry falls outside the loaded TTD module."));
    return core::Address{module->base.space, module->base.offset + relative_entry};
}


} // namespace recode::runtime::rpc::service::snapshot_targets
