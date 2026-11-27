# Ghidra Port Evidence

Original source paths below are relative to `GHIDRA_SOURCE_DIR`.

- Analyzer base: `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AbstractDemanglerAnalyzer.java`.
- Function symbol application: `Ghidra/Features/Base/src/main/java/ghidra/app/util/demangler/DemangledFunction.java#applyTo()`.
- Function ID label application: `Ghidra/Features/FunctionID/src/main/java/ghidra/feature/fid/cmd/ApplyFidEntriesCommand.java#addFunctionLabel()`.
- Microsoft output defaults: `Ghidra/Features/MicrosoftDemangler/src/main/java/ghidra/app/util/demangler/microsoft/MicrosoftDemanglerOptions.java`.
- Microsoft context/dispatch: `Ghidra/Features/MicrosoftDemangler/src/main/java/ghidra/app/util/demangler/microsoft/MicrosoftMangledContext.java#shouldInterpretAsFunction()` and `MsCInterpretation.java`.
- Microsoft C-style conversion, member convention normalization, and data-type mapping:
  `Ghidra/Features/MicrosoftDemangler/src/main/java/ghidra/app/util/demangler/microsoft/MicrosoftDemanglerUtil.java#processObjectCFunction()`/`processFunction()`/`processDataType()`.
- C-style grammar: `Ghidra/Features/MicrosoftDmang/src/main/java/mdemangler/object/MDObjectC.java`.
- Data type and global-variable modifiers: `Ghidra/Features/MicrosoftDmang/src/main/java/mdemangler/datatype/MDDataTypeParser.java`,
  `Ghidra/Features/MicrosoftDmang/src/main/java/mdemangler/typeinfo/MDVariableInfo.java`, and
  `Ghidra/Features/MicrosoftDmang/src/main/java/mdemangler/datatype/modifier/MDCVMod.java`.
- Enum base-code parsing: `Ghidra/Features/MicrosoftDmang/src/main/java/mdemangler/datatype/complex/MDEnumType.java`.
- Qualified-name termination: `Ghidra/Features/MicrosoftDmang/src/main/java/mdemangler/naming/MDQualifiedName.java`,
  `MDQualification.java`, and `MDFragmentName.java`; strict remaining-character validation is in
  `Ghidra/Features/MicrosoftDmang/src/main/java/mdemangler/MDMang.java#demangleType()`.
- Microsoft parser package: `Ghidra/Features/MicrosoftDemangler/src/main/java/ghidra/app/util/demangler/microsoft/`.
- Anonymous namespace canonicalization: `Ghidra/Features/MicrosoftDmang/src/main/java/mdemangler/MDMangUtils.java#createStandardAnonymousNamespaceNode()`.
- Operator-name grammar: `Ghidra/Features/MicrosoftDmang/src/main/java/mdemangler/naming/MDSpecialName.java`.
- Upstream operator vectors: `Ghidra/Features/MicrosoftDmang/src/test/java/mdemangler/MDMangBaseTest.java`,
  including `??HFoo@@QAE?AV0@H@Z` and `??HFoo@@QAE?AV0@V0@@Z`.
- Upstream nested-template argument back-reference vector:
  `Ghidra/Features/MicrosoftDmang/src/test/java/mdemangler/MDMangExtraTest.java#testDemangleNameWithComplexTagInTemplateArgumentsWithBackRef`.
- Upstream anonymous-vftable owner-backreference vector:
  `Ghidra/Features/MicrosoftDemangler/src/test/java/ghidra/app/util/demangler/microsoft/MicrosoftDemanglerExtraTest.java#testVxTableAnonymousNsInOwnerAndBackref`.
- Public demangle-type contract: `Ghidra/Features/MicrosoftDemangler/src/main/java/ghidra/app/util/demangler/microsoft/MicrosoftDemangler.java#demangleType()`;
  its UDT vector is in `Ghidra/Features/MicrosoftDemangler/src/test/java/ghidra/app/util/demangler/microsoft/MicrosoftDemanglerTest.java#testSimpleDemangleType()`.
  Ghidra's `MDMang.demangleType()` also dispatches ordinary type productions such as primitive `H` and pointer `PAH` through `MDDataTypeParser`.
  `MDEnumType.parseInternal()` consumes the `W` enum base code (`0` through `7`) before `MDComplexType` parses the qualified name.
- Native implementation: [`src/demangler_microsoft.cppm`](src/demangler_microsoft.cppm).
- Native tests: [`tests/demangler_microsoft_tests.cppm`](tests/demangler_microsoft_tests.cppm).
- Fixture evidence: [`tests/data/test_demangler_microsoft.md`](tests/data/test_demangler_microsoft.md).

The Ghidra `AbstractDemanglerAnalyzer` is a one-time `BYTE_ANALYZER` at priority 897. The native descriptor now uses
the same one-time loaded-memory/external scheduling contract; the focused descriptor test verifies priority, events,
and lifecycle. This prevents the analyzer's all-symbol scan from repeating on every demangled function name.

The port status is partial. The native parser handles a narrow grammar subset: ordinary scopes,
single-primitive template arguments in scopes and tagged data types, selected primitive and pointer types,
complex-parameter back-references, global/static/member function encodings, constructors/destructors,
simple data/vftable names, C-style calling-convention decorations when supplied architecture/function context,
and selected overloaded operators. Function parameter back-references now follow
`MDArgumentsList`: primitive return/parameter types and nested pointer bases do not occupy slots, while a
completed complex parameter does. For non-static members it consumes the this-pointer's `MDCVMod` prefixes and CV
code before parsing `MDCallingConvention`, then follows `MicrosoftDemanglerUtil.processFunction()` by converting
an encoded `__cdecl` to `__thiscall`; this matches the x64 `Calculator::add` fixture, while Ghidra's x86
`?InvokeHelperV@COleDispatchDriver@@QAEXJGGPAXPBEPAD@Z` vector resolves as `__thiscall`, `void`,
and an `unsigned short` parameter. All 26 convention codes now follow Ghidra's mapping, including
exported pairs and blank-convention pairs. It recognizes the standard legacy operator codes, the
compound-assignment `_0` through `_6` codes, and `operator new[]`/`operator delete[]`; member
operators support the common class-name back-reference used by the upstream plus-operator vectors.
Cast operators and ABI-internal special names remain rejected instead of receiving a plausible but
incorrect leaf name. This does not
provide full Ghidra compatibility.

Vftable results accept the two imported suffix values `6B@` and `6B012@01@@`; missing, unrelated, or merely
well-terminated but unsupported suffixes are rejected. The native result retains only the qualified owner and
`vftable` leaf. It does not model the full `MDVxTable` CV modifier and nested-owner metadata object.

The original MicrosoftDemangler delegates parsing to the mdemangler Java package and applies
context-sensitive options such as architecture size, function interpretation, known-pattern filtering,
remaining-character validation, anonymous-namespace spelling, and UDT argument tags. The native parser exposes
`MicrosoftDemanglerContext` for architecture bitness, exact function-at-address state, interpretation enum, and
known-pattern filtering. The analyzer supplies validated PE32/PE32+ bitness and the exact local function lookup;
direct callers without the facts required by `FUNCTION_IF_EXISTS` or non-vectorcall 32-bit encodings get no
context-dependent C-style function result. The native analyzer currently uses Ghidra defaults
(`FUNCTION_IF_EXISTS`, known-pattern filtering enabled); persistent configurable-field mapping is still pending
shared/main-owned `AnalysisOptions` work. C-style fragments currently accept ASCII name bytes only, and external
symbols lack an exact external-function lookup in the native context, so those context-dependent cases remain
limited. The native parser exposes the two
Microsoft output choices: encoded `_anon_XXXXXXXX` namespaces default to enabled, and UDT argument
tags default to disabled. It also defaults to rejecting trailing bytes after a supported function's
terminator, supported data CV suffix, and parsed type production, with a Ghidra-compatible permissive setting;
it does not broaden the recognized grammar or change the exact vftable suffix check. The native data parser
consumes global-variable `A`/const/volatile CV codes supported by its current model and rejects unconsumed
characters in strict mode; based/member modifier payloads remain unsupported. It commits the parser's supported
`__int64` and `unsigned __int64` data spellings at eight bytes. Tests cover strict/permissive function, data, and
type parsing. The native `demangle_type()` now reuses `parse_type()` for the currently supported primitive,
pointer/reference, and tagged UDT forms (including simple `.?AU`/`.?AV`/`.?AT`/`.?AW4` names). It still does
not port the full array/function-pointer/extended-type grammar or architecture-dependent type objects.
Templates and operators
remain partial. Function-name template components currently handle primitive arguments, while tagged data/function
types additionally parse recursive class/struct/union/enum arguments when each nested type uses the supported grammar.
The wrapper default intentionally differs from the low-level parser default: `MicrosoftDemanglerOptions.java`
sets `DEFAULT_MSD_APPLY_UDT_TAG` to false, while `MDOutputOptions.java` sets
`DEFAULT_APPLY_UDT_TAG` to true. Ported low-level Ghidra vectors therefore request tagged output explicitly;
their paired assertions verify that the Microsoft wrapper's default still removes tags from function and
template arguments. The upstream nested-type vector `?Ti@@3V?$Tc@V?$Tb@H@@@@A` and complex-argument
back-reference vector `?Ti@@3V?$Tc@V?$Tb@H@@0@@A` render as `class Tc<class Tb<int> >` and
`class Tc<class Tb<int>, class Tb<int> >` with tags enabled, and as `class Tc<Tb<int> >` and
`class Tc<Tb<int>, Tb<int> >` under wrapper defaults; an out-of-range reference is rejected. The upstream
operator and primitive-template vectors use the same explicit low-level output mode. This still does not add
non-type template arguments, namespaced template arguments, or complete template-name backreferences. Pointer/type
qualifier rendering still supports only the common subset exercised by imported vectors. Native tagged-name parsing
now follows Ghidra's `MDFragmentName`/`MDQualification` state: it consumes scope separators and accepts a final
fragment at end-of-input, including a single terminal `@`. A PyGhidra check against Ghidra 12.3 with strict
remaining-character mode confirmed `.?AUunterminated@name1@` -> `struct name1::unterminated` and `.?AU` -> `struct`.
The same end-of-input state applies after supported template arguments: `.?AV?$Foo@H@@`, `.?AV?$Foo@H@`, and
`.?AV?$Foo@H` all produce `class Foo<int>`. The rejection regression uses `.?AW8Mode@scope@@` instead;
Ghidra's `MDEnumType` rejects enum base code 8. Parsed global-data types
with known PE scalar/pointer widths create `DataObject`s, including 64-bit `_J`/`_K` types; aggregate/unknown
layouts remain unapplied because the shared context has no datatype manager/layout service.
For data symbols, `MDObjectCPP.parseInternal()` delegates to `MDTypeInfoParser`, `MDVariableInfo` parses the
complete `MDDataTypeParser` production before consuming its `MDCVMod`. Runtime evidence distinguishes the complete
`?Ti@@3V?$Tc@V?$Tb@H@@@@A` (valid; the outer template closes before CV `A`) from
`?Ti@@3V?$Tc@V?$Tb@H@@A` (Java throws `BasicDataType: no data for type code`: the outer template is still open, so
`A` starts a reference type whose referent is missing). The native type parser now returns `unknown` for an exhausted
reference/pointer operand instead of substituting implicit `void`, preserving that failure without consuming `A` as
a variable CV suffix.
The current direct tests cover global/member/static functions, implicit receivers, all convention
codes, parameter back-references, Ghidra's `?Ti@@3V?$Tc@H@@A` and
`??$name0@D@name1@@YAIPAD0PBD1PBUname2@@@Z` vectors, the cited Java member-function vector,
upstream overloaded-operator vectors, constructors, simple data and vftable names,
the nested-template and repeated complex template-argument back-reference Java vectors,
Ghidra's encoded and generic anonymous-namespace spellings, UDT argument-tag settings, and vftable
owner back-references, C-style cdecl/stdcall/fastcall/vectorcall interpretation and architecture cases,
strict/permissive data and type tails, end-of-input qualified names, invalid enum base rejection,
64-bit data widths, and truncated/unsupported inputs;
they are a regression suite for the subset, not a complete Java parity corpus.

The analyzer preserves identity, priority 897, and external-symbol updates. It now processes both the
known native listing-symbol collection and PE exports, deduplicating repeated address/name pairs; for
an executable decorated function with valid bytes and no function object, it disassembles reachable
code and creates the function, matching the base analyzer's default `doDisassembly` behavior.
The native context has no namespace tree, so the parser retains the qualified namespace in
`SymbolRecord::namespace_name` only when `demangler_apply_namespaces` is enabled while the displayed
function name remains the leaf. The shared model now retains Ghidra-compatible default/analysis/AI/imported/
user-defined source ranks for symbols and signatures. The Microsoft analyzer skips default-source and
non-global local symbols, requires an external library name, and preserves imported/user signatures on
non-thunk functions. Secondary function symbols now create demangled aliases without changing the function's primary
name, matching `AbstractDemanglerAnalyzer.demangleNonPrimarySymbols()` and `DemangledFunction.applyTo()`; this also
prevents a same-address Function ID label and demangled alias from repeatedly triggering conflicting function-name
updates. The regression is covered by [`PreservesFunctionNameWhenDemanglingSecondarySymbol`](tests/demangler_microsoft_tests.cppm).
Name and primary-symbol setters reject lower-priority replacements. Full symbol-table
iteration ranges and alternate-symbol relationships remain outside the current model. Recoverable local
function signatures use the current fixed-width register-storage adapter, which is not equivalent to
Ghidra's architecture-specific parameter storage. Parsed
global/static data types with known PE scalar or pointer widths now create a `DataObject`; aggregate and
user-defined layouts remain unapplied because the shared context has no datatype manager/layout service. C-style
functions encode only a convention (and, for some conventions, stack-byte count); the native apply path preserves
an existing return/parameter prototype and signature provenance while changing the convention. The shared setter
invalidates parameter-analysis completion because it depends on ABI storage. The native analyzer currently gates
that mutation on the shared whole-signature option, unlike Ghidra's independent apply-calling-convention option;
adding that persisted option remains main-owned work.

For an existing primary function whose name is exactly its imported decorated export label, the analyzer now
replaces that label with the parsed leaf name while retaining imported name priority. This follows the Ghidra
sequence in `AbstractDemanglerAnalyzer.demangleSymbols()` and `DemangledFunction.applyTo()`: an imported
signature suppresses demangling in `skipSymbol()`, but when that guard permits the symbol, `applyDemangledName()`
creates a preferred analysis label and can make it primary. The shared native model combines primary-label and
symbol-source precedence more tightly than Ghidra, so the override is narrowly limited to the same decorated
primary name; imported/user signatures and unrelated imported/user names remain protected. The regression
`DemanglesExistingImportedPrimaryExportName` exercises an already-created export function with an imported name
and default signature source. This brings the integration fixture's exported `Calculator` and overload names in
line with Ghidra when their signatures were not imported.

The native Function ID record retains the old function name as `SymbolRecord::mangled_name` provenance and stores
the FID label exposed to the symbol table in `SymbolRecord::demangled_name`. Since Ghidra's `FidAnalyzer` runs before
`AbstractDemanglerAnalyzer`, the latter sees and attempts to demangle the FID label itself. The native analyzer now
uses that visible candidate only when it is an MSVC `?` decoration, leaving ordinary FID labels and their provenance
unchanged. `DemanglesFunctionIdDecoratedPrimaryLabel` verifies the same sequencing on a local non-export entry point;
the regression failed before the visible-label mapping because the parser received only the prior `FUN_...` name.
