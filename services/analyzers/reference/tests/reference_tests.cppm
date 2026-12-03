module;

#include <gtest/gtest.h>

export module reference_tests;

import analyzer_ascii_strings;
import analyzer_constant_propagation;
import analyzer_create_address_tables;
import analyzer_disassemble_entry_points;
import analyzer_external_entry_references;
import analyzer_function_start_search;
import analyzer_reference;
import analyzer_shared_return_calls;
import analyzer_subroutine_references;
import analyzer_test_support;
import analyzer_x86_constant_reference;
import std;

namespace recode::analyzer::tests {
namespace {

/// Loads the prologue-free late-call fixture used to compare Reference operand gating with Ghidra's Listing references.
/// @return PE-backed analysis context for `test_reference_discovered_calls.exe`.
/// @throws std::runtime_error when the fixture is missing or rejected by the production PE loader.
[[nodiscard]] AnalysisContext load_reference_discovered_calls_fixture() {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "reference" / "tests" / "data" /
                      "test_reference_discovered_calls.exe";
    auto image = pe::PeLoader::load_file(path);
    if (!image) {
        throw std::runtime_error(image.error().message);
    }
    return AnalysisContext(std::move(*image), "x86-64.sla");
}

/// Verifies temporary flow proofs reuse one decoded instruction only inside their immutable analysis context.
TEST(ReferenceFlowDecodeCache, ReusesFlowFactsWithinOneContext) {
    auto context = load_reference_discovered_calls_fixture();
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry.has_value());

    const auto first = context.decode_flow(*entry);
    ASSERT_TRUE(first.has_value()) << first.error().message;
    const auto second = context.decode_flow(*entry);
    ASSERT_TRUE(second.has_value()) << second.error().message;
    EXPECT_EQ(second->address, first->address);
    EXPECT_EQ(second->length, first->length);
    EXPECT_EQ(second->flow.kind, first->flow.kind);
    EXPECT_EQ(second->flow.target, first->flow.target);
    const auto statistics = context.instruction_flow_cache_statistics();
    EXPECT_EQ(statistics.lookups, 2U);
    EXPECT_EQ(statistics.hits, 1U);
    EXPECT_EQ(statistics.misses, 1U);
    EXPECT_EQ(statistics.evictions, 0U);
    EXPECT_EQ(statistics.entries, 1U);
}

/// Finds one null-terminated fixture literal in mapped bytes without depending on a linker-specific address.
/// @param context PE-backed fixture whose mapped memory is searched in readable regions.
/// @param value Visible ASCII bytes to locate; the helper also requires their trailing zero byte.
/// @return Literal start address, or no value if the fixture does not contain the requested bytes.
[[nodiscard]] std::optional<Address> find_reference_fixture_literal(const AnalysisContext& context,
                                                                    std::string_view value) {
    std::vector<std::uint8_t> pattern;
    pattern.reserve(value.size() + 1U);
    for (const unsigned char character : value) {
        pattern.push_back(character);
    }
    pattern.push_back(0U);
    for (const auto& region : context.image().memory_regions()) {
        if (!region.readable || region.size < pattern.size()) {
            continue;
        }
        const auto bytes = context.image().read_memory_window(region.start, region.size);
        if (!bytes) {
            continue;
        }
        const auto found = std::search(bytes->begin(), bytes->end(), pattern.begin(), pattern.end());
        if (found != bytes->end()) {
            return region.start + static_cast<Address>(std::distance(bytes->begin(), found));
        }
    }
    return std::nullopt;
}

/// Reports whether one mapped fixture extent is free of loader and Listing ownership before a test inserts synthetic
/// units into it.
/// @param context PE-backed fixture whose loader-created Data, instructions, and function bodies must be preserved.
/// @param start First byte of the candidate extent.
/// @param size Number of contiguous mapped bytes the synthetic unit will occupy; zero is never a valid extent.
/// @return True only when the full extent is mapped and overlaps no existing Data, instruction, or function body.
[[nodiscard]] bool is_unowned_reference_fixture_extent(const AnalysisContext& context, Address start,
                                                       std::uint32_t size) {
    if (size == 0U || static_cast<std::uint64_t>(size - 1U) > std::numeric_limits<Address>::max() - start) {
        return false;
    }
    const auto region = context.image().find_memory_region(start, size);
    if (!region || region->headers) {
        return false;
    }
    const Address end = start + static_cast<Address>(size - 1U);

    const auto first_data = context.data().lower_bound(start);
    if (first_data != context.data().begin()) {
        const auto& [data_start, data] = *std::prev(first_data);
        if (data.size != 0U && static_cast<std::uint64_t>(data.size - 1U) <=
                                   std::numeric_limits<Address>::max() - data_start &&
            data_start + static_cast<Address>(data.size - 1U) >= start) {
            return false;
        }
    }
    if (first_data != context.data().end() && first_data->first <= end) {
        return false;
    }

    const auto first_instruction = context.instructions().lower_bound(start);
    if (first_instruction != context.instructions().begin()) {
        const auto& [instruction_start, record] = *std::prev(first_instruction);
        const auto length = record.instruction.length;
        if (length != 0U && static_cast<std::uint64_t>(length - 1U) <=
                                 std::numeric_limits<Address>::max() - instruction_start &&
            instruction_start + static_cast<Address>(length - 1U) >= start) {
            return false;
        }
    }
    if (first_instruction != context.instructions().end() && first_instruction->first <= end) {
        return false;
    }

    // Function ownership can exist independently of a currently listed instruction, especially for loader seeds.
    for (Address address = start;; ++address) {
        if (context.function_containing(address) != nullptr) {
            return false;
        }
        if (address == end) {
            break;
        }
    }
    return true;
}

/// Finds mapped readable bytes outside executable memory where a test may place a synthetic source CodeUnit.
/// @param context PE-backed fixture whose imported and analyzer-created Listing units must not be overwritten.
/// @param size Required contiguous byte count for the synthetic source.
/// @return The first fully unowned non-executable extent, or no value when the fixture has no safe gap.
[[nodiscard]] std::optional<Address> find_unowned_reference_fixture_source(const AnalysisContext& context,
                                                                           std::uint32_t size) {
    for (const auto& region : context.image().memory_regions()) {
        if (!region.readable || region.executable || region.headers || region.size < size) {
            continue;
        }
        const Address last_start = region.start + region.size - size;
        for (Address candidate = region.start;; ++candidate) {
            if (is_unowned_reference_fixture_extent(context, candidate, size)) {
                return candidate;
            }
            if (candidate == last_start) {
                break;
            }
        }
    }
    return std::nullopt;
}

/// Loads the relocation-bearing pointer cell used to compare Reference's pointer CodeUnit behavior with Ghidra.
/// @return PE-backed analysis context whose entry reads a single pointer to otherwise unreferenced code.
/// @throws std::runtime_error when the fixture is missing or rejected by the production PE loader.
[[nodiscard]] AnalysisContext load_reference_pointer_cell_fixture() {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "reference" / "tests" / "data" /
                      "test_reference_pointer_cell.exe";
    auto image = pe::PeLoader::load_file(path);
    if (!image) {
        throw std::runtime_error(image.error().message);
    }
    return AnalysisContext(std::move(*image), "x86-64.sla");
}

/// Loads the mixed pointer-table fixture whose code target returns an aligned string from unowned LEA/RET code.
/// @return PE-backed context with relocation metadata for both pointer cells and exported probe data.
/// @throws std::runtime_error when the fixture is missing or rejected by the production PE loader.
[[nodiscard]] AnalysisContext load_reference_unowned_return_pointer_fixture() {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "reference" / "tests" / "data" /
                      "test_reference_unowned_return_pointer.exe";
    auto image = pe::PeLoader::load_file(path);
    if (!image) {
        throw std::runtime_error(image.error().message);
    }
    return AnalysisContext(std::move(*image), "x86-64.sla");
}

/// Loads the shared integration PE whose `system_calls` export references real Kernel32 imports.
/// @return PE-backed analysis context with imported IAT addresses pre-indexed by the loader.
/// @throws std::runtime_error when the integration fixture is missing or rejected by the production PE loader.
[[nodiscard]] AnalysisContext load_reference_import_fixture() {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(path);
    if (!image) {
        throw std::runtime_error(image.error().message);
    }
    return AnalysisContext(std::move(*image), "x86-64.sla");
}

/// Verifies imported indirect calls preserve the loader-created READ relation to their preindexed IAT slot.
/// Ghidra models `CALL [IAT]` as a memory read; it does not create a separate EXTERNAL call relation for this operand.
TEST(ReferenceAnalyzerTest, PreservesImportedCallPointerReadsFromPreindexedIatAddresses) {
    auto context = load_reference_import_fixture();
    const auto import = std::find_if(context.external_symbols().begin(), context.external_symbols().end(),
                                     [](const ExternalSymbol& symbol) { return symbol.name == "GetTickCount"; });
    ASSERT_NE(import, context.external_symbols().end()) << "The fixture must retain GetTickCount's IAT address";
    ASSERT_TRUE(context.is_external_iat_address(import->iat_address));
    const auto caller = std::find_if(context.image().exported_symbols().begin(),
                                     context.image().exported_symbols().end(), [](const auto& symbol) {
                                         return symbol.name && *symbol.name == "system_calls";
                                     });
    ASSERT_NE(caller, context.image().exported_symbols().end())
        << "The fixture must retain an exported function that calls GetTickCount";
    const Address import_address = import->iat_address;

    context.options() = {};
    context.options().disassemble_entry_points = true;
    context.options().external_entry_references = true;
    context.options().reference = true;
    context.options().constant_propagation = false;
    context.options().seed_provider_functions = false;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<ExternalEntryReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    std::string reference_diagnostic;
    std::string instruction_diagnostic;
    for (const auto& reference : context.references()) {
        if (reference.target == import->iat_address) {
            reference_diagnostic += std::format(" source=0x{:X}/kind={}/access={} ", reference.source,
                                                static_cast<unsigned>(reference.kind),
                                                static_cast<unsigned>(reference.access));
        }
    }
    for (const auto& [address, record] : context.instructions()) {
        const auto* owner = context.function_containing(address);
        if (owner == nullptr || owner->entry != caller->address_va) {
            continue;
        }
        instruction_diagnostic += std::format(" source=0x{:X}/flow={}/asm={} ", address,
                                              static_cast<unsigned>(record.instruction.flow.kind),
                                              record.instruction.assembly);
    }
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        const auto* owner = context.function_containing(reference.source);
        return reference.target == import->iat_address && reference.kind == ReferenceKind::data &&
               reference.access == ReferenceAccess::read && owner != nullptr && owner->entry == caller->address_va;
    })) << "A real imported call in the selected function must retain its IAT pointer READ relation; target=0x"
           << std::format("{:X}; observed references:{}; caller instructions:{}", import_address,
                          reference_diagnostic, instruction_diagnostic);
    EXPECT_FALSE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        const auto* owner = context.function_containing(reference.source);
        return reference.target == import->iat_address && reference.kind == ReferenceKind::external && owner != nullptr &&
               owner->entry == caller->address_va;
    })) << "The pointer-cell read must not be promoted to a direct EXTERNAL call edge";
}

/// Verifies Ghidra Reference defines a relocation-backed pointer CodeUnit and automatic DATA edge at the cell.
/// One prelisted source instruction lets Reference inspect the pointer; its unexported target may gain Listing code
/// but must not become a function from pointer evidence alone.
TEST(ReferenceAnalyzerTest, CreatesRelocationGuidedPointerFromAnInstructionReference) {
    auto context = load_reference_pointer_cell_fixture();
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto cell_symbol = find_export("reference_pointer_cell");
    const auto entry_symbol = find_export("reference_pointer_entry");
    ASSERT_NE(cell_symbol, context.image().exported_symbols().end());
    ASSERT_NE(entry_symbol, context.image().exported_symbols().end());
    const Address cell = cell_symbol->address_va;
    const auto pointer_bytes = context.image().read_memory_window(cell, sizeof(Address));
    ASSERT_TRUE(pointer_bytes);
    ASSERT_EQ(pointer_bytes->size(), sizeof(Address));
    Address target{};
    for (std::size_t index = 0U; index < pointer_bytes->size(); ++index) {
        target |= static_cast<Address>((*pointer_bytes)[index]) << (index * 8U);
    }
    EXPECT_TRUE(std::ranges::any_of(context.image().relocations(), [cell](const auto& block) {
        return std::ranges::any_of(block.entries, [cell](const auto& relocation) {
            return relocation.type != 0U && relocation.target_va == cell;
        });
    })) << "The pointer candidate must be eligible under Reference's default relocation guide";
    ASSERT_TRUE(context.add_data(DataObject{cell, 16U, "undefined"}))
        << "The fixture models replaceable undefined Listing bytes around the pointer cell";

    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.ascii_strings = true;
    options.create_address_tables = false;
    options.seed_provider_functions = false;
    options.reference = true;
    options.reference_pointer_references = true;
    options.reference_relocation_guide = true;
    options.reference_pointer_alignment = 1U;
    options.data_reference = false;
    options.constant_propagation = false;

    // Pre-list one source instruction so Reference receives the same Listing state as the Ghidra command probe.
    ASSERT_TRUE(context.disassemble(entry_symbol->address_va));
    ASSERT_TRUE(context.instructions().contains(entry_symbol->address_va));
    EXPECT_FALSE(context.instructions().contains(target));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    ASSERT_TRUE(context.instructions().contains(entry_symbol->address_va));
    const auto target_instruction = context.instructions().find(target);
    ASSERT_NE(target_instruction, context.instructions().end())
        << "The pointer reference path should reproduce Ghidra's later code listing at this validated destination";
    EXPECT_EQ(target_instruction->second.instruction.mnemonic, "MOV");
    EXPECT_EQ(context.function_at(target), nullptr)
        << "The unexported pointer destination is evidence for pointer data, not an entry-point function";

    const auto pointer_data = context.data().find(cell);
    ASSERT_NE(pointer_data, context.data().end());
    EXPECT_EQ(pointer_data->second.type, "pointer");
    EXPECT_EQ(pointer_data->second.size, sizeof(Address));
    EXPECT_EQ(pointer_data->second.referenced_address, std::optional<Address>{target});
    EXPECT_TRUE(std::ranges::any_of(context.references(), [cell, target](const Reference& reference) {
        return reference.source == cell && reference.target == target && reference.kind == ReferenceKind::data &&
               !reference.analysis_source;
    })) << "A Ghidra pointer CodeUnit materializes an automatic DEFAULT DATA relation";
    const auto preserved_suffix = context.data().find(cell + sizeof(Address));
    ASSERT_NE(preserved_suffix, context.data().end());
    EXPECT_EQ(preserved_suffix->second.type, "undefined");
    EXPECT_EQ(preserved_suffix->second.size, 16U - sizeof(Address))
        << "Replacing pointer bytes must preserve unaffected undefined Listing bytes after the cell";

    // A later code callback revisits the same cell after its automatic DEFAULT edge already exists.
    const auto pointer_relation_count = std::ranges::count_if(context.references(), [cell, target](const Reference& ref) {
        return ref.source == cell && ref.target == target && ref.kind == ReferenceKind::data && !ref.analysis_source;
    });
    ASSERT_EQ(pointer_relation_count, 1U);
    ReferenceAnalyzer repeated_callback_analyzer;
    CancellationToken repeated_callback_cancellation;
    const AnalysisEvent repeated_code_callback{EventKind::code_added, {entry_symbol->address_va},
                                               context.latest_mutation_sequence() + 1U, false};
    repeated_callback_analyzer.analyze(
        context, std::span<const AnalysisEvent>{&repeated_code_callback, 1U}, repeated_callback_cancellation);
    EXPECT_EQ(std::ranges::count_if(context.references(), [cell, target](const Reference& ref) {
                  return ref.source == cell && ref.target == target && ref.kind == ReferenceKind::data &&
                         !ref.analysis_source;
              }),
              1U) << "Rechecking the pointer must find the existing relation through its incoming-reference bucket";
}

/// Verifies the nested References to Pointers option prevents pointer CodeUnit creation while keeping Reference active.
TEST(ReferenceAnalyzerTest, HonorsDisabledReferencedPointerOption) {
    auto context = load_reference_pointer_cell_fixture();
    const auto entry_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "reference_pointer_entry"; });
    const auto cell_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "reference_pointer_cell"; });
    ASSERT_NE(entry_symbol, context.image().exported_symbols().end());
    ASSERT_NE(cell_symbol, context.image().exported_symbols().end());

    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.ascii_strings = false;
    options.reference = true;
    options.reference_ascii_strings = false;
    options.reference_unicode_strings = false;
    options.reference_pointer_references = false;
    options.create_address_tables = false;
    options.data_reference = false;
    options.constant_propagation = false;
    ASSERT_TRUE(context.disassemble(entry_symbol->address_va));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    EXPECT_FALSE(context.data().contains(cell_symbol->address_va));
    EXPECT_FALSE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == cell_symbol->address_va && reference.kind == ReferenceKind::data;
    })) << "Disabling pointer references must suppress the pointer CodeUnit and its automatic DATA relation";
}

/// Verifies address-producing LEAs do not create Reference relations or claim strings ahead of the ASCII scan.
/// The original Ghidra Listing probe leaves both RIP-relative LEA operands without outgoing references; its separate
/// ASCII Strings analyzer later discovers the locale name and applies the configured four-byte end alignment.
TEST(ReferenceAnalyzerTest, LeavesLeaStringTargetsForAsciiStringsAnalyzer) {
    auto context = load_reference_import_fixture();
    const auto caller = find_pdb_function_address(context, "__acrt_LocaleNameToLCID");
    ASSERT_TRUE(caller.has_value());
    std::vector<Address> lea_sources;
    for (const auto& region : context.image().memory_regions()) {
        if (!region.executable)
            continue;
        const auto bytes = context.image().read_memory(region.start, region.size);
        if (!bytes)
            continue;
        for (std::size_t offset = 0; offset < bytes->size(); ++offset) {
            if ((*bytes)[offset] != 0x8DU)
                continue;
            const Address address = region.start + offset;
            const auto decoded = context.decode(address);
            if (decoded && decoded->mnemonic == "LEA" && address >= *caller && address < *caller + 0x200U)
                lea_sources.push_back(address);
        }
    }
    ASSERT_FALSE(lea_sources.empty()) << "the PDB-named locale routine must retain address-producing LEAs";

    // Keep the analyzer callback limited to two proven LEA sources so later ASCII discovery cannot hide this miss.
    context.options() = {};
    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.reference = true;
    options.reference_ascii_strings = true;
    options.reference_unicode_strings = false;
    options.ascii_strings = true;
    options.create_address_tables = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto found = std::ranges::find_if(context.strings(), [](const StringRecord& string) {
        return string.value == "LocaleNameToLCID";
    });
    ASSERT_NE(found, context.strings().end())
        << "The independent ASCII Strings pass must discover the unclaimed mapped literal";
    EXPECT_FALSE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return std::ranges::find(lea_sources, reference.source) != lea_sources.end() &&
               reference.target == found->address;
    })) << "LEA address calculations must not be promoted into Listing DATA references";
}

/// Verifies the integration `Entity` literal is discovered by the ASCII scan without inventing a Listing reference.
/// The matched Ghidra three-analyzer probe leaves engine::Entity::kind undefined and reports no incoming edge at the
/// final string address, so explicitly disassembling that byte range would manufacture evidence absent from the oracle.
TEST(ReferenceAnalyzerTest, DiscoversIntegrationEntityAsAnUnreferencedAsciiString) {
    auto context = load_reference_import_fixture();
    const auto target = find_reference_fixture_literal(context, "Entity");
    const auto entity_kind = find_pdb_function_address(context, "engine::Entity::kind");
    ASSERT_TRUE(target.has_value());
    ASSERT_TRUE(entity_kind.has_value());
    ASSERT_FALSE(context.image().is_executable(*target));

    context.options() = {};
    context.options().disassemble_entry_points = true;
    context.options().function_start_search = false;
    context.options().subroutine_references = false;
    context.options().reference = true;
    context.options().reference_ascii_strings = true;
    context.options().ascii_strings = true;
    context.options().create_address_tables = false;
    context.options().data_reference = false;
    context.options().scalar_operand_references = false;
    context.options().stack = false;
    context.options().constant_propagation = false;
    context.options().non_returning_functions = false;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    EXPECT_FALSE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == *target && reference.source == *entity_kind;
    })) << "The undefined source bytes must not be decoded into a reference absent from Ghidra's Listing";
    const auto found = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == *target;
    });
    ASSERT_NE(found, context.strings().end());
    EXPECT_EQ(found->value, "Entity");
    EXPECT_EQ(found->size, 8U);
}

/// Verifies the later ASCII scan can expand an unclaimed same-start string to Ghidra's aligned final extent.
/// The fixture's exported literal is four-byte aligned and its terminator is followed by three zero bytes; Ghidra's
/// Reference phase leaves the bytes undefined, allowing StringsAnalyzer to create one 48-byte Listing string.
TEST(ReferenceAnalyzerTest, CreatesAlignedAsciiExtentAfterReferenceLeavesStringUnclaimed) {
    auto context = load_fixture("reference", "test_reference_ascii_alignment.exe");
    const auto target_symbol = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name && *symbol.name == "reference_ascii_alignment_text";
    });
    ASSERT_NE(target_symbol, context.image().exported_symbols().end())
        << "The fixture must expose its padded string address to the test";

    context.options() = {};
    auto& options = context.options();
    options.disassemble_entry_points = true;
    options.reference = true;
    options.ascii_strings = true;
    options.reference_ascii_strings = true;
    options.reference_unicode_strings = true;
    options.reference_minimum_string_length = 5U;
    options.ascii_minimum_length = 5U;
    options.ascii_alignment = 1U;
    options.ascii_end_alignment = 4U;
    options.ascii_require_null_termination = true;
    options.ascii_allow_middle_references = true;
    options.ascii_allow_existing_substrings = true;
    options.ascii_search_accessible_memory = true;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.create_address_tables = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto found = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == target_symbol->address_va;
    });
    ASSERT_NE(found, context.strings().end()) << "The ASCII scan must retain the exported fixture literal";
    EXPECT_EQ(found->value, "The quick brown fox jumps over the lazy dog.");
    EXPECT_EQ(found->size, 48U)
        << "Ghidra's final StringData extent includes the terminator and three zero alignment bytes";
}

/// Verifies an x86 LEA reference lets Reference claim its raw string extent before ASCII alignment runs.
/// @remarks The paired Ghidra phase probe records a 45-byte Reference string that remains 45 bytes after ASCII
///          Strings; this guards against comparing that schedule with the no-x86 48-byte fixture above.
TEST(ReferenceAnalyzerTest, X86ReferenceClaimsRawExtentBeforeAsciiAlignment) {
    auto context = load_fixture("reference", "test_reference_ascii_alignment.exe");
    const auto target_symbol = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name && *symbol.name == "reference_ascii_alignment_text";
    });
    ASSERT_NE(target_symbol, context.image().exported_symbols().end());

    context.options() = {};
    context.options().disassemble_entry_points = true;
    context.options().constant_propagation = true;
    context.options().reference = true;
    context.options().x86_constant_reference = true;
    context.options().ascii_strings = true;
    context.options().ascii_end_alignment = 4U;

    std::string first_writer;
    context.set_event_observer([&](const AnalysisContext& observed, const AnalysisMutation& mutation) {
        if (first_writer.empty() && mutation.kind == EventKind::data_added &&
            mutation.address == target_symbol->address_va && !mutation.removed) {
            first_writer = std::string(observed.active_analyzer_name());
        }
    });

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<X86ConstantReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto found = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == target_symbol->address_va;
    });
    ASSERT_NE(found, context.strings().end());
    EXPECT_EQ(first_writer, "Reference")
        << "the x86-derived relation is visible to Reference before the ASCII Strings pass";
    EXPECT_EQ(found->size, 45U)
        << "the existing Reference string prevents ASCII Strings from claiming its three trailing zero bytes";
}

/// Verifies a late x86 DATA edge on already-processed function code does not rerun Reference's string probe.
/// @remarks The paired Ghidra late-x86 phase leaves this target undefined after Reference, adds the LEA relation in a
///          later x86 pass, then lets ASCII Strings create the aligned 48-byte extent.
TEST(ReferenceAnalyzerTest, DefersLateX86ReferenceToAlignedAsciiPass) {
    auto context = load_fixture("reference", "test_reference_ascii_alignment.exe");
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto source = find_export("reference_ascii_alignment_entry");
    const auto target = find_export("reference_ascii_alignment_text");
    ASSERT_NE(source, context.image().exported_symbols().end());
    ASSERT_NE(target, context.image().exported_symbols().end());

    context.options() = {};
    context.options().disassemble_entry_points = true;
    context.options().constant_propagation = true;
    context.options().reference = true;
    context.options().x86_constant_reference = false;
    context.options().ascii_strings = false;
    {
        AutoAnalysisManager initial_manager(context);
        initial_manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
        initial_manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
        initial_manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
        const auto result = initial_manager.analyze();
        ASSERT_TRUE(result.completed)
            << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    }
    ASSERT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == target->address_va;
    })) << "the first Reference callback sees the LEA before x86 adds its DATA relation";

    // A separate manager invocation models the late manual x86 phase, unlike callbacks queued within one profile run.
    static_cast<void>(context.begin_analysis_run());
    Reference late_x86_reference{};
    late_x86_reference.source = source->address_va;
    late_x86_reference.target = target->address_va;
    late_x86_reference.kind = ReferenceKind::data;
    late_x86_reference.x86_constant_reference_source = true;
    ASSERT_TRUE(context.add_reference(std::move(late_x86_reference)));

    AnalysisEvent late_reference_event{};
    late_reference_event.kind = EventKind::reference_added;
    late_reference_event.addresses.push_back(source->address_va);
    late_reference_event.sequence = context.latest_mutation_sequence();
    late_reference_event.last_sequence = late_reference_event.sequence;
    CancellationToken reference_cancellation;
    ReferenceAnalyzer late_reference_analyzer;
    late_reference_analyzer.analyze(context, std::span<const AnalysisEvent>(&late_reference_event, 1U),
                                    reference_cancellation);
    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == target->address_va;
    })) << "late reference metadata alone does not make an old instruction a fresh Reference callback";

    context.options().ascii_strings = true;
    context.options().ascii_end_alignment = 4U;
    CancellationToken ascii_cancellation;
    AsciiStringsAnalyzer ascii_analyzer;
    ascii_analyzer.analyze(context, {}, ascii_cancellation);

    const auto found = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == target->address_va;
    });
    ASSERT_NE(found, context.strings().end());
    EXPECT_EQ(found->size, 48U)
        << "the later ASCII pass owns the terminator plus three zero bytes after the late x86 reference";
}

/// Verifies x86 constant references, Reference, and ASCII Strings agree on interior PARAM handling, Reference-owned
/// short strings, and direct LEA targets after a register's earlier constant has been overwritten.
TEST(ReferenceAnalyzerTest, ParameterInteriorReferenceProducesAlignedString) {
    auto context = load_fixture("constant_propagation", "test_parameter_pointer_reference.exe");
    /// Finds a named fixture export without relying on the export table's linker order.
    /// @param name Exact export spelling emitted by the MASM fixture.
    /// @return Matching export record, or the end iterator when the fixture is malformed.
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto entry = find_export("fixture_entry");
    const auto text = find_export("parameter_reference_text");
    const auto partial_text = find_export("parameter_reference_partial_text");
    const auto partial_write = find_export("parameter_reference_partial_write");
    const auto aligned_reference_text = find_export("parameter_reference_aligned_reference_text");
    const auto aligned_reference_lea = find_export("parameter_reference_aligned_reference_lea");
    const auto branch_lea = find_export("parameter_reference_branch_lea");
    const auto lea_overwrite_text = find_export("parameter_reference_lea_overwrite_text");
    const auto lea_overwrite_decoy = find_export("parameter_reference_lea_overwrite_decoy");
    ASSERT_NE(entry, context.image().exported_symbols().end());
    ASSERT_NE(text, context.image().exported_symbols().end());
    ASSERT_NE(partial_text, context.image().exported_symbols().end());
    ASSERT_NE(partial_write, context.image().exported_symbols().end());
    ASSERT_NE(aligned_reference_text, context.image().exported_symbols().end());
    ASSERT_NE(aligned_reference_lea, context.image().exported_symbols().end());
    ASSERT_NE(branch_lea, context.image().exported_symbols().end());
    ASSERT_NE(lea_overwrite_text, context.image().exported_symbols().end());
    ASSERT_NE(lea_overwrite_decoy, context.image().exported_symbols().end());

    context.options() = {};
    auto& options = context.options();
    options.disassemble_entry_points = true;
    options.subroutine_references = true;
    options.constant_propagation = true;
    options.x86_constant_reference = true;
    options.reference = true;
    options.ascii_strings = true;
    options.reference_minimum_string_length = 5U;
    options.ascii_minimum_length = 5U;
    options.ascii_alignment = 1U;
    options.ascii_end_alignment = 4U;
    options.ascii_require_null_termination = true;
    options.ascii_allow_middle_references = true;
    options.ascii_allow_existing_substrings = true;
    options.ascii_search_accessible_memory = true;
    options.function_start_search = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.non_returning_functions = false;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<X86ConstantReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto pointer_adjustment_instruction = std::ranges::find_if(context.instructions(), [](const auto& item) {
        const auto& instruction = item.second.instruction;
        return instruction.mnemonic == "ADD" && instruction.operands.size() >= 2U &&
               instruction.operands[0].text == "RCX" && instruction.operands[1].value == std::uint64_t{1U};
    });
    ASSERT_NE(pointer_adjustment_instruction, context.instructions().end())
        << "The fixture must retain the explicit RCX pointer adjustment before the parameter call";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == pointer_adjustment_instruction->first && reference.target == text->address_va + 1U &&
               reference.kind == ReferenceKind::parameter && reference.operand_index == 0U &&
               reference.analysis_source;
    })) << "The CALL must retain the argument pointer established by ADD RCX,1";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == partial_write->address_va && reference.target == partial_text->address_va + 1U &&
               reference.kind == ReferenceKind::parameter && reference.operand_index == 1U &&
               reference.analysis_source;
    })) << "The second CALL must use RDX after MOV DL,1 and retain Ghidra's second-argument operand index";

    const auto string = std::ranges::find_if(context.strings(), [&](const StringRecord& candidate) {
        return candidate.address == text->address_va;
    });
    ASSERT_NE(string, context.strings().end()) << "The final Listing string must begin at the exported literal";
    EXPECT_EQ(string->value, "The quick brown fox jumps over the lazy dog.");
    EXPECT_EQ(string->size, 48U)
        << "The final Listing extent includes the terminator and three zero alignment bytes";

    const auto partial_string = std::ranges::find_if(context.strings(), [&](const StringRecord& candidate) {
        return candidate.address == partial_text->address_va;
    });
    ASSERT_NE(partial_string, context.strings().end())
        << "The partial-register PARAM must keep Reference from claiming a shorter same-start string";
    EXPECT_EQ(partial_string->value, "The quick brown fox jumps over the lazy dog.");
    EXPECT_EQ(partial_string->size, 48U)
        << "The later ASCII scan must retain the Ghidra-aligned extent after the interior PARAM reference";

    const auto reference_owned_string = std::ranges::find_if(context.strings(), [&](const StringRecord& candidate) {
        return candidate.address == aligned_reference_text->address_va;
    });
    ASSERT_NE(reference_owned_string, context.strings().end())
        << "The x86 LEA DATA reference must let Reference claim its same-start string";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == aligned_reference_lea->address_va &&
               reference.target == aligned_reference_text->address_va && reference.kind == ReferenceKind::data &&
               reference.analysis_source;
    })) << "The absolute R8 LEA after a branch must retain its own x86 DATA target";
    EXPECT_FALSE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == aligned_reference_lea->address_va &&
               reference.target == lea_overwrite_text->address_va && reference.kind == ReferenceKind::data &&
               reference.analysis_source;
    })) << "The branch's older R8 constant must not redirect the later absolute LEA";
    EXPECT_EQ(reference_owned_string->value, "PAUSE_MENU_SHARED_COMPONENTS_MP_01");
    EXPECT_EQ(reference_owned_string->size, 35U)
        << "Ghidra Reference creates through the terminator, and its defined Listing extent prevents ASCII Strings "
           "from adding the fourth-byte end padding";

    const auto direct_lea_reference = std::ranges::find_if(context.references(), [&](const Reference& reference) {
        const auto source = context.instructions().find(reference.source);
        return reference.target == lea_overwrite_text->address_va && reference.kind == ReferenceKind::data &&
               reference.analysis_source && source != context.instructions().end() &&
               source->second.instruction.mnemonic == "LEA" &&
               source->second.instruction.operands[0].text == "RDX";
    });
    ASSERT_NE(direct_lea_reference, context.references().end())
        << "The x86 analyzer must use the LEA's direct target after RDX held a different stable constant";
    EXPECT_FALSE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        const auto source = context.instructions().find(reference.source);
        return reference.target == lea_overwrite_decoy->address_va && reference.kind == ReferenceKind::data &&
               reference.analysis_source && source != context.instructions().end() &&
               source->second.instruction.mnemonic == "LEA";
    })) << "The prior RDX constant must not override the later LEA's explicit target";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == branch_lea->address_va && reference.target == lea_overwrite_text->address_va &&
               reference.kind == ReferenceKind::data && reference.analysis_source;
    })) << "The branch's absolute R8 LEA must keep its own DATA target";
    const auto lea_overwrite_string = std::ranges::find_if(context.strings(), [&](const StringRecord& candidate) {
        return candidate.address == lea_overwrite_text->address_va;
    });
    ASSERT_NE(lea_overwrite_string, context.strings().end());
    EXPECT_EQ(lea_overwrite_string->value, "LEA_TARGET_SHORT");
    EXPECT_EQ(lea_overwrite_string->size, 17U)
        << "Reference's LEA-created string must retain its unpadded terminator range through the ASCII scan";
}

/// Verifies Reference's independent ASCII-reference option creates the same unaligned Listing range as Ghidra and
/// protects that already-defined extent from a later, larger standalone-string candidate.
TEST(ReferenceAnalyzerTest, CreatesReferencedAsciiStringWithoutEndPadding) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = false;
    options.ascii_strings = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto found = std::ranges::find_if(context.strings(), [](const StringRecord& string) {
        return string.value == "reference-fixture";
    });
    ASSERT_NE(found, context.strings().end())
        << "Reference defaults to creating ASCII strings from instruction references even when ASCII Strings is disabled";
    EXPECT_EQ(found->size, 18U) << "Reference's Align End of Strings option defaults to false";
    EXPECT_EQ(found->type, "string");
    EXPECT_TRUE(found->terminated);
    EXPECT_FALSE(found->aligned);

    // Ghidra's later ASCII pass cannot enlarge an existing string code unit at the same start address.
    EXPECT_FALSE(context.add_string(
        StringRecord{found->address, found->size + 2U, 1U, found->value, "string", true, true, false}));
    const auto retained = std::ranges::find_if(context.strings(), [](const StringRecord& string) {
        return string.value == "reference-fixture";
    });
    ASSERT_NE(retained, context.strings().end());
    EXPECT_EQ(retained->size, 18U);
}

/// Verifies Reference's independent Unicode option creates the exact little-endian UTF-16 Listing range from Ghidra.
TEST(ReferenceAnalyzerTest, CreatesReferencedUnicodeString) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = false;
    options.ascii_strings = false;
    options.reference_ascii_strings = false;
    options.reference_unicode_strings = true;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto found = std::ranges::find_if(context.strings(), [](const StringRecord& string) {
        return string.value == "unicode-fixture";
    });
    ASSERT_NE(found, context.strings().end())
        << "Reference's Unicode String References option is enabled independently of ASCII Strings";
    EXPECT_EQ(found->size, 32U);
    EXPECT_EQ(found->character_width, 2U);
    EXPECT_EQ(found->type, "unicode");
    EXPECT_TRUE(found->terminated);
    EXPECT_FALSE(found->aligned);
}

/// Verifies the full callback's incoming-reference set protects a candidate string when another read targets its interior.
TEST(ReferenceAnalyzerTest, UsesAllInstructionReferencesBeforeDefiningOverlappingStringTargets) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = false;
    options.ascii_strings = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto base = find_reference_fixture_literal(context, "prefix--interior-reference-probe");
    ASSERT_TRUE(base.has_value());
    ASSERT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == *base;
    })) << "The fixture must retain the instruction reference to the string base";
    ASSERT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == *base + 8U;
    })) << "The fixture must retain the second instruction reference into the string interior";

    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == *base;
    })) << "Ghidra rejects a base string when a known reference points inside its extent";
    const auto suffix = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == *base + 8U;
    });
    ASSERT_NE(suffix, context.strings().end())
        << "The independent suffix candidate remains eligible after rejecting the overlapping base";
    EXPECT_EQ(suffix->value, "interior-reference-probe");
    EXPECT_EQ(suffix->size, 25U);
}

/// Verifies Reference creates unaligned strings from data-originated pointer-table references before ASCII Strings runs.
TEST(ReferenceAnalyzerTest, CreatesStringsFromAddressTableDataReferences) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.ascii_strings = false;
    options.reference = true;
    options.create_address_tables = true;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    options.address_table_minimum_entries = 0U;
    options.address_table_alignment = 8U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const std::array<std::pair<std::string_view, std::uint32_t>, 5> expected{
        std::pair{"pointer-table-alpha", 20U}, std::pair{"pointer-table-bravo", 20U},
        std::pair{"pointer-table-charlie", 22U}, std::pair{"pointer-table-delta", 20U},
        std::pair{"prefix--interior-reference-probe", 33U}};
    std::array<Address, 5> expected_targets{};
    for (std::size_t index = 0U; index < expected.size(); ++index) {
        const auto& [value, expected_size] = expected[index];
        const auto target = find_reference_fixture_literal(context, value);
        ASSERT_TRUE(target.has_value()) << value;
        expected_targets[index] = *target;
        const auto found = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
            return string.value == value;
        });
        ASSERT_NE(found, context.strings().end()) << value;
        EXPECT_EQ(found->address, *target) << value;
        EXPECT_EQ(found->size, expected_size) << value;
        EXPECT_FALSE(found->aligned) << value;
    }
    EXPECT_TRUE(std::ranges::any_of(context.address_tables(), [&](const AddressTableRecord& table) {
        return std::ranges::equal(table.targets, expected_targets);
    })) << "The exported read-only pointer run must remain a single five-entry CTA table";
}

/// Verifies manager callbacks revisit references emitted by code that CTA decodes at its late phase priority.
TEST(ReferenceAnalyzerTest, ReprocessesReferencesFromLateAddressTableDisassembly) {
    auto context = load_fixture("reference", "test_reference_cta_late_reference.exe");
    const auto exported_address = [&](std::string_view name) -> std::optional<Address> {
        const auto symbol = std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                                         [&](const auto& candidate) {
                                             return candidate.name && *candidate.name == name;
                                         });
        return symbol == context.image().exported_symbols().end() ? std::nullopt
                                                                  : std::optional<Address>{symbol->address_va};
    };
    const auto table_address = exported_address("cta_late_reference_table");
    const auto target_address = exported_address("cta_late_reference_target");
    const auto string_address = exported_address("cta_late_reference_text");
    ASSERT_TRUE(table_address);
    ASSERT_TRUE(target_address);
    ASSERT_TRUE(string_address);

    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.constant_propagation = false;
    options.reference = true;
    options.data_reference = false;
    options.ascii_strings = false;
    options.create_address_tables = true;
    options.address_table_minimum_entries = 0U;
    options.address_table_alignment = 8U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    EXPECT_TRUE(std::any_of(context.address_tables().begin(), context.address_tables().end(),
                            [&](const AddressTableRecord& table) { return table.address == *table_address; }));
    EXPECT_TRUE(context.instructions().contains(*target_address))
        << "the all-code CTA path must decode the string-reading target";
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.target == *string_address && context.instructions().contains(reference.source);
    })) << "Reference must revisit CTA-decoded code and create its operand edge";
    EXPECT_TRUE(std::any_of(context.strings().begin(), context.strings().end(), [&](const StringRecord& string) {
        return string.address == *string_address && string.value == "late-cta-reference" && string.size == 19U;
    })) << "with ASCII Strings disabled, only the late Reference callback can materialize this string";
}

/// Verifies CTA-sourced string probes run after Reference has indexed instruction references to candidate interiors.
TEST(ReferenceAnalyzerTest, DefersAddressTableStringsUntilInstructionReferencesAreIndexed) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.disassemble_entry_points = true;
    options.function_start_search = false;
    options.subroutine_references = true;
    options.ascii_strings = false;
    options.reference = true;
    options.create_address_tables = true;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    options.address_table_minimum_entries = 0U;
    options.address_table_alignment = 8U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    AutoAnalysisManager disassembly_manager(context);
    disassembly_manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    disassembly_manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    disassembly_manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    // Reference must observe the real code-added callbacks before the later CTA-only replay, as Ghidra does.
    disassembly_manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto disassembly_result = disassembly_manager.analyze();
    ASSERT_TRUE(disassembly_result.completed)
        << (disassembly_result.errors.empty() ? "no analyzer error recorded" : disassembly_result.errors.front());

    CancellationToken cancellation;

    CreateAddressTablesAnalyzer address_tables;
    address_tables.analyze(context, {}, cancellation);
    std::vector<Address> table_starts;
    table_starts.reserve(context.address_tables().size());
    for (const auto& table : context.address_tables()) {
        table_starts.push_back(table.address);
    }

    // Ghidra's disassembler has already populated instruction references before the late byte analyzer discovers
    // this table. Native disassembly stores instructions first and Reference normally materializes their operand
    // references on a separate callback, so a CTA-only callback must reconcile those existing code sources before
    // deciding whether a pointer-table candidate overlaps a referenced interior.
    std::vector<AnalysisEvent> reference_callback_events;
    if (!table_starts.empty()) {
        reference_callback_events.emplace_back(EventKind::address_table_added, std::move(table_starts), 3U, false);
    }
    ASSERT_FALSE(reference_callback_events.empty());

    ReferenceAnalyzer reference;
    reference.analyze(context, reference_callback_events, cancellation);
    const auto base = find_reference_fixture_literal(context, "prefix--interior-reference-probe");
    ASSERT_TRUE(base.has_value());
    ASSERT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == *base;
    })) << "The fixture's instruction read must retain its base reference";
    ASSERT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == *base + 8U;
    })) << "The fixture's second instruction read must retain its interior reference";
    ASSERT_TRUE(std::ranges::any_of(context.address_tables(), [&](const AddressTableRecord& table) {
        return std::ranges::find(table.targets, *base) != table.targets.end();
    })) << "The CTA-discovered pointer cell must also target the same candidate string";

    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == *base;
    })) << "Reference must not let its earlier CTA callback claim bytes with a known interior instruction reference";
    const auto suffix = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == *base + 8U;
    });
    ASSERT_NE(suffix, context.strings().end())
        << "The independent interior target remains eligible after the base candidate is rejected";
    EXPECT_EQ(suffix->value, "interior-reference-probe");
    EXPECT_EQ(suffix->size, 25U);
}

/// Verifies the exact CTA, Reference, and ASCII sequence handles one mixed table's code and padded-string targets.
/// The terminator padding catches a later whole-image string pass that would incorrectly widen a same-start Reference
/// string, while the code target proves Reference still schedules disassembly without creating a function.
TEST(ReferenceAnalyzerTest, DiscoversCodeFromCreateAddressTablePointerCell) {
    auto context = load_fixture("reference", "test_reference_table_code_target.exe");
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto table_symbol = find_export("reference_mixed_table");
    const auto code_symbol = find_export("reference_table_code_target");
    const auto string_symbol = find_export("reference_table_string");
    ASSERT_NE(table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(code_symbol, context.image().exported_symbols().end());
    ASSERT_NE(string_symbol, context.image().exported_symbols().end());
    ASSERT_TRUE(context.instructions().empty());

    // Disable generic Data Reference so this fixture proves Reference's explicit CTA callback contract alone.
    auto& options = context.options();
    options.create_address_tables = true;
    options.reference = true;
    options.data_reference = false;
    options.ascii_strings = true;
    options.constant_propagation = false;
    options.address_table_minimum_entries = 2U;
    options.address_table_alignment = 4U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    // Register the disabled dependency so the manager can resolve Reference's prerequisite without executing it.
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto table = std::find_if(context.address_tables().begin(), context.address_tables().end(),
                                    [&](const AddressTableRecord& candidate) {
                                        return candidate.address == table_symbol->address_va;
                                    });
    ASSERT_NE(table, context.address_tables().end());
    ASSERT_EQ(table->targets.size(), 2U);
    EXPECT_EQ(table->targets[0], code_symbol->address_va);
    EXPECT_EQ(table->targets[1], string_symbol->address_va);
    EXPECT_TRUE(context.instructions().contains(code_symbol->address_va))
        << "Ghidra Reference decodes CTA pointer targets even when the table is not all-code";
    EXPECT_FALSE(context.instructions().contains(string_symbol->address_va));
    EXPECT_EQ(context.function_at(code_symbol->address_va), nullptr)
        << "Reference schedules Listing code but deliberately does not create a function from the pointer";
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == table_symbol->address_va && reference.target == code_symbol->address_va &&
               reference.kind == ReferenceKind::data;
    }));

    const auto reference_string = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == string_symbol->address_va;
    });
    ASSERT_NE(reference_string, context.strings().end())
        << "Reference independently recognizes a string reached from the CTA table cell";
    EXPECT_EQ(reference_string->value, "reference-table-code-target!");
    EXPECT_EQ(reference_string->size, 29U)
        << "Reference's default end-alignment option is false, so its extent ends at the terminator";
}

/// Verifies Constant Reference Analysis follows a return pointer from code discovered by Reference but not owned by a
/// Function. Ghidra's unowned-code address-set pass records the LEA-to-string edge before Reference creates its exact
/// string extent; this guards the native event path that previously skipped code-added addresses without an owner.
TEST(ReferenceAnalyzerTest, PropagatesReturnedStringPointerFromReferenceDiscoveredUnownedCode) {
    auto context = load_reference_unowned_return_pointer_fixture();
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto table_symbol = find_export("reference_unowned_return_table");
    const auto text_symbol = find_export("reference_unowned_return_text");
    const auto seed_symbol = find_export("reference_unowned_return_table_text");
    ASSERT_NE(table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(text_symbol, context.image().exported_symbols().end());
    ASSERT_NE(seed_symbol, context.image().exported_symbols().end());

    const Address table = table_symbol->address_va;
    const auto pointer_bytes = context.image().read_memory_window(table, sizeof(Address));
    ASSERT_TRUE(pointer_bytes);
    ASSERT_EQ(pointer_bytes->size(), sizeof(Address));
    Address source{};
    for (std::size_t index = 0U; index < pointer_bytes->size(); ++index) {
        source |= static_cast<Address>((*pointer_bytes)[index]) << (index * 8U);
    }
    EXPECT_TRUE(std::ranges::any_of(context.image().relocations(), [table](const auto& block) {
        return std::ranges::any_of(block.entries, [table](const auto& relocation) {
            return relocation.type != 0U && relocation.target_va == table;
        });
    })) << "The mixed table must be visible through the PE relocation guide";
    EXPECT_FALSE(context.instructions().contains(source));
    EXPECT_EQ(context.function_at(source), nullptr);

    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.create_address_tables = true;
    options.address_table_minimum_entries = 2U;
    options.address_table_alignment = 4U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;
    options.reference = true;
    options.reference_align_strings = false;
    options.ascii_strings = true;
    options.ascii_end_alignment = 4U;
    options.data_reference = false;
    options.constant_propagation = true;
    options.x86_constant_reference = true;

    std::vector<std::string> source_mutation_trace;
    context.set_event_observer([&](const AnalysisContext& observed, const AnalysisMutation& mutation) {
        if (mutation.address != source && mutation.address != text_symbol->address_va) {
            return;
        }
        source_mutation_trace.push_back("seq=" + std::to_string(mutation.sequence) +
                                       " analyzer=" + std::string(observed.active_analyzer_name()) +
                                       " kind=" + std::to_string(static_cast<unsigned>(mutation.kind)) +
                                       (mutation.removed ? " removed" : " added"));
    });

    std::string constant_propagation_progress = "not invoked";
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Constant Propagation" && progress.is_final) {
            constant_propagation_progress = progress.phase;
        }
    });
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<X86ConstantReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto table_record = std::find_if(context.address_tables().begin(), context.address_tables().end(),
                                           [table](const AddressTableRecord& candidate) {
                                               return candidate.address == table;
                                           });
    ASSERT_NE(table_record, context.address_tables().end());
    ASSERT_EQ(table_record->targets.size(), 2U);
    EXPECT_EQ(table_record->targets[0], source);
    EXPECT_EQ(table_record->targets[1], seed_symbol->address_va);
    ASSERT_TRUE(context.instructions().contains(source))
        << "Reference must decode a valid executable table target without requiring a Function";
    EXPECT_EQ(context.function_at(source), nullptr)
        << "A pointer-table target alone must not create a Function";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == source && reference.target == text_symbol->address_va &&
               reference.kind == ReferenceKind::data;
    })) << "Constant Reference Analysis must attach the returned pointer to its LEA instruction; CP progress: "
        << constant_propagation_progress;

    const auto string = std::ranges::find_if(context.strings(), [&](const StringRecord& candidate) {
        return candidate.address == text_symbol->address_va;
    });
    ASSERT_NE(string, context.strings().end())
        << "Reference must consume the constant-propagation DATA edge before the global ASCII scan";
    EXPECT_EQ(string->value, "iostream");
    EXPECT_EQ(string->size, 9U)
        << "Reference's default end-alignment option is false; trailing zero padding is not part of this string. "
        << (source_mutation_trace.empty() ? "No target mutations were observed."
                                          : "Target mutation timeline: " +
                                                std::accumulate(source_mutation_trace.begin(), source_mutation_trace.end(),
                                                                std::string{}, [](std::string joined,
                                                                                  const std::string& item) {
                                                                    return joined.empty() ? item : joined + " | " + item;
                                                                }));
}

/// Verifies a Reference-discovered tail jump receives the same CALL_RETURN override as Ghidra's six-analyzer run.
/// The source has no function metadata and is reachable only through a mixed pointer table, so this checks the
/// cross-analyzer event path that a direct Shared Return Calls unit test cannot exercise.
TEST(ReferenceAnalyzerTest, AppliesSharedReturnToReferenceDiscoveredTailJump) {
    auto context = load_fixture("reference", "test_reference_shared_return.exe");
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto table_symbol = find_export("reference_shared_return_mixed_table");
    const auto target_symbol = find_export("reference_shared_return_target");
    ASSERT_NE(table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(target_symbol, context.image().exported_symbols().end());
    const auto pointer_bytes = context.image().read_memory_window(table_symbol->address_va, sizeof(Address));
    ASSERT_TRUE(pointer_bytes);
    ASSERT_EQ(pointer_bytes->size(), sizeof(Address));
    Address source{};
    for (std::size_t index = 0U; index < pointer_bytes->size(); ++index) {
        source |= static_cast<Address>((*pointer_bytes)[index]) << (index * 8U);
    }
    ASSERT_FALSE(context.instructions().contains(source))
        << "The fixture source must remain undecoded until Reference handles the mixed table";

    auto& options = context.options();
    options.create_address_tables = true;
    options.disassemble_entry_points = true;
    options.reference = true;
    options.shared_return_calls = true;
    options.data_reference = false;
    options.constant_propagation = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.address_table_minimum_entries = 2U;
    options.address_table_alignment = 4U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;
    options.shared_return_assume_contiguous_functions_only = true;
    options.shared_return_allow_conditional_jumps = false;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    ASSERT_TRUE(context.instructions().contains(source))
        << "Reference must decode the code target discovered through the mixed pointer table";
    const auto jump = std::find_if(context.references().begin(), context.references().end(),
                                   [source](const Reference& reference) { return reference.source == source; });
    ASSERT_NE(jump, context.references().end());
    EXPECT_EQ(jump->target, target_symbol->address_va);
    EXPECT_EQ(jump->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(jump->flow_original_kind, ReferenceKind::unconditional_jump);
    EXPECT_EQ(jump->flow_override, FlowOverride::call_return)
        << "The Ghidra fixture converts this Reference-decoded JMP to CALL_RETURN after the target callback";
}

/// Verifies Reference alone does not turn an unseeded jump destination into a function when Ghidra leaves it unknown.
/// This complementary fixture removes the target export and unwind row so the callback cannot use a prior function
/// addition as a reason to scan the hidden source as part of a contiguous function range.
TEST(ReferenceAnalyzerTest, KeepsReferenceOnlyUnknownJumpTargetUnpromoted) {
    auto context = load_fixture("reference", "test_reference_shared_return_gap.exe");
    const auto table_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "reference_shared_return_gap_table"; });
    ASSERT_NE(table_symbol, context.image().exported_symbols().end());
    const auto pointer_bytes = context.image().read_memory_window(table_symbol->address_va, sizeof(Address));
    ASSERT_TRUE(pointer_bytes);
    ASSERT_EQ(pointer_bytes->size(), sizeof(Address));
    Address source{};
    for (std::size_t index = 0U; index < pointer_bytes->size(); ++index) {
        source |= static_cast<Address>((*pointer_bytes)[index]) << (index * 8U);
    }

    auto& options = context.options();
    options.create_address_tables = true;
    options.disassemble_entry_points = true;
    options.reference = true;
    options.shared_return_calls = true;
    options.data_reference = false;
    options.constant_propagation = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.address_table_minimum_entries = 2U;
    options.address_table_alignment = 4U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto jump = std::find_if(context.references().begin(), context.references().end(),
                                   [source](const Reference& reference) { return reference.source == source; });
    ASSERT_NE(jump, context.references().end())
        << "Reference must decode the hidden source from its mixed table pointer";
    ASSERT_TRUE(context.instructions().contains(jump->target))
        << "The flow walk must decode the unknown destination bytes even though they are not a function";
    EXPECT_EQ(jump->kind, ReferenceKind::unconditional_jump);
    EXPECT_EQ(jump->flow_override, FlowOverride::none);
    EXPECT_EQ(context.function_at(jump->target), nullptr)
        << "Ghidra leaves this no-metadata destination as Listing code without promoting it to a function";
}

/// Verifies a queued Shared Return function callback uses the current reference state when it finally runs.
/// Ghidra queues function-defined work and executes its analyzer against the current Program; it does not preserve a
/// historical ReferenceManager snapshot from when the callback was first scheduled.
TEST(ReferenceAnalyzerTest, QueuedSharedReturnFunctionCallbackSeesLaterJumpReference) {
    auto context = load_fixture("reference", "test_reference_shared_return_boundary.exe");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto table_symbol = find_export("reference_shared_return_mixed_table");
    const auto previous_symbol = find_export("reference_shared_return_boundary_previous");
    const auto next_symbol = find_export("reference_shared_return_boundary_next");
    ASSERT_NE(table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(previous_symbol, context.image().exported_symbols().end());
    ASSERT_NE(next_symbol, context.image().exported_symbols().end());
    const auto pointer_bytes = context.image().read_memory_window(table_symbol->address_va, sizeof(Address));
    ASSERT_TRUE(pointer_bytes);
    Address source{};
    for (std::size_t index = 0U; index < pointer_bytes->size(); ++index) {
        source |= static_cast<Address>((*pointer_bytes)[index]) << (index * 8U);
    }
    ASSERT_FALSE(context.instructions().contains(source));

    auto& options = context.options();
    options.create_address_tables = true;
    options.disassemble_entry_points = true;
    options.function_start_search = true;
    options.reference = true;
    options.subroutine_references = true;
    options.shared_return_calls = true;
    options.data_reference = false;
    options.constant_propagation = false;
    options.address_table_minimum_entries = 2U;
    options.address_table_alignment = 4U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;
    options.shared_return_assume_contiguous_functions_only = true;
    options.shared_return_allow_conditional_jumps = false;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartPreAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto jump = std::find_if(context.references().begin(), context.references().end(),
                                   [source](const Reference& reference) { return reference.source == source; });
    ASSERT_NE(jump, context.references().end());
    const Address target = jump->target;
    ASSERT_NE(context.function_at(previous_symbol->address_va), nullptr);
    ASSERT_NE(context.function_at(next_symbol->address_va), nullptr);
    EXPECT_LT(previous_symbol->address_va, source);
    EXPECT_LT(source, next_symbol->address_va);
    EXPECT_LT(target, previous_symbol->address_va);
    ASSERT_NE(context.instructions().find(target), context.instructions().end());
    EXPECT_EQ(jump->kind, ReferenceKind::unconditional_jump);
    EXPECT_EQ(jump->flow_override, FlowOverride::none)
        << "The matched ordinary Ghidra profile also leaves the target unpromoted before a later function callback";
    EXPECT_EQ(context.function_at(target), nullptr);

    SharedReturnCallsAnalyzer shared_return;
    CancellationToken cancellation;
    AnalysisEvent queued_boundary_event{EventKind::function_body_changed, {next_symbol->address_va}, 1U, false};
    queued_boundary_event.last_sequence = 1U;
    shared_return.analyze(context, std::span<const AnalysisEvent>{&queued_boundary_event, 1U}, cancellation);
    ASSERT_NE(context.function_at(target), nullptr)
        << "The Ghidra function callback scans the gap and accepts this backward target";

    const std::array target_added_event{AnalysisEvent{EventKind::function_added, {target},
                                                      context.latest_mutation_sequence(), false}};
    shared_return.analyze(context, target_added_event, cancellation);
    const auto updated_jump = std::find_if(context.references().begin(), context.references().end(),
                                           [source](const Reference& reference) {
                                               return reference.source == source;
                                           });
    ASSERT_NE(updated_jump, context.references().end());
    EXPECT_EQ(updated_jump->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(updated_jump->flow_override, FlowOverride::call_return);
}

/// Verifies Reference honors Ghidra's per-table callback boundary before probing a later table's string target.
TEST(ReferenceAnalyzerTest, ProcessesSeparateCtaCallbacksBeforeTheLaterStringTable) {
    auto context = load_fixture("reference", "test_reference_callback_order.exe");
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto code_table_symbol = find_export("reference_callback_order_code_table");
    const auto string_table_symbol = find_export("reference_callback_order_string_table");
    const auto code_target_symbol = find_export("reference_callback_order_code_target");
    const auto string_symbol = find_export("reference_callback_order_string");
    ASSERT_NE(code_table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(string_table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(code_target_symbol, context.image().exported_symbols().end());
    ASSERT_NE(string_symbol, context.image().exported_symbols().end());
    ASSERT_TRUE(context.instructions().empty());

    // Match the native and Ghidra runs exactly while keeping every unrelated default switch disabled.
    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.create_address_tables = true;
    options.reference = true;
    options.ascii_strings = true;
    options.data_reference = false;
    options.constant_propagation = false;
    options.address_table_minimum_entries = 2U;
    options.address_table_alignment = 4U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    // Reference's declared manager dependency remains registered but disabled in the selected analyzer set.
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto find_table = [&](Address address) {
        return std::find_if(context.address_tables().begin(), context.address_tables().end(),
                            [address](const AddressTableRecord& table) { return table.address == address; });
    };
    const auto code_table = find_table(code_table_symbol->address_va);
    const auto string_table = find_table(string_table_symbol->address_va);
    ASSERT_NE(code_table, context.address_tables().end());
    ASSERT_NE(string_table, context.address_tables().end());
    ASSERT_EQ(code_table->targets.size(), 2U);
    ASSERT_EQ(string_table->targets.size(), 2U);
    EXPECT_EQ(code_table->targets.front(), code_target_symbol->address_va);
    EXPECT_EQ(string_table->targets.front(), string_symbol->address_va);
    EXPECT_TRUE(context.instructions().contains(code_target_symbol->address_va))
        << "The first mixed CTA table must make Reference discover the code reader";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == string_symbol->address_va + 8U && reference.access == ReferenceAccess::read;
    })) << "The decoded reader must establish the interior edge before the later table's string callback";

    const auto found_string = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == string_symbol->address_va;
    });
    ASSERT_NE(found_string, context.strings().end())
        << "ASCII Strings must materialize the candidate after Reference declines its interior-referenced target";
    EXPECT_EQ(found_string->value, "callback-order-string!");
    EXPECT_EQ(found_string->size, 24U)
        << "The matched Ghidra callback sequence leaves the four-byte-aligned ASCII extent after the NUL";
}

/// Verifies a later all-code CTA table cannot retroactively suppress an earlier Reference string callback.
TEST(ReferenceAnalyzerTest, PreservesEarlierStringBeforeLaterAllCodeTableReferences) {
    auto context = load_fixture("reference", "test_reference_callback_order_reverse.exe");
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto string_table_symbol = find_export("reference_callback_order_reverse_string_table");
    const auto code_table_symbol = find_export("reference_callback_order_reverse_code_table");
    const auto reader_symbol = find_export("reference_callback_order_reverse_reader");
    const auto string_symbol = find_export("reference_callback_order_reverse_string");
    ASSERT_NE(string_table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(code_table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(reader_symbol, context.image().exported_symbols().end());
    ASSERT_NE(string_symbol, context.image().exported_symbols().end());
    ASSERT_TRUE(context.instructions().empty());

    // Keep only the matched callback chain enabled so this case isolates table-order effects from unrelated code seeds.
    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.create_address_tables = true;
    options.reference = true;
    options.ascii_strings = true;
    options.data_reference = false;
    options.constant_propagation = false;
    options.address_table_minimum_entries = 2U;
    options.address_table_alignment = 4U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    // Reference declares this disabled prerequisite even though the selected comparison set excludes it.
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto find_table = [&](Address address) {
        return std::find_if(context.address_tables().begin(), context.address_tables().end(),
                            [address](const AddressTableRecord& table) { return table.address == address; });
    };
    const auto string_table = find_table(string_table_symbol->address_va);
    const auto code_table = find_table(code_table_symbol->address_va);
    ASSERT_NE(string_table, context.address_tables().end());
    ASSERT_NE(code_table, context.address_tables().end());
    ASSERT_EQ(string_table->targets.size(), 2U);
    ASSERT_EQ(code_table->targets.size(), 2U);
    EXPECT_EQ(string_table->targets.front(), string_symbol->address_va);
    EXPECT_EQ(code_table->targets.front(), reader_symbol->address_va);
    EXPECT_TRUE(context.instructions().contains(reader_symbol->address_va))
        << "The later all-code table must still be decoded after the earlier table callback";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == string_symbol->address_va + 8U && reference.access == ReferenceAccess::read;
    })) << "The later code callback must retain its interior read even though the string was created first";

    const auto found_string = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == string_symbol->address_va;
    });
    ASSERT_NE(found_string, context.strings().end())
        << "Ghidra creates this Reference string before the later code table adds an interior reference";
    EXPECT_EQ(found_string->value, "33s?33s?33s?33s?");
    EXPECT_EQ(found_string->size, 17U)
        << "The Ghidra StringModel rejects the spelling, so no later padded ASCII replacement occurs";
}

/// Verifies CTA's one all-code disassembly set contributes both string references before Reference probes candidates.
TEST(ReferenceAnalyzerTest, BatchesCodeSourcesFromOneAllCodeTableCallback) {
    auto context = load_fixture("reference", "test_reference_callback_order_bulk.exe");
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto code_table_symbol = find_export("reference_callback_order_bulk_code_table");
    const auto string_table_symbol = find_export("reference_callback_order_bulk_string_table");
    const auto base_reader_symbol = find_export("reference_callback_order_bulk_base_reader");
    const auto interior_reader_symbol = find_export("reference_callback_order_bulk_interior_reader");
    const auto string_symbol = find_export("reference_callback_order_bulk_string");
    ASSERT_NE(code_table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(string_table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(base_reader_symbol, context.image().exported_symbols().end());
    ASSERT_NE(interior_reader_symbol, context.image().exported_symbols().end());
    ASSERT_NE(string_symbol, context.image().exported_symbols().end());
    ASSERT_TRUE(context.instructions().empty());

    // Run the exact CTA, Reference, and ASCII sequence with the string model's GTA5-negative spelling.
    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.create_address_tables = true;
    options.reference = true;
    options.ascii_strings = true;
    options.data_reference = false;
    options.constant_propagation = false;
    options.address_table_minimum_entries = 2U;
    options.address_table_alignment = 4U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    // Reference requires its declared dependency to exist in the manager although the matched profile disables it.
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto find_table = [&](Address address) {
        return std::find_if(context.address_tables().begin(), context.address_tables().end(),
                            [address](const AddressTableRecord& table) { return table.address == address; });
    };
    const auto code_table = find_table(code_table_symbol->address_va);
    const auto string_table = find_table(string_table_symbol->address_va);
    ASSERT_NE(code_table, context.address_tables().end());
    ASSERT_NE(string_table, context.address_tables().end());
    ASSERT_EQ(code_table->targets.size(), 2U);
    ASSERT_EQ(string_table->targets.size(), 2U);
    EXPECT_TRUE(context.instructions().contains(base_reader_symbol->address_va));
    EXPECT_TRUE(context.instructions().contains(interior_reader_symbol->address_va));
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == string_symbol->address_va && reference.access == ReferenceAccess::read;
    }));
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == string_symbol->address_va + 8U && reference.access == ReferenceAccess::read;
    }));

    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == string_symbol->address_va;
    })) << "The shared CTA disassembly callback exposes the interior edge before Reference's base-string probe";
}

/// Verifies Ghidra's PE import-time data references to a runtime-function entry are available before analyzers run.
/// @remarks `run_ghidra_pdata_code_target.py` records the reference set in the same pre-analysis state; matching this
///          baseline matters because later analyzer callbacks consume existing references rather than reconstructing
///          loader metadata from decoded instructions.
TEST(ReferenceAnalyzerTest, ImportsPdataFunctionReferencesBeforeAnalyzerCallbacks) {
    auto context = load_fixture("reference", "test_reference_pdata_code_target.exe");
    const auto target_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "reference_pdata_code_target"; });
    ASSERT_NE(target_symbol, context.image().exported_symbols().end());

    const auto& runtime_functions = context.image().exception_functions();
    const auto runtime = std::find_if(runtime_functions.begin(), runtime_functions.end(), [&](const auto& row) {
        return row.begin_va == target_symbol->address_va;
    });
    ASSERT_NE(runtime, runtime_functions.end());
    const auto directory = std::ranges::find(context.image().data_directories(), pe::DirectoryIndex::exception_table,
                                             &pe::DataDirectory::index);
    ASSERT_NE(directory, context.image().data_directories().end());
    const auto row_index = static_cast<std::uint64_t>(std::distance(runtime_functions.begin(), runtime));
    const Address row_address = context.image().optional_header().image_base + directory->rva + row_index * 12U;
    const auto row_data = context.data().find(row_address);
    ASSERT_NE(row_data, context.data().end());
    EXPECT_EQ(row_data->second.size, 12U);
    EXPECT_EQ(row_data->second.type, "_IMAGE_RUNTIME_FUNCTION_ENTRY");

    const auto has_default_data_reference = [&](Address source, Address target) {
        return std::ranges::any_of(context.references(), [&](const Reference& reference) {
            return reference.source == source && reference.target == target &&
                   reference.kind == ReferenceKind::data && !reference.analysis_source;
        });
    };
    EXPECT_TRUE(has_default_data_reference(row_address, runtime->begin_va))
        << "Ghidra's IBO32 BeginAddress field creates a loader-owned DEFAULT DATA reference before analyzer callbacks";
    EXPECT_TRUE(has_default_data_reference(row_address + 8U, runtime->unwind_info_va))
        << "Ghidra's IBO32 UnwindInfoAddressOrData field creates a second loader-owned DEFAULT DATA reference";
}

/// Verifies a CTA pointer can make Reference decode an unwind-backed target despite its loader placeholder.
/// Ghidra preserves a one-byte provider function body while adding Listing instructions, so native discovery must not
/// treat provider-body ownership as a reason to suppress code decoding from the accepted table cell.
TEST(ReferenceAnalyzerTest, DiscoversUnwindBackedCodeFromCreateAddressTablePointerCell) {
    auto context = load_fixture("reference", "test_reference_pdata_code_target.exe");
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto table_symbol = find_export("reference_pdata_mixed_table");
    const auto code_symbol = find_export("reference_pdata_code_target");
    const auto string_symbol = find_export("reference_pdata_table_text");
    ASSERT_NE(table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(code_symbol, context.image().exported_symbols().end());
    ASSERT_NE(string_symbol, context.image().exported_symbols().end());
    ASSERT_TRUE(context.instructions().empty());

    std::optional<std::size_t> provider_instruction_starts_at_seed;
    // Observe the first Listing insertion while the provider placeholder still has its loader-owned body state.
    context.set_event_observer([&](const AnalysisContext& observed, const AnalysisMutation& mutation) {
        if (mutation.kind != EventKind::code_added || mutation.address != code_symbol->address_va) {
            return;
        }
        const Function* provider = observed.function_at(code_symbol->address_va);
        if (provider != nullptr) {
            provider_instruction_starts_at_seed = provider->instruction_starts.size();
        }
    });

    // Disable generic Data Reference so only the matched CTA-to-Reference callback can reach the target.
    auto& options = context.options();
    options.seed_provider_functions = true;
    options.create_address_tables = true;
    options.reference = true;
    options.data_reference = false;
    options.ascii_strings = true;
    options.constant_propagation = false;
    options.address_table_minimum_entries = 2U;
    options.address_table_alignment = 4U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    // Register the disabled dependency so the manager honors Reference's prerequisite without running it.
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    ASSERT_TRUE(provider_instruction_starts_at_seed.has_value())
        << "The fixture entry should have a provider placeholder before its first Listing instruction is committed";
    EXPECT_EQ(*provider_instruction_starts_at_seed, 0U)
        << "An imported body byte is not a Listing instruction until Ghidra disassembles it";
    const auto table = std::find_if(context.address_tables().begin(), context.address_tables().end(),
                                    [&](const AddressTableRecord& candidate) {
                                        return candidate.address == table_symbol->address_va;
                                    });
    ASSERT_NE(table, context.address_tables().end());
    ASSERT_EQ(table->targets.size(), 2U);
    EXPECT_EQ(table->targets[0], code_symbol->address_va);
    EXPECT_EQ(table->targets[1], string_symbol->address_va);
    const auto* provider_function = context.function_at(code_symbol->address_va);
    ASSERT_NE(provider_function, nullptr)
        << "PE .pdata loading must preserve the same provisional provider function as Ghidra";
    ASSERT_EQ(provider_function->body_ranges.size(), 1U);
    EXPECT_EQ(provider_function->body_ranges.front(), (AddressRange{code_symbol->address_va, code_symbol->address_va}))
        << "Reference adds Listing instructions without expanding the loader's one-byte function body";
    EXPECT_TRUE(context.instructions().contains(code_symbol->address_va))
        << "Ghidra Reference decodes a .pdata-backed target reached from a mixed CTA pointer table";
    const auto native_listing_instruction_count = std::ranges::count_if(
        context.instructions(), [&](const auto& instruction) { return provider_function->body.contains(instruction.first); });
    EXPECT_EQ(native_listing_instruction_count, 1U)
        << "Ghidra counts the decoded Listing instruction whose start belongs to the provider's one-byte body";
}

/// Verifies Reference creates a CTA string before its deferred code target contributes an interior read reference.
TEST(ReferenceAnalyzerTest, CreatesTableStringBeforeDiscoveredCodeInteriorRead) {
    auto context = load_fixture("reference", "test_reference_table_interior_read.exe");
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto table_symbol = find_export("reference_table_interior_mixed_table");
    const auto code_symbol = find_export("reference_table_interior_code_target");
    const auto string_symbol = find_export("reference_table_interior_string");
    ASSERT_NE(table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(code_symbol, context.image().exported_symbols().end());
    ASSERT_NE(string_symbol, context.image().exported_symbols().end());

    // Keep this fixture on the same two-analyzer path as the failing GTA5 Reference candidates.
    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.ascii_strings = false;
    options.reference = true;
    // The fixture's mixed pointer table must be recognized before Reference can inspect either target.
    options.create_address_tables = true;
    options.data_reference = false;
    options.constant_propagation = false;
    options.address_table_minimum_entries = 2U;
    options.address_table_alignment = 4U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    // Constant Propagation is registered only to satisfy Reference's declared manager dependency.
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto table = std::find_if(context.address_tables().begin(), context.address_tables().end(),
                                    [&](const AddressTableRecord& candidate) {
                                        return candidate.address == table_symbol->address_va;
                                    });
    ASSERT_NE(table, context.address_tables().end());
    ASSERT_EQ(table->targets.size(), 2U);
    EXPECT_EQ(table->targets[0], code_symbol->address_va);
    EXPECT_EQ(table->targets[1], string_symbol->address_va);
    EXPECT_TRUE(context.instructions().contains(code_symbol->address_va))
        << "Reference must eventually decode the code target discovered from the mixed CTA table";

    const Address interior = string_symbol->address_va + 10U;
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == string_symbol->address_va && reference.access == ReferenceAccess::read;
    })) << "The code target must retain its read from the string base";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == interior && reference.access == ReferenceAccess::read;
    })) << "The second code read must expose the interior reference before CTA string creation";
    const auto full_string = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == string_symbol->address_va;
    });
    ASSERT_NE(full_string, context.strings().end())
        << "Ghidra checks references already present while scanning CTA targets; deferred code reads do not veto it";
    EXPECT_EQ(full_string->value, "reference-table-interior-read!");
    EXPECT_EQ(full_string->size, full_string->value.size() + 1U)
        << "Reference's default end-alignment option is false, so it retains the terminator only";
    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == interior;
    })) << "The full string Listing unit owns the interior byte before any later reference can propose a suffix";
}

/// Verifies Reference handles a CTA-created pointer table in writable data using the same scoped callback as Ghidra.
TEST(ReferenceAnalyzerTest, CreatesStringsFromWritableAddressTableDataReferences) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.ascii_strings = false;
    options.reference = true;
    options.create_address_tables = true;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    options.address_table_minimum_entries = 0U;
    options.address_table_alignment = 8U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    const std::array<std::string_view, 4> values{
        "writable-table-alpha", "writable-table-bravo", "writable-table-charlie", "writable-table-delta"};
    std::array<Address, 4> expected_targets{};
    for (std::size_t index = 0U; index < values.size(); ++index) {
        const auto target = find_reference_fixture_literal(context, values[index]);
        ASSERT_TRUE(target.has_value()) << values[index];
        expected_targets[index] = *target;
    }

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    const auto table = std::ranges::find_if(context.address_tables(), [&](const AddressTableRecord& candidate) {
        return std::ranges::equal(candidate.targets, expected_targets);
    });
    ASSERT_NE(table, context.address_tables().end())
        << "The writable PE data section must preserve the same four relocated pointer targets as Ghidra";
    const auto table_region = context.image().find_memory_region(table->address);
    ASSERT_TRUE(table_region.has_value());
    EXPECT_TRUE(table_region->writable) << "This case must cover a writable PE table rather than the .rdata control";
    for (std::size_t index = 0U; index < values.size(); ++index) {
        const auto found = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
            return string.value == values[index];
        });
        ASSERT_NE(found, context.strings().end()) << values[index];
        EXPECT_EQ(found->address, expected_targets[index]) << values[index];
        EXPECT_EQ(found->size, values[index].size() + 1U) << values[index];
        EXPECT_FALSE(found->aligned) << values[index];
    }
}

/// Verifies Reference replays late instruction references but never interprets a data-only pointer source as code.
TEST(ReferenceAnalyzerTest, IgnoresDataPhasePointerReferences) {
    auto context = load_fixture("reference");
    context.options() = {};
    context.options().reference = true;
    context.options().reference_ascii_strings = true;
    context.options().reference_unicode_strings = false;

    const auto target = find_reference_fixture_literal(context, "unscoped-reference-target");
    ASSERT_TRUE(target.has_value()) << "The fixture literal must remain in the mapped PE image";
    ASSERT_TRUE(context.address_tables().empty());
    ASSERT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == *target;
    }));

    // A final readable data cell models a standalone pointer CodeUnit that no CTA table recognized.
    const auto data_region = std::find_if(
        context.image().memory_regions().begin(), context.image().memory_regions().end(),
        [](const pe::MemoryRegion& region) { return region.readable && !region.executable && region.size >= 0x100U; });
    ASSERT_NE(data_region, context.image().memory_regions().end());
    const Address source = data_region->start + data_region->size - sizeof(Address);
    ASSERT_FALSE(source <= *target && *target < source + sizeof(Address));
    DataObject pointer{source, static_cast<std::uint32_t>(sizeof(Address)), "pointer"};
    pointer.referenced_address = *target;
    ASSERT_TRUE(context.add_data(std::move(pointer))) << "The synthetic source must be a valid non-overlapping unit";
    ASSERT_TRUE(context.add_reference(Reference{source, *target, ReferenceKind::data}));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == *target;
    })) << "An empty Reference callback has no source range and must not scan arbitrary data pointers";

    // A reference-added event may replay an existing relation from a code unit after Constant Propagation or an
    // architecture analyzer adds it. A standalone pointer data unit still cannot be a Reference code callback.
    const std::array<AnalysisEvent, 2> data_phase_events{
        AnalysisEvent{EventKind::data_added, {source}, 1U, false},
        AnalysisEvent{EventKind::reference_added, {source}, 2U, false},
    };
    analyzer.analyze(context, data_phase_events, cancellation);
    const auto descriptor = analyzer.descriptor();
    EXPECT_TRUE(descriptor.triggers.contains(EventKind::code_added));
    EXPECT_FALSE(descriptor.triggers.contains(EventKind::data_added));
    EXPECT_TRUE(descriptor.triggers.contains(EventKind::reference_added));
    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == *target;
    })) << "A data-only pointer source is not a code unit for OperandReferenceAnalyzer replay";
}

/// Verifies string creation clears only overlapped undefined Listing units and preserves both unaffected edges.
TEST(ReferenceAnalyzerTest, ReplacesUndefinedUnitsAroundReferencedString) {
    auto context = load_fixture("reference");
    constexpr std::array<std::string_view, 6> fixture_literals{
        "reference-fixture", "pointer-table-alpha", "pointer-table-bravo", "pointer-table-delta",
        "writable-table-alpha", "unscoped-reference-target"};
    std::optional<Address> selected_address;
    std::string_view selected_value;
    std::uint32_t string_size{};
    // Prefer the original literal, but skip any candidate already typed by the loader instead of clearing its CString.
    for (const std::string_view candidate : fixture_literals) {
        const auto address = find_reference_fixture_literal(context, candidate);
        if (!address || *address < 2U) {
            continue;
        }
        const auto candidate_size = static_cast<std::uint32_t>(candidate.size() + 1U);
        const Address candidate_start = *address - 2U;
        // The complete undefined placeholder includes two preserved bytes before and after the string extent.
        if (!is_unowned_reference_fixture_extent(context, candidate_start, candidate_size + 4U)) {
            continue;
        }
        selected_address = *address;
        selected_value = candidate;
        string_size = candidate_size;
        break;
    }
    ASSERT_TRUE(selected_address.has_value())
        << "The fixture must provide an unowned literal and two unowned edge bytes on each side";
    const Address string_address = *selected_address;
    const Address placeholder_start = string_address - 2U;
    const std::uint32_t placeholder_size = string_size + 4U;
    ASSERT_TRUE(context.add_data(
        DataObject{placeholder_start, placeholder_size, "undefined", {}, false, false, false, 1U}));

    ASSERT_TRUE(context.add_string(
        StringRecord{string_address, string_size, 1U, std::string{selected_value}, "string", true, false, false}));

    const auto prefix = context.data().find(placeholder_start);
    ASSERT_NE(prefix, context.data().end());
    EXPECT_EQ(prefix->second.type, "undefined");
    EXPECT_EQ(prefix->second.size, 2U);
    const auto defined = context.data().find(string_address);
    ASSERT_NE(defined, context.data().end());
    EXPECT_EQ(defined->second.type, "string");
    EXPECT_EQ(defined->second.value, selected_value);
    EXPECT_EQ(defined->second.size, string_size);
    EXPECT_EQ(defined->second.size, selected_value.size() + 1U)
        << "The defined extent must include the selected fixture literal's terminating NUL";
    const auto suffix = context.data().find(string_address + string_size);
    ASSERT_NE(suffix, context.data().end());
    EXPECT_EQ(suffix->second.type, "undefined");
    EXPECT_EQ(suffix->second.size, 2U);
}

/// Verifies p-code LOAD/STORE references match the exact Ghidra Listing rows in the Reference fixture.
TEST(AnalyzerPipelineTest, MaterializesMemoryReferences) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    // Copied from the exact Ghidra operand rows, including the two referenced string literals. The set assertion verifies
    // source, target, and operand identity instead of hiding regressions behind
    // a reference count.
    std::set<std::tuple<Address, Address, std::size_t, ReferenceAccess>> actual;
    for (const auto& reference : context.references()) {
        // Ghidra's expected rows here are instruction operands; loader-seeded data relations have no operand identity.
        if (reference.kind == ReferenceKind::data && reference.operand_index.has_value()) {
            actual.emplace(reference.source, reference.target, *reference.operand_index, reference.access);
        }
    }
    const std::set<std::tuple<Address, Address, std::size_t, ReferenceAccess>> expected{
        {0x140001000, 0x140002018, 1, ReferenceAccess::read}, {0x140001011, 0x140002000, 1, ReferenceAccess::read},
        {0x14000101C, 0x140003000, 1, ReferenceAccess::read}, {0x140001026, 0x140003000, 0, ReferenceAccess::write},
        {0x14000102D, 0x140003000, 1, ReferenceAccess::read}, {0x140001070, 0x140002130, 1, ReferenceAccess::read},
        {0x140001077, 0x140002138, 1, ReferenceAccess::read}, {0x140001091, 0x140003000, 0, ReferenceAccess::write},
        {0x140001098, 0x140003000, 1, ReferenceAccess::read}, {0x1400010A4, 0x140003000, 1, ReferenceAccess::read},
        {0x1400010AE, 0x140003000, 0, ReferenceAccess::write}, {0x1400010BA, 0x140003000, 1, ReferenceAccess::read},
        {0x1400010CB, 0x140003000, 0, ReferenceAccess::write}, {0x1400010D2, 0x140003000, 1, ReferenceAccess::read},
        {0x1400010E0, 0x140003028, 0, ReferenceAccess::write}};
    EXPECT_EQ(actual, expected);
}

/// Verifies benchmark compaction releases retained p-code without changing Reference's exact Ghidra-derived rows.
TEST(AnalyzerPipelineTest, CompactPcodeModePreservesMemoryReferences) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.retain_decoded_pcode = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    // Stored instructions must be compact while re-decoded candidate p-code still yields the complete keyed oracle set.
    EXPECT_TRUE(std::ranges::all_of(context.instructions(), [](const auto& entry) {
        return entry.second.instruction.pcode.empty();
    }));
    EXPECT_TRUE(std::ranges::any_of(context.instructions(), [](const auto& entry) {
        return entry.second.has_load_store_pcode;
    }));
    std::set<std::tuple<Address, Address, std::size_t, ReferenceAccess>> actual;
    for (const auto& reference : context.references()) {
        // Compact p-code is checked against decoded operand references, independently from loader-origin relations.
        if (reference.kind == ReferenceKind::data && reference.operand_index.has_value()) {
            actual.emplace(reference.source, reference.target, *reference.operand_index, reference.access);
        }
    }
    const std::set<std::tuple<Address, Address, std::size_t, ReferenceAccess>> expected{
        {0x140001000, 0x140002018, 1, ReferenceAccess::read}, {0x140001011, 0x140002000, 1, ReferenceAccess::read},
        {0x14000101C, 0x140003000, 1, ReferenceAccess::read}, {0x140001026, 0x140003000, 0, ReferenceAccess::write},
        {0x14000102D, 0x140003000, 1, ReferenceAccess::read}, {0x140001070, 0x140002130, 1, ReferenceAccess::read},
        {0x140001077, 0x140002138, 1, ReferenceAccess::read}, {0x140001091, 0x140003000, 0, ReferenceAccess::write},
        {0x140001098, 0x140003000, 1, ReferenceAccess::read}, {0x1400010A4, 0x140003000, 1, ReferenceAccess::read},
        {0x1400010AE, 0x140003000, 0, ReferenceAccess::write}, {0x1400010BA, 0x140003000, 1, ReferenceAccess::read},
        {0x1400010CB, 0x140003000, 0, ReferenceAccess::write}, {0x1400010D2, 0x140003000, 1, ReferenceAccess::read},
        {0x1400010E0, 0x140003028, 0, ReferenceAccess::write}};
    EXPECT_EQ(actual, expected);
}

/// Verifies p-code resolution keeps reverse-append precedence and falls back past unmapped or future facts.
TEST(ReferenceAnalyzerTest, ResolvesOnlyIndexedPrecedingPathStableFacts) {
    auto context = load_fixture("disassemble_entry_points");
    context.options() = {};
    context.options().reference = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size > 0x20U; });
    const auto data_region =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.readable && !region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    ASSERT_NE(data_region, context.image().memory_regions().end());
    const Address source = executable->start + 0x10U;
    const Address expected_target = data_region->start;
    const sleigh_runtime::Varnode location{"register", 0x28U, 8U};

    sleigh_runtime::Instruction instruction;
    instruction.address = source;
    instruction.length = 1U;
    instruction.pcode.push_back(sleigh_runtime::PcodeOp{
        sleigh_runtime::PcodeOpcode::load, std::nullopt, {location}, std::nullopt});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(source));

    // The newest eligible observation is unmapped, so the older mapped observation remains the usable answer.
    ASSERT_TRUE(context.add_constant_fact(ConstantFact{source, location, expected_target, true, source}));
    ASSERT_TRUE(context.add_constant_fact(
        ConstantFact{source - 1U, location, std::numeric_limits<Address>::max(), true, source}));
    // Later instructions and unstable path joins cannot override the eligible mapped fact at this source.
    ASSERT_TRUE(context.add_constant_fact(ConstantFact{source + 1U, location, expected_target + 1U, true, source}));
    ASSERT_TRUE(context.add_constant_fact(ConstantFact{source - 2U, location, expected_target + 2U, false, source}));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == expected_target &&
               reference.kind == ReferenceKind::data && reference.access == ReferenceAccess::read;
    }));
}

/// Verifies a path-stable scalar is not rebased as a PE RVA when resolving a P-code memory address.
TEST(ReferenceAnalyzerTest, DoesNotRebaseUnrelocatedPcodeFactAsPeRva) {
    auto context = load_reference_import_fixture();
    context.options() = {};
    context.options().reference = true;
    constexpr std::uint64_t scalar = 0xCCCCU;
    const auto rebased_target = context.image().rva_to_va(static_cast<pe::Rva>(scalar));
    ASSERT_TRUE(rebased_target.has_value());
    ASSERT_TRUE(context.image().find_memory_region(*rebased_target));
    EXPECT_FALSE(context.image().find_memory_region(scalar));

    const auto executable = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                         [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address source = executable->start + 0x300U;
    const sleigh_runtime::Varnode address_location{"register", 0x28U, 8U};
    sleigh_runtime::Instruction instruction;
    instruction.address = source;
    instruction.length = 1U;
    instruction.pcode.push_back(sleigh_runtime::PcodeOp{
        sleigh_runtime::PcodeOpcode::store, std::nullopt,
        {sleigh_runtime::Varnode{"const", 0U, 8U}, address_location, sleigh_runtime::Varnode{"const", scalar, 4U}},
        std::nullopt, 0U, 0U});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(source));
    ASSERT_TRUE(context.add_constant_fact(ConstantFact{source, address_location, scalar, true, source}));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::none_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == *rebased_target &&
               reference.kind == ReferenceKind::data;
    })) << "Ghidra resolves p-code constants in their address space and does not reinterpret them as PE RVAs";
}

/// Verifies an unrelated code event leaves a changed instruction untouched and its exact event creates the reference.
TEST(ReferenceAnalyzerTest, HonorsCodeAddedEventScope) {
    auto context = load_fixture("reference");
    context.options() = {};
    context.options().reference = true;
    context.options().reference_ascii_strings = true;
    context.options().reference_unicode_strings = false;
    const auto target = find_reference_fixture_literal(context, "unscoped-reference-target");
    ASSERT_TRUE(target.has_value());
    ASSERT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == *target;
    }));
    const auto executable = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                         [](const pe::MemoryRegion& region) {
                                             return region.executable && region.size > 2U;
                                         });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address source = executable->start;

    sleigh_runtime::Instruction instruction;
    instruction.address = source;
    instruction.length = 1U;
    instruction.operands.push_back(
        sleigh_runtime::Operand{"byte ptr [absolute]", sleigh_runtime::OperandKind::memory, *target});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent unrelated{EventKind::code_added, {source + 1U},
                                  context.instructions().at(source).code_added_sequence, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&unrelated, 1U}, cancellation);
    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == *target;
    }));

    const AnalysisEvent changed_instruction{EventKind::code_added, {source},
                                            context.instructions().at(source).code_added_sequence, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&changed_instruction, 1U}, cancellation);
    const auto added_string = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == *target;
    });
    ASSERT_NE(added_string, context.strings().end());
    EXPECT_EQ(added_string->value, "unscoped-reference-target");
}

/// Verifies a reAnalyzeAll-style full-scope callback reprocesses local Listing sources outside its seed addresses.
TEST(ReferenceAnalyzerTest, ReprocessesCandidatesForSyntheticFullScopeEvent) {
    auto context = load_fixture("reference");
    context.options() = {};
    context.options().reference = true;
    context.options().reference_ascii_strings = true;
    context.options().reference_unicode_strings = false;
    const auto target = find_reference_fixture_literal(context, "unscoped-reference-target");
    ASSERT_TRUE(target.has_value());
    ASSERT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        return string.address == *target;
    }));
    const auto executable = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                         [](const pe::MemoryRegion& region) {
                                             return region.executable && region.size > 2U;
                                         });
    ASSERT_NE(executable, context.image().memory_regions().end());

    sleigh_runtime::Instruction instruction;
    instruction.address = executable->start;
    instruction.length = 1U;
    instruction.operands.push_back(
        sleigh_runtime::Operand{"byte ptr [absolute]", sleigh_runtime::OperandKind::memory, *target});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    AnalysisEvent full_scope;
    full_scope.kind = EventKind::code_added;
    full_scope.addresses = {std::numeric_limits<Address>::max()};
    full_scope.reanalyze_all_scope = true;
    analyzer.analyze(context, std::span<const AnalysisEvent>{&full_scope, 1U}, cancellation);

    const auto added_string = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == *target;
    });
    ASSERT_NE(added_string, context.strings().end());
    EXPECT_EQ(added_string->value, "unscoped-reference-target");
    EXPECT_EQ(analyzer.descriptor().initial_reanalysis_event, EventKind::code_added);
}

/// Verifies a string created in an earlier Reference callback remains owned after a later source adds an interior read.
TEST(ReferenceAnalyzerTest, KeepsStringCreatedBeforeLaterInteriorReadCallback) {
    auto context = load_fixture("reference", "test_reference_table_interior_read.exe");
    context.options() = {};
    context.options().reference = true;
    context.options().reference_ascii_strings = true;
    const auto code_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) {
            return symbol.name && *symbol.name == "reference_table_interior_code_target";
        });
    ASSERT_NE(code_symbol, context.image().exported_symbols().end());
    const auto string_start = find_reference_fixture_literal(context, "reference-table-interior-read!");
    ASSERT_TRUE(string_start.has_value());

    // Add the two instructions in separate callback windows so the later source's interior read does not exist in
    // the ReferenceManager state observed by the earlier string callback.
    auto first_instruction = context.decode(code_symbol->address_va);
    ASSERT_TRUE(first_instruction.has_value());
    const Address first_source = first_instruction->address;
    const Address second_source = first_source + first_instruction->length;
    ASSERT_TRUE(context.define_instruction(std::move(*first_instruction)));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent first_callback{EventKind::code_added, {first_source},
                                       context.instructions().at(first_source).code_added_sequence, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&first_callback, 1U}, cancellation);
    const auto first_string = std::ranges::find_if(context.strings(), [&](const StringRecord& candidate) {
        return candidate.address == *string_start;
    });
    ASSERT_NE(first_string, context.strings().end())
        << "The first source reads the string base before the later callback contributes an interior reference";
    EXPECT_EQ(first_string->value, "reference-table-interior-read!");

    auto second_instruction = context.decode(second_source);
    ASSERT_TRUE(second_instruction.has_value());
    ASSERT_TRUE(context.define_instruction(std::move(*second_instruction)));
    const AnalysisEvent later_callback{EventKind::code_added, {second_source},
                                      context.instructions().at(second_source).code_added_sequence, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&later_callback, 1U}, cancellation);

    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == second_source && reference.target == *string_start + 10U &&
               reference.access == ReferenceAccess::read;
    })) << "The later callback must still publish its interior read even though the base is already defined as a string";
    const auto retained_string = std::ranges::find_if(context.strings(), [&](const StringRecord& candidate) {
        return candidate.address == *string_start;
    });
    ASSERT_NE(retained_string, context.strings().end());
    EXPECT_EQ(retained_string->value, "reference-table-interior-read!");
}

/// Verifies one batched Reference callback sees all source reads before it probes the string candidate.
TEST(ReferenceAnalyzerTest, BatchedCallbackRejectsBaseWithKnownInteriorRead) {
    auto context = load_fixture("reference", "test_reference_table_interior_read.exe");
    context.options() = {};
    context.options().reference = true;
    context.options().reference_ascii_strings = true;
    const auto code_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) {
            return symbol.name && *symbol.name == "reference_table_interior_code_target";
        });
    ASSERT_NE(code_symbol, context.image().exported_symbols().end());
    const auto string_start = find_reference_fixture_literal(context, "reference-table-interior-read!");
    ASSERT_TRUE(string_start.has_value());

    auto first_instruction = context.decode(code_symbol->address_va);
    ASSERT_TRUE(first_instruction.has_value());
    const Address first_source = first_instruction->address;
    const Address second_source = first_source + first_instruction->length;
    auto second_instruction = context.decode(second_source);
    ASSERT_TRUE(second_instruction.has_value());
    ASSERT_TRUE(context.define_instruction(std::move(*first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(*second_instruction)));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array<AnalysisEvent, 2> callback_batch{
        AnalysisEvent{EventKind::code_added, {first_source}, 1U, false},
        AnalysisEvent{EventKind::code_added, {second_source}, 2U, false},
    };
    analyzer.analyze(context, callback_batch, cancellation);

    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == first_source && reference.target == *string_start &&
               reference.access == ReferenceAccess::read;
    }));
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == second_source && reference.target == *string_start + 10U &&
               reference.access == ReferenceAccess::read;
    }));
    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& candidate) {
        return candidate.address == *string_start;
    })) << "The batch contains the interior edge before Reference evaluates the base candidate";
}

/// Verifies a Reference string probe consults bounded persisted incoming-reference pages on a repeated run.
TEST(ReferenceAnalyzerTest, PersistedInteriorReadRejectsStringOnRepeatedRun) {
    auto context = load_fixture("reference", "test_reference_table_interior_read.exe");
    context.options() = {};
    context.options().reference = true;
    context.options().reference_ascii_strings = true;
    const auto string_start = find_reference_fixture_literal(context, "reference-table-interior-read!");
    ASSERT_TRUE(string_start.has_value());
    const Address persisted_interior = *string_start + 10U;

    auto source = std::make_shared<ProjectModelReadSource>();
    source->references_to_pages = [persisted_interior](
                                      std::span<const recode::core::Address> targets, std::size_t offset,
                                      std::size_t limit)
        -> std::expected<std::vector<recode::core::ReferencePage>, std::string> {
        if (offset != 0U || limit != 1U)
            return std::unexpected(std::string{"unexpected persisted incoming-reference page request"});
        std::vector<recode::core::ReferencePage> pages(targets.size());
        for (std::size_t index{}; index < targets.size(); ++index) {
            auto& page = pages[index];
            page.offset = offset;
            if (targets[index].offset != persisted_interior)
                continue;
            page.total_count = 1U;
            recode::core::Reference reference;
            reference.id = recode::core::EntityId{"persisted-interior-string-read"};
            reference.source = recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x1000U};
            reference.target = targets[index];
            reference.kind = recode::core::ReferenceKind::data;
            page.references.push_back(std::move(reference));
        }
        return pages;
    };
    context.set_project_model_read_source(std::move(source));

    const auto result = probe_referenced_string(context, *string_start);

    EXPECT_EQ(result.encoding, ReferencedStringEncoding::ascii);
    EXPECT_FALSE(result.added)
        << "A persisted xref into the string must keep the candidate undefined, as on the original analysis pass";
    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& candidate) {
        return candidate.address == *string_start;
    }));
}

/// Verifies a broad Reference replay decodes candidate instructions from the pinned Listing stream without hydrating
/// them into the mutable instruction map.
TEST(ReferenceAnalyzerTest, RepeatedFullRescanReadsPersistedListingSources) {
    auto source_context = load_reference_pointer_cell_fixture();
    const auto entry_symbol = std::ranges::find_if(
        source_context.image().exported_symbols(), [](const auto& symbol) {
            return symbol.name && *symbol.name == "reference_pointer_entry";
        });
    const auto cell_symbol = std::ranges::find_if(
        source_context.image().exported_symbols(), [](const auto& symbol) {
            return symbol.name && *symbol.name == "reference_pointer_cell";
        });
    ASSERT_NE(entry_symbol, source_context.image().exported_symbols().end());
    ASSERT_NE(cell_symbol, source_context.image().exported_symbols().end());
    CancellationToken discovery_cancellation;
    ASSERT_GT(source_context.disassemble_flow(entry_symbol->address_va, &discovery_cancellation), 0U);
    const Address expected_target = cell_symbol->address_va;
    std::optional<Address> discovered_source_address;
    std::optional<sleigh_runtime::Instruction> persisted_decode;
    for (const auto& [address, record] : source_context.instructions()) {
        const auto* outgoing = source_context.reference_indices_from(address);
        if (outgoing == nullptr)
            continue;
        const auto& references = source_context.references();
        if (!std::ranges::any_of(*outgoing, [&](std::size_t index) {
                return index < references.size() && references[index].target == expected_target;
            }))
            continue;
        discovered_source_address = address;
        persisted_decode.emplace(record.instruction);
        break;
    }
    ASSERT_TRUE(discovered_source_address.has_value())
        << "disassembly must establish the fixture's pointer-cell source edge";
    ASSERT_TRUE(persisted_decode.has_value());
    const Address source_address = *discovered_source_address;

    auto context = load_reference_pointer_cell_fixture();
    context.options() = {};
    context.options().reference = true;
    context.options().reference_pointer_references = false;
    context.options().reference_ascii_strings = false;
    context.options().reference_unicode_strings = false;
    EXPECT_FALSE(context.instructions().contains(source_address));

    auto source = std::make_shared<ProjectModelReadSource>();
    recode::core::contracts::ListingQueryRecord row;
    row.instruction = recode::core::materialize_decoded_instruction(
        *persisted_decode, recode::core::Address{recode::core::AddressSpaceId{"ram"}, source_address});
    row.module_id = "x86-64";
    source->visit_listing_record_batches = [row](const ProjectListingRecordBatchVisitor& visitor)
        -> std::expected<void, std::string> {
        return visitor(std::span<const recode::core::contracts::ListingQueryRecord>{&row, 1U});
    };
    context.set_project_model_read_source(std::move(source));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    EXPECT_FALSE(context.instructions().contains(source_address))
        << "persisted source decoding must stay in the bounded transient Listing batch";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == source_address && reference.target == expected_target;
    })) << "full replay must recreate the source edge from the persisted instruction";
}

/// Verifies Reference replays an outgoing edge available only from the persisted project query.
TEST(ReferenceAnalyzerTest, RepeatedFullRescanReplaysPersistedOutgoingReferences) {
    auto context = load_fixture("reference", "test_reference_found_code_bookmark.exe");
    const auto entry = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name && *symbol.name == "reference_found_code_entry";
    });
    ASSERT_NE(entry, context.image().exported_symbols().end());
    const Address source_address = entry->address_va;
    const Address target = source_address + 8U;
    ASSERT_TRUE(context.image().find_memory_region(target));

    context.options() = {};
    context.options().create_analysis_bookmarks = true;
    context.options().reference = true;
    context.options().seed_provider_functions = false;
    EXPECT_TRUE(context.instructions().empty());

    auto decoded = context.decode(source_address);
    ASSERT_TRUE(decoded);
    recode::core::contracts::ListingQueryRecord row;
    row.instruction = recode::core::materialize_decoded_instruction(
        *decoded, recode::core::Address{recode::core::AddressSpaceId{"ram"}, source_address});
    row.module_id = "x86-64";

    auto source = std::make_shared<ProjectModelReadSource>();
    source->visit_listing_record_batches = [row](const ProjectListingRecordBatchVisitor& visitor)
        -> std::expected<void, std::string> {
        return visitor(std::span<const recode::core::contracts::ListingQueryRecord>{&row, 1U});
    };
    source->references_from_pages = [source_address, target](
                                        std::span<const recode::core::Address> sources, std::size_t offset,
                                        std::size_t limit)
        -> std::expected<std::vector<recode::core::ReferencePage>, std::string> {
        if (offset != 0U || limit != 16U || sources.size() != 1U ||
            sources.front() != recode::core::Address{recode::core::AddressSpaceId{"ram"}, source_address})
            return std::unexpected(std::string{"unexpected persisted outgoing-reference query"});
        recode::core::ReferencePage page;
        page.offset = offset;
        page.total_count = 1U;
        recode::core::Reference reference;
        reference.id = recode::core::EntityId{"persisted-reference-to-unowned-code"};
        reference.source = sources.front();
        reference.target = recode::core::Address{recode::core::AddressSpaceId{"ram"}, target};
        reference.kind = recode::core::ReferenceKind::data;
        reference.access = recode::core::ReferenceAccess::unspecified;
        page.references.push_back(std::move(reference));
        return std::vector<recode::core::ReferencePage>{std::move(page)};
    };
    context.set_project_model_read_source(std::move(source));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    EXPECT_FALSE(context.instructions().contains(source_address))
        << "the broad replay must not hydrate the full persisted Listing into the mutable overlay";
    EXPECT_TRUE(context.instructions().contains(target))
        << "the persisted outgoing DATA edge must drive the same pseudo-subroutine validation path";
    EXPECT_TRUE(std::ranges::any_of(context.bookmarks(), [&](const Bookmark& bookmark) {
        return bookmark.address == target && bookmark.category == "Found Code";
    })) << "a persisted source relation must produce the normal Reference discovery fact";
}

/// Verifies pre-existing base and interior reads prevent a CTA pointer from creating a short Reference string, after
/// which the standalone ASCII analyzer can materialize the Ghidra-aligned full extent.
TEST(ReferenceAnalyzerTest, ExistingInteriorReadAllowsAsciiToCreateAlignedTableString) {
    auto context = load_fixture("reference", "test_reference_table_interior_read.exe");
    auto& options = context.options();
    options = {};
    options.create_address_tables = true;
    options.reference = true;
    options.ascii_strings = true;
    options.reference_ascii_strings = true;
    options.ascii_minimum_length = 5U;
    options.ascii_alignment = 1U;
    options.ascii_end_alignment = 4U;
    options.ascii_require_null_termination = true;
    options.ascii_allow_existing_substrings = true;
    options.ascii_allow_middle_references = true;
    options.address_table_minimum_entries = 2U;
    options.address_table_alignment = 4U;
    options.address_table_pointer_alignment = 1U;
    options.address_table_relocation_guide = true;

    const auto code_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) {
            return symbol.name && *symbol.name == "reference_table_interior_code_target";
        });
    ASSERT_NE(code_symbol, context.image().exported_symbols().end());
    const auto string_start = find_reference_fixture_literal(context, "reference-table-interior-read!");
    ASSERT_TRUE(string_start.has_value());

    // Seed both source instructions before the table callback so Reference sees the base and interior reads together.
    auto first_instruction = context.decode(code_symbol->address_va);
    ASSERT_TRUE(first_instruction.has_value());
    const Address first_source = first_instruction->address;
    const Address second_source = first_source + first_instruction->length;
    auto second_instruction = context.decode(second_source);
    ASSERT_TRUE(second_instruction.has_value());
    ASSERT_TRUE(context.define_instruction(std::move(*first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(*second_instruction)));
    ASSERT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == second_source && reference.target == *string_start + 10U &&
               reference.access == ReferenceAccess::read;
    })) << "The prelisted interior source must already contribute its default READ relation before the manager starts";

    CancellationToken cancellation;
    CreateAddressTablesAnalyzer address_tables;
    address_tables.analyze(context, {}, cancellation);
    ASSERT_FALSE(context.address_tables().empty());
    ReferenceAnalyzer references;
    references.analyze(context, {}, cancellation);
    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& candidate) {
        return candidate.address == *string_start;
    })) << "Reference must leave the candidate undefined because the prelisted code reads its interior";

    AsciiStringsAnalyzer ascii_strings;
    ascii_strings.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == first_source && reference.target == *string_start &&
               reference.access == ReferenceAccess::read;
    }));
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == second_source && reference.target == *string_start + 10U &&
               reference.access == ReferenceAccess::read;
    }));
    const auto string = std::ranges::find_if(context.strings(), [&](const StringRecord& candidate) {
        return candidate.address == *string_start;
    });
    ASSERT_NE(string, context.strings().end())
        << "ASCII Strings should find the still-undefined target after Reference observes its interior read";
    EXPECT_EQ(string->value, "reference-table-interior-read!");
    EXPECT_EQ(string->size, 32U)
        << "ASCII Strings includes the terminator and one valid zero byte to reach four-byte end alignment; aligned="
        << string->aligned;
}

/// Verifies a Ghidra-style address operand can seed delayed code disassembly without creating a function itself.
TEST(ReferenceAnalyzerTest, DisassemblesValidatedAddressTargetsWithoutCreatingFunctions) {
    auto context = load_fixture("reference");
    context.options() = {};
    context.options().reference = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size > 8U; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address target = executable->start;
    // Keep the synthetic source out of the executable proof walk and away from loader-owned section starts.
    const auto source_value = find_unowned_reference_fixture_source(context, 1U);
    ASSERT_TRUE(source_value.has_value()) << "The synthetic source requires a mapped unowned non-executable byte";
    const Address source = *source_value;
    ASSERT_NE(source, target);
    ASSERT_TRUE(context.decode(target));
    ASSERT_FALSE(context.instructions().contains(target));

    // A synthetic code unit models the already-referenced instruction operand while keeping the target bytes undefined.
    sleigh_runtime::Instruction source_instruction;
    source_instruction.address = source;
    source_instruction.length = 1U;
    source_instruction.operands.push_back(
        sleigh_runtime::Operand{"function address", sleigh_runtime::OperandKind::address, target});
    ASSERT_TRUE(context.define_instruction(std::move(source_instruction)));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent event{EventKind::code_added, {source}, 1U, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&event, 1U}, cancellation);

    EXPECT_TRUE(context.instructions().contains(target));
    EXPECT_EQ(context.function_at(target), nullptr);
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == target && reference.kind == ReferenceKind::data &&
               reference.access == ReferenceAccess::unspecified;
    }));
}

/// Verifies Reference does not reinterpret mapped data as code when Ghidra's execute-set option is enabled.
TEST(ReferenceAnalyzerTest, RespectsExecuteFlagForPointerToCodeCandidates) {
    auto context = load_fixture("reference");
    context.options() = {};
    context.options().reference = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size > 0x20U; });
    const auto data_region = std::find_if(
        context.image().memory_regions().begin(), context.image().memory_regions().end(),
        [](const pe::MemoryRegion& region) { return region.readable && !region.executable && region.size > 0U; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    ASSERT_NE(data_region, context.image().memory_regions().end());
    ASSERT_TRUE(context.options().respect_execute_flag);

    const Address source = executable->start + 0x10U;
    const Address target = data_region->start;
    ASSERT_FALSE(context.image().is_executable(target));
    ASSERT_FALSE(context.instructions().contains(target));

    // Address-kind operands are the Reference path that probes possible pointer-to-code targets without a LOAD/STORE.
    sleigh_runtime::Instruction source_instruction;
    source_instruction.address = source;
    source_instruction.length = 1U;
    source_instruction.operands.push_back(
        sleigh_runtime::Operand{"data address", sleigh_runtime::OperandKind::address, target});
    ASSERT_TRUE(context.define_instruction(std::move(source_instruction)));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent event{EventKind::code_added, {source}, 1U, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&event, 1U}, cancellation);

    // The explicit address relation remains observable, but a non-executable target must not create Listing code.
    EXPECT_FALSE(context.instructions().contains(target));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == target && reference.kind == ReferenceKind::data &&
               reference.access == ReferenceAccess::unspecified;
    }));
}

/// Verifies Reference accepts a subroutine path containing CMOV's internal p-code CBRANCH and attaches Ghidra's
/// `Found Code` bookmark to the instruction-derived, otherwise unowned target. The x86-derived source relation is
/// supplied before the callback; no function-start analyzer is enabled to mask Reference's pseudo-flow decision.
TEST(ReferenceAnalyzerTest, CreatesFoundCodeBookmarkForInstructionDerivedSubroutine) {
    auto context = load_fixture("reference", "test_reference_found_code_bookmark.exe");
    const auto entry = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name && *symbol.name == "reference_found_code_entry";
    });
    ASSERT_NE(entry, context.image().exported_symbols().end());

    context.options() = {};
    context.options().create_analysis_bookmarks = true;
    context.options().disassemble_entry_points = false;
    context.options().constant_propagation = false;
    context.options().reference = true;
    context.options().seed_provider_functions = false;

    const auto source_instruction = context.decode(entry->address_va);
    ASSERT_TRUE(source_instruction);
    ASSERT_EQ(source_instruction->mnemonic, "LEA");
    ASSERT_TRUE(context.define_instruction(std::move(*source_instruction)));
    // The deterministic MASM fixture emits seven-byte LEA, one-byte RET, then the two-instruction target.
    const Address target = entry->address_va + 8U;
    ASSERT_TRUE(context.image().find_memory_region(target));
    const std::array diagnostic_addresses{target};
    context.set_diagnostic_trace_addresses(diagnostic_addresses);
    std::vector<std::string> trace_phases;
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Reference" && progress.phase.starts_with("TRACE reference-candidate ")) {
            trace_phases.push_back(progress.phase);
        }
    });
    Reference x86_derived_reference{entry->address_va, target, ReferenceKind::data, 1U};
    x86_derived_reference.x86_constant_reference_source = true;
    ASSERT_TRUE(context.add_reference(std::move(x86_derived_reference)));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    ASSERT_TRUE(context.instructions().contains(target))
        << "Reference must validate and disassemble the target before adding its discovery bookmark; trace="
        << ::testing::PrintToString(trace_phases);
    const auto cmov = context.instructions().find(target + 3U);
    ASSERT_NE(cmov, context.instructions().end()) << "the target's JMP path must reach the CMOV regression instruction";
    EXPECT_EQ(cmov->second.instruction.mnemonic, "CMOVL");
    EXPECT_EQ(cmov->second.instruction.flow.kind, sleigh_runtime::FlowKind::none)
        << "CMOV's p-code CBRANCH skips an internal register write and must not reject the containing subroutine";
    EXPECT_EQ(context.function_at(target), nullptr)
        << "Ghidra records the Found Code bookmark without promoting this Reference target into a function";
    EXPECT_TRUE(std::ranges::any_of(context.bookmarks(), [&](const Bookmark& bookmark) {
        return bookmark.address == target && bookmark.category == "Found Code" &&
               bookmark.comment == "Found code from operand reference";
    })) << "Ghidra's OperandReferenceAnalyzer marks valid code targets reached from instructions";
    EXPECT_TRUE(std::ranges::any_of(trace_phases, [&](const std::string& phase) {
        return phase.find(std::format("target=0x{:X}", target)) != std::string::npos &&
               phase.find("decision=accepted reason=pseudo_subroutine_valid") != std::string::npos;
    })) << "address-filtered Reference diagnostics should record a validated code target";
}

/// Verifies the analyzer's accepted code bookmark survives after its target becomes a Listing instruction.
/// The fixture's short unconditional jump reaches the next instruction. Ghidra validates the unlisted target, then
/// disassembles it; a later pseudo-validation sees the final Listing and rejects overlap.
TEST(ReferenceAnalyzerTest, RetainsFoundCodeBookmarkAfterAcceptedJumpTargetBecomesListed) {
    auto context = load_fixture("reference", "test_reference_jump_to_next.exe");
    const auto entry = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name && *symbol.name == "reference_jump_to_next_entry";
    });
    ASSERT_NE(entry, context.image().exported_symbols().end());

    context.options() = {};
    context.options().create_analysis_bookmarks = true;
    context.options().disassemble_entry_points = false;
    context.options().constant_propagation = false;
    context.options().reference = true;
    context.options().seed_provider_functions = false;

    const auto source_instruction = context.decode(entry->address_va);
    ASSERT_TRUE(source_instruction);
    ASSERT_EQ(source_instruction->mnemonic, "LEA");
    ASSERT_TRUE(context.define_instruction(std::move(*source_instruction)));
    const Address target = entry->address_va + 8U;
    ASSERT_TRUE(context.image().find_memory_region(target));
    const std::array diagnostic_addresses{target};
    context.set_diagnostic_trace_addresses(diagnostic_addresses);
    std::vector<std::string> trace_phases;
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Reference" && progress.phase.starts_with("TRACE reference-candidate ")) {
            trace_phases.push_back(progress.phase);
        }
    });
    Reference x86_derived_reference{entry->address_va, target, ReferenceKind::data, 1U};
    x86_derived_reference.x86_constant_reference_source = true;
    ASSERT_TRUE(context.add_reference(std::move(x86_derived_reference)));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    ASSERT_TRUE(context.instructions().contains(target))
        << "Reference should disassemble the target after validating its initially unowned body";
    EXPECT_TRUE(std::ranges::any_of(context.bookmarks(), [&](const Bookmark& bookmark) {
        return bookmark.address == target && bookmark.category == "Found Code" &&
               bookmark.comment == "Found code from operand reference";
    })) << "the discovery bookmark persists after the target instruction is added to the Listing";
    EXPECT_TRUE(std::ranges::any_of(trace_phases, [&](const std::string& phase) {
        return phase.find(std::format("target=0x{:X}", target)) != std::string::npos &&
               phase.find("decision=accepted reason=pseudo_subroutine_valid") != std::string::npos;
    })) << "the first Reference validation should accept the previously unowned target";
}

/// Verifies the exact pseudo-flow gate where a conditional jump targets its own fall-through.
TEST(ReferenceAnalyzerTest, RejectsConditionalJumpTargetEqualToFallthrough) {
    auto context = load_fixture("reference", "test_reference_conditional_jump_to_next.exe");
    const auto entry = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name && *symbol.name == "reference_conditional_jump_to_next_entry";
    });
    ASSERT_NE(entry, context.image().exported_symbols().end());

    context.options() = {};
    context.options().create_analysis_bookmarks = true;
    context.options().disassemble_entry_points = false;
    context.options().constant_propagation = false;
    context.options().reference = true;
    context.options().seed_provider_functions = false;

    const auto source_instruction = context.decode(entry->address_va);
    ASSERT_TRUE(source_instruction);
    ASSERT_EQ(source_instruction->mnemonic, "LEA");
    ASSERT_TRUE(context.define_instruction(std::move(*source_instruction)));
    const Address target = entry->address_va + 8U;
    ASSERT_TRUE(context.image().find_memory_region(target));
    const std::array diagnostic_addresses{target};
    context.set_diagnostic_trace_addresses(diagnostic_addresses);
    std::vector<std::string> trace_phases;
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Reference" && progress.phase.starts_with("TRACE reference-candidate ")) {
            trace_phases.push_back(progress.phase);
        }
    });
    Reference x86_derived_reference{entry->address_va, target, ReferenceKind::data, 1U};
    x86_derived_reference.x86_constant_reference_source = true;
    ASSERT_TRUE(context.add_reference(std::move(x86_derived_reference)));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    EXPECT_FALSE(context.instructions().contains(target))
        << "Reference must not disassemble a candidate rejected by the conditional self-fall-through gate";
    EXPECT_FALSE(std::ranges::any_of(context.bookmarks(), [&](const Bookmark& bookmark) {
        return bookmark.address == target && bookmark.category == "Found Code";
    })) << "rejected conditional-branch targets must not receive a Found Code bookmark";
    EXPECT_TRUE(std::ranges::any_of(trace_phases, [&](const std::string& phase) {
        return phase.find(std::format("target=0x{:X}", target)) != std::string::npos &&
               phase.find("decision=rejected reason=jump_targets_own_fallthrough") != std::string::npos;
    })) << "address diagnostics should identify the exact Ghidra pseudo-flow gate";
}

/// Verifies an address-only LEA with no Ghidra Listing reference cannot trigger Reference disassembly or invent a call target.
TEST(ReferenceAnalyzerTest, IgnoresReferenceFreeLeaAsSubroutineTarget) {
    auto context = load_reference_discovered_calls_fixture();
    context.options() = {};
    context.options().disassemble_entry_points = true;
    context.options().subroutine_references = true;
    context.options().reference = true;
    context.options().constant_propagation = false;
    context.options().seed_provider_functions = false;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    constexpr Address lea_source = 0x140001025U;
    constexpr Address hidden_call_source = 0x140001040U;
    constexpr Address hidden_call_target = 0x140001046U;
    ASSERT_TRUE(context.instructions().contains(lea_source));
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.source == lea_source && reference.target == hidden_call_source;
    })) << "Ghidra's Listing has no reference for this LEA operand, so Reference must not synthesize one";
    EXPECT_FALSE(context.instructions().contains(hidden_call_source))
        << "the reference-free LEA target must stay outside the Listing";
    EXPECT_EQ(context.function_at(hidden_call_target), nullptr)
        << "Subroutine References must not consume a CALL hidden behind a reference-free LEA";
}

/// Verifies a data read that points into executable bytes is not reclassified as a subroutine candidate.
TEST(ReferenceAnalyzerTest, DoesNotDisassembleReadAccessTargetsAsCode) {
    auto context = load_fixture("reference");
    context.options() = {};
    context.options().reference = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size > 8U; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address target = executable->start;
    // Keep the synthetic source out of the executable proof walk and away from loader-owned section starts.
    const auto source_value = find_unowned_reference_fixture_source(context, 1U);
    ASSERT_TRUE(source_value.has_value()) << "The synthetic source requires a mapped unowned non-executable byte";
    const Address source = *source_value;
    ASSERT_NE(source, target);
    ASSERT_TRUE(context.decode(target));
    const std::array diagnostic_addresses{target};
    context.set_diagnostic_trace_addresses(diagnostic_addresses);
    std::vector<std::string> trace_phases;
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Reference" && progress.phase.starts_with("TRACE reference-candidate ")) {
            trace_phases.push_back(progress.phase);
        }
    });

    // LOAD p-code ties the operand to a read so the Ghidra read/write exclusion is exercised directly.
    sleigh_runtime::Instruction source_instruction;
    source_instruction.address = source;
    source_instruction.length = 1U;
    source_instruction.operands.push_back(
        sleigh_runtime::Operand{"qword ptr [function address]", sleigh_runtime::OperandKind::memory, target});
    source_instruction.pcode.push_back(sleigh_runtime::PcodeOp{
        sleigh_runtime::PcodeOpcode::load, std::nullopt, {sleigh_runtime::Varnode{"const", target, 8U}},
        std::nullopt, 0U, 0U});
    ASSERT_TRUE(context.define_instruction(std::move(source_instruction)));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent event{EventKind::code_added, {source}, 1U, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&event, 1U}, cancellation);

    EXPECT_FALSE(context.instructions().contains(target));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == target && reference.access == ReferenceAccess::read;
    }));
    EXPECT_TRUE(std::ranges::any_of(trace_phases, [&](const std::string& phase) {
        return phase.find(std::format("target=0x{:X}", target)) != std::string::npos &&
               phase.find("decision=rejected reason=reference_access_is_read_or_write") != std::string::npos;
    })) << "address-filtered Reference diagnostics should identify the read-access candidate gate";
}
/// Verifies unrestricted repeat analysis requeues existing listing state and
/// remains idempotent instead of reseeding only the PE entry point.
TEST(AnalyzerPipelineTest, ReAnalyzeAllIsIdempotentForExistingListing) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);
    const auto instruction_count = context.instructions().size();
    const auto reference_count = context.references().size();
    const auto repeated = manager.re_analyze_all();
    ASSERT_TRUE(repeated.completed);
    EXPECT_EQ(context.instructions().size(), instruction_count);
    EXPECT_EQ(context.references().size(), reference_count);
}

/// Verifies a register-relative displacement is not mistaken for an absolute
/// image address when no typed operand value is available.
TEST(AnalyzerPipelineTest, IgnoresRegisterRelativeHexDisplacements) {
    auto context = load_fixture("disassemble_entry_points");
    context.options() = {};
    context.options().reference = true;
    context.options().constant_propagation = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    sleigh_runtime::Instruction instruction;
    instruction.address = executable->start + 0x300U;
    instruction.length = 1;
    instruction.operands.push_back(
        sleigh_runtime::Operand{"qword ptr [rsp + 0x8]", sleigh_runtime::OperandKind::memory, std::nullopt});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze(std::array<Address, 1>{executable->start + 0x300U});
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(std::none_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == executable->start + 0x300U;
    }));
}

/// Verifies constant propagation cannot turn an unknown register-relative write into a reference to PE header text.
/// Ghidra's Listing probe for `resource_lookup` records these stores at negative register-space offsets (`0x-58` and
/// neighbors), so the DOS-mode sentence at image address `0x140000065` is not a valid target string.
TEST(ReferenceAnalyzerTest, DoesNotReferenceDosHeaderTextFromUnresolvedRegisterRelativeStores) {
    auto context = load_reference_import_fixture();
    context.options() = {};
    context.options().constant_propagation = true;
    context.options().reference = true;
    context.options().reference_ascii_strings = true;
    constexpr Address function_entry = 0x1400013F0U;
    constexpr Address dos_stub_text = 0x140000065U;
    ASSERT_TRUE(context.create_function(function_entry, "resource_lookup"));

    ConstantPropagationAnalyzer propagation;
    CancellationToken cancellation;
    propagation.analyze(context, {}, cancellation);
    ASSERT_FALSE(cancellation.is_cancelled());

    ReferenceAnalyzer reference;
    reference.analyze(context, {}, cancellation);
    EXPECT_FALSE(std::ranges::any_of(context.references(), [dos_stub_text](const Reference& item) {
        return item.target == dos_stub_text && item.access == ReferenceAccess::write;
    }));
    EXPECT_FALSE(std::ranges::any_of(context.strings(), [dos_stub_text](const StringRecord& item) {
        return item.address == dos_stub_text;
    }));
}

/// Verifies Reference consumes a Constant Propagation DATA edge to create Ghidra's short UTF-16 string.
/// The integration fixture stores a relocated pointer through an unknown argument, so this checks the analyzer handoff
/// from SymbolicPropogator's stored-value hook into OperandReferenceAnalyzer's string probe.
TEST(ReferenceAnalyzerTest, CreatesUnicodeStringFromPropagatedStoredPointerReference) {
    auto context = load_fixture("constant_propagation", "test_stored_pointer_reference.exe");
    /// Finds an exported fixture symbol so the regression is independent of linker section placement.
    /// @param name Exact C symbol spelling emitted by the deterministic fixture linker.
    /// @return Exported symbol record, or the end iterator when the fixture is malformed.
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto store_entry = find_export("store_unicode_pointer_through_argument");
    const auto target = find_export("stored_unicode_reference_text");
    ASSERT_NE(store_entry, context.image().exported_symbols().end());
    ASSERT_NE(target, context.image().exported_symbols().end());

    context.options() = {};
    context.options().constant_propagation = true;
    context.options().reference = true;
    context.options().ascii_strings = false;
    context.options().seed_provider_functions = false;
    ASSERT_GT(context.disassemble_flow(store_entry->address_va), 0U)
        << "The fixture must decode a pointer load followed by a store through the caller-provided destination";
    ASSERT_TRUE(context.create_function(store_entry->address_va));

    ConstantPropagationAnalyzer propagation;
    CancellationToken cancellation;
    propagation.analyze(context, std::span<const AnalysisEvent>{}, cancellation);
    ASSERT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.analysis_source && reference.target == target->address_va &&
               reference.kind == ReferenceKind::data && context.function_containing(reference.source) != nullptr &&
               context.function_containing(reference.source)->entry == store_entry->address_va;
    })) << "Constant Propagation must expose the known stored pointer as a source reference";

    ReferenceAnalyzer analyzer;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    const auto found = std::find_if(context.strings().begin(), context.strings().end(), [&](const StringRecord& item) {
        return item.address == target->address_va;
    });
    ASSERT_NE(found, context.strings().end())
        << "Reference must inspect existing code references before deciding whether the target is a string";
    EXPECT_EQ(found->value, "ja-JP");
    EXPECT_EQ(found->character_width, 2U);
    EXPECT_EQ(found->size, 12U);
}

/// Verifies the full Reference-to-ASCII sequence preserves Ghidra's later aligned string when Reference leaves it undefined.
/// The fixture's constant-propagated stack store reaches ASCII text, while Ghidra's Reference stage leaves that target
/// undefined and lets the whole-memory ASCII scan create a 24-byte extent including its accepted zero padding.
TEST(ReferenceAnalyzerTest, AlignsAsciiStringAfterStoredPointerReference) {
    auto context = load_fixture("constant_propagation", "test_stored_pointer_reference.exe");
    /// Finds an exported fixture symbol so the regression is independent of linker section placement.
    /// @param name Exact C symbol spelling emitted by the deterministic fixture linker.
    /// @return Exported symbol record, or the end iterator when the fixture is malformed.
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto store_entry = find_export("store_pointer_through_argument");
    const auto target = find_export("stored_reference_text");
    ASSERT_NE(store_entry, context.image().exported_symbols().end());
    ASSERT_NE(target, context.image().exported_symbols().end());

    auto& options = context.options();
    options = {};
    options.constant_propagation = true;
    options.reference = true;
    options.reference_ascii_strings = false;
    options.ascii_strings = true;
    options.seed_provider_functions = false;
    ASSERT_TRUE(context.instructions().empty())
        << "The native and Ghidra managers must begin from the same import-time Listing state";

    options.disassemble_entry_points = true;
    options.function_start_search = true;
    options.subroutine_references = true;

    struct TargetDataMutation {
        std::string analyzer;
        std::uint64_t sequence{};
        std::uint32_t size{};
        std::string type;
    };
    /// Delegates Reference unchanged while retaining its scheduler inputs for this regression's causal trace.
    class TracedReferenceAnalyzer final : public Analyzer {
    public:
        /// Returns the wrapped analyzer's descriptor so dependency and priority scheduling remain unchanged.
        /// @return The production Reference analyzer descriptor.
        [[nodiscard]] AnalyzerDescriptor descriptor() const override {
            return implementation_.descriptor();
        }

        /// Records one callback's event kinds, then delegates the original analysis without changing its inputs.
        /// @param analysis_context Listing and PE state supplied by the manager.
        /// @param events Exact coalesced scheduler events received by Reference.
        /// @param cancellation Cooperative cancellation token forwarded to Reference.
        void analyze(AnalysisContext& analysis_context, std::span<const AnalysisEvent> events,
                     CancellationToken& cancellation) override {
            std::vector<std::string> input;
            input.reserve(events.size());
            for (const auto& event : events) {
                input.push_back(std::string(event_name(event.kind)) + "@" + std::to_string(event.sequence) +
                                ".." + std::to_string(event.last_sequence) + " addresses=" +
                                std::to_string(event.addresses.size()) + " batches=" +
                                std::to_string(event.address_batches.size()));
            }
            invocations.push_back(std::move(input));
            implementation_.analyze(analysis_context, events, cancellation);
        }

        /// Preserves the production analyzer's removal behavior if the fixture ever schedules a deletion.
        /// @param analysis_context Listing and PE state supplied by the manager.
        /// @param events Removed scheduler events received by Reference.
        /// @param cancellation Cooperative cancellation token forwarded to Reference.
        void removed(AnalysisContext& analysis_context, std::span<const AnalysisEvent> events,
                     CancellationToken& cancellation) override {
            implementation_.removed(analysis_context, events, cancellation);
        }

        /// Names scheduler events relevant to determining why Reference revisited the stored-pointer source.
        /// @param kind Event category emitted by the analysis context.
        /// @return Stable diagnostic label for the event category.
        [[nodiscard]] static std::string_view event_name(EventKind kind) noexcept {
            switch (kind) {
            case EventKind::code_added:
                return "code_added";
            case EventKind::address_table_added:
                return "address_table_added";
            case EventKind::constant_added:
                return "constant_added";
            case EventKind::external_added:
                return "external_added";
            case EventKind::reference_added:
                return "reference_added";
            default:
                return "other";
            }
        }

        /// Per-callback event trace retained for the final assertion diagnostic.
        std::vector<std::vector<std::string>> invocations;

    private:
        /// Stateful production implementation whose indexes must survive repeated manager callbacks.
        ReferenceAnalyzer implementation_;
    };
    std::vector<TargetDataMutation> target_mutations;
    // This observer attributes only the fixture target's committed data writes, making the failing final extent
    // traceable to one analyzer callback without adding hot-loop logging to production analysis.
    context.set_event_observer([&](const AnalysisContext& observed, const AnalysisMutation& mutation) {
        if (mutation.kind != EventKind::data_added || mutation.address != target->address_va || mutation.removed) {
            return;
        }
        const auto data = observed.data().find(target->address_va);
        if (data == observed.data().end()) {
            return;
        }
        target_mutations.push_back(TargetDataMutation{std::string(observed.active_analyzer_name()), mutation.sequence,
                                                      data->second.size, data->second.type});
    });

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartPreAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartFunctionAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartPostAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartDataPostAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<X86ConstantReferenceAnalyzer>());
    auto traced_reference = std::make_unique<TracedReferenceAnalyzer>();
    auto* reference_trace = traced_reference.get();
    manager.register_analyzer(std::move(traced_reference));
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    ASSERT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.analysis_source && reference.target == target->address_va &&
               reference.kind == ReferenceKind::data && context.function_containing(reference.source) != nullptr &&
               context.function_containing(reference.source)->entry == store_entry->address_va;
    })) << "Constant Propagation must expose the stored pointer target to the analyzer worklist";

    const auto found = std::ranges::find_if(context.strings(), [&](const StringRecord& item) {
        return item.address == target->address_va;
    });
    ASSERT_NE(found, context.strings().end());
    EXPECT_EQ(found->value, "StoredReferenceTarget");
    std::string mutation_trace;
    for (const auto& mutation : target_mutations) {
        mutation_trace += "\n  seq=" + std::to_string(mutation.sequence) + " analyzer=" + mutation.analyzer +
                          " type=" + mutation.type + " size=" + std::to_string(mutation.size);
    }
    for (const auto& reference : context.references()) {
        if (reference.target != target->address_va || reference.kind != ReferenceKind::data) {
            continue;
        }
        const auto instruction = context.instructions().find(reference.source);
        const auto* owner = context.function_containing(reference.source);
        mutation_trace += "\n  target edge source=0x" + std::format("{:X}", reference.source) +
                          " seq=" + std::to_string(reference.reference_added_sequence) +
                          " code_seq=" + (instruction == context.instructions().end()
                                               ? std::string{"<none>"}
                                               : std::to_string(instruction->second.code_added_sequence)) +
                          " by_reference=" + (instruction != context.instructions().end() &&
                                                       instruction->second.code_added_by_reference
                                                   ? "true"
                                                   : "false") +
                          " owner=" + (owner == nullptr ? "<none>" : std::format("0x{:X}", owner->entry));
    }
    for (std::size_t invocation_index = 0U; invocation_index < reference_trace->invocations.size(); ++invocation_index) {
        mutation_trace += "\n  Reference invocation " + std::to_string(invocation_index + 1U) + ":";
        for (const auto& event : reference_trace->invocations[invocation_index]) {
            mutation_trace += " " + event;
        }
    }
    EXPECT_EQ(found->size, 24U)
        << "Ghidra's ASCII Strings pass includes the terminator and two accepted alignment bytes. Target writes:"
        << (mutation_trace.empty() ? " <none>" : mutation_trace);
}

} // namespace
} // namespace recode::analyzer::tests
