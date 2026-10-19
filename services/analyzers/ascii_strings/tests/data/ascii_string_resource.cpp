// This fixture provides a CRT-free PE entry point while the resource compiler owns the candidate payload bytes.

// The entry point exists only to produce a valid executable image for Ghidra and the native PE loader.
extern "C" __declspec(dllexport) void ascii_resource_entry() {}
