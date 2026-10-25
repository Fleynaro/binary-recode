# Task Throughput Visibility and Worker Scaling

## Task Statement

Add visible processing throughput, measured as tasks per second, to the frontend Task Queue component and the VS Code status bar. The Task Queue component must show a simple, attractive time-series chart with a smooth continuous-looking waveform and no individual point markers. Hovering the status-bar queue item must show throughput details in its tooltip. Inspect existing frontend chart dependencies and use a suitable existing library; otherwise choose and justify one.

Inspect recent real-ready runtime evidence in Grafana to identify whether the primary throughput limit is decompilation, SQLite requests, queue scheduling, task hydration, file publication, or other overhead. Assess and test whether increasing the decompilation worker limit from four to eight improves throughput. Preserve the existing RelWithDebInfo build configuration.

## Execution Timeline

- 2026-10-22 18:39:29 UTC: Started investigation in the main backend and frontend checkouts. The frontend had no chart library dependency; the backend decompilation lane was capped at four workers.
- 18:40-18:47 UTC: Read queue status contracts, UI polling, project worker-pool configuration, runtime traces, and the relevant build/test entry points. A four-worker trace showed all workers saturated, while SQLite status spans were sub-millisecond.
- 18:47-19:01 UTC: Continued from the durable task report, examined a live ready-mode queue, compared worker CPU and memory use, and inspected task history. The four-worker window processed 226 terminal tasks in 127.616 seconds, about 1.77 tasks/s.
- 19:01-19:04 UTC: Added shared bounded throughput math, extension-host sampling and hover text, and the Task Queue display and chart. Added Recharts 3.10.1 and React-Is 19.3.0. The first static chart import exposed an ESM/CommonJS boundary in the extension host; a small CommonJS-compatible extension helper now mirrors the shared calculation while sharing its sample type.
- 19:04-19:06 UTC: Made the Recharts component lazy-loaded so other webviews do not download its code. The first focused webview run failed because the test assumed the lazy component was synchronously rendered; changed the test to assert the chart region while the production build verifies the lazy bundle.
- 19:06-19:08 UTC: Raised the backend decompilation cap to eight while preserving the half-of-shared-pool policy and added a focused capacity test. The focused project build and test passed in RelWithDebInfo.
- 19:08-19:09 UTC: Ran the required real-ready frontend launch. Production output split the 355 KB chart module from the 862 KB main webview module, and the VS Code Extension Development Host opened successfully.
- 19:09:26-19:11:48 UTC: Exercised the live queue with eight active workers. It drained to zero pending/running; terminal outcomes increased from 99 to 402 over 142.161 seconds, about 2.13 tasks/s. The backend used about 645 MiB while busy, close to the earlier four-worker sample.
- 19:12-19:15 UTC: Queried correlated Tempo/Loki evidence, summarized duplicate task generations and mutation-refresh work, reran/reviewed focused validation, and completed the report.

## Implementation Details

- Added bounded terminal-task sampling, interpolation, chart-series construction, and counter-reset handling in [taskQueueThroughput.ts](../../re-vscode/contracts/src/taskQueueThroughput.ts). The component computes completed + failed + cancelled + superseded tasks over a 15-second rolling window and retains at most two minutes of lightweight samples.
- Added the Recharts monotone area graph in [TaskQueueThroughputChart.tsx](../../re-vscode/webview/src/components/TaskQueueThroughputChart.tsx). It has no point markers and is lazy-loaded by [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx); this keeps charting code out of other webviews. The Task Queue panel displays the current rate and graph without adding RPC or SQLite reads.
- Added extension-host sampling in [taskQueueThroughput.ts](../../re-vscode/extension/src/taskQueueThroughput.ts) and rate details in [taskQueueStatusPresentation.ts](../../re-vscode/extension/src/taskQueueStatusPresentation.ts). The existing status poll supplies the data; the status item remains hidden when there are no pending or running tasks.
- Documented the extension behavior and CommonJS/ESM boundary in [extension/src/README.md](../../re-vscode/extension/src/README.md). The chart dependency and lockfile changes are in [webview/package.json](../../re-vscode/webview/package.json) and [pnpm-lock.yaml](../../re-vscode/pnpm-lock.yaml).
- Changed the cap and rationale in [project_session.cppm](../runtime/project/project_session.cppm), updated the runtime module description in [runtime/project/README.md](../runtime/project/README.md), and changed the focused project test in [project_tests.cppm](../runtime/project/tests/project_tests.cppm). The lane still uses half the shared worker count, rounded up; the hard cap is now eight. Smaller explicit shared pools still remain authoritative.
- Grafana showed that status RPC and direct SQL are not the large cost: two live status traces measured about 0.45 ms and 0.31 ms for the backend status handler, and SQL spans in a five-task batch remained under about 100 ms total. A worker trace showed material costs in decompiler requests and architecture setup, event/entity hydration, and publication. One six-task trace contained 1.316 seconds of decompiler request spans, 0.573 seconds of architecture preparation, 0.523 seconds of source publication, 0.462 seconds of entity-page reads, and 0.380 seconds of event reads. These spans overlap and are not disjoint wall-time components.
- One startup trace contained 40 conservative mutation refreshes while dependency-index coverage was incomplete. Each enqueued a page of 46 functions; the parent refresh spans totaled about 0.95 seconds. The finished queue history had 402 task rows for 356 distinct function identities: 46 additional task generations, including 32 superseded-to-completed successors and 14 completed-to-completed rows with identical nonempty fingerprint, revision, and payload. The 32 successors preserve the required rule that a running task cannot absorb a later request. This task did not change that queue state contract.
- Startup telemetry confirmed logging configuration came from dotenv, with global TRACE enabled. The startup record also reported one unknown component override; this did not prevent collection.

## Problems and Resolutions

- The first webview test run failed because a synchronous role lookup expected the lazily loaded chart to have rendered immediately. That assertion also skipped unmounting the viewer, and a later test timed out while its poll timer remained active. The test now checks the parent throughput region instead of forcing chart-library resolution; the rerun passed.
- A static runtime import from the ESM contracts package caused extension-host TypeScript to reject the CommonJS build boundary. Runtime sampling now uses a small local helper, with the shared contract imported as a type only.
- The existing main webview chunk remains above Vite's 500 KB warning threshold. Lazy loading moved the chart into a separate 355 KB chunk and returned the main chunk to 862 KB; the app-wide warning remains for pre-existing main-view code.
- A first RPC call passed an empty JSON object as a PowerShell script block and printed usage. Quoting the object as a string fixed the call.
- One duplicate-history summary attempted to use a script block as a Measure-Object property and failed to calculate the time delta. Its task-state counts were still available; no code or data changed.
- The real-ready launch emitted npm configuration/deprecation notices and a Node TLS verification warning from its launch environment, but it built and opened the ready-mode window successfully.
- No queue admission change was made for the 14 completed duplicate rows because the queue request did not carry a known current fingerprint at that admission point. Dropping them without proving input equality would weaken correctness. This remains a targeted follow-up opportunity.

## Validation

- Passed: pnpm --filter @recode/contracts build.
- Passed: pnpm --filter @recode/webview typecheck.
- Passed: pnpm --filter recode-vscode typecheck.
- Passed after the lazy-chart test adjustment: pnpm --filter @recode/webview test -- tests/taskQueueThroughput.test.ts tests/taskQueueViewer.test.tsx. Two files, six tests passed in 5.62 seconds. The initial attempt failed in 28.20 seconds as described above.
- Passed: pnpm --filter recode-vscode exec tsx --test tests/taskQueueStatusPresentation.test.ts tests/taskQueueThroughput.test.ts. Five tests passed; test-runner duration was 0.82 seconds.
- Passed: build.bat project --test --gtest_filter=ProjectRuntimeTest.DurableDecompilationQueueScalesWithSharedWorkerBudget. The focused project test passed in 0.58 seconds; CTest reported 1/1 selected entry passed. The command rebuilt the project target in RelWithDebInfo.
- Passed: pnpm run dev:extension:real:ready. The production frontend and backend compiled, the graph was split into a separate bundle, and the ready-mode VS Code Extension Development Host launched.
- Live RPC verified concurrencyLimit=8, activeWorkers=8 with a backlog, and then pending=0/running=0 after completion. The status operations completed successfully.
- Grafana status RPC handler spans were 0.448 ms and 0.306 ms. During the busy eight-worker sample, the backend used about five logical CPU cores out of 16 and approximately 645 MiB resident memory; the earlier four-worker run used about 3.3-3.6 cores and roughly 640-650 MiB.
- Both checkout diffs passed git diff --check. The frontend README retains CRLF in the working copy, so Git printed a line-ending notice without a whitespace error.
- No full backend or frontend test suite was run; the changed behavior was covered with focused tests, typechecks, the real-ready build, and live RPC checks. Formatting/static analysis were not run because they were not requested.

## Performance and Process Reflection

- Total elapsed wall time from report creation at 18:39:29 UTC to this final update at approximately 19:15 UTC was about 36 minutes.
- Investigation took roughly 18 minutes, including Grafana trace retrieval and task-history analysis. Frontend/backend editing took roughly 7 minutes. Focused build/test time was about 1 minute; the real-ready build, package preparation, and launch took about 2 minutes. The remaining time was spent querying traces, measuring the live run, and reviewing results.
- The first focused webview test run consumed 28.20 seconds before failing on a lazy-load assumption. The corrected run completed in 5.62 seconds. Each focused test command was run once successfully; the webview command was run twice total. The backend build/test command was run once. The real-ready script was run once.
- The project-mode backend build reconfigured CMake and rebuilt 274 Ninja steps in roughly 51 seconds. The subsequent real-ready RPC build rebuilt the linked runtime/backend target set; it was needed to test the actual extension-host runtime after changing the worker cap.
- Recharts installation took about 20 seconds. The real-ready package step installed 85 packages in 29 seconds. These are environment/setup costs rather than code failures.
- One earlier recursive manifest scan was stopped after about 10 seconds because it expanded into node_modules. Trace payloads were kept inside the tool call and summarized before output. No agents or additional worktrees were used, and no conflicting edits were encountered.
- For a similar task, capture queue counter timestamps at the beginning of a live benchmark and prefer one compact Tempo trace summary over repeated raw trace reads. After the successful four-to-eight comparison, further worker-count changes should be based on another controlled benchmark; the current CPU sample still shows headroom, but task hydration and publication need separate profiling before raising concurrency again.

## Final Outcome

- Added tasks-per-second display to the Task Queue panel and status-bar hover, with a bounded rolling rate and a smooth lazy-loaded area chart.
- Raised the default decompilation-lane cap from four to eight. On this 16-logical-processor real-ready run, measured terminal throughput improved from about 1.77 tasks/s at four workers to about 2.13 tasks/s at eight workers, approximately 20% over the measured active windows, without a notable increase in resident memory.
- Grafana evidence rules out status/SQLite query latency as the primary bottleneck. Decompiler/architecture work, event/entity hydration, source publication, and repeated conservative refreshes account for more of the observed task time.
- The ready-mode Extension Development Host remains launched for the user. RelWithDebInfo was preserved.
- Follow-up: profile and reduce repeated conservative mutation refreshes and avoid exact completed task repeats when their current input generation can be proven equal. Do not deduplicate a task that is already running; later requests still need a successor.

