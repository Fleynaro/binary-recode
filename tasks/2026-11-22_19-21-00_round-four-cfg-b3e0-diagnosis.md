# Round-Four CFG B3E0 Diagnosis

## Task Statement

Perform a read-only diagnosis of the unnamed Windows x64 CFG target at B3E0, comparing it with B400 and using the live round-four instance if available plus correlated existing Tempo/Loki evidence. Identify the narrow source and test change indicated by the evidence and assess whether it could cause an ABI cascade. Delegate any Grafana/Tempo analysis as requested. Consult the unfinished round-three task report and the repository's runtime RPC/environment rules. Do not change product source or generated project data, build, profile, or launch an integrated frontend profile. Do not analyze other error families. Post concise evidence and a recommendation promptly.

## Execution Timeline

- 2026-11-22 19:21:00 UTC: Started read-only diagnosis; inspected the prior round-three report, runtime RPC rules/API, worktree status, and Agent Manager overview.
- 2026-11-22 19:21 UTC: Requested the existing managed session to perform read-only round-four Grafana/Tempo analysis and return correlated evidence without editing files.
- 2026-11-22 19:23 UTC: Confirmed live round-four instance `op_acf662b55ab705a70457c77067dba3b1` (PID 23964, worktree `C:\RE\re`) by read-only RPC discovery.
- 2026-11-22 19:24 UTC: Compared round-four generated B3E0/B400 files, representative caller output, no-PDB Ghidra reports, provider logic, tests, and the retained round-four compiler log. Sent the user an early evidence/recommendation update.
- 2026-11-22 19:31 UTC: Correlated target/caller diagnostics in Loki under trace `2e2be8096fb84d3cc850d698e746aff7`; inspected corresponding Tempo trace search results and provider wiring.

## Implementation Details

- No product source, generated project data, build outputs, or UI were changed or operated. This report is the only intended change by this session.
- The worktree contains other source, test, and report modifications. This session did not create, stage, or alter them; authorship/timing is not inferred from status alone.
- Grafana/Tempo analysis was delegated to the existing managed session as requested. This session also used read-only Grafana queries to obtain prompt correlated evidence; the result does not depend on the delegated session's turnaround.
- Ghidra oracle evidence distinguishes B3E0 (`JMP qword ptr [0x14000c1e8]`, an indirect memory branch, 11 local callers) from B400 (`JMP RAX`, an indirect register branch, six local callers). The oracle displays `_guard_dispatch_icall` for both, but the transfer forms and call populations differ.
- Correlated Loki diagnostics identify one round-four trace, `2e2be8096fb84d3cc850d698e746aff7`, with distinct operations: B3E0 `op_70cee4ef3dc90d8d9b8232292669d694`, B400 `op_1311f07f722923b62fdfaa41bb8349f1`, and representative caller `FUN_1400028C4` `op_99f9a7510731ee1095d72b46cac39234`.
- B3E0 emitted `flow.inline_injection_applied` for `guard_dispatch_icall`; its one-instruction (six-byte) request had one data-access range but zero returned data/function symbols, then installed two native functions and two prototypes and produced a 233-byte output with one injection warning. This shows the root path gets the fixup but the referenced data identity is absent from the access-scoped symbol inventory.
- B400's two-byte request in the same trace had one data-access range and zero returned symbols, one native function and one prototype, and zero flow metadata. It emitted `Could not recover jumptable at 0x00014000b400. Too many branches` and `Treating indirect jump as call`, with no `guard_dispatch_icall` injection diagnostic. This is direct evidence not to conflate the B3E0 memory-indirect thunk with B400's RAX-indirect transfer.
- The representative caller had 85 data-access ranges, three data symbols, four function symbols, seven symbols total, and five prototypes installed. Its materialized code still directly calls `FUN_14000b3e0` with five operands while that header declares `void_t FUN_14000b3e0(void)`; the round-four compiler report records `C2660`. The 11 callers use zero to nine operands, so a fixed signature change can cascade across incompatible call arities.
- Source review found `guard_dispatch_function_entries` is only populated by its standalone helper in tests; production catalog construction pages external/import symbols and leaves that exact-function-entry set default-empty. The caller provider copies the empty set and falls back to root-scoped callee symbol names. The narrow candidate is to resolve exact local function-symbol identity for already-known direct call targets using the existing bounded, address-indexed `symbols_of_kind_in_address_ranges` path, then supply a variadic call-fixup-only prototype at those call sites. Add provider/integration regression coverage that compares B3E0 and B400 and preserves per-call operands across varied arities. Do not scan the full project symbol set, assign one fixed ABI signature to B3E0, or apply a global same-name rewrite.
- Tempo confirms the same trace contains 17 decompiler requests and that `guard_dispatch_callfixup_enabled=true` on those requests; its sampled prototype-query spans report one or two query addresses. Tempo did not return a span when filtered to the exact B3E0/B400 address, so target-specific metadata evidence above comes from correlated Loki records and generated artifacts, not a claimed target-specific Tempo prototype record.

## Problems and Resolutions

- Two initial `rpc-agent.bat discover` invocations failed because PowerShell requires an explicit script path and the retry used the parent directory (`C:\RE`) rather than `C:\RE\re`; the corrected read-only discovery command succeeded. No RPC behavior method was called.
- No root `.env` matched the runtime rule's TRACE-level check in this worktree. Per that rule no behavior-investigation RPC call was made; the diagnosis instead used saved round-four artifacts and read-only Grafana telemetry. The managed-session Grafana request remains queued behind that session's active work and is not needed to duplicate the Loki/Tempo evidence collected here.
- Initial exact-address TraceQL filters returned no matches, despite the same trace being discoverable by span name. A focused regex query on `recode.function.address_hex` revealed that the selected spans began at lower addresses; correlated Loki metadata then supplied the exact B3E0/B400 operation/function identities. Narrow Loki stats for 19:00-19:13Z returned zero entries; expanding to 18:00-20:00Z exposed the correlated records.
- A Loki query for `op_1311f07f722923b62fdfaa41bb8349f1` first had an unterminated string and was retried successfully.
- The Windows PowerShell 5.1 shell rejected `Get-Date -AsUTC`; a follow-up timestamp expression had incorrect precedence and returned null. The corrected `$now = Get-Date; $now.ToUniversalTime().ToString('o')` succeeded. An attempted `rg` extraction also failed because ripgrep is not on `PATH`; no project files were affected.

## Validation

- No builds, tests, behavior RPCs, generated-project writes, or UI operations were performed.
- Read-only `rpc-agent.bat discover` succeeded once and returned the live round-four instance above. Two failed path attempts were recorded before success. No RPC behavior method was used because the selected worktree `.env` did not provide a confirmed TRACE-level configuration.
- Read-only Tempo searches used datasource `tempo`, span name/address/fixup/prototype filters, and the 2026-11-22 19:00-19:13Z interval. Key result: trace `2e2be8096fb84d3cc850d698e746aff7` has 17 decompiler requests; query matched requests with `recode.decompiler.guard_dispatch_callfixup_enabled=true`; sampled prototype query counts were 1 or 2. Exact B3E0/B400 Tempo address filters returned no span.
- Read-only Loki queries used datasource `loki`, selector `{service_name="recode-backend"}`, first a statistics check then metadata filters over 19:11:20-19:12:00Z. The correlated B3E0/B400/caller operation IDs and evidence are summarized above. The 18:00-20:00Z selector stats reported one stream, one chunk, 3,638 index entries and 1,050,624 bytes; the 19:00-19:13Z interval had no indexed entries.
- Read-only source/report/artifact checks included the no-PDB oracle entries, round-four generated B3E0/B400 files, caller output, source provider/catalog code and focused unit-test definitions, plus the retained round-four compiler report. No output artifacts were changed.

## Performance and Process Reflection

- Task start: 2026-11-22 19:21:00 UTC. At the final timestamp check (19:32:50Z), elapsed wall time was 11 minutes 50 seconds.
- Builds, tests, and profile launches are intentionally excluded by the read-only scope.
- One existing Agent Manager session was assigned telemetry analysis; no new worktree/session was created. Concurrent worktree modifications were observed, including the decompiler service and provider tests; this session left all of them untouched.
- At the final timestamp check (2026-11-22 19:32:13Z), elapsed wall time was 11 minutes 13 seconds. Investigation consumed about 8 minutes, report editing about 2 minutes, and waiting less than 1 minute (estimates from activity timestamps). Focused Tempo/Loki checks took about 3 minutes; builds and tests ran zero times. Tooling overhead included two discovery path retries, two PowerShell timestamp attempts before a successful UTC read, one failed ripgrep attempt, and one malformed Loki filter; all were resolved without modifying project data.

## Final Outcome

- Completed read-only diagnosis identifies an exact target identity propagation gap between root B3E0 and its callers. Recommend bounded, address-indexed local symbol resolution plus caller-side fixup regression coverage. B3E0's 11 callers have heterogeneous arities, so do not introduce a fixed dispatcher ABI or global rewrite. Exact B3E0/B400 metadata is proven by Loki and materialized output; Tempo confirms matching operations share a trace and that the Windows x64 call-fixup path is enabled, but does not provide an address-filtered prototype span in retained search results. No source/build/profile changes were made.
