You are working on a large cross-repository integration task for the Binary ReCode project.

There are TWO repositories:

* Backend:
  `C:\Users\Fleynaro\Desktop\GTA-5-Android\binary-recode`

* VS Code extension / frontend:
  `C:\Users\Fleynaro\Desktop\GTA-5-Android\binary-recode-vscode`

The backend is our C++ reverse-engineering engine. The VS Code extension is the UI/frontend.

The frontend was developed in parallel with the backend, so it currently uses a fully functional `backend-mock` for most functionality. A large E2E test suite depends on this mock.

Now we need to integrate the REAL backend into the frontend.

IMPORTANT:

* `backend-mock` MUST remain fully functional.
* Existing mock-based E2E tests MUST continue to pass.
* Real-backend integration must be added without destroying or bypassing the mock path.
* You are allowed and expected to modify BOTH repositories when necessary.
* You are expected to inspect, modify, build, run tests, run E2E, diagnose failures, and iterate until the integration is actually working.
* Do not stop after implementing code without verification.
* Do not assume an API/contract when the existing repositories already contain the actual implementation or documentation. Inspect them first.
* Treat this as a production-level integration task, not a prototype.

==================================================
PHASE 0 — DEEP REPOSITORY STUDY
===============================

DO NOT IMPLEMENT ANYTHING YET.

First thoroughly inspect BOTH repositories and understand the current architecture and integration boundaries.

At minimum, inspect:

Backend:

* `binary-recode\runtime`
* all current backend service / engine / framework code relevant to project creation
* PE loading
* analyzers
* function discovery
* symbols/imports
* listing / instruction decoding
* existing tests
* current executable / application entry point
* current runtime startup model
* current command/request/response architecture
* existing serialization or RPC code
* how long-running analyzer operations are currently represented
* how errors are represented

Frontend:

* `binary-recode-vscode\AGENTS.md`
* `binary-recode-vscode\BACKEND_INTEGRATION.md`
* `binary-recode-vscode\package.json`
* existing `backend-mock`
* all current mock JSON-RPC code
* frontend backend abstraction / transport layer
* extension startup code
* project creation UI
* analyzer selection UI
* analyzer execution UI
* Global Search
* projections / entities exposed to Global Search
* `webview\src\components\CodeDataListing.tsx`
* current frontend E2E tests
* E2E infrastructure and test fixtures
* how mock backend processes are started/stopped
* how frontend test data flows from backend to UI

Study the existing mock implementation carefully.

The real backend JSON-RPC transport MUST be compatible with the actual frontend/backend contract established by the mock and `BACKEND_INTEGRATION.md`.

Do not invent a new protocol just because it is easier.

Also inspect the existing backend runtime architecture and determine exactly where JSON-RPC transport belongs. The intended location is:

`binary-recode\runtime`

The goal is for the real backend process to be launchable and communicable through JSON-RPC in the same conceptual way as `backend-mock`.

While studying the repositories, identify:

1. Current frontend ↔ mock protocol.
2. Exact request/response/event shapes.
3. Process lifecycle.
4. Error handling.
5. Project lifecycle.
6. Analyzer lifecycle.
7. Search/query model.
8. Listing/instruction retrieval model.
9. Existing backend capabilities that can already satisfy frontend requests.
10. Missing backend capabilities.
11. Frontend assumptions that do not match the backend.
12. Mock-only behavior that must be reproduced by the real backend.
13. Areas where both implementations should share contracts/types so they cannot silently diverge.

Do not make architectural changes during this phase.

==================================================
PHASE 1 — WRITE AN INTEGRATION PLAN
===================================

After the repository study, create a detailed Markdown implementation plan.

For example:

`binary-recode\BACKEND_FRONTEND_INTEGRATION_PLAN.md`

The exact location may be adjusted if another location is clearly more appropriate, but there must be ONE authoritative plan document committed to the project.

The plan must cover BOTH repositories and describe the complete integration.

It must include:

### A. Current architecture

Explain:

* frontend architecture
* backend architecture
* mock architecture
* current JSON-RPC flow
* current E2E flow
* how project creation works
* how analyzers currently work
* how Global Search currently works
* how CodeDataListing currently works

### B. Target architecture

Describe the desired flow:

VS Code extension
→ backend process
→ JSON-RPC transport in `runtime`
→ backend services / engine
→ PE image / project state
→ analyzers
→ searchable entities / projections
→ instruction/listing queries

Also describe how the mock path continues to work independently.

### C. Exact implementation work

Break the implementation down by repository and subsystem.

For every major change specify:

* file/module
* responsibility
* why the change is needed
* API/protocol changes
* dependencies
* compatibility implications
* tests that must be added/updated

### D. Project creation

The final system must support:

1. User starts project creation in the VS Code extension.
2. User selects a PE `.exe`.
3. Frontend sends the project creation request through JSON-RPC.
4. Real backend creates the project.
5. Backend loads the PE image automatically.
6. PE is parsed correctly.
7. Imports / external library functions become available.
8. Those entities become visible/searchable through Global Search.

The test executable for integration is:

`C:\Users\Fleynaro\Desktop\GTA-5-Android\binary-recode\services\analyzers\tests\data\test_analyzers_integration.exe`

The plan must explicitly explain how this executable is used in E2E tests.

### E. Analyzer integration

The final system must support:

1. Opening project creation.
2. Showing an analyzer-selection dialog.
3. Obtaining the analyzer list from the real backend rather than hardcoded mock data.
4. Selecting any supported subset of analyzers.
5. Starting selected analyzers.
6. Executing them against the loaded PE.
7. Waiting for completion using the existing async/command model where applicable.
8. Surfacing errors correctly.
9. Updating project state / projections with discovered functions and other entities.
10. Making newly discovered entities searchable in Global Search.

Do not implement a fake "everything succeeded" path.

The analyzers must actually run against the real PE.

### F. Global Search

The final Global Search must work against real backend data.

At minimum, investigate support for searching all existing relevant entity/projection types, including:

* functions
* types
* fields
* strings
* bookmarks
* any other entities already exposed by the frontend/backend architecture

Do not assume this list is complete. Determine the actual domain model from the repositories.

Search results must correspond to real backend state.

### G. CodeDataListing

Integrate:

`binary-recode-vscode\webview\src\components\CodeDataListing.tsx`

with the real backend.

It must be capable of retrieving and displaying real instructions/data for the selected function / address / code region.

The integration must preserve existing frontend behavior such as:

* navigation
* selecting functions
* moving between addresses/instructions
* displaying assembly/instruction data
* any existing keyboard/mouse navigation supported by the component

Do not replace real backend data with another mock.

### H. Backend JSON-RPC transport

Implement the actual transport inside:

`binary-recode\runtime`

It must be compatible with the frontend backend abstraction and equivalent in lifecycle semantics to the existing backend-mock.

Determine from the repositories:

* transport medium
* framing
* request IDs
* responses
* notifications/events
* errors
* process startup
* process shutdown
* stdout/stderr behavior
* malformed request handling
* concurrent requests
* long-running analyzer commands

Avoid coupling the domain/services unnecessarily to JSON-RPC.

The transport layer should adapt RPC requests to the existing backend application/services.

### I. Frontend real-backend startup mode

The frontend already has package scripts for starting with the mock backend.

Keep those intact.

Add a separate real-backend startup mode using:

`BINARY_RECODE_BACKEND_PATH`

which points to the backend directory:

`binary-recode`

The real-backend mode should:

* locate/start the real backend
* connect to it through the intended JSON-RPC transport
* handle backend startup failures
* handle backend shutdown
* remain independent from the mock mode

Existing mock E2E tests must continue using mock mode.

### J. E2E strategy

Create a SEPARATE E2E suite for the REAL backend.

Do not simply replace the existing mock E2E tests.

The new suite must:

1. Start the VS Code extension in real-backend mode.

2. Start/use the real `binary-recode` backend.

3. Create a project.

4. Select:

   `C:\Users\Fleynaro\Desktop\GTA-5-Android\binary-recode\services\analyzers\tests\data\test_analyzers_integration.exe`

5. Wait until project creation/loading completes.

6. Verify no unexpected errors.

7. Verify PE parsing completed.

8. Verify imported/external functions appear.

9. Open analyzer selection.

10. Verify analyzers are available.

11. Select analyzers.

12. Run them.

13. Wait for completion.

14. Verify newly discovered functions/entities.

15. Search for them through Global Search.

16. Open a result.

17. Verify CodeDataListing shows real instructions.

18. Verify navigation in CodeDataListing.

19. Verify relevant frontend state updates.

20. Verify no JSON-RPC protocol errors occurred.

21. Cleanly terminate the backend and extension test process.

The tests should validate observable behavior, not implementation details.

Also determine whether some backend-level integration tests should be added independently of UI E2E tests to make failures easier to diagnose.

==================================================
PHASE 2 — SELF-CRITIQUE THE PLAN
================================

Before implementing the plan, perform a deliberate review of the plan.

You MUST critically analyze it.

Pretend you are a senior engineer reviewing another developer's integration proposal.

Look specifically for:

* missing backend capabilities
* missing frontend changes
* incorrect assumptions about the existing RPC protocol
* accidental coupling
* duplicated contracts
* mock regressions
* broken existing E2E assumptions
* process lifecycle bugs
* race conditions
* asynchronous analyzer issues
* incorrect startup behavior
* missing error handling
* search consistency problems
* projection/state synchronization problems
* test flakiness
* test cleanup failures
* hardcoded paths
* Windows-specific process issues
* incorrect assumptions about PE imports/functions
* insufficient verification
* places where the real backend and mock could drift apart

Then REFINE the Markdown plan.

The final plan must represent the refined version, not the original draft.

Do not begin implementation until this critique/refinement step is complete.

==================================================
PHASE 3 — IMPLEMENT THE REFINED PLAN
====================================

Only now start modifying code.

Follow the refined plan, but remain willing to update the plan if implementation reveals facts that were not visible during repository study.

When that happens:

1. update the plan
2. explain the discovered constraint in the plan
3. continue implementation

Do not blindly follow an invalid plan just because it was written earlier.

==================================================
IMPORTANT IMPLEMENTATION RULES
==============================

### Preserve backend-mock

This is critical.

The mock backend must remain a first-class implementation.

Do NOT:

* delete it
* disable it
* rewrite the existing mock E2E suite to depend on the real backend
* remove mock-specific startup scripts
* silently switch existing tests to the real backend

The mock is still needed because it makes frontend E2E tests fast and deterministic.

Where useful, introduce shared contracts/helpers so mock and real backend implement the same protocol rather than duplicating incompatible definitions.

### Cross-repository changes are allowed and expected

Even though your current working repository may be the backend, you have access to:

`C:\Users\Fleynaro\Desktop\GTA-5-Android\binary-recode-vscode`

You MUST inspect and modify the frontend when required.

You MUST read its:

`AGENTS.md`

and obey its local rules.

Also read:

`BACKEND_INTEGRATION.md`

before implementing frontend/backend integration.

### Do not fake integration

Do not solve missing backend functionality by returning static test data from the real backend.

Do not make the frontend pretend that analyzers completed.

Do not hardcode the expected functions from the test executable.

The real backend must actually:

* load the PE
* parse it
* expose imports
* run analyzers
* update state/projections
* expose search results
* provide listing/instruction data

### Respect existing architecture

Reuse existing backend framework/services/engine abstractions wherever possible.

Do not introduce a parallel backend architecture merely for the RPC layer.

The JSON-RPC transport should be an adapter around the backend, not a replacement for the backend architecture.

### Preserve asynchronous semantics

Some backend operations are fast and some are potentially long-running.

Follow the architecture already established in the backend/frontend documentation and code.

Do not block the RPC process unnecessarily while an analyzer runs.

Handle completion/error/cancellation semantics consistently with the existing command model.

==================================================
PHASE 4 — VERIFICATION
======================

You are NOT finished when the code compiles.

You are finished only when you have actually verified the integration.

At minimum run:

BACKEND:

* relevant unit tests
* JSON-RPC/runtime tests
* PE loading tests
* analyzer tests
* integration tests for the test executable
* builds in the relevant configurations

FRONTEND:

* typecheck/build
* existing mock E2E suite
* new real-backend E2E suite

Also run targeted tests for:

* project creation
* analyzer selection
* analyzer execution
* Global Search
* CodeDataListing
* backend process startup/shutdown
* RPC error handling

If a test fails:

1. inspect the actual failure
2. determine root cause
3. fix the implementation
4. rerun the affected test
5. rerun the broader relevant suite

Do not merely report a failing test.

==================================================
PHASE 5 — FINAL VALIDATION REPORT
=================================

After implementation and testing, produce a concise but concrete final report containing:

### Backend changes

What was implemented and where.

### Frontend changes

What was implemented and where.

### Protocol changes

Exact RPC methods/events/contracts added or changed.

### Mock compatibility

How the mock remains functional and how it stays protocol-compatible.

### E2E tests

Which tests were added and what they verify.

### Verification

Provide the actual commands/tests you ran and their results.

Clearly distinguish:

* PASS
* FAIL
* NOT RUN

Do not claim success for anything you did not actually execute.

If some part cannot be fully verified because of an environmental limitation, state the exact limitation and what was nevertheless verified.

==================================================
DEFINITION OF DONE
==================

The task is complete only when ALL of the following are true:

* Real backend can be launched from the VS Code extension.
* Frontend can select real-backend mode using `BINARY_RECODE_BACKEND_PATH`.
* Real backend communicates through JSON-RPC.
* Project creation works with a real `.exe`.
* PE image is actually loaded and parsed.
* Imported/external functions are visible.
* Analyzer selection uses real backend data.
* Selected analyzers actually execute.
* Analyzer results become part of backend state/projections.
* Newly discovered functions/entities are searchable.
* Global Search works against real backend data.
* `CodeDataListing.tsx` displays real instruction data.
* Listing navigation works with real backend data.
* Backend errors are surfaced properly.
* Backend process lifecycle works reliably.
* Existing mock mode remains fully functional.
* Existing mock E2E tests still pass.
* Separate real-backend E2E tests exist and pass.
* Backend tests relevant to this integration pass.
* Frontend build/typecheck passes.
* The implementation has actually been exercised end-to-end with:

  `C:\Users\Fleynaro\Desktop\GTA-5-Android\binary-recode\services\analyzers\tests\data\test_analyzers_integration.exe`

Most importantly:

DO NOT optimize for finishing code quickly.

Optimize for a VERIFIED, WORKING, end-to-end integration between the two repositories.

Start with repository study only. Do not modify implementation files until the study, plan, self-critique, and refined plan are complete.
