# Ghidra Undefined Function Overlap Investigation

## Task Statement

Determine from the available Ghidra source whether a recognized `UndefinedFunction` may overlap ordinary functions, including shared body ranges, and explain what that implies for ReCode's undefined-function analyzer. Give a reasoned recommendation for ReCode's overlap policy.

## Execution Timeline

- 2026-12-03 22:53 UTC: Located the configured Ghidra source tree and the `UndefinedFunction` implementation.
- 2026-12-03 22:55 UTC: Inspected `UndefinedFunction`, `SimpleBlockModel`, `MultEntSubModel`, `OverlapCodeSubModel`, and `IsolatedEntrySubModel`; distinguished transient recognition from persisted FunctionManager membership.

## Implementation Details

- Investigation only. The key implementation is [`UndefinedFunction.java`](C:/Users/Fleynaro/Desktop/GTA-5-Android/ghidra/Ghidra/Features/Base/src/main/java/ghidra/util/UndefinedFunction.java).
- `UndefinedFunction` is a transient Java `Function` implementation. Its constructor stores `new AddressSet(entry)` as its body (lines 46-54); the result is not inserted into a FunctionManager by these APIs.
- `findFunctionUsingSimpleBlockModel` walks incoming block references, skipping call and indirect flows, to find an entry block. It uses Listing and block/reference models and does not check whether candidate instructions are owned by an ordinary Function.
- `findFunctionUsingIsolatedBlockModel` asks `IsolatedEntrySubModel` for a flow-derived block and returns its first start address. `IsolatedEntrySubModel` builds reachable blocks from instruction flows and explicitly describes itself as allowing a subroutine to span other subroutine entry points. `OverlapCodeSubModel` likewise traverses jump/fall-through flow without enforcing FunctionManager body ownership.
- As a result, Ghidra recognition has no persisted-body overlap rule to consult. The transient recognized entry can be derived from an address inside code also represented by an ordinary Function. That does not mean Ghidra creates two overlapping persisted FunctionManager records: the undefined object is a temporary view, and its own `getBody()` is just the entry address.
- ReCode has persisted, indexed function body ranges. Recommendation: preserve a strict no-overlap invariant between persisted undefined and ordinary functions. The analyzer should not claim instructions already owned by an ordinary function merely to imitate Ghidra's transient “find a possible function for this address” facility. It may allow shared tails between undefined functions where the block graph establishes them, while ensuring every instruction has at least one valid owner and preventing nested/duplicate false entries. Keep recognition/provenance separate from durable ownership if ReCode later needs Ghidra-like navigation for arbitrary addresses.

## Problems and Resolutions

- The phrase “overlap” conflates a transient Ghidra address-based recognition view with persisted function-body ownership. Resolved by inspecting the constructor, `findFunction*` methods, and both block-model implementations separately.
- `SimpleBlockModel` returns at most one basic block containing an address, but that is not a global function-body ownership check; the containing function is never queried by `UndefinedFunction`'s search methods.

## Validation

- Read-only source inspection using `GHIDRA_SOURCE_DIR`:
  - `rg -n "findFunctionUsing(Simple|Isolated)BlockModel|class UndefinedFunction" "$env:GHIDRA_SOURCE_DIR" -g "*.java"`
  - Inspected relevant ranges in `UndefinedFunction.java`, `SimpleBlockModel.java`, `MultEntSubModel.java`, `OverlapCodeSubModel.java`, and `IsolatedEntrySubModel.java`.
- No code changed; no build or test run was needed.

## Performance and Process Reflection

- Investigation-only; about 2 minutes elapsed from first source search to conclusion. Source search and targeted reads completed in under 3 seconds combined. No builds, tests, waits, retries, or parallel-agent/worktree conflicts.
- Narrowed the initial broad search after it returned unrelated decompiler/UI references. Similar investigations are faster when starting from `UndefinedFunction.findFunction` and following only its block-model calls.

## Final Outcome

- Ghidra's search can derive a transient undefined-function entry from code also belonging to an ordinary function because it does not enforce FunctionManager body ownership. Ghidra does not persist that transient `UndefinedFunction` as another overlapping managed function; its body is entry-only.
- ReCode should keep persisted ordinary-function bodies authoritative and prevent persisted undefined functions from overlapping them. Shared ranges among undefined functions are a separate case and may be represented when supported by CFG evidence.
