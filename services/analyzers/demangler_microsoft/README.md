# Microsoft Demangler

The analyzer follows Ghidra's one-time `BYTE_ANALYZER` contract at priority 897. Its native descriptor listens only to
initial loaded-memory/external events, then scans existing symbols/functions once; later function-name mutations do
not reschedule an all-symbol pass. Shared one-time manager state persists through phase-cache restoration.

[`src/demangler_microsoft.cppm`](src/demangler_microsoft.cppm) contains the analyzer and a reusable
native parser for a subset of Microsoft decorated names. It handles nested scopes,
constructors/destructors, vftable names, selected overloaded operators, primitive template arguments in names,
supported nested UDT template arguments and complex argument back-references in type productions, primitive and
compound types, pointers/references, Ghidra's calling-convention code map, and static/member functions. Non-static
members encoded as `__cdecl` are normalized to `__thiscall`, matching Ghidra's post-parse rule. Supported global-data
productions consume a bounded CV suffix and expose their qualified type; known scalar widths include Microsoft
signed/unsigned `__int64`, while aggregate layouts stay pending.
An exhausted type cursor is not an implicit `void`: Microsoft uses the explicit `X` code for void, so a dangling
reference/pointer type argument after a nested template is rejected instead of consuming a following data CV code.
For global data, the variable CV suffix is reached only after the complete outer template production.
The analyzer processes native listing symbols as well as PE exports, and it attempts to disassemble/create
an executable function when a decorated function symbol has no function object yet.
The direct type API reuses the supported type-production parser for primitive, pointer/reference, and simple
RTTI-style tagged UDT types, matching Ghidra's `demangleType()` output for those forms. The full Ghidra type grammar
remains outside the native parser's bounded subset. Enum `W` productions consume the underlying-type code before
the qualified name. Qualified-name parsing follows Ghidra's fragment/qualification state for supported UDT and
template names, including a last component or final single-`@` delimiter that reaches end-of-input.
Encoded anonymous namespaces use Ghidra's default canonical `_anon_XXXXXXXX` form; the public
`MicrosoftDemanglerOptions` can select the generic anonymous-namespace spelling, retain UDT tags
on template/function argument types, and allow trailing text after a complete supported function, data, or type
production; trailing-text rejection is the default. The analyzer also preserves Ghidra's default-source filter and
imported/user signature priority through the shared symbol model.
Demangled aliases from secondary symbols preserve the function's primary name, matching Ghidra's `isPrimary` handling
and preventing same-address Function ID labels from causing repeated name-change callbacks.
For an existing primary exported function, the analyzer can replace that function's exact imported decorated label
with the parsed name when no imported/user signature blocks Ghidra-style demangling; unrelated imported/user names
and their signatures remain protected.
After Function ID analysis, decorated labels are read from the Function ID symbol's visible-name field, while the
original pre-FID function name remains provenance. This lets the later Demangler pass produce the readable primary
name, matching Ghidra's symbol-table traversal order.
Vftable parsing accepts the Java-tested simple suffix and the anonymous-namespace owner-backreference suffix, and
rejects missing or unrelated suffix text; the full vftable qualifier grammar is still pending.
Non-static member parsing consumes this-pointer qualifiers before the convention and signature, including the
original Ghidra MFC vector and Ghidra's cdecl-to-thiscall normalization for non-static members. Context-sensitive
C-style function parsing accepts architecture width and exact function-at-address state through
`MicrosoftDemanglerContext`; its default `FUNCTION_IF_EXISTS` interpretation does not guess when either required
fact is unavailable. The current C-style fragment parser is ASCII-only. Persistent analyzer options for the C-style
interpretation and known-pattern flag remain a shared configuration follow-up. C-style function application changes
only the convention while retaining the current return type, parameters, variadic/commit state, signature source,
and PDB type index. A changed convention invalidates cached parameter-analysis completion because it depends on the
ABI. Native analysis still couples this mutation to
its whole-signature option because the separate Ghidra `applyCallingConvention` option is not yet mapped into shared
configuration.

Focused parser and PE tests are in [`tests/demangler_microsoft_tests.cppm`](tests/demangler_microsoft_tests.cppm),
including C-style architecture/interpretation cases, strict/permissive data and type tails, and 64-bit data widths;
the original PyGhidra evidence is under [`tests/data/`](tests/data/). Build configuration is local to
[`CMakeLists.txt`](CMakeLists.txt), and exact source mapping is in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
