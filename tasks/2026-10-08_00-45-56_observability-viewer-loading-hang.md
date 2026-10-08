# Observability Viewer Search Hangs at Loading

## Task Statement

Investigate and fix the report that the new Observability Viewer stays indefinitely on “Loading Tempo and Loki...” after opening the panel and using the provided Grafana token. The user attached a screenshot showing the Observability panel, query bar, collapsed Filters section, “Execution flow” with zero visible rows, and a centered spinner labeled “Loading Tempo and Loki...”. Diagnose the host/Webview query lifecycle, make the failure state bounded and recoverable, validate the fix, and preserve the implementation in the existing paired Observability Viewer worktree.

## Execution Timeline

- 2026-10-08 00:45:56 UTC — Began follow-up diagnosis; recorded the screenshot state and opened source inspection.
- Confirmed the supplied key was accepted by the local Grafana API and Tempo/Loki requests returned HTTP 200. A one-hour global search completed in 2,258 ms and yielded 64 trace summaries and 2,031 combined logs, which isolated the invalid Webview payload.
- Traced the stuck state through `runSearch`, the extension-host response bridge, `readSearchResponse`, and the message listener. The host merged two individually capped Loki passes without enforcing the combined 2,000-record bridge limit; the Webview rejected the oversized result and returned before clearing `loading`.
- CUA reported no browser or native app surfaces, so no live VS Code panel was available for a visual reload check.
- Capped the merged host result to its newest 2,000 rows, added a visible warning, and made malformed correlated Webview responses settle with a safe actionable error.
- Added extension-client and Webview regression cases, updated viewer limit documentation, and completed focused tests, builds, and a typecheck.

## Implementation Details

The extension-host search now applies the Webview's 2,000-log bound after merging the broad Loki query and the trace-linked Loki query. When the limit is reached, it keeps the newest records and returns a warning. See [`observabilityClient.ts`](../../re-vscode/extension/src/observabilityClient.ts).

The Webview now converts a malformed or over-limit response with a valid request ID into a sanitized error response. The existing response handler clears the spinner, marks the search complete, and displays that error. Messages without a safe request identity remain ignored. See [`ObservabilityViewer.tsx`](../../re-vscode/webview/src/components/ObservabilityViewer.tsx).

Regression coverage verifies the combined Loki cap and that an oversized response exits loading. The extension README and [observability design](../docs/OBSERVABILITY.md) document that the 2,000-row cap applies after both query passes are combined.

## Problems and Resolutions

The Grafana credential was accepted and the datasources returned successfully, so authentication was not the cause. The exact defect was a 2,031-row successful host response rejected by the Webview's 2,000-row validator. The host now caps it before serialization.

The captured live search also reported zero normalized span records and 67 warnings. This did not cause the indefinite spinner and was not resolved in this change; after reloading the fixed viewer, Tempo span hydration may warrant a separate investigation if spans remain absent. The VS Code UI could not be inspected in this environment.

## Validation

Validation commands were run from `C:\RE\wt\observability-viewer\re-vscode`:

- `pnpm --filter recode-vscode exec tsx --test tests/observabilityNormalizer.test.ts tests/observabilityQuery.test.ts tests/observabilityClient.test.ts` — run twice; both runs passed 13 tests with 0 failures, in 930 ms and 873 ms respectively.
- `pnpm --filter @recode/webview exec vitest run tests/observabilityViewer.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — run twice; both runs passed 3 tests with 0 failures. The initial run took 14.16 s including Vitest environment setup; the final rerun took 1.62 s.
- `pnpm build:contracts` — run once; passed in 1.4 s.
- `pnpm build:webview` — run once; passed; Vite reported a 1.04 s production build. It emitted the existing advisory that the main minified chunk exceeds 500 kB.
- `pnpm build:extension` — run twice; both TypeScript builds passed. The final run after the last source edit took 2.7 s.
- `pnpm --filter @recode/webview typecheck` — run once; passed.
- `git diff --check` — run once in each worktree; both passed with no whitespace errors. Git printed only its LF-to-CRLF working-copy notices for the edited backend Markdown files.
- Manual read-only client probe against local Grafana — the provided token was accepted and the Tempo/Loki queries returned HTTP 200. The ad hoc command text was not retained; no credential value or raw telemetry payload was written to the report.

No full-project build, integration suite, formatter, or linter was run; focused package checks covered the changed TypeScript runtime paths. No validation command failed.

## Performance and Process Reflection

- Total task duration was approximately 8 minutes from the report start at 00:45:56 UTC to final review (estimated; source inspection and edits were interleaved). Investigation took roughly 3 minutes, implementation and documentation roughly 2 minutes, and build/test/typecheck commands about 30 seconds of wall time; most remaining elapsed time was source review and report maintenance.
- Focused validation was chosen because only two TypeScript packages and their tests changed. The first Webview test run spent 14.16 seconds in worker/environment startup for 266 ms of test execution; rerunning the same file used a warm environment and took 1.62 seconds. No other long command was repeated.
- No time was lost to failed commands, dependency setup, worktree conflicts, rebases, blocked files, or parallel-agent coordination. The paired worktree was already initialized. No agents were spawned.
- A future run can save time by recording command timings from the beginning and opening the target VS Code window before attempting visual verification; the CUA inventory in this run had no available surfaces.

## Final Outcome

The supplied token works. The extension-host result now stays within the Webview limit, and malformed correlated responses end in a recoverable error instead of an infinite spinner. Focused regression tests, builds, and the Webview typecheck passed. The newest 2,000 matching logs are retained when the two Loki passes exceed the bridge limit. Tempo span hydration and visual confirmation in a live VS Code window remain follow-up items if the user still sees missing spans after reloading.

