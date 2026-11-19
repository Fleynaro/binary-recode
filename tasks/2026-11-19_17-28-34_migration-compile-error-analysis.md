# Migration Materialized Compile Error Analysis

## Task Statement

Prepare a detailed English Markdown report covering every compiler error in the latest full materialized-source build for the migration project. Group diagnostics by root cause. For each group, identify every affected function, show the relevant generated C++ code, compare it with the Ghidra oracle where available, and propose a precise, general fix. The report must discuss compiler errors only and distinguish confirmed causes from hypotheses.

The requested analysis is based on the latest captured full build of the migration profile, which selected all 1,211 source/header artifacts. This is an investigation and proposal task; no source or generated artifact is changed as part of it.

## Execution Timeline

- 2026-11-19 17:28 UTC — Started the report and identified the latest full materialized-source build log and the active migration project.
- 2026-11-19 17:29 UTC — Counted all compiler diagnostics, inspected the six affected generated function sources and their declarations, and compared the failing expressions with the corresponding Ghidra reports.
- 2026-11-19 17:33 UTC — Completed the grouped error inventory and type-based fix proposals.

## Implementation Details

### Build evidence

- The last migration artifact build selected **1,211** `.cpp` and `.h` artifacts in `all` mode and failed during the C++ compile.
- Captured compiler log: `%TEMP%/migration-materialized-typed-imports2.log`.
- The log contains **10 MSVC error diagnostics across six functions**, reducible to **five root-cause groups**. Four diagnostics repeat one malformed vftable qualification across two functions.
- Generated function snippets below are copied from that build's `recode/functions/FUN_.../FUN_....cpp` outputs. Those files are under a temporary migration workspace, so the relevant code is reproduced inline rather than linked as a durable repository artifact.
- Oracle comparisons link to the checked-in Ghidra reports. Oracle output is evidence for the intended expression, not proof that C-like output is directly valid C++.

### Group 1 — Pointer assigned to a wrapper instead of its pointer field

**Compiler diagnostic:** `C2679`, `FUN_140003E08.cpp:81` — assignment has a right operand of type `uint1*`, but the left operand is the wrapper type `__crt_state_management::dual_state_global_unsigned_char__`.

Generated ReCode source:

```cpp
__crt_state_management::dual_state_global_unsigned_char__ _Var4;
// ...
if (_mbcasemap._value[0] != 0) {
  _Var4 = static_cast<uint1*>(static_cast<void *>(_mbcasemap._value[0]));
```

The generated wrapper declaration is:

```cpp
struct dual_state_global_unsigned_char__ {
    uint1 *_value[1];
};
```

The Ghidra oracle declares the corresponding local as `dual_state_global<unsigned_char_*> dVar7` and assigns its pointer field:

```c
dVar7._value[0] = _mbcasemap._value[0];
```

**Evidence:** [FUN_140003E08 Ghidra report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003E08.md), around decompiled body lines 1248–1249.

**Proposed fix:** preserve the selected `_value[0]` field on the destination when the recovered target is the element of a one-element wrapper. The corresponding C++ shape is `_Var4._value[0] = _mbcasemap._value[0];`; casting a pointer cannot make it assignable to the containing wrapper. Decide this from the recovered destination field/type and source expression type, not from local or global names. Inspect the high-Pcode and Clang mapping to determine whether the field selection was lost in decompiler output or in the materialization rewrite. Add a regression that checks both this pointer-field store and that a legitimate whole-wrapper copy, such as `_Var4 = _mbctype`, remains a whole-wrapper copy.

### Group 2 — Scalar wrapper-field read is incorrectly cast to the aggregate type

**Compiler diagnostics:** `C2440`, one each in `FUN_1400053B0.cpp:10` and `FUN_1400053C0.cpp:23` — a scalar `long` is cast to `__crt_state_management::dual_state_global_long_`.

Generated ReCode source in `_query_new_mode`:

```cpp
return (long)static_cast<long>(reinterpret_cast<uint8>
    ((__crt_state_management::dual_state_global_long_)
     __acrt_global_new_mode._value[0]));
```

Generated ReCode source in `_set_new_mode` has the same invalid aggregate conversion before assigning the local:

```cpp
_Var1 = (__crt_state_management::dual_state_global_long_)
        static_cast<long>(reinterpret_cast<uint8>
            ((__crt_state_management::dual_state_global_long_)
             __acrt_global_new_mode._value[0]));
```

The Ghidra oracle for `_query_new_mode` uses the scalar field directly:

```c
return (int)__acrt_global_new_mode._value[0];
```

For `_set_new_mode`, the oracle also assigns the scalar field to the local wrapper's element:

```c
dVar1._value[0] = __acrt_global_new_mode._value[0];
```

**Evidence:** [FUN_1400053B0 Ghidra report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400053B0.md) and [FUN_1400053C0 Ghidra report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400053C0.md).

**Proposed fix:** when an operand already selects scalar storage such as `_value[0]`, keep that selected field's type through cast planning. Do not re-wrap it as its containing aggregate. Assign to the corresponding local scalar field (`_Var1._value[0]`) or keep the scalar expression at a scalar return/conversion boundary. For arithmetic source and target types, use ordinary C++ integral conversion, or `static_cast` only when an explicit narrowing conversion is needed; `reinterpret_cast` is not valid here. Base the decision on the selected field expression's type, not the global symbol's enclosing wrapper type. A regression should cover one-element wrappers with both integer and pointer elements.

### Group 3 — C-style array casts remain in scalar stores and are invalid C++

**Compiler diagnostics:** two `C2440` diagnostics in `FUN_1400053C0.cpp`, at lines 20 and 31 — cannot assign `long[1]` to `long`.

Generated ReCode source:

```cpp
_Var3._value[0] = (long [1])(long [1])param_1;
// ... error path
_Var1._value[0] = (long [1])(long [1])-1;
```

The Ghidra oracle contains the same C-oriented array-cast spellings:

```c
__acrt_global_new_mode._value[0] = (long [1])(long [1])param_1;
// ...
dVar1._value[0] = (long [1])(long [1])-1;
```

**Evidence:** [FUN_1400053C0 Ghidra report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400053C0.md), around lines 177–185.

**Cause assessment:** the oracle confirms that these casts come from the C-like decompiler output. The C++ compiler error is that an array type cannot be a cast target or assigned as a scalar value. This is a C-to-C++ materialization compatibility issue; it does not justify changing the recovered wrapper layout.

**Proposed fix:** in the narrow context where an array-cast expression feeds a scalar lvalue, lower the cast to the element's scalar type. The intended C++ form here is `_Var3._value[0] = static_cast<long>(param_1);` (or simply `_Var3._value[0] = param_1;`) and `_Var1._value[0] = -1;`. Use parsed expression/type structure and the target lvalue type. Do not globally delete array casts or rewrite unrelated expressions. Add positive tests for one-element wrapper stores and negative tests for true arrays and expressions that require array decay/address semantics.

### Group 4 — Vftable reference repeats a namespace path relative to the current scope

**Compiler diagnostics:** four `C3083` diagnostics: two in `FUN_1400081F0.cpp:12` and two in `FUN_140008204.cpp:14`. MSVC rejects `std_` and `exception` as namespace/type components in the emitted name.

Generated ReCode source in both functions:

```cpp
*(void_t* **)this_ = exception::std_::exception::vftable;
```

The Ghidra oracle uses:

```c
*(undefined ***)this = &exception::_vftable_;
```

In the generated source, the function is already defined inside `std_::bad_exception`. The global header declares the corresponding ReCode vftable as `std_::exception::vftable`. The current expression therefore appears to combine the current relative namespace with an already-qualified path.

**Evidence:** [FUN_1400081F0 Ghidra report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400081F0.md), [FUN_140008204 Ghidra report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008204.md), and the generated declaration in `globals/default.h` from the captured migration project.

**Proposed fix:** resolve the referenced data symbol to its canonical namespace and emit a qualification that is valid from the current lexical scope. For the generated declaration, the direct C++ name is `::std_::exception::vftable`. More generally, do not concatenate a namespace path onto a name that already carries a qualified path; emit an absolute or otherwise unambiguous C++ qualification after considering the current scope. Base this on symbol identity/address and namespace metadata, not on `vftable`, `exception`, or the two affected function names. Add tests for an already-qualified symbol name paired with a separate namespace field, and for references from a nested namespace.

### Group 5 — `reinterpret_cast` is emitted for an integral assignment

**Compiler diagnostic:** `C2440`, `FUN_140008D50.cpp:48` — invalid `reinterpret_cast` from `ulong64` to `uint8`.

Generated ReCode source:

```cpp
GS_ContextRecord.Rcx = reinterpret_cast<uint8>(auStackX_8[0]);
```

Ghidra emits the direct assignment:

```c
GS_ContextRecord.Rcx = auStackX_8[0];
```

Both expressions are integral values. C++ permits the ordinary arithmetic conversion between integral types; `reinterpret_cast` cannot express this conversion.

**Evidence:** [FUN_140008D50 Ghidra report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008D50.md), around line 583.

**Proposed fix:** restrict `reinterpret_cast` insertion to conversions that require pointer reinterpretation. For arithmetic-to-arithmetic conversions, preserve the Ghidra expression if it compiles, or use `static_cast` only where the destination width/sign warrants an explicit conversion. Determine this from the recovered source and destination type categories, never from identifier/API names. Add focused tests for same-width integer assignment, narrowing integral assignment, object-pointer conversion, and pointer/integer conversion.

### Complete compiler-error inventory

| # | Function | Location | Diagnostic | Group |
|---:|---|---:|---|---:|
| 1 | `FUN_140003E08` | 81 | C2679: wrapper assignment from `uint1*` | 1 |
| 2 | `FUN_1400053B0` | 10 | C2440: scalar cast to wrapper | 2 |
| 3 | `FUN_1400053C0` | 20 | C2440: `long[1]` assigned to `long` | 3 |
| 4 | `FUN_1400053C0` | 23 | C2440: scalar cast to wrapper | 2 |
| 5 | `FUN_1400053C0` | 31 | C2440: `long[1]` assigned to `long` | 3 |
| 6 | `FUN_1400081F0` | 12 | C3083: invalid `std_` namespace component | 4 |
| 7 | `FUN_1400081F0` | 12 | C3083: invalid `exception` namespace component | 4 |
| 8 | `FUN_140008204` | 14 | C3083: invalid `std_` namespace component | 4 |
| 9 | `FUN_140008204` | 14 | C3083: invalid `exception` namespace component | 4 |
| 10 | `FUN_140008D50` | 48 | C2440: integral-to-integral `reinterpret_cast` | 5 |

## Problems and Resolutions

- The compiler log repeats warnings and MSBuild context around the errors. Filtering only `error C<number>` lines established the exact count of ten diagnostics. Warnings are excluded because this report is limited to errors.
- The generated migration files are under a temporary directory. To keep the report durable and avoid machine-specific paths, relevant code is reproduced inline; Ghidra oracle reports use repository-relative links.
- This report proposes fixes only. It does not claim that any compiler error has been fixed or that the artifact build succeeds.

## Validation

- Inspected `%TEMP%/migration-materialized-typed-imports2.log`; PowerShell counted exactly **10** matches for `error C[0-9]+:`.
- Confirmed the build log selected 1,211 source/header files and reported materialized source selection mode `all`.
- Cross-checked all six affected functions against the generated `.cpp` files in the migration project.
- Compared each affected expression with the corresponding Ghidra oracle report under `tests/ghidra_analysis_oracle/data/report/analyzers_integration/`.
- No build, test suite, report regeneration, or generated-source mutation was run for this investigation-only task.

## Performance and Process Reflection

- Investigation took about five minutes wall-clock from 17:28 UTC to completion, estimated from command timestamps. No long-running build or test was started.
- Time was spent reading the compiler log, inspecting six generated functions and their type/global declarations, and comparing the relevant expressions with Ghidra output. There were no test/build waits or retries.
- Read-only inspections were batched by diagnostics, generated source, type declarations, and oracle reports to reduce repeated navigation.
- A later implementation pass can use the five groups and ten-line inventory to add one focused regression per root cause before making code changes, then run the all-artifact compiler once after those focused checks pass.

## Final Outcome

- Documented all 10 compiler errors across six functions, grouped into five causes.
- Included failing code, Ghidra comparisons, and targeted fix proposals for every group.
- No source fixes were made because this request asked for the error report and proposed resolutions. The full artifact build remains failed until a later implementation task applies and validates fixes.
