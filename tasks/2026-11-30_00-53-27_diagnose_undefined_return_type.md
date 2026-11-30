# Diagnose Undefined Function Return Type

## Task Statement

Investigate why the undefined function at `0x140002090` is emitted with an `undefined8` return type in ReCode while Ghidra decompiles the same body as returning `char*` to the string `Entity`. Trace whether the type comes from the function snapshot/prototype, the decompiler's inferred type model, or source generation. Inspect the original Ghidra decompiler behavior and compare it with ReCode. Determine the root cause and explain whether a default signature is being assigned or the decompiler is expected to infer the return type.

The user attached two screenshots. ReCode's generated `FUN_140002090.cpp` declares `undefined8 FUN_140002090(void)` and returns address `0x14000C328`; the listing shows that address as the typed string `Entity`. Ghidra's decompiler screenshot shows the equivalent function returning `char *` and the string literal `"Entity"`.

## Execution Timeline

- 2026-11-30 00:53:27 UTC: Started source-level diagnosis of function prototype inference and decompiler return typing.
- 2026-11-30: Inspected the saved `test_analyzers_integration_no_pdb` projection and generated files. Confirmed that the undefined function has no committed signature and its durable function artifact has no inferred prototype.
- 2026-11-30: Traced the return-value path through the project data-object/reference projection, decompiler symbol provider, ReCode's `ActionConstantPtr` and type-recovery passes, and upstream Ghidra's corresponding decompiler actions. Identified that the selected string is present as a data object and reference target but is not made available to the decompiler as a symbol/type entry.

## Implementation Details

The return type is not being hard-coded to `void`. The saved function row for `FUN_140002090` has `undefined=1`, and its `function_current_prototypes` row has an empty `signature_id`. Its durable `function_artifacts.inferred_prototype_json` is also empty. The generated source uses `::undefined8`, matching the native decompiler's width-only result for the 64-bit value returned in RAX, rather than a committed function prototype.

The body is an address-producing LEA followed by RET. Its saved DFG is a `COPY` from constant `0x14000c328` into the return register and then a `RETURN`; there is no LOAD from the string bytes. The project projection has a selected GZF data object at that exact address with value/display `Entity`, `string_value=1`, and a reference from the function to that address. However, the object has type ID `ghidra.type.112`, whose projected descriptor is only an `unknown` type named `string`, and there is no named `symbols` row at the string address.

The decompiler currently gets global data types through `SymbolProvider` entries. In [`decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm), `project_data_symbol_descriptions` iterates project `Symbol` rows and attaches a matching `DataObject` only when one begins at the symbol address. `symbols_for_data_accesses` also selects symbols and exact/covering data objects, but passes those objects back through that symbol-driven conversion. A selected string `DataObject` without a corresponding symbol therefore never becomes a native symbol-map entry. The native [`ActionConstantPtr::isPointer`](../services/decompiler/src/interface_actions.cppm) can only turn an address constant into the mapped string pointer type when the provider's scope contains the target data symbol. That missing map entry explains both the untyped integer-address expression and the absence of an inferred pointer return.

Upstream Ghidra performs the matching inference in `GHIDRA_SOURCE_DIR/Ghidra/Features/Decompiler/src/decompile/cpp/coreaction.cc` (`ActionConstantPtr::isPointer` looks up the resolved constant in the global symbol scope and recognizes character-array targets), then `ActionInferTypes::propagateAcrossReturns` propagates the specialized return value type across return ops. Prototype output storage is derived from data flow by `FuncProto::deriveOutputMap` in `GHIDRA_SOURCE_DIR/Ghidra/Features/Decompiler/src/decompile/cpp/fspec.hh`. ReCode has corresponding native action logic and return propagation, but the string target is absent from its symbol scope, so those stages have no `char*` evidence to propagate.

The appropriate correction is at the provider boundary: expose selected, typed/string `DataObject` targets that are directly referenced by the function as native data symbols (with a character-array/string type and exact extent), even when the project has no separately named symbol row. Then the existing constant-pointer/type-recovery path can infer `char*` and carry it to the return prototype; this should not be patched by assigning a blanket default signature to undefined functions. This task was diagnostic, so no implementation code was changed.

## Problems and Resolutions

No source or project data was modified. Read-only SQLite queries against the user's saved project confirmed:

- `functions`: `FUN_140002090` spans `0x140002090`–`0x140002097`, is marked undefined, and is owned by `undefined_function_coverage`.
- `function_current_prototypes`: the row exists but has an empty `signature_id`.
- `function_artifacts`: `inferred_prototype_json` is empty; the DFG shows the address constant flowing to the return register.
- `data_objects`: the selected object at `0x14000C328` contains `Entity`, is marked as string data, and has an outgoing reference from the function; the referenced type descriptor is `unknown`.
- Generated `.cpp` and `.h`: both declare `::undefined8 FUN_140002090(void)`, and the implementation returns the numeric address.
- No tests or builds were run because this task was to trace and explain the behavior; no implementation change was requested explicitly.

## Validation

Investigation ran from 00:53:27 to 00:59:47 UTC (6 minutes 20 seconds). Approximately 5 minutes were spent tracing source and inspecting the project's SQLite rows; report editing took approximately 1 minute. Eight focused PowerShell/Python source-inspection and SQLite query invocations were used; each completed in under approximately 10 seconds. No builds or tests were run because no implementation change was requested. Work was sequential, with no agent or worktree conflicts. A focused decompiler/provider regression should accompany a later correction; it should cover a selected string data object with no named symbol, an address-constant return, and the inferred pointer prototype.

## Performance and Process Reflection

Root cause identified: the undefined function does not receive a default `void` signature. It currently has no committed or recovered prototype, so native output remains width-only (`undefined8`). Although the string `Entity` and a direct reference to it exist in the project, ReCode does not expose this symbol-less selected string data object to the native decompiler's global symbol/type map. Ghidra does expose the corresponding defined String data unit through its symbol scope, allowing `ActionConstantPtr` and return type propagation to produce `char*`.

No implementation was changed in this investigation. Follow-up implementation should add the selected referenced typed data object to the provider's bounded symbol map and validate pointer inference through the existing decompiler path, rather than assigning a blanket return type to undefined functions.

## Final Outcome

Pending.
