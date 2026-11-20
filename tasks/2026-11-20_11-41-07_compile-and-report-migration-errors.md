# Migration Artifact Compile Diagnostics

## Task Statement

Compile every materialized function artifact in the active `dev:extension:migration` profile. Group all compiler errors by root cause, identify every affected function and artifact, and provide a detailed English Markdown report describing the diagnostic, representative source context, evidence, and a general fix direction. Reuse the running migration profile and completed decompilation where possible. Do not expand this task into unrelated implementation phases.

## Execution Timeline

- 2026-11-20 11:41 UTC — Started this focused compile and diagnostic-report task. The prior session had relaunched a migration profile and queued full decompilation.
- 2026-11-20 11:42 UTC — `rpc-agent.bat discover` found the live migration backend. `taskQueue/status` confirmed the current run completed all 355/355 eligible jobs for 356 indexed functions, with zero failed, pending, retry, or running jobs.
- 2026-11-20 11:43 UTC — Confirmed the generated source manifest selects `mode: all` and `includeAllHeaders: true`; the source tree contains 1,309 selected function/type/global artifacts. Ran the full materialized-source target once. It failed with MSVC exit code 1 in 21 unique source locations (26 raw diagnostic records, including repeated header diagnostics).
- 2026-11-20 11:44 UTC — Compared each failing source group against its Ghidra report, identified two independent root causes, and completed this report.

## Implementation Details

No implementation changes were made for this report-only task. The compile used the current generated migration artifacts and the project manifest at `sdk/patch/materialized_sources.json.in`.

The 1,309 selected files break down as follows:

| Artifact kind | `.cpp` | `.h` | Total |
| --- | ---: | ---: | ---: |
| Function artifacts | 356 | 356 | 712 |
| Type artifacts | 0 | 596 | 596 |
| Global artifacts | 0 | 1 | 1 |
| **Total** | **356** | **953** | **1,309** |

The build produced 26 MSVC error records, representing 21 distinct `(file, line, code, message)` locations. Five are duplicate diagnostics for malformed lambda headers, repeated when the header is parsed directly and when included by its `.cpp`. These errors reduce to two root causes:

### Group 1 — Lambda operators use a namespace as the `this` object type

**Affected functions:**

- [`FUN_140003044`](../tests/integration/reports/native-function-report-generation/FUN_140003044.md) — operator body/header fails.
- [`FUN_14000300C`](../tests/integration/reports/native-function-report-generation/FUN_14000300C.md) — its call to the first operator fails as a cascade.
- [`FUN_1400050C4`](../tests/integration/reports/native-function-report-generation/FUN_1400050C4.md) — operator body/header fails.
- [`FUN_140005088`](../tests/integration/reports/native-function-report-generation/FUN_140005088.md) — its call to the second operator fails as a cascade.

**Representative generated declarations and call sites:**

```cpp
// In namespace _lambda_6e4b09c48022b2350581041d5f6b0c4c:
void_t __thiscall operator__(
    _lambda_6e4b09c48022b2350581041d5f6b0c4c * this_);

// Caller in FUN_14000300C:
::_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(param_2);
```

The namespace and the guessed class spelling have the same leaf name, but no usable receiver class exists for this operator. C++ parses the receiver as a namespace, which causes the header errors `C2182`, `C2882`, and `C2065`; the malformed definition then produces `C2374`, `C2086`, `C2143`, and `C2447`. The dependent call sites produce `C2064` because the target declaration never became a valid function.

Ghidra explicitly reports `void * this` for both lambda operators: [`FUN_140003044` oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003044.md) and [`FUN_1400050C4` oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400050C4.md). The other two affected functions' oracle signatures show the enclosing callable and lambda argument types: [`FUN_14000300C` oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000300C.md) and [`FUN_140005088` oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005088.md).

**Recommended general fix:** use a typed receiver only when type recovery resolves an actual structure/union receiver descriptor. When the owner namespace has no corresponding aggregate, preserve the ABI receiver as `void *`. Do not synthesize a class from the function namespace: namespaces are not proof of a C++ class. This matches the oracle and allows the object pointers passed by the caller to convert to `void *`. Then verify that the emitted calling-convention spelling is accepted for the generated declaration and that these four functions compile together.

**Unique diagnostics in this group:** 20 locations across the four artifacts above. The raw log repeats five header diagnostics; those duplicates are not separate defects.

| Function artifact | Distinct failing artifacts and MSVC codes |
| --- | --- |
| `FUN_140003044` | `.h`: C2182, C2882, C2065; `.cpp`: C2182, C2374, C2086, C2882, C2065, C2143, C2447 |
| `FUN_14000300C` | `.cpp`: C2064 at its call to the invalid operator declaration |
| `FUN_1400050C4` | `.h`: C2882, C2065; `.cpp`: C2374, C2086, C2882, C2065, C2143, C2447 |
| `FUN_140005088` | `.cpp`: C2064 at its call to the invalid operator declaration |

### Group 2 — C-style enum constant is unqualified in generated C++

**Affected function:** [`FUN_1400058E0`](../tests/integration/reports/native-function-report-generation/FUN_1400058E0.md).

**Compiler diagnostic:** one `C2065`, `updated_via_ptd` undeclared, at the assignment:

```cpp
this_->_locale_status =
    static_cast<::crt::cached_ptd_host::locale_status>(updated_via_ptd);
```

The generated type header declares `locale_status` as a scoped enum class in `crt::cached_ptd_host`; its enumerator is `updated_via_ptd`. Ghidra's C oracle leaves the enumerator unqualified, which is valid in its C-like output: [`FUN_1400058E0` oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400058E0.md). In C++, the `enum class` member must be qualified.

**Recommended general fix:** make enum-constant rendering aware of the recovered target enum type and emit `::crt::cached_ptd_host::locale_status::updated_via_ptd` (or an equivalent type-qualified spelling). Apply this only when the identifier resolves to a scoped-enum member; leave ordinary variables, unscoped enumerators, and unresolved names unchanged. This keeps the source aligned with Ghidra except for the minimum C++ syntax adaptation.

**Unique diagnostics in this group:** 1.

### Compiler diagnostic summary

| MSVC code | Raw records | Distinct locations | Root cause |
| --- | ---: | ---: | --- |
| C2064 | 2 | 2 | Calls to the two malformed lambda operator declarations (cascade) |
| C2065 | 7 | 5 | Four lambda receiver/parameter cascades; one scoped enum constant |
| C2086 | 2 | 2 | Malformed lambda definitions parsed as conflicting declarations |
| C2143 | 2 | 2 | Parser cascades after malformed lambda declarations |
| C2182 | 3 | 2 | Malformed lambda operator return/declarator parse |
| C2374 | 2 | 2 | Malformed lambda definitions parsed as repeated initialization |
| C2447 | 2 | 2 | Parser cascades at lambda function bodies |
| C2882 | 6 | 4 | Namespace identifier used where a receiver type/expression is expected |
| **Total** | **26** | **21** | **2 independent causes** |

`C2064`, the downstream parser errors, and the repeated included-header records should not be treated as independent fixes. Fixing the receiver type should remove the lambda declaration cascades and both call-site errors; qualifying the enum member addresses the remaining independent error.

## Problems and Resolutions

No source was changed. The report records recommended fix locations and evidence; it does not claim the fixes have been applied or validated.

## Validation

**Migration/decompilation state:** the live profile reported 356 indexed functions, 355/355 eligible functions completed, `failed: 0`, and zero pending/running/retry jobs.

**Compile command:** from the profile's generated `recode/build` directory, ran `build_materialized_sources.bat`. That script configures `ReCodeMaterializedSources` from the generated source tree and builds it in Release with four parallel jobs. Result: exit code 1 after approximately 22 seconds.

**Coverage:** manifest mode was `all` with `includeAllHeaders: true`; all 1,309 materialized `.cpp`/`.h` artifacts were selected. The 356 function `.cpp` files were all part of the target.

**Result:** 26 raw MSVC error records, 21 unique locations, five affected function artifacts, and two root causes as grouped above. No executable was produced by this run. The compiler log was captured to a temporary file for analysis; the report retains the actionable excerpts and grouping.

The build also emitted warnings (`MSB8029` for intermediate/output folders under the operating-system temporary directory, `C4359` for recovered alignment annotations, and `C4700` for uninitialized register locals in other functions). They did not cause this build failure and are excluded from the compiler-error count above.

## Performance and Process Reflection

The report task took about four minutes wall-clock from 11:41 to 11:45 UTC. One full materialized-artifact build was run (about 22 seconds); no retry was needed. RPC discovery/status checks completed in under one second each. Diagnostic extraction and Ghidra comparison took about two minutes. No tests or implementation builds were added because this request asks for an error report rather than fixes. A subsequent fix task should address the two root causes, then rerun the full artifact build once.

## Final Outcome

Completed the requested full artifact compile and wrote the two-root-cause report with affected functions, representative generated code, compiler-code counts, Ghidra comparisons, and focused fix recommendations. The materialized executable did not build. Both fixes remain follow-up implementation work; no source changes or commits were made as part of this report task.
