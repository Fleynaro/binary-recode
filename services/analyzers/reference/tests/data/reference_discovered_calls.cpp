// Module purpose: This entry-point fixture exposes an otherwise unreachable x64 call site only through an address
// operand. It lets the Reference and Subroutine References tests observe whether late disassembly triggers call-target
// discovery, without relying on GTA5-sized input or compiler-generated prologues at the hidden call site.

extern "C" void reference_discovered_call_source() noexcept;

extern "C" volatile unsigned long long reference_discovered_call_address_sink = 0U;

/// Supplies one ordinary direct call so both engines identify the loader entry as a function.
/// @return No value; the volatile write prevents the linker from discarding this reachable helper.
/// @pre The entry-point routine calls this function before storing the hidden code address.
/// @post The helper is an ordinary call target and does not reference either hidden MASM routine.
extern "C" __declspec(noinline) void reference_discovered_call_anchor() noexcept {
    reference_discovered_call_address_sink ^= 1U;
}

/// Keeps the address of an unreferenced call-site routine in reachable entry-point code.
/// @return No value; the target address is stored to a volatile slot so the linker preserves its relocation.
/// @pre The linker resolves `reference_discovered_call_source` from the companion MASM object.
/// @post Initial entry-point traversal can identify this function through its direct anchor call but cannot follow the
/// address to the hidden call site as control flow, so Reference must opt into decoding that location.
extern "C" __declspec(noinline) void reference_discovered_call_entry() noexcept {
    reference_discovered_call_anchor();
    reference_discovered_call_address_sink =
        reinterpret_cast<unsigned long long>(&reference_discovered_call_source);
}
