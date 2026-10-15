/// @file
/// Verifies public ReCode Patch SDK address resolution, typed access, and registration contracts.
/// These tests run inside the test executable so their function and global RVAs exercise the same
/// current-image lookup used by generated patch DLLs without relying on an external debuggee.
module;

#ifdef _WIN32
#include <windows.h>
#endif
#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

export module recode.sdk.patch.tests;

import recode.patch;
import recode.patch.snapshot_test_runtime;
import std;

namespace recode::patch::tests {
namespace {

/// Supplies a stable private replacement function for static descriptor-registration tests.
/// @param value Input integer whose increment is observable by a resolved function pointer.
/// @return value plus one, making function-address resolution easy to verify.
std::int32_t registration_probe(std::int32_t value) {
    return value + 1;
}

/// Returns a stable result from a zero-argument target used to exercise stale declared prototypes.
std::int32_t zero_argument_probe() {
    return 73;
}

/// Supplies an initialized object whose address is resolved through the public typed data helper.
std::int32_t data_probe = 17;

/// Supplies a small output object whose bytes are isolated and compared by the snapshot runtime.
struct SnapshotOutput {
    /// Caller-owned output field written by the edited target function.
    std::int32_t value{};
};

/// Describes the comparator callback shape used by the direct-function-pointer snapshot fixture.
using SnapshotCompareFunction = std::int32_t (*)(const std::int32_t*, const std::int32_t*);

/// Sorts a two-element array by dispatching its recorded comparator callback through the runtime trampoline.
/// @param values Arena-backed pair whose unsorted entry bytes and sorted final bytes are checked independently.
/// @param compare Callback pointer materialized from a stable module-relative identity in the snapshot.
/// @return Decimal encoding of the sorted pair, providing a second check beyond the output memory range.
std::int32_t snapshot_direct_callback_sort_sdk_function(std::int32_t* values, SnapshotCompareFunction compare) {
    // Swap only when the callback reports descending order so the fixture observes both callback dispatch and sorting.
    if (compare(values, values + 1) > 0)
        std::swap(values[0], values[1]);
    return values[0] * 100 + values[1];
}

/// Describes one root object whose scalar is reached through a pointer field.
/// The snapshot fixture uses it to verify nested pointer fixups before entry bytes are materialized.
struct SnapshotNestedState {
    /// Arena-backed scalar reached by the generated function through a recorded pointer edge.
    std::int32_t* value{};
};

/// Increments the nested scalar so the SDK integration test exercises a real two-object pointer graph.
/// @param state Root object whose pointer field must resolve to the isolated child allocation.
/// @param alias Second pointer that must resolve to the exact same child allocation as state->value.
/// @return Updated child scalar, checked against both the expected output path and return value.
std::int32_t snapshot_nested_sdk_function(SnapshotNestedState* state, std::int32_t* alias) {
    ++*state->value;
    return *alias;
}

/// Replaces one nested pointer with a different captured object so final pointer identity is observable.
/// @param state Root object whose first pointer field is retargeted before the function returns.
/// @param replacement Arena-backed scalar object that becomes the root's final pointer target.
/// @return The scalar reached through the replacement pointer, compared independently from pointer topology.
std::int32_t snapshot_retarget_nested_sdk_function(SnapshotNestedState* state, std::int32_t* replacement) {
    state->value = replacement;
    return *state->value;
}

/// Returns its arena-backed argument unchanged so pointer comparison checks stable object identity and offset.
/// @param value Pointer materialized from the invocation's object graph.
/// @return The same arena pointer, compared against the snapshot's normalized object reference.
std::int32_t* snapshot_pointer_return_sdk_function(std::int32_t* value) {
    return value;
}

/// Decrements a field through address bits so the snapshot runner must substitute its isolated arena pointer.
/// @param address_bits Eight-byte integer argument whose p-code-proven address value names the arena root.
/// @param decrement Number subtracted from the 32-bit field at byte offset 24.
/// @return No value; correctness is determined by the root-relative expected output bytes.
void snapshot_opaque_integer_pointer_sdk_function(std::int64_t address_bits, std::uint32_t decrement) {
    const auto address = static_cast<std::uintptr_t>(address_bits) + 24U;
    auto* field = reinterpret_cast<std::uint32_t*>(address);
    *field -= decrement;
}

/// Computes one binary64 test result so SDK invocation verifies exact floating-point argument and return bytes.
/// @param left First recorded binary64 input materialized from its canonical little-endian bytes.
/// @param right Second recorded binary64 input materialized from its canonical little-endian bytes.
/// @return The edited function's result, compared byte-for-byte with the snapshot return oracle.
double snapshot_float_sdk_function(double left, double right) {
    return left * 1.5 + right;
}

/// Identifies a target function separately from the mock/global identities in its generated references.
inline constexpr std::uint64_t snapshot_target_rva = 0x12345U;
/// Identifies the mocked callee used by the fixture function.
inline constexpr std::uint64_t snapshot_mock_rva = 0xabcU;
/// Identifies the mocked global used by the fixture function.
inline constexpr std::uint64_t snapshot_global_rva = 0xdefU;

/// Updates an injected array, dispatches its recorded scalar mock, and returns a result derived from both.
/// @param values Two-element arena-backed input whose first value is updated before the call.
/// @param delta Increment applied to the first array element before the mock observes it.
/// @return Updated first element plus the value returned by the recorded mock.
std::int32_t snapshot_portable_full_sdk_function(std::int32_t* values, std::int32_t delta) {
    values[0] += delta;
    const auto mock = function_reference<std::int32_t (*)(std::int32_t)>(TargetAddress::main_executable(snapshot_mock_rva));
    return values[0] + mock(values[0]);
}

/// Calls a named Windows import so the portable snapshot test verifies IAT-based external mock replay.
/// @param values Two-element arena-backed input whose first value is updated before the imported call.
/// @param delta Increment applied to the first array element before the mock observes it.
/// @return Updated first element plus the recorded GetTickCount result.
std::int32_t snapshot_portable_external_import_sdk_function(std::int32_t* values, std::int32_t delta) {
    values[0] += delta;
    return values[0] + static_cast<std::int32_t>(GetTickCount());
}

/// Alters only a mocked call argument while preserving the target's recorded final outputs.
/// @param values Two-element arena-backed input mutated exactly as in the portable fixture.
/// @param delta Increment applied to the first element before the mock call.
/// @return The same final result as the recorded target because the mock result is replayed by call order.
std::int32_t snapshot_portable_mismatched_call_sdk_function(std::int32_t* values, std::int32_t delta) {
    values[0] += delta;
    const auto mock = function_reference<std::int32_t (*)(std::int32_t)>(TargetAddress::main_executable(snapshot_mock_rva));
    return values[0] + mock(values[0] + 1);
}

/// Changes the target's final array state so non-strict replay still has a concrete end-of-function failure.
/// @param values Two-element arena-backed input whose first value is deliberately over-incremented.
/// @param delta Requested increment, increased by one to violate the leave snapshot.
/// @return A value that may match the scalar oracle; final memory must still reject the invocation.
std::int32_t snapshot_portable_bad_output_sdk_function(std::int32_t* values, std::int32_t delta) {
    values[0] += delta + 1;
    const auto mock = function_reference<std::int32_t (*)(std::int32_t)>(TargetAddress::main_executable(snapshot_mock_rva));
    return values[0] + mock(values[0]);
}

/// Forwards a materialized callback through a mocked direct callee so stable callback identity can be verified.
/// @param compare Callback pointer supplied by the snapshot and compared at the direct mock boundary.
/// @return No value; the test observes only the callback identity accepted by the recorded call contract.
void snapshot_forward_callback_sdk_function(SnapshotCompareFunction compare) {
    const auto mock = function_reference<void (*)(SnapshotCompareFunction)>(
        TargetAddress::main_executable(snapshot_mock_rva));
    mock(compare);
}

/// Adds six captured positional inputs so the SDK materializes values from both register and stack ABI positions.
/// @param first First positional integer input, supplied in RCX.
/// @param second Second positional integer input, supplied in RDX.
/// @param third Third positional integer input, supplied in R8.
/// @param fourth Fourth positional integer input, supplied in R9.
/// @param fifth Fifth positional integer input, reconstructed from the snapshot's first stack slot.
/// @param sixth Sixth positional integer input, reconstructed from the snapshot's second stack slot.
/// @return Sum of the six inputs, compared with the portable snapshot return value.
std::int32_t snapshot_six_argument_function(std::int32_t first, std::int32_t second, std::int32_t third,
                                            std::int32_t fourth, std::int32_t fifth, std::int32_t sixth) {
    return first + second + third + fourth + fifth + sixth;
}

/// Drops the two stack-passed values so a negative snapshot case proves their omission is observable.
/// @param first First positional integer input, supplied in RCX.
/// @param second Second positional integer input, supplied in RDX.
/// @param third Third positional integer input, supplied in R8.
/// @param fourth Fourth positional integer input, supplied in R9.
/// @param fifth Fifth positional integer input, intentionally ignored to violate the snapshot computation.
/// @param sixth Sixth positional integer input, intentionally ignored to violate the snapshot computation.
/// @return Sum of only the register arguments, which must differ from the recorded six-argument result.
std::int32_t snapshot_bad_six_argument_function(std::int32_t first, std::int32_t second, std::int32_t third,
                                                std::int32_t fourth, std::int32_t fifth, std::int32_t sixth) {
    static_cast<void>(fifth);
    static_cast<void>(sixth);
    return first + second + third + fourth;
}

/// Sends six positional values through the mock dispatcher so stack arguments are checked without calling the target.
/// @param first First recorded mock argument, supplied in RCX.
/// @param second Second recorded mock argument, supplied in RDX.
/// @param third Third recorded mock argument, supplied in R8.
/// @param fourth Fourth recorded mock argument, supplied in R9.
/// @param fifth Fifth recorded mock argument, reconstructed from the first stack slot.
/// @param sixth Sixth recorded mock argument, reconstructed from the second stack slot.
/// @return The ordered mock result consumed by this edited target.
std::int32_t snapshot_six_argument_mock_function(std::int32_t first, std::int32_t second, std::int32_t third,
                                                 std::int32_t fourth, std::int32_t fifth, std::int32_t sixth) {
    const auto mock =
        function_reference<std::int32_t (*)(std::int32_t, std::int32_t, std::int32_t, std::int32_t, std::int32_t,
                                            std::int32_t)>(TargetAddress::main_executable(snapshot_mock_rva));
    return mock(first, second, third, fourth, fifth, sixth);
}

/// Changes the fifth stack argument before dispatch so the ordered mock must reject the edited call immediately.
/// @param first First recorded mock argument, supplied in RCX.
/// @param second Second recorded mock argument, supplied in RDX.
/// @param third Third recorded mock argument, supplied in R8.
/// @param fourth Fourth recorded mock argument, supplied in R9.
/// @param fifth Fifth recorded mock argument, deliberately incremented to trigger argument validation.
/// @param sixth Sixth recorded mock argument, reconstructed from the second stack slot.
/// @return Mock result if dispatch unexpectedly accepts the altered fifth value.
std::int32_t snapshot_bad_six_argument_mock_function(std::int32_t first, std::int32_t second, std::int32_t third,
                                                     std::int32_t fourth, std::int32_t fifth, std::int32_t sixth) {
    const auto mock =
        function_reference<std::int32_t (*)(std::int32_t, std::int32_t, std::int32_t, std::int32_t, std::int32_t,
                                            std::int32_t)>(TargetAddress::main_executable(snapshot_mock_rva));
    return mock(first, second, third, fourth, fifth + 1, sixth);
}

/// Adds eight captured positional inputs so the SDK expands four register slots and four stack slots in order.
/// @param first First integer argument, normally carried in RCX.
/// @param second Second integer argument, normally carried in RDX.
/// @param third Third integer argument, normally carried in R8.
/// @param fourth Fourth integer argument, normally carried in R9.
/// @param fifth Fifth integer argument materialized from the snapshot's first stack-passed position.
/// @param sixth Sixth integer argument materialized from the snapshot's second stack-passed position.
/// @param seventh Seventh integer argument materialized from the snapshot's third stack-passed position.
/// @param eighth Eighth integer argument materialized from the snapshot's fourth stack-passed position.
/// @return Sum of all values, compared after the edited function returns.
std::int32_t snapshot_eight_argument_function(std::int32_t first, std::int32_t second, std::int32_t third,
                                              std::int32_t fourth, std::int32_t fifth, std::int32_t sixth,
                                              std::int32_t seventh, std::int32_t eighth) {
    return first + second + third + fourth + fifth + sixth + seventh + eighth;
}

/// Calls an eight-argument reference so the ordered mock validates all four stack-backed positions too.
/// @param first First recorded mock argument.
/// @param second Second recorded mock argument.
/// @param third Third recorded mock argument.
/// @param fourth Fourth recorded mock argument.
/// @param fifth Fifth recorded mock argument, at the first stack position.
/// @param sixth Sixth recorded mock argument, at the second stack position.
/// @param seventh Seventh recorded mock argument, at the third stack position.
/// @param eighth Eighth recorded mock argument, at the fourth stack position.
/// @return The next ordered mock result, which the runtime compares with the target expectation.
std::int32_t snapshot_eight_argument_mock_function(std::int32_t first, std::int32_t second, std::int32_t third,
                                                   std::int32_t fourth, std::int32_t fifth, std::int32_t sixth,
                                                   std::int32_t seventh, std::int32_t eighth) {
    const auto mock = function_reference<std::int32_t (*)(std::int32_t, std::int32_t, std::int32_t, std::int32_t,
                                                          std::int32_t, std::int32_t, std::int32_t, std::int32_t)>(
        TargetAddress::main_executable(snapshot_mock_rva));
    return mock(first, second, third, fourth, fifth, sixth, seventh, eighth);
}

/// Alters the final stack argument so identity/order may match but strict mock argument comparison must reject it.
/// @param first First recorded mock argument.
/// @param second Second recorded mock argument.
/// @param third Third recorded mock argument.
/// @param fourth Fourth recorded mock argument.
/// @param fifth Fifth recorded mock argument.
/// @param sixth Sixth recorded mock argument.
/// @param seventh Seventh recorded mock argument.
/// @param eighth Eighth recorded mock argument, deliberately incremented before dispatch.
/// @return A result only if the runtime incorrectly accepts the changed stack argument.
std::int32_t snapshot_bad_eight_argument_mock_function(std::int32_t first, std::int32_t second, std::int32_t third,
                                                       std::int32_t fourth, std::int32_t fifth, std::int32_t sixth,
                                                       std::int32_t seventh, std::int32_t eighth) {
    const auto mock = function_reference<std::int32_t (*)(std::int32_t, std::int32_t, std::int32_t, std::int32_t,
                                                          std::int32_t, std::int32_t, std::int32_t, std::int32_t)>(
        TargetAddress::main_executable(snapshot_mock_rva));
    return mock(first, second, third, fourth, fifth, sixth, seventh, eighth + 1);
}

/// Validates a stack-pointer object graph before updating its nested scalar through the register root.
/// @param first Register scalar added to the final return value.
/// @param second Unused second positional scalar retained by the eight-argument ABI shape.
/// @param state Register object pointer whose first field reaches the nested scalar.
/// @param fourth Unused fourth positional scalar retained by the eight-argument ABI shape.
/// @param optional Fifth-position stack pointer expected to remain null.
/// @param state_alias Sixth-position stack pointer expected to alias the register root.
/// @param value_alias Seventh-position stack pointer expected to alias the nested scalar.
/// @param duplicate_value_alias Eighth-position stack pointer expected to alias the same nested scalar.
/// @return The updated nested value plus `first`, or a mismatching sentinel if the arena lost identity.
std::int32_t snapshot_stack_pointer_graph_sdk_function(std::int32_t first, std::int32_t second,
                                                       SnapshotNestedState* state, std::int32_t fourth,
                                                       std::int32_t* optional, SnapshotNestedState* state_alias,
                                                       std::int32_t* value_alias, std::int32_t* duplicate_value_alias) {
    static_cast<void>(second);
    static_cast<void>(fourth);
    if (optional != nullptr || state_alias != state || value_alias != state->value ||
        duplicate_value_alias != value_alias)
        return -1;
    ++*state->value;
    return *value_alias + first;
}

/// Deliberately returns the wrong result after confirming that every normalized stack alias was reconstructed.
/// @param first Register scalar added to the intentionally incorrect result.
/// @param second Unused second positional scalar retained by the eight-argument ABI shape.
/// @param state Register object pointer whose first field reaches the nested scalar.
/// @param fourth Unused fourth positional scalar retained by the eight-argument ABI shape.
/// @param optional Fifth-position stack pointer expected to remain null.
/// @param state_alias Sixth-position stack pointer expected to alias the register root.
/// @param value_alias Seventh-position stack pointer expected to alias the nested scalar.
/// @param duplicate_value_alias Eighth-position stack pointer expected to alias the same nested scalar.
/// @return A value one greater than the snapshot oracle, proving bad edited output is not repaired.
std::int32_t snapshot_bad_stack_pointer_graph_sdk_function(std::int32_t first, std::int32_t second,
                                                           SnapshotNestedState* state, std::int32_t fourth,
                                                           std::int32_t* optional, SnapshotNestedState* state_alias,
                                                           std::int32_t* value_alias,
                                                           std::int32_t* duplicate_value_alias) {
    static_cast<void>(second);
    static_cast<void>(fourth);
    if (optional != nullptr || state_alias != state || value_alias != state->value ||
        duplicate_value_alias != value_alias)
        return -1;
    ++*state->value;
    return *value_alias + first + 1;
}

/// Records a bad function's actual computation so a mismatch test can prove it was not repaired.
std::int32_t last_bad_snapshot_result{};
/// Records an incorrect caller-owned output so the memory-oracle test can prove it remains untouched.
std::int32_t last_bad_snapshot_output{};

/// Invokes one pointer-mutating function mock, reads one arena-backed global, and writes the caller-owned result.
/// @param input Scalar entry value captured by the snapshot.
/// @param output Pointer to the output object reconstructed in the test arena.
/// @return The computed output, which the snapshot runtime compares without rewriting.
std::int32_t snapshot_good_function(std::int32_t input, SnapshotOutput* output) {
    static_cast<void>(input);
    const auto mock = function_reference<void (*)(SnapshotOutput*)>(TargetAddress::main_executable(snapshot_mock_rva));
    const auto global = data_reference<std::int32_t>(TargetAddress::main_executable(snapshot_global_rva));
    mock(output);
    output->value += global.get();
    return output->value;
}

/// Deliberately changes the edited computation while preserving its mock and global interactions.
/// @param input Scalar entry value captured by the snapshot.
/// @param output Pointer to the output object reconstructed in the test arena.
/// @return An incorrect value one greater than the recorded result.
std::int32_t snapshot_bad_function(std::int32_t input, SnapshotOutput* output) {
    static_cast<void>(input);
    const auto mock = function_reference<void (*)(SnapshotOutput*)>(TargetAddress::main_executable(snapshot_mock_rva));
    const auto global = data_reference<std::int32_t>(TargetAddress::main_executable(snapshot_global_rva));
    mock(output);
    output->value += global.get() + 1;
    last_bad_snapshot_result = output->value;
    return output->value;
}

/// Produces a wrong output byte while returning the recorded scalar, isolating final-memory comparison behavior.
/// @param input Scalar entry value captured by the snapshot.
/// @param output Pointer to the arena-backed output object reconstructed by the SDK.
/// @return The oracle return value, while the output field remains deliberately one greater than expected.
std::int32_t snapshot_bad_output_function(std::int32_t input, SnapshotOutput* output) {
    static_cast<void>(input);
    const auto mock = function_reference<void (*)(SnapshotOutput*)>(TargetAddress::main_executable(snapshot_mock_rva));
    const auto global = data_reference<std::int32_t>(TargetAddress::main_executable(snapshot_global_rva));
    mock(output);
    output->value += global.get() + 1;
    last_bad_snapshot_output = output->value;
    return output->value - 1;
}

/// Calls one stable callee twice so invocation-local ordinals must select effects in their recorded order.
/// @param input Entry value materialized from the snapshot and intentionally unused by this call-order fixture.
/// @param output Arena-backed output object updated by each ordered mock effect.
/// @return The final output plus the recorded global, compared against the two-call snapshot.
std::int32_t snapshot_repeated_mock_function(std::int32_t input, SnapshotOutput* output) {
    static_cast<void>(input);
    const auto mock = function_reference<void (*)(SnapshotOutput*)>(TargetAddress::main_executable(snapshot_mock_rva));
    const auto global = data_reference<std::int32_t>(TargetAddress::main_executable(snapshot_global_rva));
    mock(output);
    mock(output);
    output->value += global.get();
    return output->value;
}

/// Calls a recovered two-parameter callee through a zero-argument lifted expression and returns its captured value.
/// @param input Entry value materialized from the snapshot and unused by this callsite-arity fixture.
/// @param output Arena-backed output object assigned from the call result for independent boundary comparison.
/// @return The result supplied by the mock even though the edited call expression has no arguments.
std::int32_t snapshot_zero_argument_mock_function(std::int32_t input, SnapshotOutput* output) {
    static_cast<void>(input);
    const auto mock = function_reference<std::int32_t (*)(std::int64_t, std::int32_t)>(
        TargetAddress::main_executable(snapshot_mock_rva));
    output->value = mock();
    return output->value;
}

/// Calls a mock with an edited argument even though the recorded boundary proves it had no arguments.
/// The runtime must reject this arity change instead of treating it like a lifted zero-argument call.
/// @param input Target entry value forwarded as the unexpected mock argument.
/// @param output Arena-backed result storage written only if dispatch incorrectly accepts the call.
/// @return The mock value when the boundary validation fails to reject the added argument.
std::int32_t snapshot_extra_argument_mock_function(std::int32_t input, SnapshotOutput* output) {
    const auto mock =
        function_reference<std::int32_t (*)(std::int32_t)>(TargetAddress::main_executable(snapshot_mock_rva));
    output->value = mock(input);
    return output->value;
}

/// Captures both relocated slot values so the runtime regression can prove equal targets share one executable thunk.
thread_local std::array<std::uintptr_t, 2> observed_snapshot_trampoline_slots{};

/// Replays the decompiler's unwrapped two-slot function-pointer syntax against snapshot-owned trampoline memory.
/// @param ignored First scalar retained to match the fixture's compiled target ABI.
/// @param param_1 Root object whose first qword points to a two-entry callback table.
/// @return Both dispatched mock results plus the second call's applied object effect.
/// @throws std::runtime_error Only when the native pointer expression itself is invalid; dispatch failures are
/// deferred by the ABI bridge and rethrown after this function returns.
std::uint32_t snapshot_two_indirect_calls_function(std::int32_t ignored, std::int64_t* param_1) {
    using code = std::uint32_t(...);
    static_cast<void>(ignored);
    const auto* callback_table = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(*param_1));
    observed_snapshot_trampoline_slots[0] = callback_table[0];
    const auto first_result = (**(code**)*param_1)();
    observed_snapshot_trampoline_slots[1] = callback_table[1];
    const auto second_result = (**(code**)(*param_1 + 8))(param_1);
    const auto applied_effect = *reinterpret_cast<const std::uint32_t*>(param_1);
    return first_result + second_result + applied_effect;
}

/// Calls a recovered pointer-taking callee with no edited arguments and consumes its recorded object effect.
/// @param input Entry value materialized from the snapshot and unused by this omitted-argument call fixture.
/// @param output Arena-backed object whose value is restored from the recorded mock effect.
/// @return The effect-written object value, proving the runtime resolves a trace-only pointer into its arena.
std::int32_t snapshot_zero_argument_mock_effect_function(std::int32_t input, SnapshotOutput* output) {
    static_cast<void>(input);
    const auto mock =
        function_reference<std::int32_t (*)(SnapshotOutput*)>(TargetAddress::main_executable(snapshot_mock_rva));
    static_cast<void>(mock());
    return output->value;
}
/// Skips a recorded callee while writing the expected result directly to isolate call-consumption validation.
/// @param input Entry value materialized from the snapshot and unused by this intentional omission fixture.
/// @param output Arena-backed output object written to the expected boundary value without invoking its mock.
/// @return The expected scalar result, so only the missing recorded call should reject the invocation.
std::int32_t snapshot_missing_mock_function(std::int32_t input, SnapshotOutput* output) {
    static_cast<void>(input);
    output->value = 47;
    return 47;
}

/// Rewrites one handcrafted snapshot while preserving the original fixture's deterministic object identities.
/// @param path Owned temporary snapshot file whose JSON document is replaced in place.
/// @param update Mutation applied to the parsed ordered JSON document before it is serialized again.
/// @throws std::runtime_error When the fixture cannot be read or written in the test temporary directory.
void rewrite_snapshot_fixture(const std::filesystem::path& path,
                              const std::function<void(nlohmann::ordered_json&)>& update) {
    nlohmann::ordered_json document;
    {
        std::ifstream input{path, std::ios::binary};
        input >> document;
        if (!input)
            throw std::runtime_error{"Unable to read SDK snapshot integration fixture for mutation."};
    }
    update(document);
    std::ofstream output{path, std::ios::binary | std::ios::trunc};
    output << document.dump(2) << '\n';
    if (!output)
        throw std::runtime_error{"Unable to write mutated SDK snapshot integration fixture."};
}

/// Returns the current test executable basename used by module-relative fixture identities.
[[nodiscard]] std::string test_executable_module_name() {
    std::wstring path(32768U, L'\0');
    const auto length = GetModuleFileNameW(GetModuleHandleW(nullptr), path.data(), static_cast<DWORD>(path.size()));
    if (length == 0U || length >= path.size())
        throw std::runtime_error{"Unable to identify the SDK test executable module."};
    path.resize(length);
    auto name = std::filesystem::path{path}.filename().string();
    std::ranges::transform(name, name.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return name;
}

/// Builds snapshot-only identity metadata for fixtures stored under the current test executable's module name.
/// @return Module basename and stable relative entry compared with fixture JSON without resolving an image address.
[[nodiscard]] SnapshotFunctionIdentity snapshot_target_identity() {
    return SnapshotFunctionIdentity{test_executable_module_name(), snapshot_target_rva};
}

/// Owns a valid one-invocation JSON file for the duration of a runtime integration test.
class SnapshotFixtureFile final {
public:
    /// Writes a portable fixture whose pointers and globals resolve into an isolated arena.
    SnapshotFixtureFile()
        : path_(std::filesystem::temp_directory_path() / ("recode-snapshot-" + std::to_string(next_id()) + ".json")) {
        const auto module = test_executable_module_name();
        using Json = nlohmann::ordered_json;
        Json argument_pointer{{"kind", "object_pointer"},
                              {"typeFingerprint", "SnapshotOutput*"},
                              {"bytes", Json::array()},
                              {"object", Json{{"objectId", 1U}, {"offset", 0U}}}};
        Json global_root{{"kind", "module_global"}, {"argumentIndex", 0U},
                         {"module", module},        {"relativeAddress", snapshot_global_rva},
                         {"threadLocalKey", ""},    {"callOrdinal", 0U},
                         {"callArgumentIndex", 0U}};
        Json argument_root{{"kind", "function_argument"}, {"argumentIndex", 1U},  {"module", ""},
                           {"relativeAddress", 0U},       {"threadLocalKey", ""}, {"callOrdinal", 0U},
                           {"callArgumentIndex", 0U}};
        Json mock_argument{{"kind", "object_pointer"},
                           {"typeFingerprint", "SnapshotOutput*"},
                           {"bytes", Json::array()},
                           {"object", Json{{"objectId", 1U}, {"offset", 0U}}}};
        Json mock_effect_root{{"kind", "mock_argument"}, {"argumentIndex", 0U},  {"module", ""},
                              {"relativeAddress", 0U},   {"threadLocalKey", ""}, {"callOrdinal", 0U},
                              {"callArgumentIndex", 0U}};
        Json document{
            {"schemaVersion", Json{{"major", 1U}, {"minor", 0U}}},
            {"traceIdentity", "sdk-fixture"},
            {"targetFunction", Json{{"module", module}, {"relativeEntry", snapshot_target_rva}}},
            {"abi", Json{{"architecture", "x86:LE:64:default"},
                         {"pointerWidth", 64U},
                         {"byteOrder", "little_endian"},
                         {"callingConvention", "windows-x64"},
                         {"prototypeFingerprint", "prototype-v1"}}},
            {"invocation", Json{{"index", 0U},
                                {"threadIdentity", 1U},
                                {"entryPosition", Json{{"sequence", 1U}, {"step", 2U}}},
                                {"completionPosition", Json{{"sequence", 1U}, {"step", 9U}}},
                                {"completion", "normal_return"},
                                {"hermetic", true},
                                {"exceptionType", ""}}},
            {"arguments", Json::array({Json{{"kind", "scalar"},
                                            {"typeFingerprint", "i32"},
                                            {"bytes", {21U, 0U, 0U, 0U}},
                                            {"object", nullptr}},
                                       argument_pointer})},
            {"objects",
             Json::array(
                 {Json{{"objectId", 1U},
                       {"byteSize", 4U},
                       {"alignment", 4U},
                       {"aliases",
                        Json::array({Json{{"root", argument_root}, {"steps", Json::array()}, {"byteOffset", 0U}},
                                     Json{{"root", mock_effect_root}, {"steps", Json::array()}, {"byteOffset", 0U}}})}},
                  Json{{"objectId", 2U},
                       {"byteSize", 4U},
                       {"alignment", 4U},
                       {"aliases",
                        Json::array({Json{{"root", global_root}, {"steps", Json::array()}, {"byteOffset", 0U}}})}}})},
            {"pointerEdges", Json::array()},
            {"inputs",
             Json::array({Json{{"path", Json{{"root", global_root}, {"steps", Json::array()}, {"byteOffset", 0U}}},
                               {"bytes", {7U, 0U, 0U, 0U}}}})},
            {"mockCalls", Json::array({Json{{"callee", Json{{"module", module}, {"relativeEntry", snapshot_mock_rva}}},
                                            {"callOrdinal", 0U},
                                            {"calleeOccurrence", 0U},
                                            {"diagnosticCallsiteAddress", nullptr},
                                            {"arguments", Json::array({mock_argument})},
                                            {"result", nullptr},
                                            {"completion", "normal_return"},
                                            {"exceptionType", ""},
                                            {"effects", Json::array({Json{{"path", Json{{"root", mock_effect_root},
                                                                                        {"steps", Json::array()},
                                                                                        {"byteOffset", 0U}}},
                                                                          {"bytes", {40U, 0U, 0U, 0U}}}})}}})},
            {"expectedOutputs",
             Json::array({Json{{"path", Json{{"root", argument_root}, {"steps", Json::array()}, {"byteOffset", 0U}}},
                               {"bytes", {47U, 0U, 0U, 0U}}}})},
            {"expectedReturn",
             Json{{"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {47U, 0U, 0U, 0U}}, {"object", nullptr}}},
            {"diagnostics", Json::array()},
        };
        std::ofstream output{path_, std::ios::binary};
        output << document.dump(2) << '\n';
        if (!output)
            throw std::runtime_error{"Unable to write SDK snapshot integration fixture."};
    }

    /// Removes the temporary snapshot after the test runtime has released it.
    ~SnapshotFixtureFile() {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }

    /// Returns the unique fixture path selected for this test.
    /// @return Snapshot JSON file path.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Generates a process-local unique suffix to avoid parallel test file collisions.
    /// @return Monotonically increasing fixture identifier.
    [[nodiscard]] static std::uint64_t next_id() noexcept {
        static std::atomic_uint64_t value{};
        return value.fetch_add(1U, std::memory_order_relaxed);
    }

    /// Temporary invocation file owned until the fixture is destroyed.
    std::filesystem::path path_;
};

/// Owns one schema-driven snapshot plus its linked recording-schema sidecar for SDK replay tests.
class PortableSnapshotFixtureFile final {
public:
    /// Writes a complete array-and-mock scenario, optionally expressing its callee as a named Windows import.
    /// @param external_import True to route GetTickCount through the SDK's external import mock path.
    PortableSnapshotFixtureFile(bool external_import = false)
        : directory_(std::filesystem::temp_directory_path() /
                     ("recode-portable-snapshot-" + std::to_string(next_id()))),
          snapshot_path_(directory_ / "portable.json"), schema_path_(directory_ / "schemas" / "recording-schema.json") {
        using Json = nlohmann::ordered_json;
        std::filesystem::create_directories(schema_path_.parent_path());
        const auto module = test_executable_module_name();
        Json schema{
            {"format", "recode.snapshot_recording_schema"},
            {"version", 1U},
            {"target", Json{{"key", "sdk-portable-target"},
                             {"identity", Json{{"module", module}, {"relativeAddress", snapshot_target_rva}}},
                             {"enterSchemaId", "target.enter"},
                             {"leaveSchemaId", "target.leave"}}},
            {"abi", Json{{"architecture", "x86:LE:64:default"},
                         {"pointerBytes", 8U},
                         {"byteOrder", "little"},
                         {"callingConvention", "windows-x64"},
                         {"stackPointerRegister", "rsp"}}},
            {"limits", Json{{"defaultArrayElements", 20U},
                             {"maximumMemoryBytes", 1048576U},
                             {"maximumObjects", 256U},
                             {"maximumCalls", 4096U},
                             {"maximumPathSteps", 64U}}},
            {"schemas",
             Json::array({
                 Json{{"id", "target.enter"},
                      {"fingerprint", "sdk-target-enter"},
                      {"phase", "target_enter"},
                      {"objects", Json::array({Json{{"id", "data"},
                                                    {"base", Json{{"root", Json{{"kind", "register"}, {"register", "rcx"}}},
                                                                  {"steps", Json::array()}}},
                                                    {"extent", Json{{"kind", "fixed"}, {"bytes", 8U}}},
                                                    {"alignment", 4U},
                                                    {"onNull", "absent"}}})},
                      {"bindings", Json::array({
                                       Json{{"id", "target.arg.0"},
                                            {"role", "argument"},
                                            {"typeId", "int32*"},
                                            {"width", 8U},
                                            {"encoding", "address_or_bytes"},
                                            {"location", Json{{"kind", "register"},
                                                               {"register", "rcx"},
                                                               {"registerByteOffset", 0U}}},
                                            {"argumentIndex", 0U}},
                                       Json{{"id", "target.arg.1"},
                                            {"role", "argument"},
                                            {"typeId", "int32"},
                                            {"width", 4U},
                                            {"encoding", "bytes"},
                                            {"location", Json{{"kind", "register"},
                                                               {"register", "rdx"},
                                                               {"registerByteOffset", 0U}}},
                                            {"argumentIndex", 1U}}})},
                      {"cells", Json::array({Json{{"id", "data.values"},
                                                   {"objectId", "data"},
                                                   {"offset", 0U},
                                                   {"elementWidth", 4U},
                                                   {"stride", 4U},
                                                   {"repeat", Json{{"kind", "fixed"}, {"count", 2U}}},
                                                   {"encoding", "bytes"},
                                                   {"read", true},
                                                   {"write", true}}})}},
                 Json{{"id", "target.leave"},
                      {"fingerprint", "sdk-target-leave"},
                      {"phase", "target_leave"},
                      {"objects", Json::array({Json{{"id", "data"},
                                                    {"base", Json{{"root", Json{{"kind", "bound_object"},
                                                                                   {"schemaId", "target.enter"},
                                                                                   {"objectId", "data"}}},
                                                                  {"steps", Json::array()}}},
                                                    {"extent", Json{{"kind", "fixed"}, {"bytes", 8U}}},
                                                    {"alignment", 4U},
                                                    {"onNull", "absent"}}})},
                      {"bindings", Json::array({Json{{"id", "target.result"},
                                                       {"role", "result"},
                                                       {"typeId", "int32"},
                                                       {"width", 4U},
                                                       {"encoding", "bytes"},
                                                       {"location", Json{{"kind", "register"},
                                                                          {"register", "rax"},
                                                                          {"registerByteOffset", 0U}}}}})},
                      {"cells", Json::array({Json{{"id", "data.values"},
                                                   {"objectId", "data"},
                                                   {"offset", 0U},
                                                   {"elementWidth", 4U},
                                                   {"stride", 4U},
                                                   {"repeat", Json{{"kind", "fixed"}, {"count", 2U}}},
                                                   {"encoding", "bytes"},
                                                   {"read", false},
                                                   {"write", true}}})}},
                 Json{{"id", "callee.mock.enter"},
                      {"fingerprint", "sdk-mock-enter"},
                      {"phase", "before_call"},
                      {"objects", Json::array()},
                      {"bindings", Json::array({Json{{"id", "callee.mock.arg.0"},
                                                       {"role", "argument"},
                                                       {"typeId", "int32"},
                                                       {"width", 4U},
                                                       {"encoding", "bytes"},
                                                       {"location", Json{{"kind", "register"},
                                                                          {"register", "rcx"},
                                                                          {"registerByteOffset", 0U}}},
                                                       {"argumentIndex", 0U}}})},
                      {"cells", Json::array()}},
                 Json{{"id", "callee.mock.leave"},
                      {"fingerprint", "sdk-mock-leave"},
                      {"phase", "after_call"},
                      {"objects", Json::array()},
                      {"bindings", Json::array({Json{{"id", "callee.mock.result"},
                                                       {"role", "result"},
                                                       {"typeId", "int32"},
                                                       {"width", 4U},
                                                       {"encoding", "bytes"},
                                                       {"location", Json{{"kind", "register"},
                                                                          {"register", "rax"},
                                                                          {"registerByteOffset", 0U}}}}})},
                      {"cells", Json::array()}}})},
            {"callSites", Json::array({Json{{"id", "call.mock"},
                                             {"instruction", Json{{"module", module}, {"relativeAddress", 0x12350U}}},
                                             {"continuation", Json{{"module", module}, {"relativeAddress", 0x12355U}}},
                                             {"calleeKey", "callee.mock"},
                                             {"mode", "mock"}}})},
            {"callees", Json::array({Json{{"key", "callee.mock"},
                                            {"identity", Json{{"module", module}, {"relativeAddress", snapshot_mock_rva}}},
                                            {"enterSchemaId", "callee.mock.enter"},
                                            {"leaveSchemaId", "callee.mock.leave"}}})},
            {"returnSites", Json::array({Json{{"module", module}, {"relativeAddress", 0x12360U}}})}};
        Json snapshot{
            {"format", "recode.schema_function_snapshot"},
            {"version", 1U},
            {"targetKey", "sdk-portable-target"},
            {"schemaId", "target.enter"},
            {"schemaFingerprint", "sdk-target-enter"},
            {"abi", Json{{"architecture", "x86:LE:64:default"},
                         {"pointerBytes", 8U},
                         {"byteOrder", "little"},
                         {"callingConvention", "windows-x64"}}},
            {"assurance", Json{{"schemaCoverage", "declared_complete"}, {"concurrency", "unchecked_shared"}}},
            {"arguments", Json::array({Json{{"id", "target.arg.0"},
                                             {"typeId", "int32*"},
                                             {"value", Json{{"kind", "bytes"}, {"hex", "0100000000000000"}}}},
                                        Json{{"id", "target.arg.1"},
                                             {"typeId", "int32"},
                                             {"value", Json{{"kind", "bytes"}, {"hex", "03000000"}}}}})},
            {"layout", Json{{"objects", Json::array({Json{{"id", "data"},
                                                            {"byteSize", 8U},
                                                            {"alignment", 4U},
                                                            {"ownership", "arena"}}})},
                             {"aliases", Json::array({Json{{"id", "target.enter.data"},
                                                            {"objectId", "data"},
                                                            {"offset", 0U}},
                                                       Json{{"id", "target.leave.data"},
                                                            {"objectId", "data"},
                                                            {"offset", 0U}}})},
                             {"cells", Json::array({Json{{"id", "data.values"},
                                                         {"objectId", "data"},
                                                         {"offset", 0U},
                                                         {"elementWidth", 4U},
                                                         {"count", 2U},
                                                         {"stride", 4U},
                                                         {"encoding", "bytes"},
                                                         {"read", true},
                                                         {"write", true}}})},
                             {"targetCells", Json::array({"data.values"})}}},
            {"base", Json::array({Json{{"cellId", "data.values"}, {"hex", "070000000b000000"}}})},
            {"calls", Json::array({Json{{"ordinal", 0U},
                                         {"siteKey", "call.mock"},
                                         {"calleeKey", "callee.mock"},
                                         {"callerDelta", Json{{"byteChanges", Json::array({Json{{"cellId", "data.values"},
                                                                                                  {"offset", 0U},
                                                                                                  {"hex", "0a000000"}}})},
                                                               {"referenceChanges", Json::array()}}},
                                         {"calleeEnter", Json{{"bindings", Json::array({Json{{"id", "callee.mock.arg.0"},
                                                                                                {"typeId", "int32"},
                                                                                                {"value", Json{{"kind", "bytes"}, {"hex", "0a000000"}}}}})},
                                                               {"values", Json::array()},
                                                               {"writeCells", Json::array()}}},
                                         {"calleeLeave", Json{{"bindings", Json::array({Json{{"id", "callee.mock.result"},
                                                                                                {"typeId", "int32"},
                                                                                                {"value", Json{{"kind", "bytes"}, {"hex", "07000000"}}}}})},
                                                               {"values", Json::array()},
                                                               {"writeCells", Json::array()}}},
                                         {"effect", Json{{"byteChanges", Json::array({Json{{"cellId", "data.values"},
                                                                                              {"offset", 4U},
                                                                                              {"hex", "2a000000"}}})},
                                                          {"referenceChanges", Json::array()}}}}})},
            {"postCalls", Json::array()},
            {"finalDelta", Json{{"byteChanges", Json::array({Json{{"cellId", "data.values"},
                                                                    {"offset", 0U},
                                                                    {"hex", "0a000000"}},
                                                               Json{{"cellId", "data.values"},
                                                                    {"offset", 4U},
                                                                    {"hex", "2a000000"}}})},
                                 {"referenceChanges", Json::array()}}},
            {"leave", Json{{"bindings", Json::array({Json{{"id", "target.result"},
                                                            {"typeId", "int32"},
                                                            {"value", Json{{"kind", "bytes"}, {"hex", "11000000"}}}}})},
                            {"values", Json::array({Json{{"cellId", "data.values"}, {"hex", "0a0000002a000000"}}})},
                            {"writeCells", Json::array({"data.values"})}}},
            {"completion", "normal_return"},
            {"schemaPath", "schemas/recording-schema.json"}};
        if (external_import) {
            schema["callees"][0]["identity"] = Json{{"module", "KERNEL32.dll"}, {"symbol", "KERNEL32.dll!GetTickCount"}};
            schema["schemas"][2]["bindings"] = Json::array();
            snapshot["calls"][0]["calleeEnter"]["bindings"] = Json::array();
        }
        write_json(schema_path_, schema);
        write_json(snapshot_path_, snapshot);
    }

    /// Removes only the unique temporary directory owned by this fixture.
    ~PortableSnapshotFixtureFile() {
        std::error_code error;
        std::filesystem::remove_all(directory_, error);
    }

    /// Returns the portable invocation path used by SnapshotTestRuntime.
    /// @return Snapshot JSON path with a relative recording-schema sidecar.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return snapshot_path_;
    }

private:
    /// Writes one ordered JSON value and reports fixture setup failures directly to the owning test.
    /// @param path Destination file inside this fixture's private temporary directory.
    /// @param value JSON document to serialize with stable indentation.
    static void write_json(const std::filesystem::path& path, const nlohmann::ordered_json& value) {
        std::ofstream output{path, std::ios::binary};
        output << value.dump(2) << '\n';
        if (!output)
            throw std::runtime_error{"Unable to write portable SDK snapshot fixture."};
    }

    /// Generates one process-local unique suffix for parallel fixture ownership.
    /// @return Monotonically increasing fixture number.
    [[nodiscard]] static std::uint64_t next_id() noexcept {
        static std::atomic_uint64_t value{};
        return value.fetch_add(1U, std::memory_order_relaxed);
    }

    /// Temporary directory removed by this fixture's destructor.
    std::filesystem::path directory_;
    /// Portable invocation file passed to the SDK runtime.
    std::filesystem::path snapshot_path_;
    /// Recording schema file referenced by snapshot_path_.
    std::filesystem::path schema_path_;
};

/// Owns a no-memory schema-v1 invocation whose ABI values are IEEE binary64 scalars.
class FloatingPointSnapshotFixtureFile final {
public:
    /// Writes two double inputs and a double return using the canonical target byte order.
    FloatingPointSnapshotFixtureFile()
        : path_(std::filesystem::temp_directory_path() /
                ("recode-floating-snapshot-" + std::to_string(next_id()) + ".json")) {
        using Json = nlohmann::ordered_json;
        const auto module = test_executable_module_name();
        const auto value = [](std::array<std::uint8_t, 8> bytes) {
            return Json{{"kind", "scalar"}, {"typeFingerprint", "f64"}, {"bytes", bytes}, {"object", nullptr}};
        };
        Json document{{"schemaVersion", Json{{"major", 1U}, {"minor", 0U}}},
                      {"traceIdentity", "floating-sdk-fixture"},
                      {"targetFunction", Json{{"module", module}, {"relativeEntry", snapshot_target_rva}}},
                      {"abi", Json{{"architecture", "x86:LE:64:default"},
                                   {"pointerWidth", 64U},
                                   {"byteOrder", "little_endian"},
                                   {"callingConvention", "windows-x64"},
                                   {"prototypeFingerprint", "floating-prototype"}}},
                      {"invocation", Json{{"index", 0U},
                                          {"threadIdentity", 1U},
                                          {"entryPosition", Json{{"sequence", 1U}, {"step", 2U}}},
                                          {"completionPosition", Json{{"sequence", 1U}, {"step", 4U}}},
                                          {"completion", "normal_return"},
                                          {"hermetic", true},
                                          {"exceptionType", ""}}},
                      {"arguments", Json::array({value({0U, 0U, 0U, 0U, 0U, 0U, 0U, 64U}),
                                                 value({0U, 0U, 0U, 0U, 0U, 0U, 240U, 63U})})},
                      {"objects", Json::array()},
                      {"pointerEdges", Json::array()},
                      {"inputs", Json::array()},
                      {"mockCalls", Json::array()},
                      {"expectedOutputs", Json::array()},
                      {"expectedReturn", value({0U, 0U, 0U, 0U, 0U, 0U, 16U, 64U})},
                      {"diagnostics", Json::array()}};
        std::ofstream output{path_, std::ios::binary};
        output << document.dump(2) << '\n';
        if (!output)
            throw std::runtime_error{"Unable to write floating-point SDK snapshot fixture."};
    }

    /// Removes the temporary invocation so it cannot be mistaken for a user-generated test input.
    ~FloatingPointSnapshotFixtureFile() {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }

    /// Returns the invocation path passed to the generic snapshot runner.
    /// @return The owned schema-v1 JSON file path.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Generates a process-local suffix so simultaneous SDK test runs own distinct fixture files.
    /// @return Monotonically increasing identifier unique within the current test process.
    [[nodiscard]] static std::uint64_t next_id() noexcept {
        static std::atomic_uint64_t value{};
        return value.fetch_add(1U, std::memory_order_relaxed);
    }

    /// Temporary JSON file removed with this fixture's lifetime.
    std::filesystem::path path_;
};

/// Writes one minimal schema-v1 fixture whose input and output both traverse a pointer edge.
/// The pointer field contains no serialized process address; the SDK must install its object-ID fixup first.
class NestedSnapshotFixtureFile final {
public:
    /// Creates a unique JSON invocation containing a root object and one scalar child object.
    NestedSnapshotFixtureFile()
        : path_(std::filesystem::temp_directory_path() /
                ("recode-nested-snapshot-" + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(next_id()) +
                 ".json")) {
        using Json = nlohmann::ordered_json;
        const auto module = test_executable_module_name();
        Json argument_root{{"kind", "function_argument"}, {"argumentIndex", 0U},  {"module", ""},
                           {"relativeAddress", 0U},       {"threadLocalKey", ""}, {"callOrdinal", 0U},
                           {"callArgumentIndex", 0U}};
        Json nested_path{
            {"root", argument_root},
            {"steps",
             Json::array(
                 {Json{{"kind", "field_offset"}, {"displacement", 0}, {"index", 0U}, {"elementSize", 0U}},
                  Json{{"kind", "pointer_dereference"}, {"displacement", 0}, {"index", 0U}, {"elementSize", 0U}}})},
            {"byteOffset", 0U}};
        Json document{
            {"schemaVersion", Json{{"major", 1U}, {"minor", 0U}}},
            {"traceIdentity", "nested-sdk-fixture"},
            {"targetFunction", Json{{"module", module}, {"relativeEntry", snapshot_target_rva}}},
            {"abi", Json{{"architecture", "x86:LE:64:default"},
                         {"pointerWidth", 64U},
                         {"byteOrder", "little_endian"},
                         {"callingConvention", "windows-x64"},
                         {"prototypeFingerprint", "nested-prototype"}}},
            {"invocation", Json{{"index", 0U},
                                {"threadIdentity", 1U},
                                {"entryPosition", Json{{"sequence", 1U}, {"step", 2U}}},
                                {"completionPosition", Json{{"sequence", 1U}, {"step", 9U}}},
                                {"completion", "normal_return"},
                                {"hermetic", true},
                                {"exceptionType", ""}}},
            {"arguments", Json::array({Json{{"kind", "object_pointer"},
                                            {"typeFingerprint", "SnapshotNestedState*"},
                                            {"bytes", Json::array()},
                                            {"object", Json{{"objectId", 1U}, {"offset", 0U}}}},
                                       Json{{"kind", "object_pointer"},
                                            {"typeFingerprint", "i32*"},
                                            {"bytes", Json::array()},
                                            {"object", Json{{"objectId", 2U}, {"offset", 0U}}}}})},
            {"objects",
             Json::array(
                 {Json{{"objectId", 1U},
                       {"byteSize", 8U},
                       {"alignment", 8U},
                       {"aliases",
                        Json::array({Json{{"root", argument_root}, {"steps", Json::array()}, {"byteOffset", 0U}}})}},
                  Json{{"objectId", 2U}, {"byteSize", 4U}, {"alignment", 4U}, {"aliases", Json::array()}}})},
            {"pointerEdges",
             Json::array({Json{
                 {"sourceObjectId", 1U}, {"sourceOffset", 0U}, {"target", Json{{"objectId", 2U}, {"offset", 0U}}}}})},
            {"inputs", Json::array({Json{{"path", nested_path}, {"bytes", {5U, 0U, 0U, 0U}}},
                                    Json{{"path", Json{{"root", Json{{"kind", "function_argument"},
                                                                     {"argumentIndex", 1U},
                                                                     {"module", ""},
                                                                     {"relativeAddress", 0U},
                                                                     {"threadLocalKey", ""},
                                                                     {"callOrdinal", 0U},
                                                                     {"callArgumentIndex", 0U}}},
                                                       {"steps", Json::array()},
                                                       {"byteOffset", 0U}}},
                                         {"bytes", {5U, 0U, 0U, 0U}}}})},
            {"mockCalls", Json::array()},
            {"expectedOutputs", Json::array({Json{{"path", nested_path}, {"bytes", {6U, 0U, 0U, 0U}}}})},
            {"expectedReturn",
             Json{{"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {6U, 0U, 0U, 0U}}, {"object", nullptr}}},
            {"diagnostics", Json::array()}};
        std::ofstream output{path_, std::ios::binary};
        output << document.dump(2) << '\n';
        if (!output)
            throw std::runtime_error{"Unable to write nested SDK snapshot integration fixture."};
    }

    /// Removes the nested fixture so parallel SDK tests do not leave temporary JSON files behind.
    ~NestedSnapshotFixtureFile() {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }

    /// Returns the generated JSON path used by the SDK runtime test.
    /// @return Snapshot invocation file path.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Allocates a unique process-local fixture name for concurrent test execution.
    /// @return Monotonically increasing fixture number.
    [[nodiscard]] static std::uint64_t next_id() noexcept {
        static std::atomic_uint64_t value{};
        return value.fetch_add(1U, std::memory_order_relaxed);
    }

    /// Snapshot path owned by this fixture instance.
    std::filesystem::path path_;
};

/// Writes one snapshot whose expected return is a normalized pointer into its sole argument object.
class PointerReturnSnapshotFixtureFile final {
public:
    /// Creates one portable pointer-return record without persisting an address in its JSON values.
    PointerReturnSnapshotFixtureFile()
        : path_(std::filesystem::temp_directory_path() /
                ("recode-pointer-return-snapshot-" + std::to_string(GetCurrentProcessId()) + "-" +
                 std::to_string(next_id()) + ".json")) {
        using Json = nlohmann::ordered_json;
        const auto module = test_executable_module_name();
        Json argument_root{{"kind", "function_argument"}, {"argumentIndex", 0U},  {"module", ""},
                           {"relativeAddress", 0U},       {"threadLocalKey", ""}, {"callOrdinal", 0U},
                           {"callArgumentIndex", 0U}};
        Json pointer_value{{"kind", "object_pointer"},
                           {"typeFingerprint", "i32*"},
                           {"bytes", Json::array()},
                           {"object", Json{{"objectId", 1U}, {"offset", 0U}}}};
        Json document{
            {"schemaVersion", Json{{"major", 1U}, {"minor", 0U}}},
            {"traceIdentity", "pointer-return-sdk-fixture"},
            {"targetFunction", Json{{"module", module}, {"relativeEntry", snapshot_target_rva}}},
            {"abi", Json{{"architecture", "x86:LE:64:default"},
                         {"pointerWidth", 64U},
                         {"byteOrder", "little_endian"},
                         {"callingConvention", "windows-x64"},
                         {"prototypeFingerprint", "pointer-return-prototype"}}},
            {"invocation", Json{{"index", 0U},
                                {"threadIdentity", 1U},
                                {"entryPosition", Json{{"sequence", 1U}, {"step", 2U}}},
                                {"completionPosition", Json{{"sequence", 1U}, {"step", 4U}}},
                                {"completion", "normal_return"},
                                {"hermetic", true},
                                {"exceptionType", ""}}},
            {"arguments", Json::array({pointer_value})},
            {"objects",
             Json::array(
                 {Json{{"objectId", 1U},
                       {"byteSize", 4U},
                       {"alignment", 4U},
                       {"aliases",
                        Json::array({Json{{"root", argument_root}, {"steps", Json::array()}, {"byteOffset", 0U}}})}}})},
            {"pointerEdges", Json::array()},
            {"inputs",
             Json::array({Json{{"path", Json{{"root", argument_root}, {"steps", Json::array()}, {"byteOffset", 0U}}},
                               {"bytes", {12U, 0U, 0U, 0U}}}})},
            {"mockCalls", Json::array()},
            {"expectedOutputs", Json::array()},
            {"expectedReturn", pointer_value},
            {"diagnostics", Json::array()}};
        std::ofstream output{path_, std::ios::binary};
        output << document.dump(2) << '\n';
        if (!output)
            throw std::runtime_error{"Unable to write pointer-return SDK snapshot fixture."};
    }

    /// Removes the pointer-return invocation file when the runtime no longer needs it.
    ~PointerReturnSnapshotFixtureFile() {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }

    /// Returns the generated pointer-return snapshot path.
    /// @return Invocation JSON file path.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Produces a per-process suffix so parallel tests own separate pointer-return JSON files.
    /// @return Monotonic fixture identifier.
    [[nodiscard]] static std::uint64_t next_id() noexcept {
        static std::atomic_uint64_t value{};
        return value.fetch_add(1U, std::memory_order_relaxed);
    }

    /// Temporary invocation file owned by this fixture instance.
    std::filesystem::path path_;
};

/// Owns a directory of invocation JSON files so generated adapter discovery runs in isolation.
class SnapshotFixtureDirectory final {
public:
    /// Copies a valid invocation under one deterministic JSON filename for the generic runner.
    SnapshotFixtureDirectory()
        : path_(std::filesystem::temp_directory_path() /
                ("recode-snapshot-runner-" + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(next_id()))) {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        error.clear();
        std::filesystem::create_directories(path_, error);
        if (error)
            throw std::runtime_error{"Unable to create snapshot runner fixture directory."};
        SnapshotFixtureFile fixture;
        std::filesystem::copy_file(fixture.path(), path_ / "snapshot_00000000.json", error);
        if (error)
            throw std::runtime_error{"Unable to populate snapshot runner fixture directory."};
    }

    /// Removes the test-owned directory after all generated-function runs have completed.
    ~SnapshotFixtureDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    /// Returns the temporary directory containing the one valid snapshot.
    /// @return Snapshot JSON directory path.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Returns a process-local suffix that prevents parallel snapshot runner fixtures from sharing files.
    /// @return Unique monotonically increasing fixture ID within this test process.
    [[nodiscard]] static std::uint64_t next_id() noexcept {
        static std::atomic_uint64_t value{};
        return value.fetch_add(1U, std::memory_order_relaxed);
    }

    /// Temporary directory owned exclusively by this generated-runner fixture.
    std::filesystem::path path_;
};

/// Calculates a current-process RVA for a function or object used by deterministic SDK resolution tests.
/// @tparam Pointer Function or object pointer type accepted by reinterpret_cast.
/// @param address In-process function or object whose offset from the executable base is needed.
/// @return The unsigned RVA of address from the current main executable's mapped base.
template <class Pointer> [[nodiscard]] std::uint64_t executable_rva(Pointer address) {
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto value = reinterpret_cast<std::uintptr_t>(address);
    return static_cast<std::uint64_t>(value - base);
}

/// Supplies deterministic function mocks and isolated global storage for scoped reference tests.
class RecordingSnapshotTestContext final : public SnapshotTestContext {
public:
    /// Dispatches one test function identity and checks its scalar ABI contract.
    /// @param target Stable module-relative identity passed by the FunctionReference.
    /// @param arguments Decayed call-site values supplied by the edited function.
    /// @param return_type Static return type expected by the compiled reference.
    /// @return The scalar mock value or an empty result for unsupported calls.
    /// @throws std::runtime_error When the call identity or type does not match this fixture.
    [[nodiscard]] SnapshotDispatchResult invoke_function(TargetAddress target,
                                                         std::span<const SnapshotDispatchArgument> arguments,
                                                         const std::type_info& return_type) override {
        // The test context rejects a wrong reference before it can be mistaken for a successful mock.
        if (target != TargetAddress::main_executable(expected_function_rva) || return_type != typeid(std::int32_t))
            throw std::runtime_error{"The snapshot test called an unexpected function identity or signature."};
        if (arguments.size() != 1U)
            throw std::runtime_error{"The snapshot test called an unexpected function argument list."};
        ++function_calls;
        return SnapshotDispatchResult{.type_erased_value =
                                          std::any{std::any_cast<std::int32_t>(arguments.front().value) * 2}};
    }

    /// Rejects raw trampoline entry in the lightweight context, which has no persisted mock table to dispatch.
    /// @param target_index Invocation-local token that this context never creates.
    /// @param frame Captured ABI arguments that this context cannot interpret.
    /// @throws std::runtime_error Because only SnapshotTestRuntime owns serialized trampoline metadata.
    void invoke_trampoline(std::uint64_t target_index, SnapshotIndirectCallFrame& frame) override {
        static_cast<void>(target_index);
        static_cast<void>(frame);
        throw std::runtime_error{"The recording context does not own a snapshot trampoline table."};
    }
    /// Resolves the one expected fixture global into context-owned memory.
    /// @param target Stable module-relative identity passed by the DataReference.
    /// @param data_type Static type expected by the compiled global reference.
    /// @param size Required object size at the call site.
    /// @param alignment Required object alignment at the call site.
    /// @return The context-owned integer storage or null when the request is incompatible.
    void* resolve_data(TargetAddress target, const std::type_info& data_type, std::size_t size,
                       std::size_t alignment) override {
        if (target.rva() != expected_data_rva || data_type != typeid(std::int32_t) || size != sizeof(std::int32_t) ||
            alignment != alignof(std::int32_t))
            return nullptr;
        return &data_value;
    }

    /// RVA selected by the function-dispatch fixture.
    static constexpr std::uint64_t expected_function_rva = 0x123U;
    /// RVA selected by the arena-backed global fixture.
    static constexpr std::uint64_t expected_data_rva = 0x456U;
    /// Number of successfully dispatched calls observed by the fixture.
    std::uint32_t function_calls{};
    /// Integer value that stands in for the traced global in isolated storage.
    std::int32_t data_value{61};
};

/// Verifies a scoped context intercepts a stable function reference and returns its typed mock result.
TEST(PatchSdkSnapshotRoutingTests, FunctionReferenceDispatchesThroughScopedContext) {
    RecordingSnapshotTestContext context;
    const auto reference = function_reference<std::int32_t (*)(std::int32_t)>(
        TargetAddress::main_executable(RecordingSnapshotTestContext::expected_function_rva));

    {
        ScopedSnapshotTestContext scope{context};
        EXPECT_EQ(reference(21), 42);
        EXPECT_TRUE(snapshot_test_execution_active());
        EXPECT_EQ(current_snapshot_test_context(), &context);
    }

    EXPECT_EQ(context.function_calls, 1U);
    EXPECT_FALSE(snapshot_test_execution_active());
    EXPECT_EQ(current_snapshot_test_context(), nullptr);
}

/// Verifies data_reference reads and writes the test arena rather than the live process global.
TEST(PatchSdkSnapshotRoutingTests, DataReferenceUsesArenaBackedGlobalStorage) {
    RecordingSnapshotTestContext context;
    auto reference =
        data_reference<std::int32_t>(TargetAddress::main_executable(RecordingSnapshotTestContext::expected_data_rva));

    {
        ScopedSnapshotTestContext scope{context};
        EXPECT_EQ(reference.get(), 61);
        reference = 73;
        EXPECT_EQ(reference.get(), 73);
    }

    EXPECT_EQ(context.data_value, 73);
    EXPECT_EQ(data_probe, 17);
}

/// Verifies native function-pointer conversion cannot escape snapshot mock dispatch.
TEST(PatchSdkSnapshotRoutingTests, FunctionReferencePointerConversionFailsClosed) {
    RecordingSnapshotTestContext context;
    const auto reference =
        function_reference<decltype(&registration_probe)>(RecordingSnapshotTestContext::expected_function_rva);
    ScopedSnapshotTestContext scope{context};

    EXPECT_THROW((static_cast<decltype(&registration_probe)>(reference)), std::runtime_error);
    EXPECT_EQ(context.function_calls, 0U);
}

/// Verifies reference use on an unbound worker fails instead of resolving the original target.
TEST(PatchSdkSnapshotRoutingTests, WorkerWithoutPropagatedContextCannotFallBackToRuntime) {
    RecordingSnapshotTestContext context;
    const auto reference = function_reference<std::int32_t (*)(std::int32_t)>(
        TargetAddress::main_executable(RecordingSnapshotTestContext::expected_function_rva));
    std::atomic_bool rejected{};

    {
        ScopedSnapshotTestContext scope{context};
        std::thread worker{[&] {
            try {
                static_cast<void>(reference(9));
            } catch (const std::runtime_error&) {
                rejected.store(true, std::memory_order_release);
            }
        }};
        worker.join();
    }

    EXPECT_TRUE(rejected.load(std::memory_order_acquire));
    EXPECT_EQ(context.function_calls, 0U);
}

/// Verifies explicit original-reference calls and direct native helpers are blocked in test mode.
TEST(PatchSdkSnapshotRoutingTests, OriginalTrampolineAndDirectTargetAccessAreRejected) {
    RecordingSnapshotTestContext context;
    const auto original_reference = recode::patch::original_reference<decltype(&registration_probe)>(0x789U);
    ScopedSnapshotTestContext scope{context};

    EXPECT_THROW((original_reference(2)), std::runtime_error);
    EXPECT_THROW((static_cast<void>(function<decltype(&registration_probe)>(TargetAddress::main_executable(0x789U)))),
                 std::runtime_error);
}

/// Verifies a complete mock, isolated global, pointer input, return, and output flow succeeds.
TEST(PatchSdkSnapshotRuntimeTests, ReplaysRecordedInputsAndComparesEditedOutput) {
    SnapshotFixtureFile fixture;
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");

    EXPECT_EQ(runtime->run(&snapshot_good_function), 47);
}

/// Verifies the snapshot runtime expands six target arguments, including both Windows x64 stack positions.
TEST(PatchSdkSnapshotRuntimeTests, ReplaysTargetArgumentsBeyondTheFourRegisterPositions) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        document["arguments"] = nlohmann::ordered_json::array();
        for (std::uint32_t value = 1U; value <= 6U; ++value)
            document["arguments"].push_back(nlohmann::ordered_json{
                {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {value, 0U, 0U, 0U}}, {"object", nullptr}});
        document["objects"] = nlohmann::ordered_json::array();
        document["pointerEdges"] = nlohmann::ordered_json::array();
        document["inputs"] = nlohmann::ordered_json::array();
        document["mockCalls"] = nlohmann::ordered_json::array();
        document["expectedOutputs"] = nlohmann::ordered_json::array();
        document["expectedReturn"] = nlohmann::ordered_json{
            {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {21U, 0U, 0U, 0U}}, {"object", nullptr}};
    });
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");

    EXPECT_EQ(runtime->run(&snapshot_six_argument_function), 21);

    auto incorrect_runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    EXPECT_THROW((static_cast<void>(incorrect_runtime->run(&snapshot_bad_six_argument_function))), std::runtime_error);
}

/// Verifies an ordered mock with six scalar arguments validates the fifth and sixth positions as ordinary inputs.
TEST(PatchSdkSnapshotRuntimeTests, ReplaysMockArgumentsBeyondTheFourRegisterPositions) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        auto arguments = nlohmann::ordered_json::array();
        for (std::uint32_t value = 1U; value <= 6U; ++value)
            arguments.push_back(nlohmann::ordered_json{
                {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {value, 0U, 0U, 0U}}, {"object", nullptr}});
        document["arguments"] = arguments;
        document["objects"] = nlohmann::ordered_json::array();
        document["pointerEdges"] = nlohmann::ordered_json::array();
        document["inputs"] = nlohmann::ordered_json::array();
        document["mockCalls"] = nlohmann::ordered_json::array({nlohmann::ordered_json{
            {"callee",
             nlohmann::ordered_json{{"module", test_executable_module_name()}, {"relativeEntry", snapshot_mock_rva}}},
            {"callOrdinal", 0U},
            {"calleeOccurrence", 0U},
            {"diagnosticCallsiteAddress", nullptr},
            {"arguments", arguments},
            {"result",
             nlohmann::ordered_json{
                 {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {42U, 0U, 0U, 0U}}, {"object", nullptr}}},
            {"completion", "normal_return"},
            {"exceptionType", ""},
            {"effects", nlohmann::ordered_json::array()}}});
        document["expectedOutputs"] = nlohmann::ordered_json::array();
        document["expectedReturn"] = nlohmann::ordered_json{
            {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {42U, 0U, 0U, 0U}}, {"object", nullptr}};
    });
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");

    EXPECT_EQ(runtime->run(&snapshot_six_argument_mock_function), 42);

    auto incorrect_runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    EXPECT_THROW((static_cast<void>(incorrect_runtime->run(&snapshot_bad_six_argument_mock_function))),
                 std::runtime_error);
}

/// Verifies eight-argument target and mock calls use every declared position and reject a changed final stack value.
TEST(PatchSdkSnapshotRuntimeTests, ReplaysEightTargetAndMockArguments) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        auto arguments = nlohmann::ordered_json::array();
        for (std::uint32_t value = 1U; value <= 8U; ++value)
            arguments.push_back(nlohmann::ordered_json{
                {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {value, 0U, 0U, 0U}}, {"object", nullptr}});
        document["arguments"] = arguments;
        document["objects"] = nlohmann::ordered_json::array();
        document["pointerEdges"] = nlohmann::ordered_json::array();
        document["inputs"] = nlohmann::ordered_json::array();
        document["mockCalls"] = nlohmann::ordered_json::array();
        document["expectedOutputs"] = nlohmann::ordered_json::array();
        document["expectedReturn"] = nlohmann::ordered_json{
            {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {36U, 0U, 0U, 0U}}, {"object", nullptr}};
    });
    auto target_runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    EXPECT_EQ(target_runtime->run(&snapshot_eight_argument_function), 36);

    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        auto arguments = nlohmann::ordered_json::array();
        for (std::uint32_t value = 1U; value <= 8U; ++value)
            arguments.push_back(nlohmann::ordered_json{
                {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {value, 0U, 0U, 0U}}, {"object", nullptr}});
        document["arguments"] = arguments;
        document["mockCalls"] = nlohmann::ordered_json::array({nlohmann::ordered_json{
            {"callee",
             nlohmann::ordered_json{{"module", test_executable_module_name()}, {"relativeEntry", snapshot_mock_rva}}},
            {"callOrdinal", 0U},
            {"calleeOccurrence", 0U},
            {"diagnosticCallsiteAddress", nullptr},
            {"arguments", arguments},
            {"result",
             nlohmann::ordered_json{
                 {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {42U, 0U, 0U, 0U}}, {"object", nullptr}}},
            {"completion", "normal_return"},
            {"exceptionType", ""},
            {"effects", nlohmann::ordered_json::array()}}});
        document["expectedReturn"] = nlohmann::ordered_json{
            {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {42U, 0U, 0U, 0U}}, {"object", nullptr}};
    });
    auto mock_runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    EXPECT_EQ(mock_runtime->run(&snapshot_eight_argument_mock_function), 42);

    auto incorrect_runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    EXPECT_THROW((static_cast<void>(incorrect_runtime->run(&snapshot_bad_eight_argument_mock_function))),
                 std::runtime_error);
}

/// Reconstructs an eight-position pointer graph with stack nulls, root aliases, nested aliases, and exact output bytes.
TEST(PatchSdkSnapshotRuntimeTests, ReplaysStackPointerAliasesNullAndNestedObjectPaths) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        using Json = nlohmann::ordered_json;
        // Stable roots express argument identity; no original stack or heap address belongs in this portable record.
        /// Creates one function-argument root with the complete schema-v1 defaults.
        const auto argument_root = [](std::uint32_t index) {
            return Json{{"kind", "function_argument"}, {"argumentIndex", index}, {"module", ""},
                        {"relativeAddress", 0U},       {"threadLocalKey", ""},   {"callOrdinal", 0U},
                        {"callArgumentIndex", 0U}};
        };
        /// Combines one root and traversal sequence into the stable JSON memory-path shape.
        const auto memory_path = [](Json root, Json steps) {
            return Json{{"root", std::move(root)}, {"steps", std::move(steps)}, {"byteOffset", 0U}};
        };
        const Json empty_steps = Json::array();
        const Json nested_steps = Json::array(
            {Json{{"kind", "field_offset"}, {"displacement", 0}, {"index", 0U}, {"elementSize", 0U}},
             Json{{"kind", "pointer_dereference"}, {"displacement", 0}, {"index", 0U}, {"elementSize", 0U}}});
        const auto root_argument = argument_root(2U);
        const auto alias_root_argument = argument_root(5U);
        const auto first_value_argument = argument_root(6U);
        const auto second_value_argument = argument_root(7U);
        const Json nested_input_path = memory_path(alias_root_argument, nested_steps);
        const Json value_input_path = memory_path(first_value_argument, empty_steps);
        const Json nested_alias_path = memory_path(alias_root_argument, nested_steps);
        const Json object_root_aliases =
            Json::array({Json{{"root", root_argument}, {"steps", empty_steps}, {"byteOffset", 0U}},
                         Json{{"root", alias_root_argument}, {"steps", empty_steps}, {"byteOffset", 0U}}});
        const Json child_aliases =
            Json::array({Json{{"root", first_value_argument}, {"steps", empty_steps}, {"byteOffset", 0U}},
                         Json{{"root", second_value_argument}, {"steps", empty_steps}, {"byteOffset", 0U}},
                         Json{{"root", alias_root_argument}, {"steps", nested_steps}, {"byteOffset", 0U}}});
        document["abi"]["prototypeFingerprint"] = "stack-pointer-graph-prototype";
        document["arguments"] = Json::array(
            {Json{{"kind", "scalar"}, {"typeFingerprint", "u32"}, {"bytes", {1U, 0U, 0U, 0U}}, {"object", nullptr}},
             Json{{"kind", "scalar"}, {"typeFingerprint", "u32"}, {"bytes", {2U, 0U, 0U, 0U}}, {"object", nullptr}},
             Json{{"kind", "object_pointer"},
                  {"typeFingerprint", "SnapshotNestedState*"},
                  {"bytes", Json::array()},
                  {"object", Json{{"objectId", 1U}, {"offset", 0U}}}},
             Json{{"kind", "scalar"}, {"typeFingerprint", "u32"}, {"bytes", {4U, 0U, 0U, 0U}}, {"object", nullptr}},
             Json{{"kind", "null_pointer"}, {"typeFingerprint", "u32*"}, {"bytes", Json::array()}, {"object", nullptr}},
             Json{{"kind", "object_pointer"},
                  {"typeFingerprint", "SnapshotNestedState*"},
                  {"bytes", Json::array()},
                  {"object", Json{{"objectId", 1U}, {"offset", 0U}}}},
             Json{{"kind", "object_pointer"},
                  {"typeFingerprint", "u32*"},
                  {"bytes", Json::array()},
                  {"object", Json{{"objectId", 2U}, {"offset", 0U}}}},
             Json{{"kind", "object_pointer"},
                  {"typeFingerprint", "u32*"},
                  {"bytes", Json::array()},
                  {"object", Json{{"objectId", 2U}, {"offset", 0U}}}}});
        document["objects"] =
            Json::array({Json{{"objectId", 1U}, {"byteSize", 8U}, {"alignment", 8U}, {"aliases", object_root_aliases}},
                         Json{{"objectId", 2U}, {"byteSize", 4U}, {"alignment", 4U}, {"aliases", child_aliases}}});
        document["pointerEdges"] = Json::array(
            {Json{{"sourceObjectId", 1U}, {"sourceOffset", 0U}, {"target", Json{{"objectId", 2U}, {"offset", 0U}}}}});
        document["inputs"] = Json::array({Json{{"path", nested_input_path}, {"bytes", {94U, 0U, 0U, 0U}}},
                                          Json{{"path", value_input_path}, {"bytes", {94U, 0U, 0U, 0U}}}});
        document["mockCalls"] = Json::array();
        document["expectedOutputs"] = Json::array({Json{{"path", nested_alias_path}, {"bytes", {95U, 0U, 0U, 0U}}}});
        document["expectedReturn"] =
            Json{{"kind", "scalar"}, {"typeFingerprint", "u32"}, {"bytes", {96U, 0U, 0U, 0U}}, {"object", nullptr}};
    });
    auto runtime =
        SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "stack-pointer-graph-prototype");
    EXPECT_EQ(runtime->run(&snapshot_stack_pointer_graph_sdk_function), 96);

    auto incorrect_runtime =
        SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "stack-pointer-graph-prototype");
    EXPECT_THROW((static_cast<void>(incorrect_runtime->run(&snapshot_bad_stack_pointer_graph_sdk_function))),
                 std::runtime_error);
}

/// Rejects a legacy record that disabled ABI checks for stale arguments on a zero-argument edited call.
TEST(PatchSdkSnapshotRuntimeTests, RejectsLegacyUncheckedZeroArgumentCallAgainstRecoveredCalleePrototype) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        // The old all-or-none escape hatch has no checked dependency contract, so it cannot authorize replay.
        document["mockCalls"][0]["verifyArguments"] = false;
        document["mockCalls"][0]["arguments"] = {
            nlohmann::ordered_json{{"kind", "scalar"},
                                   {"typeFingerprint", "i64"},
                                   {"bytes", {1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U}},
                                   {"object", nullptr}},
            nlohmann::ordered_json{
                {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {2U, 0U, 0U, 0U}}, {"object", nullptr}},
        };
        document["mockCalls"][0]["result"] = nlohmann::ordered_json{
            {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {47U, 0U, 0U, 0U}}, {"object", nullptr}};
        document["mockCalls"][0]["effects"] = nlohmann::ordered_json::array();
    });
    try {
        static_cast<void>(SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1"));
        FAIL() << "A legacy mock call with disabled ABI checks unexpectedly opened.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("disables ABI argument checks"), std::string_view::npos);
    }
}

/// Ensures an empty edited argument list cannot bypass a verifiable two-position recorded call boundary.
TEST(PatchSdkSnapshotRuntimeTests, RejectsOmittedArgumentsWhenRecordedBoundaryIsVerifiable) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        document["mockCalls"][0]["arguments"] = {
            nlohmann::ordered_json{{"kind", "scalar"},
                                   {"typeFingerprint", "i64"},
                                   {"bytes", {1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U}},
                                   {"object", nullptr}},
            nlohmann::ordered_json{
                {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {2U, 0U, 0U, 0U}}, {"object", nullptr}},
        };
        document["mockCalls"][0]["verifyArguments"] = true;
    });
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");

    try {
        static_cast<void>(runtime->run(&snapshot_zero_argument_mock_function));
        FAIL() << "A verifiable recorded call accepted an edited call with no arguments.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("argument count differs"), std::string_view::npos);
    }
}

/// Verifies recorded zero-argument boundaries reject newly added edited arguments.
TEST(PatchSdkSnapshotRuntimeTests, RejectsExtraArgumentWhenRecordedMockArgumentVectorIsEmpty) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        document["mockCalls"][0]["arguments"] = nlohmann::ordered_json::array();
        document["mockCalls"][0]["result"] = nlohmann::ordered_json{
            {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {47U, 0U, 0U, 0U}}, {"object", nullptr}};
        document["mockCalls"][0]["effects"] = nlohmann::ordered_json::array();
    });
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");

    try {
        static_cast<void>(runtime->run(&snapshot_extra_argument_mock_function));
        FAIL() << "A non-empty edited call unexpectedly matched a recorded empty argument vector.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("argument count differs"), std::string_view::npos);
    }
}

/// Verifies original indirect syntax calls cached executable thunks, applies mock effects, and checks callee identity.
TEST(PatchSdkSnapshotRuntimeTests, RelocatesIndirectSlotsToCachedIdentityCheckedTrampolines) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        using Json = nlohmann::ordered_json;
        const auto module = test_executable_module_name();
        Json argument_root{{"kind", "function_argument"}, {"argumentIndex", 1U},  {"module", ""},
                           {"relativeAddress", 0U},       {"threadLocalKey", ""}, {"callOrdinal", 0U},
                           {"callArgumentIndex", 0U}};
        Json effect_root{{"kind", "mock_argument"}, {"argumentIndex", 0U},  {"module", ""},
                         {"relativeAddress", 0U},   {"threadLocalKey", ""}, {"callOrdinal", 1U},
                         {"callArgumentIndex", 0U}};
        Json pointer_value{{"kind", "object_pointer"},
                           {"typeFingerprint", "int8*"},
                           {"bytes", Json::array()},
                           {"object", Json{{"objectId", 1U}, {"offset", 0U}}}};
        Json callee{{"module", module}, {"relativeEntry", snapshot_mock_rva}};
        const auto mock = [&](std::uint32_t ordinal, Json arguments, std::uint32_t result,
                              Json effects = Json::array()) {
            Json argument_verification = Json::array();
            for (std::size_t index = 0U; index < arguments.size(); ++index)
                argument_verification.push_back(true);
            return Json{{"callee", callee},
                        {"callOrdinal", ordinal},
                        {"calleeOccurrence", ordinal},
                        {"diagnosticCallsiteAddress", nullptr},
                        {"arguments", std::move(arguments)},
                        {"argumentVerification", std::move(argument_verification)},
                        {"verifyArguments", true},
                        {"result", Json{{"kind", "scalar"},
                                        {"typeFingerprint", "type.uint4"},
                                        {"bytes", {result, 0U, 0U, 0U}},
                                        {"object", nullptr}}},
                        {"completion", "normal_return"},
                        {"exceptionType", ""},
                        {"effects", std::move(effects)}};
        };
        document["arguments"][1]["object"] = Json{{"objectId", 1U}, {"offset", 0U}};
        document["objects"] = Json::array(
            {Json{{"objectId", 1U},
                  {"byteSize", 8U},
                  {"alignment", 8U},
                  {"aliases",
                   Json::array({Json{{"root", argument_root}, {"steps", Json::array()}, {"byteOffset", 0U}}})}},
             Json{{"objectId", 2U}, {"byteSize", 16U}, {"alignment", 8U}, {"aliases", Json::array()}}});
        document["pointerEdges"] = Json::array(
            {Json{{"sourceObjectId", 1U}, {"sourceOffset", 0U}, {"target", Json{{"objectId", 2U}, {"offset", 0U}}}}});
        // The trace's generic pointer graph also records the first callback slot as an object edge. Replay must let
        // functionPointers own that slot because the runtime replaces its code address with an identity-checking thunk.
        document["expectedPointerEdges"] = Json::array(
            {Json{{"sourceObjectId", 2U}, {"sourceOffset", 0U}, {"target", Json{{"objectId", 1U}, {"offset", 0U}}}}});
        document["functionPointers"] =
            Json::array({Json{{"sourceObjectId", 2U}, {"sourceOffset", 0U}, {"target", callee}},
                         Json{{"sourceObjectId", 2U}, {"sourceOffset", 8U}, {"target", callee}}});
        document["inputs"] = Json::array();
        // The second callback changes the caller's first object field before returning its scalar result.
        const Json effect{{"path", Json{{"root", effect_root}, {"steps", Json::array()}, {"byteOffset", 0U}}},
                          {"bytes", {40U, 0U, 0U, 0U}}};
        // The first indirect function type has no parameters, so its portable boundary records no stale register slots.
        document["mockCalls"] = Json::array({mock(0U, Json::array(), 7U),
                                             mock(1U, Json::array({pointer_value}), 35U, Json::array({effect}))});
        document["expectedOutputs"] =
            Json::array({Json{{"path", Json{{"root", argument_root}, {"steps", Json::array()}, {"byteOffset", 0U}}},
                              {"bytes", {40U, 0U, 0U, 0U}}}});
        document["expectedReturn"] = Json{
            {"kind", "scalar"}, {"typeFingerprint", "type.uint4"}, {"bytes", {82U, 0U, 0U, 0U}}, {"object", nullptr}};
    });
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    observed_snapshot_trampoline_slots = {};
    EXPECT_EQ(runtime->run(&snapshot_two_indirect_calls_function), 82U);
    EXPECT_NE(observed_snapshot_trampoline_slots[0], 0U);
    EXPECT_EQ(observed_snapshot_trampoline_slots[0], observed_snapshot_trampoline_slots[1]);
    for (const auto address : observed_snapshot_trampoline_slots) {
        MEMORY_BASIC_INFORMATION memory{};
        ASSERT_NE(VirtualQuery(reinterpret_cast<const void*>(address), &memory, sizeof(memory)), 0U);
        EXPECT_EQ(memory.Type, MEM_PRIVATE);
        EXPECT_EQ(memory.Protect & 0xffU, PAGE_EXECUTE_READ);
    }

    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        document["functionPointers"][1]["target"]["relativeEntry"] = snapshot_mock_rva + 1U;
    });
    auto wrong_destination_runtime =
        SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    try {
        static_cast<void>(wrong_destination_runtime->run(&snapshot_two_indirect_calls_function));
        FAIL() << "A trampoline for a different original target consumed the recorded mock.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("unexpected indirect callee"), std::string_view::npos);
    }

    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        // The edited callback still receives object 1; a changed expected identity must fail before effects apply.
        document["functionPointers"][1]["target"]["relativeEntry"] = snapshot_mock_rva;
        document["mockCalls"][1]["arguments"][0]["object"]["objectId"] = 2U;
    });
    auto wrong_pointer_runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    try {
        static_cast<void>(wrong_pointer_runtime->run(&snapshot_two_indirect_calls_function));
        FAIL() << "An indirect callback with a different normalized pointer argument unexpectedly passed.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("pointer argument differs"), std::string_view::npos);
    }
}

/// Rejects pointer effects rooted in stale callee registers when edited call syntax omits those arguments.
TEST(PatchSdkSnapshotRuntimeTests, RejectsPointerEffectOnUncheckedZeroArgumentCallObject) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        // The fixture's pointer effect depends on a recovered pointer argument absent from the edited call.
        document["mockCalls"][0]["verifyArguments"] = false;
        document["mockCalls"][0]["result"] = nlohmann::ordered_json{
            {"kind", "scalar"}, {"typeFingerprint", "i32"}, {"bytes", {7U, 0U, 0U, 0U}}, {"object", nullptr}};
        document["mockCalls"][0]["effects"][0]["bytes"] = {40U, 0U, 0U, 0U};
        document["expectedOutputs"][0]["bytes"] = {40U, 0U, 0U, 0U};
        document["expectedReturn"]["bytes"] = {40U, 0U, 0U, 0U};
    });
    EXPECT_THROW((static_cast<void>(SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1"))),
                 std::runtime_error);
}

/// Rejects snapshots whose positional metadata marks even one observed callee argument as unverifiable.
TEST(PatchSdkSnapshotRuntimeTests, RejectsUnverifiedPerPositionArgumentMetadata) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        document["mockCalls"][0]["argumentVerification"] = {false};
    });

    try {
        static_cast<void>(SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1"));
        FAIL() << "A snapshot with an unverified ABI argument position unexpectedly opened.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("unverified ABI argument position"), std::string_view::npos);
    }
}
/// Verifies repeated calls to one function identity consume their corresponding effects by ordinal.
TEST(PatchSdkSnapshotRuntimeTests, ReplaysRepeatedMockCallsInRecordedOrder) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        auto second_call = document.at("mockCalls").at(0);
        document["mockCalls"].at(0)["diagnosticCallsiteAddress"] = 0x7fff00001234ULL;
        second_call["callOrdinal"] = 1U;
        second_call["calleeOccurrence"] = 1U;
        second_call["diagnosticCallsiteAddress"] = 0x7fff00005678ULL;
        second_call["effects"].at(0).at("path").at("root")["callOrdinal"] = 1U;
        second_call["effects"].at(0)["bytes"] = {41U, 0U, 0U, 0U};
        document["mockCalls"].push_back(std::move(second_call));
        document["expectedOutputs"].at(0)["bytes"] = {48U, 0U, 0U, 0U};
        document["expectedReturn"]["bytes"] = {48U, 0U, 0U, 0U};
    });
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");

    EXPECT_EQ(runtime->run(&snapshot_repeated_mock_function), 48);
}

/// Verifies a locally correct boundary value cannot hide an expected external call the edited function omitted.
TEST(PatchSdkSnapshotRuntimeTests, RejectsMissingRecordedMockCall) {
    SnapshotFixtureFile fixture;
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");

    try {
        static_cast<void>(runtime->run(&snapshot_missing_mock_function));
        FAIL() << "An edited function that skipped a recorded external call unexpectedly passed.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("before every recorded external call"), std::string_view::npos);
    }
}

/// Verifies an edited function cannot consume more external calls than the invocation recorded.
TEST(PatchSdkSnapshotRuntimeTests, RejectsUnexpectedExtraMockCall) {
    SnapshotFixtureFile fixture;
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");

    try {
        static_cast<void>(runtime->run(&snapshot_repeated_mock_function));
        FAIL() << "An unrecorded extra function_reference call unexpectedly passed.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("absent from this snapshot"), std::string_view::npos);
    }
}

/// Verifies a changed callee order is rejected even when the first recorded call matches.
TEST(PatchSdkSnapshotRuntimeTests, RejectsChangedMockCallOrder) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        auto second_call = document.at("mockCalls").at(0);
        second_call["callOrdinal"] = 1U;
        second_call["calleeOccurrence"] = 1U;
        second_call["callee"]["relativeEntry"] = 0x789U;
        document["mockCalls"].push_back(std::move(second_call));
    });
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");

    try {
        static_cast<void>(runtime->run(&snapshot_repeated_mock_function));
        FAIL() << "A changed external callee order unexpectedly passed.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("changed recorded call order"), std::string_view::npos);
    }
}

/// Verifies a snapshot from another schema generation is rejected with a regeneration-required failure.
TEST(PatchSdkSnapshotRuntimeTests, RejectsUnsupportedSchemaVersion) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(),
                             [](nlohmann::ordered_json& document) { document["schemaVersion"]["major"] = 2U; });

    try {
        static_cast<void>(SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1"));
        FAIL() << "An unsupported snapshot schema unexpectedly opened.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("regenerate function tests"), std::string_view::npos);
    }
}

/// Verifies stale generated code receives a regeneration error before its ABI values are materialized.
TEST(PatchSdkSnapshotRuntimeTests, RejectsStalePrototypeFingerprint) {
    SnapshotFixtureFile fixture;

    try {
        static_cast<void>(
            SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "changed-prototype-v2"));
        FAIL() << "A snapshot for an earlier function prototype unexpectedly opened.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("Snapshot prototype is stale"), std::string_view::npos);
    }
}

/// Verifies an ABI outside the supported Windows x64 contract is rejected instead of being reinterpreted.
TEST(PatchSdkSnapshotRuntimeTests, RejectsUnsupportedCallingConvention) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(
        fixture.path(), [](nlohmann::ordered_json& document) { document["abi"]["callingConvention"] = "sysv-x64"; });

    try {
        static_cast<void>(SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1"));
        FAIL() << "An unsupported function calling convention unexpectedly opened.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("ABI is unsupported"), std::string_view::npos);
    }
}

/// Verifies nested input and output paths resolve only after pointer edges fix the isolated object graph.
TEST(PatchSdkSnapshotRuntimeTests, FixesNestedObjectPointerBeforeApplyingInputs) {
    NestedSnapshotFixtureFile fixture;
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "nested-prototype");

    EXPECT_EQ(runtime->run(&snapshot_nested_sdk_function), 6);
}

/// Verifies a recorded final pointer graph follows the retargeted object and rejects a stale target edge.
TEST(PatchSdkSnapshotRuntimeTests, ChecksFinalPointerTopologyAfterNestedObjectRetargeting) {
    NestedSnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        using Json = nlohmann::ordered_json;
        document["arguments"][1]["object"] = Json{{"objectId", 3U}, {"offset", 0U}};
        document["objects"].push_back(Json{{"objectId", 3U},
                                           {"byteSize", 4U},
                                           {"alignment", 4U},
                                           {"aliases", Json::array()}});
        document["inputs"][1]["bytes"] = {12U, 0U, 0U, 0U};
        document["expectedOutputs"][0]["bytes"] = {12U, 0U, 0U, 0U};
        document["expectedReturn"]["bytes"] = {12U, 0U, 0U, 0U};
        document["expectedPointerEdges"] = Json::array(
            {Json{{"sourceObjectId", 1U},
                  {"sourceOffset", 0U},
                  {"target", Json{{"objectId", 3U}, {"offset", 0U}}}}});
    });
    auto correct_runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "nested-prototype");
    EXPECT_EQ(correct_runtime->run(&snapshot_retarget_nested_sdk_function), 12);

    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        document["expectedPointerEdges"][0]["target"] = nlohmann::ordered_json{{"objectId", 2U}, {"offset", 0U}};
    });
    auto stale_topology_runtime =
        SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "nested-prototype");
    EXPECT_THROW((static_cast<void>(stale_topology_runtime->run(&snapshot_retarget_nested_sdk_function))),
                 std::runtime_error);
}

/// Verifies pointer returns compare by stable arena object identity instead of raw process address.
TEST(PatchSdkSnapshotRuntimeTests, ComparesNormalizedPointerReturn) {
    PointerReturnSnapshotFixtureFile fixture;
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "pointer-return-prototype");

    auto* returned = runtime->run(&snapshot_pointer_return_sdk_function);
    ASSERT_NE(returned, nullptr);
    EXPECT_EQ(*returned, 12);
}

/// Replays an integer-typed address argument through an arena object only when the snapshot carries pointer identity.
TEST(PatchSdkSnapshotRuntimeTests, ReplaysPcodeProvenIntegerAddressThroughArena) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        using Json = nlohmann::ordered_json;
        const Json argument_root{{"kind", "function_argument"}, {"argumentIndex", 0U},  {"module", ""},
                                 {"relativeAddress", 0U},       {"threadLocalKey", ""}, {"callOrdinal", 0U},
                                 {"callArgumentIndex", 0U}};
        const Json argument_path{{"root", argument_root}, {"steps", Json::array()}, {"byteOffset", 24U}};
        document["arguments"] = Json::array(
            {Json{{"kind", "object_pointer"},
                  {"typeFingerprint", "int8"},
                  {"bytes", Json::array()},
                  {"object", Json{{"objectId", 1U}, {"offset", 0U}}}},
             Json{{"kind", "scalar"}, {"typeFingerprint", "uint4"}, {"bytes", {8U, 0U, 0U, 0U}}, {"object", nullptr}}});
        document["objects"] = Json::array({Json{
            {"objectId", 1U},
            {"byteSize", 28U},
            {"alignment", 1U},
            {"aliases", Json::array({Json{{"root", argument_root}, {"steps", Json::array()}, {"byteOffset", 0U}}})}}});
        document["pointerEdges"] = Json::array();
        document["inputs"] = Json::array({Json{{"path", argument_path}, {"bytes", {51U, 0U, 0U, 0U}}}});
        document["mockCalls"] = Json::array();
        document["expectedReturn"] = nullptr;
        document["expectedOutputs"] = Json::array({Json{{"path", argument_path}, {"bytes", {43U, 0U, 0U, 0U}}}});
        document["abi"]["prototypeFingerprint"] = "opaque-integer-pointer-v1";
    });
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "opaque-integer-pointer-v1");

    EXPECT_NO_THROW(runtime->run(&snapshot_opaque_integer_pointer_sdk_function));
}

/// Replays an analyzed callback argument through an identity-checked trampoline while preserving array boundaries.
TEST(PatchSdkSnapshotRuntimeTests, ReplaysDirectFunctionPointerArgumentAndSortedArray) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        using Json = nlohmann::ordered_json;
        const auto module = test_executable_module_name();
        const Json argument_root{{"kind", "function_argument"}, {"argumentIndex", 0U},  {"module", ""},
                                 {"relativeAddress", 0U},       {"threadLocalKey", ""}, {"callOrdinal", 0U},
                                 {"callArgumentIndex", 0U}};
        const Json array_pointer{{"kind", "object_pointer"},
                                 {"typeFingerprint", "type.int4*"},
                                 {"bytes", Json::array()},
                                 {"object", Json{{"objectId", 1U}, {"offset", 0U}}},
                                 {"functionTarget", nullptr}};
        const Json callback_pointer{{"kind", "function_pointer"},
                                   {"typeFingerprint", "snapshot.compare*"},
                                   {"bytes", Json::array()},
                                   {"object", nullptr},
                                   {"functionTarget", Json{{"module", module}, {"relativeEntry", snapshot_mock_rva}}}};
        const auto object_pointer = [](std::uint64_t offset) {
            return Json{{"kind", "object_pointer"},
                        {"typeFingerprint", "type.int4*"},
                        {"bytes", Json::array()},
                        {"object", Json{{"objectId", 1U}, {"offset", offset}}},
                        {"functionTarget", nullptr}};
        };
        const Json path{{"root", argument_root}, {"steps", Json::array()}, {"byteOffset", 0U}};
        const Json comparator{{"module", module}, {"relativeEntry", snapshot_mock_rva}};

        document["arguments"] = Json::array({array_pointer, callback_pointer});
        document["objects"] = Json::array({Json{{"objectId", 1U},
                                               {"byteSize", 8U},
                                               {"alignment", 4U},
                                               {"aliases", Json::array({Json{{"root", argument_root},
                                                                              {"steps", Json::array()},
                                                                              {"byteOffset", 0U}}})}}});
        document["pointerEdges"] = Json::array();
        document["expectedPointerEdges"] = Json::array();
        document["functionPointers"] = Json::array();
        document["inputs"] = Json::array({Json{{"path", path}, {"bytes", {9U, 0U, 0U, 0U, 3U, 0U, 0U, 0U}}}});
        document["mockCalls"] = Json::array({Json{{"callee", comparator},
                                                  {"callOrdinal", 0U},
                                                  {"calleeOccurrence", 0U},
                                                  {"diagnosticCallsiteAddress", nullptr},
                                                  {"arguments", Json::array({object_pointer(0U), object_pointer(4U)})},
                                                  {"argumentVerification", {true, true}},
                                                  {"verifyArguments", true},
                                                  {"result", Json{{"kind", "scalar"},
                                                                   {"typeFingerprint", "type.int4"},
                                                                   {"bytes", {1U, 0U, 0U, 0U}},
                                                                   {"object", nullptr}}},
                                                  {"completion", "normal_return"},
                                                  {"exceptionType", ""},
                                                  {"effects", Json::array()}}});
        document["expectedOutputs"] = Json::array({Json{{"path", path},
                                                        {"bytes", {3U, 0U, 0U, 0U, 9U, 0U, 0U, 0U}}}});
        document["expectedReturn"] = Json{{"kind", "scalar"},
                                          {"typeFingerprint", "type.int4"},
                                          {"bytes", {53U, 1U, 0U, 0U}},
                                          {"object", nullptr}};
    });

    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    EXPECT_EQ(runtime->run(&snapshot_direct_callback_sort_sdk_function), 309);
}

/// Verifies a callback passed through a direct mock boundary by its stable module-relative identity.
TEST(PatchSdkSnapshotRuntimeTests, VerifiesFunctionPointerArgumentAtDirectMockBoundary) {
    SnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        using Json = nlohmann::ordered_json;
        const auto module = test_executable_module_name();
        const Json callback_target{{"module", module}, {"relativeEntry", snapshot_mock_rva + 1U}};
        const Json callback_value{{"kind", "function_pointer"},
                                  {"typeFingerprint", "snapshot.compare*"},
                                  {"bytes", Json::array()},
                                  {"object", nullptr},
                                  {"functionTarget", callback_target}};
        const Json mock_call{{"callee", Json{{"module", module}, {"relativeEntry", snapshot_mock_rva}}},
                             {"callOrdinal", 0U},
                             {"calleeOccurrence", 0U},
                             {"diagnosticCallsiteAddress", nullptr},
                             {"arguments", Json::array({callback_value})},
                             {"argumentVerification", {true}},
                             {"verifyArguments", true},
                             {"result", nullptr},
                             {"completion", "normal_return"},
                             {"exceptionType", ""},
                             {"effects", Json::array()}};

        document["arguments"] = Json::array({callback_value});
        document["objects"] = Json::array();
        document["pointerEdges"] = Json::array();
        document["expectedPointerEdges"] = Json::array();
        document["functionPointers"] = Json::array();
        document["inputs"] = Json::array();
        document["mockCalls"] = Json::array({mock_call});
        document["expectedOutputs"] = Json::array();
        document["expectedReturn"] = nullptr;
    });

    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    EXPECT_NO_THROW(runtime->run(&snapshot_forward_callback_sdk_function));
}

/// Verifies exact floating-point argument reconstruction and return comparison in the generated SDK runner.
TEST(PatchSdkSnapshotRuntimeTests, ReconstructsAndComparesFloatingPointValues) {
    FloatingPointSnapshotFixtureFile fixture;
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "floating-prototype");

    EXPECT_EQ(runtime->run(&snapshot_float_sdk_function), 4.0);
}

/// Runs the compiled editable function when the original target module is absent from this standalone test process.
TEST(PatchSdkSnapshotRuntimeTests, ValidatesSnapshotIdentityWithoutLoadingOriginalModule) {
    FloatingPointSnapshotFixtureFile fixture;
    rewrite_snapshot_fixture(fixture.path(), [](nlohmann::ordered_json& document) {
        document["targetFunction"]["module"] = "target-not-loaded.exe";
    });
    auto runtime = SnapshotTestRuntime::open(
        fixture.path(), SnapshotFunctionIdentity{"target-not-loaded.exe", snapshot_target_rva}, "floating-prototype");

    EXPECT_EQ(runtime->run(&snapshot_float_sdk_function), 4.0);
}

/// Rejects a stale image-relative identity before allocating inputs or calling the compiled editable function.
TEST(PatchSdkSnapshotRuntimeTests, RejectsStaleSnapshotFunctionIdentity) {
    FloatingPointSnapshotFixtureFile fixture;
    auto identity = snapshot_target_identity();
    ++identity.relative_entry;

    try {
        static_cast<void>(SnapshotTestRuntime::open(fixture.path(), std::move(identity), "floating-prototype"));
        FAIL() << "A snapshot for a different function RVA unexpectedly opened.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("target module or RVA"), std::string_view::npos);
    }
}

/// Verifies a wrong edited result is reported and remains wrong instead of being overwritten by oracle bytes.
TEST(PatchSdkSnapshotRuntimeTests, IncorrectEditedLogicFailsWithoutOracleRepair) {
    SnapshotFixtureFile fixture;
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    last_bad_snapshot_result = 0;

    EXPECT_THROW((static_cast<void>(runtime->run(&snapshot_bad_function))), std::runtime_error);
    EXPECT_EQ(last_bad_snapshot_result, 48);
}

/// Verifies final memory comparison reports a wrong field without repairing it from the expected output bytes.
TEST(PatchSdkSnapshotRuntimeTests, IncorrectMemoryOutputFailsWithoutOracleRepair) {
    SnapshotFixtureFile fixture;
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "prototype-v1");
    last_bad_snapshot_output = 0;

    try {
        static_cast<void>(runtime->run(&snapshot_bad_output_function));
        FAIL() << "A wrong output field unexpectedly matched the snapshot.";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string_view{error.what()}.find("normalized memory path"), std::string_view::npos);
    }
    EXPECT_EQ(last_bad_snapshot_output, 48);
}

/// Verifies a portable sidecar is loaded, pointer arguments are rebased, base bytes are injected, and mock effects run.
TEST(PatchSdkSnapshotRuntimeTests, PortableSnapshotInjectsArrayAndAppliesMockEffect) {
    PortableSnapshotFixtureFile fixture;
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "portable-prototype",
                                             SnapshotValidationMode::strict);

    EXPECT_EQ(runtime->run(&snapshot_portable_full_sdk_function), 17);
}

/// Verifies strict mode rejects a changed mock argument while the default non-strict mode still checks final results.
TEST(PatchSdkSnapshotRuntimeTests, PortableSnapshotStrictnessIsSelectableAndDefaultsToNonStrict) {
    PortableSnapshotFixtureFile fixture;
    auto default_runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "portable-prototype");
    auto strict_runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "portable-prototype",
                                                   SnapshotValidationMode::strict);

    EXPECT_EQ(default_runtime->run(&snapshot_portable_mismatched_call_sdk_function), 17);
    EXPECT_THROW((static_cast<void>(strict_runtime->run(&snapshot_portable_mismatched_call_sdk_function))),
                 std::runtime_error);
}

/// Verifies a KERNEL32 named import is replaced by the ordered mock and its original IAT slot is restored afterward.
TEST(PatchSdkSnapshotRuntimeTests, PortableSnapshotDispatchesAndRestoresExternalImport) {
    PortableSnapshotFixtureFile fixture{true};
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "portable-prototype",
                                             SnapshotValidationMode::strict);
    const auto before = GetTickCount();

    EXPECT_EQ(runtime->run(&snapshot_portable_external_import_sdk_function), 17);
    EXPECT_LT(static_cast<DWORD>(GetTickCount() - before), 1000U);
}

/// Verifies non-strict replay still compares the final written array and does not repair a wrong implementation.
TEST(PatchSdkSnapshotRuntimeTests, PortableSnapshotNonStrictModeRejectsIncorrectFinalMemory) {
    PortableSnapshotFixtureFile fixture;
    auto runtime = SnapshotTestRuntime::open(fixture.path(), snapshot_target_identity(), "portable-prototype");

    EXPECT_THROW((static_cast<void>(runtime->run(&snapshot_portable_bad_output_sdk_function))), std::runtime_error);
}

/// Verifies the single generated-test entry discovers sorted invocation files and runs each exactly once.
TEST(PatchSdkSnapshotRuntimeTests, GeneratedRunnerDiscoversInvocationFiles) {
    SnapshotFixtureDirectory fixture;

    EXPECT_EQ(recode::patch::test::run_all_snapshots<&snapshot_good_function>(
                  fixture.path(), snapshot_target_identity(), "prototype-v1"),
              1U);
}

/// Verifies a JSON symlink cannot redirect snapshot loading outside the selected test-owned directory.
TEST(PatchSdkSnapshotRuntimeTests, GeneratedRunnerRejectsJsonSymbolicLinks) {
    SnapshotFixtureDirectory fixture;
    SnapshotFixtureFile external_snapshot;
    std::error_code error;
    const auto link = fixture.path() / "external.json";
    std::filesystem::create_symlink(external_snapshot.path(), link, error);
    if (error)
        GTEST_SKIP() << "The current Windows account cannot create symbolic links.";

    EXPECT_THROW((static_cast<void>(recode::patch::test::run_all_snapshots<&snapshot_good_function>(
                     fixture.path(), snapshot_target_identity(), "prototype-v1"))),
                 std::runtime_error);
}

/// Verifies main executable offsets remain RVA values until runtime resolution.
TEST(PatchSdkTargetAddressTests, MainExecutableStoresAnRva) {
    constexpr auto target = TargetAddress::main_executable(0x1234U);

    EXPECT_EQ(target.kind(), TargetAddressKind::main_executable);
    EXPECT_EQ(target.rva(), 0x1234U);
    EXPECT_TRUE(target.module_name().empty());
}

/// Verifies named module targets retain their stable module identity and RVA.
TEST(PatchSdkTargetAddressTests, NamedModuleStoresModuleAndRva) {
    constexpr auto target = TargetAddress::named_module(L"GTA5.exe", 0xabcU);

    EXPECT_EQ(target.kind(), TargetAddressKind::named_module);
    EXPECT_EQ(target.module_name(), L"GTA5.exe");
    EXPECT_EQ(target.rva(), 0xabcU);
}

/// Verifies executable module lookup produces a current-process address only on Windows.
TEST(PatchSdkTargetAddressTests, MainExecutableRvaResolvesAgainstCurrentImage) {
#ifdef _WIN32
    const auto* address = resolve_target_address(TargetAddress::main_executable(0U));
    ASSERT_NE(address, nullptr);
    EXPECT_EQ(address, GetModuleHandleW(nullptr));
#else
    GTEST_SKIP() << "Current-process module resolution requires Windows";
#endif
}

/// Verifies unresolved names fail explicitly rather than becoming a guessed address.
TEST(PatchSdkTargetAddressTests, MissingNamedModuleReturnsNull) {
    EXPECT_EQ(resolve_target_address(TargetAddress::named_module(L"recode_missing_module.dll", 0x100U)), nullptr);
}

/// Verifies typed function references resolve to callable code at the current executable RVA.
TEST(PatchSdkTargetAddressTests, FunctionHelperPreservesTheGeneratedFunctionPointerType) {
    const auto target = TargetAddress::main_executable(executable_rva(&registration_probe));
    const auto resolved = function<decltype(&registration_probe)>(target);

    EXPECT_EQ(resolved(41), 42);
}

/// Verifies a bare main-image RVA selects the convenience overload and remains callable after ASLR resolution.
TEST(PatchSdkTargetAddressTests, FunctionHelperResolvesMainExecutableRvaDirectly) {
    const auto resolved = function<decltype(&registration_probe)>(executable_rva(&registration_probe));

    EXPECT_EQ(resolved(41), 42);
}

/// Verifies a call-site alias can invoke a target with fewer arguments than its recovered declaration.
TEST(PatchSdkTargetAddressTests, FunctionReferenceAdaptsToTheArgumentsPresentAtTheCallSite) {
    const auto resolved = function_reference<decltype(&registration_probe)>(executable_rva(&zero_argument_probe));

    EXPECT_EQ(resolved(), 73);
}

/// Verifies typed data references preserve lvalue identity for writable generated globals.
TEST(PatchSdkTargetAddressTests, DataHelperReturnsTheTargetGlobalLvalue) {
    const auto target = TargetAddress::main_executable(executable_rva(&data_probe));
    auto& resolved = data<std::int32_t>(target);

    EXPECT_EQ(&resolved, &data_probe);
    EXPECT_EQ(resolved, 17);
}

/// Verifies a bare main-image RVA returns the original writable global through the convenience overload.
TEST(PatchSdkTargetAddressTests, DataHelperResolvesMainExecutableRvaDirectly) {
    auto& resolved = data<std::int32_t>(executable_rva(&data_probe));

    EXPECT_EQ(&resolved, &data_probe);
    EXPECT_EQ(resolved, 17);
}

/// Verifies lazy global aliases preserve reads, writes, compound operators, and address-taking.
TEST(PatchSdkTargetAddressTests, DataReferenceForwardsOrdinaryLvalueOperations) {
    auto resolved = data_reference<std::int32_t>(executable_rva(&data_probe));

    EXPECT_EQ(resolved++, 17);
    resolved += 3;
    resolved &= 0x1f;
    resolved <<= 1;
    resolved -= 2;
    resolved /= 2;
    resolved %= 7;
    resolved |= 8;
    resolved ^= 2;
    resolved *= 2;
    resolved >>= 1;
    --resolved;

    EXPECT_EQ(static_cast<std::int32_t&>(resolved), 11);
    EXPECT_EQ(&resolved, &data_probe);
    resolved = 17;
    EXPECT_EQ(data_probe, 17);
}

/// Verifies named-module resolution uses the loaded module base rather than a preferred image address.
TEST(PatchSdkTargetAddressTests, NamedModuleRvaResolvesAgainstTheCurrentModuleBase) {
    const auto target = TargetAddress::named_module(L"kernel32.dll", 0U);

    EXPECT_EQ(resolve_target_address(target), GetModuleHandleW(L"kernel32.dll"));
}

/// Verifies private replacements register one persistent descriptor without invoking the installer.
TEST(PatchSdkRegistrationTests, StaticRegistrationAddsOneDescriptorWithoutInstallingHooks) {
    const auto count_before = registered_hook_count();
    static const HookRegistration registration{TargetAddress::main_executable(0x987U), &registration_probe};

    EXPECT_EQ(registered_hook_count(), count_before + 1U);
    static_cast<void>(registration);
}

/// Verifies duplicate target addresses are rejected before the SDK mutates executable code.
TEST(PatchSdkRegistrationTests, DuplicateTargetsAreDetectedBeforeMinHookInstallation) {
    static const HookRegistration first{TargetAddress::main_executable(0xdeadU), &registration_probe};
    static const HookRegistration second{TargetAddress::main_executable(0xdeadU), &registration_probe};

    EXPECT_EQ(validate_registered_hook_targets(), PatchInitializationStatus::duplicate_target);
    static_cast<void>(first);
    static_cast<void>(second);
}

/// Verifies an original trampoline cannot be requested before a hook target has been installed.
TEST(PatchSdkRegistrationTests, OriginalHelperReportsAnUnavailableTrampoline) {
    const auto target = TargetAddress::main_executable(0x123U);
    const auto original_function = original_reference<decltype(&registration_probe)>(target.rva());

    EXPECT_EQ(original_trampoline(target), nullptr);
    EXPECT_THROW((static_cast<void>(original<decltype(&registration_probe)>(target))), std::runtime_error);
    EXPECT_THROW((static_cast<void>(original_function(2))), std::runtime_error);
}

} // namespace
} // namespace recode::patch::tests
