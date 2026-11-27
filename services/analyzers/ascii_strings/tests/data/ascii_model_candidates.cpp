// This fixture comment documents the standalone PE's boundary and role.
// It keeps GTA5 differential spellings in their own initialized read-only section so the model test can distinguish
// StringModel decisions from preceding instructions, references, or Listing data.

extern "C" volatile const char* ascii_model_candidate_sink = nullptr;

// These exported bytes reproduce the exact visible strings that native found without a matching GTA5 oracle row.
extern "C" __declspec(dllexport) const char ascii_unknown_upper[] = "Unknown";
extern "C" __declspec(dllexport) const char ascii_unknown_repeat[] = "Unknown";
extern "C" __declspec(dllexport) const char ascii_balance[] = "balance";
extern "C" __declspec(dllexport) const char ascii_unknown_lower[] = "unknown";
extern "C" __declspec(dllexport) const char ascii_repeated_d[] = "TDDDDDDDDDDDDDDEP";
extern "C" __declspec(dllexport) const char ascii_repeated_f[] = "8fffffffffffffffffffffffS";
// The custom n-gram test proves the analyzer honors a positive punctuation-only score without an alpha filter.
static const char ascii_punctuation_probe[] = "!!!!!";
// This aligned 20-byte object reproduces the Ghidra-only GTA5 candidate and supplies its three zero pad bytes.
extern "C" __declspec(dllexport) __declspec(align(4)) const char ascii_gta5_33s_question[20] =
    "33s?33s?33s?33s?";

// The entry point retains every candidate in the image without adding code references to their first bytes.
extern "C" __declspec(dllexport) void ascii_model_candidates_entry() {
    ascii_model_candidate_sink = ascii_unknown_upper;
    ascii_model_candidate_sink = ascii_unknown_repeat;
    ascii_model_candidate_sink = ascii_balance;
    ascii_model_candidate_sink = ascii_unknown_lower;
    ascii_model_candidate_sink = ascii_repeated_d;
    ascii_model_candidate_sink = ascii_repeated_f;
    ascii_model_candidate_sink = ascii_punctuation_probe;
    ascii_model_candidate_sink = ascii_gta5_33s_question;
}
