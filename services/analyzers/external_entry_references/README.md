# External Entry References

This module ports `ExternalEntryFunctionAnalyzer` in [`src/external_entry_references.cppm`](src/external_entry_references.cppm).
It consumes external-entry seeds populated by [`../../pe_loader/`](../../pe_loader/) and already-decoded
instructions from [`../shared/`](../shared/), then creates functions through `AnalysisContext::create_function`.
It honors the scheduled event addresses and never disassembles an entry on its own. Callers can register non-export seeds with `AnalysisContext::add_external_entry()`.

Focused structural tests cover event scope, undecoded/data-only entries, caller-added non-export seeds, fall-through and existing-function guards in
[`tests/external_entry_references_tests.cppm`](tests/external_entry_references_tests.cppm);
the saved PE evidence is under [`tests/data/`](tests/data/). Build registration is local to
[`CMakeLists.txt`](CMakeLists.txt), and port boundaries are in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
