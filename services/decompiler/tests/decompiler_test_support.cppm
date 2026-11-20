module;

#include <gtest/gtest.h>

export module decompiler_test_support;

import decompiler;
import recode.decompiler;
import sleigh_runtime;
import std;

export namespace recode::decompiler::test_support {

/// Provides address-keyed metadata without repeating one provider class per fixture.
/// The tables model the provider boundary used by the native frontend; optional
/// callbacks preserve the few examples whose symbol lookup is stateful.
struct MetadataCallbacks {
    std::function<std::optional<SymbolDescription>(std::uint64_t)> symbol_at;
    std::function<std::optional<TypeDescription>(std::string_view)> type_named;
    std::function<std::optional<PrototypeDescription>(std::uint64_t)> prototype_at;
    std::function<std::vector<VariableDescription>(std::uint64_t)> variables_at;
};

/// Stores the declarative metadata records shared by the table-backed provider.
struct MetadataTables {
    std::vector<SymbolDescription> symbols;
    std::vector<TypeDescription> types;
    std::vector<std::pair<std::uint64_t, PrototypeDescription>> prototypes;
    std::vector<std::pair<std::uint64_t, std::vector<VariableDescription>>> variables;
};

/// Implements all metadata interfaces used by decompiler tests from compact tables.
class MetadataProvider final : public SymbolProvider,
                               public TypeProvider,
                               public PrototypeProvider,
                               public VariableProvider {
public:
    /// Constructs an immutable table provider with optional fixture-specific callbacks.
    explicit MetadataProvider(MetadataTables tables, MetadataCallbacks callbacks = {})
        : tables_(std::move(tables)), callbacks_(std::move(callbacks)) {}

    /// Resolves a symbol through a callback or exact address table lookup.
    [[nodiscard]] std::optional<SymbolDescription> symbol_at(std::uint64_t address) const override {
        if (callbacks_.symbol_at) {
            return callbacks_.symbol_at(address);
        }
        for (const SymbolDescription& symbol : tables_.symbols) {
            if (symbol.address == address) {
                return symbol;
            }
        }
        return std::nullopt;
    }

    /// Returns every static symbol so data mappings are installed before analysis.
    [[nodiscard]] std::vector<SymbolDescription> symbols() const override {
        return tables_.symbols;
    }

    /// Resolves a type through a callback or exact provider name table lookup.
    [[nodiscard]] std::optional<TypeDescription> type_named(std::string_view name) const override {
        if (callbacks_.type_named) {
            return callbacks_.type_named(name);
        }
        for (const TypeDescription& type : tables_.types) {
            if (type.name == name) {
                return type;
            }
        }
        return std::nullopt;
    }

    /// Resolves a prototype through a callback or exact address table lookup.
    [[nodiscard]] std::optional<PrototypeDescription> prototype_at(std::uint64_t address) const override {
        if (callbacks_.prototype_at) {
            return callbacks_.prototype_at(address);
        }
        for (const auto& prototype : tables_.prototypes) {
            if (prototype.first == address) {
                return prototype.second;
            }
        }
        return std::nullopt;
    }

    /// Resolves locals through a callback or exact function-address table lookup.
    [[nodiscard]] std::vector<VariableDescription> variables_at(std::uint64_t address) const override {
        if (callbacks_.variables_at) {
            return callbacks_.variables_at(address);
        }
        for (const auto& variable_set : tables_.variables) {
            if (variable_set.first == address) {
                return variable_set.second;
            }
        }
        return {};
    }

private:
    MetadataTables tables_;
    MetadataCallbacks callbacks_;
};

/// Provides scripted instructions for provider-only decompiler tests.
class ScriptedPcodeProvider final : public PcodeProvider {
public:
    /// Stores instructions keyed by their native entry address.
    explicit ScriptedPcodeProvider(std::vector<Instruction> instructions) : instructions_(std::move(instructions)) {}

    /// Returns the scripted instruction or a precise missing-address diagnostic.
    [[nodiscard]] std::expected<Instruction, ProviderError> decode(std::uint64_t address) const override {
        const auto iterator =
            std::find_if(instructions_.begin(), instructions_.end(),
                         [address](const Instruction& instruction) { return instruction.address == address; });
        if (iterator == instructions_.end()) {
            return std::unexpected(ProviderError{"Scripted p-code has no instruction at the requested address"});
        }
        return *iterator;
    }

private:
    std::vector<Instruction> instructions_;
};

/// Provides a compact callback adapter for malformed or one-off p-code cases.
class CallbackPcodeProvider final : public PcodeProvider {
public:
    /// Stores the fixture decoder callback without adding a fixture-specific class.
    explicit CallbackPcodeProvider(std::function<std::expected<Instruction, ProviderError>(std::uint64_t)> decoder)
        : decoder_(std::move(decoder)) {}

    /// Delegates decoding to the callback supplied by the fixture factory.
    [[nodiscard]] std::expected<Instruction, ProviderError> decode(std::uint64_t address) const override {
        return decoder_(address);
    }

private:
    std::function<std::expected<Instruction, ProviderError>(std::uint64_t)> decoder_;
};

/// Builds the deterministic COPY/RETURN provider used by frontend contract tests.
[[nodiscard]] inline std::shared_ptr<PcodeProvider> single_instruction_provider() {
    return std::make_shared<CallbackPcodeProvider>([](std::uint64_t address) {
        if (address != 0) {
            return std::expected<Instruction, ProviderError>{
                std::unexpected(ProviderError{"SingleInstructionProvider has no instruction at this address"})};
        }
        Instruction instruction;
        instruction.address = 0;
        instruction.length = 1;
        instruction.mnemonic = "mov";
        instruction.assembly = "rax, 7";
        instruction.pcode = {
            PcodeOperation{std::to_underlying(sleigh_runtime::PcodeOpcode::copy),
                           Storage{"register", 0, 8},
                           {Storage{"const", 7, 8}}},
            PcodeOperation{
                std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt, {Storage{"const", 0, 8}}},
        };
        return std::expected<Instruction, ProviderError>{std::move(instruction)};
    });
}

/// Builds a COPY/RETURN provider using non-x86 spaces and register names.
[[nodiscard]] inline std::shared_ptr<PcodeProvider> generic_instruction_provider() {
    return std::make_shared<CallbackPcodeProvider>([](std::uint64_t address) {
        if (address != 0) {
            return std::expected<Instruction, ProviderError>{
                std::unexpected(ProviderError{"GenericInstructionProvider has no instruction at this address"})};
        }
        Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        instruction.mnemonic = "load-immediate";
        instruction.assembly = "A0, 1";
        instruction.pcode = {
            PcodeOperation{std::to_underlying(sleigh_runtime::PcodeOpcode::copy),
                           Storage{"registers", 0, 4},
                           {Storage{"const", 1, 4}}},
            PcodeOperation{
                std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt, {Storage{"const", 0, 4}}},
        };
        return std::expected<Instruction, ProviderError>{std::move(instruction)};
    });
}

/// Builds the LOAD/STORE provider whose memory space is carried by metadata.
[[nodiscard]] inline std::shared_ptr<PcodeProvider> memory_operand_provider() {
    return std::make_shared<CallbackPcodeProvider>([](std::uint64_t address) {
        if (address != 0) {
            return std::expected<Instruction, ProviderError>{
                std::unexpected(ProviderError{"MemoryOperandProvider has no instruction at this address"})};
        }
        Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        instruction.pcode = {
            PcodeOperation{std::to_underlying(sleigh_runtime::PcodeOpcode::load),
                           Storage{"registers", 0, 4},
                           {Storage{"const", 0, 4}},
                           std::optional<std::string>{"data"}},
            PcodeOperation{std::to_underlying(sleigh_runtime::PcodeOpcode::store),
                           std::nullopt,
                           {Storage{"const", 4, 4}, Storage{"const", 1, 4}},
                           std::optional<std::string>{"data"}},
            PcodeOperation{
                std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt, {Storage{"registers", 0, 4}}},
        };
        return std::expected<Instruction, ProviderError>{std::move(instruction)};
    });
}

/// Builds the malformed provider used to test instruction-end overflow checks.
[[nodiscard]] inline std::shared_ptr<PcodeProvider> overflow_instruction_provider() {
    return std::make_shared<CallbackPcodeProvider>([](std::uint64_t address) {
        Instruction instruction;
        instruction.address = address;
        instruction.length = 2;
        return std::expected<Instruction, ProviderError>{std::move(instruction)};
    });
}

/// Builds a provider containing the reserved native opcode value.
[[nodiscard]] inline std::shared_ptr<PcodeProvider> invalid_opcode_provider() {
    return std::make_shared<CallbackPcodeProvider>([](std::uint64_t address) {
        Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        instruction.pcode.push_back(PcodeOperation{static_cast<std::uint32_t>(ghidra::CPUI_MAX), std::nullopt, {}});
        return std::expected<Instruction, ProviderError>{std::move(instruction)};
    });
}

/// Builds the provider fixture that emits an unused LOAD from a volatile range.
[[nodiscard]] inline std::shared_ptr<PcodeProvider> volatile_load_provider() {
    return std::make_shared<CallbackPcodeProvider>([](std::uint64_t address) {
        if (address != 0) {
            return std::expected<Instruction, ProviderError>{
                std::unexpected(ProviderError{"VolatileLoadProvider has no instruction at this address"})};
        }
        Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        instruction.mnemonic = "volatile-load";
        instruction.assembly = "[0x2000]";
        instruction.pcode = {
            PcodeOperation{std::to_underlying(sleigh_runtime::PcodeOpcode::load),
                           Storage{"register", 8, 4},
                           {Storage{"ram", 0x2000, 8}},
                           std::optional<std::string>{"ram"}},
            PcodeOperation{std::to_underlying(sleigh_runtime::PcodeOpcode::copy),
                           Storage{"register", 0, 4},
                           {Storage{"const", 0, 4}}},
            PcodeOperation{
                std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt, {Storage{"const", 0, 4}}},
        };
        return std::expected<Instruction, ProviderError>{std::move(instruction)};
    });
}

/// Supplies address-keyed flow corrections from a compact vector.
class FlowTableProvider final : public FlowProvider {
public:
    /// Stores immutable function-local flow records.
    explicit FlowTableProvider(std::vector<std::pair<std::uint64_t, FlowDescription>> flows)
        : flows_(std::move(flows)) {}

    /// Returns flow metadata for one function entry.
    [[nodiscard]] std::optional<FlowDescription> flow_at(std::uint64_t address) const override {
        for (const auto& flow : flows_) {
            if (flow.first == address) {
                return flow.second;
            }
        }
        return std::nullopt;
    }

private:
    std::vector<std::pair<std::uint64_t, FlowDescription>> flows_;
};

/// Supplies bounded child function bodies from a compact vector.
class FunctionTableProvider final : public FunctionProvider {
public:
    /// Stores immutable child function ranges.
    explicit FunctionTableProvider(std::vector<FunctionDescription> functions) : functions_(std::move(functions)) {}

    /// Returns every child body known to the fixture.
    [[nodiscard]] std::vector<FunctionDescription> functions() const override {
        return functions_;
    }

private:
    std::vector<FunctionDescription> functions_;
};

/// Supplies exact function names separately from the bounded set of bodies loaded into native flow recovery.
class FunctionIdentityTableProvider final : public FunctionProvider {
public:
    /// Stores immutable exact function identities that do not need their bodies loaded.
    explicit FunctionIdentityTableProvider(std::vector<FunctionDescription> identities)
        : identities_(std::move(identities)) {}

    /// Names are metadata only; no additional bodies are required by these fixtures.
    [[nodiscard]] std::vector<FunctionDescription> functions() const override {
        return {};
    }

    /// Resolves only exact function entries from the fixture table.
    [[nodiscard]] std::optional<FunctionDescription> function_at(std::uint64_t address) const override {
        const auto found = std::ranges::find(identities_, address, &FunctionDescription::entry);
        return found == identities_.end() ? std::nullopt : std::optional<FunctionDescription>{*found};
    }

private:
    std::vector<FunctionDescription> identities_;
};

/// Supplies structured call-fixup and CALLOTHER payload records.
class InjectionTableProvider final : public InjectionProvider {
public:
    /// Stores immutable provider-owned injection records.
    explicit InjectionTableProvider(std::vector<CallFixupDescription> call_fixups,
                                    std::vector<CallOtherFixupDescription> call_other_fixups = {})
        : call_fixups_(std::move(call_fixups)), call_other_fixups_(std::move(call_other_fixups)) {}

    /// Returns registered call-fixup descriptions.
    [[nodiscard]] std::vector<CallFixupDescription> call_fixups() const override {
        return call_fixups_;
    }

    /// Returns registered CALLOTHER-fixup descriptions.
    [[nodiscard]] std::vector<CallOtherFixupDescription> call_other_fixups() const override {
        return call_other_fixups_;
    }

private:
    std::vector<CallFixupDescription> call_fixups_;
    std::vector<CallOtherFixupDescription> call_other_fixups_;
};

/// Creates the generic architecture used by provider-boundary bootstrap tests.
[[nodiscard]] inline ArchitectureDescription generic_architecture() {
    ArchitectureDescription description;
    description.name = "generic-provider-32";
    description.calling_convention = "generic_cc";
    description.pointer_size = 4;
    description.code_space = "program";
    description.data_space = "data";
    description.spaces = {
        SpaceDescription{"program", 4, 1, false, 2, 0, true},
        SpaceDescription{"data", 4, 1, false, 3, 0, true},
        SpaceDescription{"registers", 4, 1, false, 4, 0, true},
    };
    description.registers = {
        RegisterDescription{"A0", Storage{"registers", 0, 4}},
        RegisterDescription{"A1", Storage{"registers", 4, 4}},
    };
    return description;
}

/// Creates the minimal x86-like architecture used by the frontend examples.
[[nodiscard]] inline ArchitectureDescription test_architecture() {
    ArchitectureDescription description;
    description.name = "test-x86-64";
    description.calling_convention = "__cdecl";
    description.spaces = {
        SpaceDescription{"ram", 8, 1, false, 2, 0, true},
        SpaceDescription{"register", 8, 1, false, 3, 0, true},
    };
    description.registers = {
        RegisterDescription{"RAX", Storage{"register", 0, 8}},
        RegisterDescription{"RCX", Storage{"register", 8, 8}},
        RegisterDescription{"RDX", Storage{"register", 0x10, 8}},
        RegisterDescription{"RBX", Storage{"register", 0x18, 8}},
        RegisterDescription{"RSP", Storage{"register", 0x20, 8}},
        RegisterDescription{"R8", Storage{"register", 0x80, 8}},
        RegisterDescription{"R9", Storage{"register", 0x88, 8}},
    };
    return description;
}

/// Creates the extended x86 register inventory required by SysV/SSE fixtures.
[[nodiscard]] inline ArchitectureDescription extended_x86_64_architecture() {
    ArchitectureDescription architecture = test_architecture();
    architecture.registers.insert(architecture.registers.end(),
                                  {RegisterDescription{"RBP", Storage{"register", 0x28, 8}},
                                   RegisterDescription{"RSI", Storage{"register", 0x30, 8}},
                                   RegisterDescription{"RDI", Storage{"register", 0x38, 8}},
                                   RegisterDescription{"R10", Storage{"register", 0x90, 8}},
                                   RegisterDescription{"R11", Storage{"register", 0x98, 8}},
                                   RegisterDescription{"R12", Storage{"register", 0xa0, 8}},
                                   RegisterDescription{"R13", Storage{"register", 0xa8, 8}},
                                   RegisterDescription{"R14", Storage{"register", 0xb0, 8}},
                                   RegisterDescription{"R15", Storage{"register", 0xb8, 8}},
                                   RegisterDescription{"XMM0", Storage{"register", 0x1200, 16}},
                                   RegisterDescription{"XMM1", Storage{"register", 0x1240, 16}},
                                   RegisterDescription{"ST0", Storage{"register", 0x1100, 10}},
                                   RegisterDescription{"ST1", Storage{"register", 0x1110, 10}}});
    return architecture;
}

/// Returns the processor context accepted by the checked-in x86-64 SLA.
[[nodiscard]] inline std::vector<std::pair<std::string, std::uint64_t>> x86_64_context() {
    return {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}};
}

/// Removes presentation-only trailing whitespace from generated C lines.
[[nodiscard]] inline std::string without_trailing_whitespace(std::string value) {
    std::size_t line_start = 0;
    while (line_start < value.size()) {
        const std::size_t newline = value.find('\n', line_start);
        const std::size_t line_end = newline == std::string::npos ? value.size() : newline;
        std::size_t trim_end = line_end;
        while (trim_end > line_start && (value[trim_end - 1] == ' ' || value[trim_end - 1] == '\t')) {
            --trim_end;
        }
        value.erase(trim_end, line_end - trim_end);
        if (newline == std::string::npos) {
            break;
        }
        line_start = trim_end + 1;
    }
    return value;
}

/// Converts compact hexadecimal fixture text into bytes while ignoring whitespace.
[[nodiscard]] inline std::vector<std::uint8_t> bytes_from_hex(std::string_view text) {
    std::vector<std::uint8_t> result;
    std::uint8_t high = 0;
    bool have_high = false;
    const auto digit = [](char value) -> std::uint8_t {
        if (value >= '0' && value <= '9') {
            return static_cast<std::uint8_t>(value - '0');
        }
        if (value >= 'a' && value <= 'f') {
            return static_cast<std::uint8_t>(value - 'a' + 10);
        }
        if (value >= 'A' && value <= 'F') {
            return static_cast<std::uint8_t>(value - 'A' + 10);
        }
        throw std::invalid_argument("Hex fixture contains a non-hexadecimal character");
    };
    for (const char character : text) {
        if (std::isspace(static_cast<unsigned char>(character))) {
            continue;
        }
        const std::uint8_t nibble = digit(character);
        if (!have_high) {
            high = nibble;
            have_high = true;
        } else {
            result.push_back(static_cast<std::uint8_t>((high << 4U) | nibble));
            have_high = false;
        }
    }
    if (have_high) {
        throw std::invalid_argument("Hex fixture contains an incomplete byte");
    }
    return result;
}

/// Writes a bounded byte fragment into a synthetic image.
inline void write_fixture_bytes(std::vector<std::uint8_t>& image, std::size_t offset,
                                std::initializer_list<std::uint8_t> bytes) {
    if (offset > image.size() || bytes.size() > image.size() - offset) {
        throw std::out_of_range("Synthetic x86 fixture write exceeds image bounds");
    }
    std::copy(bytes.begin(), bytes.end(), image.begin() + static_cast<std::ptrdiff_t>(offset));
}

/// Writes one little-endian 64-bit table entry into a synthetic image.
inline void write_fixture_u64(std::vector<std::uint8_t>& image, std::size_t offset, std::uint64_t value) {
    if (offset > image.size() || sizeof(value) > image.size() - offset) {
        throw std::out_of_range("Synthetic x86 table write exceeds image bounds");
    }
    for (std::size_t byte = 0; byte < sizeof(value); ++byte) {
        image[offset + byte] = static_cast<std::uint8_t>(value >> (byte * 8U));
    }
}

/// Describes a generated image and bounded root body for jump-table fixtures.
struct JumpTableFixture {
    std::vector<std::uint8_t> image;
    std::size_t function_size = 0;
    std::vector<std::uint64_t> targets;
};

/// Creates an x86-64 indirect switch and its external case bodies/table.
[[nodiscard]] inline JumpTableFixture make_jump_table_fixture(std::uint64_t entry, std::size_t case_count, bool masked,
                                                              bool call_cases) {
    constexpr std::size_t table_offset = 0x200;
    constexpr std::size_t child_offset = 0x300;
    const std::size_t case_start = masked ? 11 : 13;
    const std::size_t default_offset = case_start + case_count * 6;
    JumpTableFixture fixture;
    fixture.image.resize(child_offset + case_count * 0x10 + 8, 0);
    fixture.targets.reserve(case_count);
    if (masked) {
        write_fixture_bytes(
            fixture.image, 0,
            {0x48, 0x83, 0xe1, static_cast<std::uint8_t>(case_count - 1), 0xff, 0x24, 0xcd, 0, 0, 0, 0});
        const std::uint32_t table_address = static_cast<std::uint32_t>(entry + table_offset);
        for (std::size_t byte = 0; byte < sizeof(table_address); ++byte) {
            fixture.image[7 + byte] = static_cast<std::uint8_t>(table_address >> (byte * 8U));
        }
    } else {
        write_fixture_bytes(fixture.image, 0,
                            {0x48, 0x83, 0xf9, static_cast<std::uint8_t>(case_count - 1), 0x77,
                             static_cast<std::uint8_t>(default_offset - 6), 0xff, 0x24, 0xcd, 0, 0, 0, 0});
        const std::uint32_t table_address = static_cast<std::uint32_t>(entry + table_offset);
        for (std::size_t byte = 0; byte < sizeof(table_address); ++byte) {
            fixture.image[9 + byte] = static_cast<std::uint8_t>(table_address >> (byte * 8U));
        }
    }
    for (std::size_t index = 0; index < case_count; ++index) {
        const std::size_t case_offset = case_start + index * 6;
        fixture.targets.push_back(entry + case_offset);
        if (call_cases) {
            const std::uint64_t child = entry + child_offset + index * 0x10;
            const std::int64_t relative =
                static_cast<std::int64_t>(child) - static_cast<std::int64_t>(entry + case_offset + 5);
            write_fixture_bytes(fixture.image, case_offset,
                                {0xe8, static_cast<std::uint8_t>(relative), static_cast<std::uint8_t>(relative >> 8),
                                 static_cast<std::uint8_t>(relative >> 16), static_cast<std::uint8_t>(relative >> 24),
                                 0xc3});
            write_fixture_bytes(fixture.image, child_offset + index * 0x10,
                                {0xb8, static_cast<std::uint8_t>(0x10 + index), 0, 0, 0, 0xc3});
        } else {
            const std::array<std::uint8_t, 3> operation_bytes{0x83,
                                                              static_cast<std::uint8_t>(index % 4 == 0   ? 0xc0
                                                                                        : index % 4 == 1 ? 0xe8
                                                                                        : index % 4 == 2 ? 0xf0
                                                                                                         : 0xc8),
                                                              static_cast<std::uint8_t>(index + 1)};
            write_fixture_bytes(fixture.image, case_offset,
                                {0x8b, 0xc2, operation_bytes[0], operation_bytes[1], operation_bytes[2], 0xc3});
        }
    }
    if (!masked) {
        write_fixture_bytes(fixture.image, default_offset, {0xb8, 0xff, 0xff, 0xff, 0xff, 0xc3});
        fixture.function_size = default_offset + 6;
    } else {
        fixture.function_size = case_start + case_count * 6;
    }
    for (std::size_t index = 0; index < fixture.targets.size(); ++index) {
        write_fixture_u64(fixture.image, table_offset + index * sizeof(std::uint64_t), fixture.targets[index]);
    }
    return fixture;
}

/// Creates an image whose chunks may live at discontiguous addresses.
[[nodiscard]] inline std::pair<std::uint64_t, std::vector<std::uint8_t>>
make_chunk_image(const std::vector<std::pair<std::uint64_t, std::string>>& chunks) {
    if (chunks.empty()) {
        throw std::invalid_argument("Embedded datatest image has no chunks");
    }
    const auto base = std::min_element(chunks.begin(), chunks.end(),
                                       [](const auto& left, const auto& right) { return left.first < right.first; });
    const std::uint64_t base_address = base->first;
    std::uint64_t end_address = base_address;
    for (const auto& chunk : chunks) {
        end_address = std::max(end_address, chunk.first + bytes_from_hex(chunk.second).size());
    }
    std::vector<std::uint8_t> image(static_cast<std::size_t>(end_address - base_address), 0);
    for (const auto& chunk : chunks) {
        const std::vector<std::uint8_t> bytes = bytes_from_hex(chunk.second);
        std::ranges::copy(bytes, image.begin() + static_cast<std::ptrdiff_t>(chunk.first - base_address));
    }
    return {base_address, std::move(image)};
}

/// Runs a bounded x86 image through the production Sleigh and native pipelines.
[[nodiscard]] inline DecompilationResult decompile_embedded_at(std::uint64_t entry, std::uint64_t image_base,
                                                               std::vector<std::uint8_t> image,
                                                               std::size_t function_size, std::string function_name,
                                                               ProviderContext metadata,
                                                               ArchitectureDescription architecture) {
    const auto memory = std::make_shared<SparseMemory>(image_base, std::move(image));
    metadata.pcode = std::make_shared<SleighPcodeProvider>("x86-64.sla", memory, x86_64_context());
    metadata.memory = memory;
    Decompiler decompiler(std::move(architecture), std::move(metadata));
    return decompiler.decompile(FunctionDescription{std::move(function_name), entry, entry + function_size});
}

/// Runs one contiguous x86 image through the production Sleigh and native pipelines.
[[nodiscard]] inline DecompilationResult
decompile_embedded(std::uint64_t entry, std::vector<std::uint8_t> image, std::size_t function_size,
                   std::string function_name, ProviderContext metadata = {},
                   ArchitectureDescription architecture = test_architecture()) {
    return decompile_embedded_at(entry, entry, std::move(image), function_size, std::move(function_name),
                                 std::move(metadata), std::move(architecture));
}

/// Runs discontiguous x86 chunks through the production Sleigh and native pipelines.
[[nodiscard]] inline DecompilationResult
decompile_embedded_chunks(std::uint64_t entry, std::vector<std::pair<std::uint64_t, std::string>> chunks,
                          std::size_t function_size, std::string function_name, ProviderContext metadata = {},
                          ArchitectureDescription architecture = extended_x86_64_architecture()) {
    auto image = make_chunk_image(chunks);
    return decompile_embedded_at(entry, image.first, std::move(image.second), function_size, std::move(function_name),
                                 std::move(metadata), std::move(architecture));
}

/// Runs provider-only p-code through the same native architecture and analysis pipeline.
[[nodiscard]] inline DecompilationResult decompile_scripted(std::uint64_t entry, std::uint64_t body_size,
                                                            std::vector<Instruction> instructions,
                                                            std::string function_name, ProviderContext metadata = {}) {
    metadata.pcode = std::make_shared<ScriptedPcodeProvider>(std::move(instructions));
    metadata.memory = std::make_shared<SparseMemory>(entry, std::vector<std::uint8_t>{0});
    Decompiler decompiler(test_architecture(), std::move(metadata));
    return decompiler.decompile(FunctionDescription{std::move(function_name), entry, entry + body_size});
}

/// Creates a signed or unsigned integer provider type.
[[nodiscard]] inline TypeDescription integer_type(std::string name, std::uint32_t size, bool signed_value,
                                                  std::string declaration = {}) {
    TypeDescription type;
    type.name = std::move(name);
    type.size = size;
    type.declaration = std::move(declaration);
    type.kind = signed_value ? TypeKind::signed_integer : TypeKind::unsigned_integer;
    type.signed_value = signed_value;
    return type;
}

/// Creates a floating-point provider type.
[[nodiscard]] inline TypeDescription floating_type(std::string name, std::uint32_t size) {
    TypeDescription type;
    type.name = std::move(name);
    type.size = size;
    type.kind = TypeKind::floating_point;
    type.signed_value = true;
    return type;
}

/// Creates a pointer type whose element is resolved recursively by the frontend.
[[nodiscard]] inline TypeDescription pointer_type(std::string name, std::string element_type) {
    TypeDescription type;
    type.name = std::move(name);
    type.size = 8;
    type.kind = TypeKind::pointer;
    type.element_type = std::move(element_type);
    type.signed_value = false;
    return type;
}

/// Creates an array type with an explicit element count and element size.
[[nodiscard]] inline TypeDescription array_type(std::string name, std::string element_type, std::uint32_t element_count,
                                                std::uint32_t element_size) {
    TypeDescription type;
    type.name = std::move(name);
    type.size = element_size * element_count;
    type.kind = TypeKind::array;
    type.element_type = std::move(element_type);
    type.element_count = element_count;
    type.signed_value = false;
    return type;
}

/// Returns the aggregate types shared by structure and union datatests.
[[nodiscard]] inline std::vector<TypeDescription> composite_types() {
    TypeDescription row = array_type("IntRow", "int32", 2, 4);
    row.declaration = "typedef int32 IntRow[2];";
    TypeDescription record;
    record.name = "Record";
    record.size = 16;
    record.declaration = "struct Record { int32 first; int32 second; IntRow values; };";
    record.kind = TypeKind::structure;
    record.fields = {TypeFieldDescription{"first", "int32", 0}, TypeFieldDescription{"second", "int32", 4},
                     TypeFieldDescription{"values", "IntRow", 8}};
    TypeDescription pair;
    pair.name = "Pair";
    pair.size = 16;
    pair.declaration = "struct Pair { int64 low; int64 high; };";
    pair.kind = TypeKind::structure;
    pair.fields = {TypeFieldDescription{"low", "int64", 0}, TypeFieldDescription{"high", "int64", 8}};
    TypeDescription word;
    word.name = "Word";
    word.size = 4;
    word.declaration = "union Word { int32 number; float32 real; };";
    word.kind = TypeKind::union_type;
    word.fields = {TypeFieldDescription{"number", "int32", 0}, TypeFieldDescription{"real", "float32", 0}};
    TypeDescription packed;
    packed.name = "PackedFlags";
    packed.size = 4;
    packed.declaration = "struct PackedFlags { uint32 low:3; uint32 mode:5; bool enabled:1; };";
    packed.kind = TypeKind::structure;
    packed.bitfields = {TypeBitFieldDescription{"low", "uint32", 3, 0}, TypeBitFieldDescription{"mode", "uint32", 5, 0},
                        TypeBitFieldDescription{"enabled", "bool", 1, 0}};
    return {integer_type("int32", 4, true),
            integer_type("int64", 8, true),
            integer_type("uint32", 4, false),
            floating_type("float32", 4),
            TypeDescription{"bool", 1, "", TypeKind::boolean, false, "", 0, {}, {}, {}, {}},
            row,
            record,
            pair,
            word,
            packed,
            pointer_type("IntRow *", "IntRow"),
            pointer_type("Record *", "Record"),
            pointer_type("Pair *", "Pair"),
            pointer_type("Word *", "Word"),
            pointer_type("PackedFlags *", "PackedFlags"),
            pointer_type("float32 *", "float32")};
}

/// Creates a prototype while keeping ABI storage explicit in the test source.
[[nodiscard]] inline PrototypeDescription make_prototype(std::string calling_convention, std::string return_type,
                                                         std::optional<Storage> return_storage,
                                                         std::vector<PrototypeParameterDescription> parameters) {
    PrototypeDescription prototype;
    prototype.calling_convention = std::move(calling_convention);
    prototype.return_type = std::move(return_type);
    prototype.return_storage = std::move(return_storage);
    prototype.parameters = std::move(parameters);
    return prototype;
}

/// Creates a legacy example type with the default signedness used by the former local providers.
[[nodiscard]] inline TypeDescription legacy_type(std::string name, std::uint32_t size, TypeKind kind,
                                                 std::string element_type = {}, std::uint32_t element_count = 0) {
    TypeDescription type;
    type.name = std::move(name);
    type.size = size;
    type.kind = kind;
    type.element_type = std::move(element_type);
    type.element_count = element_count;
    return type;
}

/// Builds a shared metadata provider and installs it into all requested context slots.
[[nodiscard]] inline ProviderContext
make_metadata(std::vector<SymbolDescription> symbols, std::vector<TypeDescription> types,
              std::vector<std::pair<std::uint64_t, PrototypeDescription>> prototypes,
              std::vector<std::pair<std::uint64_t, std::vector<VariableDescription>>> variables = {},
              MetadataCallbacks callbacks = {}) {
    const bool has_symbol_callback = static_cast<bool>(callbacks.symbol_at);
    const bool has_type_callback = static_cast<bool>(callbacks.type_named);
    const bool has_prototype_callback = static_cast<bool>(callbacks.prototype_at);
    const bool has_variable_callback = static_cast<bool>(callbacks.variables_at);
    MetadataTables tables{std::move(symbols), std::move(types), std::move(prototypes), std::move(variables)};
    auto provider = std::make_shared<MetadataProvider>(tables, std::move(callbacks));
    ProviderContext context;
    if (!tables.symbols.empty() || has_symbol_callback) {
        context.symbols = provider;
    }
    if (!tables.types.empty() || has_type_callback) {
        context.types = provider;
    }
    if (!tables.prototypes.empty() || has_prototype_callback) {
        context.prototypes = provider;
    }
    if (!tables.variables.empty() || has_variable_callback) {
        context.variables = provider;
    }
    return context;
}

/// Creates one storage record without repeating the aggregate type's field order.
[[nodiscard]] inline Storage storage(std::string space, std::uint64_t offset, std::uint32_t size) {
    return Storage{std::move(space), offset, size};
}

/// Creates one ABI parameter record for compact metadata declarations in tests.
[[nodiscard]] inline PrototypeParameterDescription parameter(std::string name, std::string type,
                                                             Storage parameter_storage) {
    return PrototypeParameterDescription{std::move(name), std::move(type), std::move(parameter_storage)};
}

/// Creates one local-variable record for compact metadata declarations in tests.
[[nodiscard]] inline VariableDescription variable(std::string name, std::string type, Storage variable_storage) {
    return VariableDescription{std::move(name), std::move(type), std::move(variable_storage)};
}

/// Composes lazy symbols, named types, prototypes, and locals into selected provider slots.
/// Symbols added with `symbol` remain lazy, matching the former per-example providers that
/// implemented only `symbol_at` and therefore did not pre-install every symbol in the image.
class MetadataBuilder final {
public:
    /// Adds one lazily resolved symbol record.
    MetadataBuilder& symbol(std::uint64_t address, std::string name, std::string namespace_name = {}) {
        symbols_.push_back(SymbolDescription{address, std::move(name), std::move(namespace_name)});
        return *this;
    }

    /// Adds one named type record.
    MetadataBuilder& type(TypeDescription type) {
        types_.push_back(std::move(type));
        return *this;
    }

    /// Adds one address-keyed prototype record.
    MetadataBuilder& prototype(std::uint64_t address, PrototypeDescription prototype) {
        prototypes_.emplace_back(address, std::move(prototype));
        return *this;
    }

    /// Adds all locals for one function entry.
    MetadataBuilder& locals(std::uint64_t address, std::initializer_list<VariableDescription> variables) {
        variables_.emplace_back(address, std::vector<VariableDescription>(variables));
        return *this;
    }

    /// Installs a custom stateful symbol lookup for one exceptional fixture.
    MetadataBuilder& on_symbol(std::function<std::optional<SymbolDescription>(std::uint64_t)> lookup) {
        callbacks_.symbol_at = std::move(lookup);
        return *this;
    }

    /// Installs a custom type lookup when a fixture needs conditional type behavior.
    MetadataBuilder& on_type(std::function<std::optional<TypeDescription>(std::string_view)> lookup) {
        callbacks_.type_named = std::move(lookup);
        return *this;
    }

    /// Installs a custom stateful prototype lookup for one exceptional fixture.
    MetadataBuilder& on_prototype(std::function<std::optional<PrototypeDescription>(std::uint64_t)> lookup) {
        callbacks_.prototype_at = std::move(lookup);
        return *this;
    }

    /// Installs a custom local-variable lookup when records depend on analysis state.
    MetadataBuilder& on_variables(std::function<std::vector<VariableDescription>(std::uint64_t)> lookup) {
        callbacks_.variables_at = std::move(lookup);
        return *this;
    }

    /// Builds a provider context containing only the interfaces described by this builder.
    [[nodiscard]] ProviderContext build() const {
        MetadataCallbacks callbacks = callbacks_;
        if (!symbols_.empty() && !callbacks.symbol_at) {
            const std::vector<SymbolDescription> symbols = symbols_;
            callbacks.symbol_at = [symbols](std::uint64_t address) -> std::optional<SymbolDescription> {
                for (const SymbolDescription& symbol : symbols) {
                    if (symbol.address == address) {
                        return symbol;
                    }
                }
                return std::nullopt;
            };
        }
        return make_metadata({}, types_, prototypes_, variables_, std::move(callbacks));
    }

private:
    std::vector<SymbolDescription> symbols_;
    std::vector<TypeDescription> types_;
    std::vector<std::pair<std::uint64_t, PrototypeDescription>> prototypes_;
    std::vector<std::pair<std::uint64_t, std::vector<VariableDescription>>> variables_;
    MetadataCallbacks callbacks_;
};

/// Installs only metadata interfaces from a builder result into an existing p-code context.
inline void install_metadata(ProviderContext& target, const ProviderContext& metadata) {
    if (metadata.symbols) {
        target.symbols = metadata.symbols;
    }
    if (metadata.types) {
        target.types = metadata.types;
    }
    if (metadata.prototypes) {
        target.prototypes = metadata.prototypes;
    }
    if (metadata.variables) {
        target.variables = metadata.variables;
    }
}

/// Verifies that raw, analyzed, control-flow, and printed artifacts were produced.
inline void expect_complete_analysis(const DecompilationResult& result) {
    ASSERT_FALSE(result.raw_instructions.empty());
    ASSERT_FALSE(result.raw_pcode.empty());
    ASSERT_FALSE(result.high_pcode.empty());
    ASSERT_FALSE(result.control_flow.empty());
    ASSERT_FALSE(result.c_source.empty());
}

/// Verifies one stable token in a generated artifact.
inline void expect_contains(std::string_view artifact, std::string_view token) {
    EXPECT_NE(artifact.find(token), std::string_view::npos) << "missing token: " << token << "\nGenerated artifact:\n"
                                                            << artifact;
}

/// Verifies that a low-level token does not survive into a generated artifact.
inline void expect_excludes(std::string_view artifact, std::string_view token) {
    EXPECT_EQ(artifact.find(token), std::string_view::npos)
        << "unexpected token: " << token << "\nGenerated artifact:\n"
        << artifact;
}

/// Returns the generated C function body after the named function declaration.
[[nodiscard]] inline std::string_view generated_function_body(std::string_view c_source,
                                                              std::string_view function_name) {
    const std::size_t function_position = c_source.find(function_name);
    if (function_position == std::string_view::npos) {
        return {};
    }
    const std::size_t body_start = c_source.find('{', function_position);
    if (body_start == std::string_view::npos) {
        return {};
    }
    return c_source.substr(body_start + 1);
}

/// Verifies a semantic token in a native function body rather than declarations.
inline void expect_function_body_contains(const DecompilationResult& result, std::string_view function_name,
                                          std::string_view token) {
    const std::string_view body = generated_function_body(result.c_source, function_name);
    ASSERT_FALSE(body.empty()) << "missing generated body for function: " << function_name << "\nC source:\n"
                               << result.c_source;
    EXPECT_NE(body.find(token), std::string_view::npos)
        << "missing semantic token: " << token << "\nGenerated function body:\n"
        << body;
}

/// Verifies that a low-level surrogate is absent from a native function body.
inline void expect_function_body_excludes(const DecompilationResult& result, std::string_view function_name,
                                          std::string_view token) {
    const std::string_view body = generated_function_body(result.c_source, function_name);
    ASSERT_FALSE(body.empty()) << "missing generated body for function: " << function_name << "\nC source:\n"
                               << result.c_source;
    EXPECT_EQ(body.find(token), std::string_view::npos)
        << "unexpected low-level token: " << token << "\nGenerated function body:\n"
        << body;
}

/// Records the SAX callbacks needed by XML contract tests without duplicating a handler per scenario.
class XmlEventRecorder final : public ghidra::ContentHandler {
public:
    /// Records that parsing started.
    void startDocument() override {
        ++start_documents;
    }

    /// Records that parsing completed successfully.
    void endDocument() override {
        ++end_documents;
    }

    /// Records element-start names and ignores the namespace placeholder.
    void startElement(const std::string&, const std::string& local_name, const std::string&,
                      const ghidra::Attributes&) override {
        start_elements.push_back(local_name);
    }

    /// Records element-end names and ignores the namespace placeholder.
    void endElement(const std::string&, const std::string& local_name, const std::string&) override {
        end_elements.push_back(local_name);
    }

    /// Records a character callback using the callback's explicit byte length.
    void characters(const char* text, ghidra::int4 start, ghidra::int4 length) override {
        character_chunks.emplace_back(text + start, static_cast<std::size_t>(length));
    }

    /// Records ignorable whitespace using the callback's explicit byte length.
    void ignorableWhitespace(const char* text, ghidra::int4 start, ghidra::int4 length) override {
        whitespace_chunks.emplace_back(text + start, static_cast<std::size_t>(length));
    }

    /// Records the XML declaration version.
    void setVersion(const std::string& value) override {
        version = value;
    }

    /// Records the XML declaration encoding.
    void setEncoding(const std::string& value) override {
        encoding = value;
    }

    /// Stores the parser diagnostic and does not throw from the callback.
    void setError(const std::string& value) override {
        error = value;
    }

    /// Implements the unused locator callback required by the SAX contract.
    void setDocumentLocator(ghidra::Locator) override {}

    /// Implements the unused namespace-prefix callback required by the SAX contract.
    void startPrefixMapping(const std::string&, const std::string&) override {}

    /// Implements the unused namespace-prefix callback required by the SAX contract.
    void endPrefixMapping(const std::string&) override {}

    /// Processing instructions are rejected before this callback can be used.
    void processingInstruction(const std::string&, const std::string&) override {}

    /// The legacy parser does not expose unknown entities to this handler.
    void skippedEntity(const std::string&) override {}

    int start_documents = 0;
    int end_documents = 0;
    std::vector<std::string> start_elements;
    std::vector<std::string> end_elements;
    std::vector<std::string> character_chunks;
    std::vector<std::string> whitespace_chunks;
    std::string version;
    std::string encoding;
    std::string error;
};

} // namespace recode::decompiler::test_support
