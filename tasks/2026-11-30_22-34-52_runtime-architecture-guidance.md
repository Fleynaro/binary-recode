# Task Statement

Create a runtime-level `AGENTS.md` that establishes the intended architecture: business logic is centralized in `services`; provider contracts are defined in `core` (domain/contracts); `runtime` contains infrastructure and implementations of those provider contracts; and RPC/API handlers remain thin, handling API-specific validation, request/response mapping, and forwarding requests to the appropriate service/component. Prevent business logic from leaking into RPC and describe the boundaries according to sound architectural practices.

# Execution Timeline

- 2026-11-30 22:34 UTC — Inspected repository guidance, `runtime/README.md`, and existing RPC-specific instructions to identify established ownership and terminology.
- 2026-11-30 22:35 UTC — Drafted runtime-level architecture rules and this execution report.

# Implementation Details

- Added [runtime/AGENTS.md](../runtime/AGENTS.md) to define responsibilities and dependency direction for `core`, `services`, `runtime`, and RPC/API adapters, including guidance for validation, mapping, orchestration, cross-cutting infrastructure, and tests.
- Used existing [runtime/README.md](../runtime/README.md), [core/contracts/README.md](../core/contracts/README.md), and [services/README.md](../services/README.md) as the architecture vocabulary and source of truth for current module responsibilities.
- Kept the instructions scoped to `runtime` so they complement root guidance and more specific `runtime/rpc/AGENTS.md` rules.

# Problems and Resolutions

- The first timestamp command used `Get-Date -AsUTC`, which is not supported by this environment's PowerShell version. It failed immediately; the task start timestamp was obtained from the provided UTC clock tool instead.
- No architectural conflict was found. Existing runtime documentation already describes runtime as lifecycle/infrastructure, with core ownership of values/contracts/events.

# Validation

- Inspected root `AGENTS.md`, `runtime/README.md`, and `runtime/rpc/AGENTS.md` to ensure the new rules align with inherited requirements and do not replace RPC contract-maintenance instructions.
- Reviewed the resulting runtime instructions and task report for required sections, links, and scope. No build or test was run because this is a documentation-only change.

# Performance and Process Reflection

- Total elapsed time: approximately 1 minute (22:34–22:35 UTC).
- Investigation: approximately 30 seconds; editing and review: approximately 30 seconds. Build/test time: 0 seconds. Waiting/retries: negligible; one unsupported PowerShell timestamp option failed in under a second and was replaced with the UTC clock tool.
- One focused documentation review was sufficient; no build or test validation was appropriate for this guidance-only change.
- No parallel agents or worktrees were used. A future task of this kind can be marginally faster by using the clock tool for timestamps from the outset.

# Final Outcome

- The runtime architecture guidance is documented in `runtime/AGENTS.md`, with a clear rule that RPC/API code is an adapter and business rules belong in services.
- No code, API contract, or behavior changed. No follow-up work is required for this request.
