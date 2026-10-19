# Analyzer Commands

This directory contains the source-backed command layer used by the new analyzer ports. Commands apply mutations through `Program`, `Listing`, `FunctionManager`, and `ReferenceManager`; they do not use the legacy analyzer implementation.

## Contents

- [`AddReferenceCmd.cppm`](AddReferenceCmd.cppm) adds a typed memory reference through the Program reference manager. Ghidra has no class with this exact command name in the inspected source tree; this is the smallest command adapter around its `ReferenceManager.addMemoryReference` contract.
- [`AddLabelCmd.cppm`](AddLabelCmd.cppm) creates a source label, resolves local function/symbol namespace, and exposes the mutable command API used by `AddressTable`.
- The [shared task exception vocabulary](../src/README.md) preserves invalid-input and duplicate-name categories consumed by label and namespace mutations with one C++ type identity.
- [CreateStringCmd](CreateStringCmd.cppm) selects fixed/terminated ASCII or Unicode types and preserves checked insertion failures. [CompoundBackgroundCommand](CompoundBackgroundCommand.cppm) forwards monitors to background children in source insertion order and propagates the first failure status.
- [`ClearFlowAndRepairCmd.cppm`](ClearFlowAndRepairCmd.cppm) clears an unprotected flow-reachable range, removes stale error bookmarks, and re-disassembles surviving incoming-flow/external-entry seeds for call-fixup repair.
- [`CreateDataCmd.cppm`](CreateDataCmd.cppm) delegates to the shared [`DataUtilities.cppm`](../disassembly/DataUtilities.cppm) implementation and preserves clear-mode command options.
- [`DisassembleCommand.cppm`](DisassembleCommand.cppm) is the scheduler-facing background command for a bounded or flow-following disassembly pass.
- [`CreateFunctionCmd.cppm`](CreateFunctionCmd.cppm) computes non-call control-flow bodies, creates functions, and repairs existing bodies.
- [`CreateThunkFunctionCmd.cppm`](CreateThunkFunctionCmd.cppm) recognizes a simple direct thunk and creates or updates function thunk relationships.
- [`OverlappingFunctionException.cppm`](OverlappingFunctionException.cppm) preserves the typed function-body overlap failure.
- [`CMakeLists.txt`](CMakeLists.txt) registers these modules in `analyzers_new_shared`.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the source mapping, transferred behavior, deviations, and risks.

Original Java references, relative to `GHIDRA_SOURCE_DIR`, include `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java`, `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/DisassembleCommand.java`, `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java`, `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java`, `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java`, and `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateDataCmd.java`.

The parent module directory is [`../`](../README.md). Sibling analyzer features import these modules from `shared/commands`; they rely on the contracts in [`../model/`](../model/README.md), [`../semantics/`](../semantics/README.md), and [`../disassembly/`](../disassembly/README.md). Root integration owns adding this directory to the analyzer-new CMake graph. Existing focused analyzer tests live under [`../../tests/`](../../tests/README.md); this command directory currently has no standalone test target.

## Dependencies and Build

The modules use C++23 standard library modules and the analyzer-new shared model/command contracts. CMake registration is provided locally and must be included by `shared/CMakeLists.txt` before consumers can import these module names. No third-party dependency or generated source is required.
