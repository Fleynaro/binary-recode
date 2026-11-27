# Known No-Return Analyzer Fixture

This MSVC x64 PE exercises local catalog names and an imported IAT call under Ghidra's Non-Returning Functions - Known analyzer.

## Fixture cases

- abort and _abort cover exact and leading-underscore name normalization.
- returning_control is a negative control that must remain returning.
- exit_process_import_caller calls imported KERNEL32!ExitProcess through its IAT slot and contains observable code after the call. Ghidra keeps only a READ reference to the slot; the instruction remains COMPUTED_CALL, so the caller body retains its fall-through. The native Known/Discovered/Call-Fixup regression checks that this pointer-cell read does not become an EXTERNAL call edge or CALL_RETURN, even when the imported function is marked no-return.

## Files and navigation

- [test_non_returning_functions_known.cpp](test_non_returning_functions_known.cpp) defines and exports the local cases and imported-IAT caller.
- [build.bat](build.bat) builds the CRT-free fixture and links kernel32.lib for the real ExitProcess import.
- [run_ghidra.py](run_ghidra.py) reopens the program, enables only the Known analyzer, then extracts function flags and bookmarks.
- [test_non_returning_functions_known.exe](test_non_returning_functions_known.exe) is the generated PE input when available.
- [test_non_returning_functions_known.md](test_non_returning_functions_known.md) is the generated one-analyzer report.
- [../non_returning_functions_known_tests.cppm](../non_returning_functions_known_tests.cppm) includes the native IAT flow regression.
- [../README.md](../README.md) describes the analyzer test collection.

## Reproduction

Run build.bat from this directory. Start PyGhidra only through [../../../../scripts/run_ghidra_python.bat](../../../../scripts/run_ghidra_python.bat).

The test analyzer never executes this binary. The import exposes a Listing distinction: Ghidra records the IAT operand as READ, while the post-call instruction remains in the containing function body.
