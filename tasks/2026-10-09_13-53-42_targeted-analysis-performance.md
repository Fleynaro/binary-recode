# Targeted Analysis Performance Improvements

## Task Statement

Reduce the current approximately 41-second backend analysis time with small, targeted, effective changes. Avoid large architectural changes. Ensure all tests pass.

## Execution Timeline

- 2026-10-09 13:53:42 UTC — Started the task and created this report.
- 2026-10-09 13:57 UTC (approx.) — Reviewed the prior Tempo profile: the legacy analysis span took 41.183 seconds and Embedded Media took about 10.028 seconds.
- 2026-10-09 13:58 UTC (approx.) — Traced the Embedded Media cost to repeated full-suffix memory copies and parser calls at every byte. Changed the analyzer to copy each initialized region once and prefilter candidate headers.
- 2026-10-09 13:59:00–14:00:12 UTC (approx.) — Ran the focused module build/test; it passed.
- 2026-10-09 (approx. 14:01–14:06 UTC) — Ran the complete RelWithDebInfo backend build and CTest suite; all 59 tests passed.
- 2026-10-09 14:10:16 UTC — Started the newly built real extension in ready mode. Its first full analysis trace completed in 30.381 seconds.
- 2026-10-09 14:12:31 UTC — Ran a diagnostic explicit repeat of `analysis/start` on the already analyzed project. This took 66.2 seconds and emitted a much larger replay/publication batch, so it is not the comparable first-analysis measurement.
- 2026-10-09 14:16 UTC (approx.) — Confirmed the new startup trace, embedded-media duration, zero analysis errors, logging configuration source, final diff, and live backend.

## Implementation Details

Changed [embedded_media.cppm](../services/analyzers/embedded_media/src/embedded_media.cppm). The old loop called `read_memory(address, remaining_region_size)` for every byte offset. That method returns an owned vector, so scanning a region repeatedly copied overlapping suffixes and ran all format parsers even when no media header was present.

The analyzer now reads each initialized region once, takes suffix spans into that copy, and invokes the listing lookup and validators only when [has_media_signature](../services/analyzers/embedded_media/src/embedded_media.cppm) recognizes a required prefix for GIF, PNG, JPEG/JFIF, WAVE, MIDI, AU, or AIFF. Existing parsers still perform full validation and calculate container lengths. Candidate spans remain bounded to the end of their memory region. Analyzer scheduling, shared listing behavior, and architecture were not changed.

## Problems and Resolutions

The focused build reconfigured CMake and rebuilt many dependencies rather than only the changed target; vcpkg briefly waited on its filesystem lock. The module compiled successfully.

The full build printed CMake module-BMI location disagreement messages for two analyzer modules, but Ninja continued, linked all targets, and exited successfully. CTest then passed all registered tests.

A preliminary Tempo query used an invalid attribute scope and returned no matches; a corrected TraceQL query found the spans. An initial Loki line filter for the word `dotenv` returned no log lines because that value was stored in structured metadata; querying the configuration record exposed the metadata and confirmed the source.

The explicit `analysis/start` diagnostic reprocessed a project that already contained analysis results. Its trace showed 14,376 command drafts, 12,735 duplicate events, and about 4.7 seconds of publication work. This explains why that second run took 66.2 seconds and why it must not be compared with the first analysis. The first ready-mode startup trace is the matching post-change measurement.

The first attempt to update this report hit PowerShell quoting/encoding issues. The report was rewritten; no source changes were affected.

## Validation

- `.uild.bat embedded_media --test` — passed once: 1/1 CTest test, 0.54 seconds of test time, approximately 72 seconds total including configuration and build.
- `.uild.bat all --test` — passed once: 59/59 tests, 146.59 seconds of CTest time, approximately 4 minutes 31 seconds total including the broad rebuild.
- `pnpm run dev:extension:real:ready` — passed once and launched the real backend using the updated build. Ready-mode project status was `ready`.
- Startup logging telemetry reported `dotenv` for both global severity and component overrides, with TRACE enabled.
- Tempo trace `61016f8b1ad3e21c5c034eb4d2a02f1d` — first ready-mode analysis: 30.381 seconds for `analysis.legacy_profile`, 382 analyzers, zero errors. The outer trace lasted 31.748 seconds.
- The previous comparable trace `906d984669f1848d237ab5935c7cc045` measured 41.183 seconds for the legacy analysis span, also with 382 analyzers and zero errors. Embedded Media changed from about 10.028 seconds to 3.4 milliseconds in the new trace.
- `git diff --check` and `git diff --cached --check` — passed. Git printed only its existing LF-to-CRLF notice for the modified module.

## Performance and Process Reflection

Total wall time was approximately 24 minutes, from 13:53:42 UTC to final review at about 14:17 UTC. Approximate effort: seven minutes inspecting traces and source, three minutes editing/reviewing the focused change, 5 minutes 43 seconds in focused/full build and test commands, about 35 seconds building and launching the extension, about 32 seconds for the comparable initial analysis, and about 66 seconds for the explicit repeat-analysis diagnostic. The remaining time went to trace/log verification, report maintenance, and command-runner handoffs.

Each build/test command ran once. The embedded-media CTest ran once in the focused check and once as part of the 59-test full suite. The full suite was run because the user explicitly required all tests to pass. The command runner returned long builds in 30-second sessions, so the build/test command needed bounded session continuations; no separate retries were made. No agents, extra worktrees, or merge conflicts were involved. For a similar task, inspect the matching startup trace before issuing an explicit repeat analysis; this avoids spending about a minute on a non-comparable reanalysis. A preconfigured, incremental CMake graph would also avoid the broad rebuild seen during the focused test.

## Final Outcome

The targeted optimization is complete. The first-analysis span fell from 41.183 seconds to 30.381 seconds, a 10.802-second (26.2%) reduction. Embedded Media fell from about 10.028 seconds to 3.4 milliseconds. The complete backend suite passed 59/59.

The largest remaining individual analyzer spans in the new startup trace were Create Address Tables (~2.42 seconds), Decompiler Switch Analysis (~1.87 seconds per invocation), Decompiler Parameter ID (~1.85 seconds), and Disassemble Entry Points (~1.46 seconds). No further analyzer was changed because the remaining cost is distributed across separate stages and the requested small, effective fix has already removed the dominant 10-second hotspot. The real ready-mode backend remains running for inspection.

