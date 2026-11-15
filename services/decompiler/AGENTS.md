# Decompiler Bug Triage and Fix Ownership

## Start at the Input Boundary

- When a decompilation result is wrong, incomplete, or unexpectedly formatted, first investigate the layers that prepare and pass input to the decompiler service. This includes provider construction, memory and readonly-range selection, architecture and language configuration, function boundaries, calling-convention metadata, symbols, data types, and request serialization.
- Trace the actual request and the values visible to the service before changing decompiler internals. Compare those inputs with the binary, analysis state, or other trusted source of truth. In many cases the decompiler is receiving incomplete, stale, or incorrectly translated input, and the correct fix belongs in the caller, provider, adapter, or request-building layer.
- Prefer a fix at that upper boundary when the service input does not faithfully represent the analyzed program. Add regression coverage at the boundary where the bad input was constructed or transmitted, and add service-level coverage when needed to protect the request contract.

## Treat the Decompiler Core as a Faithful Ghidra Port

- The decompiler core is a close, behavior-oriented port of Ghidra's decompiler and is expected to work correctly for valid inputs. Use that as the starting assumption during triage; do not begin by changing core algorithms just because the final C or p-code output looks wrong.
- Before changing core behavior, establish that the service received complete and correct inputs and identify evidence that the defect is inside the decompiler itself. When relevant, compare the implementation and behavior with the corresponding Ghidra source and add a focused regression test for the core behavior.
- Do not use core changes to compensate for missing or malformed provider data. Such workarounds can conceal the upstream defect and create behavior that diverges from Ghidra.

## Explicit Requests to Fix the Core

- If the user explicitly identifies the defect as being inside the decompiler core, or explicitly asks for an internal decompiler fix, work on the core directly rather than requiring the usual upper-layer-first triage. Still verify the reported behavior, keep the change scoped to the identified core issue, and add focused regression coverage.

