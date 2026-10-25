// Module purpose: This module compiles deterministic native function fixtures used to exercise capture schemas. The
// implementations include independent CRT-like routines, pointers, arrays, object layouts, virtual dispatch, recursion,
// and call effects so golden snapshots cover distinct state shapes rather than one synthetic function.
export module recode.test_snapshot.fixtures;

import std;

export namespace recode::test_snapshot::fixtures {

/// Declares the operating-system import used to verify module-qualified external callee metadata.
extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount();

/// Names a compiled fixture entry and a zero-argument exercise wrapper used by the test executable.
struct FixtureFunction {
    /// Stable symbol name used by the schema request and name-based fixture lookup.
    std::string_view name;
    /// Native function entry address represented as an integer for the selected Windows test ABI.
    std::uintptr_t address{};
    /// Wrapper that initializes deterministic inputs, calls the fixture, and returns a compact result.
    std::uint64_t (*exercise)(){};
};

/// Adds two signed 32-bit inputs as the simplest register-only fixture.
/// @param left First signed integer argument.
/// @param right Second signed integer argument.
/// @return The exact signed sum.
extern "C" __declspec(noinline) int fixture_add_i32(int left, int right) {
    return left + right;
}

/// Combines one GPR integer with explicit double and float register arguments.
/// @param seed Integer contribution.
/// @param wide Double contribution.
/// @param narrow Float contribution.
/// @return Exact double result used to verify XMM result bytes.
extern "C" __declspec(noinline) double fixture_mix_fp(int seed, double wide, float narrow) {
    return static_cast<double>(seed) + wide + static_cast<double>(narrow);
}

/// Mutates one module-global counter and returns its new value.
/// @param amount Increment applied to the global counter.
/// @return Updated global value.
extern "C" __declspec(noinline) int fixture_global_add(int amount);
/// Stores deterministic global fixture state that represents memory not reachable from an ABI pointer argument.
int fixture_global_counter = 40;
extern "C" __declspec(noinline) int fixture_global_add(int amount) {
    fixture_global_counter += amount;
    return fixture_global_counter;
}

/// Writes an output field while preserving a read-only input and guard field.
/// @param input Read-only input value.
/// @param output Writable result cell.
/// @param guard Read-only sentinel that must remain unchanged.
/// @return The written output value.
extern "C" __declspec(noinline) int fixture_write_fields(int input, int* output, const int* guard) {
    *output = input + 4;
    return *output + (*guard - *guard);
}

/// Adds five to a nested integer and returns a value derived from its updated contents.
/// @param value Pointer to the nested state field.
/// @return Twice the updated field value.
int fixture_nested_helper(int* value) {
    *value += 5;
    return *value * 2;
}

/// Updates a nested object reached through an outer object's pointer field.
/// @param outer Outer record whose pointer is stored at byte offset eight.
/// @return Helper result plus the target's own post-call increment.
extern "C" __declspec(noinline) int fixture_nested_before_call(void* outer);
/// Stores a prefix and one child pointer at the exact offsets consumed by the nested-route fixture schema.
struct alignas(8) NestedOuter {
    /// Deterministic prefix that places child at offset eight.
    std::uint64_t prefix;
    /// Pointer to the scalar child field.
    int* child;
};
extern "C" __declspec(noinline) int fixture_nested_before_call(void* opaque_outer) {
    auto* outer = static_cast<NestedOuter*>(opaque_outer);
    ++*outer->child;
    return fixture_nested_helper(outer->child) + 1;
}

/// Scans a bounded NUL-terminated byte sequence without calling the CRT strlen.
/// @param text Non-null byte string containing a terminator within the caller's declared window.
/// @return Number of bytes preceding the first terminator.
extern "C" __declspec(noinline) std::size_t fixture_strlen(const char* text) {
    std::size_t length{};
    while (text[length] != '\0')
        ++length;
    return length;
}

/// Increments every selected 32-bit array element and returns the updated sum.
/// @param values Writable integer array.
/// @param count Exact number of elements in values.
/// @return Sum of all transformed elements.
extern "C" __declspec(noinline) int fixture_transform_u32(std::uint32_t* values, std::size_t count) {
    int sum{};
    for (std::size_t index = 0; index < count; ++index)
        sum += static_cast<int>(++values[index]);
    return sum;
}

/// Updates one field in each strided object and returns the resulting aggregate.
/// @param objects Writable array of records.
/// @param count Exact number of records.
/// @return Sum of each updated value.
extern "C" __declspec(noinline) int fixture_update_object_array(void* objects, std::size_t count);
/// Models an array element with separately selected value and limit fields plus unobserved padding.
struct FixtureObject {
    /// Writable scalar at offset zero.
    int value;
    /// Padding kept outside the selected schema cells.
    std::array<std::byte, 4> first_padding;
    /// Read-only limit at offset eight.
    int limit;
    /// Trailing padding excluded from the observed object fields.
    std::array<std::byte, 4> second_padding;
};
static_assert(sizeof(FixtureObject) == 16U);
extern "C" __declspec(noinline) int fixture_update_object_array(void* raw_objects, std::size_t count) {
    auto* objects = static_cast<FixtureObject*>(raw_objects);
    int sum{};
    for (std::size_t index = 0; index < count; ++index) {
        objects[index].value += objects[index].limit;
        sum += objects[index].value;
    }
    return sum;
}

/// Updates through an interior alias while preserving the shared allocation identity.
/// @param first Pointer to the start of a two-element integer allocation.
/// @param interior Pointer to the second integer in the same allocation.
/// @param optional Optional third alias, which may be null.
/// @return The final value reached through interior.
extern "C" __declspec(noinline) int fixture_alias_update(int* first, int* interior, int* optional);
extern "C" __declspec(noinline) int fixture_alias_update(int*, int* interior, int* optional) {
    if (optional != nullptr)
        *optional = 0;
    *interior += 4;
    return *interior;
}

/// Doubles a value through a helper with a different call-site identity.
/// @param value Integer input.
/// @return Doubled input.
int fixture_scale(int value) {
    return value * 2;
}

/// Adds one to its input as a deterministic passthrough helper.
/// @param value Integer input.
/// @return Input plus one.
int fixture_add_one(int value) {
    return value + 1;
}

/// Calls two modeled scale sites and one ordinary passthrough helper.
/// @param seed Value passed to each helper.
/// @return Sum of helper results.
extern "C" __declspec(noinline) int fixture_call_twice(int seed) {
    return fixture_scale(seed) + fixture_add_one(seed) + fixture_scale(seed + 1);
}

/// Adds five to state and returns twice the updated value.
/// @param state Pointer to caller-owned state.
/// @param delta Increment supplied by the caller.
/// @return Twice the updated value.
int fixture_before_after_helper(int* state, int delta) {
    *state += delta;
    return *state * 2;
}

/// Produces caller-owned and callee-owned state changes around a helper call.
/// @param state State whose value and audit fields are observed.
/// @return Helper result plus the target's return increment.
extern "C" __declspec(noinline) int fixture_before_after(void* opaque_state);
/// Models caller state changed on both sides of a mocked helper call.
struct BeforeAfterState {
    /// Value changed by the target and helper.
    int value;
    /// Value written by the target after the helper returns.
    int audit;
};
extern "C" __declspec(noinline) int fixture_before_after(void* opaque_state) {
    auto* state = static_cast<BeforeAfterState*>(opaque_state);
    ++state->value;
    const auto helper_result = fixture_before_after_helper(&state->value, 5);
    state->audit = state->value + 1;
    return helper_result + 1;
}

/// Defines the virtual interface used by the receiver/vtable fixture.
class FixtureCounter {
public:
    /// Releases a polymorphic fixture object.
    virtual ~FixtureCounter() = default;
    /// Adds a value to the receiver's declared state.
    /// @param amount Increment selected by the caller.
    /// @return New receiver state.
    virtual int add(int amount) = 0;
};

/// Implements the virtual update on one object field.
/// Implements virtual receiver behavior over caller-owned storage, exposing both dispatch and object-field state.
class FixtureCounterImpl final : public FixtureCounter {
public:
    /// Creates a counter view over caller-owned storage.
    /// @param value Pointer to the observed receiver field.
    explicit FixtureCounterImpl(int* value) : value_(value) {}
    /// Applies one virtual increment to the observed field.
    /// @param amount Increment selected by the caller.
    /// @return New receiver field value.
    int add(int amount) override {
        *value_ += amount;
        return *value_;
    }

private:
    /// Caller-owned value changed by the virtual method.
    int* value_;
};

/// Dispatches through a virtual method and then reads the updated receiver.
/// @param counter Receiver whose vptr and value are part of the schema.
/// @return Updated value plus one.
extern "C" __declspec(noinline) int fixture_virtual_counter_update(FixtureCounter* counter) {
    return counter->add(2) + 1;
}

/// Retargets a holder after mutating the entry-bound child object.
/// @param holder Pointer holder with a replacement child.
/// @return Value in the newly selected child.
extern "C" __declspec(noinline) int fixture_retarget_and_return(int** holder, int* replacement) {
    **holder += 1;
    *holder = replacement;
    return **holder;
}

/// Recurses through a function with eight explicit integer arguments.
/// @param depth Remaining recursive activations.
/// @param a First scalar argument.
/// @param b Second scalar argument.
/// @param c Third scalar argument.
/// @param d Fourth scalar argument.
/// @param e Fifth scalar argument, normally stack-passed on Windows x64.
/// @param f Sixth scalar argument, normally stack-passed on Windows x64.
/// @param g Seventh scalar argument, normally stack-passed on Windows x64.
/// @return Sum of the seven scalar arguments plus one per non-base activation.
extern "C" __declspec(noinline) int fixture_recursive8(int depth, int a, int b, int c, int d, int e, int f, int g) {
    if (depth <= 1)
        return a + b + c + d + e + f + g;
    return fixture_recursive8(depth - 1, a, b, c, d, e, f, g) + 3;
}

/// Sorts a generic array with a comparator without calling the CRT qsort.
/// @param base First byte of a writable array.
/// @param count Number of array elements.
/// @param width Size of each element in bytes.
/// @param compare Comparator supplied by the caller.
/// @return Number of comparator calls made by the deterministic adjacent-swap algorithm.
/// Carries the exact comparator ABI required by the independent generic sort fixture.
using FixtureCompare = int (*)(const void*, const void*);
extern "C" __declspec(noinline) std::size_t fixture_qsort(void* base, std::size_t count, std::size_t width,
                                                           FixtureCompare compare) {
    auto* bytes = static_cast<std::byte*>(base);
    std::size_t comparisons{};
    std::vector<std::byte> temporary(width);
    for (std::size_t end = count; end > 1U; --end) {
        for (std::size_t index = 0; index + 1U < end; ++index) {
            auto* left = bytes + index * width;
            auto* right = bytes + (index + 1U) * width;
            ++comparisons;
            if (compare(left, right) > 0) {
                std::copy_n(left, width, temporary.begin());
                std::copy_n(right, width, left);
                std::ranges::copy(temporary, right);
            }
        }
    }
    return comparisons;
}

/// Calls one Kernel32 import through the native Windows import table.
/// @return The raw system tick value returned by GetTickCount.
extern "C" __declspec(noinline) std::uint32_t fixture_external_tick_count() {
    return static_cast<std::uint32_t>(GetTickCount());
}

/// Compares two signed 32-bit elements for the qsort fixture.
/// @param left Pointer to the first four-byte value.
/// @param right Pointer to the second four-byte value.
/// @return Negative, zero, or positive ordering result.
int fixture_compare_i32(const void* left, const void* right) {
    const auto lhs = *static_cast<const std::int32_t*>(left);
    const auto rhs = *static_cast<const std::int32_t*>(right);
    return (lhs > rhs) - (lhs < rhs);
}

/// Sorts a fixed unsorted input and verifies the complete output sequence.
/// @return One when the independent sort produces the exact ascending array.
extern "C" __declspec(noinline) std::uint64_t fixture_qsort_exercise();
extern "C" __declspec(noinline) std::uint64_t fixture_qsort_exercise() {
    std::array<std::int32_t, 5> values{41, 7, 23, 9, 18};
    const auto comparisons = fixture_qsort(values.data(), values.size(), sizeof(values[0]), fixture_compare_i32);
    return comparisons == 10U && values == std::array<std::int32_t, 5>{7, 9, 18, 23, 41} ? 1U : 0U;
}

/// Exercises the independent strlen with a deterministic three-character string.
/// @return String length observed by the no-CRT implementation.
std::uint64_t exercise_strlen() {
    constexpr char text[]{"abc"};
    return fixture_strlen(text);
}

/// Exercises global mutation with a known starting value.
/// @return Updated global counter after adding two.
std::uint64_t exercise_global() {
    fixture_global_counter = 40;
    return static_cast<std::uint64_t>(fixture_global_add(2));
}

/// Exercises the write-only output field with a stable input and guard.
/// @return Value returned by the target after its output write.
std::uint64_t exercise_write_fields() {
    int output = -99;
    const int guard = 0x55;
    return static_cast<std::uint64_t>(fixture_write_fields(3, &output, &guard));
}

/// Exercises the nested pointer path from an outer record to its child.
/// @return Value returned after the target and helper updates.
std::uint64_t exercise_nested() {
    int child = 10;
    NestedOuter outer{0x1234U, &child};
    return static_cast<std::uint64_t>(fixture_nested_before_call(&outer));
}

/// Exercises bounded array transformation on three values.
/// @return Sum of the transformed array.
std::uint64_t exercise_transform() {
    std::array<std::uint32_t, 3> values{2U, 5U, 8U};
    return static_cast<std::uint64_t>(fixture_transform_u32(values.data(), values.size()));
}

/// Exercises strided class/record field updates.
/// @return Sum of the two updated object values.
std::uint64_t exercise_objects() {
    std::array<FixtureObject, 2> objects{
        FixtureObject{1, {}, 10, {}},
        FixtureObject{2, {}, 20, {}},
    };
    return static_cast<std::uint64_t>(fixture_update_object_array(objects.data(), objects.size()));
}

/// Exercises an interior pointer alias and an optional null pointer.
/// @return Updated second element.
std::uint64_t exercise_alias() {
    std::array<int, 2> values{4, 9};
    return static_cast<std::uint64_t>(fixture_alias_update(values.data(), values.data() + 1, nullptr));
}

/// Exercises two same-identity call sites and one passthrough helper.
/// @return Sum of all three helper results.
std::uint64_t exercise_call_twice() {
    return static_cast<std::uint64_t>(fixture_call_twice(3));
}

/// Exercises caller writes, one callee effect, and a final target write.
/// @return Helper result plus one.
std::uint64_t exercise_before_after() {
    BeforeAfterState state{10, 0};
    return static_cast<std::uint64_t>(fixture_before_after(&state));
}

/// Exercises virtual method dispatch over a concrete receiver object.
/// @return Result from the virtual update wrapper.
std::uint64_t exercise_virtual() {
    int value = 5;
    FixtureCounterImpl counter{&value};
    return static_cast<std::uint64_t>(fixture_virtual_counter_update(&counter));
}

/// Exercises old-object mutation followed by pointer retargeting.
/// @return Value reached through the replacement object.
std::uint64_t exercise_retarget() {
    int old_value = 1;
    int new_value = 9;
    int* holder = &old_value;
    return static_cast<std::uint64_t>(fixture_retarget_and_return(&holder, &new_value));
}

/// Exercises one selected recursive call in the eight-argument function.
/// @return Recursive result for arguments one through seven and depth three.
std::uint64_t exercise_recursive() {
    return static_cast<std::uint64_t>(fixture_recursive8(3, 1, 2, 3, 4, 5, 6, 7));
}

/// Exercises a mixed floating-point call with exact representable inputs.
/// @return The double result represented as an integer tag for fixture selection.
std::uint64_t exercise_mix_fp() {
    return fixture_mix_fp(3, 1.5, 2.0F) == 6.5 ? 1U : 0U;
}

/// Exercises the imported Kernel32 function while keeping the smoke result independent of uptime.
/// @return Two only for the one sentinel value; otherwise one.
std::uint64_t exercise_external_tick() {
    const auto ticks = fixture_external_tick_count();
    return ticks == std::numeric_limits<std::uint32_t>::max() ? 2U : 1U;
}

/// Exercises the simple signed integer addition fixture.
/// @return Sum of seven and negative two.
std::uint64_t exercise_add() {
    return static_cast<std::uint64_t>(fixture_add_i32(7, -2));
}

/// Exercises the call-twice helper composition.
/// @return Sum of the double, passthrough, and second double results.
std::uint64_t exercise_call_sequence() {
    return exercise_call_twice();
}

/// Returns every fixture entry in deterministic name order for name-based selection.
/// @return Static fixture descriptors whose function entries remain valid for the process lifetime.
/// Supplies a stable set of compiled function names and entry addresses for the fixture executable.
/// @return Static descriptors used by name-based test setup and lifetime-safe function lookup.
[[nodiscard]] std::span<const FixtureFunction> fixture_functions() {
    static const std::array functions{
        FixtureFunction{"fixture_add_i32", reinterpret_cast<std::uintptr_t>(&fixture_add_i32), &exercise_add},
        FixtureFunction{"fixture_mix_fp", reinterpret_cast<std::uintptr_t>(&fixture_mix_fp), &exercise_mix_fp},
        FixtureFunction{"fixture_global_add", reinterpret_cast<std::uintptr_t>(&fixture_global_add), &exercise_global},
        FixtureFunction{"fixture_write_fields", reinterpret_cast<std::uintptr_t>(&fixture_write_fields),
                        &exercise_write_fields},
        FixtureFunction{"fixture_nested_before_call", reinterpret_cast<std::uintptr_t>(&fixture_nested_before_call),
                        &exercise_nested},
        FixtureFunction{"fixture_strlen", reinterpret_cast<std::uintptr_t>(&fixture_strlen), &exercise_strlen},
        FixtureFunction{"fixture_transform_u32", reinterpret_cast<std::uintptr_t>(&fixture_transform_u32),
                        &exercise_transform},
        FixtureFunction{"fixture_update_object_array", reinterpret_cast<std::uintptr_t>(&fixture_update_object_array),
                        &exercise_objects},
        FixtureFunction{"fixture_alias_update", reinterpret_cast<std::uintptr_t>(&fixture_alias_update), &exercise_alias},
        FixtureFunction{"fixture_call_twice", reinterpret_cast<std::uintptr_t>(&fixture_call_twice),
                        &exercise_call_sequence},
        FixtureFunction{"fixture_before_after", reinterpret_cast<std::uintptr_t>(&fixture_before_after),
                        &exercise_before_after},
        FixtureFunction{"fixture_virtual_counter_update", reinterpret_cast<std::uintptr_t>(&fixture_virtual_counter_update),
                        &exercise_virtual},
        FixtureFunction{"fixture_retarget_and_return", reinterpret_cast<std::uintptr_t>(&fixture_retarget_and_return),
                        &exercise_retarget},
        FixtureFunction{"fixture_recursive8", reinterpret_cast<std::uintptr_t>(&fixture_recursive8),
                        &exercise_recursive},
        FixtureFunction{"fixture_qsort", reinterpret_cast<std::uintptr_t>(&fixture_qsort), &fixture_qsort_exercise},
        FixtureFunction{"fixture_external_tick_count", reinterpret_cast<std::uintptr_t>(&fixture_external_tick_count),
                        &exercise_external_tick},
    };
    return functions;
}

/// Finds one compiled fixture by its exported source-level name.
/// @param name Exact name used by the request's stable symbol selector.
/// @return Descriptor for the matching entry, or null when the name is not in the compiled fixture set.
/// Finds one compiled fixture by its exported source-level name.
/// @param name Exact name used by the request's stable symbol selector.
/// @return Descriptor for the matching entry, or null when the name is not in the compiled fixture set.
[[nodiscard]] const FixtureFunction* find_fixture(std::string_view name) {
    const auto functions = fixture_functions();
    const auto found = std::ranges::find(functions, name, &FixtureFunction::name);
    return found == functions.end() ? nullptr : std::addressof(*found);
}

} // namespace recode::test_snapshot::fixtures
