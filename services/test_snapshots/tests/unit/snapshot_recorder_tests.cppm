// Module purpose: These tests exercise the provider-independent recorder with compiled native fixtures and a scripted
// debugger provider. Each scenario supplies complete schemas, records a deterministic state timeline, and compares the
// entire canonical JSON document against a reviewed golden file.
module;

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

export module recode.service.test_snapshots.tests.recorder;

import std;
import recode.core;
import recode.core.contracts.debugger;
import recode.service.test_snapshots.snapshot_recorder;
import recode.service.test_snapshots.snapshot_json;
import recode.service.test_snapshots.tests.support;
import recode.test_snapshot.fixtures;

namespace recode::services::test_snapshots::tests {
namespace core = recode::core;

namespace snapshot_test_detail {

/// Defines stable target memory ranges used by all recorder scenarios.
inline constexpr std::uint64_t primary_memory = 0x400000U;
/// Defines a second target allocation used to test nested objects and pointer aliases.
inline constexpr std::uint64_t secondary_memory = 0x500000U;
/// Defines the synthetic stack pointer used by entry and pre-CALL argument layouts.
inline constexpr std::uint64_t test_stack = 0x800000U;

/// Encodes one unsigned value into exact little-endian target bytes.
/// @param value Unsigned scalar or pointer bit pattern to encode.
/// @param width Exact number of low-order bytes to return.
/// @return Little-endian byte sequence of the requested width.
[[nodiscard]] std::vector<core::Byte> little_endian(std::uint64_t value, std::size_t width) {
    std::vector<core::Byte> result(width);
    for (std::size_t index = 0U; index < width; ++index)
        result[index] = static_cast<core::Byte>((value >> (index * 8U)) & 0xffU);
    return result;
}

/// Encodes a signed fixture integer without changing its 32-bit two's-complement representation.
/// @param value Signed value used by the native test fixture.
/// @return Four little-endian bytes matching an i32 target value.
[[nodiscard]] std::vector<core::Byte> i32_bytes(std::int32_t value) {
    return little_endian(static_cast<std::uint32_t>(value), 4U);
}

/// Creates a request binding for one register or stack argument/result.
/// @param id Stable schema-local binding key.
/// @param role Producer-supplied argument, result, or auxiliary role.
/// @param type Stable producer-supplied type identity.
/// @param width Exact byte width captured from the ABI storage.
/// @param register_name Register containing the requested value, or empty when stack_offset is present.
/// @param argument_index Optional zero-based ABI argument ordinal.
/// @param encoding Raw, data-pointer, or code-pointer interpretation.
/// @param stack_offset Optional signed displacement from the phase-specific stack pointer.
/// @return Complete explicit binding recipe without inferred ABI behavior.
[[nodiscard]] core::SnapshotBindingSchema binding(std::string id, std::string role, std::string type,
                                                  std::uint32_t width, std::string register_name,
                                                  std::optional<std::uint32_t> argument_index = std::nullopt,
                                                  core::SnapshotCellEncoding encoding = core::SnapshotCellEncoding::bytes,
                                                  std::optional<std::int64_t> stack_offset = std::nullopt) {
    return core::SnapshotBindingSchema{.binding_id = std::move(id),
                                       .role = std::move(role),
                                       .argument_index = argument_index,
                                       .type_id = std::move(type),
                                       .register_name = std::move(register_name),
                                       .stack_pointer_offset = stack_offset,
                                       .width = width,
                                       .encoding = encoding};
}

/// Creates a register-rooted object whose address is pinned when its containing schema is entered.
/// @param id Stable object key referenced by the schema's cells.
/// @param register_name Register holding the target pointer at this boundary.
/// @param byte_size Exact object view size.
/// @param alignment Required power-of-two base alignment, or zero for no constraint.
/// @param steps Optional caller-prepared additions and pointer loads after the register root.
/// @return Complete fixed-extent object recipe.
[[nodiscard]] core::SnapshotObjectSchema register_object(
    std::string id, std::string register_name, std::uint64_t byte_size, std::uint32_t alignment = 1U,
    std::vector<core::SnapshotAddressStep> steps = {}) {
    core::SnapshotAddressRoot root;
    root.kind = core::SnapshotAddressRootKind::register_value;
    root.register_name = std::move(register_name);
    return core::SnapshotObjectSchema{.object_id = std::move(id),
                                      .base = core::SnapshotAddressExpression{std::move(root), std::move(steps)},
                                      .extent_kind = core::SnapshotExtentKind::fixed,
                                      .fixed_bytes = byte_size,
                                      .element_stride = 1U,
                                      .maximum_elements = 1U,
                                      .alignment = alignment,
                                      .on_null = core::SnapshotNullPolicy::error};
}

/// Creates an object rooted at a module-qualified data symbol.
/// @param id Stable schema-local object key referenced by cells.
/// @param symbol Exact provider-visible global data symbol.
/// @param byte_size Exact global storage size captured by this view.
/// @param alignment Required power-of-two address alignment, or zero for no constraint.
/// @return Fixed-size symbol-rooted object recipe.
[[nodiscard]] core::SnapshotObjectSchema symbol_object(std::string id, std::string symbol,
                                                       std::uint64_t byte_size, std::uint32_t alignment = 1U) {
    core::SnapshotAddressRoot root;
    root.kind = core::SnapshotAddressRootKind::module_symbol;
    root.module = "fixture.exe";
    root.symbol = std::move(symbol);
    return core::SnapshotObjectSchema{.object_id = std::move(id),
                                      .base = core::SnapshotAddressExpression{std::move(root), {}},
                                      .extent_kind = core::SnapshotExtentKind::fixed,
                                      .fixed_bytes = byte_size,
                                      .element_stride = 1U,
                                      .maximum_elements = 1U,
                                      .alignment = alignment,
                                      .on_null = core::SnapshotNullPolicy::error};
}

/// Creates an object rooted at a pointer saved by a prior ENTER schema.
/// @param id Stable object key referenced by the output schema's cells.
/// @param source_schema Earlier schema whose dynamic object map contains the root.
/// @param source_object Earlier schema's object key whose entry address must remain pinned.
/// @param byte_size Exact output view size.
/// @param alignment Required power-of-two address alignment, or zero for no constraint.
/// @return Bound-object-rooted fixed extent for a later call/LEAVE phase.
[[nodiscard]] core::SnapshotObjectSchema saved_object(std::string id, std::string source_schema,
                                                      std::string source_object, std::uint64_t byte_size,
                                                      std::uint32_t alignment = 1U) {
    core::SnapshotAddressRoot root;
    root.kind = core::SnapshotAddressRootKind::bound_object;
    root.schema_id = std::move(source_schema);
    root.object_id = std::move(source_object);
    return core::SnapshotObjectSchema{.object_id = std::move(id),
                                      .base = core::SnapshotAddressExpression{std::move(root), {}},
                                      .extent_kind = core::SnapshotExtentKind::fixed,
                                      .fixed_bytes = byte_size,
                                      .element_stride = 1U,
                                      .maximum_elements = 1U,
                                      .alignment = alignment,
                                      .on_null = core::SnapshotNullPolicy::error};
}

/// Creates one explicit scalar or array memory cell within a declared object.
/// @param id Stable memory leaf key.
/// @param object_id Object containing the first value.
/// @param offset Byte displacement from the object view.
/// @param width Bytes per element.
/// @param count Exact fixed element count.
/// @param stride Distance between element starts, or zero for packed values.
/// @param read Whether the original target or callee may read this cell.
/// @param write Whether the original target or callee may write this cell.
/// @param encoding Whether each element is opaque data or a normalized pointer.
/// @return Complete fixed-count cell recipe.
[[nodiscard]] core::SnapshotCellSchema cell(std::string id, std::string object_id, std::uint64_t offset,
                                            std::uint32_t width, std::uint32_t count, std::uint32_t stride,
                                            bool read, bool write,
                                            core::SnapshotCellEncoding encoding = core::SnapshotCellEncoding::bytes) {
    return core::SnapshotCellSchema{.cell_id = std::move(id),
                                    .object_id = std::move(object_id),
                                    .offset = offset,
                                    .element_width = width,
                                    .count_kind = core::SnapshotCountKind::fixed,
                                    .fixed_count = count,
                                    .maximum_count = count,
                                    .stride = stride,
                                    .read = read,
                                    .write = write,
                                    .encoding = encoding};
}

/// Holds one complete test request together with its scripted debugger provider and native fixture identity.
struct SnapshotCase {
    /// Name-based fixture descriptor selected from the separately compiled executable module.
    const recode::test_snapshot::fixtures::FixtureFunction* fixture{};
    /// Session exposing both normal inspection and optional execution-control contracts.
    std::unique_ptr<FakeDebuggerSession> session;
    /// Target ENTER schema under construction before it is frozen into the request.
    core::SnapshotCaptureSchema enter;
    /// Complete recording request populated with target, callee, call-site, and ABI facts.
    core::SnapshotRecordingRequest request;
    /// Runtime base of the fake target image containing compiled fixture entries and supplied call sites.
    std::uint64_t module_base{};
    /// Current call-site ordinal used to assign deterministic synthetic instruction addresses.
    std::uint32_t next_site{};
};

/// Registers a fixture and constructs default request, module, register, and target-entry state.
/// @param fixture_name Exact compiled fixture name selected by the scenario.
/// @return Mutable test case ready for one explicit schema recipe.
[[nodiscard]] SnapshotCase begin_case(std::string_view fixture_name) {
    using namespace recode::test_snapshot::fixtures;
    const auto* fixture = find_fixture(fixture_name);
    if (fixture == nullptr)
        throw std::runtime_error("Requested native snapshot fixture is not compiled.");
    auto session = std::make_unique<FakeDebuggerSession>();
    session->clear_modules();
    const auto target_address = static_cast<std::uint64_t>(fixture->address);
    const auto module_base = target_address & ~0xffffULL;
    session->add_module("fixture.exe", module_base, 0x400000U);
    session->add_symbol(std::string{fixture_name}, target_address);
    session->add_symbol("target.ret", module_base + 0x200000U);
    session->add_symbol("fixture_global_counter", module_base + 0x300000U);
    session->add_symbol("snapshot.old_value", module_base + 0x300100U);
    session->add_symbol("snapshot.new_value", module_base + 0x300200U);
    session->set_register("rcx", primary_memory);
    session->set_register("rdx", primary_memory + 0x100U);
    session->set_register("r8", primary_memory + 0x200U);
    session->set_register("r9", primary_memory + 0x300U);
    session->set_register("rsp", test_stack);
    session->set_register("rax", 0U);
    session->set_register_bytes("xmm0", little_endian(0U, 16U));
    session->set_register_bytes("xmm1", little_endian(0U, 16U));
    session->set_register_bytes("xmm2", little_endian(0U, 16U));

    core::SnapshotRecordingRequest request;
    request.operation_id = core::OperationId{"snapshot-test:" + std::string{fixture_name}};
    request.target_key = std::string{fixture_name};
    request.target = core::SnapshotAddressSelector{"fixture.exe", std::string{fixture_name}, std::nullopt};
    request.enter_schema_id = "target.enter";
    request.leave_schema_id = "target.leave";
    request.return_sites.push_back(core::SnapshotAddressSelector{"fixture.exe", "target.ret", std::nullopt});
    request.abi = core::SnapshotAbiSchema{"x86_64", 8U, core::debugger::ByteOrder::little,
                                          "windows_x64", "rsp"};
    request.thread = core::debugger::ThreadId{"thread-1"};
    request.limits.default_array_elements = 8U;
    request.limits.maximum_memory_bytes = 4096U;
    request.limits.maximum_objects = 64U;
    request.limits.maximum_calls = 64U;

    core::SnapshotCaptureSchema enter;
    enter.schema_id = "target.enter";
    enter.fingerprint = "fixture-schema-v1";
    enter.phase = core::SnapshotObservationPhase::target_enter;
    return SnapshotCase{fixture, std::move(session), std::move(enter), std::move(request), module_base, 0U};
}

/// Registers one synthetic in-module callee identity unless the named fixture already has a concrete entry address.
/// @param test Mutable case that owns the image module and symbol map.
/// @param symbol Stable callee symbol supplied by the schema producer.
/// @return Module-qualified identity resolved by the recorder before it acquires execution control.
[[nodiscard]] core::SnapshotAddressSelector local_callee_identity(SnapshotCase& test, std::string symbol) {
    if (symbol != test.fixture->name)
        test.session->add_symbol(symbol, test.module_base + 0x8000U);
    return core::SnapshotAddressSelector{"fixture.exe", std::move(symbol), std::nullopt};
}

/// Adds a callee descriptor and its caller-authored ENTER and LEAVE schemas.
/// @param test Mutable request receiving the callee and both observation phases.
/// @param key Stable mock dispatch key used by one or more call sites.
/// @param identity Module-qualified local or external function identity.
/// @param enter Callee input schema observed at the caller's pre-CALL stop.
/// @param leave Callee output schema observed after exact Step Over returns.
void add_callee(SnapshotCase& test, std::string key, core::SnapshotAddressSelector identity,
                core::SnapshotCaptureSchema enter, core::SnapshotCaptureSchema leave) {
    enter.schema_id = key + ".enter";
    enter.fingerprint = "fixture-callee-v1";
    enter.phase = core::SnapshotObservationPhase::before_call;
    leave.schema_id = key + ".leave";
    leave.fingerprint = "fixture-callee-v1";
    leave.phase = core::SnapshotObservationPhase::after_call;
    test.request.callees.push_back(core::SnapshotCalleeSchema{key, std::move(identity), enter.schema_id,
                                                              leave.schema_id});
    test.request.schemas.push_back(std::move(enter));
    test.request.schemas.push_back(std::move(leave));
}

/// Creates one result-only callee LEAVE schema for a named register.
/// @param register_name ABI result register, such as RAX or XMM0.
/// @param width Exact low-byte result slice to capture.
/// @param type Producer-supplied return type identity.
/// @return Boundary schema containing one result binding.
[[nodiscard]] core::SnapshotCaptureSchema result_schema(std::string register_name, std::uint32_t width,
                                                        std::string type = "i32") {
    core::SnapshotCaptureSchema schema;
    schema.bindings.push_back(binding("result", "result", std::move(type), width, std::move(register_name)));
    return schema;
}

/// Adds one mock or passthrough call site plus its fake boundary and exact call-return effect.
/// @param test Mutable case that receives the site selectors and scripted execution steps.
/// @param key Stable site key used in the serialized call record.
/// @param mode Whether the site is recorded for a mock or stepped over without a mock record.
/// @param callee_key Mock schema key; empty for passthrough calls.
/// @param before_registers Register values at the pre-instruction CALL boundary.
/// @param after_registers Register values at the exact caller continuation.
/// @param before_writes Target instruction writes applied before the CALL executes.
/// @param after_writes Callee writes applied while Step Over executes the original call.
void add_site(SnapshotCase& test, std::string key, core::SnapshotCallMode mode, std::string callee_key,
              std::map<std::string, std::vector<core::Byte>, std::less<>> before_registers = {},
              std::map<std::string, std::vector<core::Byte>, std::less<>> after_registers = {},
              std::vector<MemoryWrite> before_writes = {}, std::vector<MemoryWrite> after_writes = {}) {
    const auto call_symbol = "site." + key + ".call";
    const auto continuation_symbol = "site." + key + ".continuation";
    const auto ordinal = test.next_site++;
    const auto call_address = test.module_base + 0x100000U + static_cast<std::uint64_t>(ordinal) * 0x40U;
    const auto continuation_address = test.module_base + 0x180000U + static_cast<std::uint64_t>(ordinal) * 0x40U;
    test.session->add_symbol(call_symbol, call_address);
    test.session->add_symbol(continuation_symbol, continuation_address);
    test.request.call_sites.push_back(core::SnapshotCallSiteSchema{
        key,
        core::SnapshotAddressSelector{"fixture.exe", call_symbol, std::nullopt},
        core::SnapshotAddressSelector{"fixture.exe", continuation_symbol, std::nullopt},
        std::move(callee_key), mode});
    test.session->queue_boundary(ScriptedBoundary{core::SnapshotExecutionBoundaryKind::call_instruction,
                                                 call_symbol, std::move(before_writes), std::move(before_registers)});
    test.session->add_call_effect(ScriptedCallEffect{call_symbol, std::move(after_writes),
                                                     std::move(after_registers)});
}

/// Finalizes a scenario by adding the target result schema, RET stop, and any target memory writes before return.
/// @param test Mutable scenario whose complete request is being finished.
/// @param result_register Register containing the target's ABI result.
/// @param result_bytes Exact target result bytes visible before RET executes.
/// @param result_type Producer-supplied target result type identity.
/// @param return_writes Target writes performed after its last call and before RET.
void finish_case(SnapshotCase& test, std::string result_register = "rax",
                 std::vector<core::Byte> result_bytes = i32_bytes(1), std::string result_type = "i32",
                 std::vector<MemoryWrite> return_writes = {}) {
    test.request.schemas.push_back(std::move(test.enter));
    auto leave = result_schema(result_register, static_cast<std::uint32_t>(result_bytes.size()),
                               std::move(result_type));
    leave.schema_id = "target.leave";
    leave.fingerprint = "fixture-schema-v1";
    leave.phase = core::SnapshotObservationPhase::target_leave;
    test.request.schemas.push_back(std::move(leave));
    test.session->add_symbol("target.ret", test.module_base + 0x200000U);
    test.session->queue_boundary(ScriptedBoundary{core::SnapshotExecutionBoundaryKind::target_return,
                                                 "target.ret", std::move(return_writes),
                                                 {{result_register, std::move(result_bytes)}}});
}

/// Builds one explicit schema and scripted trace for a distinct native recorder scenario.
/// @param scenario Stable scenario key selected by the parameterized golden test.
/// @return Complete recorder request, fake session, and compiled function descriptor.
[[nodiscard]] SnapshotCase make_case(std::string_view scenario) {
    using core::SnapshotCallMode;
    SnapshotCase test;
    if (scenario == "add_i32") {
        test = begin_case("fixture_add_i32");
        test.enter.bindings = {binding("arg.left", "argument", "i32", 4U, "rcx", 0U),
                               binding("arg.right", "argument", "i32", 4U, "rdx", 1U)};
        test.session->set_register("rcx", 7U, 4U);
        test.session->set_register("rdx", static_cast<std::uint32_t>(-2), 4U);
        finish_case(test, "rax", i32_bytes(5));
    } else if (scenario == "mix_fp") {
        test = begin_case("fixture_mix_fp");
        test.enter.bindings = {binding("arg.seed", "argument", "i32", 4U, "rcx", 0U),
                               binding("arg.wide", "argument", "f64", 8U, "xmm1", 1U),
                               binding("arg.narrow", "argument", "f32", 4U, "xmm2", 2U)};
        test.session->set_register("rcx", 3U, 4U);
        test.session->set_register("xmm1", std::bit_cast<std::uint64_t>(1.5), 8U);
        test.session->set_register("xmm2", std::bit_cast<std::uint32_t>(2.0F), 4U);
        finish_case(test, "xmm0", little_endian(std::bit_cast<std::uint64_t>(6.5), 8U), "f64");
    } else if (scenario == "global_add") {
        test = begin_case("fixture_global_add");
        test.enter.bindings.push_back(binding("arg.amount", "argument", "i32", 4U, "rcx", 0U));
        test.enter.objects.push_back(symbol_object("counter", "fixture_global_counter", 4U, 4U));
        test.enter.cells.push_back(cell("counter.value", "counter", 0U, 4U, 1U, 0U, true, true));
        test.session->set_register("rcx", 2U, 4U);
        test.session->set_memory(test.module_base + 0x300000U, i32_bytes(40));
        finish_case(test, "rax", i32_bytes(42), "i32",
                    {MemoryWrite{test.module_base + 0x300000U, i32_bytes(42)}});
    } else if (scenario == "write_fields") {
        test = begin_case("fixture_write_fields");
        test.enter.bindings = {binding("arg.input", "argument", "i32", 4U, "rcx", 0U),
                               binding("arg.output", "argument", "i32*", 8U, "rdx", 1U,
                                       core::SnapshotCellEncoding::data_pointer),
                               binding("arg.guard", "argument", "i32*", 8U, "r8", 2U,
                                       core::SnapshotCellEncoding::data_pointer)};
        test.enter.objects = {register_object("output", "rdx", 4U, 4U),
                              register_object("guard", "r8", 4U, 4U)};
        test.enter.cells = {cell("output.value", "output", 0U, 4U, 1U, 0U, false, true),
                            cell("guard.value", "guard", 0U, 4U, 1U, 0U, true, false)};
        test.session->set_register("rcx", 3U, 4U);
        test.session->set_register("rdx", primary_memory + 0x100U);
        test.session->set_register("r8", primary_memory + 0x200U);
        test.session->set_memory(primary_memory + 0x100U, i32_bytes(-99));
        test.session->set_memory(primary_memory + 0x200U, i32_bytes(0x55));
        finish_case(test, "rax", i32_bytes(7), "i32", {MemoryWrite{primary_memory + 0x100U, i32_bytes(7)}});
    } else if (scenario == "nested_path") {
        test = begin_case("fixture_nested_before_call");
        test.enter.bindings.push_back(binding("arg.outer", "argument", "NestedOuter*", 8U, "rcx", 0U,
                                              core::SnapshotCellEncoding::data_pointer));
        test.enter.objects.push_back(register_object("outer", "rcx", 16U, 8U));
        auto child = register_object("child", "rcx", 4U, 4U,
                                     {core::SnapshotAddressStep{core::SnapshotAddressStepKind::add_offset, 8},
                                      core::SnapshotAddressStep{core::SnapshotAddressStepKind::dereference_pointer, 0}});
        test.enter.objects.push_back(std::move(child));
        test.enter.cells = {cell("outer.child", "outer", 8U, 8U, 1U, 0U, true, false,
                                 core::SnapshotCellEncoding::data_pointer),
                            cell("child.value", "child", 0U, 4U, 1U, 0U, true, true)};
        test.session->set_memory(primary_memory + 8U, little_endian(secondary_memory, 8U));
        test.session->set_memory(secondary_memory, i32_bytes(10));

        core::SnapshotCaptureSchema helper_enter;
        helper_enter.objects.push_back(register_object("state", "rcx", 4U, 4U));
        helper_enter.cells.push_back(cell("state.value", "state", 0U, 4U, 1U, 0U, true, true));
        core::SnapshotCaptureSchema helper_leave = result_schema("rax", 4U);
        helper_leave.objects.push_back(saved_object("state", "nested.helper.enter", "state", 4U, 4U));
        helper_leave.cells.push_back(cell("state.value", "state", 0U, 4U, 1U, 0U, false, true));
        add_callee(test, "nested.helper", local_callee_identity(test, "fixture_nested_helper"),
                   std::move(helper_enter), std::move(helper_leave));
        add_site(test, "nested.helper", SnapshotCallMode::mock, "nested.helper",
                 {{"rcx", little_endian(secondary_memory, 8U)}}, {{"rax", i32_bytes(32)}},
                 {MemoryWrite{secondary_memory, i32_bytes(11)}},
                 {MemoryWrite{secondary_memory, i32_bytes(16)}});
        finish_case(test, "rax", i32_bytes(33));
    } else if (scenario == "strlen_window") {
        test = begin_case("fixture_strlen");
        test.enter.bindings.push_back(binding("arg.text", "argument", "char*", 8U, "rcx", 0U,
                                              core::SnapshotCellEncoding::data_pointer));
        auto text = register_object("text", "rcx", 8U, 1U);
        text.extent_kind = core::SnapshotExtentKind::configured_window;
        text.fixed_bytes = 0U;
        text.element_stride = 1U;
        text.maximum_elements = 8U;
        test.enter.objects.push_back(std::move(text));
        auto chars = cell("text.bytes", "text", 0U, 1U, 8U, 0U, true, false);
        chars.count_kind = core::SnapshotCountKind::configured;
        chars.fixed_count = 0U;
        chars.maximum_count = 8U;
        test.enter.cells.push_back(std::move(chars));
        test.session->set_memory(primary_memory, std::array<core::Byte, 8>{'a', 'b', 'c', 0U, 'x', 'x', 'x', 'x'});
        finish_case(test, "rax", little_endian(3U, 8U), "size_t");
    } else if (scenario == "array_count") {
        test = begin_case("fixture_transform_u32");
        test.enter.bindings = {binding("arg.values", "argument", "u32*", 8U, "rcx", 0U,
                                       core::SnapshotCellEncoding::data_pointer),
                               binding("arg.count", "argument", "size_t", 8U, "rdx", 1U)};
        auto values = register_object("values", "rcx", 12U, 4U);
        values.extent_kind = core::SnapshotExtentKind::count_binding;
        values.fixed_bytes = 0U;
        values.count_binding_id = "arg.count";
        values.element_stride = 4U;
        values.maximum_elements = 3U;
        test.enter.objects.push_back(std::move(values));
        auto values_cell = cell("values.items", "values", 0U, 4U, 3U, 0U, true, true);
        values_cell.count_kind = core::SnapshotCountKind::binding;
        values_cell.fixed_count = 0U;
        values_cell.count_binding_id = "arg.count";
        values_cell.maximum_count = 3U;
        test.enter.cells.push_back(std::move(values_cell));
        test.session->set_register("rdx", 3U, 8U);
        test.session->set_memory(primary_memory, std::array<core::Byte, 12>{2, 0, 0, 0, 5, 0, 0, 0, 8, 0, 0, 0});
        finish_case(test, "rax", i32_bytes(18), "i32",
                    {MemoryWrite{primary_memory, {3, 0, 0, 0, 6, 0, 0, 0, 9, 0, 0, 0}}});
    } else if (scenario == "object_array") {
        test = begin_case("fixture_update_object_array");
        test.enter.bindings.push_back(binding("arg.objects", "argument", "FixtureObject*", 8U, "rcx", 0U,
                                              core::SnapshotCellEncoding::data_pointer));
        test.enter.objects.push_back(register_object("objects", "rcx", 32U, 4U));
        test.enter.cells = {cell("objects.value", "objects", 0U, 4U, 2U, 16U, true, true),
                            cell("objects.limit", "objects", 8U, 4U, 2U, 16U, true, false)};
        test.session->set_memory(primary_memory,
                                 std::array<core::Byte, 32>{1, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0,
                                                            2, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0});
        finish_case(test, "rax", i32_bytes(33), "i32",
                    {MemoryWrite{primary_memory, {11, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0,
                                                  22, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0}}});
    } else if (scenario == "pointer_aliases") {
        test = begin_case("fixture_alias_update");
        test.enter.bindings = {binding("arg.first", "argument", "i32*", 8U, "rcx", 0U,
                                       core::SnapshotCellEncoding::data_pointer),
                               binding("arg.interior", "argument", "i32*", 8U, "rdx", 1U,
                                       core::SnapshotCellEncoding::data_pointer),
                               binding("arg.optional", "argument", "i32*", 8U, "r8", 2U,
                                       core::SnapshotCellEncoding::data_pointer)};
        test.enter.objects.push_back(register_object("values", "rcx", 8U, 4U));
        test.enter.cells.push_back(cell("values.items", "values", 0U, 4U, 2U, 0U, true, true));
        test.session->set_register("rdx", primary_memory + 4U);
        test.session->set_register("r8", 0U);
        test.session->set_memory(primary_memory, {4, 0, 0, 0, 9, 0, 0, 0});
        finish_case(test, "rax", i32_bytes(13), "i32",
                    {MemoryWrite{primary_memory + 4U, i32_bytes(13)}});
    } else if (scenario == "call_twice") {
        test = begin_case("fixture_call_twice");
        test.enter.bindings.push_back(binding("arg.seed", "argument", "i32", 4U, "rcx", 0U));
        test.session->set_register("rcx", 3U, 4U);
        core::SnapshotCaptureSchema helper_enter;
        helper_enter.bindings.push_back(binding("arg.value", "argument", "i32", 4U, "rcx", 0U));
        add_callee(test, "scale", local_callee_identity(test, "fixture_scale"),
                   std::move(helper_enter), result_schema("rax", 4U));
        add_site(test, "scale.0", SnapshotCallMode::mock, "scale", {{"rcx", i32_bytes(3)}},
                 {{"rax", i32_bytes(6)}});
        add_site(test, "add_one", SnapshotCallMode::passthrough, {}, {{"rcx", i32_bytes(3)}},
                 {{"rax", i32_bytes(4)}});
        add_site(test, "scale.1", SnapshotCallMode::mock, "scale", {{"rcx", i32_bytes(4)}},
                 {{"rax", i32_bytes(8)}});
        finish_case(test, "rax", i32_bytes(18));
    } else if (scenario == "passthrough_memory") {
        test = begin_case("fixture_before_after");
        test.enter.bindings.push_back(binding("arg.state", "argument", "BeforeAfterState*", 8U, "rcx", 0U,
                                              core::SnapshotCellEncoding::data_pointer));
        test.enter.objects.push_back(register_object("state", "rcx", 4U, 4U));
        test.enter.cells.push_back(cell("state.value", "state", 0U, 4U, 1U, 0U, true, true));
        test.session->set_memory(primary_memory, i32_bytes(10));
        add_site(test, "unmodeled.helper", SnapshotCallMode::passthrough, {},
                 {{"rcx", little_endian(primary_memory, 8U)}}, {},
                 {MemoryWrite{primary_memory, i32_bytes(11)}}, {MemoryWrite{primary_memory, i32_bytes(12)}});
        finish_case(test, "rax", i32_bytes(13));
    } else if (scenario == "callee_effect") {
        test = begin_case("fixture_before_after");
        test.enter.bindings.push_back(binding("arg.state", "argument", "BeforeAfterState*", 8U, "rcx", 0U,
                                              core::SnapshotCellEncoding::data_pointer));
        test.enter.objects.push_back(register_object("state", "rcx", 8U, 4U));
        test.enter.cells = {cell("state.value", "state", 0U, 4U, 1U, 0U, true, true),
                            cell("state.audit", "state", 4U, 4U, 1U, 0U, true, true)};
        test.session->set_memory(primary_memory, {10, 0, 0, 0, 0, 0, 0, 0});
        core::SnapshotCaptureSchema helper_enter;
        helper_enter.objects.push_back(register_object("state", "rcx", 8U, 4U));
        helper_enter.bindings = {binding("arg.state", "argument", "i32*", 8U, "rcx", 0U,
                                         core::SnapshotCellEncoding::data_pointer),
                                 binding("arg.delta", "argument", "i32", 4U, "rdx", 1U)};
        helper_enter.cells.push_back(cell("state.value", "state", 0U, 4U, 1U, 0U, true, true));
        core::SnapshotCaptureSchema helper_leave = result_schema("rax", 4U);
        helper_leave.objects.push_back(saved_object("state", "mutate.enter", "state", 8U, 4U));
        helper_leave.cells.push_back(cell("state.value", "state", 0U, 4U, 1U, 0U, false, true));
        add_callee(test, "mutate", local_callee_identity(test, "fixture_before_after_helper"),
                   std::move(helper_enter), std::move(helper_leave));
        add_site(test, "mutate", SnapshotCallMode::mock, "mutate",
                 {{"rcx", little_endian(primary_memory, 8U)}, {"rdx", i32_bytes(5)}},
                 {{"rax", i32_bytes(32)}}, {MemoryWrite{primary_memory, i32_bytes(11)}},
                 {MemoryWrite{primary_memory, i32_bytes(16)}});
        finish_case(test, "rax", i32_bytes(33), "i32",
                    {MemoryWrite{primary_memory + 4U, i32_bytes(17)}});
    } else if (scenario == "virtual_dispatch") {
        test = begin_case("fixture_virtual_counter_update");
        test.enter.bindings.push_back(binding("arg.receiver", "argument", "FixtureCounter*", 8U, "rcx", 0U,
                                              core::SnapshotCellEncoding::data_pointer));
        test.enter.objects.push_back(register_object("receiver", "rcx", 16U, 8U));
        test.enter.cells = {cell("receiver.vptr", "receiver", 0U, 8U, 1U, 0U, true, false,
                                 core::SnapshotCellEncoding::code_pointer),
                            cell("receiver.value", "receiver", 8U, 4U, 1U, 0U, true, true)};
        const auto method_address = test.module_base + 0x8000U;
        test.session->set_memory(primary_memory, little_endian(method_address, 8U));
        test.session->set_memory(primary_memory + 8U, i32_bytes(5));
        core::SnapshotCaptureSchema method_enter;
        method_enter.objects.push_back(register_object("receiver", "rcx", 16U, 8U));
        method_enter.bindings = {binding("arg.receiver", "argument", "FixtureCounter*", 8U, "rcx", 0U,
                                          core::SnapshotCellEncoding::data_pointer),
                                 binding("arg.amount", "argument", "i32", 4U, "rdx", 1U)};
        method_enter.cells.push_back(cell("receiver.value", "receiver", 8U, 4U, 1U, 0U, true, true));
        core::SnapshotCaptureSchema method_leave = result_schema("rax", 4U);
        method_leave.objects.push_back(saved_object("receiver", "virtual.add.enter", "receiver", 16U, 8U));
        method_leave.cells.push_back(cell("receiver.value", "receiver", 8U, 4U, 1U, 0U, false, true));
        add_callee(test, "virtual.add", local_callee_identity(test, "FixtureCounterImpl::add"),
                   std::move(method_enter), std::move(method_leave));
        add_site(test, "virtual.add", SnapshotCallMode::mock, "virtual.add",
                 {{"rcx", little_endian(primary_memory, 8U)}, {"rdx", i32_bytes(2)}},
                 {{"rax", i32_bytes(7)}}, {}, {MemoryWrite{primary_memory + 8U, i32_bytes(7)}});
        finish_case(test, "rax", i32_bytes(8));
    } else if (scenario == "pointer_retarget") {
        test = begin_case("fixture_retarget_and_return");
        const auto old_address = test.module_base + 0x300100U;
        const auto new_address = test.module_base + 0x300200U;
        test.enter.bindings = {binding("arg.holder", "argument", "i32**", 8U, "rcx", 0U,
                                       core::SnapshotCellEncoding::data_pointer),
                               binding("arg.replacement", "argument", "i32*", 8U, "rdx", 1U,
                                       core::SnapshotCellEncoding::data_pointer)};
        test.enter.objects = {register_object("holder", "rcx", 8U, 8U),
                              symbol_object("old", "snapshot.old_value", 4U, 4U),
                              symbol_object("replacement", "snapshot.new_value", 4U, 4U)};
        test.enter.cells = {cell("holder.target", "holder", 0U, 8U, 1U, 0U, true, true,
                                 core::SnapshotCellEncoding::data_pointer),
                            cell("old.value", "old", 0U, 4U, 1U, 0U, true, true),
                            cell("replacement.value", "replacement", 0U, 4U, 1U, 0U, true, false)};
        test.session->set_memory(primary_memory, little_endian(old_address, 8U));
        test.session->set_register("rdx", new_address, 8U);
        test.session->set_memory(old_address, i32_bytes(1));
        test.session->set_memory(new_address, i32_bytes(9));
        finish_case(test, "rax", i32_bytes(9), "i32",
                    {MemoryWrite{primary_memory, little_endian(new_address, 8U)},
                     MemoryWrite{old_address, i32_bytes(2)}});
    } else if (scenario == "recursive_stack_args") {
        test = begin_case("fixture_recursive8");
        test.enter.bindings = {binding("arg.depth", "argument", "i32", 4U, "rcx", 0U),
                               binding("arg.a", "argument", "i32", 4U, "rdx", 1U),
                               binding("arg.b", "argument", "i32", 4U, "r8", 2U),
                               binding("arg.c", "argument", "i32", 4U, "r9", 3U),
                               binding("arg.d", "argument", "i32", 4U, {}, 4U,
                                       core::SnapshotCellEncoding::bytes, 0x28),
                               binding("arg.e", "argument", "i32", 4U, {}, 5U,
                                       core::SnapshotCellEncoding::bytes, 0x30),
                               binding("arg.f", "argument", "i32", 4U, {}, 6U,
                                       core::SnapshotCellEncoding::bytes, 0x38),
                               binding("arg.g", "argument", "i32", 4U, {}, 7U,
                                       core::SnapshotCellEncoding::bytes, 0x40)};
        test.session->set_register("rcx", 3U, 4U);
        test.session->set_register("rdx", 1U, 4U);
        test.session->set_register("r8", 2U, 4U);
        test.session->set_register("r9", 3U, 4U);
        test.session->set_memory(test_stack + 0x20U, i32_bytes(4));
        test.session->set_memory(test_stack + 0x28U, i32_bytes(4));
        test.session->set_memory(test_stack + 0x30U, i32_bytes(5));
        test.session->set_memory(test_stack + 0x38U, i32_bytes(6));
        test.session->set_memory(test_stack + 0x40U, i32_bytes(7));
        core::SnapshotCaptureSchema recursive_enter;
        recursive_enter.bindings = {binding("arg.depth", "argument", "i32", 4U, "rcx", 0U),
                                    binding("arg.a", "argument", "i32", 4U, "rdx", 1U),
                                    binding("arg.b", "argument", "i32", 4U, "r8", 2U),
                                    binding("arg.c", "argument", "i32", 4U, "r9", 3U),
                                    binding("arg.d", "argument", "i32", 4U, {}, 4U,
                                            core::SnapshotCellEncoding::bytes, 0x20),
                                    binding("arg.e", "argument", "i32", 4U, {}, 5U,
                                            core::SnapshotCellEncoding::bytes, 0x28),
                                    binding("arg.f", "argument", "i32", 4U, {}, 6U,
                                            core::SnapshotCellEncoding::bytes, 0x30),
                                    binding("arg.g", "argument", "i32", 4U, {}, 7U,
                                            core::SnapshotCellEncoding::bytes, 0x38)};
        add_callee(test, "recursive", local_callee_identity(test, "fixture_recursive8"),
                   std::move(recursive_enter), result_schema("rax", 4U));
        add_site(test, "recursive", SnapshotCallMode::mock, "recursive",
                 {{"rcx", i32_bytes(2)}, {"rdx", i32_bytes(1)}, {"r8", i32_bytes(2)}, {"r9", i32_bytes(3)}},
                 {{"rax", i32_bytes(31)}});
        finish_case(test, "rax", i32_bytes(34));
    } else if (scenario == "qsort_arrays") {
        test = begin_case("fixture_qsort");
        test.enter.bindings = {binding("arg.base", "argument", "void*", 8U, "rcx", 0U,
                                       core::SnapshotCellEncoding::data_pointer),
                               binding("arg.count", "argument", "size_t", 8U, "rdx", 1U),
                               binding("arg.width", "argument", "size_t", 8U, "r8", 2U),
                               binding("arg.compare", "argument", "compare_fn", 8U, "r9", 3U,
                                       core::SnapshotCellEncoding::code_pointer)};
        test.enter.objects.push_back(register_object("array", "rcx", 20U, 4U));
        test.enter.cells.push_back(cell("array.items", "array", 0U, 4U, 5U, 0U, true, true));
        test.session->set_register("rdx", 5U, 8U);
        test.session->set_register("r8", 4U, 8U);
        test.session->set_register("r9", test.module_base + 0x9000U, 8U);
        test.session->add_symbol("fixture_compare_i32", test.module_base + 0x9000U);
        test.session->set_memory(primary_memory, {41, 0, 0, 0, 7, 0, 0, 0, 23, 0, 0, 0, 9, 0, 0, 0,
                                                  18, 0, 0, 0});
        core::SnapshotCaptureSchema compare_enter;
        compare_enter.objects = {register_object("left", "rcx", 4U, 4U),
                                 register_object("right", "rdx", 4U, 4U)};
        compare_enter.bindings = {binding("arg.left", "argument", "const void*", 8U, "rcx", 0U,
                                          core::SnapshotCellEncoding::data_pointer),
                                  binding("arg.right", "argument", "const void*", 8U, "rdx", 1U,
                                          core::SnapshotCellEncoding::data_pointer)};
        compare_enter.cells = {cell("left.value", "left", 0U, 4U, 1U, 0U, true, false),
                               cell("right.value", "right", 0U, 4U, 1U, 0U, true, false)};
        add_callee(test, "qsort.compare", local_callee_identity(test, "fixture_compare_i32"),
                   std::move(compare_enter), result_schema("rax", 4U));
        std::array<std::int32_t, 5> values{41, 7, 23, 9, 18};
        std::uint32_t call_ordinal{};
        for (std::size_t end = values.size(); end > 1U; --end) {
            for (std::size_t index = 0U; index + 1U < end; ++index) {
                std::vector<MemoryWrite> prior_target_writes;
                if (call_ordinal != 0U) {
                    std::vector<core::Byte> current_bytes;
                    for (const auto value : values) {
                        auto element = i32_bytes(value);
                        current_bytes.insert(current_bytes.end(), element.begin(), element.end());
                    }
                    prior_target_writes.push_back(MemoryWrite{primary_memory, std::move(current_bytes)});
                }
                const auto left_address = primary_memory + index * sizeof(std::int32_t);
                const auto right_address = primary_memory + (index + 1U) * sizeof(std::int32_t);
                const auto comparison = (values[index] > values[index + 1U]) -
                                        (values[index] < values[index + 1U]);
                add_site(test, "qsort.compare." + std::to_string(call_ordinal), SnapshotCallMode::mock,
                         "qsort.compare",
                         {{"rcx", little_endian(left_address, 8U)}, {"rdx", little_endian(right_address, 8U)}},
                         {{"rax", i32_bytes(comparison)}}, std::move(prior_target_writes));
                if (comparison > 0)
                    std::swap(values[index], values[index + 1U]);
                ++call_ordinal;
            }
        }
        finish_case(test, "rax", little_endian(10U, 8U), "size_t",
                    {MemoryWrite{primary_memory, {7, 0, 0, 0, 9, 0, 0, 0, 18, 0, 0, 0, 23, 0, 0, 0,
                                                  41, 0, 0, 0}}});
        test.request.schemas.back().objects.push_back(saved_object("array", "target.enter", "array", 20U, 4U));
        test.request.schemas.back().cells.push_back(cell("array.items", "array", 0U, 4U, 5U, 0U, false, true));
    } else if (scenario == "external_import") {
        test = begin_case("fixture_external_tick_count");
        test.session->add_module("kernel32.dll", 0x70000000U, 0x100000U);
        test.session->add_symbol("GetTickCount", 0x70001234U);
        core::SnapshotCaptureSchema imported_enter;
        add_callee(test, "kernel.tick_count",
                   core::SnapshotAddressSelector{"kernel32.dll", "GetTickCount", std::nullopt},
                   std::move(imported_enter), result_schema("rax", 4U, "u32"));
        add_site(test, "kernel.tick_count", SnapshotCallMode::mock, "kernel.tick_count", {},
                 {{"rax", little_endian(123456U, 4U)}});
        finish_case(test, "rax", little_endian(123456U, 4U), "u32");
    } else {
        throw std::invalid_argument("Unknown schema snapshot scenario.");
    }
    return test;
}

/// Writes generated JSON under the build directory and compares its complete bytes with the reviewed source golden.
/// @param name Stable scenario key used for both build output and checked-in fixture naming.
/// @param text Canonical serializer output, including its final newline.
void compare_full_golden(std::string_view name, std::string_view text) {
    const auto source = std::filesystem::path{RECODE_TEST_SNAPSHOT_SOURCE_DIR} / (std::string{name} + ".json");
    const auto generated = std::filesystem::path{RECODE_TEST_SNAPSHOT_OUTPUT_DIR} / (std::string{name} + ".json");
    std::filesystem::create_directories(generated.parent_path());
    {
        std::ofstream output(generated, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(output.is_open()) << "Unable to create generated snapshot: " << generated.string();
        output.write(text.data(), static_cast<std::streamsize>(text.size()));
        ASSERT_TRUE(output.good()) << "Unable to write generated snapshot: " << generated.string();
    }
#if RECODE_TEST_SNAPSHOT_MODE_REWRITE
    std::filesystem::create_directories(source.parent_path());
    std::ofstream output(source, std::ios::binary | std::ios::trunc);
    ASSERT_TRUE(output.is_open()) << "Unable to rewrite golden snapshot: " << source.string();
    output.write(text.data(), static_cast<std::streamsize>(text.size()));
    ASSERT_TRUE(output.good()) << "Unable to write golden snapshot: " << source.string();
#else
    ASSERT_TRUE(std::filesystem::exists(source)) << "Missing reviewed snapshot golden: " << source.string();
    std::ifstream input(source, std::ios::binary);
    ASSERT_TRUE(input.is_open()) << "Unable to read snapshot golden: " << source.string();
    std::string expected{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    // Source fixtures may use CRLF on Windows, but serializer output has one canonical LF representation.
    for (std::size_t offset = 0; (offset = expected.find("\r\n", offset)) != std::string::npos;)
        expected.erase(offset, 1U);
    EXPECT_EQ(expected, text) << "Complete snapshot differs; generated file: " << generated.string();
#endif
}

/// Builds one complete small schema used to verify the public recording-schema JSON round trip.
/// @return Valid target ENTER/LEAVE schemas with a register-rooted writable memory cell.
[[nodiscard]] core::SnapshotRecordingRequest recording_schema_parser_fixture() {
    core::SnapshotRecordingRequest request;
    request.target_key = "fixture.snapshot-schema-parser";
    request.target = {"fixture.exe", "target.main", std::nullopt};
    request.enter_schema_id = "target.enter";
    request.leave_schema_id = "target.leave";
    request.return_sites.push_back({"fixture.exe", "target.return", std::nullopt});
    request.abi = {"x86:LE:64:default", 8U, core::debugger::ByteOrder::little, "windows-x64", "rsp"};

    core::SnapshotCaptureSchema enter;
    enter.schema_id = request.enter_schema_id;
    enter.fingerprint = "parser-fixture-enter-v1";
    enter.phase = core::SnapshotObservationPhase::target_enter;
    core::SnapshotObjectSchema object;
    object.object_id = "target.memory";
    object.base.root.kind = core::SnapshotAddressRootKind::register_value;
    object.base.root.register_name = "rcx";
    object.fixed_bytes = 4U;
    object.extent_kind = core::SnapshotExtentKind::fixed;
    object.element_stride = 4U;
    object.maximum_elements = 1U;
    enter.objects.push_back(object);
    enter.cells.push_back(core::SnapshotCellSchema{
        .cell_id = "target.memory.value",
        .object_id = object.object_id,
        .offset = 0U,
        .element_width = 4U,
        .count_kind = core::SnapshotCountKind::fixed,
        .fixed_count = 1U,
        .maximum_count = 1U,
        .stride = 4U,
        .read = true,
        .write = true,
        .encoding = core::SnapshotCellEncoding::bytes,
    });

    core::SnapshotCaptureSchema leave;
    leave.schema_id = request.leave_schema_id;
    leave.fingerprint = "parser-fixture-leave-v1";
    leave.phase = core::SnapshotObservationPhase::target_leave;
    leave.bindings.push_back(core::SnapshotBindingSchema{
        .binding_id = "result.rax",
        .role = "result",
        .type_id = "i32",
        .register_name = "rax",
        .width = 4U,
        .encoding = core::SnapshotCellEncoding::bytes,
    });
    request.schemas = {std::move(enter), std::move(leave)};
    return request;
}

} // namespace snapshot_test_detail

/// Names the scenario key type so one parameterized fixture executes each compiled function protocol variant.
class SnapshotRecorderGoldenTest : public testing::TestWithParam<std::string> {};

/// Records a complete snapshot for one native fixture and verifies exact stable JSON text.
TEST_P(SnapshotRecorderGoldenTest, RecordsCompleteSchemaSnapshotText) {
    const auto scenario = GetParam();
    auto test = snapshot_test_detail::make_case(scenario);
    ASSERT_NE(test.fixture, nullptr);
    ASSERT_NE(test.fixture->address, 0U);
    ASSERT_NE(test.fixture->exercise(), 0U) << "Compiled fixture behavior failed before capture.";

    SchemaFunctionSnapshotRecorder recorder;
    const auto snapshot = recorder.record(*test.session, test.request);
    ASSERT_TRUE(snapshot) << (snapshot ? "" : snapshot.error().message);
    const auto text = serialize_schema_function_snapshot(*snapshot);
    ASSERT_TRUE(text) << (text ? "" : text.error().message);
    snapshot_test_detail::compare_full_golden(scenario, *text);

    if (scenario == "qsort_arrays") {
        // The qsort fixture must preserve the unsorted BASE array and expose all five sorted output elements in its delta.
        EXPECT_NE(text->find("2900000007000000170000000900000012000000"), std::string::npos);
        EXPECT_NE(text->find("07000000"), std::string::npos);
        EXPECT_NE(text->find("29000000"), std::string::npos);
        EXPECT_EQ(snapshot->calls.size(), 10U);
        ASSERT_EQ(snapshot->calls.front().callee_enter.cells.size(), 2U);
        EXPECT_EQ(snapshot->calls.front().callee_enter.cells[0].values[0].bytes, "29000000");
        EXPECT_EQ(snapshot->calls.front().callee_enter.cells[1].values[0].bytes, "07000000");
        EXPECT_TRUE(std::ranges::any_of(snapshot->calls, [](const auto& call) {
            return !call.caller_delta.empty();
        }));
        ASSERT_EQ(snapshot->leave.cells.size(), 1U);
        const auto& sorted = snapshot->leave.cells.front().values;
        ASSERT_EQ(sorted.size(), 5U);
        EXPECT_EQ(sorted[0].bytes, "07000000");
        EXPECT_EQ(sorted[1].bytes, "09000000");
        EXPECT_EQ(sorted[2].bytes, "12000000");
        EXPECT_EQ(sorted[3].bytes, "17000000");
        EXPECT_EQ(sorted[4].bytes, "29000000");
    }

    if (scenario == "passthrough_memory") {
        ASSERT_EQ(snapshot->calls.size(), 0U);
        ASSERT_EQ(snapshot->final_delta.size(), 1U);
        EXPECT_EQ(snapshot->final_delta[0].value.bytes, "0c000000");
    }
}

/// Verifies a user-editable recording schema parses into the recorder request and serializes to the same canonical text.
TEST(SnapshotRecordingSchemaJson, ParsesAndValidatesCompleteVersionOneDocument) {
    const auto request = snapshot_test_detail::recording_schema_parser_fixture();
    const auto encoded = serialize_snapshot_recording_schema(request);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);

    const auto parsed = parse_snapshot_recording_schema(*encoded);
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    const auto reencoded = serialize_snapshot_recording_schema(*parsed);
    ASSERT_TRUE(reencoded) << (reencoded ? "" : reencoded.error().message);
    EXPECT_EQ(*reencoded, *encoded);
    EXPECT_EQ(parsed->target_key, request.target_key);
    EXPECT_EQ(parsed->schemas.size(), 2U);
    EXPECT_EQ(parsed->schemas.front().cells.front().cell_id, "target.memory.value");
    EXPECT_TRUE(parsed->schemas.front().cells.front().read);
    EXPECT_TRUE(parsed->schemas.front().cells.front().write);
}

/// Rejects unknown fields so misspelled custom capture routes cannot disappear silently during deserialization.
TEST(SnapshotRecordingSchemaJson, RejectsUnknownFieldsAndUnsupportedVersions) {
    const auto request = snapshot_test_detail::recording_schema_parser_fixture();
    const auto encoded = serialize_snapshot_recording_schema(request);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    auto document = nlohmann::json::parse(*encoded);
    document["target"]["unexpected"] = true;
    const auto unknown_field = parse_snapshot_recording_schema(document.dump());
    EXPECT_FALSE(unknown_field);
    EXPECT_NE(unknown_field.error().message.find("unknown field"), std::string::npos);

    document["version"] = 2;
    const auto unsupported_version = parse_snapshot_recording_schema(document.dump());
    EXPECT_FALSE(unsupported_version);
    EXPECT_NE(unsupported_version.error().message.find("version 1"), std::string::npos);
}

/// Verifies invalid request metadata is rejected before a fake provider acquires execution control.
TEST(SnapshotRecorderValidation, RejectsMissingReturnBoundaryBeforeExecution) {
    auto test = snapshot_test_detail::make_case("add_i32");
    test.request.return_sites.clear();
    SchemaFunctionSnapshotRecorder recorder;
    const auto snapshot = recorder.record(*test.session, test.request);
    ASSERT_FALSE(snapshot);
    EXPECT_EQ(snapshot.error().code, core::DiagnosticCode::invalid_argument);
}

/// Verifies the recorder treats a short memory transfer as failure instead of serializing partial target bytes.
TEST(SnapshotRecorderValidation, RejectsPartialMemoryReads) {
    auto test = snapshot_test_detail::make_case("global_add");
    test.session->make_next_memory_read_partial();
    SchemaFunctionSnapshotRecorder recorder;
    const auto snapshot = recorder.record(*test.session, test.request);
    ASSERT_FALSE(snapshot);
    EXPECT_EQ(snapshot.error().code, core::DiagnosticCode::resource_unavailable);
}

/// Unknown address-or-bytes ABI values inside the image remain bytes because image membership does not prove code.
TEST(SnapshotRecorderValidation, DoesNotNormalizeAddressOrBytesAsFunctionReference) {
    auto test = snapshot_test_detail::make_case("add_i32");
    auto& argument = test.request.schemas.front().bindings.front();
    argument.type_id = "unknown-pointer";
    argument.width = 8U;
    argument.encoding = core::SnapshotCellEncoding::address_or_bytes;
    const auto in_image_address = test.module_base + 0x1000U;
    test.session->set_register("rcx", in_image_address);

    SchemaFunctionSnapshotRecorder recorder;
    const auto snapshot = recorder.record(*test.session, test.request);
    ASSERT_TRUE(snapshot) << (snapshot ? "" : snapshot.error().message);
    ASSERT_FALSE(snapshot->arguments.empty());
    EXPECT_EQ(snapshot->arguments.front().value.kind, core::SchemaSnapshotValueKind::bytes);
    EXPECT_EQ(snapshot->arguments.front().value.bytes.size(), 16U);
}

/// Verifies the public base debugger contract remains usable while snapshot capability stays optional.
TEST(SnapshotRecorderValidation, ReportsUnsupportedWhenProviderHasNoSnapshotFacet) {
    auto test = snapshot_test_detail::make_case("add_i32");
    test.session->disable_snapshot_execution();
    SchemaFunctionSnapshotRecorder recorder;
    const auto snapshot = recorder.record(*test.session, test.request);
    ASSERT_FALSE(snapshot);
    EXPECT_EQ(snapshot.error().code, core::DiagnosticCode::unsupported);
}

/// Verifies the shipped JSON Schema documents are valid JSON and retain the versioned format contract.
TEST(SnapshotRecorderValidation, ShipsParseableVersionedJsonSchemas) {
    for (const auto* file : {"capture-schema.schema.json", "recording-schema.schema.json",
                             "function-snapshot.schema.json"}) {
        const auto path = std::filesystem::path{RECODE_TEST_SNAPSHOT_SCHEMA_DIR} / file;
        std::ifstream input(path, std::ios::binary);
        ASSERT_TRUE(input.is_open()) << "Unable to open schema: " << path.string();
        const auto document = nlohmann::json::parse(input, nullptr, false);
        ASSERT_FALSE(document.is_discarded()) << "Invalid JSON Schema document: " << path.string();
        EXPECT_EQ(document.at("$schema"), "https://json-schema.org/draft/2020-12/schema");
    }
}

/// Runs every distinct fixture schema through the same complete-text snapshot contract.
INSTANTIATE_TEST_SUITE_P(
    NativeFixtures, SnapshotRecorderGoldenTest,
    testing::Values("add_i32", "mix_fp", "global_add", "write_fields", "nested_path", "strlen_window",
                    "array_count", "object_array", "pointer_aliases", "call_twice", "passthrough_memory",
                    "callee_effect",
                    "virtual_dispatch", "pointer_retarget", "recursive_stack_args", "qsort_arrays",
                    "external_import"),
    [](const testing::TestParamInfo<std::string>& info) { return info.param; });

} // namespace recode::services::test_snapshots::tests
