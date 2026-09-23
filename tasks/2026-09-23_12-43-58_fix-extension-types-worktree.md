# Restore Extension Types in Task Worktree

## Task Statement

Diagnose and resolve the repeated `TS2688: Cannot find type definition file for 'vscode'` failure when running `dev:extension:real:ready` from the isolated frontend worktree at `C:\RE\wt\listing-scroll\re-vscode`. The extension already declares `@types/vscode`; restore the required dependency installation in the affected worktree and validate the extension typecheck/build without changing the lockfile.

## Execution Timeline

- 2026-09-23 12:43:58 UTC: Task started after the user reported that the error persisted in the isolated `listing-scroll` worktree.
- 2026-09-23 ~12:44: Verified the isolated frontend worktree lacked `extension/node_modules/@types/vscode`; identified that the previous dependency installation selected only `@recode/webview...`.
- 2026-09-23 ~12:45: Installed `recode-vscode` and its workspace dependencies with a frozen lockfile; the missing declaration link appeared.
- 2026-09-23 12:46:01 UTC: Extension typecheck/build passed; verified manifests and lockfile remain unchanged.

## Implementation Details

- The failing checkout is [`re-vscode`](../re-vscode/) in the paired worktree group, not the main frontend checkout that was checked during the prior diagnosis.
- Earlier `pnpm install --filter "@recode/webview..." --frozen-lockfile` intentionally installed only the webview and its workspace dependencies. It did not install `recode-vscode` or link its development dependency `@types/vscode`.
- No source or manifest change was needed. Ran `pnpm install --filter "recode-vscode..." --frozen-lockfile` in the failing checkout, installing the extension package and its workspace dependency links without updating the lockfile.

## Problems and Resolutions

- Previous diagnosis validated `C:\RE\re-vscode` rather than the path in the user's failing output, `C:\RE\wt\listing-scroll\re-vscode`. This gave a false positive because the main checkout had `@types/vscode` installed. The correct isolated checkout was inspected and lacks that package link.
- The initial filtered install excluded the extension workspace package. Installing `recode-vscode...` in the actual failing worktree restored `@types/vscode` and resolved the TS2688 failure.

## Validation

- `git status --short --branch` in both paired worktrees: inspected before changes. Existing staged frontend implementation and report changes were preserved.
- `Test-Path -LiteralPath "extension\node_modules\@types\vscode"` in the failing frontend worktree: `False` before remediation.
- `pnpm install --filter "recode-vscode..." --frozen-lockfile`: passed in 414ms; reused two packages and installed the extension's workspace dependencies.
- `Test-Path -LiteralPath "extension\node_modules\@types\vscode\index.d.ts"`: `True` after installation.
- `pnpm --filter recode-vscode typecheck`: passed (`tsc -p tsconfig.json --noEmit`).
- `pnpm build:extension`: passed (`pnpm --filter recode-vscode build`, `tsc -p tsconfig.json`).
- `git diff --exit-code -- pnpm-lock.yaml package.json extension/package.json`: passed; the frozen install did not change manifests or lockfile.
- `git diff --check`: passed. Existing staged listing implementation was preserved; no tracked frontend changes were made for this dependency-only correction.

## Performance and Process Reflection

- Wall-clock duration: 2m03s from 12:43:58 to 12:46:01 UTC.
- Investigation: approximately 45s, including worktree status and confirmation that the extension type declaration was missing.
- Editing: no source edits; the remediation only populated ignored `node_modules` links.
- Dependency install: 414ms. Typecheck and extension build each ran once and passed; exact durations were not surfaced by the shell.
- No test suite was run because no application code changed. No tracked lockfile changes, retries, or conflicts occurred.
- No worktree conflicts introduced; existing staged work is outside this task and must remain untouched.
- Process improvement: follow the error's exact checkout path before interpreting dependency availability; filtered pnpm installs must include the workspace package whose scripts will be run.

## Final Outcome

Resolved in the failing isolated worktree by installing the extension workspace's declared dependencies with `pnpm install --filter "recode-vscode..." --frozen-lockfile`. Extension typecheck and build now pass; no tracked files or lockfile were changed. The original cause was the earlier install filter excluding the extension package, and the previous response's validation in the main checkout did not cover this isolated worktree.
