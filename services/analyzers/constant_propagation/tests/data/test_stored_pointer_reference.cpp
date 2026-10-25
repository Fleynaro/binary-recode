// Small MSVC x64 fixture for Ghidra's Constant Propagation stored-pointer behavior.
//
// Original Ghidra behavior studied:
// * Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
// * Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationContextEvaluator.java
// * Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java
//
// The exported routine loads a relocated pointer from initialized memory and stores that value to another global.
// Constant propagation must read the immutable RAM varnode and emit the reference implied by the stored pointer.

extern "C" __declspec(dllexport) const char stored_reference_text[] = "StoredReferenceTarget";
extern "C" __declspec(dllexport) const char* volatile stored_reference_source = stored_reference_text;
extern "C" __declspec(dllexport) const char* volatile stored_reference_sink = nullptr;
extern "C" __declspec(dllexport) const char16_t stored_unicode_reference_text[] = u"ja-JP";
extern "C" __declspec(dllexport) const char16_t* volatile stored_unicode_reference_source =
    stored_unicode_reference_text;
extern "C" __declspec(dllexport) const char16_t stored_unicode_branch_text_ja[] = u"ja-JP";
extern "C" __declspec(dllexport) const char16_t stored_unicode_branch_text_zh_cn[] = u"zh-CN";
extern "C" __declspec(dllexport) const char16_t stored_unicode_branch_text_ko[] = u"ko-KR";
extern "C" __declspec(dllexport) const char16_t stored_unicode_branch_text_zh_tw[] = u"zh-TW";
extern "C" __declspec(dllexport) const char16_t* volatile stored_unicode_branch_source_ja =
    stored_unicode_branch_text_ja;
extern "C" __declspec(dllexport) const char16_t* volatile stored_unicode_branch_source_zh_cn =
    stored_unicode_branch_text_zh_cn;
extern "C" __declspec(dllexport) const char16_t* volatile stored_unicode_branch_source_ko =
    stored_unicode_branch_text_ko;
extern "C" __declspec(dllexport) const char16_t* volatile stored_unicode_branch_source_zh_tw =
    stored_unicode_branch_text_zh_tw;

// The target and slot are defined in a separate object so the compiler must preserve the image-memory load.
extern "C" {
extern __declspec(dllexport) int (*volatile indirect_call_slot)();
}

// Reads a pointer from one global cell and stores it into another global cell so both p-code cases stay observable.
extern "C" __declspec(dllexport) __declspec(noinline) const char* store_pointer_from_global() {
    const char* value = stored_reference_source;
    stored_reference_sink = value;
    return stored_reference_sink;
}

// Stores the same known pointer without returning it, isolating SymbolicPropogator's STORE-side reference hook.
extern "C" __declspec(dllexport) __declspec(noinline) void store_pointer_without_return() {
    stored_reference_sink = stored_reference_source;
}

// Keeps the pointer value concrete while the caller-owned destination remains unknown to propagation.
extern "C" __declspec(dllexport) __declspec(noinline) void store_pointer_through_argument(const char** destination) {
    *destination = stored_reference_source;
}

// Keeps a short UTF-16 target live through a propagated pointer store so Reference's Unicode probe can be tested.
extern "C" __declspec(dllexport) __declspec(noinline) void store_unicode_pointer_through_argument(
    const char16_t** destination) {
    *destination = stored_unicode_reference_source;
}

// Joins four feasible pointer-selection paths before one unknown-destination STORE, matching Ghidra's path-local
// stored-reference callback behavior at a shared basic-block successor.
extern "C" __declspec(dllexport) __declspec(noinline) void store_selected_unicode_pointer_through_argument(
    const char16_t** destination, unsigned int selector) {
    const char16_t* value = nullptr;
    switch (selector & 3U) {
        case 0U: value = stored_unicode_branch_source_ja; break;
        case 1U: value = stored_unicode_branch_source_zh_cn; break;
        case 2U: value = stored_unicode_branch_source_ko; break;
        default: value = stored_unicode_branch_source_zh_tw; break;
    }
    *destination = value;
}

// Loads a function pointer from initialized image memory and calls the propagated target indirectly.
extern "C" __declspec(dllexport) __declspec(noinline) int call_through_global_function_pointer() {
    return indirect_call_slot() + 1;
}

// Keeps the focused routine live in the CRT-free executable entry point.
extern "C" __declspec(noinline) void fixture_entry() {
    store_pointer_without_return();
    stored_reference_sink = store_pointer_from_global();
    call_through_global_function_pointer();
}
