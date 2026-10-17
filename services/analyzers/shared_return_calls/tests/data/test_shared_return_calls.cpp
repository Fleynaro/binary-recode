// MSVC x64 integration fixture for Ghidra's "Shared Return Calls" analyzer.
//
// Exact Java implementation:
//   Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java
//   Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnJumpAnalyzer.java
//   Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
//
// Intended behavior and artifacts:
// * With optimization enabled, shared_return_wrapper and shared_return_gap_source
//   are expected to compile into unconditional tail jumps. The harness seeds the
//   known destination and the next boundary because the Java command only analyzes
//   selected function entries and existing-target references.
// * The gap source is constrained to its local body before analysis. That preserves
//   the preceding one-range body which Java's checkAboveFunction() can add back to
//   the selected boundary's scan interval, allowing its unseeded remote target to
//   be discovered by the contiguous pass.
// * The assembly companion adds a second unseeded gap target with both conditional
//   and unconditional incoming branches. Java filters the conditional source by
//   default while keeping the separate unconditional contiguous candidate eligible.
// * SharedReturnJumpAnalyzer applies CALL_RETURN to the known target, while the
//   base command can create the unseeded gap target and apply the same override.
//   The generated report captures real function and flow changes instead of
//   assuming compiler-selected addresses or instruction encodings.

extern "C" volatile unsigned int shared_return_sink = 0U;

// This no-inline function is the destination whose return is shared.
extern "C" __declspec(dllexport) __declspec(noinline) int shared_return_target(int value) {
    shared_return_sink += static_cast<unsigned int>(value);
    return value + 9;
}

// The optimizer may legally represent this forwarding return as a tail jump.
extern "C" __declspec(noinline) int shared_return_wrapper(int value) {
    return shared_return_target(value);
}

extern "C" __declspec(noinline) int shared_return_gap_target(int value);
extern "C" int shared_return_gap_terminal_target();

// The exported source is seeded before the boundary, and its volatile write keeps the tail jump inside its body.
#pragma code_seg(push, ".text$SharedReturnA")
extern "C" __declspec(dllexport) __declspec(noinline) int shared_return_gap_source(int value) {
    shared_return_sink += static_cast<unsigned int>(value);
    return shared_return_gap_target(value);
}

// This source provides a second candidate whose terminal target has no predecessor instruction in its memory block.
extern "C" __declspec(dllexport) __declspec(noinline) int shared_return_gap_terminal_source(int value) {
    shared_return_sink += static_cast<unsigned int>(value);
    return shared_return_gap_terminal_target();
}
#pragma code_seg(pop)

// The exported boundary is seeded as the next function so its Java scan interval includes the preceding source body.
#pragma code_seg(push, ".text$SharedReturnB")
extern "C" __declspec(dllexport) __declspec(noinline) int shared_return_gap_boundary(int value) {
    shared_return_sink += static_cast<unsigned int>(value ^ 3);
    return value ^ 3;
}
#pragma code_seg(pop)

// The target is deliberately not exported or seeded; it should appear only if Shared Return discovers the jump.
#pragma code_seg(push, "gaptext$B")
extern "C" __declspec(noinline) int shared_return_gap_target(int value) {
    shared_return_sink += static_cast<unsigned int>(value);
    return value + 17;
}
#pragma code_seg(pop)

// Keep the wrapper reachable from the PE entry point and prevent dead stripping.
extern "C" __declspec(noinline) void shared_return_calls_entry() {
    shared_return_sink = static_cast<unsigned int>(shared_return_wrapper(4) +
                                                   shared_return_gap_source(shared_return_gap_boundary(2)));
}
