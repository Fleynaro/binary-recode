// Module purpose: Provides a tiny PE with stable, non-inlined caller and callee bodies for runtime DFG tests.
// This binary is analyzed as input data; the integration test never executes it.

using FixtureWord = unsigned long long;

extern "C" __declspec(dllexport) volatile FixtureWord dfg_rpc_fixture_sink = 0ULL;

/// Computes a nontrivial result so the callee has observable argument and return value flow.
extern "C" __declspec(dllexport) __declspec(noinline) FixtureWord dfg_rpc_fixture_callee(FixtureWord value) {
    const auto rotated = (value << 7U) | (value >> 57U);
    dfg_rpc_fixture_sink = dfg_rpc_fixture_sink ^ (rotated + 0x13579bdfULL);
    return rotated + 9ULL;
}

/// Applies a caller-side transform and forwards its result through a real direct call boundary.
extern "C" __declspec(dllexport) __declspec(noinline) FixtureWord dfg_rpc_fixture_caller(FixtureWord value) {
    const auto adjusted = value + 0x101ULL;
    return dfg_rpc_fixture_callee(adjusted);
}

/// Provides one stable CALLIND target whose body remains visible in the fixture's DFG generation.
extern "C" __declspec(dllexport) __declspec(noinline) FixtureWord
dfg_rpc_fixture_indirect_callee(FixtureWord value) {
    const auto adjusted = value ^ 0x2468ace0ULL;
    dfg_rpc_fixture_sink = dfg_rpc_fixture_sink + adjusted;
    return adjusted + 3ULL;
}

using FixtureCallback = FixtureWord (*)(FixtureWord);

struct FixtureDispatchTable final {
    FixtureWord reserved;
    FixtureCallback target;
};

static const FixtureDispatchTable dfg_rpc_fixture_dispatch_table{
    0ULL, &dfg_rpc_fixture_indirect_callee};

/// Loads a relocation-backed callback from a read-only table, then calls it through a real CALLIND boundary.
extern "C" __declspec(dllexport) __declspec(noinline) FixtureWord
dfg_rpc_fixture_indirect_caller(FixtureWord value) {
    return dfg_rpc_fixture_dispatch_table.target(value);
}

/// Keeps both exported function bodies reachable in the linked test image.
int main() {
    return static_cast<int>(dfg_rpc_fixture_caller(7ULL) +
                            dfg_rpc_fixture_indirect_caller(11ULL));
}
