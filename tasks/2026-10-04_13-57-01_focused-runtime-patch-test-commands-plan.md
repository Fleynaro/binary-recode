# Plan: Focused Runtime Patch Test Commands

## Task Statement

Add focused runtime patch test commands to the ReCode VS Code extension. The Explorer context menu must offer **ReCode: Run Tests** and **ReCode: Debug Tests** for a function's `build` folder, its `build/tests` folder, and each `.cppm` test module in that tests folder. Each command must build the test target and run or debug only the tests selected by that folder or file. Add the global **ReCode: Build and Debug Runtime Patch Tests** command. Capitalize words in all ReCode Explorer context-menu command labels, including the existing "ReCode: Create tests".

The user asks for implementation and tests. The attached screenshot shows the Explorer tree for `functions/FUN_140001000/build/tests`, with a `.cppm` snapshot test file, and the existing context item "ReCode: Create tests" on the `build` directory.

Constraints: continue in the existing paired backend/frontend worktree, preserve its current snapshot-test implementation, and create this plan and review it before implementation.

## Intended Design

1. Inspect current context-menu contributions, test-task construction, generated CMake target layout, extension test conventions, and existing C++ debugger support.
2. Identify the safest selection contract for the two folders and a single `.cppm` file; keep the selected scope through both build/run and debug paths.
3. Add shared selection/build/run helpers with clear diagnostics and testable seams. Use VS Code's standard C++ debugger integration for debug commands.
4. Register context and global commands, title-case all ReCode context-menu labels, and add focused unit coverage.
5. Run focused frontend tests/type checks and a real standalone CMake build plus filtered executable invocation; inspect both repository diffs and update the execution report.

## Plan Review

- [x] The selected worktree is the existing paired snapshot implementation worktree; no worktree recreation is needed.
- [x] The plan includes all three requested capabilities and the screenshot's existing command label.
- [x] Selection is treated as the test source scope, rather than silently mapping a file/folder selection to the whole project.
- [x] Debugging is explicitly delegated to the standard C++ debugger, not the integrated WinDbg Engine workflow.
- [x] Validation includes automated tests and a practical workflow-level check.
- [x] The approach leaves implementation details open until inspection verifies the current CMake and extension architecture.

Review outcome: approved for implementation. Inspection confirmed that the generated CMake project builds one standalone `ReCodePatchSnapshotTests.exe` beneath `build/bin/tests`. A module can contain more than one GoogleTest suite, so folder/file filtering must collect all suite declarations from the selected module files. Standard Windows C++ debugging uses VS Code's `cppvsdbg` type. The existing full workflow includes CTest, so focused commands will use an added configure/build-only workflow followed by a direct filtered executable launch. The plan includes a real CMake integration build and test run.

