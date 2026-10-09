# Sleigh Service

The Sleigh service owns the compiled-SLA runtime under [`src`](src) and adapts it into the canonical decoder contract. Decoder-facing values are defined in [`../../core/domain/decoded_instruction.cppm`](../../core/domain/decoded_instruction.cppm); this service does not own parallel `Instruction`, `Varnode`, or `PcodeOp` DTOs.

- [`sleigh_service.cppm`](sleigh_service.cppm) implements `IPCodeDecoder` with `core::DecodedInstruction`; promotion to identity-bearing `core::Instruction` is centralized in [`../../core/domain/instruction.cppm`](../../core/domain/instruction.cppm).
- [`sleigh_runtime.cppm`](sleigh_runtime.cppm) re-exports aliases for `core::DecodedInstruction`, `core::StorageLocation`, `core::PcodeOp`, `core::PcodeOpcode`, and `core::ProcessorContext`; native parser state uses the isolated `sleigh_runtime::ghidra` namespace inside [`src`](src) and remains behind [`sleigh_runtime_adapter.cppm`](sleigh_runtime_adapter.cppm). This prevents legacy Ghidra type names from colliding with the native decompiler's independent `ghidra::*` implementation when both static libraries are linked into one executable.
- The promotion boundary is `core::DecodedInstruction` to `core::Instruction`; tests assert the aliases and preserve p-code metadata in [`tests/sleigh_runtime_tests.cppm`](tests/sleigh_runtime_tests.cppm).
- One project-scoped native decoder is protected by a mutex in the MVP, matching the concurrency decision in [`../../docs/ARCHITECTURE.md`](../../docs/ARCHITECTURE.md).
- Single decode is synchronous; batch decode is queued on [`../../runtime/workers`](../../runtime/workers/README.md).
- `configuration_fingerprint()` uses the digest attached to the loaded runtime's exact compiled SLA bytes, then adds a versioned service-adapter identity. The runtime cache is keyed by normalized path and exact content digest, so same-size replacements with restored timestamps cannot reuse stale decoder rules.
- Each queued batch snapshots its operation/trace context explicitly and records aggregate request, decoded-instruction, queue-delay, and cancellation outcomes rather than spans per instruction.
