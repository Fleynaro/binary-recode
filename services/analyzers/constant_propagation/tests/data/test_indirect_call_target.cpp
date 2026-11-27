// Defines an exported function pointer in a separate object to preserve the PE relocation and indirect call path.

// Gives the fixture a stable mapped code target that Ghidra can discover from the caller's CALLIND.
extern "C" __declspec(dllexport) __declspec(noinline) int indirect_call_target() {
    return 7;
}

// Stores the target as an initialized PE pointer cell consumed by the caller object.
extern "C" __declspec(dllexport) int (*volatile indirect_call_slot)() = indirect_call_target;
