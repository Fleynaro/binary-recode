// MSVC x64 fixture for references from code decoded by Create Address Tables at its late analysis priority.

extern "C" volatile unsigned long long cta_late_reference_sink = 0ULL;

#pragma section(".rdata$lateptr", read)

extern "C" __declspec(dllexport) volatile const char cta_late_reference_text[] = "late-cta-reference";

extern "C" __declspec(dllexport) __declspec(noinline) void cta_late_reference_target() {
    cta_late_reference_sink = static_cast<unsigned char>(cta_late_reference_text[0]);
}

extern "C" __declspec(dllexport) __declspec(noinline) void cta_late_reference_second_target() {
    cta_late_reference_sink += 1ULL;
}

using CtaLateReferenceTarget = void (*)();

// Keep two relocatable code addresses contiguous so CTA takes its all-code disassembly path.
extern "C" __declspec(dllexport) __declspec(allocate(".rdata$lateptr")) const CtaLateReferenceTarget
    cta_late_reference_table[] = {cta_late_reference_target, cta_late_reference_second_target};

extern "C" __declspec(allocate(".rdata$lateptr")) const unsigned char cta_late_reference_table_sentinel[] = {
    0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};

extern "C" __declspec(dllexport) __declspec(noinline) void cta_late_reference_entry() {
    cta_late_reference_table[cta_late_reference_sink & 1ULL]();
}
