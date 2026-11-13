# Mermaid Report Validation

This test-only tool parses every Mermaid fenced block in generated and checked-in class-recovery reports with the
pinned Mermaid parser. It catches syntax errors that full-text Markdown golden comparison cannot detect.

## Files and dependencies

- [validate_mermaid_reports.mjs](validate_mermaid_reports.mjs) recursively reads Markdown roots and validates each
  `mermaid` code fence without rendering or opening a browser.
- [package.json](package.json) pins Mermaid `11.12.2` and jsdom `26.1.0`; jsdom supplies the browser DOM that
  Mermaid's sanitizer expects during headless parsing.
- [package-lock.json](package-lock.json) locks the complete npm dependency graph.
- Parent [test directory](../README.md) owns the C++ integration suite and report snapshots; parent
  [service](../../README.md) documents the semantic model and build mode.
- The owning CMake test registration is in [CMakeLists.txt](../CMakeLists.txt). It is enabled when Node.js and this
  pinned local dependency are present.

## Run

From this directory, run `npm ci`, then run the validator with the generated and checked-in report roots:

```powershell
npm ci
node .\validate_mermaid_reports.mjs `
  ..\..\..\..\build\test-reports\class_recovery `
  ..\reports `
  ..\..\..\global_dfg\tests\reports `
  ..\..\..\global_dfg\tests\simple_class_recovery\reports
```

The `class_recovery_mermaid_validation` CTest test uses the same roots and depends on the report-generating
`class_recovery_tests` test. The repository build wrapper includes it automatically when the local npm dependency is
installed.
