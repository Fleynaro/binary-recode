# HYP-GRAPH-ID-01: semantic graph identity and producer provenance

The same function body can be exported by different native producer configurations. A CFG or DFG proposition is identified by its canonical graph content and exact mandatory owners; producer provenance remains on the supporting export recipe.

## Identity scenarios

| Scenario | Observed contract | Result |
|---|---|---|
| Repeat one exact body, CFG, DFG, and producer | Both proposition IDs remain stable | PASS |
| Reorder captured Varnodes while keeping their IDs | DFG values and export fingerprint remain stable | PASS |
| Change producer configuration only | CFG and DFG IDs remain stable; export provenance changes | PASS |
| Change native iop/fspec/memory-space pointer bits in High and raw Low P-Code only | DFG ID and export provenance remain stable; iop target is retained by stable operation ID | PASS |
| Add an unreferenced native iop pseudo-value | No dangling operation pointer enters durable DFG identity | PASS |
| Add an optional iop relation field without a target | Existing canonical DFG bytes and IDs remain unchanged | PASS |
| Change only raw/DFG evidence | CFG ID remains stable and DFG ID changes | PASS |

## Compatibility and corruption checks

| Check | Expected | Result |
|---|---|---|
| Historical shared CFG/DFG export fingerprint | Decodes and validates | PASS |
| Forged CFG or DFG content fingerprint | Rejected against canonical rows | PASS |

## Interpretation

Graph IDs distinguish changed graph propositions while ignoring producer-only variation and native process-pointer noise. The producer-qualified export fingerprint remains distinct so independent supporting analyses remain visible. Historical records are read through their shared fingerprint and are not rewritten or deleted by this identity change.
