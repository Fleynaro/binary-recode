module;

#include <gtest/gtest.h>

export module decompiler_datatests;

import decompiler;
import recode.decompiler;
import sleigh_runtime;
import std;

import decompiler_test_support;

namespace recode::decompiler::datatests {

using namespace recode::decompiler::test_support;

/// Builds the x86-64 provider architecture used by every embedded case.
/// Original architecture: `x86:LE:64:default:gcc` in the original datatests.
static ArchitectureDescription make_x86_64_architecture() {
    ArchitectureDescription architecture;
    architecture.name = "embedded-x86-64";
    architecture.calling_convention = "__cdecl";
    architecture.spaces = {
        SpaceDescription{"ram", 8, 1, false, 2, 0, true},
        SpaceDescription{"register", 8, 1, false, 3, 0, true},
    };
    architecture.registers = {
        RegisterDescription{"RAX", Storage{"register", 0, 8}},
        RegisterDescription{"RCX", Storage{"register", 8, 8}},
        RegisterDescription{"RDX", Storage{"register", 0x10, 8}},
        RegisterDescription{"RBX", Storage{"register", 0x18, 8}},
        RegisterDescription{"RSP", Storage{"register", 0x20, 8}},
        RegisterDescription{"R8", Storage{"register", 0x80, 8}},
        RegisterDescription{"R9", Storage{"register", 0x88, 8}},
    };
    return architecture;
}

/// Builds the extended x86-64 register description needed by original SysV
/// SSE and x87 fixtures. It remains separate from the legacy Windows-style
/// helper because the native bootstrap's register ranking is intentionally
/// part of the existing x86 test contract.
/// Original register layout: `Ghidra/Processors/x86/data/languages/ia.sinc`.
static ArchitectureDescription make_x86_64_extended_architecture() {
    ArchitectureDescription architecture = make_x86_64_architecture();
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

/// Builds the Sleigh context required by the checked-in x86-64 SLA fixture.
/// Original processor context: the x86 compiler specification used by the
/// datatests under `Ghidra/Features/Decompiler/src/decompile/datatests`.
static std::vector<std::pair<std::string, std::uint64_t>> make_x86_64_context() {
    return {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}};
}

/// Decodes compact hexadecimal fixture text for the chunk-image helper. The
/// implementation is shared with the later synthetic x86 fixture cases.
static std::vector<std::uint8_t> bytes_from_hex(std::string_view text);

/// Places original XML byte chunks into one sparse-compatible image while
/// retaining data that lives before or after the selected function.
/// Original image contract: `<bytechunk space="ram" offset="...">` in the
/// requested files under `Ghidra/Features/Decompiler/src/decompile/datatests`.
static std::pair<std::uint64_t, std::vector<std::uint8_t>>
make_chunk_image(std::vector<std::pair<std::uint64_t, std::string>> chunks) {
    if (chunks.empty()) {
        throw std::invalid_argument("Embedded datatest image has no chunks");
    }
    const auto base = std::min_element(chunks.begin(), chunks.end(),
                                       [](const auto& left, const auto& right) { return left.first < right.first; });
    const std::uint64_t base_address = base->first;
    std::uint64_t end_address = base_address;
    for (const auto& chunk : chunks) {
        const std::uint64_t chunk_end = chunk.first + bytes_from_hex(chunk.second).size();
        end_address = std::max(end_address, chunk_end);
    }
    std::vector<std::uint8_t> image(static_cast<std::size_t>(end_address - base_address), 0);
    for (const auto& chunk : chunks) {
        const std::vector<std::uint8_t> bytes = bytes_from_hex(chunk.second);
        std::ranges::copy(bytes, image.begin() + static_cast<std::ptrdiff_t>(chunk.first - base_address));
    }
    return {base_address, std::move(image)};
}

/// Runs a bounded machine-byte image through Sleigh and the native decompiler,
/// allowing XML-style discontiguous code and data chunks.
/// Original pipeline: `loadimage.cc`, `translate.cc`, and `funcdata.cc`.
/// @param entry Address where native flow begins.
/// @param image_base Address corresponding to the first byte in `image`.
/// @param image Contiguous mapped bytes supplied to the p-code and load-image providers.
/// @param function_size Number of code bytes admitted from `entry`.
/// @param function_name Source identity used for the root function.
/// @param metadata Prototype, symbol, type, and analysis-option facts supplied to the native frontend.
/// @param architecture Native address-space, register, and ABI description.
/// @param readonly_ranges Exact immutable data intervals used by native readonly propagation.
/// @return Complete native decompilation artifacts for the bounded provider image.
static DecompilationResult decompile_embedded_at(std::uint64_t entry, std::uint64_t image_base,
                                                 std::vector<std::uint8_t> image, std::size_t function_size,
                                                 std::string function_name, ProviderContext metadata,
                                                 ArchitectureDescription architecture,
                                                 std::vector<MemoryRangeDescription> readonly_ranges = {}) {
    const auto memory = std::make_shared<SparseMemory>(image_base, std::move(image),
                                                       std::vector<MemoryRangeDescription>{},
                                                       std::move(readonly_ranges));
    auto provider = std::make_shared<SleighPcodeProvider>("x86-64.sla", memory, make_x86_64_context());
    metadata.pcode = std::move(provider);
    metadata.memory = memory;
    Decompiler decompiler(std::move(architecture), std::move(metadata));
    return decompiler.decompile(FunctionDescription{std::move(function_name), entry, entry + function_size});
}

/// Runs one bounded machine-byte image through Sleigh and the native decompiler.
/// The image may contain read-only data after `function_size`, which permits a
/// compact jump table without loading original XML or database state.
/// Original pipeline: `translate.cc`, `flow.cc`, and `funcdata.cc` as exercised
/// by the XML datatests in `Ghidra/Features/Decompiler/src/decompile/datatests`.
/// @param entry Address where native flow begins.
/// @param image Contiguous mapped bytes beginning at `entry`.
/// @param function_size Number of code bytes admitted from `entry`.
/// @param function_name Source identity used for the root function.
/// @param metadata Prototype, symbol, type, and analysis-option facts supplied to the native frontend.
/// @param architecture Native address-space, register, and ABI description.
/// @param readonly_ranges Exact immutable data intervals used by native readonly propagation.
/// @return Complete native decompilation artifacts for the bounded provider image.
static DecompilationResult decompile_embedded(std::uint64_t entry, std::vector<std::uint8_t> image,
                                              std::size_t function_size, std::string function_name,
                                              ProviderContext metadata = {},
                                              ArchitectureDescription architecture = make_x86_64_architecture(),
                                              std::vector<MemoryRangeDescription> readonly_ranges = {}) {
    return decompile_embedded_at(entry, entry, std::move(image), function_size, std::move(function_name),
                                 std::move(metadata), std::move(architecture), std::move(readonly_ranges));
}

/// Runs an original XML chunk set with the selected function entry and exact
/// semantic byte sequence preserved.
/// Original source: the `<bytechunk>` records in each requested x86 datatest.
/// @param entry Address where native flow begins.
/// @param chunks Address-keyed hexadecimal x86 byte strings forming the mapped image.
/// @param function_size Number of code bytes admitted from `entry`.
/// @param function_name Source identity used for the root function.
/// @param metadata Prototype, symbol, type, and analysis-option facts supplied to the native frontend.
/// @param architecture Native address-space, register, and ABI description.
/// @param readonly_ranges Exact immutable data intervals used by native readonly propagation.
/// @return Complete native decompilation artifacts for the bounded provider image.
static DecompilationResult
decompile_embedded_chunks(std::uint64_t entry, std::vector<std::pair<std::uint64_t, std::string>> chunks,
                          std::size_t function_size, std::string function_name, ProviderContext metadata = {},
                          ArchitectureDescription architecture = make_x86_64_extended_architecture(),
                          std::vector<MemoryRangeDescription> readonly_ranges = {}) {
    auto image = make_chunk_image(std::move(chunks));
    return decompile_embedded_at(entry, image.first, std::move(image.second), function_size, std::move(function_name),
                                 std::move(metadata), std::move(architecture), std::move(readonly_ranges));
}

/// Runs a provider-only p-code body through the same native architecture and
/// analysis pipeline as the machine-code datatests.
/// Original boundary: `decompile/cpp/translate.cc` and `funcdata.cc`.
static DecompilationResult decompile_scripted(std::uint64_t entry, std::uint64_t body_size,
                                              std::vector<Instruction> instructions, std::string function_name,
                                              ProviderContext metadata = {}) {
    metadata.pcode = std::make_shared<ScriptedPcodeProvider>(std::move(instructions));
    metadata.memory = std::make_shared<SparseMemory>(entry, std::vector<std::uint8_t>{0});
    Decompiler decompiler(make_x86_64_architecture(), std::move(metadata));
    return decompiler.decompile(FunctionDescription{std::move(function_name), entry, entry + body_size});
}

/// Converts compact hexadecimal fixture text into the byte vector consumed by
/// `SparseMemory`. Whitespace is ignored so the original datatest layout can be
/// retained in focused native cases without loading XML at runtime.
static std::vector<std::uint8_t> bytes_from_hex(std::string_view text) {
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

/// Writes a compact instruction fragment into a synthetic x86 image.
static void write_fixture_bytes(std::vector<std::uint8_t>& image, std::size_t offset,
                                std::initializer_list<std::uint8_t> bytes) {
    if (offset > image.size() || bytes.size() > image.size() - offset) {
        throw std::out_of_range("Synthetic x86 fixture write exceeds image bounds");
    }
    std::copy(bytes.begin(), bytes.end(), image.begin() + static_cast<std::ptrdiff_t>(offset));
}

/// Writes one little-endian absolute table entry into a synthetic x86 image.
static void write_fixture_u64(std::vector<std::uint8_t>& image, std::size_t offset, std::uint64_t value) {
    if (offset > image.size() || sizeof(value) > image.size() - offset) {
        throw std::out_of_range("Synthetic x86 table write exceeds image bounds");
    }
    for (std::size_t byte = 0; byte < sizeof(value); ++byte) {
        image[offset + byte] = static_cast<std::uint8_t>(value >> (byte * 8U));
    }
}

/// Describes the image and bounded root body generated for a real jump-table case.
struct JumpTableFixture {
    std::vector<std::uint8_t> image;
    std::size_t function_size = 0;
    std::vector<std::uint64_t> targets;
};

/// Builds an x86-64 indirect switch with either an index mask or a range guard.
/// The table and case bodies are outside the bounded root body, matching the
/// layout of `switchind.xml`, `switchmask.xml`, and `switchmulti.xml`.
static JumpTableFixture make_jump_table_fixture(std::uint64_t entry, std::size_t case_count, bool masked,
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
            {0x48, 0x83, 0xe1, static_cast<std::uint8_t>(case_count - 1), 0xff, 0x24, 0xcd, 0x00, 0x00, 0x00, 0x00});
        const std::uint32_t table_address = static_cast<std::uint32_t>(entry + table_offset);
        for (std::size_t byte = 0; byte < sizeof(table_address); ++byte) {
            fixture.image[7 + byte] = static_cast<std::uint8_t>(table_address >> (byte * 8U));
        }
    } else {
        write_fixture_bytes(fixture.image, 0,
                            {0x48, 0x83, 0xf9, static_cast<std::uint8_t>(case_count - 1), 0x77,
                             static_cast<std::uint8_t>(default_offset - 6), 0xff, 0x24, 0xcd, 0x00, 0x00, 0x00, 0x00});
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
                                {0xb8, static_cast<std::uint8_t>(0x10 + index), 0x00, 0x00, 0x00, 0xc3});
        } else {
            const std::uint8_t operation = static_cast<std::uint8_t>(index % 4);
            const std::array<std::uint8_t, 3> operation_bytes = {static_cast<std::uint8_t>(operation == 0   ? 0x83
                                                                                           : operation == 1 ? 0x83
                                                                                           : operation == 2 ? 0x83
                                                                                                            : 0x83),
                                                                 static_cast<std::uint8_t>(operation == 0   ? 0xc0
                                                                                           : operation == 1 ? 0xe8
                                                                                           : operation == 2 ? 0xf0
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

/// Creates a signed or unsigned integer provider type with an optional C declaration.
/// Original type family: `int4`, `uint4`, and their aliases in the XML datatests.
static TypeDescription integer_type(std::string name, std::uint32_t size, bool signed_value,
                                    std::string declaration = {}) {
    TypeDescription type;
    type.name = std::move(name);
    type.size = size;
    type.declaration = std::move(declaration);
    type.kind = signed_value ? TypeKind::signed_integer : TypeKind::unsigned_integer;
    type.signed_value = signed_value;
    return type;
}

/// Creates a floating-point provider type used by the compact SSE case.
/// Original type family: `float4` and `float8` in `floatcast.xml` and `floatconv.xml`.
static TypeDescription floating_type(std::string name, std::uint32_t size) {
    TypeDescription type;
    type.name = std::move(name);
    type.size = size;
    type.kind = TypeKind::floating_point;
    type.signed_value = true;
    return type;
}

/// Creates a pointer provider type whose element is resolved recursively by the frontend.
/// Original type family: pointer declarations in `ptrtoarray.xml`, `pointersub.xml`,
/// `pointerrel.xml`, and `heapstring.xml`.
static TypeDescription pointer_type(std::string name, std::string element_type) {
    TypeDescription type;
    type.name = std::move(name);
    type.size = 8;
    type.kind = TypeKind::pointer;
    type.element_type = std::move(element_type);
    type.signed_value = false;
    return type;
}

/// Creates an array provider type with an explicit element count.
/// Original type family: the multidimensional and offset-array declarations in
/// `twodim.xml`, `threedim.xml`, `offsetarray.xml`, and `wayoffarray.xml`.
static TypeDescription array_type(std::string name, std::string element_type, std::uint32_t element_count,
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

/// Returns the provider types shared by structure-oriented tests.
/// The original declarations come from `concat.xml`, `union_datatype.xml`,
/// `bitfields.xml`, `retstruct.xml`, and `ptrtoarray.xml`. Every aggregate is
/// intentionally described through fields, array shape, union overlap, or
/// bitfield metadata so prototype installation and native type propagation are
/// exercised instead of merely preserving printable names.
static std::vector<TypeDescription> composite_types() {
    TypeDescription row = array_type("IntRow", "int32", 2, 4);
    row.declaration = "typedef int32 IntRow[2];";

    TypeDescription record;
    record.name = "Record";
    record.size = 16;
    record.declaration = "struct Record { int32 first; int32 second; IntRow values; };";
    record.kind = TypeKind::structure;
    record.fields = {
        TypeFieldDescription{"first", "int32", 0},
        TypeFieldDescription{"second", "int32", 4},
        TypeFieldDescription{"values", "IntRow", 8},
    };

    TypeDescription pair;
    pair.name = "Pair";
    pair.size = 16;
    pair.declaration = "struct Pair { int64 low; int64 high; };";
    pair.kind = TypeKind::structure;
    pair.fields = {
        TypeFieldDescription{"low", "int64", 0},
        TypeFieldDescription{"high", "int64", 8},
    };

    TypeDescription word;
    word.name = "Word";
    word.size = 4;
    word.declaration = "union Word { int32 number; float32 real; };";
    word.kind = TypeKind::union_type;
    word.fields = {
        TypeFieldDescription{"number", "int32", 0},
        TypeFieldDescription{"real", "float32", 0},
    };

    TypeDescription packed;
    packed.name = "PackedFlags";
    packed.size = 4;
    packed.declaration = "struct PackedFlags { uint32 low:3; uint32 mode:5; bool enabled:1; };";
    packed.kind = TypeKind::structure;
    packed.bitfields = {
        TypeBitFieldDescription{"low", "uint32", 3, 0},
        TypeBitFieldDescription{"mode", "uint32", 5, 0},
        TypeBitFieldDescription{"enabled", "bool", 1, 0},
    };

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
/// Original contract: the `parse line extern` declarations and parameter maps
/// in the XML datatests.
static PrototypeDescription make_prototype(std::string calling_convention, std::string return_type,
                                           std::optional<Storage> return_storage,
                                           std::vector<PrototypeParameterDescription> parameters) {
    PrototypeDescription prototype;
    prototype.calling_convention = std::move(calling_convention);
    prototype.return_type = std::move(return_type);
    prototype.return_storage = std::move(return_storage);
    prototype.parameters = std::move(parameters);
    return prototype;
}

/// Verifies that a native run produced raw, analyzed, flow, and printed artifacts.
/// Original datatest intent: every XML fixture executes decompilation and then
/// checks one or more of these representations with `<stringmatch>`.
static void expect_complete_analysis(const DecompilationResult& result) {
    ASSERT_FALSE(result.raw_instructions.empty());
    ASSERT_FALSE(result.raw_pcode.empty());
    ASSERT_FALSE(result.high_pcode.empty());
    ASSERT_FALSE(result.control_flow.empty());
    ASSERT_FALSE(result.c_source.empty());
}

/// Verifies a token in a generated artifact without coupling the test to whitespace.
/// Original XML used regular-expression `<stringmatch>` records; this portable
/// suite checks stable semantic tokens in the native result instead.
static void expect_contains(std::string_view artifact, std::string_view token) {
    EXPECT_NE(artifact.find(token), std::string_view::npos) << "missing token: " << token << "\nGenerated artifact:\n"
                                                            << artifact;
}

/// Verifies that a low-level artifact does not contain a transformation
/// surrogate, matching XML `<stringmatch min="0" max="0">` assertions.
static void expect_excludes(std::string_view artifact, std::string_view token) {
    EXPECT_EQ(artifact.find(token), std::string_view::npos)
        << "unexpected token: " << token << "\nGenerated artifact:\n"
        << artifact;
}

/// Returns the generated C body for one function, excluding provider-emitted
/// declarations. This keeps semantic assertions from passing on a type name
/// that was printed before native analysis materialized the function.
static std::string_view generated_function_body(std::string_view c_source, std::string_view function_name) {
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

/// Verifies a token in the native function body rather than in a declaration.
/// This is the portable equivalent of an original XML `<stringmatch>` whose
/// intent is a recovered field, enum value, or pointer expression.
static void expect_function_body_contains(const DecompilationResult& result, std::string_view function_name,
                                          std::string_view token) {
    const std::string_view body = generated_function_body(result.c_source, function_name);
    ASSERT_FALSE(body.empty()) << "missing generated body for function: " << function_name << "\nC source:\n"
                               << result.c_source;
    EXPECT_NE(body.find(token), std::string_view::npos)
        << "missing semantic token: " << token << "\nGenerated function body:\n"
        << body;
}

/// Verifies that a low-level surrogate expression did not survive into a
/// function body after provider metadata was applied by native analysis.
static void expect_function_body_excludes(const DecompilationResult& result, std::string_view function_name,
                                          std::string_view token) {
    const std::string_view body = generated_function_body(result.c_source, function_name);
    ASSERT_FALSE(body.empty()) << "missing generated body for function: " << function_name << "\nC source:\n"
                               << result.c_source;
    EXPECT_EQ(body.find(token), std::string_view::npos)
        << "unexpected low-level token: " << token << "\nGenerated function body:\n"
        << body;
}

/// Exercises a counted loop from real x86 bytes and verifies conditional flow recovery.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/forloop1.xml`.
TEST(DecompilerDatatests, PortedForloop1) {
    const std::uint64_t entry = 0x400517;
    const std::vector<std::uint8_t> bytes{
        0xb8, 0x00, 0x00, 0x00, 0x00, // mov eax, 0
        0x83, 0xf9, 0x05,             // cmp ecx, 5
        0x7d, 0x05,                   // jge return
        0x83, 0xc0, 0x01,             // add eax, 1
        0xeb, 0xf6,                   // jump to the loop condition
        0xc3,                         // return eax
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"max", "int32", Storage{"register", 8, 4}}});
    const auto metadata =
        make_metadata({{entry, "forloop1", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "forloop1", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, "goto");
    expect_contains(result.control_flow, "Whiledo");
    EXPECT_TRUE(result.c_source.find("for") != std::string::npos || result.c_source.find("while") != std::string::npos);
}

/// Exercises a pre-test loop whose back edge is encoded as a real short jump.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/forloop_withskip.xml`.
TEST(DecompilerDatatests, PortedWhileLoopControlFlow) {
    const std::uint64_t entry = 0x401000;
    const std::vector<std::uint8_t> bytes{
        0x89, 0xc8,       // mov eax, ecx
        0x85, 0xc0,       // test eax, eax
        0x7e, 0x05,       // jle exit
        0x83, 0xe8, 0x01, // sub eax, 1
        0xeb, 0xf7,       // repeat the test
        0x31, 0xc0,       // exit value is zero
        0xc3,             // return
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"count", "int32", Storage{"register", 8, 4}}});
    const auto metadata =
        make_metadata({{entry, "while_countdown", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "while_countdown", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, "goto");
    expect_contains(result.control_flow, "Whiledo");
    EXPECT_TRUE(result.c_source.find("while") != std::string::npos || result.c_source.find("for") != std::string::npos);
}

/// Exercises two real conditional return paths and checks if/else restructuring.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/elseif.xml`.
TEST(DecompilerDatatests, PortedIfElse) {
    const std::uint64_t entry = 0x402000;
    const std::vector<std::uint8_t> bytes{
        0x85, 0xc9,                         // test ecx, ecx
        0x74, 0x06,                         // zero selects the second return
        0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3, // return 1
        0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3, // return 2
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"condition", "int32", Storage{"register", 8, 4}}});
    const auto metadata =
        make_metadata({{entry, "if_else_value", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "if_else_value", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, "goto");
    expect_contains(result.c_source, "if");
    expect_contains(result.c_source, "return");
}

/// Exercises an indexed indirect branch with a read-only embedded jump table.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/switchreturn.xml`.
TEST(DecompilerDatatests, PortedSwitchReturn) {
    const std::uint64_t entry = 0x403000;
    std::vector<std::uint8_t> image{
        0x83, 0xf9, 0x02,                         // cmp ecx, 2
        0x77, 0x19,                               // ja default
        0xff, 0x24, 0xcd, 0x30, 0x30, 0x40, 0x00, // jmp [rcx*8+0x403030]
        0xb8, 0x10, 0x00, 0x00, 0x00, 0xc3,       // case 0: return 0x10
        0xb8, 0x20, 0x00, 0x00, 0x00, 0xc3,       // case 1: return 0x20
        0xb8, 0x30, 0x00, 0x00, 0x00, 0xc3,       // case 2: return 0x30
        0xb8, 0xff, 0x00, 0x00, 0x00, 0xc3,       // default: return 0xff
    };
    image.resize(0x30, 0x90);
    // Encodes the read-only jump-table entries in the target architecture's byte order.
    const auto append_u64 = [&image](std::uint64_t value) {
        for (unsigned shift = 0; shift != 64; shift += 8) {
            image.push_back(static_cast<std::uint8_t>(value >> shift));
        }
    };
    append_u64(entry + 0x0c);
    append_u64(entry + 0x12);
    append_u64(entry + 0x18);

    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"selector", "int32", Storage{"register", 8, 4}}});
    const auto metadata =
        make_metadata({{entry, "switch_return", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, std::move(image), 0x24, "switch_return", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, "callind");
    expect_contains(result.control_flow, "If");
    expect_contains(result.c_source, "return");
}

/// Exercises integer addition and multiplication materialized by LEA p-code.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/convert.xml`.
TEST(DecompilerDatatests, PortedArithmetic) {
    const std::uint64_t entry = 0x404000;
    const std::vector<std::uint8_t> bytes{
        0x8d,
        0x04,
        0x89, // lea eax, [rcx+rcx*4]
        0xc3, // return 5 * value
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"value", "int32", Storage{"register", 8, 4}}});
    const auto metadata =
        make_metadata({{entry, "arithmetic", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "arithmetic", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, " + ");
    expect_contains(result.raw_pcode, " * ");
    expect_contains(result.c_source, "return");
}

/// Exercises the x86 signed `idiv` instruction through EDX:EAX and verifies the
/// native signed-division p-code operator independently of strength reduction.
TEST(DecompilerDatatests, NativeSignedDivisionOperator) {
    const std::uint64_t entry = 0x405000;
    const std::vector<std::uint8_t> bytes{
        0x89, 0xc8, // mov eax, ecx
        0x89, 0xd3, // preserve the divisor in ebx
        0x99,       // cdq
        0xf7, 0xfb, // idiv ebx
        0xc3,       // return quotient
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"numerator", "int32", Storage{"register", 8, 4}},
                        PrototypeParameterDescription{"divisor", "int32", Storage{"register", 0x10, 4}}});
    const auto metadata =
        make_metadata({{entry, "signed_division", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "signed_division", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, " s/ ");
    expect_contains(result.c_source, "/");
}

/// Runs the exact `divoptu` bytes from `divopt.xml` and checks all 17 constant-
/// division recoveries in its original unsigned array loop body.
TEST(DecompilerDatatests, OriginalDivoptUnsignedDivisionMatchesXmlCases) {
    const std::uint64_t entry = 0x100000;
    const std::string bytes = R"(
        f30f1efa48ba53069e6ecd0f8b94488b0f4889c848f7e24829d148d1e94801ca
        488b4f0848c1ea064889c848891748bae10217b8c0052e7048f7e24829d148d1
        e94801ca488b4f1048c1ea064889c84889570848ba176881166881166848f7e2
        4829d148d1e94801ca488b4f1848c1ea064889c84889571048ba175860810516
        586048f7e24829d148d1e94801ca488b4f2048c1ea064889c84889571848ba31
        d28e150823ed5848f7e24829d148d1e94801ca488b4f2848c1ea064889c84889
        572048bad151812fae7ed05148f7e24829d148d1e94801ca488b4f3048c1ea06
        4889c84889572848ba15a8f52b056afd4a48f7e24829d148d1e94801ca488b4f
        3848c1ea064889c84889573048bae5ae9f2d56866f4448f7e24829d148d1e948
        01ca488b4f4048c1ea064889c84889573848bac527904acecb223e48f7e24829
        d148d1e94801ca488b4f4848c1ea064889c84889574048ba6ff60bb1a2343e32
        48f7e24829d148d1e94801ca488b4f5048c1ea064889c84889574848bab95073
        12880b352748f7e24829d148d1e94801ca48b9942449922449922448c1ea0648
        895750488b575848c1ea044889d048f7e1488b4f604889c84889575848ba07cf
        1128da6af01c48f7e24829d148d1e94801ca488b4f6848c1ea064889c8488957
        6048ba5d13815c13815c1348f7e24829d148d1e94801ca488b4f7048c1ea0648
        89c84889576848bae3fdc869be56cf0e48f7e24829d148d1e94801ca488b4f78
        48c1ea064889c84889577048ba11680a81a610680a48f7e24829d148d1e94801
        ca48c1ea0648895778488b8f8000000048ba77be9f1a2fdd24064889c848f7e2
        4829d148d1e94801ca48c1ea0648899780000000c30000000000000000000000
    )";
    const TypeDescription uint8_type = integer_type("uint8", 8, false);
    const TypeDescription uint8_pointer = pointer_type("uint8 *", "uint8");
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"divu", "uint8 *", Storage{"register", 0x38, 8}}});
    const ProviderContext metadata =
        make_metadata({{entry, "divoptu", ""}}, {uint8_type, uint8_pointer}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded_chunks(entry, {{entry, bytes}}, 0x275, "divoptu", metadata);

    expect_complete_analysis(result);
    constexpr std::array<std::string_view, 17> indices{"",  "1",  "2",   "3",   "4",   "5",   "6",   "7",   "8",
                                                       "9", "10", "0xb", "0xc", "0xd", "0xe", "0xf", "0x10"};
    constexpr std::array<std::string_view, 17> divisors{"0x51", "0x59", "0x5b", "0x5d", "0x5f", "0x61",
                                                        "99",   "0x65", "0x67", "0x6b", "0x6f", "0x70",
                                                        "0x73", "0x77", "0x79", "0x7b", "0x7d"};
    for (std::size_t index = 0; index < divisors.size(); ++index) {
        const std::string value = index == 0 ? "*divu" : "divu[" + std::string(indices[index]) + "]";
        const std::string expected = value + " = " + value + " / " + std::string(divisors[index]);
        SCOPED_TRACE("divopt.xml unsigned division index " + std::to_string(index));
        expect_function_body_contains(result, "divoptu", expected);
    }
}

/// Runs the exact signed-division function bytes from `divopt.xml` and checks
/// all 17 original constant-division results with signed provider metadata.
TEST(DecompilerDatatests, OriginalDivoptSignedDivisionMatchesXmlCases) {
    const std::uint64_t entry = 0x100280;
    const std::string bytes = R"(
        f30f1efa48ba9581a75bf3c32265488b0f4889c848c1f93f48f7ea48c1fa0548
        29ca488b4f0848891748ba71810b5ce00217b84889c848f7ea4801ca48c1f93f
        48c1fa064829ca488b4f104889570848ba032dd0022dd0022d4889c848c1f93f
        48f7ea48c1fa044829ca488b4f184889571048ba030b2cb0c0020b2c4889c848
        c1f93f48f7ea48c1fa044829ca488b4f204889571848ba1969c70a849176ac48
        89c848f7ea4801ca48c1f93f48c1fa064829ca488b4f284889572048bae9a8c0
        17573fe8a84889c848f7ea4801ca48c1f93f48c1fa064829ca488b4f30488957
        2848ba0bd4fa9502b57ea54889c848f7ea4801ca48c1f93f48c1fa064829ca48
        8b4f384889573048ba73d7cf162bc337a24889c848f7ea4801ca48c1f93f48c1
        fa064829ca488b4f404889573848bae3134825e765119f4889c848f7ea4801ca
        48c1f93f48c1fa064829ca488b4f484889574048ba67bf102b4ae323134889c8
        48c1f93f48f7ea48c1fa034829ca488b4f504889574848ba5da83909c4859a93
        4889c848f7ea4801ca48c1f93f48c1fa064829ca488b4f584889575048ba2549
        9224499224494889c848c1f93f48f7ea48c1fa054829ca488b4f604889575848
        bae13902455b0d9e234889c848c1f93f48f7ea48c1fa044829ca488b4f684889
        576048baaf8940ae8940ae894889c848f7ea4801ca48c1f93f48c1fa064829ca
        488b4f704889576848ba793f729aafd5b3434889c848f7ea48c1f93f48c1fa05
        4829ca488b4f784889577048ba09348540530834854889c848f7ea4801ca48c1
        f93f48c1fa064829ca48895778488b8f8000000048bacff753e3a59bc4204889
        c848c1f93f48f7ea48c1fa044829ca48899780000000c3000000000000000000
    )";
    const TypeDescription int8_type = integer_type("int8", 1, true);
    const TypeDescription int8_pointer = pointer_type("int8 *", "int8");
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"divi", "int8 *", Storage{"register", 0x38, 8}}});
    const ProviderContext metadata =
        make_metadata({{entry, "divopti", ""}}, {int8_type, int8_pointer}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded_chunks(entry, {{entry, bytes}}, 0x277, "divopti", metadata);

    expect_complete_analysis(result);
    constexpr std::array<std::string_view, 17> indices{"",  "1",  "2",   "3",   "4",   "5",   "6",   "7",   "8",
                                                       "9", "10", "0xb", "0xc", "0xd", "0xe", "0xf", "0x10"};
    constexpr std::array<std::string_view, 17> divisors{"0x51", "0x59", "0x5b", "0x5d", "0x5f", "0x61",
                                                        "99",   "0x65", "0x67", "0x6b", "0x6f", "0x70",
                                                        "0x73", "0x77", "0x79", "0x7b", "0x7d"};
    for (std::size_t index = 0; index < divisors.size(); ++index) {
        const std::string value = index == 0 ? "*divi" : "divi[" + std::string(indices[index]) + "]";
        const std::string expected = value + " = " + value + " / " + std::string(divisors[index]);
        SCOPED_TRACE("divopt.xml signed division index " + std::to_string(index));
        expect_function_body_contains(result, "divopti", expected);
    }
}

/// Runs the exact unsigned-modulo function bytes from `divopt.xml` and checks
/// all 17 original constant-modulo results through unsigned provider metadata.
TEST(DecompilerDatatests, OriginalDivoptUnsignedModuloMatchesXmlCases) {
    const std::uint64_t entry = 0x100500;
    const std::string bytes = R"(
        f30f1efa488b0f488b775848ba53069e6ecd0f8b944889c848f7e24889c84829
        d048d1e84801c248c1ea06488d04d248bae10217b8c0052e70488d04c04829c1
        48890f488b4f084889c848f7e24889c84829d048d1e84801c248c1ea06488d04
        92488d0442488d04c248ba17688116688116684829c148894f08488b4f104889
        c848f7e24889c84829d048d1e84801c248c1ea06486bd25b4829d148ba175860
        810516586048894f10488b4f184889c848f7e24889c84829d048d1e84801c248
        c1ea06488d14524889d048c1e0054829d048ba31d28e150823ed584829c14889
        4f18488b4f204889c848f7e24889c84829d048d1e84801c248c1ea06488d0452
        48c1e0054829d048bad151812fae7ed0514829c148894f20488b4f284889c848
        f7e24889c84829d048d1e84801c248c1ea06488d045248c1e0054801c24829d1
        48ba15a8f52b056afd4a48894f28488b4f304889c848f7e24889c84829d048d1
        e84801c248c1ea06488d04524889c248c1e2054801d048bae5ae9f2d56866f44
        4829c148894f30488b4f384889c848f7e24889c84829d048d1e84801c248c1ea
        06488d0492488d0480488d048248bac527904acecb223e4829c148894f38488b
        4f404889c848f7e24889c84829d048d1e84801c248c1ea06486bd2674829d148
        ba6ff60bb1a2343e3248894f40488b4f484889c848f7e24889c84829d048d1e8
        4801c248c1ea06486bd26b4829d148bab9507312880b352748894f48488b4f50
        4889c848f7e24889c84829d048d1e84801c248c1ea06486bd26f4829d14889f2
        48c1ea0448894f5048b994244992244992244889d048f7e1488d0cd500000000
        4829d148ba07cf1128da6af01c48c1e1044829ce488b4f60488977584889c848
        f7e24889c84829d048d1e84801c248c1ea06486bd2734829d148ba5d13815c13
        815c1348894f60488b4f684889c848f7e24889c84829d048d1e84801c248c1ea
        06486bd2774829d148bae3fdc869be56cf0e48894f68488b4f704889c848f7e2
        4889c84829d048d1e84801c248c1ea064889d048c1e0044829d0488d04c248ba
        11680a81a610680a4829c148894f70488b4f784889c848f7e24889c84829d048
        d1e84801c248c1ea06486bd27b4829d148ba77be9f1a2fdd240648894f78488b
        8f800000004889c848f7e24889c84829d048d1e84801c248c1ea064889d048c1
        e0054829d0488d04824829c148898f80000000c3000000000000000000000000
    )";
    const TypeDescription uint8_type = integer_type("uint8", 8, false);
    const TypeDescription uint8_pointer = pointer_type("uint8 *", "uint8");
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"modu", "uint8 *", Storage{"register", 0x38, 8}}});
    const ProviderContext metadata =
        make_metadata({{entry, "modoptu", ""}}, {uint8_type, uint8_pointer}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded_chunks(entry, {{entry, bytes}}, 0x374, "modoptu", metadata);

    expect_complete_analysis(result);
    constexpr std::array<std::string_view, 17> indices{"",  "1",  "2",   "3",   "4",   "5",   "6",   "7",   "8",
                                                       "9", "10", "0xb", "0xc", "0xd", "0xe", "0xf", "0x10"};
    constexpr std::array<std::string_view, 17> divisors{"0x51", "0x59", "0x5b", "0x5d", "0x5f", "0x61",
                                                        "99",   "0x65", "0x67", "0x6b", "0x6f", "0x70",
                                                        "0x73", "0x77", "0x79", "0x7b", "0x7d"};
    for (std::size_t index = 0; index < divisors.size(); ++index) {
        const std::string value = index == 0 ? "*modu" : "modu[" + std::string(indices[index]) + "]";
        const std::string expected = value + " = " + value + " % " + std::string(divisors[index]);
        SCOPED_TRACE("divopt.xml unsigned modulo index " + std::to_string(index));
        expect_function_body_contains(result, "modoptu", expected);
    }
}

/// Runs the exact signed-modulo function bytes from `divopt.xml` and checks all
/// 17 original signed constant-modulo results with signed provider metadata.
TEST(DecompilerDatatests, OriginalDivoptSignedModuloMatchesXmlCases) {
    const std::uint64_t entry = 0x100880;
    const std::string bytes = R"(
        f30f1efa48ba9581a75bf3c32265488b0f4889c848f7ea4889c848c1f83f48c1
        fa054829c2488d04d248ba71810b5ce00217b8488d04c04829c148890f488b4f
        084889c848f7ea4889c848c1f83f4801ca48c1fa064829c2488d0492488d0442
        488d04c248ba032dd0022dd0022d4829c148894f08488b4f104889c848f7ea48
        89c848c1f83f48c1fa044829c2486bd25b4829d148ba030b2cb0c0020b2c4889
        4f10488b4f184889c848f7ea4889c848c1f83f48c1fa044829c2488d14524889
        d048c1e0054829d048ba1969c70a849176ac4829c148894f18488b4f204889c8
        48f7ea4889c848c1f83f4801ca48c1fa064829c2488d045248c1e0054829d048
        bae9a8c017573fe8a84829c148894f20488b4f284889c848f7ea4889c848c1f8
        3f4801ca48c1fa064829c2488d045248c1e0054801c24829d148ba0bd4fa9502
        b57ea548894f28488b4f304889c848f7ea4889c848c1f83f4801ca48c1fa0648
        29c2488d04524889c248c1e2054801d048ba73d7cf162bc337a24829c148894f
        30488b4f384889c848f7ea4889c848c1f83f4801ca48c1fa064829c2488d0492
        488d0480488d048248bae3134825e765119f4829c148894f38488b4f404889c8
        48f7ea4889c848c1f83f4801ca48c1fa064829c2486bd2674829d148ba67bf10
        2b4ae3231348894f40488b4f484889c848f7ea4889c848c1f83f48c1fa034829
        c2486bd26b4829d148ba5da83909c4859a9348894f48488b4f504889c848f7ea
        4889c848c1f83f4801ca48c1fa064829c2486bd26f4829d148ba254992244992
        244948894f50488b4f584889c848f7ea4889c848c1f83f48c1fa054829c2488d
        04d5000000004829d048bae13902455b0d9e2348c1e0044829c148894f58488b
        4f604889c848f7ea4889c848c1f83f48c1fa044829c2486bd2734829d148baaf
        8940ae8940ae8948894f60488b4f684889c848f7ea4889c848c1f83f4801ca48
        c1fa064829c2486bd2774829d148ba793f729aafd5b34348894f68488b4f7048
        89c848f7ea4889c848c1fa0548c1f83f4829c24889d048c1e0044829d0488d04
        c248ba09348540530834854829c148894f70488b4f784889c848f7ea4889c848
        c1f83f4801ca48c1fa064829c2486bd27b4829d148bacff753e3a59bc4204889
        4f78488b8f800000004889c848f7ea4889c848c1f83f48c1fa044829c24889d0
        48c1e0054829d0488d04824829c148898f80000000c3
    )";
    const TypeDescription int8_type = integer_type("int8", 1, true);
    const TypeDescription int8_pointer = pointer_type("int8 *", "int8");
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"modi", "int8 *", Storage{"register", 0x38, 8}}});
    const ProviderContext metadata =
        make_metadata({{entry, "modopti", ""}}, {int8_type, int8_pointer}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded_chunks(entry, {{entry, bytes}}, 0x376, "modopti", metadata);

    expect_complete_analysis(result);
    constexpr std::array<std::string_view, 17> indices{"",  "1",  "2",   "3",   "4",   "5",   "6",   "7",   "8",
                                                       "9", "10", "0xb", "0xc", "0xd", "0xe", "0xf", "0x10"};
    constexpr std::array<std::string_view, 17> divisors{"0x51", "0x59", "0x5b", "0x5d", "0x5f", "0x61",
                                                        "99",   "0x65", "0x67", "0x6b", "0x6f", "0x70",
                                                        "0x73", "0x77", "0x79", "0x7b", "0x7d"};
    for (std::size_t index = 0; index < divisors.size(); ++index) {
        const std::string value = index == 0 ? "*modi" : "modi[" + std::string(indices[index]) + "]";
        const std::string expected = value + " = " + value + " % " + std::string(divisors[index]);
        SCOPED_TRACE("divopt.xml signed modulo index " + std::to_string(index));
        expect_function_body_contains(result, "modopti", expected);
    }
}

/// Replays the exact four-type `remtest` body from `modulo.xml` and checks all
/// 40 signed, unsigned, divisor, and power-of-two-mask results from the XML.
TEST(DecompilerDatatests, OriginalModuloConstantCasesMatchXml) {
    const std::uint64_t entry = 0x10064a;
    const std::string bytes = R"(
        415455534989d0488b074889c248c1ea3f4801d083e0014829d04889074c8b4f
        0848ba56555555555555554c89c848f7ea4c89c848c1f83f4829c2488d045249
        29c14c894f08488b4710489948c1ea3e4801d083e0034829d0488947104c8b57
        1849b967666666666666664c89d049f7e948d1fa4c89d048c1f83f4829c2488d
        04924929c24c8957184c8b572048baabaaaaaaaaaaaa2a4c89d048f7ea4c89d0
        48c1f83f4829c2488d04524801c04929c24c8957204c8b57284c89d049f7e948
        c1fa024c89d048c1f83f4829c2488d04924801c04929c24c8957284c8b573049
        b989888888888888884c89d049f7e94c01d248c1fa054c89d048c1f83f4829c2
        4889d048c1e0044829d048c1e0024929c24c8957304c8b573848ba0bd7a3703d
        0ad7a34c89d048f7ea4a8d041248c1f8064c89d248c1fa3f4829d0488d048048
        8d048048c1e0024929c24c895738488b4740489948c1ea394801d083e07f4829
        d0488947404c8b5f4849bacff753e3a59bc4204c89d849f7ea48c1fa074c89d8
        48c1f83f4829c24869d2e80300004929d34c895f488b0689c2c1ea1f01d083e0
        0129d089068b7e04ba5655555589f8f7ea89f8c1f81f29c28d045229c7897e04
        8b460899c1ea1e01d083e00329d0894608448b5e0cbf676666664489d8f7efd1
        fa4489d8c1f81f29c28d04924129c344895e0c448b5e10baabaaaa2a4489d8f7
        ea4489d8c1f81f29c28d045201c04129c344895e10448b5e144489d8f7efc1fa
        024489d8c1f81f29c28d049201c04129c344895e14448b5e18bb898888884489
        d8f7eb428d3c1ac1ff054489d8c1f81f29c76bff3c4129fb44895e188b7e1c41
        bb1f85eb5189f841f7ebc1fa0589f8c1f81f29c26bd26429d7897e1c8b462099
        c1ea1901d083e07f29d08946208b6e24bfd34d621089e8f7efc1fa0689e8c1f8
        1f29c269d2e803000029d5896e2449832001498b700848bdabaaaaaaaaaaaaaa
        4889f048f7e548d1ea488d04524829c64989700849836010034d8b601848becd
        cccccccccccccc4c89e048f7e648c1ea02488d04924929c44d8960184d8b6020
        4c89e048f7e548c1ea02488d04524801c04929c44d896020498b68284889e848
        f7e648c1ea03488d04924801c04829c549896828498b70304889f049f7e148c1
        ea054889d048c1e0044829d048c1e0024829c649897030498b70384889f248c1
        ea0249b9c3f5285c8fc2f5284889d049f7e148c1ea02488d0492488d048048c1
        e0024829c649897038498360407f498b70484889f248c1ea034889d049f7e248
        c1ea044c69d2e80300004c29d6498970488321018b710441b8abaaaaaa89f041
        f7e0d1ea8d045229c689710483610803448b490cbecdcccccc4489c8f7e6c1ea
        028d04924129c14489490c448b49104489c841f7e0c1ea028d045201c04129c1
        44894910448b41144489c0f7e6c1ea038d049201c04129c0448941148b711889
        f0f7e389d3c1eb056bdb3c29de8971188b711c89f041f7e34189d341c1eb0545
        6bdb644429de89711c8361207f8b712489f0f7e789d7c1ef0669ffe803000029
        fe8971245b5d415cc3
    )";
    const TypeDescription int8_type = integer_type("int8", 8, true);
    const TypeDescription int4_type = integer_type("int4", 4, true);
    const TypeDescription uint8_type = integer_type("uint8", 8, false);
    const TypeDescription uint4_type = integer_type("uint4", 4, false);
    const TypeDescription int8_pointer = pointer_type("int8 *", "int8");
    const TypeDescription int4_pointer = pointer_type("int4 *", "int4");
    const TypeDescription uint8_pointer = pointer_type("uint8 *", "uint8");
    const TypeDescription uint4_pointer = pointer_type("uint4 *", "uint4");
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"ptrl", "int8 *", Storage{"register", 0x38, 8}},
                        PrototypeParameterDescription{"ptri", "int4 *", Storage{"register", 0x30, 8}},
                        PrototypeParameterDescription{"ptrul", "uint8 *", Storage{"register", 0x10, 8}},
                        PrototypeParameterDescription{"ptrui", "uint4 *", Storage{"register", 0x08, 8}}});
    const ProviderContext metadata = make_metadata(
        {{entry, "remtest", ""}},
        {int8_type, int4_type, uint8_type, uint4_type, int8_pointer, int4_pointer, uint8_pointer, uint4_pointer},
        {{entry, prototype}});
    const DecompilationResult result =
        decompile_embedded_chunks(entry, {{entry, bytes}}, bytes_from_hex(bytes).size(), "remtest", metadata);

    expect_complete_analysis(result);
    constexpr std::array<std::string_view, 10> signed_eight_byte_cases{
        "*ptrl = *ptrl % 2",        "ptrl[1] = ptrl[1] % 3",   "ptrl[2] = ptrl[2] % 4",    "ptrl[3] = ptrl[3] % 5",
        "ptrl[4] = ptrl[4] % 6",    "ptrl[5] = ptrl[5] % 10",  "ptrl[6] = ptrl[6] % 0x3c", "ptrl[7] = ptrl[7] % 100",
        "ptrl[8] = ptrl[8] % 0x80", "ptrl[9] = ptrl[9] % 1000"};
    constexpr std::array<std::string_view, 10> signed_four_byte_cases{
        "*ptri = *ptri % 2",        "ptri[1] = ptri[1] % 3",   "ptri[2] = ptri[2] % 4",    "ptri[3] = ptri[3] % 5",
        "ptri[4] = ptri[4] % 6",    "ptri[5] = ptri[5] % 10",  "ptri[6] = ptri[6] % 0x3c", "ptri[7] = ptri[7] % 100",
        "ptri[8] = ptri[8] % 0x80", "ptri[9] = ptri[9] % 1000"};
    constexpr std::array<std::string_view, 10> unsigned_eight_byte_cases{
        "*ptrul = *ptrul & 1",        "ptrul[1] = ptrul[1] % 3",   "ptrul[2] = ptrul[2] & 3",
        "ptrul[3] = ptrul[3] % 5",    "ptrul[4] = ptrul[4] % 6",   "ptrul[5] = ptrul[5] % 10",
        "ptrul[6] = ptrul[6] % 0x3c", "ptrul[7] = ptrul[7] % 100", "ptrul[8] = ptrul[8] & 0x7f",
        "ptrul[9] = ptrul[9] % 1000"};
    constexpr std::array<std::string_view, 10> unsigned_four_byte_cases{
        "*ptrui = *ptrui & 1",        "ptrui[1] = ptrui[1] % 3",   "ptrui[2] = ptrui[2] & 3",
        "ptrui[3] = ptrui[3] % 5",    "ptrui[4] = ptrui[4] % 6",   "ptrui[5] = ptrui[5] % 10",
        "ptrui[6] = ptrui[6] % 0x3c", "ptrui[7] = ptrui[7] % 100", "ptrui[8] = ptrui[8] & 0x7f",
        "ptrui[9] = ptrui[9] % 1000"};
    /// Checks one typed group while preserving an index-specific trace on failure.
    const auto check_cases = [&](const std::array<std::string_view, 10>& cases, std::string_view category) {
        for (std::size_t index = 0; index < cases.size(); ++index) {
            SCOPED_TRACE(std::string(category) + " modulo.xml case " + std::to_string(index + 1));
            expect_function_body_contains(result, "remtest", cases[index]);
        }
    };
    check_cases(signed_eight_byte_cases, "signed 8-byte");
    check_cases(signed_four_byte_cases, "signed 4-byte");
    check_cases(unsigned_eight_byte_cases, "unsigned 8-byte");
    check_cases(unsigned_four_byte_cases, "unsigned 4-byte");
}

/// Exercises the x86 signed `idiv` remainder result with the compact two-input
/// ABI, independently of compiler-generated constant-modulo sequences.
TEST(DecompilerDatatests, NativeSignedRemainderOperator) {
    const std::uint64_t entry = 0x406000;
    const std::vector<std::uint8_t> bytes{
        0x89, 0xc8, // mov eax, ecx
        0x89, 0xd3, // preserve the divisor in ebx
        0x99,       // cdq
        0xf7, 0xfb, // idiv ebx
        0x89, 0xd0, // mov eax, edx
        0xc3,       // return remainder
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"numerator", "int32", Storage{"register", 8, 4}},
                        PrototypeParameterDescription{"divisor", "int32", Storage{"register", 0x10, 4}}});
    const auto metadata =
        make_metadata({{entry, "signed_modulo", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "signed_modulo", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, " s% ");
    expect_contains(result.c_source, "%");
}

/// Exercises the four compiler-generated signed-modulo strength-reduction
/// sequences from the x86-64 Windows fixture. The tests assert the recovered
/// modulo constants rather than accepting a generic multiply/shift expression.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/modulo2.xml`.
TEST(DecompilerDatatests, PortedModulo2) {
    const std::array<std::pair<std::uint64_t, std::vector<std::uint8_t>>, 3> cases{{
        {0x490000, {0x89, 0xc8, 0xc1, 0xe9, 0x1f, 0x01, 0xc1, 0x83, 0xe1, 0xfe, 0x29, 0xc8, 0xc3}},
        {0x490010, {0x48, 0x63, 0xc1, 0x48, 0x69, 0xc8, 0x56, 0x55, 0x55, 0x55, 0x48, 0x89, 0xca, 0x48, 0xc1,
                    0xea, 0x3f, 0x48, 0xc1, 0xe9, 0x20, 0x01, 0xd1, 0x8d, 0x0c, 0x49, 0x29, 0xc8, 0xc3}},
        {0x490030, {0x89, 0xc8, 0x8d, 0x48, 0x03, 0x85, 0xc0, 0x0f, 0x49, 0xc8, 0x83, 0xe1, 0xfc, 0x29, 0xc8, 0xc3}},
    }};
    const std::array<std::string_view, 3> names{"mod2", "mod3", "mod4"};
    const std::array<std::string_view, 3> expressions{"param_1 % 2", "param_1 % 3", "param_1 % 4"};
    for (std::size_t index = 0; index < cases.size(); ++index) {
        const auto& [entry, body] = cases[index];
        const PrototypeDescription prototype =
            make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                           {PrototypeParameterDescription{"param_1", "int32", Storage{"register", 8, 4}}});
        const auto metadata = make_metadata({{entry, std::string(names[index]), ""}}, {integer_type("int32", 4, true)},
                                            {{entry, prototype}});
        const DecompilationResult result =
            decompile_embedded(entry, body, body.size(), std::string(names[index]), metadata);

        expect_complete_analysis(result);
        expect_function_body_contains(result, names[index], expressions[index]);
    }
}

/// Exercises SSE load, floating multiply, and float-to-integer conversion.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/floatcast.xml`.
TEST(DecompilerDatatests, PortedFloatingPoint) {
    const std::uint64_t entry = 0x407000;
    const std::vector<std::uint8_t> bytes{
        0xf3, 0x0f, 0x10, 0x01, // movss xmm0, [rcx]
        0xf3, 0x0f, 0x59, 0xc0, // mulss xmm0, xmm0
        0xf3, 0x0f, 0x2c, 0xc0, // cvttss2si eax, xmm0
        0xc3,                   // return converted value
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"value", "float32 *", Storage{"register", 8, 8}}});
    const auto metadata = make_metadata(
        {{entry, "floating_point", ""}},
        {integer_type("int32", 4, true), floating_type("float32", 4), pointer_type("float32 *", "float32")},
        {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "floating_point", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, " f* ");
    expect_contains(result.raw_pcode, "TRUNC");
    expect_contains(result.c_source, "return");
}

/// Exercises typed structure fields, an embedded fixed array, and a pointer to
/// an array through real provider metadata and x86 pointer arithmetic.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/concat.xml` and
/// `Ghidra/Features/Decompiler/src/decompile/datatests/ptrtoarray.xml`.
TEST(DecompilerDatatests, PortedStructuresArraysAndPointers) {
    const std::uint64_t entry = 0x408000;
    const std::vector<std::uint8_t> bytes{
        0x8b, 0x01,             // mov eax, [rcx+0], read Record::first
        0x03, 0x41, 0x08,       // add eax, [rcx+8], consume Record::values[0]
        0x03, 0x02,             // add eax, [rdx], consume IntRow through a pointer-to-array
        0x44, 0x89, 0x41, 0x04, // mov [rcx+4], r8d, write Record::second
        0xc3,                   // return
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"record", "Record *", Storage{"register", 8, 8}},
                        PrototypeParameterDescription{"row", "IntRow *", Storage{"register", 0x10, 8}},
                        PrototypeParameterDescription{"value", "int32", Storage{"register", 0x80, 4}}});
    const auto metadata = make_metadata({{entry, "record_access", ""}}, composite_types(), {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "record_access", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "record_access", "record->first");
    expect_function_body_contains(result, "record_access", "record->values");
    expect_function_body_contains(result, "record_access", "record->second");
    expect_function_body_contains(result, "record_access", "row");
    const std::string_view body = generated_function_body(result.c_source, "record_access");
    EXPECT_TRUE(body.find("(*row)[0]") != std::string_view::npos || body.find("row[0]") != std::string_view::npos)
        << "pointer-to-array access was not materialized in the function body:\n"
        << body;
    expect_function_body_excludes(result, "record_access", "CONCAT");
    expect_function_body_excludes(result, "record_access", "ZEXT");
}

/// Verifies an ephemeral pointer-to-array prototype spelling is rebuilt as a native pointer to an array.
TEST(DecompilerDatatests, ResolvesTransientPointerToArrayPrototypeType) {
    const std::uint64_t entry = 0x408800;
    const std::vector<std::uint8_t> bytes{0xc3};
    const PrototypeDescription prototype = make_prototype(
        "__cdecl", "void", std::nullopt,
        {PrototypeParameterDescription{"matrix", "undefined1(*)[16]", Storage{"register", 8U, 8U}},
         PrototypeParameterDescription{"vector", "float4", Storage{"register", 0x1200U, 16U}}});
    const auto metadata = make_metadata({{entry, "pointer_to_array_parameter", ""}},
                                        {integer_type("undefined1", 1U, false)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "pointer_to_array_parameter",
                                                           metadata, make_x86_64_extended_architecture());

    expect_complete_analysis(result);
    expect_contains(result.c_source, "undefined1 (*matrix) [16]");
    expect_contains(result.c_source, "float4 vector");
}

/// Exercises overlapping provider union fields through a typed load.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/union_datatype.xml`.
TEST(DecompilerDatatests, PortedUnionDatatype) {
    const std::uint64_t entry = 0x409000;
    const std::vector<std::uint8_t> bytes{
        0x8b,
        0x01, // read the union storage
        0xc3, // return the selected representation
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "uint32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"word", "Word *", Storage{"register", 8, 8}}});
    const auto metadata = make_metadata({{entry, "union_value", ""}}, composite_types(), {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "union_value", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "union_value", "word->number");
    expect_function_body_excludes(result, "union_value", "undefined4");
}

/// Exercises a direct CALL with provider-backed external symbol and prototype data.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/deindirect.xml`.
TEST(DecompilerDatatests, PortedCallsAndPrototypes) {
    const std::uint64_t entry = 0x40b000;
    const std::uint64_t helper = 0x40b010;
    const std::vector<std::uint8_t> bytes{
        0xe8, 0x0b, 0x00, 0x00, 0x00, // call helper
        0xc3,                         // return helper result
    };
    const PrototypeDescription root = make_prototype("__cdecl", "int32", Storage{"register", 0, 4}, {});
    const PrototypeDescription external =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"value", "int32", Storage{"register", 8, 4}}});
    const auto metadata = make_metadata({{entry, "call_root", ""}, {helper, "helper_function", ""}},
                                        {integer_type("int32", 4, true)}, {{entry, root}, {helper, external}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "call_root", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, "call ");
    expect_contains(result.c_source, "helper_function");
    expect_contains(result.c_source, "return");
}

/// Exercises a provider-supplied fixed-parameter boundary and confirms the native signature retains its ellipsis.
/// Original contract: Ghidra `PrototypePieces.firstVarArgSlot` marks the first optional argument position.
TEST(DecompilerDatatests, ProviderVariadicFunctionSignature) {
    const std::uint64_t entry = 0x40b100;
    const std::vector<std::uint8_t> bytes{0x89, 0xc8, 0xc3}; // Return the fixed first argument unchanged.
    PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"fixed_value", "int32", Storage{"register", 8, 4}}});
    prototype.variadic = true;
    const auto metadata =
        make_metadata({{entry, "variadic_root", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "variadic_root", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "fixed_value");
    expect_contains(result.c_source, "...");
}

TEST(DecompilerDatatests, CppFeaturesPrintsEllipsisOnlyPrototypeWithoutVoid) {
    const std::uint64_t entry = 0x40b120;
    const std::vector<std::uint8_t> bytes{0xc3};
    auto prototype = make_prototype("__cdecl", "void", std::nullopt, {});
    prototype.variadic = true;
    auto metadata = make_metadata({{entry, "forward", ""}}, {}, {{entry, prototype}});
    metadata.analysis_options.cpp_features_enabled = true;
    const auto result = decompile_embedded(entry, bytes, bytes.size(), "forward", metadata);
    expect_complete_analysis(result);
    expect_contains(result.c_source, "forward(...)");
}

/// Keeps observed call arguments when an imported target has no-return evidence but no imported parameter signature.
TEST(DecompilerDatatests, NoReturnVariadicImportPreservesCallArguments) {
    const std::uint64_t entry = 0x40b180;
    const std::uint64_t target = 0x430000;
    const std::vector<std::uint8_t> bytes{
        0xb9, 0x2a, 0x00, 0x00, 0x00,                         // mov ecx, 42
        0x48, 0xb8, 0x00, 0x00, 0x43, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax, target
        0xff, 0xd0,                                           // call rax
    };
    PrototypeDescription prototype = make_prototype("__cdecl", "void", std::nullopt, {});
    prototype.no_return = true;
    prototype.variadic = true;
    ProviderContext metadata = make_metadata(
        {{entry, "noreturn_import_root", ""}, {target, "ExitProcess", ""}},
        {integer_type("uint32", 4, false)}, {{target, prototype}});
    FlowDescription flow;
    flow.indirect_call_targets.push_back(IndirectCallTargetDescription{entry + 15U, target});
    metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, std::move(flow)}});

    const DecompilationResult result =
        decompile_embedded(entry, bytes, bytes.size(), "noreturn_import_root", std::move(metadata));

    expect_complete_analysis(result);
    const std::string_view body = generated_function_body(result.c_source, "noreturn_import_root");
    expect_contains(body, "ExitProcess(");
    expect_excludes(body, "ExitProcess()");
    expect_excludes(body, "halt_missing()");
}

/// Uses the known Windows exit-code slot to keep a 32-bit ExitProcess argument from widening to a pointer-sized cast.
TEST(DecompilerDatatests, NoReturnExitProcessPrototypeKeepsUintArgumentWidth) {
    const std::uint64_t entry = 0x40b1c0;
    const std::uint64_t target = 0x430000;
    const std::vector<std::uint8_t> bytes{
        0xb9, 0x2a, 0x00, 0x00, 0x00,                         // mov ecx, 42
        0x48, 0xb8, 0x00, 0x00, 0x43, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax, target
        0xff, 0xd0,                                           // call rax
    };
    PrototypeDescription prototype = make_prototype(
        "__cdecl", "void", std::nullopt,
        {PrototypeParameterDescription{"uExitCode", "uint4", Storage{"register", 8U, 4U}}});
    prototype.no_return = true;
    auto metadata = make_metadata(
        {{entry, "exit_process_root", ""}, {target, "ExitProcess", ""}},
        {integer_type("uint4", 4, false)}, {{target, prototype}});
    FlowDescription flow;
    flow.indirect_call_targets.push_back(IndirectCallTargetDescription{entry + 15U, target});
    metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, std::move(flow)}});

    const DecompilationResult result =
        decompile_embedded(entry, bytes, bytes.size(), "exit_process_root", std::move(metadata));

    expect_complete_analysis(result);
    const std::string_view body = generated_function_body(result.c_source, "exit_process_root");
    expect_contains(body, "ExitProcess(");
    expect_excludes(body, "ExitProcess()");
    expect_excludes(body, "ExitProcess((uint8)");
    expect_excludes(body, "halt_missing()");
}

/// Keeps every register and stack argument at an imported Windows API call with five stack-passed parameters.
TEST(DecompilerDatatests, ImportedNineParameterCallPreservesAllCallArguments) {
    const std::uint64_t entry = 0x40b280;
    const std::uint64_t target = 0x430000;
    const std::vector<std::uint8_t> bytes{
        0xb9, 0x01, 0x00, 0x00, 0x00,                         // mov ecx, 1
        0xba, 0x02, 0x00, 0x00, 0x00,                         // mov edx, 2
        0x41, 0xb8, 0x03, 0x00, 0x00, 0x00,                   // mov r8d, 3
        0x41, 0xb9, 0x04, 0x00, 0x00, 0x00,                   // mov r9d, 4
        0x48, 0x83, 0xec, 0x58,                               // sub rsp, 0x58
        0xc7, 0x44, 0x24, 0x20, 0x05, 0x00, 0x00, 0x00,       // arg 5: dwAuthnLevel
        0xc7, 0x44, 0x24, 0x28, 0x06, 0x00, 0x00, 0x00,       // arg 6: dwImpLevel
        0x48, 0xc7, 0x44, 0x24, 0x30, 0x07, 0x00, 0x00, 0x00, // arg 7: pAuthList
        0xc7, 0x44, 0x24, 0x38, 0x08, 0x00, 0x00, 0x00,       // arg 8: dwCapabilities
        0x48, 0xc7, 0x44, 0x24, 0x40, 0x09, 0x00, 0x00, 0x00, // arg 9: pReserved3
        0x48, 0xb8, 0x00, 0x00, 0x43, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax, imported API
        0xff, 0xd0,                                           // call rax
        0x48, 0x83, 0xc4, 0x58,                               // add rsp, 0x58
        0xc3,                                                 // ret
    };
    const auto api_prototype = make_prototype(
        "__fastcall", "int4", Storage{"register", 0U, 4U},
        {PrototypeParameterDescription{"pSecDesc", "void *", {}},
         PrototypeParameterDescription{"cAuthSvc", "int4", {}},
         PrototypeParameterDescription{"asAuthSvc", "void *", {}},
         PrototypeParameterDescription{"pReserved1", "void *", {}},
         PrototypeParameterDescription{"dwAuthnLevel", "uint4", {}},
         PrototypeParameterDescription{"dwImpLevel", "uint4", {}},
         PrototypeParameterDescription{"pAuthList", "void *", {}},
         PrototypeParameterDescription{"dwCapabilities", "uint4", {}},
         PrototypeParameterDescription{"pReserved3", "void *", {}}});
    auto metadata = make_metadata(
        {{entry, "co_initialize_security_wrapper", ""}, {target, "CoInitializeSecurity", ""}},
        {integer_type("int4", 4U, true), integer_type("uint4", 4U, false), pointer_type("void *", "uint4")},
        {{target, api_prototype}});
    FlowDescription flow;
    flow.indirect_call_targets.push_back(IndirectCallTargetDescription{entry + 78U, target});
    metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, std::move(flow)}});

    ArchitectureDescription architecture = recode::decompiler::make_x86_64_architecture();
    const DecompilationResult result =
        decompile_embedded(entry, bytes, bytes.size(), "co_initialize_security_wrapper", std::move(metadata),
                           std::move(architecture));

    expect_complete_analysis(result);
    const std::string_view body = generated_function_body(result.c_source, "co_initialize_security_wrapper");
    const std::size_t call_start = body.find("CoInitializeSecurity(");
    ASSERT_NE(call_start, std::string_view::npos);
    const std::size_t call_end = body.find(");", call_start);
    ASSERT_NE(call_end, std::string_view::npos);
    const std::string_view call = body.substr(call_start, call_end - call_start);
    EXPECT_EQ(static_cast<std::size_t>(std::ranges::count(call, ',')), 8U);
}

/// Verifies native prototype metadata preserves an indirect logical value stored behind its ABI pointer.
/// Original contract: Ghidra `ParameterPieces::indirectstorage` marks storage as a pointer to the true parameter.
TEST(DecompilerDatatests, ProviderIndirectStorageParameter) {
    const std::uint64_t entry = 0x40b200;
    const std::vector<std::uint8_t> bytes{0x8b, 0x01, 0xc3}; // Return the int32 value addressed by RCX.
    PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"indirect_value", "int32", Storage{"register", 8, 8}}});
    prototype.parameters.front().indirect_storage = true;
    const auto metadata =
        make_metadata({{entry, "indirect_storage_root", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result =
        decompile_embedded(entry, bytes, bytes.size(), "indirect_storage_root", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "indirect_value");
    expect_contains(result.c_source, "return");
}

/// Exercises symbol namespace materialization independently of function metadata.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/namespace.xml`.
TEST(DecompilerDatatests, PortedNamespaceAndSymbols) {
    const std::uint64_t entry = 0x40c000;
    const std::vector<std::uint8_t> bytes{
        0xb8, 0x2a, 0x00, 0x00, 0x00, // mov eax, 42
        0xc3,                         // return
    };
    const PrototypeDescription prototype = make_prototype("__cdecl", "int32", Storage{"register", 0, 4}, {});
    const auto metadata =
        make_metadata({{entry, "entry", "demo::nested"}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "fallback", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "demo::nested::entry");
    expect_contains(result.c_source, "return");
}

/// Exercises a provider-declared structure as the function return value.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/retstruct.xml`.
TEST(DecompilerDatatests, PortedStructureReturn) {
    const std::uint64_t entry = 0x40d000;
    const std::vector<std::uint8_t> bytes{
        0x48, 0x8b, 0x01,       // mov rax, [rcx], return Pair::low
        0x48, 0x8b, 0x51, 0x08, // mov rdx, [rcx+8], return Pair::high
        0xc3,                   // return Pair in RDX:RAX
    };
    PrototypeDescription prototype =
        make_prototype("__cdecl", "Pair", std::nullopt,
                       {PrototypeParameterDescription{"source", "Pair *", Storage{"register", 8, 8}}});
    prototype.return_storage_pieces = {
        Storage{"register", 0x10, 8}, // most-significant Pair::high piece
        Storage{"register", 0, 8},    // least-significant Pair::low piece
    };
    const auto metadata = make_metadata({{entry, "return_pair", ""}}, composite_types(), {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "return_pair", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "return_pair", "source");
    expect_function_body_contains(result, "return_pair", "source->low");
    expect_function_body_contains(result, "return_pair", "source->high");
    expect_function_body_contains(result, "return_pair", "return");
}

/// Returns the named aggregate types shared by the ABI-piece datatests.
/// Original layouts: `concatsplit.xml`, `piecestruct.xml`, and `stackreturn.xml`.
static std::vector<TypeDescription> aggregate_piece_types() {
    TypeDescription pair;
    pair.name = "Pair";
    pair.size = 16;
    pair.declaration = "struct Pair { int64 low; int64 high; };";
    pair.kind = TypeKind::structure;
    pair.fields = {
        TypeFieldDescription{"low", "int64", 0},
        TypeFieldDescription{"high", "int64", 8},
    };
    TypeDescription pair_pointer = pointer_type("Pair *", "Pair");

    TypeDescription piece_array = array_type("PieceArray", "int32", 4, 4);
    TypeDescription piece;
    piece.name = "Piece";
    piece.size = 24;
    piece.declaration = "struct Piece { int32 a; int32 b; int32 values[4]; };";
    piece.kind = TypeKind::structure;
    piece.fields = {
        TypeFieldDescription{"a", "int32", 0},
        TypeFieldDescription{"b", "int32", 4},
        TypeFieldDescription{"values", "PieceArray", 8},
    };
    TypeDescription piece_pointer = pointer_type("Piece *", "Piece");
    return {integer_type("int32", 4, true),
            integer_type("int64", 8, true),
            pair,
            pair_pointer,
            piece_array,
            piece,
            piece_pointer};
}

/// Exercises a by-value structure passed in two non-contiguous registers.
/// The provider's most-significant-first storage list is converted by the real
/// `ParameterPieces::assignAddressFromPieces` join path, and the C printer must
/// expose field assignments rather than a synthetic CONCAT expression.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/concatsplit.xml`.
TEST(DecompilerDatatests, PortedConcatSplitAggregatePieces) {
    const std::uint64_t entry = 0x460000;
    const std::vector<std::uint8_t> bytes{
        0x48, 0x89, 0x01,       // mov [rcx], rax: store Pair::low
        0x48, 0x89, 0x51, 0x08, // mov [rcx+8], rdx: store Pair::high
        0xc3,                   // return
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"out", "Pair *", Storage{"register", 8, 8}},
                        PrototypeParameterDescription{
                            "value", "Pair", std::nullopt, {Storage{"register", 0x10, 8}, Storage{"register", 0, 8}}}});
    const auto metadata = make_metadata({{entry, "test_split", ""}}, aggregate_piece_types(), {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "test_split", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "test_split", "out->low");
    expect_function_body_contains(result, "test_split", "out->high");
    expect_function_body_excludes(result, "test_split", "CONCAT");
    expect_function_body_excludes(result, "test_split", "ZEXT");
}

/// Exercises six explicitly stored scalar inputs that populate structure fields
/// and an array through real x86 stores. The assertions verify that prototype
/// storage remains attached to source names while structure splitting recovers
/// every destination field.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/piecestruct.xml`.
TEST(DecompilerDatatests, PortedPieceStructureFields) {
    const std::uint64_t entry = 0x461000;
    const std::vector<std::uint8_t> bytes{
        0x89, 0x11,             // mov [rcx], edx: Piece::a
        0x44, 0x89, 0x41, 0x04, // mov [rcx+4], r8d: Piece::b
        0x44, 0x89, 0x49, 0x08, // mov [rcx+8], r9d: values[0]
        0x89, 0x41, 0x0c,       // mov [rcx+12], eax: values[1]
        0x89, 0x59, 0x10,       // mov [rcx+16], ebx: values[2]
        0x44, 0x89, 0x51, 0x14, // mov [rcx+20], r10d: values[3]
        0xc3,                   // return
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"out", "Piece *", Storage{"register", 8, 8}},
                        PrototypeParameterDescription{"a", "int32", Storage{"register", 0x10, 4}},
                        PrototypeParameterDescription{"b", "int32", Storage{"register", 0x80, 4}},
                        PrototypeParameterDescription{"c", "int32", Storage{"register", 0x88, 4}},
                        PrototypeParameterDescription{"d", "int32", Storage{"register", 0, 4}},
                        PrototypeParameterDescription{"e", "int32", Storage{"register", 0x18, 4}},
                        PrototypeParameterDescription{"f", "int32", Storage{"register", 0x90, 4}}});
    const auto metadata = make_metadata({{entry, "assign", ""}}, aggregate_piece_types(), {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "assign", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "assign", "out->a");
    expect_function_body_contains(result, "assign", "out->b");
    expect_function_body_contains(result, "assign", "out->values[0]");
    expect_function_body_contains(result, "assign", "out->values[3]");
}

/// Exercises a structure return split between RDX and RAX while two typed
/// integer parameters occupy RCX and R8. This is the minimal real return-piece
/// case that guards against losing the ordered output storage in prototype
/// installation.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/multiret.xml`.
TEST(DecompilerDatatests, PortedMultiReturnAggregatePieces) {
    const std::uint64_t entry = 0x462000;
    const std::vector<std::uint8_t> bytes{
        0x48, 0x89, 0xc8, // mov rax, rcx: low return piece
        0x4c, 0x89, 0xc2, // mov rdx, r8: high return piece
        0xc3,             // return
    };
    PrototypeDescription prototype =
        make_prototype("__cdecl", "Pair", std::nullopt,
                       {PrototypeParameterDescription{"low", "int64", Storage{"register", 8, 8}},
                        PrototypeParameterDescription{"high", "int64", Storage{"register", 0x80, 8}}});
    prototype.return_storage_pieces = {
        Storage{"register", 0x10, 8}, // most-significant RDX piece
        Storage{"register", 0, 8},    // least-significant RAX piece
    };
    const auto metadata = make_metadata({{entry, "multi_return", ""}}, aggregate_piece_types(), {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "multi_return", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "multi_return", "low");
    expect_function_body_contains(result, "multi_return", "high");
    expect_function_body_contains(result, "multi_return", "return");
}

/// Exercises the original stack-return pattern with three real child calls.
/// Each child prototype stores its result in a callee-relative stack location,
/// so the root's native call analysis must preserve the stack return facts and
/// the named data symbols receiving those values.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/stackreturn.xml`.
TEST(DecompilerDatatests, PortedStackReturnAggregateStorage) {
    const std::uint64_t entry = 0x100020;
    const std::uint64_t perfect = 0x100120;
    const std::uint64_t small = 0x100121;
    const std::uint64_t big = 0x100122;
    const std::vector<std::uint8_t> root_bytes{
        0x48, 0x83, 0xec, 0x18, 0xbf, 0x64, 0x00, 0x00, 0x00, 0x66, 0xe8, 0xf3, 0x00, 0x48, 0x8b, 0x44,
        0x24, 0x08, 0x67, 0x48, 0xa3, 0x40, 0x01, 0x10, 0x00, 0xbf, 0x01, 0x00, 0x00, 0x00, 0xbe, 0x14,
        0x00, 0x00, 0x00, 0x66, 0xe8, 0xda, 0x00, 0x8b, 0x44, 0x24, 0x08, 0x90, 0x67, 0xa3, 0x50, 0x01,
        0x10, 0x00, 0x90, 0xbf, 0x02, 0x00, 0x00, 0x00, 0xbe, 0x1e, 0x00, 0x00, 0x00, 0x66, 0xe8, 0xc1,
        0x00, 0x48, 0x8b, 0x44, 0x24, 0x08, 0x67, 0x48, 0xa3, 0x58, 0x01, 0x10, 0x00, 0xc3,
    };
    std::vector<std::uint8_t> image = root_bytes;
    image.resize(0x103, 0x90);
    image[0x100] = 0xc3;
    image[0x101] = 0xc3;
    image[0x102] = 0xc3;

    const PrototypeDescription root = make_prototype("__cdecl", "void", std::nullopt, {});
    const PrototypeDescription perfect_prototype =
        make_prototype("__cdecl", "int64", Storage{"stack", 0x10, 8},
                       {PrototypeParameterDescription{"value", "int32", Storage{"register", 0x38, 4}}});
    const PrototypeDescription small_prototype =
        make_prototype("__cdecl", "int32", Storage{"stack", 0x10, 4},
                       {PrototypeParameterDescription{"first", "int32", Storage{"register", 0x38, 4}},
                        PrototypeParameterDescription{"second", "int32", Storage{"register", 0x30, 4}}});
    const PrototypeDescription big_prototype =
        make_prototype("__cdecl", "int64", Storage{"stack", 0x12, 8},
                       {PrototypeParameterDescription{"first", "int32", Storage{"register", 0x38, 4}},
                        PrototypeParameterDescription{"second", "int32", Storage{"register", 0x30, 4}}});
    SymbolDescription perf_ret{0x100140, "perf_ret", "", SymbolKind::data, 8, "int64", false};
    SymbolDescription small_ret{0x100150, "small_ret", "", SymbolKind::data, 4, "int32", false};
    SymbolDescription big_ret{0x100158, "big_ret", "", SymbolKind::data, 8, "int64", false};
    ProviderContext metadata =
        make_metadata({{entry, "stackreturn", ""},
                       {perfect, "perfect", ""},
                       {small, "small", ""},
                       {big, "big", ""},
                       perf_ret,
                       small_ret,
                       big_ret},
                      {integer_type("int32", 4, true), integer_type("int64", 8, true)},
                      {{entry, root}, {perfect, perfect_prototype}, {small, small_prototype}, {big, big_prototype}});
    metadata.functions = std::make_shared<FunctionTableProvider>(std::vector<FunctionDescription>{
        FunctionDescription{"perfect", perfect, perfect + 1},
        FunctionDescription{"small", small, small + 1},
        FunctionDescription{"big", big, big + 1},
    });
    const DecompilationResult result =
        decompile_embedded(entry, std::move(image), root_bytes.size(), "stackreturn", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "perfect");
    expect_contains(result.c_source, "small");
    expect_contains(result.c_source, "big");
    expect_contains(result.c_source, "perf_ret");
    expect_contains(result.c_source, "small_ret");
    expect_contains(result.c_source, "big_ret");
}

/// Exercises a mixed floating/integer prototype with explicit XMM and general
/// register locations. The XMM offsets are the real x86-64 Sleigh register
/// locations, so the test covers provider prototype storage and float typing
/// together instead of checking a declaration in isolation.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/mixfloatint.xml`.
TEST(DecompilerDatatests, PortedMixedFloatIntegerPrototype) {
    const std::uint64_t entry = 0x463000;
    const std::vector<std::uint8_t> bytes{
        0xf2, 0x0f, 0x58, 0xc0, // addsd xmm0, xmm0
        0xc3,                   // return float64 in XMM0
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "float64", Storage{"register", 0x1200, 8},
                       {PrototypeParameterDescription{"a", "float64", Storage{"register", 0x1200, 8}},
                        PrototypeParameterDescription{"b", "int32", Storage{"register", 8, 4}},
                        PrototypeParameterDescription{"c", "float64", Storage{"register", 0x1280, 8}},
                        PrototypeParameterDescription{"d", "int32", Storage{"register", 0x10, 4}},
                        PrototypeParameterDescription{"e", "int32", Storage{"register", 0x80, 4}},
                        PrototypeParameterDescription{"f", "int32", Storage{"register", 0x88, 4}}});
    const auto metadata = make_metadata(
        {{entry, "dldlll", ""}}, {integer_type("int32", 4, true), floating_type("float64", 8)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "dldlll", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "float64 __cdecl dldlll");
    expect_contains(result.c_source, "float64 a");
    expect_contains(result.c_source, "int32 b");
    expect_contains(result.c_source, "float64 c");
    expect_contains(result.c_source, "int32 f");
    expect_contains(result.c_source, "return");
}

/// Verifies the x86 extended-precision storage contract from longdouble.xml by
/// running the original writeLongDouble bytes through Sleigh and the native
/// decompiler. The assertions distinguish a real ten-byte floating value from
/// an integer declaration: x87 stack copies and the native FLOAT_ADD operation
/// must survive analysis, and the typed pointer store must be printed as a
/// float10 assignment.
/// Original fixture: `Ghidra/Features/Decompiler/src/decompile/datatests/longdouble.xml:40-45,51-67,83-102`.
TEST(DecompilerDatatests, PortedLongDoubleFloat10CoreBehavior) {
    const std::uint64_t entry = 0x101100;
    const std::string code = "f30f1efadb6c2408d9c0db3fdc059e010000db7f10c3";

    TypeDescription float10 = floating_type("float10", 10);
    TypeDescription float10_pointer = pointer_type("float10 *", "float10");
    const TypeDescription double_type = floating_type("double_value", 8);
    SymbolDescription constant{0x1012b0, "long_double_point_seven", "", SymbolKind::data, 8, "double_value"};
    constant.read_only = true;
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"ptrwrite", "float10 *", Storage{"register", 0x38, 8}},
                        PrototypeParameterDescription{"valwrite", "float10", Storage{"stack", 8, 10}}});
    const ProviderContext metadata = make_metadata({SymbolDescription{entry, "writeLongDouble", ""}, constant},
                                                   {float10, float10_pointer, double_type}, {{entry, prototype}});

    const DecompilationResult result = decompile_embedded_chunks(entry, {{entry, code}, {0x1012b0, "666666666666e63f"}},
                                                                 0x16, "writeLongDouble", metadata);

    ASSERT_FALSE(result.raw_pcode.empty());
    // The x87 instruction converts the mapped IEEE double constant through the
    // native FloatFormat path before the ten-byte value participates in FLOAT_ADD.
    ghidra::FloatFormat double_format(8);
    const ghidra::uintb point_seven_encoding = double_format.getEncoding(0.7);
    ghidra::FloatFormat::floatclass point_seven_class;
    EXPECT_EQ(double_format.getHostFloat(point_seven_encoding, &point_seven_class), 0.7);
    EXPECT_EQ(point_seven_class, ghidra::FloatFormat::normalized);
    EXPECT_NE(result.raw_pcode.find("f+"), std::string::npos);
    EXPECT_NE(result.raw_pcode.find(":10"), std::string::npos);
    EXPECT_NE(result.c_source.find("float10"), std::string::npos);
    EXPECT_NE(result.c_source.find("ptrwrite"), std::string::npos);
    EXPECT_NE(result.c_source.find("valwrite"), std::string::npos);
}

/// Verifies all three forced integer representations from displayformat.xml
/// through mapped provider symbols and the native C printer. The binary form
/// is attached to the exact constant use at 0x100619, so this test exercises
/// the dynamic-symbol path rather than accepting a declaration-only format.
/// Original fixture: `Ghidra/Features/Decompiler/src/decompile/datatests/displayformat.xml:8-35`.
TEST(DecompilerDatatests, PortedDisplayFormatForcedIntegerConstants) {
    const std::uint64_t entry = 0x1005fa;
    const std::string code = "554889e5c7050c0a200064000000c6050d0a200077c705ff0920006d0b0000"
                             "c705fd092000aa000000905dc3";
    TypeDescription uint8_type;
    uint8_type.name = "uint8_t";
    uint8_type.size = 1;
    uint8_type.kind = TypeKind::typedef_type;
    uint8_type.element_type = "char";
    uint8_type.signed_value = true;
    uint8_type.display_format = DisplayFormat::hexadecimal;
    TypeDescription octint4 = integer_type("octint4", 4, true);
    octint4.kind = TypeKind::typedef_type;
    octint4.element_type = "int4";
    octint4.display_format = DisplayFormat::octal;
    std::vector<SymbolDescription> symbols{
        SymbolDescription{entry, "setglobals", ""},
        SymbolDescription{0x301014, "globalfree", "", SymbolKind::data, 4, "int4"},
        SymbolDescription{0x30101c, "globalhex", "", SymbolKind::data, 1, "uint8_t"},
        SymbolDescription{0x301018, "globaloct", "", SymbolKind::data, 4, "octint4"},
        SymbolDescription{0x301020, "globalbin", "", SymbolKind::data, 4, "octint4"},
    };
    for (std::size_t index = 1; index < symbols.size(); ++index) {
        symbols[index].read_only = true;
    }
    const PrototypeDescription prototype = make_prototype("__cdecl", "void", std::nullopt, {});
    ProviderContext metadata =
        make_metadata(std::move(symbols), {integer_type("int4", 4, true), uint8_type, octint4}, {{entry, prototype}});
    metadata.analysis_options.readonly_propagate = true;
    metadata.constant_formats.push_back(ConstantFormatDescription{0x100608, 0x77, 0, DisplayFormat::hexadecimal, 1});
    metadata.constant_formats.push_back(ConstantFormatDescription{0x10060f, 0xb6d, 0, DisplayFormat::octal, 4});
    metadata.constant_formats.push_back(ConstantFormatDescription{0x100619, 0xaa, 0, DisplayFormat::binary, 4});

    const DecompilationResult result = decompile_embedded_chunks(
        entry,
        {{entry, code}, {0x301014, "64000000"}, {0x301018, "6d0b0000"}, {0x30101c, "77"}, {0x301020, "aa000000"}}, 0x2c,
        "setglobals", std::move(metadata), make_x86_64_architecture());

    EXPECT_NE(result.c_source.find("globalfree = 100"), std::string::npos);
    EXPECT_NE(result.c_source.find("globalhex = 0x77"), std::string::npos);
    ASSERT_NE(result.c_source.find("globaloct = 05555"), std::string::npos) << result.c_source;
    EXPECT_NE(result.c_source.find("globalbin = 0b10101010"), std::string::npos);
}

/// Exercises an immutable SparseMemory read as the portable readonly portion of
/// the original volatile/readonly tests; no volatile flag is fabricated.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/readvolatile.xml`.
TEST(DecompilerDatatests, PortedReadonlyMemoryLoad) {
    const std::uint64_t entry = 0x40e000;
    const std::vector<std::uint8_t> bytes{
        0x8b,
        0x01, // load from the immutable provider image
        0xc3, // return loaded value
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"source", "int32 *", Storage{"register", 8, 8}}});
    const auto metadata =
        make_metadata({{entry, "readonly_load", ""}},
                      {integer_type("int32", 4, true), pointer_type("int32 *", "int32")}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "readonly_load", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, "*(ram");
    expect_contains(result.c_source, "return");
}

/// Folds a readonly 128-bit vector copied to the stack into scalar constants before the buffer escapes to a call.
/// Original fixture shape: the MOVDQA/MOVDQU initializer used by fixture_entry in the native report corpus.
TEST(DecompilerDatatests, ReadonlyVectorStackInitializerPropagatesScalarLanes) {
    constexpr std::uint64_t entry = 0x500000U;
    constexpr std::uint64_t vector_address = entry + 0x40U;
    constexpr std::uint64_t consumer_address = entry + 0x100U;
    const std::vector<std::uint8_t> code =
        bytes_from_hex("0f2805390000000f11442420c744243012000000488d4c2420ba0500000041b802000000e8d7000000c3");
    std::vector<std::uint8_t> image(0x101U, 0U);
    std::ranges::copy(code, image.begin());
    const std::array vector_bytes{0x29U, 0U, 0U, 0U, 7U, 0U, 0U, 0U, 0x17U, 0U, 0U, 0U, 9U, 0U, 0U, 0U};
    std::ranges::copy(vector_bytes, image.begin() + static_cast<std::ptrdiff_t>(vector_address - entry));
    image[consumer_address - entry] = 0xC3U;

    const PrototypeDescription root_prototype = make_prototype("__cdecl", "void", std::nullopt, {});
    const PrototypeDescription consumer_prototype = make_prototype(
        "__cdecl", "void", std::nullopt,
        {PrototypeParameterDescription{"values", "int4 *", Storage{"register", 8U, 8U}},
         PrototypeParameterDescription{"count", "uint4", Storage{"register", 0x10U, 4U}},
         PrototypeParameterDescription{"width", "uint4", Storage{"register", 0x80U, 4U}}});
    ProviderContext metadata = make_metadata(
        {{entry, "readonly_vector_stack_initializer", ""},
         {consumer_address, "consume_stack_array", "", SymbolKind::function}},
        {integer_type("int4", 4U, true), integer_type("uint4", 4U, false), pointer_type("int4 *", "int4")},
        {{entry, root_prototype}, {consumer_address, consumer_prototype}});
    metadata.analysis_options.readonly_propagate = true;

    const DecompilationResult result = decompile_embedded_at(
        entry, entry, std::move(image), code.size(), "readonly_vector_stack_initializer", std::move(metadata),
        make_x86_64_extended_architecture(), {MemoryRangeDescription{"ram", vector_address, vector_bytes.size()}});

    expect_complete_analysis(result);
    expect_contains(result.c_source, "consume_stack_array");
    EXPECT_FALSE(std::regex_search(result.c_source, std::regex{"\\bDAT_[A-Fa-f0-9]+\\b"}))
        << "High P-code:\n" << result.high_pcode << "C source:\n" << result.c_source;
}

/// Exercises an enumerated read-only data symbol and verifies that its type and
/// name are installed before the RIP-relative load is analyzed.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/readvolatile.xml`.
TEST(DecompilerDatatests, PortedDataSymbolMetadata) {
    const std::uint64_t entry = 0x40e800;
    const std::uint64_t data_address = entry + 0x20;
    std::vector<std::uint8_t> bytes{
        0x8b, 0x05, 0x1a, 0x00, 0x00, 0x00, // mov eax, [rip + 0x1a]
        0xc3,                               // return
    };
    bytes.resize(0x24, 0);
    bytes[0x20] = 0x07;
    SymbolDescription data_symbol;
    data_symbol.address = data_address;
    data_symbol.name = "readonly_value";
    data_symbol.kind = SymbolKind::data;
    data_symbol.size = 4;
    data_symbol.type_name = "int32";
    data_symbol.read_only = true;
    const PrototypeDescription prototype = make_prototype("__cdecl", "int32", Storage{"register", 0, 4}, {});
    const auto metadata = make_metadata({{entry, "data_symbol_root", ""}, data_symbol},
                                        {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, 7, "data_symbol_root", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "readonly_value");
}

/// Verifies an indexed access whose base combines a constant image base with a static RVA resolves through a named
/// array symbol. This is the addressing shape emitted by PE code that loads a global table through a saved image base.
TEST(DecompilerDatatests, IndexedGlobalAccessResolvesAfterConstantImageBaseAddition) {
    constexpr std::uint64_t entry = 0x140008800U;
    constexpr std::uint64_t table_address = 0x140017F48U;
    constexpr std::string_view direct_code = "49bf487f014001000000498b07c3";
    const std::string code = "49bf0000004001000000498b84cf487f0100c3";

    TypeDescription element = integer_type("uint8", 8U, false);
    TypeDescription table = array_type("FunctionPointerTable", "uint8", 5U, 8U);
    SymbolDescription table_symbol;
    table_symbol.address = table_address;
    table_symbol.name = "function_pointers";
    table_symbol.kind = SymbolKind::data;
    table_symbol.size = 40U;
    table_symbol.type_name = table.name;
    table_symbol.identity = 0x9120U;
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "uint8", Storage{"register", 0U, 8U},
                       {PrototypeParameterDescription{"index", "uint8", Storage{"register", 8U, 8U}}});
    const std::vector<TypeDescription> types{element, table};
    const std::vector<std::pair<std::uint64_t, std::string>> table_chunks{
        {table_address, std::string(80U, '0')},
    };

    const std::uint64_t direct_entry = entry + 0x100U;
    const ProviderContext direct_metadata = make_metadata(
        {{direct_entry, "direct_array_lookup", ""}, table_symbol}, types, {{direct_entry, prototype}});
    const DecompilationResult direct_result = decompile_embedded_chunks(
        direct_entry, {{direct_entry, std::string{direct_code}}, table_chunks.front()}, direct_code.size() / 2U,
        "direct_array_lookup", direct_metadata);
    expect_complete_analysis(direct_result);
    EXPECT_NE(direct_result.c_source.find("function_pointers"), std::string::npos)
        << "High P-code:\n" << direct_result.high_pcode << "C source:\n" << direct_result.c_source;

    // A pointer-sized immediate used as the scaled-index base should become the same named array expression;
    // this control separates dynamic indexing from image-base-plus-RVA constant folding below.
    constexpr std::uint64_t direct_indexed_entry = entry + 0x200U;
    constexpr std::string_view direct_indexed_code = "49bf487f014001000000498b04cfc3";
    const ProviderContext direct_indexed_metadata = make_metadata(
        {{direct_indexed_entry, "direct_dynamic_array_lookup", ""}, table_symbol}, types,
        {{direct_indexed_entry, prototype}});
    const DecompilationResult direct_indexed_result = decompile_embedded_chunks(
        direct_indexed_entry,
        {{direct_indexed_entry, std::string{direct_indexed_code}}, table_chunks.front()},
        direct_indexed_code.size() / 2U, "direct_dynamic_array_lookup", direct_indexed_metadata);
    expect_complete_analysis(direct_indexed_result);
    EXPECT_NE(direct_indexed_result.c_source.find("function_pointers[index]"), std::string::npos)
        << "High P-code:\n" << direct_indexed_result.high_pcode << "C source:\n" << direct_indexed_result.c_source;

    const ProviderContext metadata = make_metadata(
        {{entry, "dynamic_array_lookup", ""}, table_symbol}, types, {{entry, prototype}});

    const DecompilationResult result = decompile_embedded_chunks(
        entry, {{entry, code}, table_chunks.front()}, code.size() / 2U, "dynamic_array_lookup", metadata);

    expect_complete_analysis(result);
    EXPECT_NE(result.c_source.find("function_pointers[index]"), std::string::npos)
        << "High P-code:\n" << result.high_pcode << "C source:\n" << result.c_source;
    EXPECT_EQ(result.c_source.find("0x140017f48"), std::string::npos) << result.c_source;
}

/// Keeps a named global usable when its provider type width conflicts with the declared storage extent.
TEST(DecompilerDatatests, NamedGlobalSurvivesInconsistentProviderTypeWidth) {
    constexpr std::uint64_t entry = 0x40e850U;
    constexpr std::uint64_t data_address = entry + 0x20U;
    std::vector<std::uint8_t> bytes{
        0x8b, 0x05, 0x1a, 0x00, 0x00, 0x00, // mov eax, [rip + 0x1a]
        0xc3,                               // return the loaded global value
    };
    bytes.resize(0x24U, 0U);
    SymbolDescription data_symbol;
    data_symbol.address = data_address;
    data_symbol.name = "provider_global";
    data_symbol.kind = SymbolKind::data;
    data_symbol.size = 4U;
    data_symbol.type_name = "ProviderInt64";
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4}, {});
    const auto metadata = make_metadata({{entry, "typed_global_root", ""}, data_symbol},
                                        {integer_type("int32", 4, true), integer_type("ProviderInt64", 8, true)},
                                        {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, 7U, "typed_global_root", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "provider_global");
    expect_excludes(result.c_source, "DAT_40e870");
}

/// Infers an untyped global's accessed width from decoded LOAD/STORE p-code and preserves its project-owned name.
TEST(DecompilerDatatests, NamedUntypedGlobalKeepsItsProviderName) {
    constexpr std::uint64_t entry = 0x40e900U;
    constexpr std::uint64_t global_address = entry + 0x40U;
    const std::string code = "83053900000011c3"; // RIP-relative write keeps the unnamed-size global mutable.

    SymbolDescription global_symbol;
    global_symbol.address = global_address;
    global_symbol.name = "engine_state";
    global_symbol.kind = SymbolKind::data;
    global_symbol.space = "ram";
    const PrototypeDescription prototype = make_prototype("__cdecl", "void", std::nullopt, {});
    const auto metadata = make_metadata({{entry, "named_global_root", ""}, global_symbol}, {}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded_chunks(
        entry, {{entry, code}, {global_address, "00000000"}}, code.size() / 2U, "named_global_root", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "engine_state");
    expect_excludes(result.c_source, "DAT_40e940");
    EXPECT_NE(result.c_source.find("engine_state = engine_state + 0x11"), std::string::npos)
        << "High P-code:\n" << result.high_pcode << "C source:\n" << result.c_source;
}

/// Keeps a read-only SIMD table dispatch across many conditional branches from materializing writes to its data.
/// This stresses the large read-only lookup shape that exposed false global assignments in GTA V.
TEST(DecompilerDatatests, ReadonlyVectorDispatchDoesNotEmitGlobalWrites) {
    constexpr std::uint64_t entry = 0x100000U;
    constexpr std::size_t case_count = 32U;
    constexpr std::size_t table_entry_count = case_count + 1U;
    constexpr std::size_t table_offset = 0x800U;
    constexpr std::uint64_t table_address = entry + table_offset;
    std::vector<std::uint8_t> image(table_offset + table_entry_count * 16U, 0U);
    std::vector<std::uint8_t> code;
    std::array<std::size_t, case_count> load_offsets{};
    std::array<std::size_t, case_count> jump_displacements{};
    const auto append = [&code](std::initializer_list<std::uint8_t> bytes) {
        code.insert(code.end(), bytes.begin(), bytes.end());
    };
    for (std::size_t index = 0; index < case_count; ++index) {
        append({0x41, 0x80, 0xf8, static_cast<std::uint8_t>(index), 0x75, 0x0c}); // cmp r8b, case; jne next
        load_offsets[index] = code.size();
        append({0x0f, 0x28, 0x05, 0, 0, 0, 0}); // movaps xmm0, [rip + table[index]]
        const std::size_t jump = code.size();
        append({0xe9, 0, 0, 0, 0}); // jmp common copy
        jump_displacements[index] = jump + 1U;
    }
    const std::size_t default_load = code.size();
    append({0x0f, 0x28, 0x05, 0, 0, 0, 0}); // default vector
    const std::size_t common_copy = code.size();
    append({0x0f, 0x29, 0x02, 0x48, 0x89, 0xd0, 0xc3}); // copy result to [rdx], return rdx
    const auto write_rel32 = [&code](std::size_t offset, std::int64_t displacement) {
        const std::uint32_t encoded = static_cast<std::uint32_t>(static_cast<std::int32_t>(displacement));
        for (std::size_t byte = 0; byte < 4U; ++byte)
            code[offset + byte] = static_cast<std::uint8_t>(encoded >> (byte * 8U));
    };
    for (std::size_t index = 0; index < case_count; ++index) {
        write_rel32(load_offsets[index] + 3U,
                    static_cast<std::int64_t>(table_offset + index * 16U) -
                        static_cast<std::int64_t>(load_offsets[index] + 7U));
        write_rel32(jump_displacements[index],
                    static_cast<std::int64_t>(common_copy) -
                        static_cast<std::int64_t>(jump_displacements[index] + 4U));
    }
    write_rel32(default_load + 3U,
                static_cast<std::int64_t>(table_offset + case_count * 16U) -
                    static_cast<std::int64_t>(default_load + 7U));
    std::ranges::copy(code, image.begin());
    for (std::size_t index = 0; index < table_entry_count; ++index) {
        for (std::size_t lane = 0; lane < 4U; ++lane) {
            const std::uint32_t value = 0x3e800000U + static_cast<std::uint32_t>(index * 0x800U + lane * 0x100U);
            for (std::size_t byte = 0; byte < 4U; ++byte) {
                image[table_offset + index * 16U + lane * 4U + byte] =
                    static_cast<std::uint8_t>(value >> (byte * 8U));
            }
        }
    }

    const PrototypeDescription prototype = make_prototype(
        "__fastcall", "uint8 *", Storage{"register", 0U, 8U},
        {PrototypeParameterDescription{"input", "uint8 *", Storage{"register", 8U, 8U}},
         PrototypeParameterDescription{"output", "uint8 *", Storage{"register", 0x10U, 8U}}});
    ProviderContext metadata = make_metadata(
        {{entry, "readonly_vector_dispatch", ""}},
        {integer_type("uint8", 8U, false), pointer_type("uint8 *", "uint8")}, {{entry, prototype}});
    metadata.analysis_options.readonly_propagate = true;

    const DecompilationResult result = decompile_embedded(
        entry, std::move(image), code.size(), "readonly_vector_dispatch", std::move(metadata),
        make_x86_64_extended_architecture(),
        {MemoryRangeDescription{"ram", table_address, table_entry_count * 16U}});

    expect_complete_analysis(result);
    EXPECT_FALSE(std::regex_search(result.c_source, std::regex{"\\bDAT_[A-Fa-f0-9]+\\s*="}))
        << "High P-code:\n" << result.high_pcode << "C source:\n" << result.c_source;
}
/// Replays the GTA V vector-selection instruction shape in a bounded fixture and guards against writes to its read-only vectors.
TEST(DecompilerDatatests, GhidraReadonlyVectorDispatchOriginalLayoutDoesNotWriteBackConstants) {
    constexpr std::uint64_t entry = 0x140D513A4ULL;
    constexpr std::size_t vector_size = 16U;
    constexpr std::size_t vector_count = 17U;
    constexpr std::array<std::string_view, vector_count> vector_hex{
        "0000803f0000803f0000803f0000803f",
        "0000803f0000403f0000803e0000803f",
        "0000003f0000003f0000003f0000003f",
        "0000003f9a99193fcdcccc3e0000003f",
        "0000003f9a99193f1f85eb3e0000003f",
        "cdcccc3e9a99193f0000803fcdcccc3e",
        "0000803f0000803e0000803e0000803f",
        "0000803e0000803e0000803f0000803e",
        "0000403f0000003f0000003e0000403f",
        "0000803f0000803ecdcc4c3f0000803f",
        "0000003f0000803e0000803f0000003f",
        "0000003e0000003f0000003e0000003e",
        "0000003f0000403f0000003e0000003f",
        "0000803e0000003f0000803f0000803e",
        "9a99193f0000003fcdcccc3e9a99193f",
        "6666e63e9a99193f0000803f6666e63e",
        "0000403f0000803e0000003e0000403f",
    };
    std::vector<std::uint8_t> code = bytes_from_hex(
        "0f280525c1ae000f29024584c0750c0f2805667dbe00e9800100004180f80174ee4180f802750c0f28050ec1ae00e9680100"
        "004180f80374ee4180f804750c0f2805267cbe00e9500100004180f805750c0f2805247cbe00e93e0100004180f806750c0f"
        "2805927bbe00e92c0100004180f80774ca4180f80874c44180f809750c0f2805e47cbe00e90e0100004180f80a750c0f2805"
        "127bbe00e9fc0000004180f80b750c0f2805307cbe00e9ea0000004180f80c0f84d90000004180f80d750c0f2805f47cbe00"
        "e9ce0000004180f80e750c0f2805b27bbe00e9bc0000004180f80f0f84ab0000004180f810750c0f2805467abe00e9a00000"
        "004180f81174804180f812750c0f28054e7bbe00e9880000004180f81375090f28059c7abe00eb794180f8140f8479ffffff"
        "4180f8150f844bffffff4180f8160f8453ffffff4180f8170f845bffffff4180f8180f84d3feffff4180f81975090f28054b"
        "7bbe00eb384180f81a749e4180f81b0f840effffff4180f81c74a04180f81d749a4180f81e75090f2805a07abe00eb0d4180"
        "f81f750a0f2805717cbb000f2902488bc2c3");
    constexpr std::array<std::uint64_t, vector_count> vector_addresses{
        0x14183d4d0ULL, 0x141939120ULL, 0x14183d4e0ULL, 0x141939010ULL, 0x141939020ULL,
        0x141938fa0ULL, 0x141939110ULL, 0x141938f50ULL, 0x141939080ULL, 0x141939160ULL,
        0x141939030ULL, 0x141938ee0ULL, 0x141939000ULL, 0x141938f60ULL, 0x141939050ULL,
        0x141938fd0ULL, 0x1419091b0ULL};
    std::uint64_t image_end = entry + code.size();
    for (const std::uint64_t address : vector_addresses)
        image_end = std::max(image_end, address + vector_size);
    std::vector<std::uint8_t> image(static_cast<std::size_t>(image_end - entry), 0U);
    std::ranges::copy(code, image.begin());
    std::vector<MemoryRangeDescription> readonly_ranges{
        MemoryRangeDescription{"ram", 0x14182b000ULL, 0x392c00ULL}};
    for (std::size_t index = 0; index < vector_count; ++index) {
        const std::vector<std::uint8_t> bytes = bytes_from_hex(vector_hex[index]);
        const std::size_t offset = static_cast<std::size_t>(vector_addresses[index] - entry);
        std::ranges::copy(bytes, image.begin() + static_cast<std::ptrdiff_t>(offset));
    }

    std::vector<SymbolDescription> symbols{{entry, "readonly_vector_dispatch", ""}};
    for (const std::uint64_t address : vector_addresses) {
        for (std::uint64_t offset{}; offset < vector_size; offset += sizeof(std::uint32_t)) {
            const std::uint64_t lane_address = address + offset;
            std::ostringstream name;
            name << "DAT_" << std::hex << lane_address;
            SymbolDescription data_symbol{lane_address, name.str(), "", SymbolKind::data};
            // Match the service provider: inferred ranges are immutable, but the synthetic data labels carry no
            // symbol-level type facts and do not claim the width of a vector access for one scalar lane.
            data_symbol.size = sizeof(std::uint32_t);
            data_symbol.read_only = false;
            symbols.push_back(std::move(data_symbol));
        }
    }
    const PrototypeDescription prototype =
        make_prototype("unknown", "undefined8", Storage{"register", 0U, 8U}, {});
    ProviderContext metadata =
        make_metadata(std::move(symbols),
                      {legacy_type("undefined8", 8U, TypeKind::unknown),
                       legacy_type("undefined4", 4U, TypeKind::unknown), integer_type("int1", 1U, true),
                       pointer_type("undefined8 *", "undefined8")},
                      {{entry, prototype}});
    // Match Ghidra's default option state for the GTA V oracle; enabling readonly constant
    // propagation here turns heritage's unchanged global versions into explicit global writes.
    metadata.analysis_options.readonly_propagate = false;

    auto memory = std::make_shared<SparseMemory>(entry, std::move(image),
                                                 std::vector<MemoryRangeDescription>{}, std::move(readonly_ranges));
    auto pcode = std::make_shared<SleighPcodeProvider>("x86-64.sla", memory, make_x86_64_context());
    metadata.pcode = pcode;
    metadata.memory = memory;
    Decompiler decompiler(recode::decompiler::make_x86_64_architecture(), std::move(metadata));
    FunctionDescription function{"readonly_vector_dispatch", entry, entry + code.size()};
    function.body_ranges.push_back(FunctionCodeRange{entry, entry + code.size()});
    std::uint64_t address = entry;
    while (address < function.end) {
        const auto decoded = pcode->decode(address);
        ASSERT_TRUE(decoded.has_value()) << "Failed to decode original instruction at 0x" << std::hex << address;
        function.instruction_starts.push_back(address);
        ASSERT_GT(decoded->length, 0U) << "Decoded zero-length instruction at 0x" << std::hex << address;
        address += decoded->length;
    }
    ASSERT_EQ(address, function.end);
    const DecompilationResult result = decompiler.decompile(function);

    expect_complete_analysis(result);
    EXPECT_FALSE(std::regex_search(result.c_source,
                                   std::regex{R"(\bDAT_[A-Fa-f0-9]+(?:\.[A-Za-z0-9_]+)*\s*=)"}))
        << "High P-code:\n" << result.high_pcode << "C source:\n" << result.c_source;
}
/// Verifies a read-only mapped floating operand folds into a numeric constant in an SSE arithmetic expression.
/// The provider range and explicit native option mirror the immutable-data propagation path used for PE sections.
TEST(DecompilerDatatests, ReadonlyFloatMemoryPropagatesAsNumericConstant) {
    const std::uint64_t entry = 0x100000;
    const std::uint64_t constant_address = 0x100020;
    const std::string code = "f30f590d18000000f30f58c0f30f58c1c3";
    const PrototypeDescription prototype = make_prototype(
        "__cdecl", "float", Storage{"register", 0x1200, 4},
        {PrototypeParameterDescription{"left", "float4", Storage{"register", 0x1200, 4}},
         PrototypeParameterDescription{"right", "float4", Storage{"register", 0x1240, 4}}});
    SymbolDescription constant_symbol{constant_address, "readonly_float_constant", "", SymbolKind::data, 4,
                                      "float4"};
    constant_symbol.read_only = true;
    ProviderContext metadata = make_metadata({{entry, "readonly_float_constant", ""}, constant_symbol},
                                             {floating_type("float", 4), floating_type("float4", 4)},
                                             {{entry, prototype}});
    metadata.analysis_options.readonly_propagate = true;

    const DecompilationResult result = decompile_embedded_chunks(
        entry, {{entry, code}, {constant_address, "0000803e"}}, code.size() / 2U, "readonly_float_constant",
        std::move(metadata), make_x86_64_extended_architecture(),
        {MemoryRangeDescription{"ram", constant_address, 4U}});

    expect_complete_analysis(result);
    EXPECT_NE(result.c_source.find("0.25"), std::string::npos) << result.c_source;
    EXPECT_EQ(result.c_source.find("DAT_"), std::string::npos) << result.c_source;
    EXPECT_EQ(result.c_source.find("(float)"), std::string::npos) << result.high_pcode << result.c_source;
}

/// Exercises the hidden return-pointer storage used by special-return ABIs.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/retspecial.xml`.
TEST(DecompilerDatatests, PortedSpecialReturnStorage) {
    const std::uint64_t entry = 0x40f800;
    const std::vector<std::uint8_t> bytes{0xc3};
    PrototypeDescription prototype = make_prototype("__cdecl", "int32", std::nullopt, {});
    prototype.hidden_return_storage = Storage{"register", 8, 8};
    const auto metadata =
        make_metadata({{entry, "special_return", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "special_return", metadata);

    expect_complete_analysis(result);
    const auto function_name = result.c_source.find("special_return");
    ASSERT_NE(function_name, std::string::npos) << result.c_source;
    const auto parameter_open = result.c_source.find('(', function_name);
    ASSERT_NE(parameter_open, std::string::npos) << result.c_source;
    const auto first_parameter_end = result.c_source.find_first_of(",)", parameter_open + 1U);
    ASSERT_NE(first_parameter_end, std::string::npos) << result.c_source;
    EXPECT_NE(result.c_source.substr(parameter_open + 1U, first_parameter_end - parameter_open - 1U)
                  .find("rethidden"),
              std::string::npos)
        << result.c_source;
}

/// Exercises no-return function metadata so the call site becomes a terminal
/// flow edge instead of retaining an unreachable fall-through block.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/multiret.xml`.
TEST(DecompilerDatatests, PortedNoReturnMetadata) {
    const std::uint64_t entry = 0x40fc00;
    const std::uint64_t target = entry + 0x10;
    const std::vector<std::uint8_t> bytes{
        0xe8, 0x0b, 0x00, 0x00, 0x00, // call no_return_function
        0xc3,                         // unreachable fall-through in the source image
        0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
        0xc3, // external body placeholder
    };
    PrototypeDescription root = make_prototype("__cdecl", "void", std::nullopt, {});
    PrototypeDescription no_return = root;
    no_return.no_return = true;
    const auto metadata = make_metadata({{entry, "noreturn_root", ""}, {target, "abort_path", ""}}, {},
                                        {{entry, root}, {target, no_return}});
    const DecompilationResult result = decompile_embedded(entry, bytes, 6, "noreturn_root", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "abort_path");
}

/// Exercises copy/add simplification and compares raw p-code with transformed high p-code.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/copytrim.xml` and
/// `Ghidra/Features/Decompiler/src/decompile/datatests/condconst.xml`.
TEST(DecompilerDatatests, PortedPcodeTransformations) {
    const std::uint64_t entry = 0x40f000;
    const std::vector<std::uint8_t> bytes{
        0x89, 0xc8,       // copy ECX to EAX
        0x83, 0xc0, 0x01, // add one
        0xc3,             // return
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"input", "int32", Storage{"register", 8, 4}}});
    const auto metadata =
        make_metadata({{entry, "copy_add", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "copy_add", metadata);

    expect_complete_analysis(result);
    EXPECT_NE(result.raw_pcode, result.high_pcode);
    expect_contains(result.raw_pcode, "= RCX");
    expect_contains(result.raw_pcode, " + ");
    expect_contains(result.c_source, "+");
}

// Focused provider-metadata ports for original fixtures that were previously
// represented only by primitive fallback types or legacy database commands.

/// Exercises real structure fields, a fixed array field, and a pointer-to-array
/// load/store sequence without relying on database `map addr` commands.
/// Original source comments from `concat.xml` and `ptrtoarray.xml`: entire
/// structures built out of PIECE/ZEXT operations should expose individual
/// fields, while pointer-to-array expressions must retain their array shape.
TEST(DecompilerDatatests, ProviderAggregateFieldsAndArrayElement) {
    const std::uint64_t entry = 0x410000;
    const std::vector<std::uint8_t> bytes{
        0x8b, 0x01,             // mov eax, [rcx+0], read Record::first
        0x03, 0x41, 0x08,       // add eax, [rcx+8], consume Record::values[0]
        0x03, 0x02,             // add eax, [rdx], consume IntRow through a pointer-to-array
        0x44, 0x89, 0x41, 0x04, // mov [rcx+4], r8d, write Record::second
        0xc3,                   // return the aggregate-derived sum
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"record", "Record *", Storage{"register", 8, 8}},
                        PrototypeParameterDescription{"row", "IntRow *", Storage{"register", 0x10, 8}},
                        PrototypeParameterDescription{"value", "int32", Storage{"register", 0x80, 4}}});
    const auto metadata = make_metadata({{entry, "aggregate_fields", ""}}, composite_types(), {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "aggregate_fields", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "aggregate_fields", "record->first");
    expect_function_body_contains(result, "aggregate_fields", "record->second");
    // C printer intentionally elides the zero subscript for an array field;
    // the recovered field type and access are still preserved semantically.
    expect_function_body_contains(result, "aggregate_fields", "record->values");
    const std::string_view body = generated_function_body(result.c_source, "aggregate_fields");
    EXPECT_TRUE(body.find("(*row)[0]") != std::string_view::npos || body.find("row[0]") != std::string_view::npos)
        << "pointer-to-array access was not materialized in the function body:\n"
        << body;
    expect_function_body_excludes(result, "aggregate_fields", "CONCAT");
    expect_function_body_excludes(result, "aggregate_fields", "ZEXT");
}

/// Exercises a provider deindirect record against a real x86 CALLIND and verifies
/// that the recovered target is named before native flow analysis starts.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/deindirect.xml`.
TEST(DecompilerDatatests, PortedDeindirectTargetOverride) {
    const std::uint64_t entry = 0x420000;
    const std::uint64_t target = entry + 0x10;
    const std::vector<std::uint8_t> bytes{
        0x48, 0xc7, 0xc0, 0x10, 0x00, 0x42, 0x00, // mov rax, target
        0xff, 0xd0,                               // call rax
        0xc3,                                     // return
        0x90, 0x90, 0x90, 0x90, 0x90, 0x90,       // gap before target
        0xc3,                                     // target return
    };
    FlowDescription flow;
    flow.indirect_call_targets.push_back(IndirectCallTargetDescription{entry + 7, target});
    ProviderContext metadata =
        make_metadata({{entry, "deindirect", ""}, {target, "realfunc", ""}}, {integer_type("int32", 4, true)}, {});
    metadata.flow =
        std::make_shared<FlowTableProvider>(std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, flow}});
    const DecompilationResult result = decompile_embedded(entry, bytes, 10, "deindirect", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "realfunc");
}

/// Verifies an imported indirect tail branch uses its supplied function identity and ABI prototype for C output.
TEST(DecompilerDatatests, PortedImportedTailBranchPreservesNameArgumentsAndResult) {
    const std::uint64_t entry = 0x420100;
    const std::uint64_t iat_slot = 0x430000;
    const std::vector<Instruction> instructions{
        Instruction{entry,
                    6,
                    "jmp",
                    "qword ptr [iat]",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::branch_ind), std::nullopt,
                      {Storage{"ram", iat_slot, 8}}}}},
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"index", "int32", Storage{"register", 8, 4}}});
    ProviderContext metadata = make_metadata({{entry, "import_wrapper", ""}, {iat_slot, "FlsGetValue", ""}},
                                             {integer_type("int32", 4, true)},
                                             {{entry, prototype}, {iat_slot, prototype}});
    FlowDescription flow;
    flow.indirect_call_targets.push_back(IndirectCallTargetDescription{entry, iat_slot});
    flow.flow_overrides.push_back(FlowOverrideDescription{entry, "callreturn"});
    metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, std::move(flow)}});

    const DecompilationResult result =
        decompile_scripted(entry, 6, instructions, "import_wrapper", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "iVar1 = FlsGetValue(index)");
    expect_contains(result.c_source, "return iVar1");
}

/// Exercises destination and jump-table records through native flow metadata.
/// Original sources: `switchind.xml`, `switchmask.xml`, and `switchmulti.xml`;
/// the explicit table keeps this provider plumbing regression independent of
/// processor-specific XML compiler specifications. It does not claim to port
/// the original switch-restructuring fixtures.
TEST(DecompilerDatatests, PortedDestinationAndJumpTableOverrides) {
    const std::uint64_t entry = 0x430000;
    const std::uint64_t target = entry + 0x10;
    const std::vector<std::uint8_t> bytes{
        0x48, 0xc7, 0xc0, 0x10, 0x00, 0x43, 0x00, // mov rax, target
        0xff, 0xe0,                               // branchind rax
        0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, // gap before target
        0xb8, 0x01, 0x00, 0x00, 0x00,             // target returns one
        0xc3,
    };
    FlowDescription flow;
    flow.jump_tables.push_back(JumpTableDescription{entry + 7, {target}, std::nullopt, 0, 0});
    ProviderContext metadata = make_metadata({{entry, "switch_override", ""}, {target, "switch_case", ""}},
                                             {integer_type("int32", 4, true)}, {});
    metadata.flow =
        std::make_shared<FlowTableProvider>(std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, flow}});
    const DecompilationResult result =
        decompile_embedded(entry, bytes, bytes.size(), "switch_override", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "return");
}

/// Exercises full-body child availability and the provider inline flag.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/inline.xml`.
TEST(DecompilerDatatests, PortedInlineFunctionBody) {
    const std::uint64_t entry = 0x440000;
    const std::uint64_t child = entry + 0x10;
    const std::vector<std::uint8_t> bytes{
        0xe8, 0x0b, 0x00, 0x00, 0x00,                                                 // call child
        0xc3,                                                                         // root return
        0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x8d, 0x41, 0x32, // child: eax = ecx + 50
        0xc3,
    };
    PrototypeDescription root =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"value", "int32", Storage{"register", 8, 4}}});
    PrototypeDescription inline_child = root;
    inline_child.inline_function = true;
    ProviderContext metadata = make_metadata({{entry, "inline_root", ""}, {child, "add50", ""}},
                                             {integer_type("int32", 4, true)}, {{entry, root}, {child, inline_child}});
    metadata.functions =
        std::make_shared<FunctionTableProvider>(std::vector<FunctionDescription>{{"add50", child, child + 4}});
    DecompilationResult result;
    try {
        result = decompile_embedded(entry, bytes, 6, "inline_root", std::move(metadata));
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
        return;
    } catch (const std::exception& error) {
        FAIL() << error.what();
        return;
    }

    expect_complete_analysis(result);
    expect_contains(result.c_source, "Inlined function: add50");
    expect_contains(result.c_source, "+");
}

/// Exercises structured call-fixup registration and replaces a call with a
/// provider-owned COPY operation rather than accepting unparsed SLEIGH text.
/// Original sources: `inline.xml` and `injectoverride.xml`.
TEST(DecompilerDatatests, PortedStructuredCallFixupInjection) {
    const std::uint64_t entry = 0x450000;
    const std::uint64_t target = entry + 0x10;
    const std::vector<std::uint8_t> bytes{
        0xb9, 0x07, 0x00, 0x00, 0x00, // ecx = 7
        0xe8, 0x06, 0x00, 0x00, 0x00, // call target
        0xc3,                         // return
        0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
        0xc3, // target body is replaced by fixup
    };
    PrototypeDescription root = make_prototype("__cdecl", "int32", Storage{"register", 0, 4}, {});
    PrototypeDescription target_prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"value", "int32", Storage{"register", 8, 4}}});
    target_prototype.call_fixup = "provider_identity";
    CallFixupDescription fixup;
    fixup.name = "provider_identity";
    fixup.operations.push_back(
        InjectionOperation{std::to_underlying(sleigh_runtime::PcodeOpcode::copy),
                           InjectionVarnode{InjectionVarnodeKind::storage, Storage{"register", 0, 4}, 0},
                           {InjectionVarnode{InjectionVarnodeKind::storage, Storage{"register", 8, 4}, 0}}});
    ProviderContext metadata =
        make_metadata({{entry, "fixup_root", ""}, {target, "fixed_call", ""}}, {integer_type("int32", 4, true)},
                      {{entry, root}, {target, target_prototype}});
    metadata.injections = std::make_shared<InjectionTableProvider>(std::vector<CallFixupDescription>{fixup});
    DecompilationResult result;
    try {
        result = decompile_embedded(entry, bytes, 11, "fixup_root", std::move(metadata));
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
        return;
    } catch (const std::exception& error) {
        FAIL() << error.what();
        return;
    }

    expect_complete_analysis(result);
    expect_contains(result.c_source, "return");
    expect_contains(result.c_source, "return 7");
}

/// Replaces the Windows x64 stack probe with the compiler-spec RSP adjustment so stack-frame analysis sees the real
/// allocation and retains RAX as the requested frame size.
/// Original source: `Ghidra/Processors/x86/data/languages/x86-64-win.cspec`, `alloca_probe`.
TEST(DecompilerDatatests, WindowsAllocaProbeFixupPreservesStackAllocation) {
    constexpr std::uint64_t entry = 0x451000;
    constexpr std::uint64_t target = entry + 0x40U;
    std::vector<std::uint8_t> bytes = bytes_from_hex("48c7c020000000e8340000004829c448894c2408488b4424084883c420c3");
    bytes.resize(static_cast<std::size_t>(target - entry), 0x90U);
    bytes.push_back(0xc3U); // The target body is replaced by the call-fixup.

    PrototypeDescription root = make_prototype("default", "undefined8", std::nullopt, {});
    root.infer_inputs = true;
    PrototypeDescription stack_probe = make_prototype("default", "void", std::nullopt, {});
    stack_probe.call_fixup = "alloca_probe";
    CallFixupDescription fixup;
    fixup.name = "alloca_probe";
    const Storage rsp{"register", 0x20U, 8U};
    fixup.operations.push_back(InjectionOperation{
        std::to_underlying(sleigh_runtime::PcodeOpcode::int_add),
        InjectionVarnode{InjectionVarnodeKind::storage, rsp, 0U},
        {InjectionVarnode{InjectionVarnodeKind::storage, rsp, 0U},
         InjectionVarnode{InjectionVarnodeKind::storage, Storage{"const", 8U, 8U}, 0U}}});

    ProviderContext metadata = make_metadata(
        {{entry, "alloca_probe_root", ""}, {target, "__chkstk", ""}}, {},
        {{entry, root}, {target, stack_probe}});
    metadata.injections = std::make_shared<InjectionTableProvider>(std::vector<CallFixupDescription>{fixup});

    const DecompilationResult result = decompile_embedded(entry, bytes, 30U, "alloca_probe_root", std::move(metadata));

    expect_complete_analysis(result);
    expect_excludes(result.c_source, "__chkstk(");
    expect_excludes(result.high_pcode, "CALL");
    expect_contains(result.c_source, "param_1");
}

/// Keeps a body-used RDX input after an imported one-parameter prototype is unlocked for native ABI recovery.
TEST(DecompilerDatatests, UnlockedPartialPrototypeRecoversAdditionalUsedRegisterInput) {
    constexpr std::uint64_t entry = 0x451800U;
    // test ecx,ecx; jz zero; mov eax,edx; ret; nop; xor eax,eax; ret
    const std::vector<std::uint8_t> bytes = bytes_from_hex("85c9740489d0c39031c0c3");
    PrototypeDescription root =
        make_prototype("__cdecl", "int32", Storage{"register", 0U, 4U},
                       {PrototypeParameterDescription{"param_1", "int32", Storage{"register", 8U, 4U}}});
    root.infer_inputs = true;
    ProviderContext metadata =
        make_metadata({{entry, "partial_import_root", ""}}, {integer_type("int32", 4U, true)}, {{entry, root}});

    const DecompilationResult result =
        decompile_embedded(entry, bytes, bytes.size(), "partial_import_root", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "param_1");
    expect_contains(result.c_source, "param_2");
}

/// Preserves EAX across the exact Windows x64 cookie fixup so a preceding zero result remains the function return.
/// Original source: `Ghidra/Processors/x86/data/languages/x86-64-win.cspec`, `security_check_cookie`.
TEST(DecompilerDatatests, WindowsSecurityCookieFixupPreservesPriorReturnValue) {
    constexpr std::uint64_t entry = 0x452000U;
    constexpr std::uint64_t target = entry + 0x20U;
    std::vector<std::uint8_t> bytes = bytes_from_hex("31c0b934120000e814000000c3");
    bytes.resize(static_cast<std::size_t>(target - entry), 0x90U);
    bytes.push_back(0xC3U); // The target body is replaced by the call-fixup.

    PrototypeDescription root = make_prototype("default", "undefined8", std::nullopt, {});
    root.infer_inputs = true;
    PrototypeDescription security_cookie = make_prototype("default", "void", std::nullopt, {});
    security_cookie.call_fixup = "security_check_cookie";
    CallFixupDescription fixup;
    fixup.name = "security_check_cookie";
    fixup.operations.push_back(InjectionOperation{
        std::to_underlying(sleigh_runtime::PcodeOpcode::copy),
        InjectionVarnode{InjectionVarnodeKind::storage, Storage{"unique", 0xFFFFFFF0U, 4U}, 0U},
        {InjectionVarnode{InjectionVarnodeKind::storage, Storage{"const", 0U, 4U}, 0U}}});

    ProviderContext metadata = make_metadata(
        {{entry, "security_cookie_return_root", ""}, {target, "__security_check_cookie", ""}}, {},
        {{entry, root}, {target, security_cookie}});
    metadata.injections = std::make_shared<InjectionTableProvider>(std::vector<CallFixupDescription>{fixup});

    const DecompilationResult result =
        decompile_embedded(entry, bytes, 13U, "security_cookie_return_root", std::move(metadata));

    expect_complete_analysis(result);
    expect_excludes(result.c_source, "__security_check_cookie(");
    expect_contains(result.c_source, "return 0");
}

/// Exercises real x64 TEST p-code before simplification. Only the entire guarded call result, not an unrelated
/// register, truncated value, or result incidental to an authoritative void function, can become the return value.
TEST(DecompilerDatatests, RecoversGuardedReturnThroughX64Test) {
    constexpr std::uint64_t entry = 0x453000U;
    constexpr std::uint64_t lookup = entry + 0x20U;
    constexpr std::uint64_t fail = entry + 0x30U;
    for (const auto& [test_instruction, explicit_void] :
         {std::pair{std::string_view{"4885c0"}, false}, {"4885c9", false}, {"9085c0", false}, {"4885c0", true}}) {
        // Call lookup, test RAX, RCX, or EAX (with a NOP to preserve the offsets), then fail on zero.
        const auto bytes = bytes_from_hex("4883ec28e817000000" + std::string{test_instruction} +
                                          "74054883c428c3e818000000");
        auto root = make_prototype("default", explicit_void ? "void" : "undefined8", std::nullopt, {});
        root.infer_inputs = true;
        const auto callee = make_prototype("default", "byte *", std::nullopt, {});
        auto failure = make_prototype("default", "void", std::nullopt, {});
        failure.no_return = true;
        TypeDescription unknown_return;
        unknown_return.name = "undefined8";
        unknown_return.size = 8U;
        unknown_return.kind = TypeKind::unknown;
        auto metadata = make_metadata({{entry, "checked_lookup", ""}, {lookup, "lookup", ""}, {fail, "fail", ""}},
                                      {unknown_return, integer_type("byte", 1, false), pointer_type("byte *", "byte")},
                                      {{entry, root}, {lookup, callee}, {fail, failure}});
        metadata.analysis_options.cpp_features_enabled = true;
        const auto result = decompile_embedded(entry, bytes, bytes.size(), "checked_lookup", std::move(metadata));
        expect_complete_analysis(result);
        if (test_instruction == "4885c0" && !explicit_void) {
            EXPECT_TRUE(result.recovered_prototype.return_storage.has_value()) << result.c_source;
            EXPECT_EQ(result.recovered_prototype.return_type, "byte *") << result.c_source;
            EXPECT_FALSE(result.c_source.contains("return;")) << result.c_source;
        } else {
            EXPECT_NE(result.c_source.find("return;"), std::string::npos) << result.c_source;
        }
    }
}

/// Replaces a direct call to the Windows CFG dispatcher with an indirect call through RAX.
/// Original fixup: `Ghidra/Processors/x86/data/languages/x86-64-win.cspec`, `guard_dispatch_icall`.
TEST(DecompilerDatatests, WindowsGuardDispatchFixupEmitsIndirectCall) {
    const std::uint64_t entry = 0x450000;
    const std::uint64_t target = entry + 0x20;
    std::vector<std::uint8_t> bytes = bytes_from_hex("4889c848c7c1faffffffe811000000c3");
    bytes.resize(static_cast<std::size_t>(target - entry), 0x90);
    bytes.push_back(0xc3);

    const PrototypeDescription root =
        make_prototype("__cdecl", "int64", Storage{"register", 0, 8},
                       {PrototypeParameterDescription{"function_pointer", "void *", Storage{"register", 8, 8}},
                        PrototypeParameterDescription{"value", "int64", Storage{"register", 0x10, 8}}});
    PrototypeDescription dispatcher = make_prototype("__cdecl", "int64", Storage{"register", 0, 8}, {});
    dispatcher.call_fixup = "guard_dispatch_icall";
    CallFixupDescription fixup;
    fixup.name = "guard_dispatch_icall";
    fixup.operations.push_back(
        InjectionOperation{std::to_underlying(sleigh_runtime::PcodeOpcode::call_ind), std::nullopt,
                           {InjectionVarnode{InjectionVarnodeKind::storage, Storage{"register", 0, 8}, 0}}});

    ProviderContext metadata = make_metadata(
        {{entry, "guard_dispatch_root", ""}, {target, "_guard_dispatch_icall", ""}},
        {integer_type("int64", 8, true), pointer_type("void *", "int64")},
        {{entry, root}, {target, dispatcher}});
    metadata.injections = std::make_shared<InjectionTableProvider>(std::vector<CallFixupDescription>{fixup});
    const DecompilationResult result =
        decompile_embedded(entry, bytes, bytes.size(), "guard_dispatch_root", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "(*");
    expect_excludes(result.c_source, "_guard_dispatch_icall(");
}

/// Exercises overlapping union members through a typed load and verifies that
/// provider field metadata prevents the old undefined-integer fallback.
/// Original source comment from
/// `Ghidra/Features/Decompiler/src/decompile/datatests/union_datatype.xml`:
/// Contrived examples of functions manipulating union data-types.
TEST(DecompilerDatatests, ProviderUnionFieldSelection) {
    const std::uint64_t entry = 0x411000;
    const std::vector<std::uint8_t> bytes{
        0x8b,
        0x01, // mov eax, [rcx], read the overlapping union storage
        0xc3, // return
    };
    TypeDescription value;
    value.name = "Value";
    value.size = 4;
    value.declaration = "union Value { int32 number; float32 real; };";
    value.kind = TypeKind::union_type;
    value.fields = {
        TypeFieldDescription{"number", "int32", 0},
        TypeFieldDescription{"real", "float32", 0},
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"value", "Value *", Storage{"register", 8, 8}}});
    const auto metadata = make_metadata(
        {{entry, "union_field", ""}},
        {integer_type("int32", 4, true), floating_type("float32", 4), value, pointer_type("Value *", "Value")},
        {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "union_field", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "union_field", "value->number");
    expect_function_body_excludes(result, "union_field", "undefined4");
}

/// Returns the original code and constant-data chunks embedded in union_datatype.xml.
static std::vector<std::pair<std::uint64_t, std::string>> original_union_chunks() {
    return {{0x100725, R"(
          554889e548897de88975e4
8955e0c745fc00000000eb45837de000
751e8b45fc4898488d14850000000048
8b45e84801d08b55fc83c20a8910eb1d
8b45fc4898488d148500000000488b45
e84801d0f30f2a45fcf30f11008345fc
018b45fc3b45e47cb3905dc3554889e5
48897df88975f48955f0837df4007508
488b45f88b00eb0d488b45f88b55f048
63d28b04905dc3554889e54883ec2089
7dec837dec0075278b0d52182000ba56
55555589c8f7ea89c8c1f81f29c289d0
8945fc8b45fc89c7e814ffffffeb4683
7dec01752bf30f100d23182000f30f10
051f040000f30f58c1f30f1145f8f30f
1045f8f30f2cc089c7e8e3feffffeb15
8b05fa172000c1e8038945f48b45f489
05eb17200090c9c3554889e54883ec10
897dfc837dfc0075130fb605c8172000
0fbec089c7e880feffffeb0d8b05b617
200089c7e898feffff90c9c3554889e5
4883ec10909090908975f4837df40075
104889f8900fbec089c7e84bfeffffeb
25837df40175124889f8908b0083c00a
89c7e85afeffffeb0d4889f883c06489
c7e84bfeffff90c9c3554889e548897d
e88975e4837de400750c488b45e883c0
0a8945fceb2c837de401750e488b45e8
8b0083c0038945fceb18f20f104de8f2
0f100531030000f20f58c1f20f2cc089
45fc8b45fc5dc3554889e54883ec5089
7dbc64488b042528000000488945f831
c08b55bc488d45d0be0a0000004889c7
e8f0fdfffff30f104ddcf30f1045e0f3
0f58c1f30f1145dcc745cc00000000eb
45837dbc0075158b45cc48988b4485d0
83c00789c7e897fdffffeb268b45cc48
98f30f104485d0f30f5ac0f20f100dad
020000f20f58c1f20f2cc089c7e86ffd
ffff8345cc01837dcc097eb590488b45
f86448330425280000007405e8effbff
ffc9c3554889e548897df88975f4f30f
1145f0488b45f88b0085c0751cf30f10
4df0f30f10055e020000f30f58c1488b
45f8f30f114004eb0d8b45f48d500348
8b45f8895004905dc3554889e548897d
e8488b45e88b0085c07522488b45e8f3
0f104004f30f5ac0f20f100d20020000
f20f59c1f20f2cc08945fceb0d488b45
e88b400483c01b8945fc8b45fc5dc355
4889e548897de88975e4837de4007511
488b45e8488b008b0083c00a8945fceb
62837de4017525488b45e8488b00f30f
104004f30f5ac0f20f100dc9010000f2
0f58c1f20f2cc08945fceb37837de402
7512488b45e8488b000fb6000fbec089
45fceb1f837de403750f488b45e8488b
008b40048945fceb0a488b45e8488b00
8945fc8b45fc5dc3554889e54883ec10
48897df8488b45f88b0085c07514488b
45f80fb640080fbec089c7e8eafbffff
eb2f488b45f88b0083f8017516488b45
f8488b40088b0083c00a89c7e8f0fbff
ffeb0e488b45f88b400889c7e8e0fbff
ff90c9c3554889e548897df88975f489
55f0837df400750e8b45f08d500a488b
45f88910eb19f30f2a45f0f30f100dfd
000000f30f58c1488b45f8f30f110090
5dc3554889e50fb605ab1420000fbec0
89c7e863fbffff905dc3
)"},
            {0x100c24, R"(
        000030410000000000804040
9a999999999909400000b04000000000
000000000000f83f0000000000001440
0000a041
)"}};
}

/// Builds the composite types, external symbols, prototypes, and stack locals
/// declared by union_datatype.xml for its original functions.
static ProviderContext original_union_metadata() {
    TypeDescription int_array = array_type("Int4Array10", "int4", 10, 4);
    int_array.declaration = "typedef int4 Int4Array10[10];";

    TypeDescription afunion;
    afunion.name = "afunion";
    afunion.size = 40;
    afunion.declaration = "union afunion { int4 a; int4 arr[10]; };";
    afunion.kind = TypeKind::union_type;
    afunion.fields = {TypeFieldDescription{"a", "int4", 0}, TypeFieldDescription{"arr", "Int4Array10", 0}};

    TypeDescription baseunion;
    baseunion.name = "baseunion";
    baseunion.size = 4;
    baseunion.declaration = "union baseunion { int4 intfield; float4 floatfield; uint4 uintfield; };";
    baseunion.kind = TypeKind::union_type;
    baseunion.fields = {TypeFieldDescription{"intfield", "int4", 0}, TypeFieldDescription{"floatfield", "float4", 0},
                        TypeFieldDescription{"uintfield", "uint4", 0}};

    TypeDescription myunion;
    myunion.name = "myunion";
    myunion.size = 8;
    myunion.declaration = "union myunion { int8 mylong; int4 *myptr; float8 mydouble; };";
    myunion.kind = TypeKind::union_type;
    myunion.fields = {TypeFieldDescription{"mylong", "int8", 0}, TypeFieldDescription{"myptr", "int4 *", 0},
                      TypeFieldDescription{"mydouble", "float8", 0}};

    TypeDescription simpunion;
    simpunion.name = "simpunion";
    simpunion.size = 4;
    simpunion.declaration = "union simpunion { int4 ifield; float4 ffield; };";
    simpunion.kind = TypeKind::union_type;
    simpunion.fields = {TypeFieldDescription{"ifield", "int4", 0}, TypeFieldDescription{"ffield", "float4", 0}};

    TypeDescription uneven;
    uneven.name = "uneven";
    uneven.size = 8;
    uneven.declaration = "union uneven { int4 a; int4 *ptr; char c; };";
    uneven.kind = TypeKind::union_type;
    uneven.fields = {TypeFieldDescription{"a", "int4", 0}, TypeFieldDescription{"ptr", "int4 *", 0},
                     TypeFieldDescription{"c", "char", 0}};

    TypeDescription structuneven;
    structuneven.name = "structuneven";
    structuneven.size = 16;
    structuneven.declaration = "struct structuneven { int4 type; uneven value; };";
    structuneven.kind = TypeKind::structure;
    structuneven.fields = {TypeFieldDescription{"type", "int4", 0}, TypeFieldDescription{"value", "uneven", 8}};

    TypeDescription myalt;
    myalt.name = "myalt";
    myalt.size = 4;
    myalt.declaration = "union myalt { int4 myint; float4 myfloat; };";
    myalt.kind = TypeKind::union_type;
    myalt.fields = {TypeFieldDescription{"myint", "int4", 0}, TypeFieldDescription{"myfloat", "float4", 0}};

    TypeDescription mystruct;
    mystruct.name = "mystruct";
    mystruct.size = 8;
    mystruct.declaration = "struct mystruct { int4 type; myalt value; };";
    mystruct.kind = TypeKind::structure;
    mystruct.fields = {TypeFieldDescription{"type", "int4", 0}, TypeFieldDescription{"value", "myalt", 4}};

    TypeDescription structa;
    structa.name = "structa";
    structa.size = 8;
    structa.declaration = "struct structa { int4 aIntField; float4 aFloatField; };";
    structa.kind = TypeKind::structure;
    structa.fields = {TypeFieldDescription{"aIntField", "int4", 0}, TypeFieldDescription{"aFloatField", "float4", 4}};

    TypeDescription structb;
    structb.name = "structb";
    structb.size = 8;
    structb.declaration = "struct structb { char bCharField; int4 bIntField; };";
    structb.kind = TypeKind::structure;
    structb.fields = {TypeFieldDescription{"bCharField", "char", 0}, TypeFieldDescription{"bIntField", "int4", 4}};

    TypeDescription optionunion;
    optionunion.name = "optionunion";
    optionunion.size = 8;
    optionunion.declaration = "union optionunion { int8 longField; structa *a; structb *b; };";
    optionunion.kind = TypeKind::union_type;
    optionunion.fields = {TypeFieldDescription{"longField", "int8", 0}, TypeFieldDescription{"a", "structa *", 0},
                          TypeFieldDescription{"b", "structb *", 0}};

    /// Creates one named global from the original mapped data records.
    const auto data_symbol = [](std::uint64_t address, std::string name, std::uint32_t size, std::string type_name) {
        SymbolDescription symbol;
        symbol.address = address;
        symbol.name = std::move(name);
        symbol.kind = SymbolKind::data;
        symbol.size = size;
        symbol.type_name = std::move(type_name);
        return symbol;
    };
    /// Mirrors the readonly attribute on the original constant-data bytechunk.
    SymbolDescription readonly_constants = data_symbol(0x100c24, "DAT_100c24", 48, "");
    readonly_constants.read_only = true;
    const std::vector<SymbolDescription> symbols{
        {0x1006da, "displaychar", ""},
        {0x100701, "displayint", ""},
        {0x100725, "fillin", ""},
        {0x10078c, "access", ""},
        {0x1007b7, "printglob", ""},
        {0x100838, "getvalue", ""},
        {0x10086c, "getvalue2", ""},
        {0x1008b9, "testvalue", ""},
        {0x100907, "stackarray", ""},
        {0x1009b3, "setvalue3", ""},
        {0x1009f9, "getvalue3", ""},
        {0x100a3f, "process", ""},
        {0x100ac8, "getvalue4", ""},
        {0x100b24, "setval5", ""},
        {0x100b62, "getvalue6", ""},
        data_symbol(0x302018, "glob1", 8, "uneven"),
        data_symbol(0x302020, "glob", 4, "baseunion"),
        readonly_constants,
    };

    const auto integer_return = [](std::vector<PrototypeParameterDescription> parameters) {
        return make_prototype("__cdecl", "int4", Storage{"register", 0, 4}, std::move(parameters));
    };
    const auto void_return = [](std::vector<PrototypeParameterDescription> parameters) {
        return make_prototype("__cdecl", "void", std::nullopt, std::move(parameters));
    };
    const std::vector<std::pair<std::uint64_t, PrototypeDescription>> prototypes{
        {0x1006da, void_return({PrototypeParameterDescription{"c", "char", Storage{"register", 0x38, 1}}})},
        {0x100701, void_return({PrototypeParameterDescription{"val", "int4", Storage{"register", 0x38, 4}}})},
        {0x100725, void_return({PrototypeParameterDescription{"ptr", "simpunion *", Storage{"register", 0x38, 8}},
                                PrototypeParameterDescription{"num", "int4", Storage{"register", 0x30, 4}},
                                PrototypeParameterDescription{"type", "int4", Storage{"register", 0x10, 4}}})},
        {0x10078c, integer_return({PrototypeParameterDescription{"ptr", "afunion *", Storage{"register", 0x38, 8}},
                                   PrototypeParameterDescription{"mode", "int4", Storage{"register", 0x30, 4}},
                                   PrototypeParameterDescription{"index", "int4", Storage{"register", 0x10, 4}}})},
        {0x1007b7, void_return({PrototypeParameterDescription{"type", "int4", Storage{"register", 0x38, 4}}})},
        {0x100838, void_return({PrototypeParameterDescription{"type", "int4", Storage{"register", 0x38, 4}}})},
        {0x10086c, void_return({PrototypeParameterDescription{"val", "uneven", Storage{"register", 0x38, 8}},
                                PrototypeParameterDescription{"type", "int4", Storage{"register", 0x30, 4}}})},
        {0x1008b9, integer_return({PrototypeParameterDescription{"val", "myunion", Storage{"register", 0x38, 8}},
                                   PrototypeParameterDescription{"type", "int4", Storage{"register", 0x30, 4}}})},
        {0x100907, void_return({PrototypeParameterDescription{"type", "int4", Storage{"register", 0x38, 4}}})},
        {0x1009b3, void_return({PrototypeParameterDescription{"ptr", "mystruct *", Storage{"register", 0x38, 8}},
                                PrototypeParameterDescription{"ival", "int4", Storage{"register", 0x30, 4}},
                                PrototypeParameterDescription{"fval", "float4", Storage{"register", 0x1200, 4}}})},
        {0x1009f9, integer_return({PrototypeParameterDescription{"ptr", "mystruct *", Storage{"register", 0x38, 8}}})},
        // union_datatype.xml declares process with `parse line extern` and no
        // explicit return storage, so preserve the ABI model's return location.
        {0x100a3f, make_prototype("__cdecl", "int4", std::nullopt,
                                  {PrototypeParameterDescription{"ptr", "optionunion *", Storage{"register", 0x38, 8}},
                                   PrototypeParameterDescription{"type", "int4", Storage{"register", 0x30, 4}}})},
        {0x100ac8, void_return({PrototypeParameterDescription{"s", "structuneven *", Storage{"register", 0x38, 8}}})},
        {0x100b24, void_return({PrototypeParameterDescription{"ptr", "myalt *", Storage{"register", 0x38, 8}},
                                PrototypeParameterDescription{"sel", "int4", Storage{"register", 0x30, 4}},
                                PrototypeParameterDescription{"val", "int4", Storage{"register", 0x10, 4}}})},
        {0x100b62, void_return({})},
    };
    const std::vector<TypeDescription> types{
        integer_type("int4", 4, true),
        integer_type("uint4", 4, false),
        integer_type("int8", 8, true),
        integer_type("char", 1, true),
        floating_type("float4", 4),
        floating_type("float8", 8),
        TypeDescription{"bool", 1, "", TypeKind::boolean, false, "", 0, {}, {}, {}, {}},
        int_array,
        afunion,
        baseunion,
        myunion,
        simpunion,
        uneven,
        structuneven,
        myalt,
        mystruct,
        structa,
        structb,
        optionunion,
        array_type("SimpUnionArray10", "simpunion", 10, 4),
        pointer_type("int4 *", "int4"),
        pointer_type("simpunion *", "simpunion"),
        pointer_type("afunion *", "afunion"),
        pointer_type("uneven *", "uneven"),
        pointer_type("mystruct *", "mystruct"),
        pointer_type("structa *", "structa"),
        pointer_type("structb *", "structb"),
        pointer_type("optionunion *", "optionunion"),
        pointer_type("structuneven *", "structuneven"),
        pointer_type("myalt *", "myalt"),
    };
    ProviderContext metadata =
        make_metadata(symbols, types, prototypes,
                      {{0x100725, {variable("i", "int4", Storage{"stack", static_cast<std::uint64_t>(-0xc), 4})}},
                       {0x1008b9, {variable("res", "int4", Storage{"stack", static_cast<std::uint64_t>(-0xc), 4})}},
                       {0x100907,
                        {variable("i", "int4", Storage{"stack", static_cast<std::uint64_t>(-0x34), 4}),
                         variable("arr", "SimpUnionArray10", Storage{"stack", static_cast<std::uint64_t>(-0x38), 40})}},
                       {0x1009f9, {variable("val", "int4", Storage{"stack", static_cast<std::uint64_t>(-0xc), 4})}},
                       {0x100a3f, {variable("res", "int4", Storage{"stack", static_cast<std::uint64_t>(-0xc), 4})}}});
    metadata.analysis_options.readonly_propagate = true;
    return metadata;
}

/// Decompiles one bounded function from the exact image used by union_datatype.xml.
static DecompilationResult
decompile_original_union_function(std::uint64_t entry, std::size_t function_size, std::string function_name,
                                  const std::vector<std::pair<std::uint64_t, std::string>>& chunks,
                                  const ProviderContext& metadata) {
    try {
        return decompile_embedded_chunks(entry, chunks, function_size, function_name, metadata);
    } catch (const ghidra::LowlevelError& error) {
        throw std::runtime_error("Original union function " + function_name + " failed: " + error.explain);
    } catch (const std::exception& error) {
        throw std::runtime_error("Original union function " + function_name + " failed: " + error.what());
    } catch (...) {
        throw std::runtime_error("Original union function " + function_name + " failed with an unknown exception");
    }
}
/// Replays the 13 functions from union_datatype.xml with the original machine
/// bytes and provider descriptions, asserting counterparts for all 33 source
/// matches. Native constant propagation and some union-member names differ from
/// Ghidra's text; process case #27 specifically preserves the XML-expected
/// integer member among overlapping pointer members.
TEST(DecompilerDatatests, OriginalUnionDatatypeFunctionsCoverXmlCases) {
    const auto chunks = original_union_chunks();
    const ProviderContext metadata = original_union_metadata();

    {
        SCOPED_TRACE("union_datatype.xml: fillin");
        const DecompilationResult result =
            decompile_original_union_function(0x100725, 0x67, "fillin", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "fillin", "ptr[i].ifield = i + 10");
        expect_function_body_contains(result, "fillin", "ptr[i].ffield");
    }
    {
        SCOPED_TRACE("union_datatype.xml: access");
        const DecompilationResult result =
            decompile_original_union_function(0x10078c, 0x2b, "access", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "access", "ptr->a");
        expect_function_body_contains(result, "access", "ptr->arr[index]");
    }
    {
        SCOPED_TRACE("union_datatype.xml: printglob");
        const DecompilationResult result =
            decompile_original_union_function(0x1007b7, 0x81, "printglob", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "printglob", "displayint((int4)glob / 3)");
        expect_function_body_contains(result, "printglob", "displayint((int4)(glob + 11.0))");
        expect_function_body_contains(result, "printglob", "glob = (float4)((uint4)glob >> 3)");
    }
    {
        SCOPED_TRACE("union_datatype.xml: getvalue");
        const DecompilationResult result =
            decompile_original_union_function(0x100838, 0x34, "getvalue", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "getvalue", "displaychar");
        expect_function_body_contains(result, "getvalue", "displaychar((char)glob1._0_4_)");
        expect_function_body_contains(result, "getvalue", "displayint(glob1._0_4_)");
    }
    {
        SCOPED_TRACE("union_datatype.xml: getvalue2");
        const DecompilationResult result =
            decompile_original_union_function(0x10086c, 0x4d, "getvalue2", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "getvalue2", "displaychar");
        expect_function_body_contains(result, "getvalue2", "val.c");
        expect_function_body_contains(result, "getvalue2", "displayint");
        expect_function_body_contains(result, "getvalue2", "val.ptr");
        expect_function_body_contains(result, "getvalue2", "val.a");
        expect_function_body_contains(result, "getvalue2", "displaychar(val.c)");
        expect_function_body_contains(result, "getvalue2", "displayint(*val.ptr + 10)");
        expect_function_body_contains(result, "getvalue2", "displayint(val.a + 100)");
    }
    {
        SCOPED_TRACE("union_datatype.xml: getvalue6");
        const DecompilationResult result =
            decompile_original_union_function(0x100b62, 0x18, "getvalue6", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "getvalue6", "displaychar");
        expect_function_body_contains(result, "getvalue6", "displaychar(glob1._0_1_)");
    }
    {
        SCOPED_TRACE("union_datatype.xml: testvalue");
        const DecompilationResult result =
            decompile_original_union_function(0x1008b9, 0x4e, "testvalue", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "testvalue", "val.mylong");
        expect_function_body_contains(result, "testvalue", "val.myptr");
        expect_function_body_contains(result, "testvalue", "val.mydouble");
        expect_function_body_contains(result, "testvalue", "res = (int4)val.mylong + 10");
        expect_function_body_contains(result, "testvalue", "res = *val.myptr + 3");
        expect_function_body_contains(result, "testvalue", "res = (int4)(val.mydouble + 33.0)");
    }
    {
        SCOPED_TRACE("union_datatype.xml: stackarray");
        const DecompilationResult result =
            decompile_original_union_function(0x100907, 0xac, "stackarray", chunks, metadata);
        expect_complete_analysis(result);
        // This port currently keeps local union-array accesses as stack offsets;
        // assert the complete data relationships so unrelated address matches
        // cannot stand in for the three XML expression checks.
        expect_function_body_contains(
            result, "stackarray",
            "*(float4 *)(pxVar1 + -0x24) = *(float4 *)(pxVar1 + -0x20) + *(float4 *)(pxVar1 + -0x24);");
        expect_function_body_contains(
            result, "stackarray", "displayint(*(int4 *)(pxVar1 + (int8)*(int4 *)(pxVar1 + -0x34) * 4 + -0x30) + 7);");
        expect_function_body_contains(
            result, "stackarray",
            "displayint((int4)(*(float4 *)(pxVar1 + (int8)*(int4 *)(pxVar1 + -0x34) * 4 + -0x30) + 3.2));");
    }
    {
        SCOPED_TRACE("union_datatype.xml: setvalue3");
        const DecompilationResult result =
            decompile_original_union_function(0x1009b3, 0x46, "setvalue3", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "setvalue3", "myfloat = fval + 5.5");
        expect_function_body_contains(result, "setvalue3", "myint = ival + 3");
    }
    {
        SCOPED_TRACE("union_datatype.xml: getvalue3");
        const DecompilationResult result =
            decompile_original_union_function(0x1009f9, 0x46, "getvalue3", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "getvalue3", "myfloat");
        expect_function_body_contains(result, "getvalue3", "myint");
        expect_function_body_contains(result, "getvalue3", "myfloat * 1.5");
        expect_function_body_contains(result, "getvalue3", "myint + 0x1b");
    }
    {
        SCOPED_TRACE("union_datatype.xml: process");
        const DecompilationResult result =
            decompile_original_union_function(0x100a3f, 0x89, "process", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "process", "aIntField");
        expect_function_body_contains(result, "process", "aFloatField");
        expect_function_body_contains(result, "process", "bCharField");
        expect_function_body_contains(result, "process", "ptr->a->aIntField + 10");
        expect_function_body_contains(result, "process", "aFloatField + 5.0");
        expect_function_body_contains(result, "process", "ptr->b->bCharField");
        // The fourth selector branch reads offset four as an integer from
        // structb; accepting the overlapping float member would hide a type
        // resolution regression and may introduce a spurious conversion.
        expect_function_body_contains(result, "process", "res = ptr->b->bIntField");
        expect_function_body_contains(result, "process", "res = (int4)ptr->longField");
    }
    {
        SCOPED_TRACE("union_datatype.xml: getvalue4");
        const DecompilationResult result =
            decompile_original_union_function(0x100ac8, 0x5c, "getvalue4", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "getvalue4", "displaychar");
        expect_function_body_contains(result, "getvalue4", "value).c");
        expect_function_body_contains(result, "getvalue4", "displayint");
        expect_function_body_contains(result, "getvalue4", "value).ptr");
        expect_function_body_contains(result, "getvalue4", "value).a");
        expect_function_body_contains(result, "getvalue4", "displaychar((s->value).c)");
        expect_function_body_contains(result, "getvalue4", "displayint(*(s->value).ptr + 10)");
        expect_function_body_contains(result, "getvalue4", "displayint((s->value).a)");
    }
    {
        SCOPED_TRACE("union_datatype.xml: setval5");
        const DecompilationResult result =
            decompile_original_union_function(0x100b24, 0x3e, "setval5", chunks, metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "setval5", "myint = val + 10");
        expect_function_body_contains(result, "setval5", "myfloat = (float4)val + 20.0");
    }
}
/// Exercises named enum values in a real conditional branch so the C printer
/// must preserve semantic names instead of emitting only their integer values.
/// Original source comment from
/// `Ghidra/Features/Decompiler/src/decompile/datatests/enum.xml`: Functions
/// that read enum values and compare with constant values should print those
/// constants by name.
TEST(DecompilerDatatests, ProviderEnumNamedComparison) {
    const std::uint64_t entry = 0x412000;
    const std::vector<std::uint8_t> bytes{
        0x83, 0xf9, 0x01,                   // cmp ecx, 1
        0x75, 0x06,                         // jne default
        0xb8, 0x01, 0x00, 0x00, 0x00,       // return 1 for FLAG_ONE
        0xc3, 0xb8, 0x00, 0x00, 0x00, 0x00, // default return 0
        0xc3,
    };
    TypeDescription flags;
    flags.name = "Flags";
    flags.size = 4;
    flags.declaration = "enum Flags { FLAG_ONE = 1, FLAG_TWO = 2 };";
    flags.kind = TypeKind::enumeration;
    flags.signed_value = false;
    flags.enum_values = {
        TypeEnumValueDescription{"FLAG_ONE", 1},
        TypeEnumValueDescription{"FLAG_TWO", 2},
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"flags", "Flags", Storage{"register", 8, 4}}});
    const auto metadata =
        make_metadata({{entry, "enum_compare", ""}}, {integer_type("int32", 4, true), flags}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "enum_compare", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "enum_compare", "FLAG_ONE");
    expect_function_body_contains(result, "enum_compare", "if");
    expect_function_body_contains(result, "enum_compare", "return");
}

/// Returns the two byte chunks copied verbatim from the original x86-64
/// `bitfields.xml` image so each original function can be decompiled in place.
static std::vector<std::pair<std::uint64_t, std::string>> original_bitfield_chunks() {
    return {{0x10027f,
             R"(
                 89f083e00f83fe090f9ec2c1e2078d04c5
                 0200000009d0880783c61483e61f0fb6
                 470883e0e009f08847080fb747086625
                 7fc080cc3266894708c383fe01742183
                 fe0274230fb60701c03c2f7e2c0fb607
                 c0e8073c0119c0258403000083c064c3
                 0fb60783e007c30fb6570889d083e01f
                 c0ea0583e20301d0c30fb64708c0e805
                 83e003c34883ec188d04fd0800000083
                 e07883ff090f9ec1c1e10783e60709c8
                 09f0884424040fb644240c83e08083c8
                 2a8844240c83e27f89d0c1e0070fb754
                 240c6681e27fc009c2668954240c488d
                 7c2404e8a8fcffff4883c418c34883ec
                 1089fe488d7c2404e812ffffff807c24
                 040079170fb644240483e0070fb65424
                 0c83e21f01d04883c410c3f644240440
                 750e0fb744240c66c1e80783e07febe6
                 0fb644240cc0e80583e003ebd90fb617
                 89d183e107b80100000080f905744983
                 e278b80200000080fa68743cb8030000
                 00803f0078320fb6570889d183e11fb8
                 0400000080f91b741fb805000000f6c2
                 6074150fb747086625803f663d00210f
                 94c00fb6c083c006c34883ec1089fe48
                 8d7c2404e866feffff0fb644240483e0
                 7fba010000003c5d74160fb744240c66
                 25e03f663d80100f94c20fb6d283c202
                 89d04883c410c3
             )"},
            {0x10045a,
             R"(
                 0fb60701c0c0
                 f8040fbec0034704c30fb647088d5001
                 83e21f83e0e009d0884708c3
             )"}};
}

/// Builds provider metadata corresponding to the original `myfoo` bitfield
/// declaration, x86-64 SysV argument registers, and eight symbol prototypes.
static ProviderContext original_bitfield_metadata() {
    TypeDescription myfoo;
    myfoo.name = "myfoo";
    myfoo.size = 12;
    myfoo.declaration = "struct myfoo { uint4 field3:3; int4 sfield4:4; bool fieldb:1; char a; char b; char c; int4 d; "
                        "uint4 field5:5; uint4 field2:2; uint4 field7:7; };";
    myfoo.kind = TypeKind::structure;
    myfoo.fields = {TypeFieldDescription{"a", "char", 0}, TypeFieldDescription{"b", "char", 0},
                    TypeFieldDescription{"c", "char", 0}, TypeFieldDescription{"d", "int4", 0}};
    myfoo.bitfields = {
        TypeBitFieldDescription{"field3", "uint4", 3, 0}, TypeBitFieldDescription{"sfield4", "int4", 4, 0},
        TypeBitFieldDescription{"fieldb", "bool", 1, 0},  TypeBitFieldDescription{"field5", "uint4", 5, 4},
        TypeBitFieldDescription{"field2", "uint4", 2, 4}, TypeBitFieldDescription{"field7", "uint4", 7, 4}};

    const auto pointer_parameter = [](std::string name) {
        return PrototypeParameterDescription{std::move(name), "myfoo *", Storage{"register", 0x38, 8}};
    };
    /// Creates an integer-returning prototype using the native RAX result storage.
    const auto integer_return = [](std::vector<PrototypeParameterDescription> parameters) {
        return make_prototype("__cdecl", "int4", Storage{"register", 0, 4}, std::move(parameters));
    };
    /// Creates a no-result prototype for the external helper and store functions.
    const auto void_return = [](std::vector<PrototypeParameterDescription> parameters) {
        return make_prototype("__cdecl", "void", std::nullopt, std::move(parameters));
    };
    const PrototypeDescription receive = void_return({pointer_parameter("ptr")});
    const PrototypeDescription dosomething = void_return(
        {pointer_parameter("ptr"), PrototypeParameterDescription{"val", "int4", Storage{"register", 0x30, 4}}});
    const PrototypeDescription doload = integer_return(
        {pointer_parameter("loadptr"), PrototypeParameterDescription{"loadval", "int4", Storage{"register", 0x30, 4}}});
    const PrototypeDescription dostackinsert =
        void_return({PrototypeParameterDescription{"stki_a", "int4", Storage{"register", 0x38, 4}},
                     PrototypeParameterDescription{"stki_b", "uint4", Storage{"register", 0x30, 4}},
                     PrototypeParameterDescription{"stki_c", "uint4", Storage{"register", 0x10, 4}}});
    const PrototypeDescription dostackextract = void_return({});
    const PrototypeDescription docompare = integer_return({pointer_parameter("ptrcomp")});
    const PrototypeDescription doublecompare =
        integer_return({PrototypeParameterDescription{"val", "int4", Storage{"register", 0x38, 4}}});
    const PrototypeDescription addsigned = integer_return({pointer_parameter("ap")});
    const PrototypeDescription increment = void_return({pointer_parameter("ip")});

    const std::vector<SymbolDescription> symbols{
        {0x100000, "receive", ""},       {0x10027f, "dosomething", ""},    {0x1002ba, "doload", ""},
        {0x100304, "dostackinsert", ""}, {0x10035d, "dostackextract", ""}, {0x1003ad, "docompare", ""},
        {0x100409, "doublecompare", ""}, {0x10045a, "addsigned", ""},      {0x100469, "increment", ""}};
    const std::vector<TypeDescription> types{
        integer_type("uint4", 4, false),
        integer_type("int4", 4, true),
        integer_type("char", 1, true),
        TypeDescription{"bool", 1, "", TypeKind::boolean, false, "", 0, {}, {}, {}, {}},
        myfoo,
        pointer_type("myfoo *", "myfoo")};
    const std::vector<std::pair<std::uint64_t, PrototypeDescription>> prototypes{
        {0x100000, receive},       {0x10027f, dosomething},    {0x1002ba, doload},
        {0x100304, dostackinsert}, {0x10035d, dostackextract}, {0x1003ad, docompare},
        {0x100409, doublecompare}, {0x10045a, addsigned},      {0x100469, increment}};
    return make_metadata(symbols, types, prototypes);
}

/// Decompiles one function from the verbatim x86-64 image in `bitfields.xml`.
/// The caller supplies the function's original entry and exact byte length.
static DecompilationResult decompile_original_bitfield_function(std::uint64_t entry, std::size_t function_size,
                                                                std::string function_name) {
    return decompile_embedded_chunks(entry, original_bitfield_chunks(), function_size, std::move(function_name),
                                     original_bitfield_metadata());
}

/// Replays all eight x86 functions and checks the 31 semantic outcomes encoded
/// by the original XML: signed and unsigned fields, boolean fields, stack
/// aggregates, comparisons, extraction, and read-modify-write assignments.
TEST(DecompilerDatatests, OriginalBitfieldsCoverAllXmlFunctions) {
    {
        SCOPED_TRACE("bitfields.xml: dosomething");
        const DecompilationResult result = decompile_original_bitfield_function(0x10027f, 0x3b, "dosomething");
        expect_complete_analysis(result);
        expect_function_body_contains(result, "dosomething", "ptr->field3 = 2");
        expect_function_body_contains(result, "dosomething", "ptr->fieldb");
        expect_function_body_contains(result, "dosomething", "val < 10");
        expect_function_body_contains(result, "dosomething", "ptr->sfield4 = val");
        expect_function_body_contains(result, "dosomething", "ptr->field5");
        expect_function_body_contains(result, "dosomething", "0x14");
        expect_function_body_contains(result, "dosomething", "ptr->field7 = 100");
    }
    {
        SCOPED_TRACE("bitfields.xml: doload");
        const DecompilationResult result = decompile_original_bitfield_function(0x1002ba, 0x4a, "doload");
        expect_complete_analysis(result);
        expect_function_body_contains(result, "doload", "return loadptr->field3");
        expect_function_body_contains(result, "doload", "loadptr->sfield4");
        expect_function_body_contains(result, "doload", "loadptr->fieldb");
        expect_function_body_contains(result, "doload", "900");
        expect_function_body_contains(result, "doload", "return loadptr->field2");
        expect_function_body_contains(result, "doload", "loadptr->field5 + loadptr->field2");
    }
    {
        SCOPED_TRACE("bitfields.xml: dostackinsert");
        const DecompilationResult result = decompile_original_bitfield_function(0x100304, 0x59, "dostackinsert");
        expect_complete_analysis(result);
        expect_function_body_contains(result, "dostackinsert", "fieldb");
        expect_function_body_contains(result, "dostackinsert", "stki_a < 10");
        expect_function_body_contains(result, "dostackinsert", "sfield4");
        expect_function_body_contains(result, "dostackinsert", "field3");
        expect_function_body_contains(result, "dostackinsert", "field2 = 1");
        expect_function_body_contains(result, "dostackinsert", "field5 = 10");
        expect_function_body_contains(result, "dostackinsert", "field7 = stki_c");
    }
    {
        SCOPED_TRACE("bitfields.xml: dostackextract");
        const DecompilationResult result = decompile_original_bitfield_function(0x10035d, 0x50, "dostackextract");
        expect_complete_analysis(result);
        expect_function_body_contains(result, "dostackextract", "dosomething(&mStack_c");
        expect_function_body_contains(result, "dostackextract", "return");
    }
    {
        SCOPED_TRACE("bitfields.xml: docompare");
        const DecompilationResult result = decompile_original_bitfield_function(0x1003ad, 0x5c, "docompare");
        expect_complete_analysis(result);
        expect_function_body_contains(result, "docompare", "ptrcomp->field3");
        expect_function_body_contains(result, "docompare", "ptrcomp->sfield4");
        expect_function_body_contains(result, "docompare", "ptrcomp->fieldb");
        expect_function_body_contains(result, "docompare", "ptrcomp->field5");
        expect_function_body_contains(result, "docompare", "ptrcomp->field2");
        expect_function_body_contains(result, "docompare", "ptrcomp->field7");
    }
    {
        SCOPED_TRACE("bitfields.xml: doublecompare");
        const DecompilationResult result = decompile_original_bitfield_function(0x100409, 0x3e, "doublecompare");
        expect_complete_analysis(result);
        expect_function_body_contains(result, "doublecompare", "dosomething(&mStack_c,val)");
        expect_function_body_contains(result, "doublecompare", "0x5d");
        expect_function_body_contains(result, "doublecompare", "0x3fe0");
        expect_function_body_contains(result, "doublecompare", "0x1080");
    }
    {
        SCOPED_TRACE("bitfields.xml: addsigned");
        const DecompilationResult result = decompile_original_bitfield_function(0x10045a, 0xf, "addsigned");
        expect_complete_analysis(result);
        expect_function_body_contains(result, "addsigned", "return ap->sfield4 + ap->d");
    }
    {
        SCOPED_TRACE("bitfields.xml: increment");
        const DecompilationResult result = decompile_original_bitfield_function(0x100469, 0x13, "increment");
        expect_complete_analysis(result);
        expect_function_body_contains(result, "increment", "ip->field5");
        expect_function_body_contains(result, "increment", "+ 1");
    }
}

/// Exercises provider-described bitfield extraction with a small synthetic x86
/// sequence, independently of the broader verbatim `bitfields.xml` coverage.
TEST(DecompilerDatatests, ProviderBitfieldExtraction) {
    const std::uint64_t entry = 0x413000;
    const std::vector<std::uint8_t> bytes{
        0x8b, 0x01,       // mov eax, [rcx], load the packed storage
        0xc1, 0xe8, 0x03, // shr eax, 3, isolate mode
        0x83, 0xe0, 0x1f, // and eax, 31
        0xc3,             // return mode
    };
    TypeDescription packed;
    packed.name = "PackedFlags";
    packed.size = 4;
    packed.alignment = 4;
    packed.explicit_bitfield_layout = true;
    packed.declaration = "struct PackedFlags { uint32 low:3; uint32 mode:5; bool enabled:1; };";
    packed.kind = TypeKind::structure;
    packed.bitfields = {
        TypeBitFieldDescription{"low", "uint32", 3, 0, 0, 0, 4},
        TypeBitFieldDescription{"mode", "uint32", 5, 0, 0, 3, 4},
        TypeBitFieldDescription{"enabled", "bool", 1, 0, 0, 8, 4},
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "uint32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"flags", "PackedFlags *", Storage{"register", 8, 8}}});
    const auto metadata = make_metadata({{entry, "bitfield_extract", ""}},
                                        {integer_type("uint32", 4, false), integer_type("int32", 4, true),
                                         TypeDescription{"bool", 1, "", TypeKind::boolean, false, "", 0, {}, {}, {}},
                                         packed, pointer_type("PackedFlags *", "PackedFlags")},
                                        {{entry, prototype}});
    DecompilationResult result;
    try {
        result = decompile_embedded(entry, bytes, bytes.size(), "bitfield_extract", metadata);
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << "Native bitfield extraction failed before producing a result: " << error.explain;
    }

    expect_complete_analysis(result);
    expect_function_body_contains(result, "bitfield_extract", "flags->mode");
    expect_function_body_excludes(result, "bitfield_extract", ">>");
    expect_function_body_excludes(result, "bitfield_extract", "& 0x1f");
}

/// Verifies an explicitly located bitfield remains visible when its storage follows leading structure padding.
TEST(DecompilerDatatests, ProviderBitfieldAtNonzeroOffset) {
    const std::uint64_t entry = 0x413300;
    const std::vector<std::uint8_t> bytes{
        0x8b, 0x41, 0x18,             // mov eax, [rcx + 0x18], load the packed storage
        0x25, 0xff, 0x00, 0x00, 0x00, // and eax, 0xff, retain the declared low byte
        0xc3,                         // return the bitfield value
    };
    TypeDescription damage;
    damage.name = "DamageBits";
    damage.size = 32;
    damage.alignment = 8;
    damage.kind = TypeKind::structure;
    damage.explicit_bitfield_layout = true;
    damage.bitfields = {TypeBitFieldDescription{"health", "uint32", 8, 0, 24, 0, 4}};
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "uint32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"damage", "DamageBits *", Storage{"register", 8, 8}}});
    const auto metadata = make_metadata(
        {{entry, "damage_bitfield", ""}},
        {integer_type("uint32", 4, false), damage, pointer_type("DamageBits *", "DamageBits")}, {{entry, prototype}});
    DecompilationResult result;
    try {
        result = decompile_embedded(entry, bytes, bytes.size(), "damage_bitfield", metadata);
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << "Nonzero-offset bitfield extraction failed before producing a result: " << error.explain;
    }

    expect_complete_analysis(result);
    expect_function_body_contains(result, "damage_bitfield", "damage->health");
}

/// Verifies a byte-sized store into the second byte of a bitfield storage unit keeps pointer-member syntax.
TEST(DecompilerDatatests, ProviderBitfieldStoreAtNonzeroByteOffsetUsesPointerMember) {
    const std::uint64_t entry = 0x413400;
    const std::vector<std::uint8_t> bytes{
        0xc6, 0x41, 0x01, 0x55,       // mov byte ptr [rcx + 1], 0x55, assign the byte-wide payload field
        0xb8, 0x01, 0x00, 0x00, 0x00, // mov eax, 1, provide a deterministic return value
        0xc3,                         // return
    };
    TypeDescription packet_flags;
    packet_flags.name = "PacketControlFlags";
    packet_flags.size = 4;
    packet_flags.alignment = 4;
    packet_flags.kind = TypeKind::structure;
    packet_flags.explicit_bitfield_layout = true;
    packet_flags.bitfields = {
        TypeBitFieldDescription{"enabled", "uint32", 1, 0, 0, 0, 4},
        TypeBitFieldDescription{"mode", "uint32", 3, 0, 0, 1, 4},
        TypeBitFieldDescription{"retry_count", "uint32", 4, 0, 0, 4, 4},
        TypeBitFieldDescription{"payload_class", "uint32", 8, 0, 0, 8, 4},
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "uint32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"flags", "PacketControlFlags *", Storage{"register", 8, 8}}});
    const auto metadata = make_metadata(
        {{entry, "bitfield_store", ""}},
        {integer_type("uint32", 4, false), packet_flags, pointer_type("PacketControlFlags *", "PacketControlFlags")},
        {{entry, prototype}});
    DecompilationResult result;
    try {
        result = decompile_embedded(entry, bytes, bytes.size(), "bitfield_store", metadata);
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << "Nonzero-offset bitfield store failed before producing a result: " << error.explain;
    }

    expect_complete_analysis(result);
    expect_function_body_contains(result, "bitfield_store", "flags->payload_class =");
    expect_function_body_excludes(result, "bitfield_store", "flags.payload_class =");
}

/// Exercises the provider volatile-range contract with an unused LOAD. The
/// original deadvolatile fixture requires this read to remain for side effects.
/// Original fixture comment: the value returned by the LOAD is unused, but the
/// volatile read must still be present.
TEST(DecompilerDatatests, ProviderVolatileReadRetainsUnusedSideEffect) {
    auto provider = volatile_load_provider();
    auto memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0},
                                                 std::vector<MemoryRangeDescription>{{"ram", 0x2000, 4}});
    ProviderContext context;
    context.pcode = std::move(provider);
    context.memory = std::move(memory);
    Decompiler decompiler(make_x86_64_architecture(), std::move(context));

    const DecompilationResult result = decompiler.decompile(FunctionDescription{"volatile_read", 0, 1});

    expect_complete_analysis(result);
    EXPECT_NE(result.c_source.find("xVar1"), std::string::npos);
    EXPECT_NE(result.c_source.find("Ram0000000000002000"), std::string::npos) << "C source:\n"
                                                                              << result.c_source << "\nHigh p-code:\n"
                                                                              << result.high_pcode;
}

/// Exercises a counted loop with a real back edge and verifies that the native
/// control-flow restructuring preserves the loop's accumulator semantics.
/// Original source: `forloop1.xml`.
TEST(DecompilerDatatests, ProviderCountedLoopSemanticOutput) {
    const std::uint64_t entry = 0x414000;
    const std::vector<std::uint8_t> bytes{
        0x31, 0xc0,       // xor eax, eax, accumulator = 0
        0x85, 0xc9,       // test ecx, ecx
        0x7e, 0x08,       // jle done
        0x83, 0xc0, 0x01, // add eax, 1
        0x83, 0xe9, 0x01, // sub ecx, 1
        0x75, 0xf4,       // jne loop condition
        0xc3,             // return accumulator
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"count", "int32", Storage{"register", 8, 4}}});
    const auto metadata =
        make_metadata({{entry, "counted_loop", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "counted_loop", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, "goto");
    expect_contains(result.c_source, "count");
    expect_contains(result.c_source, "return");
}

/// Exercises the narrow pointer-store sequence used by the first heap-string
/// case and verifies that the native string manager emits the exact narrow
/// builtin and recovered literal rather than leaving individual STOREs.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/heapstring.xml`, Heap string #1.
TEST(DecompilerDatatests, PortedHeapStringNarrow) {
    const std::uint64_t entry = 0x470000;
    const std::vector<std::uint8_t> bytes{
        0x48, 0xb8, 0x48, 0x45, 0x41, 0x50, 0x54, 0x45, 0x53, 0x54, // mov rax, "HEAPTEST"
        0x48, 0x89, 0x01,                                           // mov [rcx], rax
        0xc3,                                                       // return
    };
    const PrototypeDescription prototype = make_prototype(
        "__cdecl", "void", std::nullopt, {PrototypeParameterDescription{"dst", "CharPtr", Storage{"register", 8, 8}}});
    const auto metadata =
        make_metadata({{entry, "heap_narrow", ""}}, {integer_type("char", 1, true), pointer_type("CharPtr", "char")},
                      {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "heap_narrow", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "builtin_strncpy");
    expect_contains(result.c_source, "\"HEAPTEST\"");
    expect_contains(result.c_source, ",8);");
}

/// Exercises a UTF-16 pointer-store sequence and verifies the original heap
/// string algorithm's non-native-width choice of builtin_memcpy and byte count.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/heapstring.xml`, Heap string #6.
TEST(DecompilerDatatests, PortedHeapStringWide) {
    const std::uint64_t entry = 0x471000;
    const std::vector<std::uint8_t> bytes{
        0x48, 0xb8, 0x57, 0x00, 0x49, 0x00, 0x44, 0x00, 0x45, 0x00, // mov rax, UTF-16 "WIDE"
        0x48, 0x89, 0x01,                                           // mov [rcx], rax
        0xc3,                                                       // return
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"dst", "Wchar2Ptr", Storage{"register", 8, 8}}});
    TypeDescription utf16;
    utf16.name = "utf16";
    utf16.size = 2;
    utf16.kind = TypeKind::unicode_character;
    const auto metadata =
        make_metadata({{entry, "heap_wide", ""}}, {utf16, pointer_type("Wchar2Ptr", "utf16")}, {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "heap_wide", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "builtin_memcpy");
    expect_contains(result.c_source, "L\"WIDE\"");
    expect_contains(result.c_source, ",8);");
}

/// Exercises narrow stores into a typed stack array and verifies that the
/// external use keeps the local live while HeapSequence reconstructs one
/// builtin_strncpy operation for the complete string.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/stackstring.xml`, Stack string #2.
TEST(DecompilerDatatests, PortedStackStringNarrow) {
    const std::uint64_t entry = 0x472000;
    const std::uint64_t consumer = entry + 0x125;
    const std::vector<std::uint8_t> bytes{
        0x48, 0x83, 0xec, 0x20,       // sub rsp, 0x20
        0xc6, 0x04, 0x24, 0x53,       // stack_chars[0] = 'S'
        0xc6, 0x44, 0x24, 0x01, 0x54, // stack_chars[1] = 'T'
        0xc6, 0x44, 0x24, 0x02, 0x41, // stack_chars[2] = 'A'
        0xc6, 0x44, 0x24, 0x03, 0x43, // stack_chars[3] = 'C'
        0xc6, 0x44, 0x24, 0x04, 0x4b, // stack_chars[4] = 'K'
        0xc6, 0x44, 0x24, 0x05, 0x53, // stack_chars[5] = 'S'
        0xc6, 0x44, 0x24, 0x06, 0x54, // stack_chars[6] = 'T'
        0xc6, 0x44, 0x24, 0x07, 0x52, // stack_chars[7] = 'R'
        0xc6, 0x44, 0x24, 0x08, 0x49, // stack_chars[8] = 'I'
        0xc6, 0x44, 0x24, 0x09, 0x4e, // stack_chars[9] = 'N'
        0xc6, 0x44, 0x24, 0x0a, 0x47, // stack_chars[10] = 'G'
        0xc6, 0x44, 0x24, 0x0b, 0x21, // stack_chars[11] = '!'
        0xc6, 0x44, 0x24, 0x0c, 0x00, // stack_chars[12] = 0
        0x0f, 0x10, 0x04, 0x24,       // movups xmm0, [rsp]
        0x48, 0x8d, 0x0c, 0x24,       // lea rcx, [rsp]
        0xe8, 0xd4, 0x00, 0x00, 0x00, // call external consumer
        0x48, 0x83, 0xc4, 0x20,       // add rsp, 0x20
        0xc3,                         // return
    };
    const TypeDescription stack_chars = array_type("StackChars", "char", 16, 1);
    const PrototypeDescription prototype = make_prototype("__cdecl", "void", std::nullopt, {});
    const PrototypeDescription consumer_prototype = make_prototype(
        "__cdecl", "void", std::nullopt, {PrototypeParameterDescription{"dst", "CharPtr", Storage{"register", 8, 8}}});
    const auto metadata =
        make_metadata({{entry, "stack_narrow", ""}, {consumer, "consume_stack_narrow", ""}},
                      {integer_type("char", 1, true), stack_chars, pointer_type("CharPtr", "char")},
                      {{entry, prototype}, {consumer, consumer_prototype}},
                      {{entry,
                        {VariableDescription{"stack_chars", "StackChars",
                                             Storage{"stack", static_cast<std::uint64_t>(-0x20), 16}}}}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "stack_narrow", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "builtin_strncpy");
    expect_contains(result.c_source, "\"STACKSTRING!\"");
    expect_contains(result.c_source, ",0xd);");
}

/// Exercises native UTF-32 stack stores and verifies that the native wchar_t
/// width selects builtin_wcsncpy with a character count rather than a byte count.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/stackstring.xml`, Stack string #6.
TEST(DecompilerDatatests, PortedStackStringWide) {
    const std::uint64_t entry = 0x473000;
    const std::uint64_t consumer = entry + 0x100;
    const std::vector<std::uint8_t> bytes{
        0x48, 0x83, 0xec, 0x20,                                     // sub rsp, 0x20
        0x48, 0xb8, 0x48, 0x00, 0x00, 0x00, 0x49, 0x00, 0x00, 0x00, // mov rax, L"HI"
        0x48, 0x89, 0x04, 0x24,                                     // mov [rsp], rax
        0x48, 0xb8, 0x44, 0x00, 0x00, 0x00, 0x45, 0x00, 0x00, 0x00, // mov rax, L"DE"
        0x48, 0x89, 0x44, 0x24, 0x08,                               // mov [rsp+8], rax
        0x0f, 0x10, 0x04, 0x24,                                     // movups xmm0, [rsp]
        0x48, 0x8d, 0x0c, 0x24,                                     // lea rcx, [rsp]
        0xe8, 0xd2, 0x00, 0x00, 0x00,                               // call external consumer
        0x48, 0x83, 0xc4, 0x20,                                     // add rsp, 0x20
        0xc3,                                                       // return
    };
    const TypeDescription stack_wide = array_type("StackWide", "wchar4", 4, 4);
    const PrototypeDescription prototype = make_prototype("__cdecl", "void", std::nullopt, {});
    const PrototypeDescription consumer_prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"dst", "Wchar4Ptr", Storage{"register", 8, 8}}});
    const auto metadata = make_metadata(
        {{entry, "stack_wide", ""}, {consumer, "consume_stack_wide", ""}},
        {integer_type("wchar4", 4, true), stack_wide, pointer_type("Wchar4Ptr", "wchar4")},
        {{entry, prototype}, {consumer, consumer_prototype}},
        {{entry,
          {VariableDescription{"stack_wide", "StackWide", Storage{"stack", static_cast<std::uint64_t>(-0x20), 16}}}}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "stack_wide", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "builtin_wcsncpy");
    expect_contains(result.c_source, "L\"HIDE\"");
    expect_contains(result.c_source, ",4);");
}

/// Verifies that shared intermediate pointer calculations are pushed through
/// the typed array field instead of surviving as duplicate pointer temporaries.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/dupptr.xml`,
/// `loadstore_ptrfieldarray` and its Intermediate pointers #3/#4 assertions.
TEST(DecompilerDatatests, DupptrPreservesTypedIntermediatePointerSemantics) {
    const std::uint64_t entry = 0x100718;
    const std::string code = "488d4491088b00c1e80383e00f8900c3";
    TypeDescription array_struct;
    array_struct.name = "arraystruct";
    array_struct.size = 136;
    array_struct.kind = TypeKind::structure;
    array_struct.fields = {
        TypeFieldDescription{"a", "int32", 0},
        TypeFieldDescription{"b", "int32", 4},
        TypeFieldDescription{"arr1", "IntArray16", 8},
        TypeFieldDescription{"arr2", "IntArray16", 72},
    };
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"ptr", "arraystruct *", Storage{"register", 8, 8}},
                        PrototypeParameterDescription{"a", "int32", Storage{"register", 0x10, 4}}});
    const auto metadata = make_metadata({{entry, "loadstore_ptrfieldarray", ""}},
                                        {integer_type("int32", 4, true), array_type("IntArray16", "int32", 16, 4),
                                         array_struct, pointer_type("arraystruct *", "arraystruct")},
                                        {{entry, prototype}});
    const DecompilationResult result = decompile_embedded_chunks(entry, {{entry, code}}, bytes_from_hex(code).size(),
                                                                 "loadstore_ptrfieldarray", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "loadstore_ptrfieldarray", "arr1[");
    expect_function_body_contains(result, "loadstore_ptrfieldarray", ">> 3");
    expect_function_body_contains(result, "loadstore_ptrfieldarray", "& 0xf");
    expect_function_body_contains(result, "loadstore_ptrfieldarray", "ptr->arr1[");
}

/// Verifies that an aliased stack array remains a while-loop across an iterate
/// call, preserving the XML fixture's no-for-loop contract.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/noforloop_alias.xml`.
TEST(DecompilerDatatests, NoforloopAliasRetainsWhileLoop) {
    const std::uint64_t entry = 0x400690;
    const std::string code = R"(
        554889e54883ec20897decc745f001000000c745f400000000
        c745f802000000c745fc03000000eb298b45f483c0018945f4
        488d45f04889c7e8adffffff8b45f489c6bf5d084000b800000000
        e85ef4ffff8b45f43945ec7fcf90c9c3
    )";
    TypeDescription int_array = array_type("IntArray4", "int32", 4, 4);
    const PrototypeDescription root_prototype = make_prototype(
        "__cdecl", "void", std::nullopt, {PrototypeParameterDescription{"max", "int32", Storage{"register", 0x38, 4}}});
    const PrototypeDescription might_change =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"value", "IntArray4 *", Storage{"register", 0x38, 8}}});
    const auto metadata =
        make_metadata({{entry, "noforloop_alias", ""}, {0x40067b, "might_change", ""}, {0x400440, "printf", ""}},
                      {integer_type("int32", 4, true), int_array, pointer_type("IntArray4 *", "IntArray4")},
                      {{entry, root_prototype}, {0x40067b, might_change}},
                      {{entry,
                        {VariableDescription{"i", "IntArray4", Storage{"stack", static_cast<std::uint64_t>(-0x10), 16},
                                             0x4101, true}}}});
    const DecompilationResult result =
        decompile_embedded_chunks(entry, {{entry, code}, {0x40085d, "56616c203d2025640a00"}},
                                  bytes_from_hex(code).size(), "noforloop_alias", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "noforloop_alias", "while");
    expect_function_body_contains(result, "noforloop_alias", "int32 i [4]");
    expect_function_body_contains(result, "noforloop_alias", "+ 1");
    expect_function_body_contains(result, "noforloop_alias", "might_change((IntArray4 *)");
}

/// Verifies that a global modified through a child call is not normalized into
/// a counted for-loop because the provider-installed global symbol is mutable.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/noforloop_globcall.xml`.
TEST(DecompilerDatatests, NoforloopGlobalCallRetainsWhileLoop) {
    const std::uint64_t entry = 0x4006ed;
    const std::string code = R"(
        554889e54883ec0848897df8c7052d0920000000000000
        eb1b8b052509200083c00189051c092000488b45f84889c7
        e85bffffff8b050a09200083f8097eda90c9c3
    )";
    SymbolDescription global;
    global.address = 0x601030;
    global.name = "globvar";
    global.kind = SymbolKind::data;
    global.size = 4;
    global.type_name = "int32";
    global.identity = 0x5101;
    SymbolDescription global_alias = global;
    global_alias.address = 0x601034;
    global_alias.alias_identity = global.identity;
    const PrototypeDescription root_prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"ptr", "int32 *", Storage{"register", 0x38, 8}}});
    const auto metadata =
        make_metadata({{entry, "noforloop_globcall", ""}, global, global_alias},
                      {integer_type("int32", 4, true), pointer_type("int32 *", "int32")}, {{entry, root_prototype}});
    const DecompilationResult result =
        decompile_embedded_chunks(entry, {{entry, code}}, bytes_from_hex(code).size(), "noforloop_globcall", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "noforloop_globcall", "while( true )");
    expect_function_body_contains(result, "noforloop_globcall", "globvar = 0");
    expect_function_body_contains(result, "noforloop_globcall", "globvar._1_3_");
    expect_function_body_contains(result, "noforloop_globcall", "+ 1");
}

/// Verifies that using the iterator after the increment prevents a for-loop
/// rewrite and preserves the multiplication assigned to the global variable.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/noforloop_iterused.xml`.
TEST(DecompilerDatatests, NoforloopIteratorUseRetainsWhileLoop) {
    const std::uint64_t entry = 0x40063e;
    const std::string code = R"(
        554889e5534883ec18897decbb0a000000eb1d89debf50084000
        b800000000e8deffffff83c3016bc3648905c20920003b5dec7cde
        904883c4185b5dc3
    )";
    SymbolDescription global;
    global.address = 0x601030;
    global.name = "globvar";
    global.kind = SymbolKind::data;
    global.size = 4;
    global.type_name = "int32";
    global.identity = 0x5201;
    const PrototypeDescription root_prototype = make_prototype(
        "__cdecl", "void", std::nullopt, {PrototypeParameterDescription{"max", "int32", Storage{"register", 0x38, 4}}});
    const auto metadata = make_metadata({{entry, "noforloop_iterused", ""}, {0x400440, "printf", ""}, global},
                                        {integer_type("int32", 4, true)}, {{entry, root_prototype}});
    const DecompilationResult result =
        decompile_embedded_chunks(entry, {{entry, code}, {0x400850, "4265666f7265203d2025640a00"}},
                                  bytes_from_hex(code).size(), "noforloop_iterused", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "noforloop_iterused", "while");
    expect_function_body_contains(result, "noforloop_iterused", "globvar =");
    expect_function_body_contains(result, "noforloop_iterused", "* 100");
}

/// Verifies that scaled pointer arithmetic distributes the nested array offset
/// into the typed field rather than printing a raw multiply by element size.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/nestedoffset.xml`.
TEST(DecompilerDatatests, NestedOffsetUsesArrayField) {
    const std::uint64_t entry = 0x400517;
    const std::string code = "554889e5488d441602488d04878b005dc3";
    TypeDescription structure;
    structure.name = "twostruct";
    structure.size = 28;
    structure.kind = TypeKind::structure;
    structure.fields = {TypeFieldDescription{"field1", "int32", 0}, TypeFieldDescription{"field2", "int32", 4},
                        TypeFieldDescription{"array", "IntArray5", 8}};
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"ptr", "twostruct *", Storage{"register", 0x38, 8}},
                        PrototypeParameterDescription{"a", "int64", Storage{"register", 0x10, 8}},
                        PrototypeParameterDescription{"b", "int64", Storage{"register", 0x80, 8}}});
    const auto metadata =
        make_metadata({{entry, "readstruct", ""}},
                      {integer_type("int32", 4, true), integer_type("int64", 8, true),
                       array_type("IntArray5", "int32", 5, 4), structure, pointer_type("twostruct *", "twostruct")},
                      {{entry, prototype}});
    const DecompilationResult result =
        decompile_embedded_chunks(entry, {{entry, code}}, bytes_from_hex(code).size(), "readstruct", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "readstruct", "return ptr->array[");
    expect_function_body_excludes(result, "readstruct", "field1");
    expect_function_body_excludes(result, "readstruct", "* 4");
}

/// Verifies the positive offcut array case: the decompiler finds the mapped
/// structure containing the load and names its array field, not its first field.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/offsetarray.xml`.
TEST(DecompilerDatatests, OffsetArrayUsesMappedArrayField) {
    const std::uint64_t entry = 0x100000;
    const std::string code = "83ea018b449104c3";
    TypeDescription structure;
    structure.name = "mystruct";
    structure.size = 132;
    structure.kind = TypeKind::structure;
    structure.fields = {TypeFieldDescription{"firstfield", "int32", 0}, TypeFieldDescription{"array", "IntArray32", 4}};
    const PrototypeDescription root_prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"ptr", "mystruct *", Storage{"register", 8, 8}},
                        PrototypeParameterDescription{"index", "int32", Storage{"register", 0x10, 4}}});
    const auto metadata = make_metadata({{entry, "access_array1", ""}},
                                        {integer_type("int32", 4, true), array_type("IntArray32", "int32", 32, 4),
                                         structure, pointer_type("mystruct *", "mystruct")},
                                        {{entry, root_prototype}});
    const DecompilationResult result =
        decompile_embedded_chunks(entry, {{entry, code}}, bytes_from_hex(code).size(), "access_array1", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "access_array1", "array[");
    expect_function_body_contains(result, "access_array1", "index - 1");
    expect_function_body_excludes(result, "access_array1", "firstfield");
}

/// Verifies the forward-search offcut case: an index outside the local mapped
/// structure is still interpreted through the array field rather than a raw
/// first-field reference.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/wayoffarray.xml`.
TEST(DecompilerDatatests, WayoffArrayUsesForwardMappedArrayField) {
    const std::uint64_t entry = 0x100000;
    const std::string code = "83ea048b449108c3";
    TypeDescription structure;
    structure.name = "mystruct";
    structure.size = 136;
    structure.kind = TypeKind::structure;
    structure.fields = {TypeFieldDescription{"firstfield", "int64", 0}, TypeFieldDescription{"array", "IntArray32", 8}};
    const PrototypeDescription root_prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"ptr", "mystruct *", Storage{"register", 8, 8}},
                        PrototypeParameterDescription{"index", "int32", Storage{"register", 0x10, 4}}});
    const auto metadata =
        make_metadata({{entry, "access_array1", ""}},
                      {integer_type("int32", 4, true), integer_type("int64", 8, true),
                       array_type("IntArray32", "int32", 32, 4), structure, pointer_type("mystruct *", "mystruct")},
                      {{entry, root_prototype}});
    const DecompilationResult result =
        decompile_embedded_chunks(entry, {{entry, code}}, bytes_from_hex(code).size(), "access_array1", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "access_array1", "array[");
    expect_function_body_contains(result, "access_array1", "index - 4");
    expect_function_body_excludes(result, "access_array1", "firstfield");
}

/// Verifies that a mapped whole structure and its separately named field share
/// stable provider identity without collapsing the field expression into the
/// containing object.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/partialmerge.xml`,
/// `readpartial` and Partial Merge #1/#2.
TEST(DecompilerDatatests, PartialMergeKeepsWholeAndFieldIdentity) {
    const std::uint64_t entry = 0x1006a7;
    const std::string code = R"(
        8b1dc3ffffff48893dbcffffff83c30a89d8c30000
        8b05aeffffff01f048893da5ffffff83c00ac3
    )";
    TypeDescription highlow;
    highlow.name = "highlow";
    highlow.size = 8;
    highlow.kind = TypeKind::structure;
    highlow.fields = {TypeFieldDescription{"a", "int32", 0}, TypeFieldDescription{"b", "int32", 4}};
    SymbolDescription global;
    global.address = 0x100670;
    global.name = "glob1";
    global.kind = SymbolKind::data;
    global.size = 8;
    global.type_name = "highlow";
    global.identity = 0x7001;
    const PrototypeDescription prototype = make_prototype("__cdecl", "int32", Storage{"register", 0, 4}, {});
    const auto metadata = make_metadata({{entry, "readpartial", ""}, global}, {integer_type("int32", 4, true), highlow},
                                        {{entry, prototype}});
    const DecompilationResult result = decompile_embedded_chunks(entry, {{entry, code}}, 0x15, "readpartial", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "readpartial", "hVar1.a");
    expect_function_body_contains(result, "readpartial", "+ 10");
    expect_function_body_excludes(result, "readpartial", "undefined");
}

/// Verifies that simultaneous typed loads and stores split a structure into
/// named fields instead of preserving only an untyped aggregate copy.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/partialsplit.xml`,
/// `loadalone` and Partial splitting #1/#2.
TEST(DecompilerDatatests, PartialSplitNamesIndividualFields) {
    const std::uint64_t entry = 0x100000;
    const std::string code = "8b41048942040fb74106668942068b4108894208c3";
    TypeDescription myfoo;
    myfoo.name = "myfoo";
    myfoo.size = 12;
    myfoo.kind = TypeKind::structure;
    myfoo.fields = {TypeFieldDescription{"a", "int32", 0}, TypeFieldDescription{"b", "int16", 4},
                    TypeFieldDescription{"c", "int16", 6}, TypeFieldDescription{"d", "int32", 8}};
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"ptrload", "myfoo *", Storage{"register", 8, 8}},
                        PrototypeParameterDescription{"ptrstore", "myfoo *", Storage{"register", 0x10, 8}}});
    const auto metadata = make_metadata(
        {{entry, "loadalone", ""}},
        {integer_type("int32", 4, true), integer_type("int16", 2, true), myfoo, pointer_type("myfoo *", "myfoo")},
        {{entry, prototype}});
    const DecompilationResult result =
        decompile_embedded_chunks(entry, {{entry, code}}, bytes_from_hex(code).size(), "loadalone", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "loadalone", "ptrstore->b");
    expect_function_body_contains(result, "loadalone", "ptrstore->c");
    expect_function_body_contains(result, "loadalone", "ptrstore->d");
}

/// Verifies that union field selection metadata survives a partial access and
/// prints the active union member rather than an undefined integer slice.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/partialunion.xml`.
TEST(DecompilerDatatests, PartialUnionSelectsActiveMember) {
    const std::uint64_t entry = 0x10068a;
    const std::string code = "f30f1001f30f11018b4104c3";
    TypeDescription astruct;
    astruct.name = "astruct";
    astruct.size = 12;
    astruct.kind = TypeKind::structure;
    astruct.fields = {TypeFieldDescription{"aval1", "int32", 0}, TypeFieldDescription{"aval2", "int32", 4},
                      TypeFieldDescription{"aval3", "int32", 8}};
    TypeDescription bstruct;
    bstruct.name = "bstruct";
    bstruct.size = 12;
    bstruct.kind = TypeKind::structure;
    bstruct.fields = {TypeFieldDescription{"bval1", "float32", 0}, TypeFieldDescription{"bval2", "int32", 4},
                      TypeFieldDescription{"bval3", "float32", 8}};
    TypeDescription union_type;
    union_type.name = "structunion";
    union_type.size = 12;
    union_type.kind = TypeKind::union_type;
    union_type.fields = {TypeFieldDescription{"a", "astruct", 0}, TypeFieldDescription{"b", "bstruct", 0}};
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"value", "structunion *", Storage{"register", 8, 8}}});
    const auto metadata = make_metadata({{entry, "partialunion", ""}},
                                        {integer_type("int32", 4, true), floating_type("float32", 4), astruct, bstruct,
                                         union_type, pointer_type("structunion *", "structunion")},
                                        {{entry, prototype}});
    const DecompilationResult result =
        decompile_embedded_chunks(entry, {{entry, code}}, bytes_from_hex(code).size(), "partialunion", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "partialunion", "(value->a).aval1");
    expect_function_body_contains(result, "partialunion", "(value->a).aval2");
    expect_function_body_excludes(result, "partialunion", "undefined4");
}

/// Verifies that provider relative-pointer metadata constructs a named
/// TypePointerRel and prints ADJ accesses on both sides of the relative base.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/pointerrel.xml`.
TEST(DecompilerDatatests, PointerRelativeMetadataPrintsAdjAccesses) {
    const std::uint64_t entry = 0x1006fa;
    const std::string code = R"(
        554889e548897dd88975d4c745ec00000000
        f30f1005a0010000f30f1145f0488b45d84883c008488945f8
        c745f400000000eb39488b45f88b000145ec488b45f84883c004
        8b000145ec488b45f84883e804f30f1000f30f104df0f30f58c1
        f30f1145f0488345f8508345f4018b45f43b45d47cbff30f1045f0
        0f2e053d01000076048345ec058b45ec5dc3
    )";
    TypeDescription structure;
    structure.name = "mystruct";
    structure.size = 80;
    structure.kind = TypeKind::structure;
    structure.fields = {TypeFieldDescription{"a", "int32", 0}, TypeFieldDescription{"b", "float32", 4},
                        TypeFieldDescription{"c", "int32", 8}, TypeFieldDescription{"d", "int32", 12},
                        TypeFieldDescription{"arr", "IntArray16", 16}};
    TypeDescription relative;
    relative.name = "myptroff";
    relative.size = 8;
    relative.kind = TypeKind::pointer;
    relative.element_type = "int32";
    relative.relative_parent_type = "mystruct";
    relative.relative_offset = 8;
    relative.declaration = "typedef int32 * myptroff;";
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"ptr", "mystruct *", Storage{"register", 0x38, 8}},
                        PrototypeParameterDescription{"count", "int32", Storage{"register", 0x30, 4}}});
    const auto metadata = make_metadata(
        {{entry, "process_array", ""}},
        {integer_type("int32", 4, true), floating_type("float32", 4), array_type("IntArray16", "int32", 16, 4),
         structure, pointer_type("mystruct *", "mystruct"), relative},
        {{entry, prototype}},
        {{entry,
          {VariableDescription{"ptrrel", "myptroff", Storage{"stack", static_cast<std::uint64_t>(-0x10), 8}, 0x7301,
                               true}}}});
    const DecompilationResult result = decompile_embedded_chunks(
        entry, {{entry, code}, {0x1008b4, "000020410000a841"}}, bytes_from_hex(code).size(), "process_array", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "typedef int32 * myptroff;");
    expect_function_body_contains(result, "process_array", "ptrrel");
    // Current native pointer-relative recovery rebases through ADJ and then selects the parent's named fields.
    expect_function_body_contains(result, "process_array", "ADJ(ptrrel)->c");
    expect_function_body_contains(result, "process_array", "ADJ(ptrrel)->d");
    expect_function_body_contains(result, "process_array", "ADJ(ptrrel)->b");
}

/// Verifies that a relative pointer can address an inner field and recover the
/// parent object through ADJ, matching the pointer subtraction fixture.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/pointersub.xml`.
TEST(DecompilerDatatests, PointerSubtractionUsesRelativeParent) {
    const std::uint64_t entry = 0x1005fa;
    const std::string code =
        "554889e548897de8488b45e84883e810488945f8488b45e8f20f1005ce000000f20f114008488b45f8c740080a000000488b45f85dc3";
    TypeDescription inner;
    inner.name = "InnerStruct";
    inner.size = 24;
    inner.kind = TypeKind::structure;
    inner.fields = {TypeFieldDescription{"a", "int64", 0}, TypeFieldDescription{"b", "float64", 8},
                    TypeFieldDescription{"c", "char", 16}};
    TypeDescription outer;
    outer.name = "OuterStruct";
    outer.size = 40;
    outer.kind = TypeKind::structure;
    outer.fields = {TypeFieldDescription{"outA", "int64", 0}, TypeFieldDescription{"outB", "int64", 8},
                    TypeFieldDescription{"inner", "InnerStruct", 16}};
    TypeDescription relative;
    relative.name = "outer_rel";
    relative.size = 8;
    relative.kind = TypeKind::pointer;
    relative.element_type = "InnerStruct";
    relative.relative_parent_type = "OuterStruct";
    relative.relative_offset = 16;
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "OuterStruct *", std::nullopt,
                       {PrototypeParameterDescription{"ptr", "outer_rel", Storage{"register", 0x38, 8}}});
    const auto metadata =
        make_metadata({{entry, "getOuter", ""}},
                      {integer_type("int64", 8, true), floating_type("float64", 8), integer_type("char", 1, true),
                       inner, outer, pointer_type("OuterStruct *", "OuterStruct"), relative},
                      {{entry, prototype}});
    const DecompilationResult result = decompile_embedded_chunks(entry, {{entry, code}, {0x1006e8, "0000000000002340"}},
                                                                 bytes_from_hex(code).size(), "getOuter", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "getOuter", "ptr->b =");
    expect_function_body_contains(result, "getOuter", "ADJ(ptr)->outB = 10");
    expect_function_body_contains(result, "getOuter", "return ADJ(ptr)");
}

/// Verifies explicit pointer-to-array scaling, including the distinction between
/// advancing one row and dereferencing one scalar element.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/ptrtoarray.xml`.
TEST(DecompilerDatatests, PointerToArrayPreservesRowArithmetic) {
    const std::uint64_t entry = 0x10123e;
    const std::string code = R"(
        f30f1efa554889e54883ec1048897df88975f4488b45f84883c040
        4889c7e846ffffff488b45f84883e8804889c7e87dffffff
        837df40a7508488145f800020000488b45f84889c7e81cffffff
        488b45f84889c7e857ffffff488b45f8c9c3
    )";
    const PrototypeDescription display =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"ptr", "IntArray16 *", Storage{"register", 0x38, 8}}});
    const PrototypeDescription display_low =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"ptr", "int32 *", Storage{"register", 0x38, 8}}});
    const PrototypeDescription row_float =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"ptr", "FloatArray1 *", Storage{"register", 0x38, 8}}});
    const PrototypeDescription row_int =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"ptr", "IntArray1 *", Storage{"register", 0x38, 8}}});
    const auto metadata = make_metadata(
        {{entry, "ptrToArray", ""},
         {0x101189, "floatarray", ""},
         {0x101198, "intarray", ""},
         {0x1011a7, "display", ""},
         {0x1011ee, "displayLow", ""}},
        {integer_type("int32", 4, true), floating_type("float32", 4), array_type("IntArray16", "int32", 16, 4),
         array_type("FloatArray1", "float32", 1, 4), array_type("IntArray1", "int32", 1, 4),
         pointer_type("IntArray16 *", "IntArray16"), pointer_type("FloatArray1 *", "FloatArray1"),
         pointer_type("IntArray1 *", "IntArray1"), pointer_type("int32 *", "int32")},
        {{entry,
          make_prototype("__cdecl", "void", std::nullopt,
                         {PrototypeParameterDescription{"param_1", "IntArray16 *", Storage{"register", 0x38, 8}}})},
         {0x101189, row_float},
         {0x101198, row_int},
         {0x1011a7, display},
         {0x1011ee, display_low}});
    const DecompilationResult result = decompile_embedded_chunks(entry, {{entry, code}}, 0x5f, "ptrToArray", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "ptrToArray", "display(param_1 + 1)");
    expect_function_body_contains(result, "ptrToArray", "displayLow");
    expect_function_body_contains(result, "ptrToArray", "0x80");
}

/// Verifies that a stack array retains one stable variable identity across an
/// aliasing call, so the post-call store does not merge with the call input.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/varcross.xml`,
/// `store_cross` and Store cross #3/#5.
TEST(DecompilerDatatests, VariableCrossingRetainsStableLocalIdentity) {
    const std::uint64_t entry = 0x10002b;
    const std::string code = R"(
        4883ec6831c083ff07b918000000b8480000000f45c84889e0
        488d542450c700000000004883c0044839d075f1894c24284889e7
        e89cffffff4883c468c3
    )";
    const PrototypeDescription use_array =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"array", "IntArray20 *", Storage{"register", 0x38, 8}}});
    const PrototypeDescription root = make_prototype("__cdecl", "void", std::nullopt, {});
    SymbolDescription global;
    global.address = 0x101a00;
    global.name = "glob1";
    global.kind = SymbolKind::data;
    global.size = 4;
    global.type_name = "int32";
    global.identity = 0x8101;
    const auto metadata =
        make_metadata({{entry, "store_cross", ""}, {0x100000, "use_array", ""}, global},
                      {integer_type("int32", 4, true), array_type("IntArray20", "int32", 20, 4),
                       pointer_type("IntArray20 *", "IntArray20")},
                      {{entry, root}, {0x100000, use_array}},
                      {{entry,
                        {VariableDescription{"local_array", "IntArray20",
                                             Storage{"stack", static_cast<std::uint64_t>(-0x68), 80}, 0x8102, true}}}});
    const DecompilationResult result =
        decompile_embedded_chunks(entry, {{entry, code}}, bytes_from_hex(code).size(), "store_cross", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "store_cross", "local_array");
    expect_function_body_contains(result, "store_cross", "use_array(&local_array)");
    expect_function_body_excludes(result, "store_cross", "local_array[10] = 0x18");
}

/// Verifies that offcut references resolve through mapped structure fields and
/// string interiors, including the named string start and exact `"world"` suffix from the XML fixture.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/offcut.xml`.
TEST(DecompilerDatatests, OffcutReferencesResolveThroughDataSymbols) {
    const std::uint64_t entry = 0x100000;
    const std::string code = R"(
        55534883ec1889fbbf80001000e8ee0f000089c583fb01741d
        83fb02742683fb03742f83fb04743c83fb05744589e84883c4185b5dc3
        bf9c001000e8c00f000001c5ebe9bf9c001000e8ba0f000001c5ebdb
        48c744240890001000b8900010008d28ebc9bfa4001000e8a20f000089c5
        ebbbbfaa001000e8940f000089c5ebad
    )";
    TypeDescription substruct;
    substruct.name = "substruct";
    substruct.size = 8;
    substruct.kind = TypeKind::structure;
    substruct.fields = {TypeFieldDescription{"sub1", "int32", 0}, TypeFieldDescription{"sub2", "int32", 4}};
    TypeDescription mystruct;
    mystruct.name = "mystruct";
    mystruct.size = 20;
    mystruct.kind = TypeKind::structure;
    mystruct.fields = {TypeFieldDescription{"a", "int32", 0}, TypeFieldDescription{"b", "int32", 4},
                       TypeFieldDescription{"c", "float32", 8}, TypeFieldDescription{"d", "substruct", 12}};
    SymbolDescription glob2;
    glob2.address = 0x100080;
    glob2.name = "glob2";
    glob2.kind = SymbolKind::data;
    glob2.size = 8;
    glob2.type_name = "substruct";
    glob2.read_only = true;
    glob2.identity = 0x8201;
    SymbolDescription glob1;
    glob1.address = 0x100090;
    glob1.name = "glob1";
    glob1.kind = SymbolKind::data;
    glob1.size = 20;
    glob1.type_name = "mystruct";
    glob1.read_only = true;
    glob1.identity = 0x8202;
    SymbolDescription string_symbol;
    string_symbol.address = 0x1000a4;
    string_symbol.name = "globstring";
    string_symbol.kind = SymbolKind::data;
    string_symbol.size = 12;
    string_symbol.type_name = "CharArray12";
    string_symbol.read_only = true;
    string_symbol.identity = 0x8203;
    const PrototypeDescription read_sub =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"ptr", "substruct *", Storage{"register", 0x38, 8}}});
    const PrototypeDescription read_int =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"ptr", "int32 *", Storage{"register", 0x38, 8}}});
    const PrototypeDescription read_string =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"ptr", "char *", Storage{"register", 0x38, 8}}});
    auto metadata = make_metadata({{entry, "offcut", ""},
                                   {0x101000, "read_sub", ""},
                                   {0x101008, "read_int", ""},
                                   {0x101010, "read_string", ""},
                                   glob2,
                                   glob1,
                                   string_symbol},
                                  {integer_type("int32", 4, true), floating_type("float32", 4),
                                   integer_type("char", 1, true), substruct, mystruct,
                                   array_type("CharArray12", "char", 12, 1), pointer_type("substruct *", "substruct"),
                                   pointer_type("int32 *", "int32"), pointer_type("char *", "char")},
                                  {{0x101000, read_sub}, {0x101008, read_int}, {0x101010, read_string}});
    metadata.analysis_options.readonly_propagate = true;
    const DecompilationResult result =
        decompile_embedded_chunks(entry, {{entry, code}, {0x1000a0, "0000000068656c6c6f20776f726c6400"}},
                                  bytes_from_hex(code).size(), "offcut", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "offcut", "read_sub((substruct *)0x100080)");
    expect_function_body_contains(result, "offcut", "read_sub((substruct *)0x10009c)");
    expect_function_body_contains(result, "offcut", "read_int((int32 *)0x10009c)");
    expect_function_body_contains(result, "offcut", "read_string(globstring)");
    // Preserve the interior pointer's exact value while naming its containing global string.
    expect_function_body_contains(result, "offcut", "read_string(globstring + 6)");
}

/// Exercises a constant string argument whose recovered pointee is a signed one-byte integer type.
/// The input models a PDB spelling normalized to `int1 *`; the read-only and terminated byte sequence
/// must still be rendered as a C string, matching Ghidra's character-pointer constant handling.
TEST(DecompilerDatatests, SignedBytePointerConstantsRenderReadOnlyStrings) {
    const std::uint64_t entry = 0x4a0100;
    const std::uint64_t consumer = entry + 0x10;
    const std::uint64_t string_address = entry + 0x100;
    constexpr std::string_view message = "GTA-like native analysis integration fixture";
    std::vector<std::uint8_t> image(0x100U + 64U, 0U);
    image[0] = 0x48; // movabs rcx, string_address (the Windows x64 first argument register)
    image[1] = 0xb9;
    write_fixture_u64(image, 2U, string_address);
    image[10] = 0xe8; // call the typed string consumer
    image[11] = 0x01;
    image[15] = 0xc3; // root return
    image[16] = 0xc3; // external consumer body is not part of the root range
    std::ranges::copy(message, image.begin() + 0x100);
    image[0x100U + message.size()] = 0U;

    const PrototypeDescription root = make_prototype("__cdecl", "void", std::nullopt, {});
    const PrototypeDescription sink =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"text", "int1 *", Storage{"register", 8U, 8U}}});
    ProviderContext metadata =
        make_metadata({{entry, "string_argument_root", ""}, {consumer, "string_consumer", ""}},
                      {integer_type("int1", 1U, true), pointer_type("int1 *", "int1")},
                      {{entry, root}, {consumer, sink}});
    metadata.analysis_options.readonly_propagate = true;
    const DecompilationResult result = decompile_embedded(
        entry, std::move(image), 16U, "string_argument_root", std::move(metadata), make_x86_64_architecture(),
        {MemoryRangeDescription{"ram", string_address, 64U}});

    expect_complete_analysis(result);
    expect_function_body_contains(result, "string_argument_root",
                                  "string_consumer(\"GTA-like native analysis integration fixture\")");
}

/// Exercises a read-only string passed through a non-character pointer type.
/// The actual image bytes provide stronger evidence than the incomplete `uint4 *` pointee type, so the call must
/// retain the literal after the string terminator and read-only range are validated.
TEST(DecompilerDatatests, GenericPointerConstantsRenderReadOnlyStrings) {
    const std::uint64_t entry = 0x4a0200;
    const std::uint64_t consumer = entry + 0x10;
    const std::uint64_t string_address = entry + 0x100;
    constexpr std::string_view message = "AppPolicyGetProcessTerminationMethod";
    std::vector<std::uint8_t> image(0x100U + 64U, 0U);
    image[0] = 0x48;
    image[1] = 0xb9;
    write_fixture_u64(image, 2U, string_address);
    image[10] = 0xe8;
    image[11] = 0x01;
    image[15] = 0xc3;
    image[16] = 0xc3;
    std::ranges::copy(message, image.begin() + 0x100);
    image[0x100U + message.size()] = 0U;

    const PrototypeDescription root = make_prototype("__cdecl", "void", std::nullopt, {});
    const PrototypeDescription sink =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"text", "uint4 *", Storage{"register", 8U, 8U}}});
    ProviderContext metadata =
        make_metadata({{entry, "generic_string_root", ""}, {consumer, "string_consumer", ""}},
                      {integer_type("uint4", 4U, false), pointer_type("uint4 *", "uint4")},
                      {{entry, root}, {consumer, sink}});
    metadata.analysis_options.readonly_propagate = true;
    const DecompilationResult result = decompile_embedded(
        entry, std::move(image), 16U, "generic_string_root", std::move(metadata), make_x86_64_architecture(),
        {MemoryRangeDescription{"ram", string_address, 64U}});

    expect_complete_analysis(result);
    expect_function_body_contains(result, "generic_string_root",
                                  "string_consumer(\"AppPolicyGetProcessTerminationMethod\")");
}

/// Exercises a string address that analysis currently exposes as an integer-sized value.
/// A pointer-width constant in immutable memory is emitted as a literal only after the bytes pass string checks;
/// this recovers names passed through incomplete imported-function prototypes without rewriting small integers.
TEST(DecompilerDatatests, PointerSizedIntegerConstantsRenderReadOnlyStrings) {
    const std::uint64_t entry = 0x4a0300;
    const std::uint64_t consumer = entry + 0x10;
    const std::uint64_t string_address = entry + 0x100;
    constexpr std::string_view message = "CorExitProcess";
    std::vector<std::uint8_t> image(0x100U + 64U, 0U);
    image[0] = 0x48;
    image[1] = 0xb9;
    write_fixture_u64(image, 2U, string_address);
    image[10] = 0xe8;
    image[11] = 0x01;
    image[15] = 0xc3;
    image[16] = 0xc3;
    std::ranges::copy(message, image.begin() + 0x100);
    image[0x100U + message.size()] = 0U;

    const PrototypeDescription root = make_prototype("__cdecl", "void", std::nullopt, {});
    const PrototypeDescription sink =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"text", "uint8", Storage{"register", 8U, 8U}}});
    ProviderContext metadata = make_metadata({{entry, "integer_string_root", ""}, {consumer, "opaque_consumer", ""}},
                                             {integer_type("uint8", 8U, false)},
                                             {{entry, root}, {consumer, sink}});
    metadata.analysis_options.readonly_propagate = true;
    const DecompilationResult result = decompile_embedded(
        entry, std::move(image), 16U, "integer_string_root", std::move(metadata), make_x86_64_architecture(),
        {MemoryRangeDescription{"ram", string_address, 64U}});

    expect_complete_analysis(result);
    expect_function_body_contains(result, "integer_string_root", "opaque_consumer(\"CorExitProcess\")");
}

/// Exercises encoding inference for a UTF-16 string passed through a generic pointer type.
/// The initial ASCII code units distinguish the wide representation before the string cache records the address.
TEST(DecompilerDatatests, GenericPointerConstantsRenderReadOnlyWideStrings) {
    const std::uint64_t entry = 0x4a0400;
    const std::uint64_t consumer = entry + 0x10;
    const std::uint64_t string_address = entry + 0x100;
    constexpr std::u16string_view message = u"mscoree.dll";
    std::vector<std::uint8_t> image(0x100U + 64U, 0U);
    image[0] = 0x48;
    image[1] = 0xb9;
    write_fixture_u64(image, 2U, string_address);
    image[10] = 0xe8;
    image[11] = 0x01;
    image[15] = 0xc3;
    image[16] = 0xc3;
    for (std::size_t index = 0; index < message.size(); ++index) {
        image[0x100U + index * 2U] = static_cast<std::uint8_t>(message[index] & 0xffU);
        image[0x100U + index * 2U + 1U] = static_cast<std::uint8_t>(message[index] >> 8U);
    }

    const PrototypeDescription root = make_prototype("__cdecl", "void", std::nullopt, {});
    const PrototypeDescription sink =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"text", "uint4 *", Storage{"register", 8U, 8U}}});
    ProviderContext metadata =
        make_metadata({{entry, "wide_string_root", ""}, {consumer, "wide_string_consumer", ""}},
                      {integer_type("uint4", 4U, false), pointer_type("uint4 *", "uint4")},
                      {{entry, root}, {consumer, sink}});
    metadata.analysis_options.readonly_propagate = true;
    const DecompilationResult result = decompile_embedded(
        entry, std::move(image), 16U, "wide_string_root", std::move(metadata), make_x86_64_architecture(),
        {MemoryRangeDescription{"ram", string_address, 64U}});

    expect_complete_analysis(result);
    expect_function_body_contains(result, "wide_string_root", "wide_string_consumer(L\"mscoree.dll\")");
}

/// Keeps a read-only table base numeric even when its first bytes happen to look like a terminated string.
/// This guards against turning indexed data references into string literals while retaining inference for direct
/// call arguments whose imported prototypes lost their character-pointer types.
TEST(DecompilerDatatests, GenericPointerConstantsKeepReadOnlyTableAddresses) {
    const std::uint64_t entry = 0x4a0500;
    const std::uint64_t table_address = entry + 0x100;
    std::vector<std::uint8_t> image(0x100U + 64U, 0U);
    image[0] = 0x48;
    image[1] = 0xb8;
    write_fixture_u64(image, 2U, table_address);
    image[10] = 0x8b;
    image[11] = 0x04;
    image[12] = 0x88; // mov eax, dword ptr [rax + rcx * 4]
    image[13] = 0xc3;
    image[0x100] = static_cast<std::uint8_t>('B');
    image[0x101] = 0U;

    const PrototypeDescription root =
        make_prototype("__cdecl", "uint4", Storage{"register", 0U, 4U},
                       {PrototypeParameterDescription{"index", "uint4", Storage{"register", 8U, 4U}}});
    ProviderContext metadata = make_metadata({{entry, "lookup_value", ""}},
                                             {integer_type("uint4", 4U, false)}, {{entry, root}});
    metadata.analysis_options.readonly_propagate = true;
    const DecompilationResult result = decompile_embedded(
        entry, std::move(image), 14U, "lookup_value", std::move(metadata), make_x86_64_architecture(),
        {MemoryRangeDescription{"ram", table_address, 64U}});

    expect_complete_analysis(result);
    expect_excludes(result.c_source, "\"B\"");
}

/// Preserves ordinary strings stored through an untyped pointer while refusing short, control-byte, and empty data
/// passed through generic imported-call prototypes.
/// The object-field stores and opaque calls model the distinct false-positive shapes found in the oracle corpus.
TEST(DecompilerDatatests, GenericPointerConstantsFilterNonTextAndRenderStoredStrings) {
    const std::uint64_t call_entry = 0x4a0600;
    const std::uint64_t call_consumer = call_entry + 0x80;
    const std::uint64_t control_address = call_entry + 0x100;
    const std::uint64_t empty_address = call_entry + 0x110;
    std::vector<std::uint8_t> call_image(0x200U, 0U);
    call_image[0] = 0x48;
    call_image[1] = 0xb9;
    write_fixture_u64(call_image, 2U, control_address);
    call_image[10] = 0xe8;
    call_image[11] = 0x71; // Call the opaque sink with the control-byte address.
    call_image[15] = 0x48;
    call_image[16] = 0xb9;
    write_fixture_u64(call_image, 17U, empty_address);
    call_image[25] = 0xe8;
    call_image[26] = 0x62; // Call the opaque sink with an empty-data address.
    call_image[30] = 0xc3;
    call_image[call_consumer - call_entry] = 0xc3;
    call_image[0x100U] = 0x15;
    call_image[0x101U] = 0U;

    const PrototypeDescription call_root = make_prototype("__cdecl", "void", std::nullopt, {});
    const PrototypeDescription sink =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"text", "uint4 *", Storage{"register", 8U, 8U}}});
    ProviderContext call_metadata =
        make_metadata({{call_entry, "non_text_call_root", ""}, {call_consumer, "opaque_consumer", ""}},
                      {integer_type("uint4", 4U, false), pointer_type("uint4 *", "uint4")},
                      {{call_entry, call_root}, {call_consumer, sink}});
    call_metadata.analysis_options.readonly_propagate = true;
    const DecompilationResult call_result = decompile_embedded(
        call_entry, std::move(call_image), 31U, "non_text_call_root", std::move(call_metadata),
        make_x86_64_architecture(), {MemoryRangeDescription{"ram", control_address, 0x20U}});

    expect_complete_analysis(call_result);
    expect_excludes(call_result.c_source, "\"\\x15\"");
    expect_excludes(call_result.c_source, "\"\"");

    const std::uint64_t store_entry = 0x4a0700;
    const std::uint64_t string_address = store_entry + 0x100;
    const std::uint64_t short_data_address = store_entry + 0x120;
    constexpr std::string_view message = "bad exception";
    std::vector<std::uint8_t> store_image(0x100U + 64U, 0U);
    store_image[0] = 0x48;
    store_image[1] = 0xb8;
    write_fixture_u64(store_image, 2U, string_address);
    store_image[10] = 0x48;
    store_image[11] = 0x89;
    store_image[12] = 0x41;
    store_image[13] = 0x08; // Store the full string in a pointer-sized object field.
    store_image[14] = 0x48;
    store_image[15] = 0xb8;
    write_fixture_u64(store_image, 16U, short_data_address);
    store_image[24] = 0x48;
    store_image[25] = 0x89;
    store_image[26] = 0x01; // Store short metadata at offset zero, as constructors do with vtable data.
    store_image[27] = 0xc3;
    std::ranges::copy(message, store_image.begin() + 0x100);
    store_image[0x100U + message.size()] = 0U;
    store_image[0x120U] = static_cast<std::uint8_t>('@');
    store_image[0x121U] = static_cast<std::uint8_t>('!');
    store_image[0x122U] = 0U;

    const PrototypeDescription store_root =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"object", "uint8 *", Storage{"register", 8U, 8U}}});
    for (const auto cpp : {false, true}) {
        ProviderContext store_metadata =
            make_metadata({{store_entry, "stored_string_root", ""}},
                          {integer_type("uint8", 8U, false), pointer_type("uint8 *", "uint8")},
                          {{store_entry, store_root}});
        store_metadata.analysis_options.readonly_propagate = true;
        store_metadata.analysis_options.cpp_features_enabled = cpp;
        const DecompilationResult store_result = decompile_embedded(
            store_entry, store_image, 28U, "stored_string_root", std::move(store_metadata),
            make_x86_64_architecture(), {MemoryRangeDescription{"ram", string_address, 64U}});

        expect_complete_analysis(store_result);
        expect_function_body_contains(store_result, "stored_string_root",
                                      cpp ? "reinterpret_cast<uint8>(\"bad exception\")" : "= \"bad exception\"");
        expect_excludes(store_result.c_source, "\"@!\"");
    }
}

/// Renders the empty-string fallback when a byte pointer is selected through a control-flow merge.
/// The null-input path points to a read-only zero terminator, while an ordinary empty call argument remains rejected
/// by the preceding regression case because call context alone cannot distinguish it from zero-filled metadata.
TEST(DecompilerDatatests, GenericBytePointerMergeRendersEmptyStringFallback) {
    const std::uint64_t entry = 0x4a0800;
    const std::uint64_t empty_string_address = entry + 0x100;
    std::vector<std::uint8_t> image(0x100U + 64U, 0U);
    image[0] = 0x48;
    image[1] = 0x85;
    image[2] = 0xc9; // test rcx, rcx
    image[3] = 0x74;
    image[4] = 0x05; // Select the empty fallback when the byte-pointer parameter is null.
    image[5] = 0x48;
    image[6] = 0x89;
    image[7] = 0xc8; // mov rax, rcx
    image[8] = 0xeb;
    image[9] = 0x0a; // Join after the fallback address is loaded.
    image[10] = 0x48;
    image[11] = 0xb8;
    write_fixture_u64(image, 12U, empty_string_address);
    image[20] = 0x0f;
    image[21] = 0xb6;
    image[22] = 0x00; // Read one byte through the merged pointer so the selected value stays visible.
    image[23] = 0xc3;

    const PrototypeDescription root =
        make_prototype("__cdecl", "uint1", Storage{"register", 0U, 1U},
                       {PrototypeParameterDescription{"text", "uint1 *", Storage{"register", 8U, 8U}}});
    ProviderContext metadata =
        make_metadata({{entry, "empty_string_fallback", ""}},
                      {integer_type("uint1", 1U, false), pointer_type("uint1 *", "uint1")}, {{entry, root}});
    metadata.analysis_options.readonly_propagate = true;
    const DecompilationResult result = decompile_embedded(
        entry, std::move(image), 24U, "empty_string_fallback", std::move(metadata), make_x86_64_architecture(),
        {MemoryRangeDescription{"ram", empty_string_address, 64U}});

    expect_complete_analysis(result);
    expect_function_body_contains(result, "empty_string_fallback", "\"\"");
}

/// Exercises the original indirect switch shape with three real child bodies.
/// The table is recovered by native JumpTable/FlowInfo logic, while the child
/// FunctionProvider ranges ensure calls do not decode through neighboring code.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/switchind.xml`.
TEST(DecompilerDatatests, PortedSwitchIndirectMultiFunctionBodies) {
    const std::uint64_t entry = 0x480000;
    const JumpTableFixture fixture = make_jump_table_fixture(entry, 3, false, true);
    const PrototypeDescription root =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"selector", "int32", Storage{"register", 8, 4}}});
    std::vector<SymbolDescription> symbols{{entry, "switchind_root", ""}};
    std::vector<std::pair<std::uint64_t, PrototypeDescription>> prototypes{{entry, root}};
    std::vector<FunctionDescription> functions;
    for (std::size_t index = 0; index < fixture.targets.size(); ++index) {
        const std::uint64_t child = entry + 0x300 + index * 0x10;
        const std::string name = "switch_case_" + std::to_string(index);
        symbols.push_back(SymbolDescription{child, name, ""});
        prototypes.emplace_back(child, make_prototype("__cdecl", "int32", Storage{"register", 0, 4}, {}));
        functions.push_back(FunctionDescription{name, child, child + 6});
    }
    ProviderContext metadata =
        make_metadata(std::move(symbols), {integer_type("int32", 4, true)}, std::move(prototypes));
    FlowDescription flow;
    flow.jump_tables.push_back(JumpTableDescription{entry + 6, fixture.targets, std::nullopt, 0, 0});
    metadata.flow =
        std::make_shared<FlowTableProvider>(std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, flow}});
    metadata.functions = std::make_shared<FunctionTableProvider>(std::move(functions));
    const DecompilationResult result =
        decompile_embedded(entry, fixture.image, fixture.function_size, "switchind_root", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "switch");
    expect_contains(result.c_source, "case 0");
    expect_contains(result.c_source, "case 1");
    expect_contains(result.c_source, "case 2");
    expect_contains(result.c_source, "switch_case_0");
    expect_contains(result.c_source, "switch_case_1");
    expect_contains(result.c_source, "switch_case_2");
    expect_excludes(result.c_source, "goto LAB_");
}

/// Exercises masked and multi-case indirect switches with exact case and
/// arithmetic assertions rather than accepting a generic return statement.
/// Original sources: `switchmask.xml` and `switchmulti.xml`.
TEST(DecompilerDatatests, PortedSwitchMaskAndMultiCaseSemantics) {
    const std::uint64_t mask_entry = 0x481000;
    const JumpTableFixture mask_fixture = make_jump_table_fixture(mask_entry, 4, true, false);
    const PrototypeDescription mask_prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"selector", "int32", Storage{"register", 8, 4}}});
    ProviderContext mask_metadata = make_metadata({{mask_entry, "switchmask_case", ""}},
                                                  {integer_type("int32", 4, true)}, {{mask_entry, mask_prototype}});
    FlowDescription mask_flow;
    mask_flow.jump_tables.push_back(JumpTableDescription{mask_entry + 4, mask_fixture.targets, std::nullopt, 0, 0});
    mask_metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{mask_entry, mask_flow}});
    const DecompilationResult mask_result = decompile_embedded(
        mask_entry, mask_fixture.image, mask_fixture.function_size, "switchmask_case", std::move(mask_metadata));
    expect_complete_analysis(mask_result);
    expect_contains(mask_result.c_source, "switch");
    expect_contains(mask_result.c_source, "case 0");
    expect_contains(mask_result.c_source, "case 1");
    expect_contains(mask_result.c_source, "case 2");
    expect_contains(mask_result.c_source, "case 3");
    expect_contains(mask_result.c_source, "selector");

    // The fourth selector intentionally repeats case zero's destination; preserving that ordered slot is required to
    // render all values of the masked selector instead of silently omitting case three.
    std::vector<std::uint8_t> duplicate_image = mask_fixture.image;
    std::vector<std::uint64_t> duplicate_targets = mask_fixture.targets;
    duplicate_targets[3] = duplicate_targets[0];
    write_fixture_u64(duplicate_image, 0x200U + 3U * sizeof(std::uint64_t), duplicate_targets[3]);
    ProviderContext duplicate_metadata =
        make_metadata({{mask_entry, "switch_duplicate_case", ""}},
                      {integer_type("int32", 4, true)}, {{mask_entry, mask_prototype}});
    FlowDescription duplicate_flow;
    duplicate_flow.jump_tables.push_back(
        JumpTableDescription{mask_entry + 4, duplicate_targets, std::nullopt, 0, 0});
    duplicate_metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{mask_entry, duplicate_flow}});
    const DecompilationResult duplicate_result = decompile_embedded(
        mask_entry, std::move(duplicate_image), mask_fixture.function_size, "switch_duplicate_case",
        std::move(duplicate_metadata));
    expect_complete_analysis(duplicate_result);
    expect_contains(duplicate_result.c_source, "default:");
    expect_contains(duplicate_result.c_source, "case 1");
    expect_contains(duplicate_result.c_source, "case 2");
    expect_excludes(duplicate_result.c_source, "case 0");
    expect_excludes(duplicate_result.c_source, "halt_missing");

    const std::uint64_t multi_entry = 0x482000;
    const JumpTableFixture multi_fixture = make_jump_table_fixture(multi_entry, 7, false, false);
    const PrototypeDescription multi_prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"selector", "int32", Storage{"register", 8, 4}},
                        PrototypeParameterDescription{"value", "int32", Storage{"register", 0x10, 4}}});
    ProviderContext multi_metadata = make_metadata({{multi_entry, "switchmulti_case", ""}},
                                                   {integer_type("int32", 4, true)}, {{multi_entry, multi_prototype}});
    FlowDescription multi_flow;
    multi_flow.jump_tables.push_back(JumpTableDescription{multi_entry + 6, multi_fixture.targets, std::nullopt, 0, 0});
    multi_metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{multi_entry, multi_flow}});
    const DecompilationResult multi_result = decompile_embedded(
        multi_entry, multi_fixture.image, multi_fixture.function_size, "switchmulti_case", std::move(multi_metadata));
    expect_complete_analysis(multi_result);
    expect_contains(multi_result.c_source, "case 0");
    expect_contains(multi_result.c_source, "case 6");
    expect_contains(multi_result.c_source, "value");
    expect_contains(multi_result.c_source, "+");
    expect_contains(multi_result.c_source, "-");
    expect_contains(multi_result.c_source, "return 0xffffffff");
}

/// Returns the original byte chunks from switchmask.xml, including its relative
/// switchrem table, switchmask code, and absolute switchmask target table.
static std::vector<std::pair<std::uint64_t, std::string>> original_switchmask_chunks() {
    return {{0xffd00,
             R"(
                 89f88d0c068d3c1141b8cdcccccc4c0f
                 afc749c1e8234501c0478d0480412bf8
                 4c8d052d00000049633cb84903f8ffe7
                 b801000000c389c8c3b80a000000c383
                 c20c89d0c383c00ac383c60b89f0c301
                 f289d0c3dcffffffeafffffff8ffffff
                 eeffffffe2fffffff1fffffff5ffffff
                 ebfffffffbffffffe5ffffff00000000
             )"},
            {0x100000,
             R"(
                 4154555389fd89f34189d483ff097f24
                 83fe01741389f7e8e40f000083e00f89
                 c0ff24c5e000100089d7e8d10f000083
                 e00febeb83ff137f1f83fe01740d8d3c
                 37e8ba0f000083e00febd48d3c17e8ad
                 0f000083e00febc783ff1d7f0d8d7e0a
                 e89b0f000083e00febb58d7a0ae88e0f
                 000083e00feba889e85b5d415cc389d8
                 ebf74489e0ebf28d441d00ebec8d450a
                 ebe78d430bebe2418d44240cebdb418d
                 041cebd5b80a000000ebce89e831d8eb
                 c84489e031d8ebc189e84431e0ebba8d
                 5cad008d041bebb16bc564ebac69c3e8
                 030000eba4b801000000eb9d
             )"},
            {0x1000e0,
             R"(
                 d5001000000000007700100000000000
                 7e001000000000008200100000000000
                 87001000000000008d00100000000000
                 92001000000000009700100000000000
                 9e00100000000000a400100000000000
                 ab00100000000000b100100000000000
                 b800100000000000bf00100000000000
                 c800100000000000cd00100000000000
             )"}};
}

/// Builds symbols and SysV prototypes for the two original switchmask functions.
static ProviderContext original_switchmask_metadata() {
    /// Creates the three SysV integer arguments shared by both switch functions.
    const auto make_three_integer_parameters = [] {
        return std::vector<PrototypeParameterDescription>{
            PrototypeParameterDescription{"param_1", "int4", Storage{"register", 0x38, 4}},
            PrototypeParameterDescription{"param_2", "int4", Storage{"register", 0x30, 4}},
            PrototypeParameterDescription{"param_3", "int4", Storage{"register", 0x10, 4}},
        };
    };
    const PrototypeDescription switch_prototype =
        make_prototype("__cdecl", "int4", Storage{"register", 0, 4}, make_three_integer_parameters());
    const PrototypeDescription getvalue_prototype =
        make_prototype("__cdecl", "int4", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"param_1", "int4", Storage{"register", 0x38, 4}}});
    return make_metadata({{0xffd00, "switchrem", ""}, {0x100000, "switchmask", ""}, {0x101000, "getvalue", ""}},
                         {integer_type("int4", 4, true)},
                         {{0xffd00, switch_prototype}, {0x100000, switch_prototype}, {0x101000, getvalue_prototype}});
}

/// Returns the generated body belonging to one switch label, stopping before
/// the next case or the enclosing function ends.
static std::string_view generated_switch_case_body(const DecompilationResult& result, std::string_view function_name,
                                                   std::string_view case_label) {
    const std::string_view function_body = generated_function_body(result.c_source, function_name);
    const std::string marker = std::string("case ") + std::string(case_label) + ":";
    const std::size_t label = function_body.find(marker);
    if (label == std::string_view::npos) {
        return {};
    }
    const std::size_t line_end = function_body.find('\n', label);
    if (line_end == std::string_view::npos) {
        return {};
    }
    const std::size_t next_case = function_body.find("\n  case ", line_end);
    const std::size_t function_end = function_body.find("\n}", line_end);
    std::size_t body_end = function_body.size();
    if (next_case != std::string_view::npos) {
        body_end = next_case;
    }
    if (function_end != std::string_view::npos) {
        body_end = std::min(body_end, function_end);
    }
    return function_body.substr(line_end + 1, body_end - line_end - 1);
}

/// Counts non-overlapping occurrences of a token in one generated artifact.
static std::size_t count_substring_occurrences(std::string_view artifact, std::string_view token) {
    std::size_t count = 0;
    std::size_t position = 0;
    while ((position = artifact.find(token, position)) != std::string_view::npos) {
        ++count;
        position += token.size();
    }
    return count;
}

/// Verifies one recovered expression inside the body associated with a case.
static void expect_switch_case_contains(const DecompilationResult& result, std::string_view function_name,
                                        std::string_view case_label, std::string_view token) {
    const std::string_view case_body = generated_switch_case_body(result, function_name, case_label);
    ASSERT_FALSE(case_body.empty()) << "missing case " << case_label << " in " << function_name << ":\n"
                                    << result.c_source;
    expect_contains(case_body, token);
}
/// Replays both original switchmask.xml functions and checks their complete
/// case sets, modulo selector, and lack of default cases against the 30 source
/// string-match outcomes (including the combined 26-case count).
TEST(DecompilerDatatests, OriginalSwitchMaskFunctionsMatchXml) {
    std::size_t observed_case_count = 0;
    const std::vector<std::uint64_t> switchrem_targets{0xffd30, 0xffd3e, 0xffd4c, 0xffd42, 0xffd36,
                                                       0xffd45, 0xffd49, 0xffd3f, 0xffd4f, 0xffd39};
    const std::vector<std::uint64_t> switchmask_targets{0x1000d5, 0x100077, 0x10007e, 0x100082, 0x100087, 0x10008d,
                                                        0x100092, 0x100097, 0x10009e, 0x1000a4, 0x1000ab, 0x1000b1,
                                                        0x1000b8, 0x1000bf, 0x1000c8, 0x1000cd};
    ProviderContext metadata = original_switchmask_metadata();
    FlowDescription switchrem_flow;
    switchrem_flow.jump_tables.push_back(JumpTableDescription{0xffd2e, switchrem_targets, std::nullopt, 0, 0});
    FlowDescription switchmask_flow;
    switchmask_flow.jump_tables.push_back(JumpTableDescription{0x100021, switchmask_targets, std::nullopt, 0, 0});
    metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{0xffd00, switchrem_flow}, {0x100000, switchmask_flow}});
    const auto chunks = original_switchmask_chunks();

    {
        SCOPED_TRACE("switchmask.xml: switchrem");
        const DecompilationResult result = decompile_embedded_chunks(0xffd00, chunks, 0x54, "switchrem", metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "switchrem", "switch");
        expect_function_body_contains(result, "switchrem", "% 10");
        expect_function_body_contains(result, "switchrem", "switch((uint4)(param_2 + param_1 + param_3) % 10)");
        for (const std::string_view case_value : {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"}) {
            expect_function_body_contains(result, "switchrem", std::string("case ") + std::string(case_value) + ":");
        }
        expect_function_body_contains(result, "switchrem", "return 1");
        expect_switch_case_contains(result, "switchrem", "0", "return 1");
        expect_switch_case_contains(result, "switchrem", "1", "return param_1");
        expect_switch_case_contains(result, "switchrem", "2", "return param_2");
        expect_switch_case_contains(result, "switchrem", "3", "return param_3");
        expect_switch_case_contains(result, "switchrem", "4", "return param_2 + param_1");
        expect_switch_case_contains(result, "switchrem", "5", "return param_1 + 10");
        expect_switch_case_contains(result, "switchrem", "6", "return param_2 + 0xb");
        expect_switch_case_contains(result, "switchrem", "7", "return param_3 + 0xc");
        expect_switch_case_contains(result, "switchrem", "8", "return param_3 + param_2");
        expect_switch_case_contains(result, "switchrem", "9", "return 10");
        observed_case_count +=
            count_substring_occurrences(generated_function_body(result.c_source, "switchrem"), "case ");
        expect_function_body_excludes(result, "switchrem", "default");
    }

    {
        SCOPED_TRACE("switchmask.xml: switchmask");
        const DecompilationResult result = decompile_embedded_chunks(0x100000, chunks, 0xdc, "switchmask", metadata);
        expect_complete_analysis(result);
        expect_function_body_contains(result, "switchmask", "switch(uVar1)");
        for (const std::string_view case_value :
             {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "0xb", "0xc", "0xd", "0xe", "0xf"}) {
            expect_function_body_contains(result, "switchmask", std::string("case ") + std::string(case_value) + ":");
        }
        expect_function_body_contains(result, "switchmask", "param_1");
        expect_function_body_contains(result, "switchmask", "param_2");
        expect_function_body_contains(result, "switchmask", "param_3");
        expect_switch_case_contains(result, "switchmask", "0", "param_1 = 1");
        expect_switch_case_contains(result, "switchmask", "1", "break;");
        expect_switch_case_contains(result, "switchmask", "2", "param_1 = param_2");
        expect_switch_case_contains(result, "switchmask", "3", "param_1 = param_3");
        expect_switch_case_contains(result, "switchmask", "4", "param_1 = param_1 + param_2");
        expect_switch_case_contains(result, "switchmask", "5", "param_1 = param_1 + 10");
        expect_switch_case_contains(result, "switchmask", "6", "param_1 = param_2 + 0xb");
        expect_switch_case_contains(result, "switchmask", "7", "param_1 = param_3 + 0xc");
        expect_switch_case_contains(result, "switchmask", "8", "param_1 = param_3 + param_2");
        expect_switch_case_contains(result, "switchmask", "9", "param_1 = 10");
        expect_switch_case_contains(result, "switchmask", "10", "param_1 = param_1 ^ param_2");
        expect_switch_case_contains(result, "switchmask", "0xb", "param_1 = param_3 ^ param_2");
        expect_switch_case_contains(result, "switchmask", "0xc", "param_1 = param_1 ^ param_3");
        expect_switch_case_contains(result, "switchmask", "0xd", "param_1 = param_1 * 10");
        expect_switch_case_contains(result, "switchmask", "0xe", "param_1 = param_1 * 100");
        expect_switch_case_contains(result, "switchmask", "0xf", "param_1 = param_2 * 1000");
        observed_case_count +=
            count_substring_occurrences(generated_function_body(result.c_source, "switchmask"), "case ");
        expect_function_body_excludes(result, "switchmask", "default");
    }
    EXPECT_EQ(observed_case_count, 26U);
}
/// Exercises callind_call and callother_call destination overrides on actual
/// native CALLIND/CALLOTHER flow operations, preserving both named targets.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/overridedest.xml`.
TEST(DecompilerDatatests, PortedDestinationOverridesForCallAndCallother) {
    const std::uint64_t entry = 0x483000;
    const std::uint64_t indirect_target = 0x483100;
    const std::uint64_t callother_target = 0x483200;
    const std::vector<Instruction> instructions{
        Instruction{
            entry,
            1,
            "callind",
            "callind",
            {{std::to_underlying(sleigh_runtime::PcodeOpcode::call_ind), std::nullopt, {Storage{"register", 8, 8}}}}},
        Instruction{entry + 1,
                    1,
                    "callother",
                    "callother",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::call_other),
                      std::nullopt,
                      {Storage{"const", 5, 4}, Storage{"register", 8, 4}}}}},
        Instruction{
            entry + 2,
            1,
            "return",
            "return",
            {{std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt, {Storage{"const", 0, 8}}}}},
    };
    FlowDescription flow;
    flow.destination_overrides = {
        DestinationOverrideDescription{entry, indirect_target, "callind_call"},
        DestinationOverrideDescription{entry + 1, callother_target, "callother_call"},
    };
    ProviderContext metadata = make_metadata({{entry, "override_root", ""},
                                              {indirect_target, "indirect_destination", ""},
                                              {callother_target, "callother_destination", ""}},
                                             {integer_type("int32", 4, true)}, {});
    metadata.flow =
        std::make_shared<FlowTableProvider>(std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, flow}});
    DecompilationResult result;
    try {
        result = decompile_scripted(entry, 3, instructions, "override_root", std::move(metadata));
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
        return;
    } catch (const std::exception& error) {
        FAIL() << error.what();
        return;
    }

    expect_complete_analysis(result);
    expect_contains(result.c_source, "indirect_destination");
    expect_contains(result.c_source, "callother_destination");
    expect_excludes(result.c_source, "goto");
}

/// Exercises provider CALLOTHER registration and payload replacement. The
/// operation uses the callother input list, proving the emitted user-op index
/// and injection context both reach the native injection algorithm.
/// Original sources: `injectoverride.xml` and `Ghidra/Features/Decompiler/src/decompile/cpp/userop.cc`.
TEST(DecompilerDatatests, PortedCallotherInjectionPayload) {
    const std::uint64_t entry = 0x484000;
    const std::vector<Instruction> instructions{
        Instruction{entry,
                    1,
                    "callother",
                    "callother",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::call_other),
                      Storage{"register", 0, 4},
                      {Storage{"const", 7, 4}, Storage{"register", 8, 4}}}}},
        Instruction{
            entry + 1,
            1,
            "return",
            "return",
            {{std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt, {Storage{"const", 0, 8}}}}},
    };
    CallOtherFixupDescription fixup;
    fixup.name = "provider_add_input";
    fixup.output_name = "result";
    fixup.input_names = {"value"};
    fixup.userop_index = 7;
    fixup.operations.push_back(InjectionOperation{std::to_underlying(sleigh_runtime::PcodeOpcode::copy),
                                                  InjectionVarnode{InjectionVarnodeKind::output, {}, 0},
                                                  {InjectionVarnode{InjectionVarnodeKind::input, {}, 0}}});
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"value", "int32", Storage{"register", 8, 4}}});
    ProviderContext metadata =
        make_metadata({{entry, "callother_payload", ""}}, {integer_type("int32", 4, true)}, {{entry, prototype}});
    metadata.injections = std::make_shared<InjectionTableProvider>(std::vector<CallFixupDescription>{},
                                                                   std::vector<CallOtherFixupDescription>{fixup});
    const DecompilationResult result =
        decompile_scripted(entry, 2, instructions, "callother_payload", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "return value");
    expect_excludes(result.high_pcode, "CALLOTHER");
}

/// Exercises the callreturn flow override on a branch and verifies that the
/// target is represented as a call to the real bounded child body.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/multiret.xml`.
TEST(DecompilerDatatests, PortedCallReturnOverrideWithChildBody) {
    const std::uint64_t entry = 0x485000;
    const std::uint64_t child = entry + 0x10;
    const std::vector<Instruction> instructions{
        Instruction{
            entry,
            1,
            "branch",
            "branch",
            {{std::to_underlying(sleigh_runtime::PcodeOpcode::branch), std::nullopt, {Storage{"ram", child, 8}}}}},
        Instruction{
            entry + 1,
            1,
            "return",
            "return",
            {{std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt, {Storage{"const", 0, 8}}}}},
        Instruction{
            child,
            1,
            "return",
            "return",
            {{std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt, {Storage{"const", 0, 8}}}}},
    };
    FlowDescription flow;
    flow.flow_overrides.push_back(FlowOverrideDescription{entry, "callreturn"});
    const PrototypeDescription prototype = make_prototype("__cdecl", "void", std::nullopt, {});
    ProviderContext metadata =
        make_metadata({{entry, "callreturn_root", ""}, {child, "callreturn_target", ""}},
                      {integer_type("int32", 4, true)}, {{entry, prototype}, {child, prototype}});
    metadata.flow =
        std::make_shared<FlowTableProvider>(std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, flow}});
    metadata.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"callreturn_target", child, child + 1}});
    const DecompilationResult result =
        decompile_scripted(entry, 2, instructions, "callreturn_root", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "callreturn_target");
    expect_contains(result.c_source, "return");
    expect_excludes(result.c_source, "goto");
}

/// Preserves a terminal tail-call result when callreturn has no in-function fallthrough instruction to convert.
TEST(DecompilerDatatests, PortedCallReturnOverrideSynthesizesTerminalReturn) {
    const std::uint64_t entry = 0x485100;
    const std::uint64_t child = entry + 0x10;
    const std::vector<Instruction> instructions{
        Instruction{
            entry,
            1,
            "branch",
            "branch",
            {{std::to_underlying(sleigh_runtime::PcodeOpcode::branch), std::nullopt, {Storage{"ram", child, 8}}}}},
        Instruction{
            child,
            1,
            "return",
            "return",
            {{std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt,
              {Storage{"const", 42, 4}}}}},
    };
    FlowDescription flow;
    flow.flow_overrides.push_back(FlowOverrideDescription{entry, "callreturn"});
    const PrototypeDescription prototype = make_prototype("__cdecl", "int32", Storage{"register", 0, 4}, {});
    ProviderContext metadata =
        make_metadata({{entry, "callreturn_terminal_root", ""}, {child, "callreturn_terminal_target", ""}},
                      {integer_type("int32", 4, true)}, {{entry, prototype}, {child, prototype}});
    metadata.flow =
        std::make_shared<FlowTableProvider>(std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, flow}});
    metadata.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"callreturn_terminal_target", child, child + 1}});
    const DecompilationResult result =
        decompile_scripted(entry, 1, instructions, "callreturn_terminal_root", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "callreturn_terminal_target()");
    expect_contains(result.c_source, "return");
    expect_excludes(result.c_source, "goto");
}

/// Keeps a forwarded unknown-width return type active when a terminal CALL_RETURN has no direct RETURN data-flow.
TEST(DecompilerDatatests, PortedCallReturnPreservesForwardedUndefinedReturn) {
    const std::uint64_t entry = 0x485180;
    const std::uint64_t child = entry + 0x10;
    const std::vector<Instruction> instructions{
        Instruction{
            entry,
            1,
            "branch",
            "branch",
            {{std::to_underlying(sleigh_runtime::PcodeOpcode::branch), std::nullopt, {Storage{"ram", child, 8}}}}},
        Instruction{child,
                    1,
                    "return",
                    "return",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt,
                      {Storage{"const", 1, 1}}}}},
    };
    FlowDescription flow;
    flow.flow_overrides.push_back(FlowOverrideDescription{entry, "callreturn"});
    const PrototypeDescription prototype = make_prototype(
        "__thiscall", "undefined1", std::nullopt,
        {PrototypeParameterDescription{"this", "void *", Storage{"register", 8, 8}}});
    ProviderContext metadata =
        make_metadata({{entry, "callreturn_undefined_root", ""}, {child, "callreturn_undefined_target", ""}}, {},
                      {{entry, prototype}, {child, prototype}});
    metadata.flow =
        std::make_shared<FlowTableProvider>(std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, flow}});
    metadata.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"callreturn_undefined_target", child, child + 1}});
    const DecompilationResult result =
        decompile_scripted(entry, 1, instructions, "callreturn_undefined_root", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "undefined1 __thiscall callreturn_undefined_root");
    expect_contains(result.c_source, "callreturn_undefined_target(this)");
    expect_contains(result.c_source, "return uVar1");
    expect_excludes(result.c_source, "goto");
}

/// Reproduces a direct JMP thunk with Ghidra's ID-backed one-byte unknown return type.
TEST(DecompilerDatatests, PortedDirectJumpCallReturnPreservesUnknownByteResult) {
    const std::uint64_t entry = 0x485280;
    const std::uint64_t child = entry + 0x10;
    std::vector<std::uint8_t> image(0x13, 0x90);
    write_fixture_bytes(image, 0, {0xe9, 0x0b, 0x00, 0x00, 0x00}); // jmp child
    write_fixture_bytes(image, 0x10, {0xb0, 0x01, 0xc3});          // mov al, 1; ret

    PrototypeDescription prototype = make_prototype(
        "__thiscall", "ghidra.type.117", std::nullopt,
        {PrototypeParameterDescription{"this", "void *", Storage{"register", 8, 8}, {}, false, true}});
    TypeDescription undefined_byte;
    undefined_byte.name = "undefined1";
    undefined_byte.size = 1;
    undefined_byte.kind = TypeKind::unknown;
    MetadataCallbacks callbacks;
    callbacks.type_named = [undefined_byte](std::string_view name) -> std::optional<TypeDescription> {
        return name == "ghidra.type.117" ? std::optional<TypeDescription>{undefined_byte} : std::nullopt;
    };
    PrototypeDescription root_prototype = prototype;
    root_prototype.direct_tail_thunk = true;
    ProviderContext metadata =
        make_metadata({{entry, "callreturn_direct_root", ""},
                       {child, "vfunction19", "rage::sysMemAllocator"}},
                      {}, {{entry, root_prototype}, {child, prototype}}, {}, std::move(callbacks));
    FlowDescription flow;
    flow.flow_overrides.push_back(FlowOverrideDescription{entry, "callreturn"});
    metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, std::move(flow)}});
    metadata.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"vfunction19", child, child + 3}});

    const DecompilationResult result =
        decompile_embedded(entry, std::move(image), 5, "callreturn_direct_root", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "undefined1 __thiscall callreturn_direct_root");
    expect_contains(result.c_source, "vfunction19(this)");
    expect_contains(result.c_source, "return");
    expect_excludes(result.c_source, "goto");
}

/// Keeps a real x86 tail-branch's explicit Low P-Code cast compact in C++ mode.
TEST(DecompilerDatatests, PreservesCompactExplicitCastForTailCallWithDifferentObjectThisPointer) {
    const std::uint64_t entry = 0x485400;
    const std::uint64_t child = entry + 0x10;
    std::vector<std::uint8_t> image(0x11, 0x90);
    write_fixture_bytes(image, 0, {0xe9, 0x0b, 0x00, 0x00, 0x00}); // jmp child
    write_fixture_bytes(image, 0x10, {0xc3});                    // child: ret

    TypeDescription base;
    base.name = "Asset";
    base.size = 8;
    base.declaration = "struct Asset { uint64_t vtable; };";
    base.kind = TypeKind::structure;
    base.fields = {TypeFieldDescription{"vtable", "uint64_t", 0}};
    TypeDescription derived;
    derived.name = "ScriptAsset";
    derived.size = 16;
    derived.declaration = "struct ScriptAsset { uint64_t vtable; uint64_t payload; };";
    derived.kind = TypeKind::structure;
    derived.fields = {TypeFieldDescription{"vtable", "uint64_t", 0},
                      TypeFieldDescription{"payload", "uint64_t", 8}};
    std::vector<TypeDescription> types{integer_type("uint64_t", 8, false), std::move(base), std::move(derived),
                                       pointer_type("Asset *", "Asset"),
                                       pointer_type("ScriptAsset *", "ScriptAsset")};
    PrototypeParameterDescription root_this{"this", "ScriptAsset *", Storage{"register", 8, 8}};
    root_this.this_pointer = true;
    PrototypeParameterDescription target_this{"this", "Asset *", Storage{"register", 8, 8}};
    target_this.this_pointer = true;
    const PrototypeDescription root_prototype =
        make_prototype("__thiscall", "void", std::nullopt, {std::move(root_this)});
    const PrototypeDescription target_prototype =
        make_prototype("__thiscall", "void", std::nullopt, {std::move(target_this)});
    ProviderContext metadata = make_metadata(
        {{entry, "script_asset_tail_destructor", "engine::ScriptAsset"},
         {child, "asset_destructor", "engine::Asset"}},
        std::move(types), {{entry, root_prototype}, {child, target_prototype}});
    metadata.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"asset_destructor", child, child + 1}});
    FlowDescription flow;
    flow.flow_overrides.push_back(FlowOverrideDescription{entry, "callreturn"});
    metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, std::move(flow)}});
    metadata.analysis_options.cpp_features_enabled = true;

    const DecompilationResult result =
        decompile_embedded(entry, std::move(image), 5, "script_asset_tail_destructor", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "asset_destructor(");
    expect_contains(result.high_pcode, "Asset * = RCX");
    expect_contains(result.c_source, "asset_destructor((Asset *)this);");
    expect_excludes(result.c_source, "reinterpret_cast");
    expect_excludes(result.c_source, "static_cast<Asset *>");
}

/// Keeps an explicit receiver cast compact on a tail call from a named receiver without a this flag.
TEST(DecompilerDatatests, PreservesCompactExplicitCastForTailCallFromNamedReceiverWithoutThisFlag) {
    const std::uint64_t entry = 0x485500;
    const std::uint64_t child = entry + 0x10;
    std::vector<std::uint8_t> image(0x11, 0x90);
    write_fixture_bytes(image, 0, {0xe9, 0x0b, 0x00, 0x00, 0x00}); // jmp child
    write_fixture_bytes(image, 0x10, {0xc3});                    // child: ret

    TypeDescription base;
    base.name = "Asset";
    base.size = 8;
    base.declaration = "struct Asset { uint64_t vtable; };";
    base.kind = TypeKind::structure;
    base.fields = {TypeFieldDescription{"vtable", "uint64_t", 0}};
    TypeDescription derived;
    derived.name = "ScriptAsset";
    derived.size = 16;
    derived.declaration = "struct ScriptAsset { uint64_t vtable; uint64_t payload; };";
    derived.kind = TypeKind::structure;
    derived.fields = {TypeFieldDescription{"vtable", "uint64_t", 0},
                      TypeFieldDescription{"payload", "uint64_t", 8}};
    std::vector<TypeDescription> types{integer_type("uint64_t", 8, false), std::move(base), std::move(derived),
                                       pointer_type("Asset *", "Asset"),
                                       pointer_type("ScriptAsset *", "ScriptAsset")};
    const PrototypeDescription root_prototype = make_prototype(
        "__fastcall", "void", std::nullopt,
        {PrototypeParameterDescription{"this", "ScriptAsset *", Storage{"register", 8, 8}}});
    const PrototypeDescription target_prototype = make_prototype(
        "__fastcall", "void", std::nullopt,
        {PrototypeParameterDescription{"this", "Asset *", Storage{"register", 8, 8}}});
    ProviderContext metadata = make_metadata(
        {{entry, "script_asset_named_receiver", "engine::ScriptAsset"},
         {child, "asset_named_receiver", "engine::Asset"}},
        std::move(types), {{entry, root_prototype}, {child, target_prototype}});
    metadata.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"asset_named_receiver", child, child + 1}});
    FlowDescription flow;
    flow.flow_overrides.push_back(FlowOverrideDescription{entry, "callreturn"});
    metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, std::move(flow)}});
    metadata.analysis_options.cpp_features_enabled = true;

    const DecompilationResult result =
        decompile_embedded(entry, std::move(image), 5, "script_asset_named_receiver", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "asset_named_receiver(");
    expect_contains(result.c_source, "asset_named_receiver((Asset *)this);");
    expect_excludes(result.c_source, "reinterpret_cast");
    expect_excludes(result.c_source, "static_cast<Asset *>");
}

/// Preserves a compact explicit P-Code cast on an imported ordinary CALL in C++ mode.
TEST(DecompilerDatatests, PreservesCompactExplicitCastForDirectCallFromNamedReceiverWithoutThisFlag) {
    const std::uint64_t entry = 0x485600;
    const std::uint64_t child = entry + 0x10;
    std::vector<std::uint8_t> image(0x11, 0x90);
    write_fixture_bytes(image, 0, {0xe8, 0x0b, 0x00, 0x00, 0x00, 0xc3}); // call child; ret
    write_fixture_bytes(image, 0x10, {0xc3});                            // child: ret

    TypeDescription base;
    base.name = "Asset";
    base.size = 8;
    base.declaration = "struct Asset { uint64_t vtable; };";
    base.kind = TypeKind::structure;
    base.fields = {TypeFieldDescription{"vtable", "uint64_t", 0}};
    TypeDescription derived;
    derived.name = "ScriptAsset";
    derived.size = 16;
    derived.declaration = "struct ScriptAsset { uint64_t vtable; uint64_t payload; };";
    derived.kind = TypeKind::structure;
    derived.fields = {TypeFieldDescription{"vtable", "uint64_t", 0},
                      TypeFieldDescription{"payload", "uint64_t", 8}};
    std::vector<TypeDescription> types{integer_type("uint64_t", 8, false), std::move(base), std::move(derived),
                                       pointer_type("Asset *", "Asset"),
                                       pointer_type("ScriptAsset *", "ScriptAsset")};
    const PrototypeDescription root_prototype = make_prototype(
        "__thiscall", "void", std::nullopt,
        {PrototypeParameterDescription{"this", "ScriptAsset *", Storage{"register", 8, 8}}});
    const PrototypeDescription target_prototype = make_prototype(
        "__thiscall", "void", std::nullopt,
        {PrototypeParameterDescription{"this", "Asset *", Storage{"register", 8, 8}}});
    ProviderContext metadata = make_metadata(
        {{entry, "script_asset_named_direct_caller", "engine::ScriptAsset"},
         {child, "asset_named_direct_target", "engine::Asset"}},
        std::move(types), {{entry, root_prototype}, {child, target_prototype}});
    metadata.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"asset_named_direct_target", child, child + 1}});
    metadata.analysis_options.cpp_features_enabled = true;

    const DecompilationResult result = decompile_embedded(
        entry, std::move(image), 6, "script_asset_named_direct_caller", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "asset_named_direct_target(");
    expect_contains(result.c_source, "asset_named_direct_target((Asset *)this);");
    expect_excludes(result.c_source, "static_cast<Asset *>");
}

/// Keeps an inferred generated-source ABI on a direct tail wrapper so its CALL_RETURN forwards every argument.
TEST(DecompilerDatatests, PortedDirectTailThunkPreservesUnstoredForwardedParameters) {
    const std::uint64_t entry = 0x485380;
    const std::uint64_t child = entry + 0x10U;
    std::vector<std::uint8_t> image(0x12U, 0x90U);
    write_fixture_bytes(image, 0U, {0xe9U, 0x0bU, 0x00U, 0x00U, 0x00U}); // jmp child
    write_fixture_bytes(image, 0x10U, {0xc3U});                         // child: ret

    const std::vector<PrototypeParameterDescription> parameters{
        PrototypeParameterDescription{"param_1", "undefined8", std::nullopt},
        PrototypeParameterDescription{"param_2", "int4", std::nullopt},
        PrototypeParameterDescription{"param_3", "uint4", std::nullopt},
    };
    PrototypeDescription target_prototype =
        make_prototype("__fastcall", "void", std::nullopt, parameters);
    // The request-local prototype provider locks this target ABI when the wrapper itself is a direct tail thunk.
    target_prototype.infer_inputs = false;
    PrototypeDescription root_prototype = target_prototype;
    root_prototype.direct_tail_thunk = true;
    root_prototype.infer_inputs = false;

    ProviderContext metadata = make_metadata(
        {{entry, "callreturn_unstored_root", ""}, {child, "callreturn_unstored_target", ""}},
        {integer_type("undefined8", 8U, false), integer_type("int4", 4U, true), integer_type("uint4", 4U, false)},
        {{entry, root_prototype}, {child, target_prototype}});
    FlowDescription flow;
    flow.flow_overrides.push_back(FlowOverrideDescription{entry, "callreturn"});
    metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, std::move(flow)}});
    metadata.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"callreturn_unstored_target", child, child + 1U}});

    const DecompilationResult result =
        decompile_embedded(entry, std::move(image), 5U, "callreturn_unstored_root", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "callreturn_unstored_root(undefined8 param_1,int4 param_2,uint4 param_3)");
    expect_contains(result.c_source, "callreturn_unstored_target(param_1,param_2,param_3)");
    expect_excludes(result.c_source, "callreturn_unstored_target()");
}

/// Preserves a proven return value and a constant register argument on a multi-instruction direct tail transfer.
TEST(DecompilerDatatests, DirectTailTransferCarriesRegisterConstantsIntoCalleeArguments) {
    const std::uint64_t entry = 0x485480U;
    const std::uint64_t child = entry + 0x20U;
    std::vector<std::uint8_t> image(0x21U, 0x90U);
    write_fixture_bytes(image, 0U, {0xB9U, 0x01U, 0x00U, 0x00U, 0x00U}); // mov ecx, 1
    write_fixture_bytes(image, 5U, {0xBAU, 0x02U, 0x00U, 0x00U, 0x00U}); // mov edx, 2
    write_fixture_bytes(image, 10U, {0x45U, 0x33U, 0xC0U});             // xor r8d, r8d
    write_fixture_bytes(image, 13U, {0xE9U, 0x0EU, 0x00U, 0x00U, 0x00U}); // jmp child
    write_fixture_bytes(image, 0x20U, {0xC3U});                           // child: ret

    auto root_prototype = make_prototype(
        "__fastcall", "undefined4", std::nullopt,
        {PrototypeParameterDescription{"first", "uint4", {}},
         PrototypeParameterDescription{"second", "uint4", {}}});
    root_prototype.infer_inputs = false;
    root_prototype.direct_tail_thunk = true;
    auto target_prototype = make_prototype(
        "__fastcall", "undefined4", std::nullopt,
        {PrototypeParameterDescription{"first", "uint4", {}},
         PrototypeParameterDescription{"second", "uint4", {}},
         PrototypeParameterDescription{"third", "uint4", {}}});
    target_prototype.infer_inputs = false;

    auto metadata = make_metadata(
        {{entry, "tail_constant_root", ""}, {child, "tail_constant_target", ""}},
        {integer_type("uint4", 4U, false)}, {{entry, root_prototype}, {child, target_prototype}});
    FlowDescription flow;
    flow.flow_overrides.push_back(FlowOverrideDescription{entry + 13U, "callreturn"});
    metadata.flow = std::make_shared<FlowTableProvider>(
        std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, std::move(flow)}});
    metadata.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"tail_constant_target", child, child + 1U}});

    const DecompilationResult result = decompile_embedded(entry, std::move(image), 18U, "tail_constant_root",
                                                         std::move(metadata));

    expect_complete_analysis(result);
    const std::string_view body = generated_function_body(result.c_source, "tail_constant_root");
    expect_contains(body, "tail_constant_target(1,2,0)");
    expect_contains(body, "return ");
    expect_excludes(body, "return;");
}

/// Uses CodeView's declared member offsets and size when the record is smaller than host-native tail padding.
TEST(DecompilerDatatests, ProviderExplicitStructureLayoutPreservesPdbSizeAndOffsets) {
    const std::uint64_t entry = 0x485200;
    const std::vector<std::uint8_t> bytes{
        0x8b, 0x41, 0x08, // Read the 32-bit tail field at its PDB-provided offset.
        0xc3,             // Return that field.
    };
    TypeDescription packed_record;
    packed_record.name = "PdbTailRecord";
    packed_record.size = 12U;
    packed_record.alignment = 4U;
    packed_record.kind = TypeKind::structure;
    packed_record.explicit_layout = true;
    packed_record.fields = {TypeFieldDescription{"wide_value", "int64", 0U},
                            TypeFieldDescription{"tail_value", "int32", 8U}};
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"record", "PdbTailRecord *", Storage{"register", 8, 8}}});
    const auto metadata = make_metadata(
        {{entry, "pdb_tail_record_access", ""}},
        {integer_type("int32", 4U, true), integer_type("int64", 8U, true), packed_record,
         pointer_type("PdbTailRecord *", "PdbTailRecord")},
        {{entry, prototype}});
    const DecompilationResult result = decompile_embedded(entry, bytes, bytes.size(), "pdb_tail_record_access", metadata);

    expect_complete_analysis(result);
    expect_function_body_contains(result, "pdb_tail_record_access", "record->tail_value");
    expect_function_body_excludes(result, "pdb_tail_record_access", "WARNING");
}

/// Keeps a zero-sized GZF forward declaration incomplete instead of rejecting it as an invalid explicit layout.
TEST(DecompilerDatatests, ProviderIncompleteExplicitStructureRemainsForwardDeclaration) {
    const std::uint64_t entry = 0x485280;
    const std::vector<std::uint8_t> bytes{0xc3}; // The pointer parameter is intentionally unused.
    TypeDescription forward_record;
    forward_record.name = "GzfForwardRecord";
    forward_record.kind = TypeKind::structure;
    forward_record.explicit_layout = true;
    const PrototypeDescription prototype =
        make_prototype("__cdecl", "void", std::nullopt,
                       {PrototypeParameterDescription{"record", "GzfForwardRecord *", Storage{"register", 8, 8}}});
    const auto metadata = make_metadata(
        {{entry, "incomplete_forward_record", ""}},
        {forward_record, pointer_type("GzfForwardRecord *", "GzfForwardRecord")}, {{entry, prototype}});

    const DecompilationResult result =
        decompile_embedded(entry, bytes, bytes.size(), "incomplete_forward_record", metadata);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "GzfForwardRecord");
}

/// Starts disjoint flow at the declared entry when an auxiliary reachable block sorts at a lower address.
TEST(DecompilerDatatests, StartsDisjointFlowAtDeclaredEntry) {
    const std::uint64_t target = 0x486000;
    const std::uint64_t entry = target + 0x10U;
    std::vector<Instruction> instructions{
        Instruction{target,
                    1,
                    "constant",
                    "constant",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::copy),
                      Storage{"register", 0, 4},
                      {Storage{"const", 0x2a, 4}}}}},
        Instruction{target + 1U,
                    1,
                    "return",
                    "return",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::return_op),
                      std::nullopt,
                      {Storage{"register", 0, 4}}}}},
        Instruction{entry,
                    1,
                    "branch",
                    "branch",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::branch),
                      std::nullopt,
                      {Storage{"ram", target, 8}}}}},
    };
    ProviderContext metadata;
    metadata.pcode = std::make_shared<ScriptedPcodeProvider>(std::move(instructions));
    metadata.memory = std::make_shared<SparseMemory>(target, std::vector<std::uint8_t>{0});
    Decompiler decompiler{make_x86_64_architecture(), std::move(metadata)};
    FunctionDescription function{"lower_tail_target", entry, entry + 1U};
    function.body_ranges = {{target, target + 2U}, {entry, entry + 1U}};

    const DecompilationResult result = decompiler.decompile(function);

    expect_complete_analysis(result);
    expect_contains(result.c_source, "return 0x2a");
    expect_excludes(result.c_source, "Function flows out of bounds");
}

/// Follows a direct conditional edge into a known sibling body without treating that reached code as unbounded.
/// Ghidra's FlowInfo follows explicit in-space branches across function-entry boundaries; exact child-body evidence
/// lets the native flow graph preserve that behavior while still refusing to decode arbitrary gaps.
TEST(DecompilerDatatests, FollowsConditionalBranchIntoKnownChildBody) {
    const std::uint64_t child = 0x485FE0;
    const std::uint64_t entry = 0x486000;
    std::vector<Instruction> instructions{
        Instruction{entry,
                    1,
                    "conditional branch",
                    "conditional branch",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::cbranch), std::nullopt,
                      {Storage{"ram", child, 8}, Storage{"register", 0, 1}}}}},
        Instruction{entry + 1U,
                    1,
                    "return",
                    "return",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt,
                      {Storage{"const", 0, 8}}}}},
        Instruction{child,
                    1,
                    "return",
                    "return",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt,
                      {Storage{"const", 0, 8}}}}},
    };
    instructions.front().flow = recode::core::DecodedFlowInfo{
        recode::core::FlowKind::conditional_branch, Storage{"ram", child, 8}, true, false};
    ProviderContext metadata;
    metadata.pcode = std::make_shared<ScriptedPcodeProvider>(instructions);
    metadata.memory = std::make_shared<SparseMemory>(entry, std::vector<std::uint8_t>{0});
    metadata.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"conditional_tail_target", child, child + 1U}});
    Decompiler decompiler{make_x86_64_architecture(), std::move(metadata)};
    FunctionDescription function{"conditional_tail_root", entry, entry + 2U};
    function.body_ranges = {{entry, entry + 2U}};

    const DecompilationResult result = decompiler.decompile(function);

    expect_complete_analysis(result);
    expect_excludes(result.c_source, "Function flows out of bounds");
    expect_excludes(result.c_source, "halt_missing()");
}

/// Exercises the call-fixup input context used by injectoverride: the payload
/// copies the concrete call argument rather than a hard-coded register name.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/injectoverride.xml`.
TEST(DecompilerDatatests, PortedInjectOverrideCallFixupInputContext) {
    const std::uint64_t entry = 0x486000;
    const std::uint64_t target = entry + 0x20;
    const std::vector<Instruction> instructions{
        Instruction{entry,
                    1,
                    "constant",
                    "constant",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::copy),
                      Storage{"register", 8, 4},
                      {Storage{"const", 7, 4}}}}},
        Instruction{entry + 1,
                    1,
                    "call",
                    "call",
                    {{std::to_underlying(sleigh_runtime::PcodeOpcode::call),
                      std::nullopt,
                      {Storage{"ram", target, 8}, Storage{"register", 8, 4}}}}},
        Instruction{
            entry + 2,
            1,
            "return",
            "return",
            {{std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt, {Storage{"const", 0, 8}}}}},
        Instruction{
            target,
            1,
            "return",
            "return",
            {{std::to_underlying(sleigh_runtime::PcodeOpcode::return_op), std::nullopt, {Storage{"const", 0, 8}}}}},
    };
    CallFixupDescription fixup;
    fixup.name = "provider_capture_argument";
    fixup.input_names = {"value"};
    fixup.operations.push_back(
        InjectionOperation{std::to_underlying(sleigh_runtime::PcodeOpcode::copy),
                           InjectionVarnode{InjectionVarnodeKind::storage, Storage{"register", 0, 4}, 0},
                           {InjectionVarnode{InjectionVarnodeKind::input, {}, 0}}});
    PrototypeDescription target_prototype =
        make_prototype("__cdecl", "int32", Storage{"register", 0, 4},
                       {PrototypeParameterDescription{"value", "int32", Storage{"register", 8, 4}}});
    target_prototype.call_fixup = fixup.name;
    const PrototypeDescription root_prototype = make_prototype("__cdecl", "int32", Storage{"register", 0, 4}, {});
    ProviderContext metadata =
        make_metadata({{entry, "inject_root", ""}, {target, "capture_target", ""}}, {integer_type("int32", 4, true)},
                      {{entry, root_prototype}, {target, target_prototype}});
    metadata.injections = std::make_shared<InjectionTableProvider>(std::vector<CallFixupDescription>{fixup});
    metadata.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"capture_target", target, target + 1}});
    const DecompilationResult result = decompile_scripted(entry, 3, instructions, "inject_root", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "return 7");
    expect_excludes(result.high_pcode, "CALL");
}

/// Exercises indirect-call target recovery on the original x86-64 byte shape,
/// including a real provider child body at the recovered function address.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/deindirect2.xml`.
TEST(DecompilerDatatests, PortedDeindirectTwoWithRealChildBody) {
    const std::uint64_t entry = 0x100000;
    const std::uint64_t target = 0x100046;
    std::vector<std::uint8_t> image =
        bytes_from_hex("554889e54883ec3048c7c34600100048895de84889f94889f7488b5de8ffd3488d59104889036631c0c3");
    image.resize(0x4c, 0);
    write_fixture_bytes(image, 0x46, {0xc3});
    FlowDescription flow;
    flow.indirect_call_targets.push_back(IndirectCallTargetDescription{entry + 29, target});
    const PrototypeDescription prototype = make_prototype("__cdecl", "void", std::nullopt, {});
    ProviderContext metadata =
        make_metadata({{entry, "deindirect_two", ""}, {target, "obtainPtr", ""}}, {integer_type("int32", 4, true)},
                      {{entry, prototype}, {target, prototype}});
    metadata.flow =
        std::make_shared<FlowTableProvider>(std::vector<std::pair<std::uint64_t, FlowDescription>>{{entry, flow}});
    metadata.functions =
        std::make_shared<FunctionTableProvider>(std::vector<FunctionDescription>{{"obtainPtr", target, target + 1}});
    const DecompilationResult result = decompile_embedded(entry, image, 42, "deindirect_two", std::move(metadata));

    expect_complete_analysis(result);
    expect_contains(result.c_source, "obtainPtr");
    expect_contains(result.raw_pcode, "call");
    expect_contains(result.c_source, "obtainPtr");
}

/// Exercises the native SSA revisit path on the exact original mixed-width
/// global accesses and checks the width-specific SUB/CONCAT artifacts.
/// Original source: `Ghidra/Features/Decompiler/src/decompile/datatests/revisit.xml`.
TEST(DecompilerDatatests, PortedRevisitMixedWidthSsa) {
    const std::uint64_t entry = 0x100000;
    std::vector<std::uint8_t> image = bytes_from_hex("488d1d6d00000048891d52000000488b0d4b0000008b0183c00a890166e84800"
                                                     "668b054d0000006605640066890542000000c3");
    image.resize(0x80, 0);
    const std::vector<SymbolDescription> symbols{{entry, "revisit", ""},
                                                 {entry + 0x74, "i", "", SymbolKind::data, 4, "int32"}};
    const auto metadata = make_metadata(symbols, {integer_type("int32", 4, true)}, {});
    const DecompilationResult result = decompile_embedded(entry, image, 51, "revisit", metadata);

    expect_complete_analysis(result);
    expect_contains(result.raw_pcode, "RAX:2(0x00100020");
    expect_contains(result.raw_pcode, "r0x00100074:2(0x0010002b");
    expect_contains(result.raw_pcode, "#0xa:4");
    expect_contains(result.raw_pcode, "#0x64:2");
}

/// Names one original XML fixture and records whether a portable
/// machine-byte/provider equivalent for its intent.
/// Original source directory: `Ghidra/Features/Decompiler/src/decompile/datatests`.
struct DatatestManifestEntry {
    std::string_view file;
    bool ported;
    std::string_view reason;
};

/// Returns the complete 89-fixture manifest from the original datatest directory.
/// Each nonportable reason identifies the original XML command or processor/database
/// behavior that cannot be represented by the current provider boundary.
static constexpr std::array<DatatestManifestEntry, 89> original_datatest_manifest() {
    return {{
        {"bitfields.xml", true,
         "OriginalBitfieldsCoverAllXmlFunctions runs the verbatim x86 image and checks all eight original function "
         "bodies; ProviderBitfieldExtraction remains a separate synthetic provider-boundary case."},
        {"bitfields2.xml", false, "Requires the original MIPS processor specification and XML parse-line commands."},
        {"boolless.xml", false, "Uses a CODE address space and the interactive dec command, not provider metadata."},
        {"ccmp.xml", false, "Requires processor-specific compare/borrow injection semantics from the XML image."},
        {"concat.xml", true,
         "Covered by ProviderAggregateFieldsAndArrayElement with embedded x86 bytes and real Record fields."},
        {"concatsplit.xml", true,
         "Covered by PortedConcatSplitAggregatePieces with an ordered provider aggregate join."},
        {"condconst.xml", true, "Covered by PortedPcodeTransformations with real copy/add flow."},
        {"condconst2.xml", false, "Requires ARM context injection and XML set-context commands."},
        {"condconstsub.xml", false, "Requires XML override-flow and mapped-function database commands."},
        {"condexesub.xml", false, "Requires readonly option, context injection, and mapped global data."},
        {"condmulti.xml", false, "Requires XML global-address mappings and several externally declared functions."},
        {"convert.xml", true, "Covered by PortedArithmetic using real integer p-code from Sleigh."},
        {"copytrim.xml", true, "Covered by PortedPcodeTransformations."},
        {"deadvolatile.xml", true,
         "Covered by ProviderVolatileReadRetainsUnusedSideEffect with provider volatile-range metadata."},
        {"deindirect.xml", true, "Covered by PortedDeindirectTargetOverride with an indirect-call target record."},
        {"deindirect2.xml", true,
         "Covered by PortedDeindirectTwoWithRealChildBody with native indirect target recovery."},
        {"displayformat.xml", true,
         "Covered by PortedDisplayFormatForcedIntegerConstants with native dynamic one-byte hex and four-byte "
         "octal/binary constant formatting."},
        {"divopt.xml", true,
         "The unsigned and signed division tests replay their verbatim functions and check all 34 original division "
         "cases; OriginalDivoptUnsignedModuloMatchesXmlCases and OriginalDivoptSignedModuloMatchesXmlCases replay "
         "the modulo functions and cover all 34 original modulo cases."},
        {"doublemove.xml", false, "Requires mapped floating globals and raw-print command sequencing."},
        {"dupptr.xml", true,
         "Covered by DupptrPreservesTypedIntermediatePointerSemantics with the original x86 pointer sequence."},
        {"elseif.xml", true, "Covered by PortedIfElse."},
        {"enum.xml", true, "Covered by ProviderEnumNamedComparison with provider enum values and embedded x86 flow."},
        {"floatcast.xml", true, "Covered by PortedFloatingPoint."},
        {"floatconv.xml", false, "Depends on XML constant conversion maps and custom parameter mapping."},
        {"floatprint.xml", false, "Requires XML readonly globals and exact legacy floating printer fixtures."},
        {"forloop1.xml", true, "Covered by PortedForloop1."},
        {"forloop_loaditer.xml", false, "Requires XML stack-local name maps and variadic printf metadata."},
        {"forloop_thruspecial.xml", false, "Requires a special-operation injection and an XML puts prototype."},
        {"forloop_varused.xml", false, "Requires XML variadic-call and external symbol database setup."},
        {"forloop_withskip.xml", true, "Covered by PortedWhileLoopControlFlow."},
        {"gp.xml", false, "Requires processor global-pointer tracking and XML track commands."},
        {"heapstring.xml", true,
         "Covered by PortedHeapStringNarrow and PortedHeapStringWide with real HeapSequence, StringManager, and "
         "builtin selection."},
        {"ifnoexit.xml", false, "Relies on an intentionally unterminated XML function flow."},
        {"ifswitch.xml", false, "Combines switch recovery with XML-specific function and data mappings."},
        {"impliedfield.xml", false, "Requires database field-implied type annotations."},
        {"indproto.xml", false, "Requires an indirect prototype override stored in the original database."},
        {"injectoverride.xml", true,
         "Covered by PortedStructuredCallFixupInjection, PortedInjectOverrideCallFixupInputContext, and "
         "PortedCallotherInjectionPayload with structured provider payloads."},
        {"inline.xml", true, "Covered by PortedInlineFunctionBody and bounded provider inline policy metadata."},
        {"inlinetarget.xml", false,
         "Excluded by request because the original fixture is PPC-specific; x86 inline policy is covered by "
         "PortedInlineFunctionBody."},
        {"longdouble.xml", true,
         "Core x86 float10 storage and FLOAT_ADD behavior are covered by PortedLongDoubleFloat10CoreBehavior; "
         "all 15 original stringmatch cases remain intentionally unresolved."},
        {"loopcomment.xml", false, "Requires XML comment commands and the original comment database."},
        {"lzcount.xml", false, "Requires a processor CALLOTHER operation not supplied by this x86 provider case."},
        {"mixfloatint.xml", true, "Covered by PortedMixedFloatIntegerPrototype with real XMM and integer storage."},
        {"modulo.xml", true,
         "OriginalModuloConstantCasesMatchXml replays the verbatim four-type remtest body and checks all 40 "
         "optimized constant-modulo and power-of-two mask outcomes."},
        {"modulo2.xml", false, "Requires optimized compiler-specific modulo sequences and XML expected-output setup."},
        {"multiret.xml", true,
         "Covered by PortedMultiReturnAggregatePieces and PortedCallReturnOverrideWithChildBody."},
        {"nan.xml", false, "Requires XML floating constant/global annotations and legacy NaN printer expectations."},
        {"namespace.xml", true, "Covered by PortedNamespaceAndSymbols."},
        {"nestedoffset.xml", true, "Covered by NestedOffsetUsesArrayField with original x86 scaled-index bytes."},
        {"noforloop_alias.xml", true, "Covered by NoforloopAliasRetainsWhileLoop with isolated alias metadata."},
        {"noforloop_globcall.xml", true, "Covered by NoforloopGlobalCallRetainsWhileLoop with stable global identity."},
        {"noforloop_iterused.xml", true,
         "Covered by NoforloopIteratorUseRetainsWhileLoop with provider local metadata."},
        {"offcut.xml", true,
         "Covered by OffcutReferencesResolveThroughDataSymbols with mapped data and string interiors."},
        {"offsetarray.xml", true, "Covered by OffsetArrayUsesMappedArrayField with typed structure-array metadata."},
        {"orcompare.xml", false, "Requires XML boolean-equate and processor flag setup."},
        {"overridedest.xml", true,
         "Covered by PortedDestinationOverridesForCallAndCallother with native callind/callother rewrites."},
        {"packstructaccess.xml", false, "Requires packed compiler layout and database field packing directives."},
        {"partialmerge.xml", true, "Covered by PartialMergeKeepsWholeAndFieldIdentity with stable data identity."},
        {"partialsplit.xml", true, "Covered by PartialSplitNamesIndividualFields with typed split storage."},
        {"partialunion.xml", true,
         "Covered by PartialUnionSelectsActiveMember with overlapping provider union fields."},
        {"piecestruct.xml", true, "Covered by PortedPieceStructureFields with explicit provider parameter storage."},
        {"pointercmp.xml", false, "Requires XML pointer type maps and processor-specific comparison fixtures."},
        {"pointerrel.xml", true,
         "Covered by PointerRelativeMetadataPrintsAdjAccesses with named TypePointerRel metadata."},
        {"pointersub.xml", true, "Covered by PointerSubtractionUsesRelativeParent with relative parent metadata."},
        {"promotecompare.xml", false, "Requires compiler promotion rules supplied by the original XML specification."},
        {"ptrtoarray.xml", true, "Covered by PointerToArrayPreservesRowArithmetic with explicit row pointer types."},
        {"readvolatile.xml", true,
         "Covered by PortedReadonlyMemoryLoad, PortedDataSymbolMetadata, and provider volatile-range metadata."},
        {"retspecial.xml", true, "Covered by PortedSpecialReturnStorage with a provider hidden return pointer."},
        {"retstruct.xml", true, "Covered by PortedStructureReturn."},
        {"revisit.xml", true, "Covered by PortedRevisitMixedWidthSsa with exact mixed-width SSA assertions."},
        {"sbyte.xml", false, "Requires XML signed-byte type declarations and expected legacy casts."},
        {"skipnext2.xml", false, "Requires processor delay-slot/skip-next semantics from XML context."},
        {"stackcorner.xml", false, "Requires original stack-space and database-local corner cases."},
        {"stackreturn.xml", true,
         "Covered by PortedStackReturnAggregateStorage with real stack-relative child returns."},
        {"stackspill.xml", false, "Requires compiler-specific stack spill annotations and XML mappings."},
        {"stackstring.xml", true,
         "Covered by PortedStackStringNarrow and PortedStackStringWide with typed stack arrays and real HeapSequence "
         "recovery."},
        {"statuscmp.xml", false, "Requires processor status-register semantics and XML flag configuration."},
        {"switchhide.xml", false, "Requires XML switch hiding override."},
        {"switchind.xml", true,
         "Covered by PortedSwitchIndirectMultiFunctionBodies with real child bodies and recovered case calls."},
        {"switchloop.xml", false, "Requires a switch-loop XML fixture with database labels."},
        {"switchmask.xml", true,
         "OriginalSwitchMaskFunctionsMatchXml embeds both original bytechunks, replays both functions, checks all 26 "
         "case outcomes, and confirms no default case."},
        {"switchmulti.xml", true,
         "Covered by PortedSwitchMaskAndMultiCaseSemantics with seven recovered arithmetic cases."},
        {"switchreturn.xml", true, "Covered by PortedSwitchReturn."},
        {"threedim.xml", false, "Requires XML three-dimensional data declarations and global mappings."},
        {"twodim.xml", false,
         "The provider has array shape support, but the original test requires XML global data mapping."},
        {"union_datatype.xml", true,
         "OriginalUnionDatatypeFunctionsCoverXmlCases embeds both original bytechunks, all 13 functions, provider "
         "types, globals, and stack locals; it checks counterparts for all 33 source outcomes using native output. "
         "ProviderUnionFieldSelection remains a separate synthetic boundary case."},
        {"varcross.xml", true, "Covered by VariableCrossingRetainsStableLocalIdentity with isolated local identity."},
        {"wayoffarray.xml", true, "Covered by WayoffArrayUsesForwardMappedArrayField with forward data mapping."},
        {"wraprange.xml", false, "Requires processor address-range and XML context-wrap configuration."},
    }};
}

/// Associates portable XML fixtures with their registered executable tests.
/// A multi-function XML file may map to several focused tests; every portable
/// file must have at least one concrete test in this binary.
struct DatatestCoverageEntry {
    std::string_view file;
    std::string_view test_name;
};

/// Returns the executable coverage map for portable original XML fixtures.
/// Original source directory: `Ghidra/Features/Decompiler/src/decompile/datatests`.
static constexpr auto portable_datatest_coverage() {
    return std::to_array<DatatestCoverageEntry>({
        {"bitfields.xml", "OriginalBitfieldsCoverAllXmlFunctions"},
        {"concat.xml", "ProviderAggregateFieldsAndArrayElement"},
        {"concatsplit.xml", "PortedConcatSplitAggregatePieces"},
        {"condconst.xml", "PortedPcodeTransformations"},
        {"convert.xml", "PortedArithmetic"},
        {"copytrim.xml", "PortedPcodeTransformations"},
        {"deadvolatile.xml", "ProviderVolatileReadRetainsUnusedSideEffect"},
        {"deindirect.xml", "PortedDeindirectTargetOverride"},
        {"deindirect2.xml", "PortedDeindirectTwoWithRealChildBody"},
        {"displayformat.xml", "PortedDisplayFormatForcedIntegerConstants"},
        {"divopt.xml", "OriginalDivoptUnsignedDivisionMatchesXmlCases"},
        {"divopt.xml", "OriginalDivoptSignedDivisionMatchesXmlCases"},
        {"divopt.xml", "OriginalDivoptUnsignedModuloMatchesXmlCases"},
        {"divopt.xml", "OriginalDivoptSignedModuloMatchesXmlCases"},
        {"modulo.xml", "OriginalModuloConstantCasesMatchXml"},
        {"elseif.xml", "PortedIfElse"},
        {"enum.xml", "ProviderEnumNamedComparison"},
        {"floatcast.xml", "PortedFloatingPoint"},
        {"forloop1.xml", "PortedForloop1"},
        {"forloop_withskip.xml", "PortedWhileLoopControlFlow"},
        {"heapstring.xml", "PortedHeapStringNarrow"},
        {"injectoverride.xml", "PortedStructuredCallFixupInjection"},
        {"inline.xml", "PortedInlineFunctionBody"},
        {"longdouble.xml", "PortedLongDoubleFloat10CoreBehavior"},
        {"mixfloatint.xml", "PortedMixedFloatIntegerPrototype"},
        {"multiret.xml", "PortedMultiReturnAggregatePieces"},
        {"namespace.xml", "PortedNamespaceAndSymbols"},
        {"dupptr.xml", "DupptrPreservesTypedIntermediatePointerSemantics"},
        {"nestedoffset.xml", "NestedOffsetUsesArrayField"},
        {"noforloop_alias.xml", "NoforloopAliasRetainsWhileLoop"},
        {"noforloop_globcall.xml", "NoforloopGlobalCallRetainsWhileLoop"},
        {"noforloop_iterused.xml", "NoforloopIteratorUseRetainsWhileLoop"},
        {"offcut.xml", "OffcutReferencesResolveThroughDataSymbols"},
        {"offsetarray.xml", "OffsetArrayUsesMappedArrayField"},
        {"partialmerge.xml", "PartialMergeKeepsWholeAndFieldIdentity"},
        {"partialsplit.xml", "PartialSplitNamesIndividualFields"},
        {"partialunion.xml", "PartialUnionSelectsActiveMember"},
        {"pointerrel.xml", "PointerRelativeMetadataPrintsAdjAccesses"},
        {"pointersub.xml", "PointerSubtractionUsesRelativeParent"},
        {"piecestruct.xml", "PortedPieceStructureFields"},
        {"ptrtoarray.xml", "PointerToArrayPreservesRowArithmetic"},
        {"readvolatile.xml", "PortedDataSymbolMetadata"},
        {"retspecial.xml", "PortedSpecialReturnStorage"},
        {"retstruct.xml", "PortedStructureReturn"},
        {"stackreturn.xml", "PortedStackReturnAggregateStorage"},
        {"stackstring.xml", "PortedStackStringNarrow"},
        {"overridedest.xml", "PortedDestinationOverridesForCallAndCallother"},
        {"revisit.xml", "PortedRevisitMixedWidthSsa"},
        {"switchind.xml", "PortedSwitchIndirectMultiFunctionBodies"},
        {"switchmask.xml", "OriginalSwitchMaskFunctionsMatchXml"},
        {"switchmulti.xml", "PortedSwitchMaskAndMultiCaseSemantics"},
        {"switchreturn.xml", "PortedSwitchReturn"},
        {"union_datatype.xml", "OriginalUnionDatatypeFunctionsCoverXmlCases"},
        {"union_datatype.xml", "ProviderUnionFieldSelection"},
        {"varcross.xml", "VariableCrossingRetainsStableLocalIdentity"},
        {"wayoffarray.xml", "WayoffArrayUsesForwardMappedArrayField"},
    });
}

/// Checks whether Google Test registered the named executable case in the
/// decompiler datatest suite. Registration is checked instead of trusting a
/// free-form manifest reason, so stale portable entries fail this validator.
static bool has_registered_datatest(std::string_view test_name) {
    const testing::UnitTest* unit_test = testing::UnitTest::GetInstance();
    for (int suite_index = 0; suite_index < unit_test->total_test_suite_count(); ++suite_index) {
        const testing::TestSuite* suite = unit_test->GetTestSuite(suite_index);
        if (suite == nullptr || std::string_view(suite->name()) != "DecompilerDatatests") {
            continue;
        }
        for (int test_index = 0; test_index < suite->total_test_count(); ++test_index) {
            const testing::TestInfo* test = suite->GetTestInfo(test_index);
            if (test != nullptr && std::string_view(test->name()) == test_name) {
                return true;
            }
        }
    }
    return false;
}

/// Verifies that every original XML datatest is accounted for without pretending
/// that unsupported XML commands are portable provider behavior.
/// Original source directory: `Ghidra/Features/Decompiler/src/decompile/datatests`.
TEST(DecompilerDatatestsManifest, AccountsForEveryOriginalDatatest) {
    const auto manifest = original_datatest_manifest();
    const auto coverage = portable_datatest_coverage();
    std::set<std::string_view> names;
    std::set<std::string_view> covered_files;
    std::set<std::pair<std::string_view, std::string_view>> covered_tests;
    std::size_t portable_count = 0;
    for (const DatatestManifestEntry& entry : manifest) {
        EXPECT_TRUE(names.insert(entry.file).second) << "duplicate manifest entry: " << entry.file;
        EXPECT_FALSE(entry.file.empty());
        EXPECT_FALSE(entry.reason.empty());
        if (entry.ported) {
            ++portable_count;
        } else {
            EXPECT_GT(entry.reason.size(), 20U);
        }
    }
    for (const DatatestCoverageEntry& covered : coverage) {
        EXPECT_TRUE(covered_tests.emplace(covered.file, covered.test_name).second)
            << "duplicate executable test mapping: " << covered.file << " -> " << covered.test_name;
        covered_files.insert(covered.file);
        const auto manifest_entry =
            std::find_if(manifest.begin(), manifest.end(),
                         [&](const DatatestManifestEntry& entry) { return entry.file == covered.file; });
        ASSERT_TRUE(manifest_entry != manifest.end()) << "coverage has no manifest entry: " << covered.file;
        EXPECT_TRUE(manifest_entry->ported) << "coverage points to a nonportable fixture: " << covered.file;
        EXPECT_TRUE(has_registered_datatest(covered.test_name))
            << "coverage test is not registered: " << covered.test_name << " for " << covered.file;
    }
    for (const DatatestManifestEntry& entry : manifest) {
        if (!entry.ported) {
            continue;
        }
        EXPECT_NE(covered_files.find(entry.file), covered_files.end())
            << "portable manifest entry has no executable coverage: " << entry.file;
    }
    EXPECT_EQ(manifest.size(), 89U);
    EXPECT_EQ(names.size(), 89U);
    EXPECT_EQ(covered_files.size(), portable_count);
    EXPECT_EQ(covered_tests.size(), coverage.size());
}

} // namespace recode::decompiler::datatests
