// Module purpose: This module verifies real TTD call/return pairing, Windows x64 scalar capture, bulk filtering, and
// explicit unsupported results against the same recorded fixture used by the trace-analysis integration tests.
module;

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#if defined(_WIN32)
#include <windows.h>
#endif

export module recode.service.debugger.win_ttd.analysis.tests.snapshot_extraction;

import std;
import recode.core;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_extractor;

namespace recode::services::debugger::win_ttd::analysis::tests {
namespace {

/// Resolves an exported fixture symbol and converts its loaded address to the stable module RVA.
/// @param executable Fixture PE image containing the exported function or data symbol.
/// @param symbol_name Exact case-sensitive export name to resolve from the image.
/// @return Stable image-relative address, or zero when the export cannot be resolved.
[[nodiscard]] std::uint64_t snapshot_fixture_rva(const std::filesystem::path& executable,
                                                 std::string_view symbol_name) {
#if defined(_WIN32)
    const auto module = LoadLibraryExW(executable.wstring().c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
    if (module == nullptr)
        return 0U;
    const auto symbol = reinterpret_cast<std::uintptr_t>(GetProcAddress(module, std::string{symbol_name}.c_str()));
    const auto base = reinterpret_cast<std::uintptr_t>(module);
    FreeLibrary(module);
    return symbol == 0U || symbol < base ? 0U : static_cast<std::uint64_t>(symbol - base);
#else
    static_cast<void>(executable);
    static_cast<void>(symbol_name);
    return 0U;
#endif
}

/// Builds the decompiler-recovered `add` shape with an opaque first argument and no explicit ABI storage metadata.
/// @param executable Fixture PE image used to derive the stable module identity.
/// @param output_directory Isolated destination for this target's invocation snapshots.
/// @param relative_entry Image-relative RVA of the exported scalar target.
/// @param global_relative_address Image-relative address written with the computed sum before the function returns.
/// @return A three-argument Windows x64 target whose positional registers are inferred from the default convention.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_scalar_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                   std::uint64_t relative_entry, std::uint64_t global_relative_address) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-add"}, entry};
    function.name = "snapshot_add";
    function.signature = core::FunctionSignature{
        .parameters =
            {
                core::FunctionParameter{.name = "opaque", .type = core::DataTypeId{"undefined8"}, .ordinal = 0U},
                core::FunctionParameter{.name = "left", .type = core::DataTypeId{"u32"}, .ordinal = 1U},
                core::FunctionParameter{.name = "right", .type = core::DataTypeId{"u32"}, .ordinal = 2U},
            },
        .return_type = core::DataTypeId{"u32"},
        .calling_convention = core::CallingConvention{"windows-x64", {}},
    };
    const core::StorageLocation sum_value{"unique", 0x2000U, 4U};
    const core::StorageLocation global_value{"ram", global_relative_address, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-add-return"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_add,
                      sum_value,
                      {core::StorageLocation{"register", 16U, 4U}, core::StorageLocation{"register", 128U, 4U}}},
        // Sleigh encodes the target's direct module-global assignment as a RAM COPY output before normalization.
        core::PcodeOp{core::PcodeOpcode::copy, global_value, {sum_value}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_add(undefined8,u32,u32)->u32-v1",
        .parameter_types =
            {
                core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unknown, 8U, false},
                core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
                core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
            },
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds the `int8` plus `int4` signature whose first argument becomes an object root only through fixed-offset
/// p-code.
/// @param executable Fixture PE image used to derive the stable module identity.
/// @param output_directory Isolated destination for this target's invocation snapshots.
/// @param relative_entry Image-relative RVA of the exported integer-address target.
/// @return A returning Windows x64 void target that reads and writes one 32-bit field at root offset 24.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_opaque_integer_address_target(const std::filesystem::path& executable,
                                   const std::filesystem::path& output_directory, std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-offset-subtract"}, entry};
    function.name = "snapshot_offset_subtract";
    function.signature = core::FunctionSignature{
        .parameters =
            {
                core::FunctionParameter{.name = "address_bits", .type = core::DataTypeId{"int8"}, .ordinal = 0U},
                core::FunctionParameter{.name = "decrement", .type = core::DataTypeId{"uint4"}, .ordinal = 1U},
            },
        .return_type = core::DataTypeId{"void"},
        .calling_convention = core::CallingConvention{"windows-x64", {}},
    };
    const core::StorageLocation address_bits{"register", 8U, 8U};
    const core::StorageLocation displacement{"const", 0x18U, 8U};
    const core::StorageLocation field_address{"unique", 0x2000U, 8U};
    const core::StorageLocation old_value{"unique", 0x2008U, 4U};
    const core::StorageLocation new_value{"unique", 0x200cU, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-offset-subtract-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_add, field_address, {address_bits, displacement}},
        core::PcodeOp{core::PcodeOpcode::load, old_value, {field_address}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::int_sub, new_value, {old_value, core::StorageLocation{"register", 16U, 4U}}},
        core::PcodeOp{core::PcodeOpcode::store, std::nullopt, {field_address, new_value}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_offset_subtract(int8,uint4)->void-v1",
        .parameter_types =
            {
                core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::signed_integer, 8U, false},
                core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
            },
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds the pure scalar mask callback with omitted positional storage and a normal RAX return.
/// @param executable Fixture PE image used to derive the stable module identity.
/// @param output_directory Isolated destination for this target's invocation snapshots.
/// @param relative_entry Image-relative RVA of the exported callback body.
/// @return A one-argument Windows x64 scalar target reached by the debuggee through a function pointer.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_callback_mask_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                          std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-callback-mask"}, entry};
    function.name = "snapshot_callback_mask";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value", .type = core::DataTypeId{"uint4"}, .ordinal = 0U}},
        .return_type = core::DataTypeId{"uint4"},
        .calling_convention = core::CallingConvention{"windows-x64", {}},
    };
    const core::StorageLocation input{"register", 8U, 4U};
    const core::StorageLocation mixed{"unique", 0x2000U, 4U};
    const core::StorageLocation masked{"unique", 0x2004U, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-callback-mask-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_xor, mixed, {input, core::StorageLocation{"const", 0xffa5a5a5U, 4U}}},
        core::PcodeOp{core::PcodeOpcode::int_and, masked, {mixed, core::StorageLocation{"const", 0xffffffU, 4U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"register", 0U, 4U}, {masked}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_callback_mask(uint4)->uint4-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false}},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds an analyzed binary64 target whose positional arguments and return value use Windows x64 XMM storage.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported floating-point symbol RVA resolved from the fixture image.
/// @return A returning Windows x64 double target with XMM0/XMM1 arguments and an XMM0 result.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_float_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                  std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-add-float"}, entry};
    function.name = "snapshot_add_float";
    function.signature = core::FunctionSignature{
        .parameters =
            {
                core::FunctionParameter{.name = "left",
                                        .type = core::DataTypeId{"f64"},
                                        .storage = {core::StorageLocation{"register", 0x1200U, 8U}},
                                        .ordinal = 0U},
                core::FunctionParameter{.name = "right",
                                        .type = core::DataTypeId{"f64"},
                                        .storage = {core::StorageLocation{"register", 0x1210U, 8U}},
                                        .ordinal = 1U},
            },
        .return_type = core::DataTypeId{"f64"},
        .return_storage = {core::StorageLocation{"register", 0x1200U, 8U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-add-float-return"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::float_mult, std::nullopt, {}},
        core::PcodeOp{core::PcodeOpcode::float_add, std::nullopt, {}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    const auto double_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::floating_point, 8U, false};
    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_add_float(f64,f64)->f64-v1",
        .parameter_types = {double_type, double_type},
        .return_type = double_type,
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target whose array element address is derived from a captured unsigned index parameter.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported indexed-target RVA resolved from the fixture image.
/// @return A Windows x64 pointer target with affine index-times-four p-code and one scalar output element.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_indexed_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                    std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-indexed-increment"}, entry};
    function.name = "snapshot_indexed_increment";
    function.signature = core::FunctionSignature{
        .parameters =
            {
                core::FunctionParameter{.name = "values",
                                        .type = core::DataTypeId{"u32*"},
                                        .storage = {core::StorageLocation{"register", 8U, 8U}},
                                        .ordinal = 0U},
                core::FunctionParameter{.name = "index",
                                        .type = core::DataTypeId{"u32"},
                                        .storage = {core::StorageLocation{"register", 16U, 4U}},
                                        .ordinal = 1U},
            },
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const core::StorageLocation values_register{"register", 8U, 8U};
    const core::StorageLocation index_register{"register", 16U, 4U};
    const core::StorageLocation scaled_index{"unique", 0x2000U, 8U};
    const core::StorageLocation element_address{"unique", 0x2008U, 8U};
    const core::StorageLocation old_value{"unique", 0x2010U, 4U};
    const core::StorageLocation new_value{"unique", 0x2014U, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-indexed-increment-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{
            core::PcodeOpcode::int_mult, scaled_index, {index_register, core::StorageLocation{"const", 4U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::int_add, element_address, {values_register, scaled_index}},
        core::PcodeOp{core::PcodeOpcode::load, old_value, {element_address}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::int_add, new_value, {old_value, core::StorageLocation{"const", 1U, 4U}}},
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {element_address, new_value}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_indexed_increment(u32*,u32)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
                                .kind = core::DataTypeKind::pointer,
                                .size = 8U,
                                .pointee_kind = core::DataTypeKind::unsigned_integer,
                                .pointee_size = 4U,
                                .pointee_fingerprint = "u32",
                            },
                            core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false}},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a scalar target whose direct self-call must remain target logic instead of a recorded mock.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported recursive symbol RVA resolved from the fixture image.
/// @return A returning Windows x64 scalar target with one analyzed self-recursive callsite.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_recursive_scalar_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                             std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-recursive-sum"}, entry};
    function.name = "snapshot_recursive_sum";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32"},
                                               .storage = {core::StorageLocation{"register", 8U, 4U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    core::Instruction recursive_call;
    recursive_call.key = {core::EntityId{"snapshot-recursive-sum-call"}, entry};
    recursive_call.length = 5U;
    recursive_call.architecture = "x86:LE:64:default";
    recursive_call.provenance = "sleigh-fixture-contract";
    recursive_call.pcode.instruction = entry;
    recursive_call.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {core::StorageLocation{"const", relative_entry, 8U}}},
    };
    recursive_call.flow.kind = core::FlowKind::call;
    recursive_call.flow.target = entry;

    core::Instruction return_instruction;
    return_instruction.key = {core::EntityId{"snapshot-recursive-sum-return"},
                              core::Address{core::AddressSpaceId{"ram"}, relative_entry + 5U}};
    return_instruction.length = 1U;
    return_instruction.architecture = "x86:LE:64:default";
    return_instruction.provenance = "sleigh-fixture-contract";
    return_instruction.pcode.instruction = return_instruction.key.address;
    return_instruction.pcode.operations = {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}};
    return_instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.flow.terminal = true;
    return_instruction.flow.has_fallthrough = false;

    const auto parameter_type =
        core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false};
    const auto return_type = parameter_type;
    return core::contracts::TraceTestSnapshotTarget{
        .function = function,
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_recursive_sum(u32)->u32-v1",
        .parameter_types = {parameter_type},
        .return_type = return_type,
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), relative_entry},
            .signature = *function.signature,
            .parameter_types = {parameter_type},
            .return_type = return_type,
        }},
        .instructions = {std::move(recursive_call), std::move(return_instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target whose linear Sleigh/p-code body reads, writes, and rereads one scalar pointer argument.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported symbol RVA resolved from the fixture image.
/// @return An analyzed Windows x64 pointer-to-unsigned-scalar target with explicit LOAD/STORE p-code.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_pointer_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                    std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-increment"}, entry};
    function.name = "snapshot_increment";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    const core::StorageLocation pointer_register{"register", 8U, 8U};
    const core::StorageLocation loaded_value{"unique", 0x1000U, 4U};
    const core::StorageLocation incremented_value{"unique", 0x1004U, 4U};
    const core::StorageLocation final_value{"unique", 0x1008U, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-increment-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::load, loaded_value, {pointer_register}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{
            core::PcodeOpcode::int_add, incremented_value, {loaded_value, core::StorageLocation{"const", 1U, 4U}}},
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {pointer_register, incremented_value}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::load, final_value, {pointer_register}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_increment(u32*)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
            .kind = core::DataTypeKind::pointer,
            .size = 8U,
            .pointee_kind = core::DataTypeKind::unsigned_integer,
            .pointee_size = 4U,
            .pointee_fingerprint = "u32",
        }},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds an analyzed target whose scalar access follows one pointer field in an argument object.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported symbol RVA resolved from the fixture image.
/// @return A Windows x64 target with one pointer-edge LOAD followed by a nested scalar read and write.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_nested_pointer_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                           std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-nested-increment"}, entry};
    function.name = "snapshot_nested_increment";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "state",
                                               .type = core::DataTypeId{"SnapshotNestedState*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U},
                       core::FunctionParameter{.name = "alias",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 16U, 8U}},
                                               .ordinal = 1U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    const core::StorageLocation root_pointer{"register", 8U, 8U};
    const core::StorageLocation alias_pointer{"register", 16U, 8U};
    const core::StorageLocation nested_pointer{"unique", 0x1400U, 8U};
    const core::StorageLocation input_value{"unique", 0x1410U, 4U};
    const core::StorageLocation incremented_value{"unique", 0x1414U, 4U};
    const core::StorageLocation output_value{"unique", 0x1418U, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-nested-increment-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::load, nested_pointer, {root_pointer}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::load, input_value, {nested_pointer}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{
            core::PcodeOpcode::int_add, incremented_value, {input_value, core::StorageLocation{"const", 1U, 4U}}},
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {nested_pointer, incremented_value}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::load, output_value, {alias_pointer}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_nested_increment(SnapshotNestedState*,u32*)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
                                .kind = core::DataTypeKind::pointer,
                                .size = 8U,
                                .pointee_kind = core::DataTypeKind::structure,
                                .pointee_size = 8U,
                                .pointee_alignment = 8U,
                                .pointee_fingerprint = "SnapshotNestedState",
                            },
                            core::contracts::TraceTestSnapshotAbiType{
                                .kind = core::DataTypeKind::pointer,
                                .size = 8U,
                                .pointee_kind = core::DataTypeKind::unsigned_integer,
                                .pointee_size = 4U,
                                .pointee_alignment = 4U,
                                .pointee_fingerprint = "u32",
                            }},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target that returns its sole argument pointer unchanged.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported symbol RVA resolved from the fixture image.
/// @return A Windows x64 pointer-return target whose result must normalize to the argument's object identity.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_pointer_return_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                           std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-return-pointer"}, entry};
    function.name = "snapshot_return_argument_pointer";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32*"},
        .return_storage = {core::StorageLocation{"register", 0U, 8U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const core::StorageLocation return_register{"register", 0U, 8U};
    const core::StorageLocation argument_register{"register", 8U, 8U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-return-pointer-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::copy, return_register, {argument_register}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_return_argument_pointer(u32*)->u32*-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
            .kind = core::DataTypeKind::pointer,
            .size = 8U,
            .pointee_kind = core::DataTypeKind::unsigned_integer,
            .pointee_size = 4U,
            .pointee_alignment = 4U,
            .pointee_fingerprint = "u32",
        }},
        .return_type =
            core::contracts::TraceTestSnapshotAbiType{
                .kind = core::DataTypeKind::pointer,
                .size = 8U,
                .pointee_kind = core::DataTypeKind::unsigned_integer,
                .pointee_size = 4U,
                .pointee_alignment = 4U,
                .pointee_fingerprint = "u32",
            },
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target that overwrites its scalar pointer before reading it, which must produce output-only memory.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported symbol RVA resolved from the fixture image.
/// @return An analyzed Windows x64 pointer target whose memory value is locally defined before its first load.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_write_before_read_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                              std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-store-then-read"}, entry};
    function.name = "snapshot_store_then_read";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    const core::StorageLocation pointer_register{"register", 8U, 8U};
    const core::StorageLocation stored_value{"const", 73U, 4U};
    const core::StorageLocation loaded_value{"unique", 0x1100U, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-store-then-read-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {pointer_register, stored_value}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::load, loaded_value, {pointer_register}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_store_then_read(u32*)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
            .kind = core::DataTypeKind::pointer,
            .size = 8U,
            .pointee_kind = core::DataTypeKind::unsigned_integer,
            .pointee_size = 4U,
            .pointee_fingerprint = "u32",
        }},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target whose only memory dependency is a direct image-global load and store.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported function RVA resolved from the fixture image.
/// @param global_relative_address Exported data RVA that must remain independent of ASLR.
/// @return An analyzed Windows x64 global target with explicit read-before-write and final-output p-code.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_global_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                   std::uint64_t relative_entry, std::uint64_t global_relative_address) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-global-increment"}, entry};
    function.name = "snapshot_global_increment";
    function.signature = core::FunctionSignature{
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    const core::StorageLocation global_storage{"ram", global_relative_address, 4U};
    const core::StorageLocation initial_value{"unique", 0x1200U, 4U};
    const core::StorageLocation incremented_value{"unique", 0x1204U, 4U};
    const core::StorageLocation parity_count{"unique", 0x120cU, 1U};
    const core::StorageLocation final_value{"unique", 0x1208U, 4U};
    const core::StorageLocation stack_pointer{"register", 0x20U, 8U};
    const core::StorageLocation return_address{"register", 0x288U, 8U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-global-increment-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        // Real x64 Sleigh output represents an absolute global read as COPY from a RAM varnode.
        core::PcodeOp{core::PcodeOpcode::copy, initial_value, {global_storage}},
        core::PcodeOp{
            core::PcodeOpcode::int_add, incremented_value, {initial_value, core::StorageLocation{"const", 1U, 4U}}},
        // The real x64 trace emits this pure parity-flag helper; it must not make an otherwise replayable target fail.
        core::PcodeOp{core::PcodeOpcode::popcount, parity_count, {incremented_value}},
        // A direct RAM output varnode is the corresponding absolute global write.
        core::PcodeOp{core::PcodeOpcode::copy, global_storage, {incremented_value}},
        core::PcodeOp{core::PcodeOpcode::copy, final_value, {global_storage}},
        // The raw address-space selector and stack return load model SLEIGH's RET mechanics, not target state.
        core::PcodeOp{core::PcodeOpcode::load,
                      return_address,
                      {core::StorageLocation{"const", 0U, 8U}, stack_pointer},
                      core::AddressSpaceId{"ram"}},
        core::PcodeOp{
            core::PcodeOpcode::int_add, stack_pointer, {stack_pointer, core::StorageLocation{"const", 8U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {return_address}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_global_increment()->u32-v1",
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target that observes a module global after a direct mock whose real body synchronizes another writer.
/// @param executable Fixture image whose exported functions and global supply stable module identities.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported concurrent-observer function RVA resolved from the fixture image.
/// @param helper_relative_entry Exported opaque helper RVA captured as the target's direct mock.
/// @param global_relative_address Exported global RVA whose concurrent mutation must be rejected.
/// @return A global-reading target whose invocation is intentionally non-hermetic in the recorded trace.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_concurrent_global_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                              std::uint64_t relative_entry, std::uint64_t helper_relative_entry,
                              std::uint64_t global_relative_address) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-observe-concurrent-global"}, entry};
    function.name = "snapshot_observe_concurrent_global";
    const core::FunctionSignature helper_signature{
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    function.signature = core::FunctionSignature{
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    core::Instruction helper_call;
    helper_call.key = {core::EntityId{"snapshot-observe-concurrent-helper"}, entry};
    helper_call.length = 5U;
    helper_call.architecture = "x86:LE:64:default";
    helper_call.provenance = "sleigh-fixture-contract";
    helper_call.pcode.instruction = entry;
    helper_call.pcode.operations = {core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {}}};
    helper_call.flow.kind = core::FlowKind::call;
    helper_call.flow.target = core::Address{core::AddressSpaceId{"ram"}, helper_relative_entry};
    helper_call.flow.has_fallthrough = true;

    const core::StorageLocation global_address{"const", global_relative_address, 8U};
    const core::StorageLocation loaded_value{"unique", 0x2200U, 4U};
    core::Instruction observe_global;
    observe_global.key = {core::EntityId{"snapshot-observe-concurrent-global-load"},
                          core::Address{core::AddressSpaceId{"ram"}, relative_entry + 5U}};
    observe_global.length = 1U;
    observe_global.architecture = "x86:LE:64:default";
    observe_global.provenance = "sleigh-fixture-contract";
    observe_global.pcode.instruction = observe_global.key.address;
    observe_global.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::load, loaded_value, {global_address}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::copy, std::nullopt, {loaded_value}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    observe_global.flow.kind = core::FlowKind::return_op;
    observe_global.flow.terminal = true;
    observe_global.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_observe_concurrent_global()->u32-v1",
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), helper_relative_entry},
            .signature = helper_signature,
            .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
        }},
        .instructions = {std::move(helper_call), std::move(observe_global)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target that locally initializes a pointee, passes it to one direct mock, then observes the mock overwrite.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported caller function RVA resolved from the fixture image.
/// @param callee_relative_entry Exported helper RVA captured as the stable mock identity.
/// @return An analyzed caller whose mock effect must supersede its earlier local definition at the later load.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_call_effect_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                        std::uint64_t relative_entry, std::uint64_t callee_relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-observe-external-effect"}, entry};
    function.name = "snapshot_observe_external_effect";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const core::FunctionSignature callee_signature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const core::StorageLocation saved_pointer{"unique", 0x1300U, 8U};
    const core::StorageLocation pointer_register{"register", 8U, 8U};
    const core::StorageLocation local_value{"const", 50U, 4U};
    const core::StorageLocation loaded_value{"unique", 0x1308U, 4U};
    core::Instruction save_pointer;
    save_pointer.key = {core::EntityId{"snapshot-observe-effect-save"}, entry};
    save_pointer.length = 1U;
    save_pointer.architecture = "x86:LE:64:default";
    save_pointer.provenance = "sleigh-fixture-contract";
    save_pointer.pcode.instruction = entry;
    save_pointer.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::copy, saved_pointer, {pointer_register}},
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {pointer_register, local_value}, core::AddressSpaceId{"ram"}},
    };
    save_pointer.flow.kind = core::FlowKind::none;
    save_pointer.flow.has_fallthrough = true;

    core::Instruction call;
    call.key = {core::EntityId{"snapshot-observe-effect-call"},
                core::Address{core::AddressSpaceId{"ram"}, relative_entry + 1U}};
    call.length = 5U;
    call.architecture = "x86:LE:64:default";
    call.provenance = "sleigh-fixture-contract";
    call.pcode.instruction = call.key.address;
    call.pcode.operations = {core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {}}};
    call.flow.kind = core::FlowKind::call;
    call.flow.target = core::Address{core::AddressSpaceId{"ram"}, callee_relative_entry};
    call.flow.has_fallthrough = true;

    core::Instruction observe;
    observe.key = {core::EntityId{"snapshot-observe-effect-return"},
                   core::Address{core::AddressSpaceId{"ram"}, relative_entry + 6U}};
    observe.length = 1U;
    observe.architecture = "x86:LE:64:default";
    observe.provenance = "sleigh-fixture-contract";
    observe.pcode.instruction = observe.key.address;
    observe.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::copy, pointer_register, {saved_pointer}},
        core::PcodeOp{core::PcodeOpcode::load, loaded_value, {pointer_register}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    observe.flow.kind = core::FlowKind::return_op;
    observe.flow.terminal = true;
    observe.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_observe_external_effect(u32*)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
            .kind = core::DataTypeKind::pointer,
            .size = 8U,
            .pointee_kind = core::DataTypeKind::unsigned_integer,
            .pointee_size = 4U,
            .pointee_fingerprint = "u32",
        }},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), callee_relative_entry},
            .signature = callee_signature,
            .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
                .kind = core::DataTypeKind::pointer,
                .size = 8U,
                .pointee_kind = core::DataTypeKind::unsigned_integer,
                .pointee_size = 4U,
                .pointee_fingerprint = "u32",
            }},
            .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
        }},
        .instructions = {std::move(save_pointer), std::move(call), std::move(observe)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a memory-writing target whose final direct JMP transfers to a same-image void helper.
/// The caller and callee use the same pointer register so replay can capture the callee input at target entry.
/// @param executable Fixture image used to derive stable caller and callee identities.
/// @param output_directory Isolated destination for the target invocation snapshot.
/// @param function_rva Exported target function entry in the fixture image.
/// @param callee_rva Exported helper reached by the target's terminal direct JMP.
/// @return A pointer-backed target whose terminal tail mock owns the final object bytes.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_terminal_tail_jump_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                               std::uint64_t function_rva, std::uint64_t callee_rva) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, function_rva};
    const auto pointer_type = core::contracts::TraceTestSnapshotAbiType{
        .kind = core::DataTypeKind::pointer,
        .size = 8U,
        .pointee_kind = core::DataTypeKind::unsigned_integer,
        .pointee_size = 4U,
        .pointee_alignment = 4U,
        .pointee_fingerprint = "u32",
    };
    const core::FunctionSignature callee_signature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"void"},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-direct-tail-jump"}, entry};
    function.name = "snapshot_direct_tail_jump";
    function.signature = core::FunctionSignature{
        .parameters = callee_signature.parameters,
        .return_type = core::DataTypeId{"void"},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    const core::StorageLocation pointer_register{"register", 8U, 8U};
    const core::StorageLocation initial_value{"const", 31U, 4U};
    core::Instruction initialize;
    initialize.key = {core::EntityId{"snapshot-direct-tail-jump-store"}, entry};
    initialize.length = 1U;
    initialize.architecture = "x86:LE:64:default";
    initialize.provenance = "sleigh-fixture-contract";
    initialize.pcode.instruction = entry;
    initialize.pcode.operations = {
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {pointer_register, initial_value}, core::AddressSpaceId{"ram"}},
    };

    core::Instruction tail_jump;
    tail_jump.key = {core::EntityId{"snapshot-direct-tail-jump-transfer"},
                     core::Address{core::AddressSpaceId{"ram"}, function_rva + 6U}};
    tail_jump.length = 5U;
    tail_jump.architecture = "x86:LE:64:default";
    tail_jump.provenance = "sleigh-fixture-contract";
    tail_jump.pcode.instruction = tail_jump.key.address;
    tail_jump.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", callee_rva, 8U}}},
    };
    tail_jump.flow.kind = core::FlowKind::branch;
    tail_jump.flow.target = core::Address{core::AddressSpaceId{"ram"}, callee_rva};
    tail_jump.flow.has_fallthrough = false;
    tail_jump.flow.terminal = true;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), function_rva},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_direct_tail_jump(u32*)->void-v1",
        .parameter_types = {pointer_type},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), callee_rva},
            .signature = callee_signature,
            .parameter_types = {pointer_type},
            .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
        }},
        .instructions = {std::move(initialize), std::move(tail_jump)},
        .snapshot_directory = output_directory,
    };
}
/// Describes a two-call scalar target so real TTD replay proves call ordinals and returns are captured at boundaries.
/// @param executable Fixture PE image used to derive stable caller and callee identities.
/// @param output_directory Isolated destination for the caller's invocation snapshots.
/// @param function_rva Image-relative RVA of the caller containing the two direct calls.
/// @param callee_rva Image-relative RVA of the analyzed scalar helper invoked twice by the caller.
/// @return A caller target whose repeated helper calls remain separate, ordered mock records.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_direct_call_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                        std::uint64_t function_rva, std::uint64_t callee_rva) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, function_rva};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-calls-external"}, entry};
    function.name = "snapshot_calls_external";
    // A recovered direct callee may expose its scalar prototype while omitting ABI locations and convention.
    const core::FunctionSignature callee_signature{
        .parameters = {core::FunctionParameter{
            .name = "value", .type = core::DataTypeId{"u32"}, .storage = {}, .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {},
        .calling_convention = core::CallingConvention{"unknown", {}},
    };
    function.signature = core::FunctionSignature{
        .parameters = callee_signature.parameters,
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    /// Builds each repeated scalar call with its own fall-through stack value so TTD extraction can preserve order.
    /// @param offset Image address assigned to this callsite.
    /// @param id Stable instruction identifier used by the extracted target model.
    /// @return One direct-call instruction containing its Windows x64 return-address stack push.
    const auto make_call = [&](std::uint64_t offset, std::string id) {
        core::Instruction instruction;
        instruction.key = {core::EntityId{std::move(id)}, core::Address{core::AddressSpaceId{"ram"}, offset}};
        instruction.length = 1U;
        instruction.architecture = "x86:LE:64:default";
        instruction.provenance = "sleigh-fixture-contract";
        instruction.pcode.instruction = instruction.key.address;
        // The synthetic p-code retains x64 CALL's implicit stack push so the extraction test covers its removal
        // from the function's observable-memory boundary before direct call mocks are planned.
        instruction.pcode.operations = {core::PcodeOp{core::PcodeOpcode::store,
                                                      std::nullopt,
                                                      {core::StorageLocation{"register", 0x20U, 8U},
                                                       core::StorageLocation{"const", offset + 1U, 8U}},
                                                      core::AddressSpaceId{"ram"}},
                                        core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {}}};
        instruction.flow.kind = core::FlowKind::call;
        instruction.flow.target = core::Address{core::AddressSpaceId{"ram"}, callee_rva};
        instruction.flow.has_fallthrough = true;
        return instruction;
    };
    auto first_call = make_call(function_rva, "snapshot-call-first");
    auto second_call = make_call(function_rva + 1U, "snapshot-call-second");
    core::Instruction return_instruction;
    return_instruction.key = {core::EntityId{"snapshot-calls-external-return"},
                              core::Address{core::AddressSpaceId{"ram"}, function_rva + 2U}};
    return_instruction.length = 1U;
    return_instruction.architecture = "x86:LE:64:default";
    return_instruction.provenance = "sleigh-fixture-contract";
    return_instruction.pcode.instruction = return_instruction.key.address;
    return_instruction.pcode.operations = {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}};
    return_instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.flow.terminal = true;
    return_instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), function_rva},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_calls_external(u32)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false}},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), callee_rva},
            .signature = callee_signature,
            .parameter_types = {core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U,
                                                                          false}},
            .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        }},
        .instructions = {std::move(first_call), std::move(second_call), std::move(return_instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Describes the scalar callee separately so the real replay captures both its own invocations and caller mocks.
/// @param executable Fixture PE image used to derive the helper's stable module identity.
/// @param output_directory Isolated destination for this callee's invocation snapshots.
/// @param relative_entry Image-relative RVA of the exported scalar helper.
/// @return A one-argument Windows x64 scalar target suitable for direct mock replay.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_scalar_callee_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                          std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-external-scale"}, entry};
    function.name = "snapshot_external_scale";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32"},
                                               .storage = {core::StorageLocation{"register", 8U, 4U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-external-scale-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_mult, std::nullopt, {}},
        core::PcodeOp{core::PcodeOpcode::int_add, std::nullopt, {}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_external_scale(u32)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false}},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Creates a target that is observed in the same pass but deliberately rejected for missing analyzed ABI evidence.
/// @param executable Fixture PE image used to derive the stable module identity.
/// @param output_directory Destination that must remain empty because the target is unsupported.
/// @param relative_entry Image-relative RVA of the exported target with an unresolved prototype.
/// @return A target descriptor that TTD can locate but the ABI validator must reject explicitly.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_unsupported_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                        std::uint64_t relative_entry) {
    namespace core = recode::core;
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"unsupported-compute-value"},
                    core::Address{core::AddressSpaceId{"ram"}, relative_entry}};
    function.name = "compute_value";
    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "deliberately-missing-signature-v1",
        .snapshot_directory = output_directory,
    };
}

/// Replays recovered scalar and pointer ABIs, verifies p-code-proven opaque roots, and rejects indirect unknown values
/// whose bodies never establish a bounded object identity.
TEST(WinTtdFunctionTestSnapshot, CapturesRecoveredAddAbiAndReportsUnsupportedTargetInOnePass) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const char* trace_name = std::getenv("TTD_TEST_TRACE");
    const char* program_name = std::getenv("TTD_ANALYSIS_PROGRAM");
    if (trace_name == nullptr || program_name == nullptr || *trace_name == '\0' || *program_name == '\0')
        GTEST_SKIP() << "Run build.bat ttd_analysis --test or set TTD_TEST_TRACE and TTD_ANALYSIS_PROGRAM";
    const std::filesystem::path trace{trace_name};
    const std::filesystem::path executable{program_name};
    ASSERT_TRUE(std::filesystem::is_regular_file(trace));
    ASSERT_TRUE(std::filesystem::is_regular_file(executable));
    const auto scalar_rva = snapshot_fixture_rva(executable, "snapshot_add");
    const auto integer_address_rva = snapshot_fixture_rva(executable, "snapshot_offset_subtract");
    const auto callback_mask_rva = snapshot_fixture_rva(executable, "snapshot_callback_mask");
    const auto float_rva = snapshot_fixture_rva(executable, "snapshot_add_float");
    const auto indexed_rva = snapshot_fixture_rva(executable, "snapshot_indexed_increment");
    const auto recursive_rva = snapshot_fixture_rva(executable, "snapshot_recursive_sum");
    const auto caller_rva = snapshot_fixture_rva(executable, "snapshot_calls_external");
    const auto callee_rva = snapshot_fixture_rva(executable, "snapshot_external_scale");
    const auto unsupported_rva = snapshot_fixture_rva(executable, "compute_value");
    const auto pointer_rva = snapshot_fixture_rva(executable, "snapshot_increment");
    const auto nested_pointer_rva = snapshot_fixture_rva(executable, "snapshot_nested_increment");
    const auto pointer_return_rva = snapshot_fixture_rva(executable, "snapshot_return_argument_pointer");
    const auto write_before_read_rva = snapshot_fixture_rva(executable, "snapshot_store_then_read");
    const auto global_rva = snapshot_fixture_rva(executable, "snapshot_global_increment");
    const auto concurrent_global_rva = snapshot_fixture_rva(executable, "snapshot_observe_concurrent_global");
    const auto global_value_rva = snapshot_fixture_rva(executable, "g_snapshot_global_value");
    const auto add_output_rva = snapshot_fixture_rva(executable, "g_snapshot_add_output");
    const auto concurrent_helper_rva = snapshot_fixture_rva(executable, "snapshot_concurrent_wait");
    const auto effect_target_rva = snapshot_fixture_rva(executable, "snapshot_observe_external_effect");
    const auto effect_callee_rva = snapshot_fixture_rva(executable, "snapshot_external_mutate");
    const auto direct_tail_target_rva = snapshot_fixture_rva(executable, "snapshot_direct_tail_jump");
    const auto direct_tail_callee_rva = snapshot_fixture_rva(executable, "snapshot_direct_tail_effect");
    ASSERT_NE(scalar_rva, 0U);
    ASSERT_NE(integer_address_rva, 0U);
    ASSERT_NE(callback_mask_rva, 0U);
    ASSERT_NE(float_rva, 0U);
    ASSERT_NE(indexed_rva, 0U);
    ASSERT_NE(recursive_rva, 0U);
    ASSERT_NE(caller_rva, 0U);
    ASSERT_NE(callee_rva, 0U);
    ASSERT_NE(unsupported_rva, 0U);
    ASSERT_NE(pointer_rva, 0U);
    ASSERT_NE(nested_pointer_rva, 0U);
    ASSERT_NE(pointer_return_rva, 0U);
    ASSERT_NE(write_before_read_rva, 0U);
    ASSERT_NE(global_rva, 0U);
    ASSERT_NE(concurrent_global_rva, 0U);
    ASSERT_NE(global_value_rva, 0U);
    ASSERT_NE(add_output_rva, 0U);
    ASSERT_NE(concurrent_helper_rva, 0U);
    ASSERT_NE(effect_target_rva, 0U);
    ASSERT_NE(effect_callee_rva, 0U);
    ASSERT_NE(direct_tail_target_rva, 0U);
    ASSERT_NE(direct_tail_callee_rva, 0U);

    const auto unique_suffix = std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64());
    const auto output_root = std::filesystem::temp_directory_path() / ("recode-snapshot-test-" + unique_suffix);
    std::error_code ignored;
    std::filesystem::remove_all(output_root, ignored);
    auto scalar = make_scalar_target(executable, output_root / "snapshot_add", scalar_rva, add_output_rva);
    EXPECT_TRUE(scalar.function.signature->parameters[0].storage.empty());
    EXPECT_TRUE(scalar.function.signature->return_storage.empty());
    auto floating = make_float_target(executable, output_root / "snapshot_add_float", float_rva);
    auto indexed = make_indexed_target(executable, output_root / "snapshot_indexed_increment", indexed_rva);
    auto recursive = make_recursive_scalar_target(executable, output_root / "snapshot_recursive_sum", recursive_rva);
    auto caller = make_direct_call_target(executable, output_root / "snapshot_calls_external", caller_rva, callee_rva);
    auto callee = make_scalar_callee_target(executable, output_root / "snapshot_external_scale", callee_rva);
    auto unsupported = make_unsupported_target(executable, output_root / "compute_value", unsupported_rva);
    auto pointer = make_pointer_target(executable, output_root / "snapshot_increment", pointer_rva);
    auto nested_pointer =
        make_nested_pointer_target(executable, output_root / "snapshot_nested_increment", nested_pointer_rva);
    auto pointer_return =
        make_pointer_return_target(executable, output_root / "snapshot_return_argument_pointer", pointer_return_rva);
    auto write_before_read =
        make_write_before_read_target(executable, output_root / "snapshot_store_then_read", write_before_read_rva);
    auto global =
        make_global_target(executable, output_root / "snapshot_global_increment", global_rva, global_value_rva);
    auto concurrent_global =
        make_concurrent_global_target(executable, output_root / "snapshot_concurrent_global", concurrent_global_rva,
                                      concurrent_helper_rva, global_value_rva);
    auto call_effect = make_call_effect_target(executable, output_root / "snapshot_observe_external_effect",
                                               effect_target_rva, effect_callee_rva);
    auto integer_address =
        make_opaque_integer_address_target(executable, output_root / "snapshot_offset_subtract", integer_address_rva);
    auto callback_mask =
        make_callback_mask_target(executable, output_root / "snapshot_callback_mask", callback_mask_rva);
    auto direct_tail_jump = make_terminal_tail_jump_target(executable, output_root / "snapshot_direct_tail_jump",
                                                           direct_tail_target_rva, direct_tail_callee_rva);
    core::contracts::TraceTestSnapshotRequest request{
        .trace_path = trace,
        .targets = {std::move(scalar), std::move(recursive), std::move(caller), std::move(callee),
                    std::move(unsupported), std::move(pointer), std::move(write_before_read), std::move(global),
                    std::move(call_effect), std::move(nested_pointer), std::move(pointer_return), std::move(floating),
                    std::move(indexed), std::move(concurrent_global), std::move(integer_address),
                    std::move(callback_mask), std::move(direct_tail_jump)}};
    core::contracts::OperationContext context;
    context.operation_id = core::OperationId{"snapshot-extraction-test"};
    const auto service = create_win_ttd_function_test_snapshot_service();
    ASSERT_TRUE(service) << service.error().message;
    const auto result = (*service)->create_function_test_snapshots(std::move(request), std::move(context)).get();
    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->targets.size(), 17U);
    EXPECT_EQ(result->targets_processed, 17U);
    EXPECT_EQ(result->invocations_scanned, 23U);
    EXPECT_EQ(result->snapshots_created, 18U);
    EXPECT_EQ(result->invocations_unsupported, 5U);

    const auto& scalar_result = result->targets[0];
    ASSERT_EQ(scalar_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (scalar_result.diagnostics.empty() ? "No target diagnostics were provided."
                                              : scalar_result.diagnostics.front().message);
    ASSERT_EQ(scalar_result.snapshots_created, 1U);
    ASSERT_EQ(scalar_result.snapshot_files.size(), 1U);
    std::ifstream snapshot_stream{output_root / "snapshot_add" / scalar_result.snapshot_files.front(),
                                  std::ios::binary};
    ASSERT_TRUE(snapshot_stream.good());
    const auto snapshot_text =
        std::string{std::istreambuf_iterator<char>{snapshot_stream}, std::istreambuf_iterator<char>{}};
    const auto snapshot = nlohmann::json::parse(snapshot_text);
    ASSERT_EQ(snapshot.at("arguments").size(), 3U);
    EXPECT_EQ(snapshot.at("arguments")[0].at("kind"), "scalar");
    EXPECT_EQ(snapshot.at("arguments")[0].at("typeFingerprint"), "undefined8");
    ASSERT_EQ(snapshot.at("arguments")[0].at("bytes").size(), 8U);
    EXPECT_EQ(snapshot.at("arguments")[0].at("bytes")[0], 0x08U);
    EXPECT_EQ(snapshot.at("arguments")[0].at("bytes")[7], 0xA1U);
    EXPECT_EQ(snapshot.at("arguments")[1].at("bytes")[0], 6U);
    EXPECT_EQ(snapshot.at("arguments")[2].at("bytes")[0], 9U);
    ASSERT_TRUE(snapshot.at("expectedReturn").is_object());
    EXPECT_EQ(snapshot.at("expectedReturn").at("bytes")[0], 15U);
    ASSERT_EQ(snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(snapshot.at("expectedOutputs")[0].at("bytes")[0], 15U);

    // A fixed-offset p-code address promotes the int8 value into an arena object without treating every int8 as a
    // pointer.
    const auto& integer_address_result = result->targets[14];
    ASSERT_EQ(integer_address_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (integer_address_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                       : integer_address_result.diagnostics.front().message);
    ASSERT_EQ(integer_address_result.invocations_scanned, 1U);
    ASSERT_EQ(integer_address_result.snapshots_created, 1U);
    std::ifstream integer_address_stream{
        output_root / "snapshot_offset_subtract" / integer_address_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(integer_address_stream.good());
    const auto integer_address_snapshot = nlohmann::json::parse(
        std::string{std::istreambuf_iterator<char>{integer_address_stream}, std::istreambuf_iterator<char>{}});
    ASSERT_EQ(integer_address_snapshot.at("arguments").size(), 2U);
    EXPECT_EQ(integer_address_snapshot.at("arguments")[0].at("kind"), "object_pointer");
    EXPECT_EQ(integer_address_snapshot.at("arguments")[0].at("typeFingerprint"), "int8");
    EXPECT_EQ(integer_address_snapshot.at("arguments")[1].at("bytes")[0], 8U);
    ASSERT_EQ(integer_address_snapshot.at("objects").size(), 1U);
    ASSERT_EQ(integer_address_snapshot.at("inputs").size(), 1U);
    EXPECT_EQ(integer_address_snapshot.at("inputs")[0].at("path").at("root").at("argumentIndex"), 0U);
    EXPECT_EQ(integer_address_snapshot.at("inputs")[0].at("path").at("byteOffset"), 24U);
    EXPECT_EQ(integer_address_snapshot.at("inputs")[0].at("bytes")[0], 51U);
    ASSERT_EQ(integer_address_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(integer_address_snapshot.at("expectedOutputs")[0].at("path").at("byteOffset"), 24U);
    EXPECT_EQ(integer_address_snapshot.at("expectedOutputs")[0].at("bytes")[0], 43U);
    EXPECT_TRUE(integer_address_snapshot.at("expectedReturn").is_null());

    // This target runs once through an indirect CALL and once through an optimized indirect tail JMP. Both entry
    // shapes must capture the positional scalar input and pair the return with the original caller's stack address.
    const auto& callback_mask_result = result->targets[15];
    ASSERT_EQ(callback_mask_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (callback_mask_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                     : callback_mask_result.diagnostics.front().message);
    ASSERT_EQ(callback_mask_result.invocations_scanned, 2U);
    ASSERT_EQ(callback_mask_result.snapshots_created, 2U);
    ASSERT_EQ(callback_mask_result.snapshot_files.size(), 2U);
    const std::array<std::uint32_t, 2> callback_inputs{0x12345678U, 0x2468ACE0U};
    for (std::size_t invocation = 0U; invocation < callback_inputs.size(); ++invocation) {
        std::ifstream callback_mask_stream{
            output_root / "snapshot_callback_mask" / callback_mask_result.snapshot_files[invocation], std::ios::binary};
        ASSERT_TRUE(callback_mask_stream.good()) << invocation;
        const auto callback_mask_snapshot = nlohmann::json::parse(
            std::string{std::istreambuf_iterator<char>{callback_mask_stream}, std::istreambuf_iterator<char>{}});
        ASSERT_EQ(callback_mask_snapshot.at("arguments").size(), 1U);
        const auto& input_bytes = callback_mask_snapshot.at("arguments")[0].at("bytes");
        const auto expected_return = (callback_inputs[invocation] ^ 0xffa5a5a5U) & 0x00ffffffU;
        const auto& return_bytes = callback_mask_snapshot.at("expectedReturn").at("bytes");
        ASSERT_EQ(input_bytes.size(), sizeof(std::uint32_t));
        ASSERT_EQ(return_bytes.size(), sizeof(std::uint32_t));
        // The known recording order is direct indirect-call first, then tail-jump; exact bytes prove the latter was
        // not silently omitted while preserving the earlier callback contract.
        for (std::size_t byte = 0U; byte < sizeof(std::uint32_t); ++byte) {
            EXPECT_EQ(input_bytes[byte], (callback_inputs[invocation] >> (byte * 8U)) & 0xffU);
            EXPECT_EQ(return_bytes[byte], (expected_return >> (byte * 8U)) & 0xffU);
        }
    }

    // The target is entered through a real CALL, then its final JMP has no TTD call event. The synthetic mock must
    // still capture the unchanged pointer argument and final callee effect at the target's original return PC.
    const auto& direct_tail_result = result->targets[16];
    ASSERT_EQ(direct_tail_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (direct_tail_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                   : direct_tail_result.diagnostics.front().message);
    ASSERT_EQ(direct_tail_result.invocations_scanned, 1U);
    ASSERT_EQ(direct_tail_result.snapshots_created, 1U);
    ASSERT_EQ(direct_tail_result.snapshot_files.size(), 1U);
    std::ifstream direct_tail_stream{
        output_root / "snapshot_direct_tail_jump" / direct_tail_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(direct_tail_stream.good());
    const auto direct_tail_snapshot = nlohmann::json::parse(
        std::string{std::istreambuf_iterator<char>{direct_tail_stream}, std::istreambuf_iterator<char>{}});
    ASSERT_EQ(direct_tail_snapshot.at("mockCalls").size(), 1U);
    const auto& tail_mock = direct_tail_snapshot.at("mockCalls")[0];
    EXPECT_EQ(tail_mock.at("callee").at("relativeEntry"), direct_tail_callee_rva);
    EXPECT_EQ(tail_mock.at("callOrdinal"), 0U);
    ASSERT_EQ(tail_mock.at("arguments").size(), 1U);
    EXPECT_EQ(tail_mock.at("arguments")[0].at("kind"), "object_pointer");
    EXPECT_EQ(tail_mock.at("arguments")[0].at("object").at("objectId"), 1U);
    ASSERT_EQ(tail_mock.at("effects").size(), 1U);
    EXPECT_EQ(tail_mock.at("effects")[0].at("path").at("root").at("kind"), "mock_argument");
    EXPECT_EQ(tail_mock.at("effects")[0].at("path").at("root").at("callOrdinal"), 0U);
    EXPECT_EQ(tail_mock.at("effects")[0].at("path").at("root").at("callArgumentIndex"), 0U);
    EXPECT_EQ(tail_mock.at("effects")[0].at("bytes")[0], 73U);
    ASSERT_EQ(direct_tail_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(direct_tail_snapshot.at("expectedOutputs")[0].at("bytes")[0], 73U);
    EXPECT_TRUE(direct_tail_snapshot.at("expectedReturn").is_null());

    const auto& recursive_result = result->targets[1];
    ASSERT_EQ(recursive_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (recursive_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                 : recursive_result.diagnostics.front().message);
    ASSERT_EQ(recursive_result.invocations_scanned, 1U);
    ASSERT_EQ(recursive_result.snapshots_created, 1U);
    std::ifstream recursive_stream{output_root / "snapshot_recursive_sum" / recursive_result.snapshot_files.front(),
                                   std::ios::binary};
    ASSERT_TRUE(recursive_stream.good());
    const auto recursive_text =
        std::string{std::istreambuf_iterator<char>{recursive_stream}, std::istreambuf_iterator<char>{}};
    const auto recursive_snapshot = nlohmann::json::parse(recursive_text);
    EXPECT_TRUE(recursive_snapshot.at("mockCalls").empty());
    EXPECT_EQ(recursive_snapshot.at("expectedReturn").at("bytes")[0], 6U);

    const auto& caller_result = result->targets[2];
    ASSERT_EQ(caller_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (caller_result.diagnostics.empty() ? "No target diagnostics were provided."
                                              : caller_result.diagnostics.front().message);
    ASSERT_EQ(caller_result.snapshots_created, 1U);
    ASSERT_EQ(caller_result.snapshot_files.size(), 1U);
    std::ifstream caller_stream{output_root / "snapshot_calls_external" / caller_result.snapshot_files.front(),
                                std::ios::binary};
    ASSERT_TRUE(caller_stream.good());
    const auto caller_text =
        std::string{std::istreambuf_iterator<char>{caller_stream}, std::istreambuf_iterator<char>{}};
    const auto caller_snapshot = nlohmann::json::parse(caller_text);
    ASSERT_EQ(caller_snapshot.at("mockCalls").size(), 2U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[0].at("callOrdinal"), 0U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[0].at("calleeOccurrence"), 0U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[0].at("arguments")[0].at("bytes")[0], 8U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[0].at("result").at("bytes")[0], 19U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[1].at("callOrdinal"), 1U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[1].at("calleeOccurrence"), 1U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[1].at("arguments")[0].at("bytes")[0], 13U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[1].at("result").at("bytes")[0], 29U);
    EXPECT_EQ(caller_snapshot.at("expectedReturn").at("bytes")[0], 48U);

    const auto& callee_result = result->targets[3];
    ASSERT_EQ(callee_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (callee_result.diagnostics.empty() ? "No target diagnostics were provided."
                                              : callee_result.diagnostics.front().message);
    ASSERT_EQ(callee_result.snapshots_created, 2U);
    ASSERT_EQ(callee_result.snapshot_files.size(), 2U);
    for (std::size_t index = 0U; index < callee_result.snapshot_files.size(); ++index) {
        std::ifstream callee_stream{output_root / "snapshot_external_scale" / callee_result.snapshot_files[index],
                                    std::ios::binary};
        ASSERT_TRUE(callee_stream.good());
        const auto callee_text =
            std::string{std::istreambuf_iterator<char>{callee_stream}, std::istreambuf_iterator<char>{}};
        const auto callee_snapshot = nlohmann::json::parse(callee_text);
        EXPECT_EQ(callee_snapshot.at("arguments")[0].at("bytes")[0], index == 0U ? 8U : 13U);
        EXPECT_EQ(callee_snapshot.at("expectedReturn").at("bytes")[0], index == 0U ? 19U : 29U);
    }

    const auto& unsupported_result = result->targets[4];
    EXPECT_EQ(unsupported_result.status, core::contracts::TraceTestSnapshotTargetStatus::unsupported);
    EXPECT_EQ(unsupported_result.invocations_scanned, 4U);
    EXPECT_EQ(unsupported_result.snapshots_created, 0U);
    EXPECT_FALSE(unsupported_result.diagnostics.empty());

    const auto& pointer_result = result->targets[5];
    ASSERT_EQ(pointer_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (pointer_result.diagnostics.empty() ? "No target diagnostics were provided."
                                               : pointer_result.diagnostics.front().message);
    ASSERT_EQ(pointer_result.snapshots_created, 1U);
    ASSERT_EQ(pointer_result.snapshot_files.size(), 1U);
    std::ifstream pointer_stream{output_root / "snapshot_increment" / pointer_result.snapshot_files.front(),
                                 std::ios::binary};
    ASSERT_TRUE(pointer_stream.good());
    const auto pointer_text =
        std::string{std::istreambuf_iterator<char>{pointer_stream}, std::istreambuf_iterator<char>{}};
    const auto pointer_snapshot = nlohmann::json::parse(pointer_text);
    ASSERT_EQ(pointer_snapshot.at("arguments").size(), 1U);
    EXPECT_EQ(pointer_snapshot.at("arguments")[0].at("kind"), "object_pointer");
    ASSERT_EQ(pointer_snapshot.at("objects").size(), 1U);
    ASSERT_EQ(pointer_snapshot.at("inputs").size(), 1U);
    EXPECT_EQ(pointer_snapshot.at("inputs")[0].at("bytes")[0], 41U);
    ASSERT_EQ(pointer_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(pointer_snapshot.at("expectedOutputs")[0].at("bytes")[0], 42U);
    EXPECT_EQ(pointer_snapshot.at("expectedReturn").at("bytes")[0], 42U);

    const auto& write_before_read_result = result->targets[6];
    ASSERT_EQ(write_before_read_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (write_before_read_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                         : write_before_read_result.diagnostics.front().message);
    ASSERT_EQ(write_before_read_result.snapshots_created, 1U);
    std::ifstream write_before_read_stream{
        output_root / "snapshot_store_then_read" / write_before_read_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(write_before_read_stream.good());
    const auto write_before_read_text =
        std::string{std::istreambuf_iterator<char>{write_before_read_stream}, std::istreambuf_iterator<char>{}};
    const auto write_before_read_snapshot = nlohmann::json::parse(write_before_read_text);
    EXPECT_TRUE(write_before_read_snapshot.at("inputs").empty());
    ASSERT_EQ(write_before_read_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(write_before_read_snapshot.at("expectedOutputs")[0].at("bytes")[0], 73U);
    EXPECT_EQ(write_before_read_snapshot.at("expectedReturn").at("bytes")[0], 73U);

    const auto& global_result = result->targets[7];
    ASSERT_EQ(global_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (global_result.diagnostics.empty() ? "No target diagnostics were provided."
                                              : global_result.diagnostics.front().message);
    ASSERT_EQ(global_result.snapshots_created, 1U);
    std::ifstream global_stream{output_root / "snapshot_global_increment" / global_result.snapshot_files.front(),
                                std::ios::binary};
    ASSERT_TRUE(global_stream.good());
    const auto global_text =
        std::string{std::istreambuf_iterator<char>{global_stream}, std::istreambuf_iterator<char>{}};
    const auto global_snapshot = nlohmann::json::parse(global_text);
    ASSERT_EQ(global_snapshot.at("objects").size(), 1U);
    EXPECT_EQ(global_snapshot.at("objects")[0].at("aliases")[0].at("root").at("kind"), "module_global");
    EXPECT_EQ(global_snapshot.at("objects")[0].at("aliases")[0].at("root").at("relativeAddress"), global_value_rva);
    ASSERT_EQ(global_snapshot.at("inputs").size(), 1U);
    EXPECT_EQ(global_snapshot.at("inputs")[0].at("bytes")[0], 100U);
    ASSERT_EQ(global_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(global_snapshot.at("expectedOutputs")[0].at("bytes")[0], 101U);
    EXPECT_EQ(global_snapshot.at("expectedReturn").at("bytes")[0], 101U);

    const auto& call_effect_result = result->targets[8];
    ASSERT_EQ(call_effect_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (call_effect_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                   : call_effect_result.diagnostics.front().message);
    ASSERT_EQ(call_effect_result.snapshots_created, 1U);
    std::ifstream call_effect_stream{
        output_root / "snapshot_observe_external_effect" / call_effect_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(call_effect_stream.good());
    const auto call_effect_text =
        std::string{std::istreambuf_iterator<char>{call_effect_stream}, std::istreambuf_iterator<char>{}};
    const auto call_effect_snapshot = nlohmann::json::parse(call_effect_text);
    EXPECT_TRUE(call_effect_snapshot.at("inputs").empty());
    ASSERT_EQ(call_effect_snapshot.at("mockCalls").size(), 1U);
    const auto& effect_call = call_effect_snapshot.at("mockCalls")[0];
    EXPECT_EQ(effect_call.at("arguments")[0].at("kind"), "object_pointer");
    ASSERT_EQ(effect_call.at("effects").size(), 1U);
    EXPECT_EQ(effect_call.at("effects")[0].at("path").at("root").at("kind"), "mock_argument");
    EXPECT_EQ(effect_call.at("effects")[0].at("bytes")[0], 75U);
    ASSERT_EQ(call_effect_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(call_effect_snapshot.at("expectedOutputs")[0].at("bytes")[0], 75U);
    EXPECT_EQ(call_effect_snapshot.at("expectedReturn").at("bytes")[0], 75U);

    const auto& nested_pointer_result = result->targets[9];
    ASSERT_EQ(nested_pointer_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (nested_pointer_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                      : nested_pointer_result.diagnostics.front().message);
    ASSERT_EQ(nested_pointer_result.snapshots_created, 1U);
    std::ifstream nested_pointer_stream{
        output_root / "snapshot_nested_increment" / nested_pointer_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(nested_pointer_stream.good());
    const auto nested_pointer_text =
        std::string{std::istreambuf_iterator<char>{nested_pointer_stream}, std::istreambuf_iterator<char>{}};
    const auto nested_pointer_snapshot = nlohmann::json::parse(nested_pointer_text);
    ASSERT_EQ(nested_pointer_snapshot.at("arguments").size(), 2U);
    ASSERT_EQ(nested_pointer_snapshot.at("objects").size(), 2U);
    ASSERT_EQ(nested_pointer_snapshot.at("pointerEdges").size(), 1U);
    EXPECT_EQ(nested_pointer_snapshot.at("pointerEdges")[0].at("sourceObjectId"),
              nested_pointer_snapshot.at("arguments")[0].at("object").at("objectId"));
    EXPECT_EQ(nested_pointer_snapshot.at("pointerEdges")[0].at("target").at("objectId"),
              nested_pointer_snapshot.at("arguments")[1].at("object").at("objectId"));
    ASSERT_EQ(nested_pointer_snapshot.at("inputs").size(), 2U);
    const auto nested_input = std::ranges::find_if(nested_pointer_snapshot.at("inputs"), [](const auto& input) {
        return input.at("path").at("steps").size() == 2U;
    });
    ASSERT_NE(nested_input, nested_pointer_snapshot.at("inputs").end());
    EXPECT_EQ(nested_input->at("bytes")[0], 93U);
    ASSERT_EQ(nested_pointer_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(nested_pointer_snapshot.at("expectedOutputs")[0].at("path").at("steps").size(), 2U);
    EXPECT_EQ(nested_pointer_snapshot.at("expectedOutputs")[0].at("bytes")[0], 94U);
    EXPECT_EQ(nested_pointer_snapshot.at("expectedReturn").at("bytes")[0], 94U);

    const auto& pointer_return_result = result->targets[10];
    ASSERT_EQ(pointer_return_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (pointer_return_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                      : pointer_return_result.diagnostics.front().message);
    ASSERT_EQ(pointer_return_result.snapshots_created, 2U);
    ASSERT_EQ(pointer_return_result.snapshot_files.size(), 2U);
    for (std::size_t index = 0U; index < pointer_return_result.snapshot_files.size(); ++index) {
        std::ifstream pointer_return_stream{output_root / "snapshot_return_argument_pointer" /
                                                pointer_return_result.snapshot_files[index],
                                            std::ios::binary};
        ASSERT_TRUE(pointer_return_stream.good());
        const auto pointer_return_text =
            std::string{std::istreambuf_iterator<char>{pointer_return_stream}, std::istreambuf_iterator<char>{}};
        const auto pointer_return_snapshot = nlohmann::json::parse(pointer_return_text);
        if (index == 0U) {
            EXPECT_EQ(pointer_return_snapshot.at("arguments")[0].at("kind"), "object_pointer");
            EXPECT_EQ(pointer_return_snapshot.at("expectedReturn").at("kind"), "object_pointer");
            EXPECT_EQ(pointer_return_snapshot.at("expectedReturn").at("object").at("objectId"),
                      pointer_return_snapshot.at("arguments")[0].at("object").at("objectId"));
        } else {
            EXPECT_EQ(pointer_return_snapshot.at("arguments")[0].at("kind"), "null_pointer");
            EXPECT_EQ(pointer_return_snapshot.at("expectedReturn").at("kind"), "null_pointer");
        }
        EXPECT_TRUE(pointer_return_snapshot.at("expectedReturn").at("bytes").empty());
    }

    const auto& floating_result = result->targets[11];
    ASSERT_EQ(floating_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (floating_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                : floating_result.diagnostics.front().message);
    ASSERT_EQ(floating_result.snapshots_created, 1U);
    ASSERT_EQ(floating_result.snapshot_files.size(), 1U);
    std::ifstream floating_stream{output_root / "snapshot_add_float" / floating_result.snapshot_files.front(),
                                  std::ios::binary};
    ASSERT_TRUE(floating_stream.good());
    const auto floating_text =
        std::string{std::istreambuf_iterator<char>{floating_stream}, std::istreambuf_iterator<char>{}};
    const auto floating_snapshot = nlohmann::json::parse(floating_text);
    ASSERT_EQ(floating_snapshot.at("arguments").size(), 2U);
    EXPECT_EQ(floating_snapshot.at("arguments")[0].at("bytes")[7], 64U);
    EXPECT_EQ(floating_snapshot.at("arguments")[1].at("bytes")[6], 240U);
    EXPECT_EQ(floating_snapshot.at("arguments")[1].at("bytes")[7], 63U);
    ASSERT_TRUE(floating_snapshot.at("expectedReturn").is_object());
    EXPECT_EQ(floating_snapshot.at("expectedReturn").at("bytes")[6], 16U);
    EXPECT_EQ(floating_snapshot.at("expectedReturn").at("bytes")[7], 64U);

    const auto& indexed_result = result->targets[12];
    ASSERT_EQ(indexed_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (indexed_result.diagnostics.empty() ? "No target diagnostics were provided."
                                               : indexed_result.diagnostics.front().message);
    ASSERT_EQ(indexed_result.snapshots_created, 1U);
    ASSERT_EQ(indexed_result.snapshot_files.size(), 1U);
    std::ifstream indexed_stream{output_root / "snapshot_indexed_increment" / indexed_result.snapshot_files.front(),
                                 std::ios::binary};
    ASSERT_TRUE(indexed_stream.good());
    const auto indexed_text =
        std::string{std::istreambuf_iterator<char>{indexed_stream}, std::istreambuf_iterator<char>{}};
    const auto indexed_snapshot = nlohmann::json::parse(indexed_text);
    ASSERT_EQ(indexed_snapshot.at("arguments").size(), 2U);
    EXPECT_EQ(indexed_snapshot.at("arguments")[1].at("bytes")[0], 2U);
    ASSERT_EQ(indexed_snapshot.at("inputs").size(), 1U);
    EXPECT_EQ(indexed_snapshot.at("inputs")[0].at("path").at("byteOffset"), 8U);
    EXPECT_EQ(indexed_snapshot.at("inputs")[0].at("bytes")[0], 12U);
    ASSERT_EQ(indexed_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(indexed_snapshot.at("expectedOutputs")[0].at("path").at("byteOffset"), 8U);
    EXPECT_EQ(indexed_snapshot.at("expectedOutputs")[0].at("bytes")[0], 13U);
    EXPECT_EQ(indexed_snapshot.at("expectedReturn").at("bytes")[0], 13U);

    // The helper waits while a second trace thread mutates the observed global, so the interval audit must reject the
    // otherwise readable snapshot instead of recording a false-positive standalone invocation.
    const auto& concurrent_result = result->targets[13];
    EXPECT_EQ(concurrent_result.status, core::contracts::TraceTestSnapshotTargetStatus::unsupported);
    EXPECT_EQ(concurrent_result.invocations_scanned, 1U);
    EXPECT_EQ(concurrent_result.snapshots_created, 0U);
    EXPECT_TRUE(std::ranges::any_of(concurrent_result.diagnostics, [](const auto& item) {
        return item.code == core::SnapshotDiagnosticCode::non_hermetic_state &&
               item.message.find("Another trace thread wrote memory reachable") != std::string::npos;
    }));

    // The eight-byte type remains unresolved, but fixed-offset loads and stores prove that this positional value is an
    // object address; the isolated snapshot must preserve its object identity instead of serializing the trace VA.
    auto unresolved_pointer = make_pointer_target(executable, output_root / "snapshot_unknown_pointer", pointer_rva);
    unresolved_pointer.function.signature->parameters[0].type = core::DataTypeId{"undefined8"};
    unresolved_pointer.function.signature->parameters[0].indirect = true;
    unresolved_pointer.parameter_types[0] =
        core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unknown, 8U, false};
    unresolved_pointer.prototype_fingerprint = "snapshot_increment(undefined8-indirect)->u32-v1";
    core::contracts::TraceTestSnapshotRequest unresolved_pointer_request;
    unresolved_pointer_request.trace_path = trace;
    unresolved_pointer_request.targets.push_back(std::move(unresolved_pointer));
    core::contracts::OperationContext unresolved_pointer_context;
    unresolved_pointer_context.operation_id = core::OperationId{"snapshot-unknown-pointer-rejection"};
    const auto unresolved_pointer_result = (*service)
                                               ->create_function_test_snapshots(std::move(unresolved_pointer_request),
                                                                                std::move(unresolved_pointer_context))
                                               .get();
    ASSERT_TRUE(unresolved_pointer_result) << unresolved_pointer_result.error().message;
    ASSERT_EQ(unresolved_pointer_result->targets.size(), 1U);
    ASSERT_EQ(unresolved_pointer_result->targets[0].status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (unresolved_pointer_result->targets[0].diagnostics.empty()
                ? "No target diagnostics were provided."
                : unresolved_pointer_result->targets[0].diagnostics.front().message);
    ASSERT_EQ(unresolved_pointer_result->targets[0].snapshots_created, 1U);
    ASSERT_EQ(unresolved_pointer_result->targets[0].snapshot_files.size(), 1U);
    std::ifstream unresolved_pointer_stream{output_root / "snapshot_unknown_pointer" /
                                                unresolved_pointer_result->targets[0].snapshot_files.front(),
                                            std::ios::binary};
    ASSERT_TRUE(unresolved_pointer_stream.good());
    const auto unresolved_pointer_snapshot = nlohmann::json::parse(
        std::string{std::istreambuf_iterator<char>{unresolved_pointer_stream}, std::istreambuf_iterator<char>{}});
    EXPECT_EQ(unresolved_pointer_snapshot.at("arguments")[0].at("kind"), "object_pointer");
    EXPECT_FALSE(unresolved_pointer_snapshot.at("expectedOutputs").empty());

    // Pointer-sized unknown data with an indirect-parameter marker stays unsupported unless the body proves memory
    // use, preventing a raw address from escaping into a purportedly portable scalar snapshot.
    auto unproven_indirect_value =
        make_scalar_target(executable, output_root / "snapshot_unproven_indirect_value", scalar_rva, add_output_rva);
    unproven_indirect_value.function.signature->parameters[0].indirect = true;
    core::contracts::TraceTestSnapshotRequest unproven_indirect_request;
    unproven_indirect_request.trace_path = trace;
    unproven_indirect_request.targets.push_back(std::move(unproven_indirect_value));
    core::contracts::OperationContext unproven_indirect_context;
    unproven_indirect_context.operation_id = core::OperationId{"snapshot-unproven-indirect-rejection"};
    const auto unproven_indirect_result =
        (*service)
            ->create_function_test_snapshots(std::move(unproven_indirect_request), std::move(unproven_indirect_context))
            .get();
    ASSERT_TRUE(unproven_indirect_result) << unproven_indirect_result.error().message;
    ASSERT_EQ(unproven_indirect_result->targets.size(), 1U);
    EXPECT_EQ(unproven_indirect_result->targets[0].status, core::contracts::TraceTestSnapshotTargetStatus::unsupported);
    EXPECT_EQ(unproven_indirect_result->targets[0].snapshots_created, 0U);
    EXPECT_TRUE(std::ranges::any_of(unproven_indirect_result->targets[0].diagnostics, [](const auto& item) {
        return item.code == core::SnapshotDiagnosticCode::unsupported_abi &&
               item.message.find("not proven as an object root") != std::string::npos;
    }));
    EXPECT_FALSE(std::filesystem::exists(output_root / "snapshot_unproven_indirect_value"));

    // An aggregate return remains outside the mock ABI; the diagnostic must identify the exact CALL and rejected
    // callee descriptor so the analysis failure can be distinguished from trace or replay failures.
    auto unsupported_callee_return =
        make_direct_call_target(executable, output_root / "snapshot_unsupported_callee_return", caller_rva, callee_rva);
    auto& unsupported_callee = unsupported_callee_return.call_targets.front();
    unsupported_callee.signature.parameters.clear();
    unsupported_callee.parameter_types.clear();
    unsupported_callee.signature.return_type = core::DataTypeId{"snapshot_unsupported_return"};
    unsupported_callee.return_type =
        core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::structure, 16U, false};
    core::contracts::TraceTestSnapshotRequest unsupported_callee_return_request;
    unsupported_callee_return_request.trace_path = trace;
    unsupported_callee_return_request.targets.push_back(std::move(unsupported_callee_return));
    core::contracts::OperationContext unsupported_callee_return_context;
    unsupported_callee_return_context.operation_id = core::OperationId{"snapshot-unsupported-callee-return"};
    const auto unsupported_callee_return_result =
        (*service)
            ->create_function_test_snapshots(std::move(unsupported_callee_return_request),
                                             std::move(unsupported_callee_return_context))
            .get();
    ASSERT_TRUE(unsupported_callee_return_result) << unsupported_callee_return_result.error().message;
    ASSERT_EQ(unsupported_callee_return_result->targets.size(), 1U);
    const auto& rejected_callee_target = unsupported_callee_return_result->targets.front();
    ASSERT_EQ(rejected_callee_target.status, core::contracts::TraceTestSnapshotTargetStatus::unsupported);
    ASSERT_FALSE(rejected_callee_target.diagnostics.empty());
    const auto& callee_diagnostic = rejected_callee_target.diagnostics.front().message;
    EXPECT_NE(callee_diagnostic.find(std::format("CALL instruction 0x{:x}", caller_rva)), std::string::npos)
        << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find("p-code=CALL, fallthrough="), std::string::npos) << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find(std::format("fallthrough=0x{:x}:p-code=CALL", caller_rva + 1U)), std::string::npos)
        << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find(std::format("callee='{}'+RVA 0x{:x}", executable.filename().string(), callee_rva)),
              std::string::npos)
        << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find("architecture='x86:LE:64:default', pointerWidth=64"), std::string::npos)
        << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find("argumentCount=0, parameterABI=[]"), std::string::npos) << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find("return={kind=structure, width=16B, type='snapshot_unsupported_return', "
                                     "declaredStorage=none}"),
              std::string::npos)
        << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find("reason:"), std::string::npos) << callee_diagnostic;
    std::filesystem::remove_all(output_root, ignored);
#endif
}

} // namespace
} // namespace recode::services::debugger::win_ttd::analysis::tests
