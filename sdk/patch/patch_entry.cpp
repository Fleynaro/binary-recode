import recode.patch;
import std;

/// Exposes the sole stable C ABI initializer invoked by the backend after LoadLibraryW returns.
extern "C" __declspec(dllexport) std::int32_t ReCodePatchInitialize() noexcept {
    return static_cast<std::int32_t>(recode::patch::initialize_registered_hooks());
}
