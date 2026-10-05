// File purpose: This MSVC x64 process is the real debugger/TTD integration fixture. It owns deterministic threads,
// exported observation points, and the scalar mock callee that the optimized snapshot caller enters directly.
//
// The fixture intentionally uses normal CRT synchronization and a PDB.  The
// debugger tests inspect real process state rather than a synthetic trace.
// Snapshot extraction adds separately optimized scalar functions so ABI and mock-call TTD boundaries are reproducible.

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <mutex>
#include <string_view>
#include <thread>
#include <vector>
#include <windows.h>

/// Mirrors the optimized snapshot target's one-pointer object layout across the two fixture translation units.
/// The debuggee owns the pointed-to scalar so TTD records a nested object relationship rather than an inline field.
struct SnapshotNestedState {
    /// Pointer consumed by the isolated nested-memory fixture target.
    unsigned int* value;
};

/// Holds the scalar field reached at a stable positive displacement by the integer-address target.
struct SnapshotIntegerAddressState {
    /// Padding whose byte count is the fixed p-code displacement from the integer argument.
    std::byte prefix[0x18]{};
    /// Entry and final values observed by the isolated memory snapshot.
    std::uint32_t value{};
};

// Used by debugger integration tests to verify reading and writing process memory.
extern "C" __declspec(dllexport) volatile std::uint64_t g_debug_value = 0x1122334455667788ULL;

// Set to one by the pause test so the process remains runnable after its worker
// barrier instead of exiting before an external break request is delivered.
extern "C" __declspec(dllexport) volatile std::uint32_t g_debugger_hold{1U};

// Set to one by the exception test to select the controlled non-continuable fault.
extern "C" __declspec(dllexport) volatile std::uint32_t g_debugger_trigger_exception{};

// Used to keep worker threads alive at a deterministic synchronization point.
std::mutex g_worker_mutex;
std::condition_variable g_worker_condition;
std::atomic<unsigned> g_ready_workers{};
std::atomic<bool> g_release_workers{};

/// Kernel event used to order the writer's start after the target enters its opaque helper.
HANDLE g_snapshot_concurrent_requested_event{};
/// Kernel event used to keep the target inside its helper until the writer's global store is recorded.
HANDLE g_snapshot_concurrent_written_event{};

// Keeps the scalar snapshot fixture call observable without changing debugger-test state.
volatile std::uint32_t g_snapshot_sink{};
/// Keeps the integer-address mutation visible after its normalized snapshot boundary.
volatile std::uint32_t g_snapshot_opaque_pointer_sink{};
/// Keeps the indirect callback result visible in the recorded TTD run.
volatile std::uint32_t g_snapshot_callback_sink{};
/// Keeps the optimized indirect tail-jump callback result visible in the recorded TTD run.
volatile std::uint32_t g_snapshot_callback_tail_jump_sink{};
// Keeps the recursive target's result visible in the real TTD fixture.
volatile std::uint32_t g_snapshot_recursive_sink{};
/// Retains the finite mutual-recursion result so both directions remain visible in the recorded instruction stream.
volatile std::uint64_t g_ttd_mutual_recursion_sink{};
// Keeps the XMM-register snapshot result observable in the real TTD fixture.
volatile double g_snapshot_float_sink{};
// Keeps the dynamically indexed array result observable in the real TTD fixture.
volatile std::uint32_t g_snapshot_indexed_sink{};
// Keeps the repeated external-call result observable in the recorded fixture.
volatile std::uint32_t g_snapshot_mock_sink{};
// Keeps the scalar pointer target's post-call return observable in the recorded fixture.
volatile std::uint32_t g_snapshot_pointer_sink{};
// Keeps the write-before-read pointer target's return observable in the recorded fixture.
volatile std::uint32_t g_snapshot_write_first_sink{};
// Holds the stable module-global value read and updated by the snapshot global target.
extern "C" __declspec(dllexport) unsigned int g_snapshot_global_value = 100U;
// Holds only the sum written by the opaque-argument snapshot_add integration target.
extern "C" __declspec(dllexport) unsigned int g_snapshot_add_output = 0U;
// Keeps the direct-global target return observable in the recorded fixture.
volatile std::uint32_t g_snapshot_global_sink{};
// Keeps the caller-observed mock-effect target result observable in the recorded fixture.
volatile std::uint32_t g_snapshot_effect_sink{};
// Keeps the nested-pointer target result observable in the recorded fixture.
volatile std::uint32_t g_snapshot_nested_sink{};
// Keeps the normalized pointer-return target result observable without persisting a pointer in snapshot data.
volatile std::uintptr_t g_snapshot_pointer_return_sink{};
/// Keeps the rejected cross-thread-mutation fixture result observable in the recorded trace.
volatile std::uint32_t g_snapshot_concurrent_sink{};

/// Links the optimized target whose first ABI value is opaque, whose sum is written to a module global, and whose
/// recovered signature has no explicit register-storage annotations.
/// @param opaque Eight-byte first value passed in RCX; its bits are recorded but not consumed.
/// @param left First sum input passed in RDX.
/// @param right Second sum input passed in R8.
/// @return The sum of the two arithmetic inputs, captured from EAX after a module-global output store.
extern "C" unsigned int snapshot_add(unsigned long long opaque, unsigned int left, unsigned int right) noexcept;
/// Links the target that uses an eight-byte integer as a fixed-offset memory address.
extern "C" void snapshot_offset_subtract(unsigned long long address_bits, unsigned int decrement) noexcept;
/// Links the scalar callback body reached through an indirect function-pointer call.
extern "C" unsigned int snapshot_callback_mask(unsigned int value) noexcept;
/// Links an optimized wrapper that tail-jumps indirectly to the scalar callback body.
extern "C" unsigned int snapshot_callback_tail_jump(unsigned int value) noexcept;
/// Links the exported target whose direct terminal JMP is modeled as an isolated same-image mock.
extern "C" void snapshot_direct_tail_jump(unsigned int* value) noexcept;
/// Links the recursive scalar target from the separately compiled snapshot fixture.
extern "C" unsigned int snapshot_recursive_sum(unsigned int value) noexcept;
/// Links the XMM-register fixture used to validate binary64 argument and return capture.
extern "C" double snapshot_add_float(double left, double right) noexcept;
/// Links the separately optimized indexed target used to validate argument-derived array offsets.
extern "C" unsigned int snapshot_indexed_increment(unsigned int* values, unsigned int index) noexcept;
// Links a two-call wrapper to the separately optimized scalar helper fixture.
extern "C" unsigned int snapshot_calls_external(unsigned int value) noexcept;
// Links the separately optimized one-scalar pointer target used to validate memory provenance.
extern "C" unsigned int snapshot_increment(unsigned int* value) noexcept;
/// Links the separately optimized nested-pointer target used to validate object-edge fixups.
extern "C" unsigned int snapshot_nested_increment(SnapshotNestedState* state, unsigned int* alias) noexcept;
/// Links the separately optimized target that returns an input pointer unchanged.
extern "C" unsigned int* snapshot_return_argument_pointer(unsigned int* value) noexcept;
// Links the separately optimized output-only pointer target used to prove stores do not become inputs.
extern "C" unsigned int snapshot_store_then_read(unsigned int* value) noexcept;
// Links the separately optimized direct-global target used to validate module-relative roots.
extern "C" unsigned int snapshot_global_increment() noexcept;
// Links a target that observes a scalar mutation made by its direct external callee.
extern "C" unsigned int snapshot_observe_external_effect(unsigned int* value) noexcept;
/// Links the fixture target that reads a global after a helper releases a concurrent writer.
extern "C" unsigned int snapshot_observe_concurrent_global() noexcept;

/// Releases the fixture writer and waits for its global mutation while the owning snapshot invocation is active.
/// @return No value; the helper exists only as an opaque call boundary for the concurrent mutation fixture.
extern "C" __declspec(dllexport) __declspec(noinline) void snapshot_concurrent_wait() noexcept {
    SetEvent(g_snapshot_concurrent_requested_event);
    WaitForSingleObject(g_snapshot_concurrent_written_event, INFINITE);
}

/// Provides the externally visible scalar callee whose dynamic boundary is recorded as a test mock.
/// @param value Input captured from the Windows x64 RCX register at call entry.
/// @return Twice the value plus three, captured from the EAX/RAX return register.
extern "C" __declspec(dllexport) __declspec(noinline) unsigned int
snapshot_external_scale(unsigned int value) noexcept {
    return value * 2U + 3U;
}

/// Mutates only the scalar pointee that the tested caller reads after this modeled call boundary.
/// @param value Pointer to caller-owned unsigned storage whose new value becomes immediately observable.
/// @return No value; the bounded pointed-to write is the behavior captured by the caller snapshot.
extern "C" __declspec(dllexport) __declspec(noinline) void snapshot_external_mutate(unsigned int* value) noexcept {
    *value = 75U;
}

// The debugger tests set a data breakpoint on this heap-backed storage.
std::unique_ptr<std::uint64_t> g_heap_value;

// This worker intentionally performs nested calls so stack-frame inspection and
// thread switching can be tested while several contexts are simultaneously live.
extern "C" __declspec(dllexport) __declspec(noinline) std::uint64_t worker_leaf(unsigned id) {
    g_debug_value ^= static_cast<std::uint64_t>(id + 1U);
    return g_debug_value;
}

// Adds a loop and a local variable so stepping and stack unwinding have useful frames.
extern "C" __declspec(dllexport) __declspec(noinline) std::uint64_t worker_nested(unsigned id) {
    std::uint64_t local = id;
    for (unsigned index = 0; index != 3U; ++index)
        local += worker_leaf(id + index);
    return local;
}

// Keeps each worker distinguishable while waiting on an explicit release signal.
extern "C" __declspec(dllexport) __declspec(noinline) void worker_thread(unsigned id) {
    const auto value = worker_nested(id);
    if (g_heap_value)
        *g_heap_value += value;
    g_ready_workers.fetch_add(1U, std::memory_order_release);
    g_worker_condition.notify_all();
    std::unique_lock<std::mutex> lock(g_worker_mutex);
    g_worker_condition.wait(lock, [] { return g_release_workers.load(std::memory_order_acquire); });
    // The post-wait write is a deterministic watchpoint target after resume.
    if (g_heap_value)
        *g_heap_value ^= static_cast<std::uint64_t>(id + 0x100U);
}

// Provides a stable multi-level call site for step-into and step-over tests.
extern "C" __declspec(dllexport) __declspec(noinline) std::uint64_t compute_value(std::uint64_t value) {
    const auto intermediate = worker_nested(static_cast<unsigned>(value & 3U));
    g_debug_value += intermediate + value;
    return g_debug_value;
}

/// Declares the beta member so alpha can call it directly and retain a real recursive CALL boundary.
/// @param depth Remaining transitions through the mutually recursive pair.
/// @return The value computed by beta for this recursion depth.
extern "C" __declspec(dllexport) __declspec(noinline) std::uint64_t ttd_mutual_beta(std::uint64_t depth);

/// Declares the alpha entry point used by the fixture and by symbol-based replay tests.
/// @param depth Number of finite mutual-recursion transitions before the result is returned.
/// @return Deterministic arithmetic result retained in the fixture sink.
extern "C" __declspec(dllexport) __declspec(noinline) std::uint64_t ttd_mutual_alpha(std::uint64_t depth);

/// Calls beta on every non-base path so repeated executions revisit this same dynamic callsite.
/// @param depth Remaining alpha-to-beta transitions before the result is returned.
/// @return Two at the base case, otherwise beta's result plus one.
extern "C" __declspec(dllexport) __declspec(noinline) std::uint64_t ttd_mutual_alpha(std::uint64_t depth) {
    // This base case terminates the alternating calls when alpha receives the last transition.
    if (depth == 0U)
        return 2U;
    return ttd_mutual_beta(depth - 1U) + 1U;
}

/// Calls alpha from beta so a Step Over started in alpha encounters identical call and return addresses recursively.
/// @param depth Remaining beta-to-alpha transitions before the result is returned.
/// @return Three at the base case, otherwise alpha's result plus two.
extern "C" __declspec(dllexport) __declspec(noinline) std::uint64_t ttd_mutual_beta(std::uint64_t depth) {
    // A distinct beta base case keeps the result sensitive to the recursion path and guarantees termination.
    if (depth == 0U)
        return 3U;
    return ttd_mutual_alpha(depth - 1U) + 2U;
}

/// Drives deterministic heap, global, loop, and finite mutual-recursion paths recorded by the debugger fixture.
/// @return No value; externally observed results are retained in exported fixture globals.
extern "C" __declspec(dllexport) __declspec(noinline) void debugger_test_entry() {
    std::uint64_t local = 7U;
    for (unsigned index = 0; index != 4U; ++index)
        local += compute_value(index);
    // The short depth revisits alpha's callsite without extending ordinary debugger tests indefinitely.
    g_ttd_mutual_recursion_sink = ttd_mutual_alpha(5U);
    if (g_heap_value)
        *g_heap_value = local;
}

// Raises a controlled first-chance exception. Tests call this only after they
// have installed an exception expectation, so normal fixture startup is stable.
extern "C" __declspec(dllexport) __declspec(noinline) void trigger_controlled_exception() {
    RaiseException(0xE0424242U, EXCEPTION_NONCONTINUABLE, 0, nullptr);
}

// Forces one deterministic post-loader stop so tests can resolve PDB symbols
// without depending on incidental thread callback timing.
extern "C" __declspec(dllexport) __declspec(noinline) void debugger_ready_break() {
    DebugBreak();
}

/// Provides the deterministic debugger and snapshot integration process entry point.
/// @param argc Number of command-line arguments supplied by the process launcher.
/// @param argv Null-terminated command-line argument vector; `--auto-exit` releases fixture workers and exits normally.
/// @return Windows success or the controlled process status selected by fixture startup.
/// @sideeffect Starts fixture worker threads, records debugger state, and emits the TTD snapshot scenarios.
extern "C" __declspec(dllexport) int debugger_main_entry(int argc, char** argv) {
    bool auto_exit = false;
    // The normal debugger fixture remains paused for live tests; recorder runs
    // may opt into a finite execution after exercising the same worker graph.
    if (argc > 1 && std::string_view(argv[1]) == "--auto-exit") {
        auto_exit = true;
        g_debugger_hold = 0U;
        g_release_workers.store(true, std::memory_order_release);
    }
    g_heap_value = std::make_unique<std::uint64_t>(0xAABBCCDDEEFF0011ULL);
    std::vector<std::thread> workers;
    workers.reserve(3);
    for (unsigned id = 0; id != 3U; ++id)
        workers.emplace_back(worker_thread, id);

    {
        std::unique_lock<std::mutex> lock(g_worker_mutex);
        g_worker_condition.wait(lock, [] { return g_ready_workers.load(std::memory_order_acquire) == 3U; });
    }

    // This marker makes manual launches understandable and is not used as a
    // timing primitive by the tests.
    std::cout << "DEBUGGER_READY" << std::endl;
    if (!auto_exit)
        debugger_ready_break();
    debugger_test_entry();
    // Exercises a deterministic leaf function with an unused eight-byte first argument and a two-value sum.
    g_snapshot_sink = snapshot_add(0xA1B2C3D4E5F60708ULL, 6U, 9U);
    SnapshotIntegerAddressState integer_address_state{{}, 51U};
    snapshot_offset_subtract(reinterpret_cast<std::uintptr_t>(&integer_address_state), 8U);
    g_snapshot_opaque_pointer_sink = integer_address_state.value;
    using SnapshotMaskCallback = unsigned int (*)(unsigned int) noexcept;
    // Volatile storage preserves an indirect call so this fixture exercises callback-entry capture explicitly.
    SnapshotMaskCallback volatile mask_callback = &snapshot_callback_mask;
    g_snapshot_callback_sink = mask_callback(0x12345678U);
    // The optimized wrapper replaces its own return boundary with an indirect jump to the same callback target.
    g_snapshot_callback_tail_jump_sink = snapshot_callback_tail_jump(0x2468ACE0U);
    std::uint32_t snapshot_direct_tail_value = 5U;
    snapshot_direct_tail_jump(&snapshot_direct_tail_value);
    g_snapshot_sink = snapshot_direct_tail_value;
    g_snapshot_recursive_sink = snapshot_recursive_sum(3U);
    g_snapshot_float_sink = snapshot_add_float(2.0, 1.0);
    unsigned int snapshot_indexed_values[4]{6U, 9U, 12U, 15U};
    g_snapshot_indexed_sink = snapshot_indexed_increment(snapshot_indexed_values, 2U);
    g_snapshot_mock_sink = snapshot_calls_external(8U);
    // The target receives a stack-backed ABI pointer; snapshots must retain only its argument-relative value.
    std::uint32_t snapshot_pointer_value = 41U;
    g_snapshot_pointer_sink = snapshot_increment(&snapshot_pointer_value);
    std::uint32_t snapshot_nested_value = 93U;
    SnapshotNestedState snapshot_nested_state{&snapshot_nested_value};
    g_snapshot_nested_sink = snapshot_nested_increment(&snapshot_nested_state, &snapshot_nested_value);
    g_snapshot_pointer_return_sink =
        reinterpret_cast<std::uintptr_t>(snapshot_return_argument_pointer(&snapshot_nested_value));
    // Keep a separate recorded invocation for null normalization; the target returns the pointer without dereferencing
    // it.
    g_snapshot_pointer_return_sink = reinterpret_cast<std::uintptr_t>(snapshot_return_argument_pointer(nullptr));
    std::uint32_t snapshot_write_first_value = 5U;
    g_snapshot_write_first_sink = snapshot_store_then_read(&snapshot_write_first_value);
    g_snapshot_global_sink = snapshot_global_increment();
    // The helper call holds this invocation open while the writer changes the exact module-global root it observes.
    g_snapshot_concurrent_requested_event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_snapshot_concurrent_written_event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    // Fail the fixture immediately if either event is unavailable so the writer and target cannot deadlock.
    if (g_snapshot_concurrent_requested_event == nullptr || g_snapshot_concurrent_written_event == nullptr) {
        if (g_snapshot_concurrent_requested_event != nullptr)
            CloseHandle(g_snapshot_concurrent_requested_event);
        if (g_snapshot_concurrent_written_event != nullptr)
            CloseHandle(g_snapshot_concurrent_written_event);
        ExitProcess(ERROR_NOT_ENOUGH_MEMORY);
    }
    std::thread snapshot_writer([] {
        WaitForSingleObject(g_snapshot_concurrent_requested_event, INFINITE);
        InterlockedExchange(reinterpret_cast<volatile LONG*>(&g_snapshot_global_value), 321L);
        SetEvent(g_snapshot_concurrent_written_event);
    });
    g_snapshot_concurrent_sink = snapshot_observe_concurrent_global();
    snapshot_writer.join();
    CloseHandle(g_snapshot_concurrent_requested_event);
    CloseHandle(g_snapshot_concurrent_written_event);
    g_snapshot_concurrent_requested_event = nullptr;
    g_snapshot_concurrent_written_event = nullptr;
    std::uint32_t snapshot_effect_value = 12U;
    g_snapshot_effect_sink = snapshot_observe_external_effect(&snapshot_effect_value);
    if (g_debugger_trigger_exception == 1U)
        trigger_controlled_exception();

    while (g_debugger_hold != 0U)
        Sleep(1);
    g_release_workers.store(true, std::memory_order_release);
    g_worker_condition.notify_all();
    for (auto& worker : workers)
        worker.join();
    return static_cast<int>(g_debug_value & 0x7fU);
}

/// Keeps the native process entry point separate from the exported analysis identity.
int main(int argc, char** argv) {
    return debugger_main_entry(argc, argv);
}
