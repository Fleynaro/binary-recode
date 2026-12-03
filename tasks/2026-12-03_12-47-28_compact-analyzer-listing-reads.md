# Compact Listing Reads for Analyzers

## Task Statement

Make a further substantive optimization to the analyzer and provider code. Carry over the instruction to leave builds, tests, benchmarks and analysis runs for later.

## Execution Timeline

- 2026-12-03 12:47:28 UTC. Traced the shared analyzer Listing read and the stored instruction format.
- 2026-12-03 12:50:01 UTC. Added the compact provider contract, SQLite implementation, shared analyzer caller, telemetry and module documentation.

## Implementation Details

The coverage and external-entry analyzers use the same ordered Listing stream and need only address, length, flow kind and fallthrough from the persisted baseline. The new reader returns those facts in batches of up to 512. SQLite seeks directly to the requested address space in the existing active-scope index and loads each active scope once. Canonical RAM instructions supply their facts via an allocation-free read of the existing snapshot prefix. Applied instruction edits supply the effective facts. A record without the canonical prefix uses the established full decoder. The analyzer merges locally decoded instructions using the existing overlay path. The full Listing reader continues to serve callers that need operands and other instruction details.

The historical Courier Shift scan enumerated 534,727 instructions in 22–29 seconds. This change can remove up to that many full snapshot materializations in that stage, including field map, byte vector and operand allocation. It still pays to decompress and deserialize one group at a time. At 10 million rows the compact stream uses one 512-row buffer (about 8 KiB) and the existing per-scope budget rather than keeping facts for the whole project. There is no new disk data or schema change. The provider span records full-decode count and the projection span records delivered rows and batches.

[Provider contract](../core/contracts/project_query.cppm) · [SQLite reader](../runtime/storage/sqlite_listing_query.cppm) · [Software-model projection](../runtime/projections/software_model_projection.cppm) · [AnalyzerContext](../services/analyzers/shared/src/analyzer_context.cppm) · [Module documentation](../runtime/project/analysis/README.md)

## Problems and Resolutions

The existing compact direct-edge extension omits ordinary instructions and does not carry fallthrough. The reader instead consumes the required fields from the existing typed snapshot, honors its escaped separators, and uses the established full decoder when the canonical fast path does not apply.

## Validation

No builds, tests, benchmarks, analysis runs, or post-edit checks were performed. Speed, output parity and resource use are unverified.

## Performance and Process Reflection

Elapsed time was approximately 3 minutes. Source inspection focused on the project-query contract, the wire codec and the analyzer consumer. Each source-read invocation took a few seconds. There were no builds, test runs, agents or worktree conflicts.

## Final Outcome

The shared analyzer stream now requests compact flow facts and avoids constructing full instructions on its canonical RAM path. The graph storage and publication formats are unchanged.
