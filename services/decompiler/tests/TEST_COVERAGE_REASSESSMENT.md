# Decompiler Test Coverage Reassessment

## Conclusion

The decompiler suite has substantial focused coverage, but it does not cover every important public path. Three medium-priority test additions would reduce the clearest regression risks. The rest of the upstream XML corpus should not be copied mechanically: many fixtures require processor contexts, database mappings, or legacy commands that the current provider boundary does not expose.

## Recommended Tests, Ranked

### 1. Expand provider validation boundary tests — Medium

The frontend validates provider p-code arity and storage before native emission. Current negative tests cover invalid body range, instruction address overflow, invalid opcode, and one malformed `BRANCH` with zero inputs. They do not cover the other arity classes or malformed storage cases.

Add table-driven cases for representative exact-arity operations, minimum/variable-tail operations, canonical and legacy `LOAD`/`STORE` operands, and invalid storage (zero size, unknown space, and address-range overflow). Assert clear provider errors and retain valid neighboring cases. This guards the boundary before malformed operands can reach native indexing.

References: [`validate_storage` and `validate_instruction`](../src/decompiler_impl.cppm#L63), [`validate_provider_pcode_arity`](../src/decompiler_impl.cppm#L164), [`provider_contract_tests.cppm`](provider_contract_tests.cppm#L98), and existing frontend negatives in [`decompiler_integration_tests.cppm`](decompiler_integration_tests.cppm#L46).

### 2. Decompile a real non-x86 function end to end — Medium

The architecture smoke test decodes real ARM32 and x86-32 instructions, then constructs a `Decompiler`; it does not call `decompile`. The multi-instruction native examples use the x86-64 SLA. MIPS, PPC, and AArch64 ABI storage have lower-level tests, but no real non-x86 function currently traverses the full analysis pipeline.

Use the repository's ARM32 SLA for a small bounded function that returns a known value. Assert its decoded p-code and the native return result. Add AArch64 when a project-owned compiled SLA fixture is available.

References: [`architecture_cases`](decompiler_architecture_tests.cppm#L201), [`DecodesLocalSlas`](decompiler_architecture_tests.cppm#L294), and x86-64 end-to-end examples in [`decompiler_integration_tests.cppm`](decompiler_integration_tests.cppm#L170).

### 3. Exercise signature generation — Medium

`FunctionDescription.generate_signature` is an opt-in public path, but no test sets it. That path switches to the native normalize action, runs `GraphSigManager`, restores the prior action, rebuilds analysis, and returns signature features and hashes. Because the option defaults to false, the existing suite never reaches it.

Add a deterministic small-function fixture and check a reference-backed feature vector and overall hash, direct call addresses, and unchanged ordinary C output when signature generation is enabled. Also assert that signature results remain empty/default when the option is disabled.

References: [`FunctionDescription`](../src/decompiler.cppm#L527), [`GraphSigManager`](../src/signature.cppm#L228), and the signature branch in [`decompiler_impl.cppm`](../src/decompiler_impl.cppm#L2743).

### 4. Add CLI direct-mode checks — Low

CTest currently registers only `decompiler_cli --help`. Add one successful direct decompilation using a repository-owned SLA fixture and representative failures for malformed hex, missing required options, and invalid function ranges.

References: [`parse_options`](../cli/decompiler_cli.cppm#L277), [`run_direct`](../cli/decompiler_cli.cppm#L859), and [`decompiler_cli_help`](../CMakeLists.txt#L86).

## What Is Already Covered Well

- Multi-precision integer and floating-point formats/operations, including NaNs, subnormals, infinities, precision, and rounding.
- Circle-range operations with an element-enumeration oracle.
- Packed/XML marshaling, native type parsing, function-prototype and parameter-storage algorithms across multiple ABI and endian models.
- Provider metadata, non-default memory-space forwarding, malformed p-code, and bidirectional provenance.
- Many x86-64 end-to-end paths and embedded-byte XML-derived tests. Tests do not read XML at runtime.

## Upstream XML Coverage Limits

The upstream inventory has 89 XML files and 733 `<stringmatch>` elements. The manifest maps 52 files to semantic tests and marks 37 as not portable; those 37 files contain 188 source matches. These are inventory counts, not asserted-match counts: the manifest links files to tests, not individual XML checks to assertions. For example, `longdouble.xml` is mapped to a core test while its documentation explicitly leaves all 15 original checks unresolved.

This means the XML corpus is not fully covered. It does not mean every remaining case needs a synthetic test: many depend on XML-only commands, processor SLAs, or database/global mappings. Add cases when their behavior is supported by the provider boundary and relevant to a target architecture.

## Review Scope and Validation

This reassessment inspected the test inventory and CTest registration, the provider validation and signature paths, architecture smoke coverage, and the XML manifest. It did not perform a line-by-line review of every native algorithm or every XML match, and it did not run a code-coverage tool, build, or tests. The detailed findings, assumptions, validation record, and remaining risks are in [`REVIEW_REPORT.md`](REVIEW_REPORT.md#decompiler-test-coverage-reassessment-2026-09-27).
