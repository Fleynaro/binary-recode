# Plan: Resolve Standard C++ Debugger Dependency

## Task Statement

Investigate why ReCode's test-debug commands fail with VS Code's "Configured debug type 'cppvsdbg' is not supported" message and why the Install button does not find the official debugger. Determine whether cppvsdbg is built into VS Code or requires the Microsoft C/C++ extension, identify any omission in the current ReCode integration, and make the standard compiled-C++ debugger usable through a clear, supported setup.

The user attached screenshots of the unsupported cppvsdbg dialog and an Extensions Marketplace query for @category:debuggers cppvsdbg that lists only "Smart Multi-Process Debugger". The request continues the runtime patch test command work in the existing paired worktree.

## Intended Investigation and Design

1. Verify the debugger type and extension requirements against official VS Code/Microsoft documentation and current ReCode command metadata.
2. Review VS Code extension dependency semantics and how the development launcher installs or resolves extension dependencies.
3. Make the narrowest appropriate fix: declare a dependency and/or provide an exact installation route and actionable diagnostics if the dependency is absent.
4. Add tests for the manifest/diagnostic behavior, update extension documentation, and validate the extension build and relevant tests.

## Plan Review

- [x] Captures the user's unsupported-debug-type failure and the exact Marketplace search result visible in the screenshots.
- [x] Checks authoritative documentation before deciding whether cppvsdbg is built in.
- [x] Inspects the actual ReCode extension manifest and dev-host workflow before choosing a dependency mechanism.
- [x] Keeps the standard C++ debugger separate from the ReCode/DbgEng debugger.
- [x] Includes regression coverage, documentation, build, and focused test validation.

Review outcome: approved for implementation. The official Windows C++ tutorial requires the Microsoft C/C++ extension and shows `cppvsdbg` as its launch type. The Marketplace identifies the official extension as `ms-vscode.cpptools`. ReCode's `dev:extension:real:ready` launcher starts with an isolated `--extensions-dir`; its profile helper currently installs no extensions unless `RECODE_DEV_EXTENSIONS` is explicitly set, and that variable is unset in this environment. The narrow fix is to install cpptools into ReCode's isolated developer profile by default and show an exact-ID install/search action when a debug command runs in another profile without it.
