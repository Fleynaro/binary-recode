// CRT-free x64 fixture for the interaction between Ghidra Reference and ASCII Strings.
// The entry point takes the address of a padded literal so Reference can claim its raw NUL-terminated extent before
// the whole-memory ASCII scan decides whether the two trailing zero bytes belong to the aligned string data.

extern "C" volatile const char* reference_ascii_alignment_sink = nullptr;

extern "C" __declspec(dllexport) __declspec(align(4)) const char reference_ascii_alignment_text[48] =
    "The quick brown fox jumps over the lazy dog.";

extern "C" __declspec(dllexport) __declspec(noinline) void reference_ascii_alignment_entry() {
    reference_ascii_alignment_sink = reference_ascii_alignment_text;
}
