# ASCII Analyzer Terminated String Datatype

## Task Statement

Add source-backed terminated string datatype support to `services/analyzers_new/ascii_strings/src/StringDataTypes.cppm` for the root-port `CreateStringCmd`. Inspect `GHIDRA_SOURCE_DIR` to determine the original terminated type name and behavior, including dynamic/bounded length semantics. Add any exact length API needed by `DataUtilities` or `Listing`, coordinate that API with root, and provide it for memory-block-bounded termination. Keep existing fixed-length string types unchanged; do not substitute a fixed datatype for a terminated string. Do not build concurrently; root owns builds. Report the method/API required for bounded dynamic length.

## Execution Timeline

- 2026-10-19 18:12:18 UTC: Began task and captured report timestamp; confirmed the target worktree retains existing analyzer-port edits and the root-owned `CreateStringCmd.cppm` is present.
- 2026-10-19 18:12-18:14 UTC: Confirmed original `TerminatedStringDataType.java` name/display identifier `TerminatedCString`, `NULL_TERMINATED_UNBOUNDED` layout, dynamic `getLength()==-1`, and `AbstractStringDataType.getLength(MemBuffer,int)` behavior through `StringDataInstance.getStringLength()`.
- 2026-10-19 18:14 UTC: Proposed the bounded `AbstractStringDataType` length API to root and documented the memory-block bound requirement for nonpositive `CreateStringCmd` lengths.
- 2026-10-19 18:14-18:16 UTC: Added the local terminated datatype, source-shaped MemBuffer length overload, native Memory/address overload with an internal containing-block clamp, and module/port documentation. Fixed string types retain their existing constructors and behavior.
- 2026-10-19 18:16-18:17 UTC: Reviewed the final source diff, checked local MemoryBlock/MemBuffer API signatures and whitespace, and sent root the exact call contract. No build was started.

## Implementation Details

Changes are limited to the ASCII strings directory and this report. The local [StringDataTypes module](../services/analyzers_new/ascii_strings/src/StringDataTypes.cppm) now contains fixed `string`, `unicode`, and `unicode32` types unchanged, plus `TerminatedStringDataType` named `TerminatedCString`. `AbstractStringDataType::getLength(mem::Memory&, AddressPtr, maxLength)` is the native bounded adapter for root-side `DataUtilities`: it clamps the requested length to the current memory block end, returns terminator-inclusive byte length, and returns `-1` when no terminator is found within that bound. The source-signature `getLength(mem::MemBuffer&, maxLength)` overload shares the same scan implementation using its supplied maximum.

## Problems and Resolutions

- The original unbounded Java string layout ignores the supplied maximum while probing, but the requested native API must not cross the containing block. The native overload clamps its caller limit against `MemoryBlock.getSize()` and reports `-1` when no terminator is found within the block, while the source-compatible default `getLength()` remains `-1`.
- `DataUtilities` is owned outside the ASCII directory. Root was given the exact native overload and call requirement; integration of nonpositive CreateStringCmd lengths through this method remains root-owned.
- One documentation patch initially failed because a long report sentence had changed since it was read. The update was split into smaller patches and applied successfully; no source change was lost.
- Root owns the build; no build will be run in this task.

## Validation

Build/test execution is deferred to root. No analyzer unit test was added, as requested.

- Read the original `TerminatedStringDataType.java`, `AbstractStringDataType.java`, `StringDataInstance.java`, and `CreateStringCmd.cppm`; verified source `TerminatedCString`, unbounded null layout, `getLength()==-1`, terminator-inclusive byte length, and `-1` when no terminator can be determined.
- Inspected current `MemoryBlock.cppm` (`getSize`, `contains`), `Memory.cppm` (`getBlock`, `getByte`, `isBigEndian`), and `MemBuffer.cppm` (`getByte`, `isBigEndian`) signatures. They match the new local length overloads.
- `git diff --check -- services/analyzers_new/ascii_strings tasks/2026-10-19_18-12-18_ascii-terminated-string-type.md` ran twice, including after the documentation changes; it reported no whitespace errors (only Git LF/CRLF normalization warnings).
- Grep confirmed the `TerminatedStringDataType`/`TerminatedCString` declarations and both length overloads; trailing-whitespace grep returned no matches.
- Builds/tests: 0 builds and 0 tests run, per root-owned build instruction.

## Performance and Process Reflection

Task wall-clock duration (18:12:18-18:17:54 UTC): approximately 5 minutes 36 seconds. Estimated time split: Java/native API investigation 1m45s; implementation 2m35s; docs/report/static validation 55s; coordination/tool wait 21s. Estimates use milestone timestamps, not per-tool instrumentation. Each whitespace check completed in under one second. No test/build duration applies because none was run. One documentation patch retry cost only a few seconds; there was no repeated expensive validation, parallel worktree conflict, or duplicated implementation. Root was sent the method signature and DataUtilities call flow before finalization. A similar task would be faster with a shared dynamic DataType length contract already exposed to the structural utility; implementation remains local because the assigned scope excludes shared model/command folders.

## Final Outcome

Implemented the original `TerminatedStringDataType` identity (`TerminatedCString`) and block-bounded dynamic byte-length methods without changing fixed type behavior; documented the port and notified root of the `DataUtilities` call contract. Remaining integration is root-owned: call the new overload for nonpositive command length, reject an unresolved terminator, and pass the positive extent to Listing. No build was run.
