# First-Run Tempo Trace Analysis

## Task Statement

Read-only analyze the saved first-run Tempo export supplied in the user request using inline Node and in-memory parsing only. Do not modify or copy the export. Select spans carrying the requested operation ID. Report the selected span count, earliest start/latest end, and the top 30 nontrivial spans by duration with name, trace/span/parent IDs, start/end/duration, service, status/result, and relevant recovery/replay/project-init attributes; redact IDs and path-valued data. Also summarize counts of span names containing `recover`, `replay`, `project`, `sqlite`, `listing`, `analysis`, and `event_store`. The analysis should distinguish the 7.94-second event-log scan from the remaining approximately 11-minute initialization. No implementation edits and no trace copy.

## Execution Timeline

- 2026-10-31 22:51:21 UTC: Began read-only export inspection; confirmed the repository `tasks/` directory exists.
- Parsed the export from its original path in eight inline Node invocations; identified the envelope and service-grouped span schema, selected operation spans, computed the duration ranking and category counts, and checked duration totals by span name.
- 2026-10-31 22:53:09 UTC: Completed calculations, reviewed git status, and finalized this report. The export was only read in memory; no trace copy was made.

## Implementation Details

- No implementation changes were made. The export was read directly by inline Node via `fs.readFileSync` and `JSON.parse`; parsed values remained in process memory. Span and parent IDs in the user-facing results are stable aliases (`T1`, `S####`, `P###`), and path-valued attributes were omitted.
- The operation filter selected 9,287 spans, all from service `recode-backend`. The earliest start was 2026-10-31 22:02:04.312 UTC and the latest end was 2026-10-31 22:11:42.666 UTC, an observed span window of 578.354 seconds (9m38.354s). This is about 81.646 seconds shorter than 11 minutes; the export's selected-span bounds do not substantiate a full 11-minute operation window.
- `event_store.recover` took 7,936.3467 ms (7.94 s), scanning 591,842,750 bytes in `full_event_log_scan` mode for 956,158 events. The time from recovery end to the latest selected-span end is 569.377 seconds (9m29.377s).
- The longest selected span was `storage.sqlite_projection.persist_batch` at 206,204.0744 ms (3m26.204s); its event reducer reported 205,770.6673 ms, and SQL statement duration totaled 179,547.7769 ms within that span. Across 26 such spans, summed span duration was 211,213.8573 ms; this sum is not wall-clock time.
- `storage.sqlite.listing_flow_projection` occurred 1,782 times, with maximum duration 599.738 ms and cumulative span duration 320,988.672 ms. The cumulative value, like other span sums, may include nesting/overlap and must not be added as exclusive wall time. The requested case-insensitive name substring counts were: recover 1, replay 0, project 1,866, sqlite 1,867, listing 3,567, analysis 0, and event_store 3.

## Problems and Resolutions

- The reported approximately 11-minute interval is longer than the operation's selected-span bounds in this export. Reported the measured 9m38.354s window and its 1m21.646s difference rather than inferring unrecorded time.

## Validation

- `Test-Path -LiteralPath 'tasks'` returned `True` before creating the required execution report.
- Ran eight `node -e` inline inspection/calculation commands. Each read and parsed the export in memory; results confirmed 9,287 selected spans, a 578.354-second selected-span window, 7,936.3467 ms recovery, and the requested name-substring counts. Commands ran within the shell's 120,000 ms timeout; exact individual runtimes were not emitted.
- Recomputed grouped duration sums for the longest span families and generated the redacted top-30 listing with nanosecond timestamps. No build or test suite applies to this read-only data analysis.
- `git status --short` showed pre-existing modified/staged project files and three earlier task reports; these were left untouched. This task added only its own report file.

## Performance and Process Reflection

- Total wall-clock duration: approximately 1m49s, estimated from task start and completion timestamps.
- Investigation/schema inspection and calculation used eight Node invocations; individual durations were not available from the command runner. No build/tests were run because no implementation code changed.
- One focused in-memory analysis was used instead of exporting or writing intermediate data. No retries, build waits, agents, or worktree conflicts occurred. Faster repetition would use one consolidated inline script once the export schema is known.

## Final Outcome

- Completed the requested read-only operation-span analysis and reported the top 30 nonzero-duration spans, category counts, recovery timing, and dominant SQLite/listing projection work. Export span bounds cover 9m38.354s, not the full approximate 11 minutes stated in the task context; roughly 1m21.646s is outside the selected-span interval or otherwise unrepresented in this export. No implementation edits or trace copies were made.
