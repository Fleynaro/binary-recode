# ReCode Integration Report

- **Status:** PARTIAL
- **Test:** `ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport`
- **Fixture:** `services/analyzers/tests/data/test_analyzers_integration.exe`
- **SQLite projection:** `build/test-reports/project/projection.sqlite`
- **Sampling seed:** `0x415243485f504531`
- **Limits:** functions=50, decompilations=10, instructions=1000, sqlite_instructions=200, text_chars=100
- **Load revision:** 583
- **Analysis revision:** 585
- **Analyzer profile:** full (35 registered)
- **Entity profile:** missing references/data
- **SQLite checkpoint:** 585

## Pipeline

1. `ProjectFacade::open` created the project and event/projection stores.
2. `ProjectFacade::load` parsed the PE, materialized regions/symbols, decoded entry/export seeds, and committed events.
3. `ProjectFacade::analyze` executed the registered runtime analyzers.
4. Selected asynchronous `Task<Result<Decompilation>>` operations completed through the worker pool.

### Executed Analyzers

- `ASCII Strings`
- `Aggressive Instruction Finder`
- `Apply Data Archives`
- `Call Convention ID`
- `Call-Fixup Installer`
- `Condense Filler Bytes`
- `Constant Propagation`
- `Create Address Tables`
- `Data Reference`
- `Decompiler Parameter ID`
- `Decompiler Switch Analysis`
- `Demangler Microsoft`
- `Disassemble Entry Points`
- `Embedded Media`
- `External Entry References`
- `Function ID`
- `Function Start Pre Search`
- `Function Start Search`
- `Function Start Search After Code`
- `Function Start Search After Data`
- `Function Start Search In Functions`
- `Non-Returning Functions - Discovered`
- `Non-Returning Functions - Known`
- `PDB MSDIA`
- `PDB Universal`
- `Reference`
- `Scalar Operand References`
- `Shared Return Calls`
- `Stack`
- `Subroutine References`
- `Variadic Function Signature Override`
- `WindowsPE x86 Propagate External Parameters`
- `WindowsResourceReference`
- `runtime.entry_materialization`
- `x86 Constant Reference Analyzer`

#### Analysis Diagnostics

- Total items: 0
- Items shown: 0

- _none_

## Coverage Contract

- All sections use deterministic SQL/order plus stable-random sampling when a limit is exceeded.
- Text cells and diagnostic/source fields are truncated to the configured limit; omitted content is not a runtime failure.
- References and data objects are reported even when their current event set is empty.

## In-Memory Projection

- Revision: 585
- Functions: 31
- Instructions: 490
- Memory regions: 7
- Symbols: 53
- Data objects: 0

### Functions and Signatures

- Total rows: 31
- Rows shown: 31
- Sampling: all

| Space | Entry | Name | Namespace | External | No return | Status | Instructions | Body | Signature (return, parameters, ABI) | Structure |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ram | 5368713216 | filler_engine_a |  | false | false | decoded | 4 | ram:5368713216-5368713231 | C source: void default filler_engine_a(void) | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713248 | filler_engine_b |  | false | false | decoded | 4 | ram:5368713248-5368713263 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713280 | filler_engine_c |  | false | false | decoded | 4 | ram:5368713280-5368713295 | C source: void default filler_engine_c(void) | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713312 | filler_engine_d |  | false | false | decoded | 4 | ram:5368713312-5368713327 | C source: void default filler_engine_d(void) | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713328 | ?add@Calculator@demangle_fixture@@QEAAHHH@Z |  | false | false | decoded | 4 | ram:5368713328-5368713344 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713360 | ?scale@Calculator@demangle_fixture@@SAHH@Z |  | false | false | decoded | 4 | ram:5368713360-5368713375 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713392 | ?combine@overload_fixture@@YAHHH@Z |  | false | false | decoded | 3 | ram:5368713392-5368713397 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713408 | ?combine@overload_fixture@@YAMMM@Z |  | false | false | decoded | 4 | ram:5368713408-5368713424 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713440 | callback_add |  | false | false | decoded | 2 | ram:5368713440-5368713443 | C source: int4 default callback_add(int4 param_1) | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713456 | callback_rotate |  | false | false | decoded | 3 | ram:5368713456-5368713461 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713472 | callback_mask |  | false | false | decoded | 4 | ram:5368713472-5368713486 | C source: uint4 default callback_mask(uint4 param_1) | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713504 | overloaded_sum |  | false | false | decoded | 3 | ram:5368713504-5368713509 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713520 | overloaded_sum_float |  | false | false | decoded | 4 | ram:5368713520-5368713540 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713552 | recursive_score |  | false | false | decoded | 15 | ram:5368713552-5368713590 | C source: int4 default recursive_score(int4 param_1) | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713600 | mutual_alpha |  | false | false | decoded | 11 | ram:5368713600-5368713631 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713648 | mutual_beta |  | false | false | decoded | 11 | ram:5368713648-5368713680 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713696 | switch_mode |  | false | false | decoded | 9 | ram:5368713696-5368713776 | C source: undefined8 default switch_mode(undefined4 param_1) | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713824 | sparse_mode |  | false | false | decoded | 13 | ram:5368713824-5368713862 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713872 | invoke_callback |  | false | false | decoded | 6 | ram:5368713872-5368713892 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713904 | update_entity |  | false | false | decoded | 19 | ram:5368713904-5368713962 | C source: uint8 default update_entity(int8 *param_1) | blocks=0, thunk=<none>, variables=0 |
| ram | 5368713984 | update_entity_pointer |  | false | false | decoded | 6 | ram:5368713984-5368713999 | C source: undefined8 default update_entity_pointer(int8 param_1,int4 param_2) | blocks=0, thunk=<none>, variables=0 |
| ram | 5368714016 | engine_abort |  | false | false | decoded | 5 | ram:5368714016-5368714036 | C source: void default engine_abort(void) | blocks=0, thunk=<none>, variables=0 |
| ram | 5368714048 | abort_path_one |  | false | false | decoded | 19 | ram:5368714048-5368714095 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368714096 | abort_path_two |  | false | false | decoded | 18 | ram:5368714096-5368714143 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368714144 | abort_path_three |  | false | false | decoded | 18 | ram:5368714144-5368714191 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368714192 | resource_lookup |  | false | false | decoded | 27 | ram:5368714192-5368714311 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368714320 | system_calls |  | false | false | decoded | 10 | ram:5368714320-5368714366 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368714384 | shutdown_engine |  | false | false | decoded | 19 | ram:5368714384-5368714415 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368714416 | engine_tick |  | false | false | decoded | 148 | ram:5368714416-5368715053 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368715072 | update_packet_control_flags |  | false | false | decoded | 49 | ram:5368715072-5368715206 | <none> | blocks=0, thunk=<none>, variables=0 |
| ram | 5368715216 | fixture_entry |  | false | false | decoded | 40 | ram:5368715216-5368715400 | <none> | blocks=0, thunk=<none>, variables=0 |

### SQLite Event Types

- Total rows: 7
- Rows shown: 7
- Sampling: all

| Event type | Rows |
| --- | --- |
| AnalysisRunStateChanged | 2 |
| FunctionStateChanged | 31 |
| ListingStateChanged | 490 |
| MemoryStateChanged | 7 |
| ProjectCreated | 1 |
| ProjectInputsChanged | 1 |
| SymbolStateChanged | 53 |

### SQLite Event Records

- Total rows: 585
- Rows shown: 100
- Sampling: stable-random

| Sequence | Event type | Service | Payload |
| --- | --- | --- | --- |
| 2 | ProjectInputsChanged | pe_loader | artifact=integration-input;name=fixture.exe;format=PE;locator=<services/analyzers/tests/data/test... |
| 11 | SymbolStateChanged | symbol | id=export-2;address=5368713392;name=?combine@overload_fixture@@YAHHH@Z;namespace=;priority=0; |
| 26 | SymbolStateChanged | symbol | id=export-17;address=5368717408;name=engine_format;namespace=;priority=0; |
| 29 | SymbolStateChanged | symbol | id=export-20;address=5368717976;name=engine_midi;namespace=;priority=0; |
| 32 | SymbolStateChanged | symbol | id=export-23;address=5368717784;name=engine_pointer_data;namespace=;priority=0; |
| 33 | SymbolStateChanged | symbol | id=export-24;address=5368721408;name=engine_selector;namespace=;priority=0; |
| 36 | SymbolStateChanged | symbol | id=export-27;address=5368717776;name=engine_table_sentinel;namespace=;priority=0; |
| 38 | SymbolStateChanged | symbol | id=export-29;address=5368717448;name=engine_unterminated;namespace=;priority=0; |
| 43 | SymbolStateChanged | symbol | id=export-34;address=5368713312;name=filler_engine_d;namespace=;priority=0; |
| 45 | SymbolStateChanged | symbol | id=export-36;address=5368713872;name=invoke_callback;namespace=;priority=0; |
| 49 | SymbolStateChanged | symbol | id=export-40;address=5368713520;name=overloaded_sum_float;namespace=;priority=0; |
| 51 | SymbolStateChanged | symbol | id=export-42;address=5368714192;name=resource_lookup;namespace=;priority=0; |
| 52 | SymbolStateChanged | symbol | id=export-43;address=5368714384;name=shutdown_engine;namespace=;priority=0; |
| 58 | SymbolStateChanged | symbol | id=export-49;address=5368715072;name=update_packet_control_flags;namespace=;priority=0; |
| 61 | SymbolStateChanged | symbol | id=import-2;address=5368717328;name=OutputDebugStringA;namespace=KERNEL32.dll;priority=0; |
| 77 | ListingStateChanged | sleigh | id=instruction-ram-5368715284;space=ram;address=5368715284;length=3;mnemonic=MOV;assembly=RDX,RDI... |
| 85 | ListingStateChanged | sleigh | id=instruction-ram-5368715320;space=ram;address=5368715320;length=5;mnemonic=CALL;assembly=0x1400... |
| 86 | ListingStateChanged | sleigh | id=instruction-ram-5368715325;space=ram;address=5368715325;length=6;mnemonic=MOV;assembly=ECX,dwo... |
| 107 | ListingStateChanged | sleigh | id=instruction-ram-5368713344;space=ram;address=5368713344;length=1;mnemonic=RET;assembly=;bytes=... |
| 108 | FunctionStateChanged | sleigh | end=5368713344;entry=5368713328;has_signature=0;id=function-5368713328;name=?add@Calculator@deman... |
| 116 | ListingStateChanged | sleigh | id=instruction-ram-5368713424;space=ram;address=5368713424;length=1;mnemonic=RET;assembly=;bytes=... |
| 123 | ListingStateChanged | sleigh | id=instruction-ram-5368714048;space=ram;address=5368714048;length=4;mnemonic=SUB;assembly=RSP,0x2... |
| 126 | ListingStateChanged | sleigh | id=instruction-ram-5368714061;space=ram;address=5368714061;length=2;mnemonic=JZ;assembly=0x140001... |
| 129 | ListingStateChanged | sleigh | id=instruction-ram-5368714071;space=ram;address=5368714071;length=6;mnemonic=MOV;assembly=dword p... |
| 130 | ListingStateChanged | sleigh | id=instruction-ram-5368714077;space=ram;address=5368714077;length=4;mnemonic=ADD;assembly=RSP,0x2... |
| 146 | ListingStateChanged | sleigh | id=instruction-ram-5368714157;space=ram;address=5368714157;length=2;mnemonic=JZ;assembly=0x140001... |
| 148 | ListingStateChanged | sleigh | id=instruction-ram-5368714165;space=ram;address=5368714165;length=3;mnemonic=ADD;assembly=EAX,0x3... |
| 149 | ListingStateChanged | sleigh | id=instruction-ram-5368714168;space=ram;address=5368714168;length=6;mnemonic=MOV;assembly=dword p... |
| 152 | ListingStateChanged | sleigh | id=instruction-ram-5368714179;space=ram;address=5368714179;length=5;mnemonic=CALL;assembly=0x1400... |
| 168 | ListingStateChanged | sleigh | id=instruction-ram-5368714120;space=ram;address=5368714120;length=6;mnemonic=MOV;assembly=dword p... |
| 171 | ListingStateChanged | sleigh | id=instruction-ram-5368714131;space=ram;address=5368714131;length=5;mnemonic=CALL;assembly=0x1400... |
| 174 | ListingStateChanged | sleigh | id=instruction-ram-5368714138;space=ram;address=5368714138;length=1;mnemonic=INT3;assembly=;bytes... |
| 180 | FunctionStateChanged | sleigh | end=5368714143;entry=5368714096;has_signature=0;id=function-5368714096;name=abort_path_two;no_ret... |
| 199 | ListingStateChanged | sleigh | id=instruction-ram-5368714416;space=ram;address=5368714416;length=5;mnemonic=MOV;assembly=qword p... |
| 205 | ListingStateChanged | sleigh | id=instruction-ram-5368714430;space=ram;address=5368714430;length=2;mnemonic=PUSH;assembly=R13;by... |
| 209 | ListingStateChanged | sleigh | id=instruction-ram-5368714443;space=ram;address=5368714443;length=2;mnemonic=MOV;assembly=EAX,ECX... |
| 228 | ListingStateChanged | sleigh | id=instruction-ram-5368714543;space=ram;address=5368714543;length=3;mnemonic=MOV;assembly=R8,RBX;... |
| 240 | ListingStateChanged | sleigh | id=instruction-ram-5368714604;space=ram;address=5368714604;length=5;mnemonic=CALL;assembly=0x1400... |
| 249 | ListingStateChanged | sleigh | id=instruction-ram-5368714644;space=ram;address=5368714644;length=5;mnemonic=CALL;assembly=0x1400... |
| 251 | ListingStateChanged | sleigh | id=instruction-ram-5368714654;space=ram;address=5368714654;length=5;mnemonic=LEA;assembly=RCX,[RS... |
| 256 | ListingStateChanged | sleigh | id=instruction-ram-5368714680;space=ram;address=5368714680;length=5;mnemonic=CALL;assembly=0x1400... |
| 258 | ListingStateChanged | sleigh | id=instruction-ram-5368714687;space=ram;address=5368714687;length=8;mnemonic=LEA;assembly=RCX,[RS... |
| 260 | ListingStateChanged | sleigh | id=instruction-ram-5368714698;space=ram;address=5368714698;length=2;mnemonic=MOV;assembly=EDX,EBP... |
| 272 | ListingStateChanged | sleigh | id=instruction-ram-5368714755;space=ram;address=5368714755;length=2;mnemonic=MOV;assembly=ECX,EDI... |
| 273 | ListingStateChanged | sleigh | id=instruction-ram-5368714757;space=ram;address=5368714757;length=3;mnemonic=ADD;assembly=R13D,EA... |
| 274 | ListingStateChanged | sleigh | id=instruction-ram-5368714760;space=ram;address=5368714760;length=5;mnemonic=CALL;assembly=0x1400... |
| 278 | ListingStateChanged | sleigh | id=instruction-ram-5368714781;space=ram;address=5368714781;length=3;mnemonic=MOV;assembly=R15D,EA... |
| 280 | ListingStateChanged | sleigh | id=instruction-ram-5368714789;space=ram;address=5368714789;length=5;mnemonic=MOV;assembly=ECX,0x2... |
| 296 | ListingStateChanged | sleigh | id=instruction-ram-5368714855;space=ram;address=5368714855;length=2;mnemonic=ADD;assembly=ESI,EAX... |
| 298 | ListingStateChanged | sleigh | id=instruction-ram-5368714865;space=ram;address=5368714865;length=4;mnemonic=MOVD;assembly=XMM0, ... |
| 302 | ListingStateChanged | sleigh | id=instruction-ram-5368714879;space=ram;address=5368714879;length=3;mnemonic=MOV;assembly=ECX,R12... |
| 303 | ListingStateChanged | sleigh | id=instruction-ram-5368714882;space=ram;address=5368714882;length=3;mnemonic=MOVAPS;assembly=XMM6... |
| 317 | ListingStateChanged | sleigh | id=instruction-ram-5368714936;space=ram;address=5368714936;length=2;mnemonic=ADD;assembly=EDI,ESI... |
| 323 | ListingStateChanged | sleigh | id=instruction-ram-5368714955;space=ram;address=5368714955;length=7;mnemonic=MOV;assembly=RDX,qwo... |
| 325 | ListingStateChanged | sleigh | id=instruction-ram-5368714964;space=ram;address=5368714964;length=3;mnemonic=ADD;assembly=RDX,RCX... |
| 327 | ListingStateChanged | sleigh | id=instruction-ram-5368714972;space=ram;address=5368714972;length=7;mnemonic=MOV;assembly=qword p... |
| 328 | ListingStateChanged | sleigh | id=instruction-ram-5368714979;space=ram;address=5368714979;length=5;mnemonic=CALL;assembly=0x1400... |
| 335 | ListingStateChanged | sleigh | id=instruction-ram-5368715017;space=ram;address=5368715017;length=8;mnemonic=MOV;assembly=RBX,qwo... |
| 339 | ListingStateChanged | sleigh | id=instruction-ram-5368715042;space=ram;address=5368715042;length=2;mnemonic=POP;assembly=R15;byt... |
| 357 | FunctionStateChanged | sleigh | end=5368713263;entry=5368713248;has_signature=0;id=function-5368713248;name=filler_engine_b;no_re... |
| 358 | ListingStateChanged | sleigh | id=instruction-ram-5368713280;space=ram;address=5368713280;length=6;mnemonic=MOV;assembly=EAX,dwo... |
| 365 | ListingStateChanged | sleigh | id=instruction-ram-5368713321;space=ram;address=5368713321;length=6;mnemonic=MOV;assembly=dword p... |
| 383 | ListingStateChanged | sleigh | id=instruction-ram-5368713625;space=ram;address=5368713625;length=2;mnemonic=INC;assembly=EAX;byt... |
| 386 | FunctionStateChanged | sleigh | end=5368713631;entry=5368713600;has_signature=0;id=function-5368713600;name=mutual_alpha;no_retur... |
| 401 | ListingStateChanged | sleigh | id=instruction-ram-5368713509;space=ram;address=5368713509;length=1;mnemonic=RET;assembly=;bytes=... |
| 406 | ListingStateChanged | sleigh | id=instruction-ram-5368713540;space=ram;address=5368713540;length=1;mnemonic=RET;assembly=;bytes=... |
| 418 | ListingStateChanged | sleigh | id=instruction-ram-5368713578;space=ram;address=5368713578;length=5;mnemonic=CALL;assembly=0x1400... |
| 422 | ListingStateChanged | sleigh | id=instruction-ram-5368713590;space=ram;address=5368713590;length=1;mnemonic=RET;assembly=;bytes=... |
| 429 | ListingStateChanged | sleigh | id=instruction-ram-5368714215;space=ram;address=5368714215;length=6;mnemonic=MOV;assembly=R9D,0x4... |
| 436 | ListingStateChanged | sleigh | id=instruction-ram-5368714243;space=ram;address=5368714243;length=4;mnemonic=MOVUPS;assembly=xmmw... |
| 438 | ListingStateChanged | sleigh | id=instruction-ram-5368714251;space=ram;address=5368714251;length=4;mnemonic=MOVUPS;assembly=xmmw... |
| 451 | FunctionStateChanged | sleigh | end=5368714311;entry=5368714192;has_signature=0;id=function-5368714192;name=resource_lookup;no_re... |
| 457 | ListingStateChanged | sleigh | id=instruction-ram-5368714402;space=ram;address=5368714402;length=1;mnemonic=INT3;assembly=;bytes... |
| 460 | ListingStateChanged | sleigh | id=instruction-ram-5368714405;space=ram;address=5368714405;length=1;mnemonic=INT3;assembly=;bytes... |
| 465 | ListingStateChanged | sleigh | id=instruction-ram-5368714410;space=ram;address=5368714410;length=1;mnemonic=INT3;assembly=;bytes... |
| 466 | ListingStateChanged | sleigh | id=instruction-ram-5368714411;space=ram;address=5368714411;length=1;mnemonic=INT3;assembly=;bytes... |
| 467 | ListingStateChanged | sleigh | id=instruction-ram-5368714412;space=ram;address=5368714412;length=1;mnemonic=INT3;assembly=;bytes... |
| 481 | ListingStateChanged | sleigh | id=instruction-ram-5368713851;space=ram;address=5368713851;length=5;mnemonic=MOV;assembly=EAX,0x2... |
| 489 | ListingStateChanged | sleigh | id=instruction-ram-5368713704;space=ram;address=5368713704;length=7;mnemonic=LEA;assembly=RDX,[0x... |
| 492 | ListingStateChanged | sleigh | id=instruction-ram-5368713721;space=ram;address=5368713721;length=2;mnemonic=JMP;assembly=RCX;byt... |
| 495 | FunctionStateChanged | sleigh | end=5368713776;entry=5368713696;has_signature=0;id=function-5368713696;name=switch_mode;no_return... |
| 500 | ListingStateChanged | sleigh | id=instruction-ram-5368714343;space=ram;address=5368714343;length=7;mnemonic=MOV;assembly=RCX,qwo... |
| 502 | ListingStateChanged | sleigh | id=instruction-ram-5368714352;space=ram;address=5368714352;length=3;mnemonic=ADD;assembly=RCX,RAX... |
| 510 | ListingStateChanged | sleigh | id=instruction-ram-5368713914;space=ram;address=5368713914;length=3;mnemonic=MOV;assembly=RAX,qwo... |
| 511 | ListingStateChanged | sleigh | id=instruction-ram-5368713917;space=ram;address=5368713917;length=3;mnemonic=MOV;assembly=RBX,RCX... |
| 517 | ListingStateChanged | sleigh | id=instruction-ram-5368713933;space=ram;address=5368713933;length=6;mnemonic=MOV;assembly=EDX,dwo... |
| 520 | ListingStateChanged | sleigh | id=instruction-ram-5368713947;space=ram;address=5368713947;length=2;mnemonic=MOV;assembly=EAX,EDI... |
| 526 | FunctionStateChanged | sleigh | end=5368713962;entry=5368713904;has_signature=0;id=function-5368713904;name=update_entity;no_retu... |
| 541 | ListingStateChanged | sleigh | id=instruction-ram-5368715088;space=ram;address=5368715088;length=3;mnemonic=AND;assembly=EAX,0x7... |
| 544 | ListingStateChanged | sleigh | id=instruction-ram-5368715097;space=ram;address=5368715097;length=3;mnemonic=ADD;assembly=R8B,DL;... |
| 547 | ListingStateChanged | sleigh | id=instruction-ram-5368715105;space=ram;address=5368715105;length=3;mnemonic=MOV;assembly=EAX,R9D... |
| 551 | ListingStateChanged | sleigh | id=instruction-ram-5368715117;space=ram;address=5368715117;length=3;mnemonic=MOV;assembly=EAX,R9D... |
| 555 | ListingStateChanged | sleigh | id=instruction-ram-5368715129;space=ram;address=5368715129;length=3;mnemonic=MOV;assembly=dword p... |
| 562 | ListingStateChanged | sleigh | id=instruction-ram-5368715151;space=ram;address=5368715151;length=2;mnemonic=ADD;assembly=EDX,EAX... |
| 564 | ListingStateChanged | sleigh | id=instruction-ram-5368715155;space=ram;address=5368715155;length=3;mnemonic=MOV;assembly=EAX,R9D... |
| 566 | ListingStateChanged | sleigh | id=instruction-ram-5368715161;space=ram;address=5368715161;length=3;mnemonic=SHR;assembly=EAX,0x4... |
| 570 | ListingStateChanged | sleigh | id=instruction-ram-5368715172;space=ram;address=5368715172;length=2;mnemonic=SHR;assembly=EAX,0x1... |
| 576 | ListingStateChanged | sleigh | id=instruction-ram-5368715189;space=ram;address=5368715189;length=4;mnemonic=AND;assembly=R8D,0x1... |
| 580 | ListingStateChanged | sleigh | id=instruction-ram-5368715200;space=ram;address=5368715200;length=3;mnemonic=ADD;assembly=EAX,R9D... |
| 582 | ListingStateChanged | sleigh | id=instruction-ram-5368715206;space=ram;address=5368715206;length=1;mnemonic=RET;assembly=;bytes=... |

### SQLite Memory Regions

- Total rows: 7
- Rows shown: 7
- Sampling: all

| Space | Start | End | Name | Read | Write | Execute |
| --- | --- | --- | --- | --- | --- | --- |
| ram | 5368709120 | 5368710143 | Headers | 1 | 0 | 0 |
| ram | 5368713216 | 5368716799 | .text | 1 | 0 | 1 |
| ram | 5368717312 | 5368720895 | .rdata | 1 | 0 | 0 |
| ram | 5368721408 | 5368721919 | .data | 1 | 1 | 0 |
| ram | 5368725504 | 5368726015 | .pdata | 1 | 0 | 0 |
| ram | 5368729600 | 5368730623 | .rsrc | 1 | 0 | 0 |
| ram | 5368733696 | 5368734207 | .reloc | 1 | 0 | 0 |

### SQLite Functions

- Total rows: 31
- Rows shown: 31
- Sampling: all

| Space | Entry | End | Name | Status | Producer |
| --- | --- | --- | --- | --- | --- |
| ram | 5368713216 | 5368713231 | filler_engine_a | decoded | sleigh |
| ram | 5368713248 | 5368713263 | filler_engine_b | decoded | sleigh |
| ram | 5368713280 | 5368713295 | filler_engine_c | decoded | sleigh |
| ram | 5368713312 | 5368713327 | filler_engine_d | decoded | sleigh |
| ram | 5368713328 | 5368713344 | ?add@Calculator@demangle_fixture@@QEAAHHH@Z | decoded | sleigh |
| ram | 5368713360 | 5368713375 | ?scale@Calculator@demangle_fixture@@SAHH@Z | decoded | sleigh |
| ram | 5368713392 | 5368713397 | ?combine@overload_fixture@@YAHHH@Z | decoded | sleigh |
| ram | 5368713408 | 5368713424 | ?combine@overload_fixture@@YAMMM@Z | decoded | sleigh |
| ram | 5368713440 | 5368713443 | callback_add | decoded | sleigh |
| ram | 5368713456 | 5368713461 | callback_rotate | decoded | sleigh |
| ram | 5368713472 | 5368713486 | callback_mask | decoded | sleigh |
| ram | 5368713504 | 5368713509 | overloaded_sum | decoded | sleigh |
| ram | 5368713520 | 5368713540 | overloaded_sum_float | decoded | sleigh |
| ram | 5368713552 | 5368713590 | recursive_score | decoded | sleigh |
| ram | 5368713600 | 5368713631 | mutual_alpha | decoded | sleigh |
| ram | 5368713648 | 5368713680 | mutual_beta | decoded | sleigh |
| ram | 5368713696 | 5368713776 | switch_mode | decoded | sleigh |
| ram | 5368713824 | 5368713862 | sparse_mode | decoded | sleigh |
| ram | 5368713872 | 5368713892 | invoke_callback | decoded | sleigh |
| ram | 5368713904 | 5368713962 | update_entity | decoded | sleigh |
| ram | 5368713984 | 5368713999 | update_entity_pointer | decoded | sleigh |
| ram | 5368714016 | 5368714036 | engine_abort | decoded | sleigh |
| ram | 5368714048 | 5368714095 | abort_path_one | decoded | sleigh |
| ram | 5368714096 | 5368714143 | abort_path_two | decoded | sleigh |
| ram | 5368714144 | 5368714191 | abort_path_three | decoded | sleigh |
| ram | 5368714192 | 5368714311 | resource_lookup | decoded | sleigh |
| ram | 5368714320 | 5368714366 | system_calls | decoded | sleigh |
| ram | 5368714384 | 5368714415 | shutdown_engine | decoded | sleigh |
| ram | 5368714416 | 5368715053 | engine_tick | decoded | sleigh |
| ram | 5368715072 | 5368715206 | update_packet_control_flags | decoded | sleigh |
| ram | 5368715216 | 5368715400 | fixture_entry | decoded | sleigh |

### SQLite Instructions

- Total rows: 490
- Rows shown: 200
- Sampling: stable-random

| Space | Address | Length | Mnemonic | Assembly | Bytes | Mask | Flow | Fallthrough | Terminal | Target | P-code | Producer | Metadata |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ram | 5368713216 | 6 | MOV | EAX,dword ptr [0x14000302c] | 8b0526200000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713231 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713286 | 3 | ADD | EAX,0x33 | 83c033 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713295 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713360 | 3 | LEA | EAX,[RCX + RCX*0x2] | 8d0449 | ffc700 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713369 | 6 | MOV | EAX,dword ptr [0x14000302c] | 8b058d1f0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713375 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713397 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713420 | 4 | ADDSS | XMM0, XMM1 | f30f58c1 | ffffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713440 | 3 | LEA | EAX,[RCX + 0x11] | 8d4111 | ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713456 | 3 | ROL | ECX,0x3 | c1c103 | fff800 | 0 | 1 | 0 |  | 24 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713484 | 2 | MOV | EAX,ECX | 8bc1 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713504 | 3 | LEA | EAX,[RDX + 0x21] | 8d4221 | ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713507 | 2 | ADD | EAX,ECX | 03c1 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713540 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713552 | 2 | PUSH | RBX | 4053 | f8f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713558 | 2 | MOV | EBX,ECX | 8bd9 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713565 | 5 | MOV | EAX,0x1 | b801000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713600 | 4 | SUB | RSP,0x28 | 4883ec28 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713608 | 5 | MOV | EAX,0x2 | b802000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713618 | 2 | DEC | ECX | ffc9 | fff8 | 0 | 1 | 0 |  | 9 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713620 | 5 | CALL | 0x1400011b0 | e817000000 | ff00000000 | 4 | 1 | 0 | 5368713648 | 3 | sleigh | operands=1, flow=4, target=5368713648, pcode=0 |
| ram | 5368713627 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713631 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713654 | 2 | JG | 0x1400011c2 | 7f0a | ff00 | 2 | 1 | 0 | 5368713666 | 4 | sleigh | operands=1, flow=2, target=5368713666, pcode=0 |
| ram | 5368713656 | 5 | MOV | EAX,0x3 | b803000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713668 | 5 | CALL | 0x140001180 | e8b7ffffff | ff00000000 | 4 | 1 | 0 | 5368713600 | 3 | sleigh | operands=1, flow=4, target=5368713600, pcode=0 |
| ram | 5368713673 | 3 | ADD | EAX,0x2 | 83c002 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713676 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713718 | 3 | ADD | RCX,RDX | 4803ca | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713771 | 5 | MOV | EAX,0xffffffff | b8ffffffff | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713824 | 3 | CMP | ECX,-0x64 | 83f99c | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713841 | 6 | CMP | ECX,0x3e8 | 81f9e8030000 | fff800000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713856 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713857 | 5 | MOV | EAX,0x1 | b801000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713872 | 2 | MOV | EAX,ECX | 8bc1 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713874 | 7 | LEA | RCX,[0x1400021b0] | 488d0d170f0000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713881 | 3 | AND | EAX,0x3 | 83e003 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713890 | 3 | JMP | RAX | 48ffe0 | f8fff8 | 5 | 0 | 1 |  | 1 | sleigh | operands=1, flow=5, target=<none>, pcode=0 |
| ram | 5368713910 | 4 | SUB | RSP,0x20 | 4883ec20 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713922 | 3 | MOV | RDX,qword ptr [RBX] | 488b13 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713928 | 2 | MOV | EDI,EAX | 8bf8 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713930 | 3 | CALL | qword ptr [RDX + 0x8] | ff5208 | fff800 | 6 | 1 | 0 |  | 6 | sleigh | operands=1, flow=6, target=<none>, pcode=0 |
| ram | 5368713933 | 6 | MOV | EDX,dword ptr [0x14000302c] | 8b15591d0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713939 | 5 | MOV | RBX,qword ptr [RSP + 0x30] | 488b5c2430 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713944 | 3 | MOVSX | ECX,byte ptr [RAX] | 0fbe08 | ffffc0 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713949 | 2 | XOR | EDX,ECX | 33d1 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713957 | 4 | ADD | RSP,0x20 | 4883c420 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713987 | 2 | JNZ | 0x140001309 | 7504 | ff00 | 2 | 1 | 0 | 5368713993 | 2 | sleigh | operands=1, flow=2, target=5368713993, pcode=0 |
| ram | 5368713989 | 3 | LEA | EAX,[RCX + -0x1] | 8d41ff | ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713993 | 2 | INC | EDX | ffc2 | fff8 | 0 | 1 | 0 |  | 9 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713995 | 5 | JMP | 0x1400012b0 | e9a0ffffff | ff00000000 | 1 | 0 | 1 | 5368713904 | 1 | sleigh | operands=1, flow=1, target=5368713904, pcode=0 |
| ram | 5368714016 | 2 | NOP |  | 6690 | ffff | 0 | 1 | 0 |  | 0 | sleigh | operands=0, flow=0, target=<none>, pcode=0 |
| ram | 5368714058 | 3 | CMP | EAX,-0x1 | 83f8ff | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714061 | 2 | JZ | 0x140001362 | 7413 | ff00 | 2 | 1 | 0 | 5368714082 | 1 | sleigh | operands=1, flow=2, target=5368714082, pcode=0 |
| ram | 5368714069 | 2 | INC | EAX | ffc0 | fff8 | 0 | 1 | 0 |  | 9 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368714071 | 6 | MOV | dword ptr [0x14000302c],EAX | 8905cf1c0000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714082 | 5 | CALL | 0x140001320 | e8b9ffffff | ff00000000 | 4 | 1 | 0 | 5368714016 | 3 | sleigh | operands=1, flow=4, target=5368714016, pcode=0 |
| ram | 5368714091 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714093 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714094 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714096 | 4 | SUB | RSP,0x28 | 4883ec28 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714109 | 2 | JZ | 0x140001393 | 7414 | ff00 | 2 | 1 | 0 | 5368714131 | 1 | sleigh | operands=1, flow=2, target=5368714131, pcode=0 |
| ram | 5368714120 | 6 | MOV | dword ptr [0x14000302c],EAX | 89059e1c0000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714126 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714137 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714141 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714148 | 6 | MOV | EAX,dword ptr [0x140003000] | 8b05561c0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714154 | 3 | CMP | EAX,-0x3 | 83f8fd | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714159 | 6 | MOV | EAX,dword ptr [0x14000302c] | 8b05771c0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714168 | 6 | MOV | dword ptr [0x14000302c],EAX | 89056e1c0000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714188 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714202 | 3 | XORPS | XMM0, XMM0 | 0f57c0 | ffffc0 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714210 | 5 | MOVUPS | xmmword ptr [RSP + 0x20], XMM0 | 0f11442420 | ffffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714235 | 4 | MOVUPS | xmmword ptr [RAX + -0x58], XMM0 | 0f1140a8 | ffffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714251 | 4 | MOVUPS | xmmword ptr [RAX + -0x18], XMM0 | 0f1140e8 | ffffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714267 | 5 | LEA | R8,[RSP + 0x20] | 4c8d442420 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714272 | 2 | XOR | ECX,ECX | 33c9 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714274 | 6 | MOV | dword ptr [0x14000302c],EAX | 8905041c0000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714350 | 2 | MOV | EAX,EAX | 8bc0 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714355 | 7 | MOV | qword ptr [0x140003030],RCX | 48890db61b0000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714388 | 6 | MOV | ECX,dword ptr [0x14000302c] | 8b0d921b0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714400 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714402 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714404 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714410 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714412 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714416 | 5 | MOV | qword ptr [RSP + 0x10],RBX | 48895c2410 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714427 | 1 | PUSH | RDI | 57 | f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368714428 | 2 | PUSH | R12 | 4154 | f8f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368714430 | 2 | PUSH | R13 | 4155 | f8f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368714432 | 2 | PUSH | R14 | 4156 | f8f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368714445 | 8 | MOVAPS | xmmword ptr [RSP + 0xc0], XMM6 | 0f29b424c0000000 | ffffc73800000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714453 | 5 | XOR | EAX,0x55aa | 35aa550000 | ff00000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714458 | 6 | MOV | R9D,0x5a | 41b95a000000 | f8f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714464 | 7 | MOV | dword ptr [RSP + 0x128],EAX | 89842428010000 | ffc73800000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714471 | 3 | MOV | RBX,RDX | 488bda | f8ffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714481 | 2 | MOV | EDI,ECX | 8bf9 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714495 | 3 | ADD | R8,RAX | 4c03c0 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714535 | 8 | MOV | dword ptr [RSP + 0x20],0x1234 | c744242034120000 | ffff380000000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714543 | 3 | MOV | R8,RBX | 4c8bc3 | f8ffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714546 | 8 | LEA | RCX,[RSP + 0x98] | 488d8c2498000000 | f8ffc73800000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714554 | 4 | LEA | EDX,[R9 + -0x4e] | 418d51b2 | f8ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714558 | 5 | CALL | 0x140001900 | e8bd030000 | ff00000000 | 4 | 1 | 0 | 5368715520 | 3 | sleigh | operands=1, flow=4, target=5368715520, pcode=0 |
| ram | 5368714574 | 5 | MOV | EDX,0x7001 | ba01700000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714598 | 6 | MOV | R8D,0x1000 | 41b800100000 | f8f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714632 | 2 | MOV | EDX,EDI | 8bd7 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714634 | 5 | MOV | qword ptr [RSP + 0x40],RAX | 4889442440 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714639 | 5 | MOV | RCX,qword ptr [RSP + RCX*0x8 + 0x38] | 488b4ccc38 | f8ffc70000 | 0 | 1 | 0 |  | 5 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714649 | 5 | MOV | EDX,0x5 | ba05000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714654 | 5 | LEA | RCX,[RSP + 0x78] | 488d4c2478 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714662 | 5 | CALL | 0x140001ad0 | e825050000 | ff00000000 | 4 | 1 | 0 | 5368715984 | 3 | sleigh | operands=1, flow=4, target=5368715984, pcode=0 |
| ram | 5368714667 | 5 | MOV | EDX,0x5678 | ba78560000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714700 | 5 | CALL | 0x140001a80 | e8af040000 | ff00000000 | 4 | 1 | 0 | 5368715904 | 3 | sleigh | operands=1, flow=4, target=5368715904, pcode=0 |
| ram | 5368714712 | 5 | LEA | RCX,[RSP + 0x48] | 488d4c2448 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714722 | 5 | LEA | RCX,[RSP + 0x60] | 488d4c2460 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714730 | 5 | CALL | 0x140001b20 | e831050000 | ff00000000 | 4 | 1 | 0 | 5368716064 | 3 | sleigh | operands=1, flow=4, target=5368716064, pcode=0 |
| ram | 5368714735 | 5 | LEA | RCX,[RSP + 0x48] | 488d4c2448 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714740 | 3 | ADD | R13D,EAX | 4403e8 | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714757 | 3 | ADD | R13D,EAX | 4403e8 | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714781 | 3 | MOV | R15D,EAX | 448bf8 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714784 | 5 | CALL | 0x140001070 | e84bfaffff | ff00000000 | 4 | 1 | 0 | 5368713328 | 3 | sleigh | operands=1, flow=4, target=5368713328, pcode=0 |
| ram | 5368714794 | 3 | MOV | R14D,EAX | 448bf0 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714797 | 5 | CALL | 0x140001090 | e85efaffff | ff00000000 | 4 | 1 | 0 | 5368713360 | 3 | sleigh | operands=1, flow=4, target=5368713360, pcode=0 |
| ram | 5368714802 | 6 | MOV | ECX,dword ptr [0x140003000] | 8b0dc8190000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714808 | 3 | ADD | R14D,EAX | 4403f0 | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714816 | 6 | MOV | ECX,dword ptr [0x140003000] | 8b0dba190000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714822 | 2 | MOV | EDI,EAX | 8bf8 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714824 | 5 | CALL | 0x140001260 | e813fcffff | ff00000000 | 4 | 1 | 0 | 5368713824 | 3 | sleigh | operands=1, flow=4, target=5368713824, pcode=0 |
| ram | 5368714831 | 3 | LEA | ECX,[RBP + 0x2] | 8d4d02 | ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714839 | 2 | MOV | ECX,EBP | 8bcd | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714841 | 2 | MOV | ESI,EAX | 8bf0 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714843 | 5 | CALL | 0x140001180 | e820fbffff | ff00000000 | 4 | 1 | 0 | 5368713600 | 3 | sleigh | operands=1, flow=4, target=5368713600, pcode=0 |
| ram | 5368714848 | 7 | MOV | EBP,dword ptr [RSP + 0x110] | 8bac2410010000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714857 | 8 | MOVSS | XMM1, dword ptr [0x14000213c] | f30f100dcb0a0000 | ffffffc700000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714885 | 5 | CALL | 0x140001120 | e896faffff | ff00000000 | 4 | 1 | 0 | 5368713504 | 3 | sleigh | operands=1, flow=4, target=5368713504, pcode=0 |
| ram | 5368714890 | 5 | MOV | EDX,0x3 | ba03000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714895 | 2 | MOV | ECX,EBP | 8bcd | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714897 | 2 | MOV | EBX,EAX | 8bd8 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714899 | 5 | CALL | 0x1400010b0 | e818faffff | ff00000000 | 4 | 1 | 0 | 5368713392 | 3 | sleigh | operands=1, flow=4, target=5368713392, pcode=0 |
| ram | 5368714912 | 2 | ADD | EBX,EAX | 03d8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714919 | 2 | ADD | EBX,ECX | 03d9 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714921 | 5 | CVTTSS2SI | RCX, XMM6 | f3480f2cce | fff8ffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714926 | 2 | ADD | EBX,ECX | 03d9 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714928 | 6 | MOV | ECX,dword ptr [0x140003038] | 8b0d82190000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714934 | 2 | ADD | EDI,EBX | 03fb | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714936 | 2 | ADD | EDI,ESI | 03fe | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714947 | 2 | XOR | ECX,EDI | 33cf | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714949 | 6 | MOV | dword ptr [0x140003038],ECX | 890d6d190000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714967 | 5 | LEA | RCX,[RSP + 0x48] | 488d4c2448 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714989 | 5 | CALL | 0x140001a40 | e84e030000 | ff00000000 | 4 | 1 | 0 | 5368715840 | 3 | sleigh | operands=1, flow=4, target=5368715840, pcode=0 |
| ram | 5368714994 | 8 | LEA | RCX,[RSP + 0x98] | 488d8c2498000000 | f8ffc73800000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715012 | 5 | CALL | 0x140001a50 | e847030000 | ff00000000 | 4 | 1 | 0 | 5368715856 | 3 | sleigh | operands=1, flow=4, target=5368715856, pcode=0 |
| ram | 5368715017 | 8 | MOV | RBX,qword ptr [RSP + 0x118] | 488b9c2418010000 | f8ffc73800000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715027 | 8 | MOVAPS | XMM6, xmmword ptr [RSP + 0xc0] | 0f28b424c0000000 | ffffc73800000000 | 0 | 1 | 0 |  | 7 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715044 | 2 | POP | R14 | 415e | f8f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715046 | 2 | POP | R13 | 415d | f8f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715048 | 2 | POP | R12 | 415c | f8f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715052 | 1 | POP | RBP | 5d | f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715075 | 3 | TEST | RCX,RCX | 4885c9 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715078 | 2 | JNZ | 0x14000174b | 7503 | ff00 | 2 | 1 | 0 | 5368715083 | 2 | sleigh | operands=1, flow=2, target=5368715083, pcode=0 |
| ram | 5368715091 | 3 | MOV | ECX,R8D | 418bc8 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715094 | 3 | AND | ECX,0xf | 83e10f | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715103 | 2 | OR | ECX,EAX | 0bc8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715108 | 5 | AND | EAX,0xffffff01 | 2501ffffff | ff00000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715115 | 2 | OR | ECX,EAX | 0bc8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715120 | 3 | SHR | EAX,0x8 | c1e808 | fff800 | 0 | 1 | 0 |  | 42 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715123 | 3 | OR | ECX,0x1 | 83c901 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715126 | 3 | MOVZX | EDX,AL | 0fb6d0 | ffffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715132 | 4 | MOV | byte ptr [R10 + 0x1],R8B | 45884201 | f8ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715139 | 3 | MOV | EAX,R8D | 418bc0 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715142 | 3 | SHR | EAX,0x8 | c1e808 | fff800 | 0 | 1 | 0 |  | 42 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715148 | 3 | MOVZX | EAX,AL | 0fb6c0 | ffffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715161 | 3 | SHR | EAX,0x4 | c1e804 | fff800 | 0 | 1 | 0 |  | 42 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715172 | 2 | SHR | EAX,0x1 | d1e8 | fff8 | 0 | 1 | 0 |  | 11 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715174 | 4 | AND | R9D,0x1 | 4183e101 | f8fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715178 | 3 | AND | EAX,0x7 | 83e007 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715181 | 2 | ADD | EDX,EAX | 03d0 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715193 | 3 | AND | EAX,0xf | 83e00f | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715203 | 3 | ADD | EAX,R8D | 4103c0 | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715221 | 1 | PUSH | RDI | 57 | f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715222 | 4 | SUB | RSP,0x20 | 4883ec20 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715226 | 5 | CALL | 0x140001000 | e821f8ffff | ff00000000 | 4 | 1 | 0 | 5368713216 | 3 | sleigh | operands=1, flow=4, target=5368713216, pcode=0 |
| ram | 5368715231 | 5 | CALL | 0x140001020 | e83cf8ffff | ff00000000 | 4 | 1 | 0 | 5368713248 | 3 | sleigh | operands=1, flow=4, target=5368713248, pcode=0 |
| ram | 5368715241 | 5 | CALL | 0x140001060 | e872f8ffff | ff00000000 | 4 | 1 | 0 | 5368713312 | 3 | sleigh | operands=1, flow=4, target=5368713312, pcode=0 |
| ram | 5368715266 | 5 | CALL | 0x1400013a0 | e899fbffff | ff00000000 | 4 | 1 | 0 | 5368714144 | 3 | sleigh | operands=1, flow=4, target=5368714144, pcode=0 |
| ram | 5368715271 | 6 | MOV | ECX,dword ptr [0x140003000] | 8b0df3170000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715277 | 7 | LEA | RDI,[0x140002030] | 488d3d1c080000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715287 | 5 | CALL | 0x1400014b0 | e894fcffff | ff00000000 | 4 | 1 | 0 | 5368714416 | 3 | sleigh | operands=1, flow=4, target=5368714416, pcode=0 |
| ram | 5368715292 | 6 | MOV | dword ptr [0x14000302c],EAX | 89050a180000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715298 | 2 | XOR | EBX,EBX | 33db | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715300 | 4 | NOP | dword ptr [RAX] | 0f1f4000 | fffff8ff | 0 | 1 | 0 |  | 0 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715304 | 8 | NOP | dword ptr [RAX + RAX*0x1] | 0f1f840000000000 | ffffff00ffffffff | 0 | 1 | 0 |  | 2 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715312 | 6 | MOV | EDX,dword ptr [0x14000302c] | 8b15f6170000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715331 | 2 | INC | EBX | ffc3 | fff8 | 0 | 1 | 0 |  | 9 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715341 | 3 | CMP | EBX,0x4 | 83fb04 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715346 | 7 | MOV | RAX,qword ptr [0x140003030] | 488b05d7170000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715353 | 10 | MOV | RCX,0x102030405060708 | 48b90807060504030201 | f8f80000000000000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715368 | 3 | XOR | RAX,RCX | 4833c1 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715378 | 7 | MOV | RAX,qword ptr [0x140003030] | 488b05b7170000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |

### SQLite Symbols

- Total rows: 53
- Rows shown: 53
- Sampling: all

| Space | Address | Name | Namespace | Priority |
| --- | --- | --- | --- | --- |
| ram | 5368713328 | ?add@Calculator@demangle_fixture@@QEAAHHH@Z |  | 0 |
| ram | 5368713456 | callback_rotate |  | 0 |
| ram | 5368714016 | engine_abort |  | 0 |
| ram | 5368718008 | engine_au |  | 0 |
| ram | 5368717360 | engine_banner |  | 0 |
| ram | 5368717744 | engine_callbacks |  | 0 |
| ram | 5368721416 | engine_config |  | 0 |
| ram | 5368717472 | engine_difficulty_levels |  | 0 |
| ram | 5368717408 | engine_format |  | 0 |
| ram | 5368717808 | engine_gif |  | 0 |
| ram | 5368721456 | engine_global_ticks |  | 0 |
| ram | 5368713392 | ?combine@overload_fixture@@YAHHH@Z |  | 0 |
| ram | 5368717976 | engine_midi |  | 0 |
| ram | 5368717460 | engine_non_ascii |  | 0 |
| ram | 5368717856 | engine_png |  | 0 |
| ram | 5368717784 | engine_pointer_data |  | 0 |
| ram | 5368721408 | engine_selector |  | 0 |
| ram | 5368717436 | engine_short |  | 0 |
| ram | 5368721452 | engine_state |  | 0 |
| ram | 5368717776 | engine_table_sentinel |  | 0 |
| ram | 5368714416 | engine_tick |  | 0 |
| ram | 5368717448 | engine_unterminated |  | 0 |
| ram | 5368713408 | ?combine@overload_fixture@@YAMMM@Z |  | 0 |
| ram | 5368717928 | engine_wave |  | 0 |
| ram | 5368713216 | filler_engine_a |  | 0 |
| ram | 5368713248 | filler_engine_b |  | 0 |
| ram | 5368713280 | filler_engine_c |  | 0 |
| ram | 5368713312 | filler_engine_d |  | 0 |
| ram | 5368715216 | fixture_entry |  | 0 |
| ram | 5368713872 | invoke_callback |  | 0 |
| ram | 5368713600 | mutual_alpha |  | 0 |
| ram | 5368713648 | mutual_beta |  | 0 |
| ram | 5368713504 | overloaded_sum |  | 0 |
| ram | 5368713360 | ?scale@Calculator@demangle_fixture@@SAHH@Z |  | 0 |
| ram | 5368713520 | overloaded_sum_float |  | 0 |
| ram | 5368713552 | recursive_score |  | 0 |
| ram | 5368714192 | resource_lookup |  | 0 |
| ram | 5368714384 | shutdown_engine |  | 0 |
| ram | 5368713824 | sparse_mode |  | 0 |
| ram | 5368713696 | switch_mode |  | 0 |
| ram | 5368714320 | system_calls |  | 0 |
| ram | 5368713904 | update_entity |  | 0 |
| ram | 5368713984 | update_entity_pointer |  | 0 |
| ram | 5368715072 | update_packet_control_flags |  | 0 |
| ram | 5368714048 | abort_path_one |  | 0 |
| ram | 5368714144 | abort_path_three |  | 0 |
| ram | 5368714096 | abort_path_two |  | 0 |
| ram | 5368713440 | callback_add |  | 0 |
| ram | 5368713472 | callback_mask |  | 0 |
| ram | 5368717312 | GetTickCount | KERNEL32.dll | 0 |
| ram | 5368717320 | ExitProcess | KERNEL32.dll | 0 |
| ram | 5368717328 | OutputDebugStringA | KERNEL32.dll | 0 |
| ram | 5368717344 | LoadStringW | USER32.dll | 0 |

### SQLite Analysis Runs

- Total rows: 1
- Rows shown: 1
- Sampling: all

| Run | Status | Sequence |
| --- | --- | --- |
| analysis-3 | completed | 585 |

### SQLite References

- Total rows: 0
- Rows shown: 0
- Sampling: all

| Source | Target | Kind |
| --- | --- | --- |
| _none_ |

### SQLite Data Objects

- Total rows: 0
- Rows shown: 0
- Sampling: all

| Address | Type | Value |
| --- | --- | --- |
| _none_ |

## Decompilations

- Total results: 10
- Results shown: 10

### `0x140001000` filler_engine_a

- Status: `complete`
- Read revision: 585
- Signature: `C source: void default filler_engine_a(void)`
- Raw instructions: 4
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

void default filler_engine_a(void)

{
  DAT_14000302c = DAT_14000302c + 0x11;
  return;
}

```

```text
0
  Basic Block 0 0x000140001000-0x00014000100f

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001040` filler_engine_c

- Status: `complete`
- Read revision: 585
- Signature: `C source: void default filler_engine_c(void)`
- Raw instructions: 4
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

void default filler_engine_c(void)

{
  DAT_14000302c = DAT_14000302c + 0x33;
  return;
}

```

```text
0
  Basic Block 0 0x000140001040-0x00014000104f

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001060` filler_engine_d

- Status: `complete`
- Read revision: 585
- Signature: `C source: void default filler_engine_d(void)`
- Raw instructions: 4
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

void default filler_engine_d(void)

{
  DAT_14000302c = DAT_14000302c + 0x44;
  return;
}

```

```text
0
  Basic Block 0 0x000140001060-0x00014000106f

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x1400010e0` callback_add

- Status: `complete`
- Read revision: 585
- Signature: `C source: int4 default callback_add(int4 param_1)`
- Raw instructions: 2
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

int4 default callback_add(int4 param_1)

{
  return param_1 + 0x11;
}

```

```text
0
  Basic Block 0 0x0001400010e0-0x0001400010e3

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001100` callback_mask

- Status: `complete`
- Read revision: 585
- Signature: `C source: uint4 default callback_mask(uint4 param_1)`
- Raw instructions: 4
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

uint4 default callback_mask(uint4 param_1)

{
  return (param_1 ^ 0xffa5a5a5) & 0xffffff;
}

```

```text
0
  Basic Block 0 0x000140001100-0x00014000110e

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001150` recursive_score

- Status: `complete`
- Read revision: 585
- Signature: `C source: int4 default recursive_score(int4 param_1)`
- Raw instructions: 15
- Control-flow chars: 169
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

int4 default recursive_score(int4 param_1)

{
  int4 iVar1;

  if (param_1 < 2) {
    return 1;
  }
  iVar1 = recursive_score(param_1 + -1);
  return iVar1 + param_1;
}

```

```text
0
  If (no exit) block 0
    Basic Block 0 0x000140001150-0x00014000115b
    Basic Block 2 0x00014000115d-0x000140001167
    Basic Block 1 0x000140001168-0x000140001176

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x1400011e0` switch_mode

- Status: `complete`
- Read revision: 585
- Signature: `C source: undefined8 default switch_mode(undefined4 param_1)`
- Raw instructions: 9
- Control-flow chars: 499
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

undefined8 default switch_mode(undefined4 param_1)

{
  switch(param_1) {
  case 0:
    return 10;
  case 1:
    return 0x14;
  case 2:
    return 0x1e;
  case 3:
    return 0x28;
  case 4:
    return 0x32;
  case 5:
    return 0x3c;
  case 6:
    return 0x46;
  case 7:
    return 0x50;
  default:
    return 0xffffffff;
  }
}

```

```text
0
  Switch block 0
    Basic Block 0 0x0001400011e0-0x0001400011f9
    Basic Block 9 0x0001400011fb-0x000140001200
    Basic Block 8 0x000140001201-0x000140001206
    Basic Block 7 0x000140001207-0x00014000120c
    Basic Block 6 0x00014000120d-0x000140001212
    Basic Block 5 0x000140001213-0x000140001218
    Basic Block 4 0x000140001219-0x00014000121e
    Basic Block 3 0x00014000121f-0x000140001224
    Basic Block 2 0x000140001225-0x00014000122a
    Basic Block 1 0x00014000122b-0x000140001230

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x1400012b0` update_entity

- Status: `complete`
- Read revision: 585
- Signature: `C source: uint8 default update_entity(int8 *param_1)`
- Raw instructions: 19
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

uint8 default update_entity(int8 *param_1)

{
  uint4 uVar1;
  char *pcVar2;
  uint8 uVar3;

  uVar1 = (**(code **)*param_1)();
  uVar3 = (uint8)uVar1;
  pcVar2 = (char *)(**(code **)(*param_1 + 8))(param_1);
  DAT_14000302c = DAT_14000302c ^ (int4)*pcVar2;
  return uVar3 & 0xffffffff;
}

```

```text
0
  Basic Block 0 0x0001400012b0-0x0001400012ea

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001300` update_entity_pointer

- Status: `complete`
- Read revision: 585
- Signature: `C source: undefined8 default update_entity_pointer(int8 param_1,int4 param_2)`
- Raw instructions: 6
- Control-flow chars: 169
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

undefined8 default update_entity_pointer(int8 param_1,int4 param_2)

{
  undefined8 xVar1;

  if (param_1 == 0) {
    return 0xffffffff;
  }
  xVar1 = update_entity(param_1,param_2 + 1);
  return xVar1;
}

```

```text
0
  If (no exit) block 0
    Basic Block 0 0x000140001300-0x000140001303
    Basic Block 2 0x000140001305-0x000140001308
    Basic Block 1 0x000140001309-0x00014000130b

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001320` engine_abort

- Status: `complete`
- Read revision: 585
- Signature: `C source: void default engine_abort(void)`
- Raw instructions: 5
- Control-flow chars: 141
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

void default engine_abort(void)

{
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
}

```

```text
0
  List block 0
    Basic Block 0 0x000140001320-0x000140001320
    Infinite loop block 1
      Basic Block 1 0x000140001322-0x000140001333

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_
