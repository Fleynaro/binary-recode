// Minimal x64 PE fixture for OperandReferenceAnalyzer's relocation-guided pointer creation.
// The only incoming code reference targets a global pointer cell; the target remains undisassembled unless the
// selected Reference analysis recognizes the cell as a pointer.

extern "C" volatile unsigned long long reference_pointer_sink = 0ULL;

// This target is intentionally valid code but is not called by the entry point.
extern "C" __declspec(noinline) void reference_pointer_target() {
    reference_pointer_sink = reference_pointer_sink + 0x31ULL;
}

// The pointer initializer requires a PE base relocation so Ghidra's default relocation guide can accept this cell.
extern "C" __declspec(dllexport) void* volatile reference_pointer_cell =
    reinterpret_cast<void*>(&reference_pointer_target);

// The image entry reads the pointer cell through a real volatile load, producing a reference to the cell itself.
extern "C" __declspec(dllexport) __declspec(noinline) void reference_pointer_entry() {
    const auto selected = reference_pointer_cell;
    reference_pointer_sink = selected == nullptr ? 0ULL : reference_pointer_sink + 1ULL;
}
