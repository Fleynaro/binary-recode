# Python RPC Client and Script Runner Plan — Execution Report

## Task Statement

In a separate paired backend/frontend worktree, prepare a detailed English Markdown implementation plan only for a public asynchronous Python RPC client and its VS Code script-runner integration. The package must be named `recode-rpc-client`, import as `recode_rpc_client`, cover every method documented in `runtime/rpc/API.md`, use strict typing, include English API documentation with parameter-level detail, provide examples, and define unit tests that use fakes/mocks rather than a real ReCode connection.

The plan must define two API layers: (1) a complete, explicit, category-based typed RPC facade with request/result DTOs and no public generic `send_rpc`; and (2) a simple optional OOP convenience layer over that facade, with suitable client-bound classes for all persistent or long-lived entities, local staged edits, and `pull()`/`push()` where the backend contract supports them. A `push()` advertised as one batch must issue one RPC; if the current backend splits a logically atomic update, the plan must call for a combined backend operation or keep the actions explicit. Read-only values and event/search results should be immutable, and action-oriented objects should use explicit async commands. The user asked for a domain example, not a hello-world sample: the default project script should create a structure, add multiple fields locally, and save them with one `push()`.

The library is an HTTP JSON-RPC client, not a native binding or embedded Python runtime. The user explicitly narrowed the plan to HTTP only: neither the Python package nor its project runner should use stdio. The plan must account for unsolicited runtime notifications over HTTP, standalone backend discovery, and a runner that injects the exact client for the currently open ReCode project. It must also cover user-owned scripts under `recode/scripts`, the debuggable launch configuration, and the Explorer command `ReCode: Run Python Script`.
## Execution Timeline

- 2026-11-11 21:02:31 UTC ? Started the task; inspected the paired-worktree helper and primary checkout status.
- 2026-11-11 21:02 UTC ? Created backend and frontend worktrees with `scripts/create_agent_worktree.bat python-rpc-client-plan`.
- 2026-11-11 21:03 UTC ? Created this report before substantive repository investigation.
- 2026-11-11 21:03?21:17 UTC (approx.) ? Audited API.md, RpcMethods/RpcNotifications, native HTTP routes, discovery manifests, rpc-agent behavior, frontend runner/debug/menu/packaging integration points, and public Python packaging/debugging references.
- 2026-11-11 21:17?21:30 UTC (approx.) ? Drafted and reviewed the implementation plan. After the user narrowed scope to HTTP-only, replaced the proposed SSE route with bounded `notifications/next` JSON-RPC long polling over POST /rpc.
- 2026-11-11 21:31?21:35 UTC ? Checked relative links, headings, whitespace, worktree boundaries, and initial scope consistency.
- 2026-11-11 21:35?22:02 UTC (approx.) ? Incorporated the user's two-layer API direction: a complete lower-level typed `client.rpc` facade plus optional resource objects for all RPC entity families. Defined local edits, single-request `push()` semantics, action/read-only object behavior, and replaced the hello-world sample with a structure-creation example that stages three fields and pushes once.
- 2026-11-11 22:02?22:07 UTC ? Finalized the example as `create_packet_header.py`, documented bounded exact-name lookup, checked Markdown fences/links/report sections, and updated this report.

## Implementation Details

This was a planning-only task. The detailed English plan is [PYTHON_RPC_CLIENT_PLAN.md](../runtime/rpc/PYTHON_RPC_CLIENT_PLAN.md) in backend worktree C:/RE/wt/python-rpc-client-plan/re. The paired frontend worktree is C:/RE/wt/python-rpc-client-plan/re-vscode.

The plan specifies the package location and source layout, generated DTOs plus a complete typed `client.rpc` layer and optional high-level OOP resources for all persistent/long-lived entity families, discovery/security/error handling, bounded pagination, HTTP-only notifications/next polling, project script lifecycle, Python interpreter/debugpy integration, VSIX packaging, documentation, and a phased test/release plan. It now distinguishes editable resources with local dirty tracking and single-request `push()` from immutable result/event values and action-oriented session/task objects. The default project example is `create_packet_header.py`: find a 32-bit type, create or find `PacketHeader`, stage three fields on the object, push them in one request, and print a result.

## Problems and Resolutions

- The primary checkout contained unrelated uncommitted backend changes, including runtime/rpc/API.md. It was left untouched. The new worktree starts at the clean shared commit; the primary checkout's API document differed only in a query-plan paragraph, not its method inventory.
- The current API audit found 136 method rows in API.md versus 135 keys in frontend RpcMethods. types/reports/generate is documented and dispatched but lacks the TypeScript DTO mapping. The plan makes contract reconciliation a prerequisite and identifies adding the DTO as the preferred fix.
- Existing HTTP exposes POST /rpc and GET /health but no server-push stream. The user's HTTP-only clarification ruled out a Python stdio client. The plan now proposes notifications/next as a bounded long-poll JSON-RPC method, with a 500 ms maximum wait, cursor/replay semantics, bounded queues, and explicit gap reporting.
- An initial PowerShell inventory script attempted to append rows before a category had been initialized and failed with a null-valued expression (about 0.6 s). The inventory was rerun with guarded parsing.
- A second Python one-liner failed before execution because embedded quotes were parsed by PowerShell (about 0.4 s). The comparison was rerun using PowerShell expressions.
- A single oversized PowerShell command to write the complete plan was rejected by the command runner before execution; its duration was not reported. The document was written in shorter bounded segments and reviewed.
- The final link-check one-liner initially had a parenthesis error (about 0.4 s); it was simplified to resolve each target in a temporary variable and then passed.
- During the follow-up review, an `rg` command used an invalid regex alternation (`**?`) and failed after about 1.8 seconds. It was rerun with literal-pattern mode; the check then confirmed no stale `hello_world` reference and no missing project-example links.

## Validation

- Command: cmd /c scripts\create_agent_worktree.bat python-rpc-client-plan — succeeded in 4.5 seconds; created the paired worktrees and workspace file.
- API inventory: PowerShell table extraction and comparison against contracts/src/index.ts — confirmed 136 documented methods, 135 RpcMethods keys, and the missing types/reports/generate mapping. The API category counts were also checked.
- Source review: confirmed native HTTP routes are currently POST /rpc and GET /health; the mock RPC agent exposes those same routes; RpcNotifications defines five event kinds; the extension already has discovery, Python-independent launch-file, Explorer menu, and packaging integration points.
- Web reference check: consulted official Python 3.14, PyPA packaging/typing, and VS Code Python debugging documentation and linked them from the plan.
- Plan structure check after the final revision: 34 Markdown links, 0 missing relative targets, 17 headings, 300 lines, 4,558 words, balanced fenced blocks, and no stale `hello_world` references. The final literal search confirmed the project example is `create_packet_header.py`.
- Worktree review: backend worktree contains only the plan and execution report; frontend worktree is clean. The original checkout was not edited.
- No build or test suite was run. The deliverable is a plan; no implementation exists to build or test.

## Performance and Process Reflection

- Total wall-clock duration: 64 minutes 55 seconds (2026-11-11 21:02:31?22:07:26 UTC).
- Approximate time allocation: repository/API/frontend investigation 15 minutes; initial plan authoring 14 minutes; architecture and example revision 27 minutes; final document/report validation 7 minutes.
- Build and test commands: 0; duration 0 seconds. They were intentionally skipped because the requested deliverable is a plan and no implementation was made.
- Document validation: one final focused check of links, balanced Markdown fences, headings, line/word counts, stale sample-name references, and required report sections; under one second. No full repository build or test suite was appropriate.
- Worktree setup: one paired-worktree command, 4.5 seconds. Other tool waits took only a few seconds; no long-running asynchronous command or polling was used.
- Failed commands: three short query/validation syntax failures under one second each, one invalid `rg` regex during the final design review (about 1.8 seconds), and one oversized PowerShell write rejected before execution with no duration reported. These were resolved by simplifying or splitting the commands; no code or environment failure occurred.
- Parallel agents, worktree conflicts, rebases, blocked files, or duplicated work: none. The custom paired worktree was created once; the primary checkout was left untouched.
- A reusable API/contract inventory command would speed up future SDK planning and prevent manual method-count drift. Writing down the generic one-request `push()` rule before editing would also make it faster to propagate that behavior through examples, tests, and completion criteria.

## Final Outcome

Completed the requested English implementation plan in the separate backend worktree. It preserves the HTTP-only constraint, explicitly excludes Python stdio, flags the current API/TypeScript method mismatch, and proposes a JSON-RPC long-poll method for notifications because POST /rpc cannot push unsolicited events by itself. It now specifies the two-layer API the user requested and a richer `create_packet_header.py` example that creates a structure and submits its staged fields with one `push()`.

No package, backend endpoint, frontend runner, launch configuration, or sample script was implemented in this planning task.

