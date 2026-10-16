# ReCode Integration Report

- **Status:** PASS
- **Test:** `ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport`
- **Fixture:** `services/analyzers/tests/data/test_analyzers_integration.exe`
- **SQLite projection:** `build/test-reports/project/projection.sqlite`
- **Sampling seed:** `0x415243485f504531`
- **Limits:** functions=50, decompilations=10, instructions=1000, sqlite_instructions=200, text_chars=100
- **Load revision:** 649
- **Analysis revision:** 655
- **Analyzer profile:** full (35 registered)
- **Entity profile:** complete
- **SQLite checkpoint:** 655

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

- Revision: 655
- Functions: 34
- Instructions: 550
- Memory regions: 7
- Symbols: 56
- Data objects: 0

### Functions and Signatures

- Total rows: 34
- Rows shown: 34
- Sampling: all

| Space | Entry | Name | Namespace | External | No return | Status | Instructions | Body | Signature (return, parameters, ABI) | Structure |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ram | 5368713216 | filler_engine_a |  | false | false | decoded | 4 | ram:5368713216-5368713231 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713248 | filler_engine_b |  | false | false | decoded | 4 | ram:5368713248-5368713263 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713280 | filler_engine_c |  | false | false | decoded | 4 | ram:5368713280-5368713295 | C source: void filler_engine_c(void) | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713312 | filler_engine_d |  | false | false | decoded | 4 | ram:5368713312-5368713327 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713328 | ?add@Calculator@demangle_fixture@@QEAAHHH@Z |  | false | false | decoded | 4 | ram:5368713328-5368713344 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713360 | ?scale@Calculator@demangle_fixture@@SAHH@Z |  | false | false | decoded | 4 | ram:5368713360-5368713375 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713392 | ?combine@overload_fixture@@YAHHH@Z |  | false | false | decoded | 3 | ram:5368713392-5368713397 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713408 | ?combine@overload_fixture@@YAMMM@Z |  | false | false | decoded | 4 | ram:5368713408-5368713424 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713440 | callback_add |  | false | false | decoded | 2 | ram:5368713440-5368713443 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713456 | callback_rotate |  | false | false | decoded | 3 | ram:5368713456-5368713461 | C source: uint4 callback_rotate(uint4 param_1) | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713472 | callback_mask |  | false | false | decoded | 4 | ram:5368713472-5368713486 | C source: uint4 callback_mask(uint4 param_1) | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713504 | overloaded_sum |  | false | false | decoded | 3 | ram:5368713504-5368713509 | C source: int4 overloaded_sum(int4 param_1,int4 param_2) | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713520 | overloaded_sum_float |  | false | false | decoded | 4 | ram:5368713520-5368713540 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713552 | recursive_score |  | false | false | decoded | 15 | ram:5368713552-5368713590 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368713600 | mutual_alpha |  | false | false | decoded | 11 | ram:5368713600-5368713631 | C source: int4 mutual_alpha(int4 param_1) | blocks=3, thunk=<none>, variables=0 |
| ram | 5368713648 | mutual_beta |  | false | false | decoded | 11 | ram:5368713648-5368713680 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368713696 | switch_mode |  | false | false | decoded | 9 | ram:5368713696-5368713722,ram:5368713771-5368713776 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368713824 | sparse_mode |  | false | false | decoded | 13 | ram:5368713824-5368713862 | C source: undefined8 sparse_mode(int4 param_1) | blocks=6, thunk=<none>, variables=0 |
| ram | 5368713872 | invoke_callback |  | false | false | decoded | 6 | ram:5368713872-5368713892 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713904 | update_entity |  | false | false | decoded | 19 | ram:5368713904-5368713962 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713984 | update_entity_pointer |  | false | false | decoded | 6 | ram:5368713984-5368713999 | C source: undefined8 update_entity_pointer(int8 param_1,int4 param_2) | blocks=3, thunk=<none>, variables=0 |
| ram | 5368714016 | snapshot_damage |  | false | false | decoded | 8 | ram:5368714016-5368714035 | C source: int4 snapshot_damage(int8 param_1,int4 param_2) | blocks=3, thunk=<none>, variables=0 |
| ram | 5368714048 | engine_abort |  | false | false | decoded | 5 | ram:5368714048-5368714068 | C source: void engine_abort(void) | blocks=2, thunk=<none>, variables=0 |
| ram | 5368714080 | abort_path_one |  | false | false | decoded | 19 | ram:5368714080-5368714127 | C source: void abort_path_one(void) | blocks=3, thunk=<none>, variables=0 |
| ram | 5368714128 | abort_path_two |  | false | false | decoded | 18 | ram:5368714128-5368714175 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368714176 | abort_path_three |  | false | false | decoded | 18 | ram:5368714176-5368714223 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368714224 | resource_lookup |  | false | false | decoded | 27 | ram:5368714224-5368714343 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368714352 | system_calls |  | false | false | decoded | 10 | ram:5368714352-5368714398 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368714416 | shutdown_engine |  | false | false | decoded | 19 | ram:5368714416-5368714447 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368714448 | engine_tick |  | false | false | decoded | 148 | ram:5368714448-5368715085 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368715104 | update_packet_control_flags |  | false | false | decoded | 49 | ram:5368715104-5368715238 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368715248 | snapshot_eight_argument_callee |  | false | false | decoded | 8 | ram:5368715248-5368715273 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368715280 | snapshot_eight_argument_caller |  | false | false | decoded | 13 | ram:5368715280-5368715333 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368715344 | fixture_entry |  | false | false | decoded | 71 | ram:5368715344-5368715683 | <none> | blocks=3, thunk=<none>, variables=0 |

### SQLite Event Types

- Total rows: 7
- Rows shown: 7
- Sampling: all

| Event type | Rows |
| --- | --- |
| AnalysisRunStateChanged | 6 |
| FunctionStateChanged | 34 |
| ListingStateChanged | 550 |
| MemoryStateChanged | 7 |
| ProjectCreated | 1 |
| ProjectInputsChanged | 1 |
| SymbolStateChanged | 56 |

### SQLite Event Records

- Total rows: 655
- Rows shown: 100
- Sampling: stable-random

| Sequence | Event type | Service | Payload |
| --- | --- | --- | --- |
| 8 | MemoryStateChanged | pe_loader | id=memory-5;space=ram;start=5368729600;end=5368730623;name=.rsrc;r=1;w=0;x=0; |
| 12 | SymbolStateChanged | symbol | id=export-3;address=5368713408;address_space=ram;external_identity=;name=?combine@overload_fixtur... |
| 16 | SymbolStateChanged | symbol | id=export-7;address=5368714128;address_space=ram;external_identity=;name=abort_path_two;namespace... |
| 18 | SymbolStateChanged | symbol | id=export-9;address=5368713472;address_space=ram;external_identity=;name=callback_mask;namespace=... |
| 28 | SymbolStateChanged | symbol | id=export-19;address=5368721456;address_space=ram;external_identity=;name=engine_global_ticks;nam... |
| 31 | SymbolStateChanged | symbol | id=export-22;address=5368717856;address_space=ram;external_identity=;name=engine_png;namespace=;k... |
| 36 | SymbolStateChanged | symbol | id=export-27;address=5368717776;address_space=ram;external_identity=;name=engine_table_sentinel;n... |
| 38 | SymbolStateChanged | symbol | id=export-29;address=5368717448;address_space=ram;external_identity=;name=engine_unterminated;nam... |
| 53 | SymbolStateChanged | symbol | id=export-44;address=5368714016;address_space=ram;external_identity=;name=snapshot_damage;namespa... |
| 54 | SymbolStateChanged | symbol | id=export-45;address=5368715248;address_space=ram;external_identity=;name=snapshot_eight_argument... |
| 58 | SymbolStateChanged | symbol | id=export-49;address=5368714352;address_space=ram;external_identity=;name=system_calls;namespace=... |
| 68 | ListingStateChanged | sleigh | id=instruction-ram-5368715350;space=ram;address=5368715350;length=4;mnemonic=SUB;assembly=RSP,0x6... |
| 81 | ListingStateChanged | sleigh | id=instruction-ram-5368715415;space=ram;address=5368715415;length=5;mnemonic=CALL;assembly=0x1400... |
| 90 | ListingStateChanged | sleigh | id=instruction-ram-5368715459;space=ram;address=5368715459;length=2;mnemonic=INC;assembly=EBX;byt... |
| 95 | ListingStateChanged | sleigh | id=instruction-ram-5368715474;space=ram;address=5368715474;length=5;mnemonic=MOV;assembly=EDX,0x2... |
| 108 | ListingStateChanged | sleigh | id=instruction-ram-5368715544;space=ram;address=5368715544;length=5;mnemonic=LEA;assembly=RCX,[RS... |
| 116 | ListingStateChanged | sleigh | id=instruction-ram-5368715585;space=ram;address=5368715585;length=5;mnemonic=MOV;assembly=EDX,0x7... |
| 119 | ListingStateChanged | sleigh | id=instruction-ram-5368715594;space=ram;address=5368715594;length=6;mnemonic=MOV;assembly=dword p... |
| 120 | ListingStateChanged | sleigh | id=instruction-ram-5368715600;space=ram;address=5368715600;length=5;mnemonic=CALL;assembly=0x1400... |
| 131 | ListingStateChanged | sleigh | id=instruction-ram-5368715661;space=ram;address=5368715661;length=7;mnemonic=MOV;assembly=qword p... |
| 139 | ListingStateChanged | sleigh | id=instruction-ram-5368713332;space=ram;address=5368713332;length=6;mnemonic=MOV;assembly=dword p... |
| 140 | ListingStateChanged | sleigh | id=instruction-ram-5368713338;space=ram;address=5368713338;length=6;mnemonic=MOV;assembly=EAX,dwo... |
| 142 | FunctionStateChanged | sleigh | block.0.id=function-5368713328.block.0;block.0.instruction.0=5368713328;block.0.instruction.1=536... |
| 157 | ListingStateChanged | sleigh | id=instruction-ram-5368714080;space=ram;address=5368714080;length=4;mnemonic=SUB;assembly=RSP,0x2... |
| 161 | ListingStateChanged | sleigh | id=instruction-ram-5368714095;space=ram;address=5368714095;length=6;mnemonic=MOV;assembly=EAX,dwo... |
| 162 | ListingStateChanged | sleigh | id=instruction-ram-5368714101;space=ram;address=5368714101;length=2;mnemonic=INC;assembly=EAX;byt... |
| 164 | ListingStateChanged | sleigh | id=instruction-ram-5368714109;space=ram;address=5368714109;length=4;mnemonic=ADD;assembly=RSP,0x2... |
| 183 | ListingStateChanged | sleigh | id=instruction-ram-5368714200;space=ram;address=5368714200;length=6;mnemonic=MOV;assembly=dword p... |
| 185 | ListingStateChanged | sleigh | id=instruction-ram-5368714210;space=ram;address=5368714210;length=1;mnemonic=RET;assembly=;bytes=... |
| 190 | ListingStateChanged | sleigh | id=instruction-ram-5368714219;space=ram;address=5368714219;length=1;mnemonic=INT3;assembly=;bytes... |
| 200 | ListingStateChanged | sleigh | id=instruction-ram-5368714143;space=ram;address=5368714143;length=6;mnemonic=MOV;assembly=EAX,dwo... |
| 218 | ListingStateChanged | sleigh | id=instruction-ram-5368713472;space=ram;address=5368713472;length=6;mnemonic=XOR;assembly=ECX,0xf... |
| 228 | ListingStateChanged | sleigh | id=instruction-ram-5368714050;space=ram;address=5368714050;length=6;mnemonic=MOV;assembly=EAX,dwo... |
| 230 | ListingStateChanged | sleigh | id=instruction-ram-5368714061;space=ram;address=5368714061;length=6;mnemonic=MOV;assembly=dword p... |
| 251 | ListingStateChanged | sleigh | id=instruction-ram-5368714515;space=ram;address=5368714515;length=7;mnemonic=MOV;assembly=R8,qwor... |
| 268 | ListingStateChanged | sleigh | id=instruction-ram-5368714606;space=ram;address=5368714606;length=5;mnemonic=MOV;assembly=EDX,0x7... |
| 274 | ListingStateChanged | sleigh | id=instruction-ram-5368714636;space=ram;address=5368714636;length=5;mnemonic=CALL;assembly=0x1400... |
| 278 | ListingStateChanged | sleigh | id=instruction-ram-5368714653;space=ram;address=5368714653;length=3;mnemonic=AND;assembly=ECX,0x1... |
| 284 | ListingStateChanged | sleigh | id=instruction-ram-5368714681;space=ram;address=5368714681;length=5;mnemonic=MOV;assembly=EDX,0x5... |
| 285 | ListingStateChanged | sleigh | id=instruction-ram-5368714686;space=ram;address=5368714686;length=5;mnemonic=LEA;assembly=RCX,[RS... |
| 286 | ListingStateChanged | sleigh | id=instruction-ram-5368714691;space=ram;address=5368714691;length=3;mnemonic=MOV;assembly=R12D,EA... |
| 298 | ListingStateChanged | sleigh | id=instruction-ram-5368714749;space=ram;address=5368714749;length=5;mnemonic=CALL;assembly=0x1400... |
| 302 | ListingStateChanged | sleigh | id=instruction-ram-5368714767;space=ram;address=5368714767;length=5;mnemonic=LEA;assembly=RCX,[RS... |
| 303 | ListingStateChanged | sleigh | id=instruction-ram-5368714772;space=ram;address=5368714772;length=3;mnemonic=ADD;assembly=R13D,EA... |
| 307 | ListingStateChanged | sleigh | id=instruction-ram-5368714789;space=ram;address=5368714789;length=3;mnemonic=ADD;assembly=R13D,EA... |
| 311 | ListingStateChanged | sleigh | id=instruction-ram-5368714811;space=ram;address=5368714811;length=2;mnemonic=MOV;assembly=EDX,EDI... |
| 327 | ListingStateChanged | sleigh | id=instruction-ram-5368714873;space=ram;address=5368714873;length=2;mnemonic=MOV;assembly=ESI,EAX... |
| 329 | ListingStateChanged | sleigh | id=instruction-ram-5368714880;space=ram;address=5368714880;length=7;mnemonic=MOV;assembly=EBP,dwo... |
| 333 | ListingStateChanged | sleigh | id=instruction-ram-5368714901;space=ram;address=5368714901;length=3;mnemonic=CVTDQ2PS;assembly=XM... |
| 338 | ListingStateChanged | sleigh | id=instruction-ram-5368714917;space=ram;address=5368714917;length=5;mnemonic=CALL;assembly=0x1400... |
| 350 | ListingStateChanged | sleigh | id=instruction-ram-5368714966;space=ram;address=5368714966;length=2;mnemonic=ADD;assembly=EDI,EBX... |
| 352 | ListingStateChanged | sleigh | id=instruction-ram-5368714970;space=ram;address=5368714970;length=3;mnemonic=ADD;assembly=EDI,R14... |
| 362 | ListingStateChanged | sleigh | id=instruction-ram-5368715011;space=ram;address=5368715011;length=5;mnemonic=CALL;assembly=0x1400... |
| 363 | ListingStateChanged | sleigh | id=instruction-ram-5368715016;space=ram;address=5368715016;length=5;mnemonic=LEA;assembly=RCX,[RS... |
| 364 | ListingStateChanged | sleigh | id=instruction-ram-5368715021;space=ram;address=5368715021;length=5;mnemonic=CALL;assembly=0x1400... |
| 373 | ListingStateChanged | sleigh | id=instruction-ram-5368715074;space=ram;address=5368715074;length=2;mnemonic=POP;assembly=R15;byt... |
| 374 | ListingStateChanged | sleigh | id=instruction-ram-5368715076;space=ram;address=5368715076;length=2;mnemonic=POP;assembly=R14;byt... |
| 398 | ListingStateChanged | sleigh | id=instruction-ram-5368713318;space=ram;address=5368713318;length=3;mnemonic=ADD;assembly=EAX,0x4... |
| 401 | FunctionStateChanged | sleigh | block.0.id=function-5368713312.block.0;block.0.instruction.0=5368713312;block.0.instruction.1=536... |
| 407 | ListingStateChanged | sleigh | id=instruction-ram-5368713890;space=ram;address=5368713890;length=3;mnemonic=JMP;assembly=RAX;byt... |
| 426 | ListingStateChanged | sleigh | id=instruction-ram-5368713665;space=ram;address=5368713665;length=1;mnemonic=RET;assembly=;bytes=... |
| 427 | ListingStateChanged | sleigh | id=instruction-ram-5368713666;space=ram;address=5368713666;length=2;mnemonic=DEC;assembly=ECX;byt... |
| 429 | ListingStateChanged | sleigh | id=instruction-ram-5368713673;space=ram;address=5368713673;length=3;mnemonic=ADD;assembly=EAX,0x2... |
| 448 | ListingStateChanged | sleigh | id=instruction-ram-5368713570;space=ram;address=5368713570;length=4;mnemonic=ADD;assembly=RSP,0x2... |
| 451 | ListingStateChanged | sleigh | id=instruction-ram-5368713576;space=ram;address=5368713576;length=2;mnemonic=DEC;assembly=ECX;byt... |
| 465 | ListingStateChanged | sleigh | id=instruction-ram-5368714255;space=ram;address=5368714255;length=4;mnemonic=MOVUPS;assembly=xmmw... |
| 471 | ListingStateChanged | sleigh | id=instruction-ram-5368714279;space=ram;address=5368714279;length=4;mnemonic=MOVUPS;assembly=xmmw... |
| 479 | ListingStateChanged | sleigh | id=instruction-ram-5368714316;space=ram;address=5368714316;length=6;mnemonic=CALL;assembly=qword ... |
| 486 | ListingStateChanged | sleigh | id=instruction-ram-5368714416;space=ram;address=5368714416;length=4;mnemonic=SUB;assembly=RSP,0x2... |
| 487 | ListingStateChanged | sleigh | id=instruction-ram-5368714420;space=ram;address=5368714420;length=6;mnemonic=MOV;assembly=ECX,dwo... |
| 489 | ListingStateChanged | sleigh | id=instruction-ram-5368714432;space=ram;address=5368714432;length=1;mnemonic=INT3;assembly=;bytes... |
| 502 | ListingStateChanged | sleigh | id=instruction-ram-5368714445;space=ram;address=5368714445;length=1;mnemonic=INT3;assembly=;bytes... |
| 504 | ListingStateChanged | sleigh | id=instruction-ram-5368714447;space=ram;address=5368714447;length=1;mnemonic=INT3;assembly=;bytes... |
| 509 | ListingStateChanged | sleigh | id=instruction-ram-5368714026;space=ram;address=5368714026;length=1;mnemonic=RET;assembly=;bytes=... |
| 513 | ListingStateChanged | sleigh | id=instruction-ram-5368714035;space=ram;address=5368714035;length=1;mnemonic=RET;assembly=;bytes=... |
| 520 | ListingStateChanged | sleigh | id=instruction-ram-5368715265;space=ram;address=5368715265;length=4;mnemonic=ADD;assembly=EAX,dwo... |
| 521 | ListingStateChanged | sleigh | id=instruction-ram-5368715269;space=ram;address=5368715269;length=4;mnemonic=ADD;assembly=EAX,dwo... |
| 538 | ListingStateChanged | sleigh | id=instruction-ram-5368713824;space=ram;address=5368713824;length=3;mnemonic=CMP;assembly=ECX,-0x... |
| 545 | ListingStateChanged | sleigh | id=instruction-ram-5368713847;space=ram;address=5368713847;length=3;mnemonic=CMOVNZ;assembly=EAX,... |
| 549 | ListingStateChanged | sleigh | id=instruction-ram-5368713857;space=ram;address=5368713857;length=5;mnemonic=MOV;assembly=EAX,0x1... |
| 552 | ListingStateChanged | sleigh | id=instruction-ram-5368713696;space=ram;address=5368713696;length=3;mnemonic=CMP;assembly=ECX,0x7... |
| 559 | ListingStateChanged | sleigh | id=instruction-ram-5368713771;space=ram;address=5368713771;length=5;mnemonic=MOV;assembly=EAX,0xf... |
| 562 | ListingStateChanged | sleigh | id=instruction-ram-5368714352;space=ram;address=5368714352;length=4;mnemonic=SUB;assembly=RSP,0x2... |
| 570 | ListingStateChanged | sleigh | id=instruction-ram-5368714394;space=ram;address=5368714394;length=4;mnemonic=ADD;assembly=RSP,0x2... |
| 571 | ListingStateChanged | sleigh | id=instruction-ram-5368714398;space=ram;address=5368714398;length=1;mnemonic=RET;assembly=;bytes=... |
| 578 | ListingStateChanged | sleigh | id=instruction-ram-5368713920;space=ram;address=5368713920;length=2;mnemonic=CALL;assembly=qword ... |
| 581 | ListingStateChanged | sleigh | id=instruction-ram-5368713928;space=ram;address=5368713928;length=2;mnemonic=MOV;assembly=EDI,EAX... |
| 588 | ListingStateChanged | sleigh | id=instruction-ram-5368713951;space=ram;address=5368713951;length=6;mnemonic=MOV;assembly=dword p... |
| 605 | ListingStateChanged | sleigh | id=instruction-ram-5368715115;space=ram;address=5368715115;length=3;mnemonic=MOV;assembly=R9D,dwo... |
| 609 | ListingStateChanged | sleigh | id=instruction-ram-5368715126;space=ram;address=5368715126;length=3;mnemonic=AND;assembly=ECX,0xf... |
| 612 | ListingStateChanged | sleigh | id=instruction-ram-5368715135;space=ram;address=5368715135;length=2;mnemonic=OR;assembly=ECX,EAX;... |
| 616 | ListingStateChanged | sleigh | id=instruction-ram-5368715147;space=ram;address=5368715147;length=2;mnemonic=OR;assembly=ECX,EAX;... |
| 621 | ListingStateChanged | sleigh | id=instruction-ram-5368715161;space=ram;address=5368715161;length=3;mnemonic=MOV;assembly=dword p... |
| 629 | ListingStateChanged | sleigh | id=instruction-ram-5368715185;space=ram;address=5368715185;length=2;mnemonic=SHR;assembly=ECX,0x1... |
| 631 | ListingStateChanged | sleigh | id=instruction-ram-5368715190;space=ram;address=5368715190;length=3;mnemonic=AND;assembly=ECX,0x7... |
| 633 | ListingStateChanged | sleigh | id=instruction-ram-5368715196;space=ram;address=5368715196;length=3;mnemonic=AND;assembly=EAX,0xf... |
| 638 | ListingStateChanged | sleigh | id=instruction-ram-5368715210;space=ram;address=5368715210;length=3;mnemonic=AND;assembly=EAX,0x7... |
| 645 | ListingStateChanged | sleigh | id=instruction-ram-5368715230;space=ram;address=5368715230;length=2;mnemonic=ADD;assembly=EAX,ECX... |
| 649 | FunctionStateChanged | sleigh | block.0.id=function-5368715104.block.0;block.0.instruction.0=5368715104;block.0.instruction.1=536... |
| 652 | AnalysisRunStateChanged | runtime.analysis | run=analysis-5;status=started; |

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

- Total rows: 34
- Rows shown: 34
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
| ram | 5368714016 | 5368714035 | snapshot_damage | decoded | sleigh |
| ram | 5368714048 | 5368714068 | engine_abort | decoded | sleigh |
| ram | 5368714080 | 5368714127 | abort_path_one | decoded | sleigh |
| ram | 5368714128 | 5368714175 | abort_path_two | decoded | sleigh |
| ram | 5368714176 | 5368714223 | abort_path_three | decoded | sleigh |
| ram | 5368714224 | 5368714343 | resource_lookup | decoded | sleigh |
| ram | 5368714352 | 5368714398 | system_calls | decoded | sleigh |
| ram | 5368714416 | 5368714447 | shutdown_engine | decoded | sleigh |
| ram | 5368714448 | 5368715085 | engine_tick | decoded | sleigh |
| ram | 5368715104 | 5368715238 | update_packet_control_flags | decoded | sleigh |
| ram | 5368715248 | 5368715273 | snapshot_eight_argument_callee | decoded | sleigh |
| ram | 5368715280 | 5368715333 | snapshot_eight_argument_caller | decoded | sleigh |
| ram | 5368715344 | 5368715683 | fixture_entry | decoded | sleigh |

### SQLite Instructions

- Total rows: 550
- Rows shown: 200
- Sampling: stable-random

| Space | Address | Length | Mnemonic | Assembly | Bytes | Mask | Flow | Fallthrough | Terminal | Target | P-code | Producer | Metadata |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ram | 5368713222 | 3 | ADD | EAX,0x11 | 83c011 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713225 | 6 | MOV | dword ptr [0x14000302c],EAX | 89051d200000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713280 | 6 | MOV | EAX,dword ptr [0x14000302c] | 8b05e61f0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713289 | 6 | MOV | dword ptr [0x14000302c],EAX | 8905dd1f0000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713318 | 3 | ADD | EAX,0x44 | 83c044 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713344 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713360 | 3 | LEA | EAX,[RCX + RCX*0x2] | 8d0449 | ffc700 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713416 | 4 | ADDSS | XMM0, XMM0 | f30f58c0 | ffffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713420 | 4 | ADDSS | XMM0, XMM1 | f30f58c1 | ffffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713424 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713443 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713456 | 3 | ROL | ECX,0x3 | c1c103 | fff800 | 0 | 1 | 0 |  | 24 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713459 | 2 | MOV | EAX,ECX | 8bc1 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713472 | 6 | XOR | ECX,0xffa5a5a5 | 81f1a5a5a5ff | fff800000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713507 | 2 | ADD | EAX,ECX | 03c1 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713528 | 8 | MULSS | XMM1, dword ptr [0x140002134] | f30f590df40f0000 | ffffffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713536 | 4 | ADDSS | XMM0, XMM1 | f30f58c1 | ffffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713540 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713570 | 4 | ADD | RSP,0x20 | 4883c420 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713578 | 5 | CALL | 0x140001150 | e8e1ffffff | ff00000000 | 4 | 1 | 0 | 5368713552 | 3 | sleigh | operands=1, flow=4, target=5368713552, pcode=0 |
| ram | 5368713608 | 5 | MOV | EAX,0x2 | b802000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713613 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713652 | 2 | TEST | ECX,ECX | 85c9 | ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713661 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713665 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713680 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713699 | 2 | JA | 0x14000122b | 7746 | ff00 | 2 | 1 | 0 | 5368713771 | 3 | sleigh | operands=1, flow=2, target=5368713771, pcode=0 |
| ram | 5368713718 | 3 | ADD | RCX,RDX | 4803ca | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713721 | 2 | JMP | RCX | ffe1 | fff8 | 5 | 0 | 1 |  | 1 | sleigh | operands=1, flow=5, target=<none>, pcode=0 |
| ram | 5368713827 | 2 | JZ | 0x140001281 | 741c | ff00 | 2 | 1 | 0 | 5368713857 | 1 | sleigh | operands=1, flow=2, target=5368713857, pcode=0 |
| ram | 5368713836 | 5 | MOV | EAX,0x3 | b803000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713850 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713856 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713862 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713872 | 2 | MOV | EAX,ECX | 8bc1 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713881 | 3 | AND | EAX,0x3 | 83e003 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713884 | 4 | MOV | RAX,qword ptr [RCX + RAX*0x8] | 488b04c1 | f8ffc700 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713890 | 3 | JMP | RAX | 48ffe0 | f8fff8 | 5 | 0 | 1 |  | 1 | sleigh | operands=1, flow=5, target=<none>, pcode=0 |
| ram | 5368713910 | 4 | SUB | RSP,0x20 | 4883ec20 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713930 | 3 | CALL | qword ptr [RDX + 0x8] | ff5208 | fff800 | 6 | 1 | 0 |  | 6 | sleigh | operands=1, flow=6, target=<none>, pcode=0 |
| ram | 5368713933 | 6 | MOV | EDX,dword ptr [0x14000302c] | 8b15591d0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713939 | 5 | MOV | RBX,qword ptr [RSP + 0x30] | 488b5c2430 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713944 | 3 | MOVSX | ECX,byte ptr [RAX] | 0fbe08 | ffffc0 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713947 | 2 | MOV | EAX,EDI | 8bc7 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713949 | 2 | XOR | EDX,ECX | 33d1 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713951 | 6 | MOV | dword ptr [0x14000302c],EDX | 8915471d0000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713962 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713987 | 2 | JNZ | 0x140001309 | 7504 | ff00 | 2 | 1 | 0 | 5368713993 | 2 | sleigh | operands=1, flow=2, target=5368713993, pcode=0 |
| ram | 5368713995 | 5 | JMP | 0x1400012b0 | e9a0ffffff | ff00000000 | 1 | 0 | 1 | 5368713904 | 1 | sleigh | operands=1, flow=1, target=5368713904, pcode=0 |
| ram | 5368714019 | 2 | JNZ | 0x14000132b | 7506 | ff00 | 2 | 1 | 0 | 5368714027 | 2 | sleigh | operands=1, flow=2, target=5368714027, pcode=0 |
| ram | 5368714035 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368714048 | 2 | NOP |  | 6690 | ffff | 0 | 1 | 0 |  | 0 | sleigh | operands=0, flow=0, target=<none>, pcode=0 |
| ram | 5368714050 | 6 | MOV | EAX,dword ptr [0x14000302c] | 8b05e41c0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714056 | 5 | XOR | EAX,0xdeadbeef | 35efbeadde | ff00000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714080 | 4 | SUB | RSP,0x28 | 4883ec28 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714084 | 6 | MOV | EAX,dword ptr [0x140003000] | 8b05961c0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714101 | 2 | INC | EAX | ffc0 | fff8 | 0 | 1 | 0 |  | 9 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368714113 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368714120 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714123 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714124 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714141 | 2 | JZ | 0x1400013b3 | 7414 | ff00 | 2 | 1 | 0 | 5368714163 | 1 | sleigh | operands=1, flow=2, target=5368714163, pcode=0 |
| ram | 5368714158 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714169 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714173 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714175 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714206 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714210 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368714224 | 3 | MOV | RAX,RSP | 488bc4 | f8ffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714234 | 3 | XORPS | XMM0, XMM0 | 0f57c0 | ffffc0 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714253 | 2 | XOR | ECX,ECX | 33c9 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714287 | 6 | CALL | qword ptr [0x140002020] | ff15eb0b0000 | ffff00000000 | 6 | 1 | 0 |  | 4 | sleigh | operands=1, flow=6, target=<none>, pcode=0 |
| ram | 5368714293 | 6 | MOV | R9D,0x40 | 41b940000000 | f8f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714316 | 6 | CALL | qword ptr [0x140002020] | ff15ce0b0000 | ffff00000000 | 6 | 1 | 0 |  | 4 | sleigh | operands=1, flow=6, target=<none>, pcode=0 |
| ram | 5368714343 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368714384 | 3 | ADD | RCX,RAX | 4803c8 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714387 | 7 | MOV | qword ptr [0x140003030],RCX | 48890d961b0000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714420 | 6 | MOV | ECX,dword ptr [0x14000302c] | 8b0d721b0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714434 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714437 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714440 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714441 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714443 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714444 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714445 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714446 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714447 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714453 | 4 | MOV | dword ptr [RSP + 0x8],ECX | 894c2408 | ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714464 | 2 | PUSH | R14 | 4156 | f8f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368714475 | 2 | MOV | EAX,ECX | 8bc1 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714477 | 8 | MOVAPS | xmmword ptr [RSP + 0xc0], XMM6 | 0f29b424c0000000 | ffffc73800000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714506 | 7 | MOV | EAX,dword ptr [RSP + 0x128] | 8b842428010000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714515 | 7 | MOV | R8,qword ptr [0x140003030] | 4c8b05161b0000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714522 | 5 | LEA | RCX,[RSP + 0x78] | 488d4c2478 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714530 | 5 | MOV | qword ptr [RSP + 0x30],R8 | 4c89442430 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714545 | 4 | LEA | EDX,[R9 + -0x4f] | 418d51b1 | f8ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714549 | 7 | MOV | byte ptr [RSP + 0x120],AL | 88842420010000 | ffc73800000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714556 | 5 | CALL | 0x140001ac0 | e87f050000 | ff00000000 | 4 | 1 | 0 | 5368715968 | 3 | sleigh | operands=1, flow=4, target=5368715968, pcode=0 |
| ram | 5368714578 | 8 | LEA | RCX,[RSP + 0x98] | 488d8c2498000000 | f8ffc73800000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714586 | 4 | LEA | EDX,[R9 + -0x4e] | 418d51b2 | f8ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714606 | 5 | MOV | EDX,0x7001 | ba01700000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714620 | 5 | MOV | EDX,0x7002 | ba02700000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714643 | 5 | LEA | RAX,[RSP + 0x78] | 488d442478 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714664 | 2 | MOV | EDX,EDI | 8bd7 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714666 | 5 | MOV | qword ptr [RSP + 0x40],RAX | 4889442440 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714676 | 5 | CALL | 0x140001300 | e847fdffff | ff00000000 | 4 | 1 | 0 | 5368713984 | 3 | sleigh | operands=1, flow=4, target=5368713984, pcode=0 |
| ram | 5368714691 | 3 | MOV | R12D,EAX | 448be0 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714704 | 8 | LEA | RCX,[RSP + 0x98] | 488d8c2498000000 | f8ffc73800000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714712 | 5 | CALL | 0x140001c00 | e823060000 | ff00000000 | 4 | 1 | 0 | 5368716288 | 3 | sleigh | operands=1, flow=4, target=5368716288, pcode=0 |
| ram | 5368714730 | 2 | MOV | EDX,EBP | 8bd5 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714754 | 5 | LEA | RCX,[RSP + 0x60] | 488d4c2460 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714759 | 3 | MOV | R13D,EAX | 448be8 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714762 | 5 | CALL | 0x140001c40 | e831060000 | ff00000000 | 4 | 1 | 0 | 5368716352 | 3 | sleigh | operands=1, flow=4, target=5368716352, pcode=0 |
| ram | 5368714775 | 5 | CALL | 0x140001c20 | e804060000 | ff00000000 | 4 | 1 | 0 | 5368716320 | 3 | sleigh | operands=1, flow=4, target=5368716320, pcode=0 |
| ram | 5368714780 | 7 | MOV | EDX,dword ptr [RSP + 0x128] | 8b942428010000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714803 | 8 | LEA | RCX,[RSP + 0x128] | 488d8c2428010000 | f8ffc73800000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714811 | 2 | MOV | EDX,EDI | 8bd7 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714813 | 3 | MOV | R15D,EAX | 448bf8 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714848 | 6 | MOV | ECX,dword ptr [0x140003000] | 8b0d9a190000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714861 | 2 | ADD | EDI,EAX | 03f8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714866 | 5 | CALL | 0x140001150 | e8d9faffff | ff00000000 | 4 | 1 | 0 | 5368713552 | 3 | sleigh | operands=1, flow=4, target=5368713552, pcode=0 |
| ram | 5368714871 | 2 | MOV | ECX,EBP | 8bcd | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714873 | 2 | MOV | ESI,EAX | 8bf0 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714875 | 5 | CALL | 0x140001180 | e800fbffff | ff00000000 | 4 | 1 | 0 | 5368713600 | 3 | sleigh | operands=1, flow=4, target=5368713600, pcode=0 |
| ram | 5368714909 | 2 | MOV | EDX,EDI | 8bd7 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714917 | 5 | CALL | 0x140001120 | e876faffff | ff00000000 | 4 | 1 | 0 | 5368713504 | 3 | sleigh | operands=1, flow=4, target=5368713504, pcode=0 |
| ram | 5368714936 | 8 | MOVZX | ECX,byte ptr [RSP + 0x120] | 0fb68c2420010000 | ffffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714944 | 2 | ADD | EBX,EAX | 03d8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714951 | 2 | ADD | EBX,ECX | 03d9 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714953 | 5 | CVTTSS2SI | RCX, XMM6 | f3480f2cce | fff8ffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714958 | 2 | ADD | EBX,ECX | 03d9 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714966 | 2 | ADD | EDI,EBX | 03fb | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714973 | 3 | ADD | EDI,R15D | 4103ff | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714976 | 3 | ADD | EDI,R13D | 4103fd | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714979 | 2 | XOR | ECX,EDI | 33cf | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714981 | 6 | MOV | dword ptr [0x140003038],ECX | 890d4d190000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714987 | 7 | MOV | RDX,qword ptr [0x140003030] | 488b153e190000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714996 | 3 | ADD | RDX,RCX | 4803d1 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715011 | 5 | CALL | 0x140001b50 | e848040000 | ff00000000 | 4 | 1 | 0 | 5368716112 | 3 | sleigh | operands=1, flow=4, target=5368716112, pcode=0 |
| ram | 5368715044 | 5 | CALL | 0x140001b70 | e847040000 | ff00000000 | 4 | 1 | 0 | 5368716144 | 3 | sleigh | operands=1, flow=4, target=5368716144, pcode=0 |
| ram | 5368715067 | 7 | ADD | RSP,0xd0 | 4881c4d0000000 | f8fff800000000 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715074 | 2 | POP | R15 | 415f | f8f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715076 | 2 | POP | R14 | 415e | f8f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715080 | 2 | POP | R12 | 415c | f8f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715085 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368715107 | 3 | TEST | RCX,RCX | 4885c9 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715112 | 2 | XOR | EAX,EAX | 33c0 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715115 | 3 | MOV | R9D,dword ptr [RCX] | 448b09 | f8ffc0 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715118 | 2 | MOV | EAX,EDX | 8bc2 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715126 | 3 | AND | ECX,0xf | 83e10f | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715135 | 2 | OR | ECX,EAX | 0bc8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715137 | 3 | MOV | EAX,R9D | 418bc1 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715147 | 2 | OR | ECX,EAX | 0bc8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715158 | 3 | MOVZX | EDX,AL | 0fb6d0 | ffffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715164 | 4 | MOV | byte ptr [R10 + 0x1],R8B | 45884201 | f8ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715171 | 3 | MOV | EAX,R8D | 418bc0 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715183 | 2 | ADD | EDX,EAX | 03d0 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715187 | 3 | MOV | EAX,R9D | 418bc1 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715190 | 3 | AND | ECX,0x7 | 83e107 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715193 | 3 | SHR | EAX,0x4 | c1e804 | fff800 | 0 | 1 | 0 |  | 42 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715196 | 3 | AND | EAX,0xf | 83e00f | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715199 | 2 | ADD | EDX,EAX | 03d0 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715218 | 3 | SHR | EAX,0x4 | c1e804 | fff800 | 0 | 1 | 0 |  | 42 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715221 | 4 | AND | R8D,0x1 | 4183e001 | f8fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715238 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368715251 | 3 | ADD | EAX,R8D | 4103c0 | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715254 | 3 | ADD | EAX,R9D | 4103c1 | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715273 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368715280 | 4 | SUB | RSP,0x48 | 4883ec48 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715284 | 7 | MOV | EAX,dword ptr [RSP + 0x88] | 8b842488000000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715295 | 7 | MOV | EAX,dword ptr [RSP + 0x80] | 8b842480000000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715306 | 4 | MOV | EAX,dword ptr [RSP + 0x78] | 8b442478 | ffc73800 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715310 | 4 | MOV | dword ptr [RSP + 0x28],EAX | 89442428 | ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715322 | 5 | CALL | 0x1400017f0 | e8b1ffffff | ff00000000 | 4 | 1 | 0 | 5368715248 | 3 | sleigh | operands=1, flow=4, target=5368715248, pcode=0 |
| ram | 5368715349 | 1 | PUSH | RDI | 57 | f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715354 | 5 | CALL | 0x140001000 | e8a1f7ffff | ff00000000 | 4 | 1 | 0 | 5368713216 | 3 | sleigh | operands=1, flow=4, target=5368713216, pcode=0 |
| ram | 5368715384 | 5 | CALL | 0x140001360 | e8e3faffff | ff00000000 | 4 | 1 | 0 | 5368714080 | 3 | sleigh | operands=1, flow=4, target=5368714080, pcode=0 |
| ram | 5368715394 | 5 | CALL | 0x1400013c0 | e839fbffff | ff00000000 | 4 | 1 | 0 | 5368714176 | 3 | sleigh | operands=1, flow=4, target=5368714176, pcode=0 |
| ram | 5368715412 | 3 | MOV | RDX,RDI | 488bd7 | f8ffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715420 | 6 | MOV | dword ptr [0x14000302c],EAX | 89058a170000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715432 | 8 | NOP | dword ptr [RAX + RAX*0x1] | 0f1f840000000000 | ffffff00ffffffff | 0 | 1 | 0 |  | 2 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715453 | 6 | MOV | ECX,dword ptr [0x14000302c] | 8b0d69170000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715463 | 6 | MOV | dword ptr [0x14000302c],EAX | 89055f170000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715469 | 3 | CMP | EBX,0x4 | 83fb04 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715472 | 2 | JC | 0x1400018b0 | 72de | ff00 | 2 | 1 | 0 | 5368715440 | 1 | sleigh | operands=1, flow=2, target=5368715440, pcode=0 |
| ram | 5368715487 | 8 | MOV | dword ptr [RSP + 0x30],0x7 | c744243007000000 | ffff380000000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715522 | 5 | CALL | 0x140001810 | e809ffffff | ff00000000 | 4 | 1 | 0 | 5368715280 | 3 | sleigh | operands=1, flow=4, target=5368715280, pcode=0 |
| ram | 5368715527 | 6 | MOV | ECX,dword ptr [0x14000302c] | 8b0d1f170000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715541 | 3 | MOV | R8,RDI | 4c8bc7 | f8ffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715544 | 5 | LEA | RCX,[RSP + 0x40] | 488d4c2440 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715549 | 6 | MOV | dword ptr [0x14000302c],EAX | 890509170000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715559 | 5 | CALL | 0x1400019f0 | e8c4000000 | ff00000000 | 4 | 1 | 0 | 5368715760 | 3 | sleigh | operands=1, flow=4, target=5368715760, pcode=0 |
| ram | 5368715569 | 5 | LEA | RCX,[RSP + 0x40] | 488d4c2440 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715574 | 5 | CALL | 0x140001320 | e8e5f9ffff | ff00000000 | 4 | 1 | 0 | 5368714016 | 3 | sleigh | operands=1, flow=4, target=5368714016, pcode=0 |
| ram | 5368715594 | 6 | MOV | dword ptr [0x14000302c],EAX | 8905dc160000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715611 | 2 | XOR | EAX,ECX | 33c1 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715619 | 10 | MOV | RCX,0x102030405060708 | 48b90807060504030201 | f8f80000000000000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715629 | 7 | MOV | RAX,qword ptr [0x140003030] | 488b05bc160000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715644 | 7 | MOV | qword ptr [0x140003030],RAX | 488905ad160000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715658 | 3 | XOR | RAX,RDI | 4833c7 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |

### SQLite Symbols

- Total rows: 56
- Rows shown: 56
- Sampling: all

| Space | Address | Name | Namespace | Priority |
| --- | --- | --- | --- | --- |
| ram | 5368713328 | ?add@Calculator@demangle_fixture@@QEAAHHH@Z |  | 0 |
| ram | 5368713456 | callback_rotate |  | 0 |
| ram | 5368714048 | engine_abort |  | 0 |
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
| ram | 5368714448 | engine_tick |  | 0 |
| ram | 5368717448 | engine_unterminated |  | 0 |
| ram | 5368713408 | ?combine@overload_fixture@@YAMMM@Z |  | 0 |
| ram | 5368717928 | engine_wave |  | 0 |
| ram | 5368713216 | filler_engine_a |  | 0 |
| ram | 5368713248 | filler_engine_b |  | 0 |
| ram | 5368713280 | filler_engine_c |  | 0 |
| ram | 5368713312 | filler_engine_d |  | 0 |
| ram | 5368715344 | fixture_entry |  | 0 |
| ram | 5368713872 | invoke_callback |  | 0 |
| ram | 5368713600 | mutual_alpha |  | 0 |
| ram | 5368713648 | mutual_beta |  | 0 |
| ram | 5368713504 | overloaded_sum |  | 0 |
| ram | 5368713360 | ?scale@Calculator@demangle_fixture@@SAHH@Z |  | 0 |
| ram | 5368713520 | overloaded_sum_float |  | 0 |
| ram | 5368713552 | recursive_score |  | 0 |
| ram | 5368714224 | resource_lookup |  | 0 |
| ram | 5368714416 | shutdown_engine |  | 0 |
| ram | 5368714016 | snapshot_damage |  | 0 |
| ram | 5368715248 | snapshot_eight_argument_callee |  | 0 |
| ram | 5368715280 | snapshot_eight_argument_caller |  | 0 |
| ram | 5368713824 | sparse_mode |  | 0 |
| ram | 5368713696 | switch_mode |  | 0 |
| ram | 5368714352 | system_calls |  | 0 |
| ram | 5368714080 | abort_path_one |  | 0 |
| ram | 5368713904 | update_entity |  | 0 |
| ram | 5368713984 | update_entity_pointer |  | 0 |
| ram | 5368715104 | update_packet_control_flags |  | 0 |
| ram | 5368714176 | abort_path_three |  | 0 |
| ram | 5368714128 | abort_path_two |  | 0 |
| ram | 5368713440 | callback_add |  | 0 |
| ram | 5368713472 | callback_mask |  | 0 |
| ram | 5368717312 | GetTickCount | KERNEL32.dll | 0 |
| ram | 5368717320 | ExitProcess | KERNEL32.dll | 0 |
| ram | 5368717328 | OutputDebugStringA | KERNEL32.dll | 0 |
| ram | 5368717344 | LoadStringW | USER32.dll | 0 |

### SQLite Analysis Runs

- Total rows: 3
- Rows shown: 3
- Sampling: all

| Run | Status | Sequence |
| --- | --- | --- |
| analysis-3 | completed | 651 |
| analysis-5 | completed | 653 |
| analysis-7 | completed | 655 |

### SQLite References

- Total rows: 64
- Rows shown: 64
- Sampling: all

| Source | Target | Kind |
| --- | --- | --- |
| 5368713563 | 5368713576 | 1 |
| 5368713578 | 5368713552 | 4 |
| 5368713606 | 5368713618 | 1 |
| 5368713620 | 5368713648 | 4 |
| 5368713654 | 5368713666 | 1 |
| 5368713668 | 5368713600 | 4 |
| 5368713699 | 5368713771 | 1 |
| 5368713827 | 5368713857 | 1 |
| 5368713832 | 5368713851 | 1 |
| 5368713847 | 5368713850 | 1 |
| 5368713987 | 5368713993 | 1 |
| 5368713995 | 5368713904 | 2 |
| 5368714019 | 5368714027 | 1 |
| 5368714067 | 5368714050 | 2 |
| 5368714093 | 5368714114 | 1 |
| 5368714114 | 5368714048 | 4 |
| 5368714141 | 5368714163 | 1 |
| 5368714163 | 5368714048 | 4 |
| 5368714189 | 5368714211 | 1 |
| 5368714211 | 5368714048 | 4 |
| 5368714556 | 5368715968 | 4 |
| 5368714590 | 5368715808 | 4 |
| 5368714615 | 5368715904 | 4 |
| 5368714636 | 5368715856 | 4 |
| 5368714676 | 5368713984 | 4 |
| 5368714694 | 5368716272 | 4 |
| 5368714712 | 5368716288 | 4 |
| 5368714732 | 5368716192 | 4 |
| 5368714749 | 5368716176 | 4 |
| 5368714762 | 5368716352 | 4 |
| 5368714775 | 5368716320 | 4 |
| 5368714792 | 5368713872 | 4 |
| 5368714816 | 5368713328 | 4 |
| 5368714829 | 5368713360 | 4 |
| 5368714843 | 5368713696 | 4 |
| 5368714856 | 5368713824 | 4 |
| 5368714866 | 5368713552 | 4 |
| 5368714875 | 5368713600 | 4 |
| 5368714904 | 5368713520 | 4 |
| 5368714917 | 5368713504 | 4 |
| 5368714931 | 5368713392 | 4 |
| 5368715011 | 5368716112 | 4 |
| 5368715021 | 5368716128 | 4 |
| 5368715034 | 5368716080 | 4 |
| 5368715044 | 5368716144 | 4 |
| 5368715110 | 5368715115 | 1 |
| 5368715322 | 5368715248 | 4 |
| 5368715354 | 5368713216 | 4 |
| 5368715359 | 5368713248 | 4 |
| 5368715364 | 5368713280 | 4 |
| 5368715369 | 5368713312 | 4 |
| 5368715374 | 5368714224 | 4 |
| 5368715379 | 5368714352 | 4 |
| 5368715384 | 5368714080 | 4 |
| 5368715389 | 5368714128 | 4 |
| 5368715394 | 5368714176 | 4 |
| 5368715415 | 5368714448 | 4 |
| 5368715448 | 5368713872 | 4 |
| 5368715472 | 5368715440 | 1 |
| 5368715522 | 5368715280 | 4 |
| 5368715559 | 5368715760 | 4 |
| 5368715574 | 5368714016 | 4 |
| 5368715600 | 5368714016 | 4 |
| 5368715668 | 5368716048 | 4 |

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

### `0x140001040` filler_engine_c

- Status: `complete`
- Read revision: 655
- Signature: `C source: void filler_engine_c(void)`
- Raw instructions: 4
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

void filler_engine_c(void)

{
  engine_state = engine_state + 0x33;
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

### `0x1400010f0` callback_rotate

- Status: `complete`
- Read revision: 655
- Signature: `C source: uint4 callback_rotate(uint4 param_1)`
- Raw instructions: 3
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

uint4 callback_rotate(uint4 param_1)

{
  return param_1 << 3 | param_1 >> 0x1d;
}

```

```text
0
  Basic Block 0 0x0001400010f0-0x0001400010f5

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
- Read revision: 655
- Signature: `C source: uint4 callback_mask(uint4 param_1)`
- Raw instructions: 4
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

uint4 callback_mask(uint4 param_1)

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

### `0x140001120` overloaded_sum

- Status: `complete`
- Read revision: 655
- Signature: `C source: int4 overloaded_sum(int4 param_1,int4 param_2)`
- Raw instructions: 3
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

int4 overloaded_sum(int4 param_1,int4 param_2)

{
  return param_2 + 0x21 + param_1;
}

```

```text
0
  Basic Block 0 0x000140001120-0x000140001125

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001180` mutual_alpha

- Status: `complete`
- Read revision: 655
- Signature: `C source: int4 mutual_alpha(int4 param_1)`
- Raw instructions: 11
- Control-flow chars: 169
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

int4 mutual_alpha(int4 param_1)

{
  int4 iVar1;

  if (param_1 < 1) {
    return 2;
  }
  iVar1 = mutual_beta(param_1 + -1);
  return iVar1 + 1;
}

```

```text
0
  If (no exit) block 0
    Basic Block 0 0x000140001180-0x000140001186
    Basic Block 2 0x000140001188-0x000140001191
    Basic Block 1 0x000140001192-0x00014000119f

```

#### Recovered Variables

- Total items: 1
- Items shown: 1

- `iVar1:int4 @register:0x0:4 [source=native-high-symbol, isolated=false]`

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001260` sparse_mode

- Status: `complete`
- Read revision: 655
- Signature: `C source: undefined8 sparse_mode(int4 param_1)`
- Raw instructions: 13
- Control-flow chars: 449
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

undefined8 sparse_mode(int4 param_1)

{
  undefined8 xVar1;

  if (param_1 == -100) {
    return 1;
  }
  if (param_1 == 0x4d) {
    return 2;
  }
  xVar1 = 3;
  if (param_1 != 1000) {
    xVar1 = 0;
  }
  return xVar1;
}

```

```text
0
  If (no exit) block 0
    List block 0
      If block 0
        Basic Block 0 0x000140001260-0x000140001263
        Basic Block 1 0x000140001281-0x000140001286
      Basic Block 2 0x000140001265-0x000140001268
    Basic Block 3 0x00014000127b-0x000140001280
    List block 4
      If block 4
        Basic Block 4 0x00014000126a-0x000140001277
        Basic Block 5 0x000140001277-0x000140001277
      Basic Block 6 0x00014000127a-0x00014000127a

```

#### Recovered Variables

- Total items: 1
- Items shown: 1

- `xVar1:xunknown8 @register:0x0:8 [source=native-high-symbol, isolated=false]`

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001300` update_entity_pointer

- Status: `complete`
- Read revision: 655
- Signature: `C source: undefined8 update_entity_pointer(int8 param_1,int4 param_2)`
- Raw instructions: 6
- Control-flow chars: 169
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

undefined8 update_entity_pointer(int8 param_1,int4 param_2)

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

- Total items: 1
- Items shown: 1

- `xVar1:xunknown8 @register:0x0:8 [source=native-high-symbol, isolated=false]`

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001320` snapshot_damage

- Status: `complete`
- Read revision: 655
- Signature: `C source: int4 snapshot_damage(int8 param_1,int4 param_2)`
- Raw instructions: 8
- Control-flow chars: 169
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

int4 snapshot_damage(int8 param_1,int4 param_2)

{
  if (param_1 == 0) {
    return -1;
  }
  param_2 = *(int4 *)(param_1 + 0x18) - param_2;
  *(int4 *)(param_1 + 0x18) = param_2;
  return param_2;
}

```

```text
0
  If (no exit) block 0
    Basic Block 0 0x000140001320-0x000140001323
    Basic Block 2 0x000140001325-0x00014000132a
    Basic Block 1 0x00014000132b-0x000140001333

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001340` engine_abort

- Status: `complete`
- Read revision: 655
- Signature: `C source: void engine_abort(void)`
- Raw instructions: 5
- Control-flow chars: 141
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

void engine_abort(void)

{
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
}

```

```text
0
  List block 0
    Basic Block 0 0x000140001340-0x000140001340
    Infinite loop block 1
      Basic Block 1 0x000140001342-0x000140001353

```

#### Recovered Variables

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001360` abort_path_one

- Status: `complete`
- Read revision: 655
- Signature: `C source: void abort_path_one(void)`
- Raw instructions: 19
- Control-flow chars: 169
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

void abort_path_one(void)

{
  code *pcVar1;

  if (engine_selector == -1) {
    engine_abort();
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  engine_state = engine_state + 1;
  return;
}

```

```text
0
  If (no exit) block 0
    Basic Block 0 0x000140001360-0x00014000136d
    Basic Block 1 0x000140001382-0x000140001387
    Basic Block 2 0x00014000136f-0x000140001381

```

#### Recovered Variables

- Total items: 1
- Items shown: 1

- `pcVar1: @unique:0x97f00:8 [source=native-high-symbol, isolated=false]`

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_
