# Microsoft Demangler

[`src/demangler_microsoft.cppm`](src/demangler_microsoft.cppm) contains the analyzer and a reusable
native parser for a subset of Microsoft decorated names. It handles nested scopes,
constructors/destructors, vftable names, selected overloaded operators, primitive template
arguments in names, supported nested UDT template arguments and complex argument back-references in type productions, primitive and compound types,
pointers/references, Ghidra's calling-convention code map,
static/member functions, and complex-parameter back references. Supported data productions expose
their recovered type on the parsed symbol; the analyzer commits known scalar and pointer widths for
global data symbols, while aggregate layouts stay pending.
The analyzer processes native listing symbols as well as PE exports, and it attempts to disassemble/create
an executable function when a decorated function symbol has no function object yet.
The direct parser API also decodes simple RTTI-style tagged UDT names, matching
Ghidra's `demangleType()` output for struct, class, union, and enum scopes.
Encoded anonymous namespaces use Ghidra's default canonical `_anon_XXXXXXXX` form; the public
`MicrosoftDemanglerOptions` can select the generic anonymous-namespace spelling, retain UDT tags
on template/function argument types, and allow trailing text after supported function encodings;
trailing-text rejection is the default. The analyzer also preserves Ghidra's default-source filter and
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
Non-static member parsing consumes this-pointer qualifiers before
the convention and signature, including the original Ghidra MFC vector.

Focused parser and PE tests are in [`tests/demangler_microsoft_tests.cppm`](tests/demangler_microsoft_tests.cppm);
the original PyGhidra evidence is under [`tests/data/`](tests/data/). Build configuration is local to
[`CMakeLists.txt`](CMakeLists.txt), and exact source mapping is in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
