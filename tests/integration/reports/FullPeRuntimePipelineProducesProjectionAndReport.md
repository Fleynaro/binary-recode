# ReCode Integration Report

- **Status:** PARTIAL
- **Test:** `ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport`
- **Fixture:** `services/analyzers/tests/data/test_analyzers_integration.exe`
- **SQLite projection:** `build/test-reports/project/projection.sqlite`
- **Sampling seed:** `0x415243485f504531`
- **Limits:** functions=50, decompilations=10, instructions=1000, sqlite_instructions=200, text_chars=100
- **Load revision:** 664
- **Analysis revision:** 666
- **Analyzer profile:** full (35 registered)
- **Entity profile:** missing references/data
- **SQLite checkpoint:** 666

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

- Revision: 666
- Functions: 34
- Instructions: 564
- Memory regions: 7
- Symbols: 57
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
| ram | 5368713696 | switch_mode |  | false | false | decoded | 9 | ram:5368713696-5368713776 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368713824 | sparse_mode |  | false | false | decoded | 13 | ram:5368713824-5368713862 | C source: undefined8 sparse_mode(int4 param_1) | blocks=6, thunk=<none>, variables=0 |
| ram | 5368713872 | invoke_callback |  | false | false | decoded | 9 | ram:5368713872-5368713895 | <none> | blocks=1, thunk=<none>, variables=0 |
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
| ram | 5368715344 | fixture_entry |  | false | false | decoded | 82 | ram:5368715344-5368715719 | <none> | blocks=9, thunk=<none>, variables=0 |

### SQLite Event Types

- Total rows: 7
- Rows shown: 7
- Sampling: all

| Event type | Rows |
| --- | --- |
| AnalysisRunStateChanged | 2 |
| FunctionStateChanged | 34 |
| ListingStateChanged | 564 |
| MemoryStateChanged | 7 |
| ProjectCreated | 1 |
| ProjectInputsChanged | 1 |
| SymbolStateChanged | 57 |

### SQLite Event Records

- Total rows: 666
- Rows shown: 100
- Sampling: stable-random

| Sequence | Event type | Service | Payload |
| --- | --- | --- | --- |
| 4 | MemoryStateChanged | pe_loader | id=memory-1;space=ram;start=5368713216;end=5368716799;name=.text;r=1;w=0;x=1; |
| 6 | MemoryStateChanged | pe_loader | id=memory-3;space=ram;start=5368721408;end=5368721919;name=.data;r=1;w=1;x=0; |
| 12 | SymbolStateChanged | symbol | id=export-3;address=5368713408;name=?combine@overload_fixture@@YAMMM@Z;namespace=;priority=0; |
| 16 | SymbolStateChanged | symbol | id=export-7;address=5368714128;name=abort_path_two;namespace=;priority=0; |
| 21 | SymbolStateChanged | symbol | id=export-12;address=5368718008;name=engine_au;namespace=;priority=0; |
| 28 | SymbolStateChanged | symbol | id=export-19;address=5368721464;name=engine_global_ticks;namespace=;priority=0; |
| 36 | SymbolStateChanged | symbol | id=export-27;address=5368721460;name=engine_state;namespace=;priority=0; |
| 38 | SymbolStateChanged | symbol | id=export-29;address=5368714448;name=engine_tick;namespace=;priority=0; |
| 53 | SymbolStateChanged | symbol | id=export-44;address=5368714416;name=shutdown_engine;namespace=;priority=0; |
| 55 | SymbolStateChanged | symbol | id=export-46;address=5368715248;name=snapshot_eight_argument_callee;namespace=;priority=0; |
| 58 | SymbolStateChanged | symbol | id=export-49;address=5368713696;name=switch_mode;namespace=;priority=0; |
| 60 | SymbolStateChanged | symbol | id=export-51;address=5368713904;name=update_entity;namespace=;priority=0; |
| 69 | ListingStateChanged | sleigh | id=instruction-ram-5368715350;space=ram;address=5368715350;length=4;mnemonic=SUB;assembly=RSP,0x6... |
| 81 | ListingStateChanged | sleigh | id=instruction-ram-5368715412;space=ram;address=5368715412;length=3;mnemonic=MOV;assembly=RDX,RDI... |
| 90 | ListingStateChanged | sleigh | id=instruction-ram-5368715439;space=ram;address=5368715439;length=3;mnemonic=CMP;assembly=EAX,0x1... |
| 97 | ListingStateChanged | sleigh | id=instruction-ram-5368715469;space=ram;address=5368715469;length=6;mnemonic=MOV;assembly=EDX,dwo... |
| 109 | ListingStateChanged | sleigh | id=instruction-ram-5368715523;space=ram;address=5368715523;length=8;mnemonic=MOV;assembly=dword p... |
| 118 | ListingStateChanged | sleigh | id=instruction-ram-5368715575;space=ram;address=5368715575;length=2;mnemonic=XOR;assembly=EAX,ECX... |
| 119 | ListingStateChanged | sleigh | id=instruction-ram-5368715577;space=ram;address=5368715577;length=3;mnemonic=MOV;assembly=R8,RDI;... |
| 122 | ListingStateChanged | sleigh | id=instruction-ram-5368715591;space=ram;address=5368715591;length=4;mnemonic=LEA;assembly=EDX,[R9... |
| 132 | ListingStateChanged | sleigh | id=instruction-ram-5368715636;space=ram;address=5368715636;length=5;mnemonic=CALL;assembly=0x1400... |
| 140 | ListingStateChanged | sleigh | id=instruction-ram-5368715680;space=ram;address=5368715680;length=7;mnemonic=MOV;assembly=qword p... |
| 142 | ListingStateChanged | sleigh | id=instruction-ram-5368715694;space=ram;address=5368715694;length=3;mnemonic=XOR;assembly=RAX,RDI... |
| 144 | ListingStateChanged | sleigh | id=instruction-ram-5368715704;space=ram;address=5368715704;length=5;mnemonic=CALL;assembly=0x1400... |
| 158 | FunctionStateChanged | sleigh | block.0.id=function-5368713392.block.0;block.0.instruction.0=5368713392;block.0.instruction.1=536... |
| 163 | FunctionStateChanged | sleigh | block.0.id=function-5368713408.block.0;block.0.instruction.0=5368713408;block.0.instruction.1=536... |
| 164 | ListingStateChanged | sleigh | id=instruction-ram-5368713360;space=ram;address=5368713360;length=3;mnemonic=LEA;assembly=EAX,[RC... |
| 167 | ListingStateChanged | sleigh | id=instruction-ram-5368713375;space=ram;address=5368713375;length=1;mnemonic=RET;assembly=;bytes=... |
| 185 | ListingStateChanged | sleigh | id=instruction-ram-5368714125;space=ram;address=5368714125;length=1;mnemonic=INT3;assembly=;bytes... |
| 187 | ListingStateChanged | sleigh | id=instruction-ram-5368714127;space=ram;address=5368714127;length=1;mnemonic=INT3;assembly=;bytes... |
| 192 | ListingStateChanged | sleigh | id=instruction-ram-5368714189;space=ram;address=5368714189;length=2;mnemonic=JZ;assembly=0x140001... |
| 203 | ListingStateChanged | sleigh | id=instruction-ram-5368714220;space=ram;address=5368714220;length=1;mnemonic=INT3;assembly=;bytes... |
| 221 | ListingStateChanged | sleigh | id=instruction-ram-5368714171;space=ram;address=5368714171;length=1;mnemonic=INT3;assembly=;bytes... |
| 230 | ListingStateChanged | sleigh | id=instruction-ram-5368713472;space=ram;address=5368713472;length=6;mnemonic=XOR;assembly=ECX,0xf... |
| 232 | ListingStateChanged | sleigh | id=instruction-ram-5368713484;space=ram;address=5368713484;length=2;mnemonic=MOV;assembly=EAX,ECX... |
| 233 | ListingStateChanged | sleigh | id=instruction-ram-5368713486;space=ram;address=5368713486;length=1;mnemonic=RET;assembly=;bytes=... |
| 255 | ListingStateChanged | sleigh | id=instruction-ram-5368714475;space=ram;address=5368714475;length=2;mnemonic=MOV;assembly=EAX,ECX... |
| 272 | ListingStateChanged | sleigh | id=instruction-ram-5368714561;space=ram;address=5368714561;length=6;mnemonic=MOV;assembly=R9D,0x6... |
| 278 | ListingStateChanged | sleigh | id=instruction-ram-5368714595;space=ram;address=5368714595;length=6;mnemonic=MOV;assembly=R9D,0x2... |
| 282 | ListingStateChanged | sleigh | id=instruction-ram-5368714615;space=ram;address=5368714615;length=5;mnemonic=CALL;assembly=0x1400... |
| 288 | ListingStateChanged | sleigh | id=instruction-ram-5368714643;space=ram;address=5368714643;length=5;mnemonic=LEA;assembly=RAX,[RS... |
| 290 | ListingStateChanged | sleigh | id=instruction-ram-5368714653;space=ram;address=5368714653;length=3;mnemonic=AND;assembly=ECX,0x1... |
| 302 | ListingStateChanged | sleigh | id=instruction-ram-5368714712;space=ram;address=5368714712;length=5;mnemonic=CALL;assembly=0x1400... |
| 306 | ListingStateChanged | sleigh | id=instruction-ram-5368714730;space=ram;address=5368714730;length=2;mnemonic=MOV;assembly=EDX,EBP... |
| 307 | ListingStateChanged | sleigh | id=instruction-ram-5368714732;space=ram;address=5368714732;length=5;mnemonic=CALL;assembly=0x1400... |
| 311 | ListingStateChanged | sleigh | id=instruction-ram-5368714754;space=ram;address=5368714754;length=5;mnemonic=LEA;assembly=RCX,[RS... |
| 316 | ListingStateChanged | sleigh | id=instruction-ram-5368714775;space=ram;address=5368714775;length=5;mnemonic=CALL;assembly=0x1400... |
| 331 | ListingStateChanged | sleigh | id=instruction-ram-5368714843;space=ram;address=5368714843;length=5;mnemonic=CALL;assembly=0x1400... |
| 334 | ListingStateChanged | sleigh | id=instruction-ram-5368714856;space=ram;address=5368714856;length=5;mnemonic=CALL;assembly=0x1400... |
| 338 | ListingStateChanged | sleigh | id=instruction-ram-5368714871;space=ram;address=5368714871;length=2;mnemonic=MOV;assembly=ECX,EBP... |
| 344 | ListingStateChanged | sleigh | id=instruction-ram-5368714897;space=ram;address=5368714897;length=4;mnemonic=MOVD;assembly=XMM0, ... |
| 355 | ListingStateChanged | sleigh | id=instruction-ram-5368714936;space=ram;address=5368714936;length=8;mnemonic=MOVZX;assembly=ECX,b... |
| 358 | ListingStateChanged | sleigh | id=instruction-ram-5368714951;space=ram;address=5368714951;length=2;mnemonic=ADD;assembly=EBX,ECX... |
| 368 | ListingStateChanged | sleigh | id=instruction-ram-5368714981;space=ram;address=5368714981;length=6;mnemonic=MOV;assembly=dword p... |
| 369 | ListingStateChanged | sleigh | id=instruction-ram-5368714987;space=ram;address=5368714987;length=7;mnemonic=MOV;assembly=RDX,qwo... |
| 370 | ListingStateChanged | sleigh | id=instruction-ram-5368714994;space=ram;address=5368714994;length=2;mnemonic=MOV;assembly=ECX,EDI... |
| 379 | ListingStateChanged | sleigh | id=instruction-ram-5368715039;space=ram;address=5368715039;length=5;mnemonic=LEA;assembly=RCX,[RS... |
| 380 | ListingStateChanged | sleigh | id=instruction-ram-5368715044;space=ram;address=5368715044;length=5;mnemonic=CALL;assembly=0x1400... |
| 405 | ListingStateChanged | sleigh | id=instruction-ram-5368713286;space=ram;address=5368713286;length=3;mnemonic=ADD;assembly=EAX,0x3... |
| 407 | ListingStateChanged | sleigh | id=instruction-ram-5368713295;space=ram;address=5368713295;length=1;mnemonic=RET;assembly=;bytes=... |
| 414 | ListingStateChanged | sleigh | id=instruction-ram-5368713872;space=ram;address=5368713872;length=2;mnemonic=PUSH;assembly=RBX;by... |
| 433 | ListingStateChanged | sleigh | id=instruction-ram-5368713627;space=ram;address=5368713627;length=4;mnemonic=ADD;assembly=RSP,0x2... |
| 434 | ListingStateChanged | sleigh | id=instruction-ram-5368713631;space=ram;address=5368713631;length=1;mnemonic=RET;assembly=;bytes=... |
| 436 | ListingStateChanged | sleigh | id=instruction-ram-5368713648;space=ram;address=5368713648;length=4;mnemonic=SUB;assembly=RSP,0x2... |
| 456 | FunctionStateChanged | sleigh | block.0.id=function-5368713520.block.0;block.0.instruction.0=5368713520;block.0.instruction.1=536... |
| 458 | ListingStateChanged | sleigh | id=instruction-ram-5368713554;space=ram;address=5368713554;length=4;mnemonic=SUB;assembly=RSP,0x2... |
| 473 | ListingStateChanged | sleigh | id=instruction-ram-5368714224;space=ram;address=5368714224;length=3;mnemonic=MOV;assembly=RAX,RSP... |
| 478 | ListingStateChanged | sleigh | id=instruction-ram-5368714247;space=ram;address=5368714247;length=6;mnemonic=MOV;assembly=R9D,0x4... |
| 487 | ListingStateChanged | sleigh | id=instruction-ram-5368714283;space=ram;address=5368714283;length=4;mnemonic=MOVUPS;assembly=xmmw... |
| 494 | ListingStateChanged | sleigh | id=instruction-ram-5368714316;space=ram;address=5368714316;length=6;mnemonic=CALL;assembly=qword ... |
| 497 | ListingStateChanged | sleigh | id=instruction-ram-5368714330;space=ram;address=5368714330;length=6;mnemonic=MOV;assembly=dword p... |
| 510 | ListingStateChanged | sleigh | id=instruction-ram-5368714438;space=ram;address=5368714438;length=1;mnemonic=INT3;assembly=;bytes... |
| 513 | ListingStateChanged | sleigh | id=instruction-ram-5368714441;space=ram;address=5368714441;length=1;mnemonic=INT3;assembly=;bytes... |
| 517 | ListingStateChanged | sleigh | id=instruction-ram-5368714445;space=ram;address=5368714445;length=1;mnemonic=INT3;assembly=;bytes... |
| 521 | ListingStateChanged | sleigh | id=instruction-ram-5368714016;space=ram;address=5368714016;length=3;mnemonic=TEST;assembly=RCX,RC... |
| 529 | FunctionStateChanged | sleigh | block.0.id=function-5368714016.block.0;block.0.instruction.0=5368714016;block.0.instruction.1=536... |
| 530 | ListingStateChanged | sleigh | id=instruction-ram-5368715248;space=ram;address=5368715248;length=3;mnemonic=LEA;assembly=EAX,[RC... |
| 547 | ListingStateChanged | sleigh | id=instruction-ram-5368715318;space=ram;address=5368715318;length=4;mnemonic=MOV;assembly=dword p... |
| 554 | ListingStateChanged | sleigh | id=instruction-ram-5368713827;space=ram;address=5368713827;length=2;mnemonic=JZ;assembly=0x140001... |
| 558 | ListingStateChanged | sleigh | id=instruction-ram-5368713836;space=ram;address=5368713836;length=5;mnemonic=MOV;assembly=EAX,0x3... |
| 561 | ListingStateChanged | sleigh | id=instruction-ram-5368713850;space=ram;address=5368713850;length=1;mnemonic=RET;assembly=;bytes=... |
| 568 | ListingStateChanged | sleigh | id=instruction-ram-5368713699;space=ram;address=5368713699;length=2;mnemonic=JA;assembly=0x140001... |
| 571 | ListingStateChanged | sleigh | id=instruction-ram-5368713711;space=ram;address=5368713711;length=7;mnemonic=MOV;assembly=ECX,dwo... |
| 580 | ListingStateChanged | sleigh | id=instruction-ram-5368714369;space=ram;address=5368714369;length=6;mnemonic=CALL;assembly=qword ... |
| 581 | ListingStateChanged | sleigh | id=instruction-ram-5368714375;space=ram;address=5368714375;length=7;mnemonic=MOV;assembly=RCX,qwo... |
| 588 | ListingStateChanged | sleigh | id=instruction-ram-5368713904;space=ram;address=5368713904;length=5;mnemonic=MOV;assembly=qword p... |
| 591 | ListingStateChanged | sleigh | id=instruction-ram-5368713914;space=ram;address=5368713914;length=3;mnemonic=MOV;assembly=RAX,qwo... |
| 597 | ListingStateChanged | sleigh | id=instruction-ram-5368713930;space=ram;address=5368713930;length=3;mnemonic=CALL;assembly=qword ... |
| 615 | ListingStateChanged | sleigh | id=instruction-ram-5368715104;space=ram;address=5368715104;length=3;mnemonic=MOV;assembly=R10,RCX... |
| 619 | ListingStateChanged | sleigh | id=instruction-ram-5368715114;space=ram;address=5368715114;length=1;mnemonic=RET;assembly=;bytes=... |
| 623 | ListingStateChanged | sleigh | id=instruction-ram-5368715123;space=ram;address=5368715123;length=3;mnemonic=MOV;assembly=ECX,R8D... |
| 627 | ListingStateChanged | sleigh | id=instruction-ram-5368715135;space=ram;address=5368715135;length=2;mnemonic=OR;assembly=ECX,EAX;... |
| 631 | ListingStateChanged | sleigh | id=instruction-ram-5368715147;space=ram;address=5368715147;length=2;mnemonic=OR;assembly=ECX,EAX;... |
| 640 | ListingStateChanged | sleigh | id=instruction-ram-5368715174;space=ram;address=5368715174;length=3;mnemonic=SHR;assembly=EAX,0x8... |
| 642 | ListingStateChanged | sleigh | id=instruction-ram-5368715180;space=ram;address=5368715180;length=3;mnemonic=MOVZX;assembly=EAX,A... |
| 644 | ListingStateChanged | sleigh | id=instruction-ram-5368715185;space=ram;address=5368715185;length=2;mnemonic=SHR;assembly=ECX,0x1... |
| 649 | ListingStateChanged | sleigh | id=instruction-ram-5368715199;space=ram;address=5368715199;length=2;mnemonic=ADD;assembly=EDX,EAX... |
| 656 | ListingStateChanged | sleigh | id=instruction-ram-5368715218;space=ram;address=5368715218;length=3;mnemonic=SHR;assembly=EAX,0x4... |
| 660 | ListingStateChanged | sleigh | id=instruction-ram-5368715230;space=ram;address=5368715230;length=2;mnemonic=ADD;assembly=EAX,ECX... |
| 663 | ListingStateChanged | sleigh | id=instruction-ram-5368715238;space=ram;address=5368715238;length=1;mnemonic=RET;assembly=;bytes=... |

### SQLite Memory Regions

- Total rows: 7
- Rows shown: 7
- Sampling: all

| Space | Start | End | Name | Read | Write | Execute |
| --- | --- | --- | --- | --- | --- | --- |
| ram | 5368709120 | 5368710143 | Headers | 1 | 0 | 0 |
| ram | 5368713216 | 5368716799 | .text | 1 | 0 | 1 |
| ram | 5368717312 | 5368721407 | .rdata | 1 | 0 | 0 |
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
| ram | 5368713872 | 5368713895 | invoke_callback | decoded | sleigh |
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
| ram | 5368715344 | 5368715719 | fixture_entry | decoded | sleigh |

### SQLite Instructions

- Total rows: 564
- Rows shown: 200
- Sampling: stable-random

| Space | Address | Length | Mnemonic | Assembly | Bytes | Mask | Flow | Fallthrough | Terminal | Target | P-code | Producer | Metadata |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ram | 5368713222 | 3 | ADD | EAX,0x11 | 83c011 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713225 | 6 | MOV | dword ptr [0x140003034],EAX | 890525200000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713248 | 6 | MOV | EAX,dword ptr [0x140003034] | 8b050e200000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713286 | 3 | ADD | EAX,0x33 | 83c033 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713289 | 6 | MOV | dword ptr [0x140003034],EAX | 8905e51f0000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713318 | 3 | ADD | EAX,0x44 | 83c044 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713338 | 6 | MOV | EAX,dword ptr [0x140003034] | 8b05b41f0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713360 | 3 | LEA | EAX,[RCX + RCX*0x2] | 8d0449 | ffc700 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713363 | 6 | MOV | dword ptr [0x140003034],EAX | 89059b1f0000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713420 | 4 | ADDSS | XMM0, XMM1 | f30f58c1 | ffffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713443 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713456 | 3 | ROL | ECX,0x3 | c1c103 | fff800 | 0 | 1 | 0 |  | 24 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713472 | 6 | XOR | ECX,0xffa5a5a5 | 81f1a5a5a5ff | fff800000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713478 | 6 | AND | ECX,0xffffff | 81e1ffffff00 | fff800000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713507 | 2 | ADD | EAX,ECX | 03c1 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713509 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713528 | 8 | MULSS | XMM1, dword ptr [0x140002134] | f30f590df40f0000 | ffffffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713536 | 4 | ADDSS | XMM0, XMM1 | f30f58c1 | ffffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713540 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713552 | 2 | PUSH | RBX | 4053 | f8f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713570 | 4 | ADD | RSP,0x20 | 4883c420 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713574 | 1 | POP | RBX | 5b | f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713604 | 2 | TEST | ECX,ECX | 85c9 | ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713608 | 5 | MOV | EAX,0x2 | b802000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713613 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713666 | 2 | DEC | ECX | ffc9 | fff8 | 0 | 1 | 0 |  | 9 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713673 | 3 | ADD | EAX,0x2 | 83c002 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713696 | 3 | CMP | ECX,0x7 | 83f907 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713704 | 7 | LEA | RDX,[0x140000000] | 488d1511eeffff | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713711 | 7 | MOV | ECX,dword ptr [RDX + RAX*0x4 + 0x1234] | 8b8c8234120000 | ffc70000000000 | 0 | 1 | 0 |  | 6 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713771 | 5 | MOV | EAX,0xffffffff | b8ffffffff | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713827 | 2 | JZ | 0x140001281 | 741c | ff00 | 2 | 1 | 0 | 5368713857 | 1 | sleigh | operands=1, flow=2, target=5368713857, pcode=0 |
| ram | 5368713847 | 3 | CMOVNZ | EAX,EDX | 0f45c2 | ffffc0 | 2 | 1 | 0 | 5368713850 | 6 | sleigh | operands=2, flow=2, target=5368713850, pcode=0 |
| ram | 5368713862 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713874 | 4 | SUB | RSP,0x20 | 4883ec20 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713888 | 2 | ADD | EAX,EBX | 03c3 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713904 | 5 | MOV | qword ptr [RSP + 0x8],RBX | 48895c2408 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713909 | 1 | PUSH | RDI | 57 | f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713928 | 2 | MOV | EDI,EAX | 8bf8 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713930 | 3 | CALL | qword ptr [RDX + 0x8] | ff5208 | fff800 | 6 | 1 | 0 |  | 6 | sleigh | operands=1, flow=6, target=<none>, pcode=0 |
| ram | 5368713933 | 6 | MOV | EDX,dword ptr [0x140003034] | 8b15611d0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713939 | 5 | MOV | RBX,qword ptr [RSP + 0x30] | 488b5c2430 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713944 | 3 | MOVSX | ECX,byte ptr [RAX] | 0fbe08 | ffffc0 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713947 | 2 | MOV | EAX,EDI | 8bc7 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713949 | 2 | XOR | EDX,ECX | 33d1 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713957 | 4 | ADD | RSP,0x20 | 4883c420 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713961 | 1 | POP | RDI | 5f | f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713987 | 2 | JNZ | 0x140001309 | 7504 | ff00 | 2 | 1 | 0 | 5368713993 | 2 | sleigh | operands=1, flow=2, target=5368713993, pcode=0 |
| ram | 5368713993 | 2 | INC | EDX | ffc2 | fff8 | 0 | 1 | 0 |  | 9 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713995 | 5 | JMP | 0x1400012b0 | e9a0ffffff | ff00000000 | 1 | 0 | 1 | 5368713904 | 1 | sleigh | operands=1, flow=1, target=5368713904, pcode=0 |
| ram | 5368714027 | 3 | MOV | EAX,dword ptr [RCX + 0x18] | 8b4118 | ffc000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714035 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368714048 | 2 | NOP |  | 6690 | ffff | 0 | 1 | 0 |  | 0 | sleigh | operands=0, flow=0, target=<none>, pcode=0 |
| ram | 5368714056 | 5 | XOR | EAX,0xdeadbeef | 35efbeadde | ff00000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714061 | 6 | MOV | dword ptr [0x140003034],EAX | 8905e11c0000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714101 | 2 | INC | EAX | ffc0 | fff8 | 0 | 1 | 0 |  | 9 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368714109 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714121 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714122 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714158 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714162 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368714169 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714171 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714174 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714180 | 6 | MOV | EAX,dword ptr [0x140003000] | 8b05361c0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714200 | 6 | MOV | dword ptr [0x140003034],EAX | 8905561c0000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714211 | 5 | CALL | 0x140001340 | e858ffffff | ff00000000 | 4 | 1 | 0 | 5368714048 | 3 | sleigh | operands=1, flow=4, target=5368714048, pcode=0 |
| ram | 5368714234 | 3 | XORPS | XMM0, XMM0 | 0f57c0 | ffffc0 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714237 | 5 | LEA | R8,[RSP + 0x20] | 4c8d442420 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714247 | 6 | MOV | R9D,0x40 | 41b940000000 | f8f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714283 | 4 | MOVUPS | xmmword ptr [RAX + -0x18], XMM0 | 0f1140e8 | ffffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714287 | 6 | CALL | qword ptr [0x140002020] | ff15eb0b0000 | ffff00000000 | 6 | 1 | 0 |  | 4 | sleigh | operands=1, flow=6, target=<none>, pcode=0 |
| ram | 5368714304 | 2 | XOR | ECX,ECX | 33c9 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714312 | 4 | LEA | EDX,[R9 + 0x26] | 418d5126 | f8ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714356 | 7 | LEA | RCX,[0x140002030] | 488d0db50b0000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714394 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714398 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368714416 | 4 | SUB | RSP,0x28 | 4883ec28 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714434 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714439 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714441 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714443 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714445 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714446 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714447 | 1 | INT3 |  | cc | ff | 6 | 1 | 0 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714448 | 5 | MOV | qword ptr [RSP + 0x10],RBX | 48895c2410 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714453 | 4 | MOV | dword ptr [RSP + 0x8],ECX | 894c2408 | ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714477 | 8 | MOVAPS | xmmword ptr [RSP + 0xc0], XMM6 | 0f29b424c0000000 | ffffc73800000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714485 | 5 | XOR | EAX,0x55aa | 35aa550000 | ff00000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714490 | 6 | MOV | R9D,0x5a | 41b95a000000 | f8f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714522 | 5 | LEA | RCX,[RSP + 0x78] | 488d4c2478 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714527 | 3 | ADD | R8,RAX | 4c03c0 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714530 | 5 | MOV | qword ptr [RSP + 0x30],R8 | 4c89442430 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714538 | 7 | MOV | EAX,dword ptr [RSP + 0x128] | 8b842428010000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714556 | 5 | CALL | 0x140001ae0 | e89f050000 | ff00000000 | 4 | 1 | 0 | 5368716000 | 3 | sleigh | operands=1, flow=4, target=5368716000, pcode=0 |
| ram | 5368714561 | 6 | MOV | R9D,0x64 | 41b964000000 | f8f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714567 | 8 | MOV | dword ptr [RSP + 0x20],0x1234 | c744242034120000 | ffff380000000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714595 | 6 | MOV | R9D,0x20 | 41b920000000 | f8f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714601 | 5 | LEA | RCX,[RSP + 0x60] | 488d4c2460 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714620 | 5 | MOV | EDX,0x7002 | ba02700000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714636 | 5 | CALL | 0x140001a70 | e8df040000 | ff00000000 | 4 | 1 | 0 | 5368715888 | 3 | sleigh | operands=1, flow=4, target=5368715888, pcode=0 |
| ram | 5368714653 | 3 | AND | ECX,0x1 | 83e101 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714666 | 5 | MOV | qword ptr [RSP + 0x40],RAX | 4889442440 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714686 | 5 | LEA | RCX,[RSP + 0x78] | 488d4c2478 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714694 | 5 | CALL | 0x140001c10 | e845060000 | ff00000000 | 4 | 1 | 0 | 5368716304 | 3 | sleigh | operands=1, flow=4, target=5368716304, pcode=0 |
| ram | 5368714712 | 5 | CALL | 0x140001c20 | e843060000 | ff00000000 | 4 | 1 | 0 | 5368716320 | 3 | sleigh | operands=1, flow=4, target=5368716320, pcode=0 |
| ram | 5368714727 | 3 | AND | EBP,0x3 | 83e503 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714730 | 2 | MOV | EDX,EBP | 8bd5 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714737 | 7 | MOV | EDX,dword ptr [RSP + 0x128] | 8b942428010000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714762 | 5 | CALL | 0x140001c60 | e851060000 | ff00000000 | 4 | 1 | 0 | 5368716384 | 3 | sleigh | operands=1, flow=4, target=5368716384, pcode=0 |
| ram | 5368714767 | 5 | LEA | RCX,[RSP + 0x48] | 488d4c2448 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714775 | 5 | CALL | 0x140001c40 | e824060000 | ff00000000 | 4 | 1 | 0 | 5368716352 | 3 | sleigh | operands=1, flow=4, target=5368716352, pcode=0 |
| ram | 5368714780 | 7 | MOV | EDX,dword ptr [RSP + 0x128] | 8b942428010000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714797 | 6 | MOV | R8D,0x5 | 41b805000000 | f8f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714803 | 8 | LEA | RCX,[RSP + 0x128] | 488d8c2428010000 | f8ffc73800000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714826 | 3 | MOV | R14D,EAX | 448bf0 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714829 | 5 | CALL | 0x140001090 | e83efaffff | ff00000000 | 4 | 1 | 0 | 5368713360 | 3 | sleigh | operands=1, flow=4, target=5368713360, pcode=0 |
| ram | 5368714863 | 3 | LEA | ECX,[RBP + 0x2] | 8d4d02 | ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714866 | 5 | CALL | 0x140001150 | e8d9faffff | ff00000000 | 4 | 1 | 0 | 5368713552 | 3 | sleigh | operands=1, flow=4, target=5368713552, pcode=0 |
| ram | 5368714871 | 2 | MOV | ECX,EBP | 8bcd | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714880 | 7 | MOV | EBP,dword ptr [RSP + 0x110] | 8bac2410010000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714887 | 2 | ADD | ESI,EAX | 03f0 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714897 | 4 | MOVD | XMM0, EBP | 660f6ec5 | ffffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714901 | 3 | CVTDQ2PS | XMM0, XMM0 | 0f5bc0 | ffffc0 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714917 | 5 | CALL | 0x140001120 | e876faffff | ff00000000 | 4 | 1 | 0 | 5368713504 | 3 | sleigh | operands=1, flow=4, target=5368713504, pcode=0 |
| ram | 5368714931 | 5 | CALL | 0x1400010b0 | e8f8f9ffff | ff00000000 | 4 | 1 | 0 | 5368713392 | 3 | sleigh | operands=1, flow=4, target=5368713392, pcode=0 |
| ram | 5368714953 | 5 | CVTTSS2SI | RCX, XMM6 | f3480f2cce | fff8ffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714958 | 2 | ADD | EBX,ECX | 03d9 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714960 | 6 | MOV | ECX,dword ptr [0x140003040] | 8b0d6a190000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714970 | 3 | ADD | EDI,R14D | 4103fe | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714973 | 3 | ADD | EDI,R15D | 4103ff | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714976 | 3 | ADD | EDI,R13D | 4103fd | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714979 | 2 | XOR | ECX,EDI | 33cf | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714994 | 2 | MOV | ECX,EDI | 8bcf | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714999 | 5 | LEA | RCX,[RSP + 0x48] | 488d4c2448 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715004 | 7 | MOV | qword ptr [0x140003038],RDX | 48891535190000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715011 | 5 | CALL | 0x140001b70 | e868040000 | ff00000000 | 4 | 1 | 0 | 5368716144 | 3 | sleigh | operands=1, flow=4, target=5368716144, pcode=0 |
| ram | 5368715021 | 5 | CALL | 0x140001b80 | e86e040000 | ff00000000 | 4 | 1 | 0 | 5368716160 | 3 | sleigh | operands=1, flow=4, target=5368716160, pcode=0 |
| ram | 5368715044 | 5 | CALL | 0x140001b90 | e867040000 | ff00000000 | 4 | 1 | 0 | 5368716176 | 3 | sleigh | operands=1, flow=4, target=5368716176, pcode=0 |
| ram | 5368715076 | 2 | POP | R14 | 415e | f8f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715083 | 1 | POP | RSI | 5e | f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715085 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368715110 | 2 | JNZ | 0x14000176b | 7503 | ff00 | 2 | 1 | 0 | 5368715115 | 2 | sleigh | operands=1, flow=2, target=5368715115, pcode=0 |
| ram | 5368715115 | 3 | MOV | R9D,dword ptr [RCX] | 448b09 | f8ffc0 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715120 | 3 | AND | EAX,0x7 | 83e007 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715129 | 3 | ADD | R8B,DL | 4402c2 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715132 | 3 | SHL | ECX,0x3 | c1e103 | fff800 | 0 | 1 | 0 |  | 42 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715140 | 5 | AND | EAX,0xffffff01 | 2501ffffff | ff00000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715147 | 2 | OR | ECX,EAX | 0bc8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715152 | 3 | SHR | EAX,0x8 | c1e808 | fff800 | 0 | 1 | 0 |  | 42 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715158 | 3 | MOVZX | EDX,AL | 0fb6d0 | ffffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715168 | 3 | MOV | R8D,dword ptr [R10] | 458b02 | f8ffc0 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715177 | 3 | MOV | ECX,R8D | 418bc8 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715187 | 3 | MOV | EAX,R9D | 418bc1 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715190 | 3 | AND | ECX,0x7 | 83e107 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715204 | 2 | SHR | EAX,0x1 | d1e8 | fff8 | 0 | 1 | 0 |  | 11 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715206 | 4 | AND | R9D,0x1 | 4183e101 | f8fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715213 | 2 | ADD | EDX,EAX | 03d0 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715215 | 3 | MOV | EAX,R8D | 418bc0 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715218 | 3 | SHR | EAX,0x4 | c1e804 | fff800 | 0 | 1 | 0 |  | 42 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715221 | 4 | AND | R8D,0x1 | 4183e001 | f8fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715248 | 3 | LEA | EAX,[RCX + RDX*0x1] | 8d0411 | ffc700 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715251 | 3 | ADD | EAX,R8D | 4103c0 | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715273 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368715284 | 7 | MOV | EAX,dword ptr [RSP + 0x88] | 8b842488000000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715295 | 7 | MOV | EAX,dword ptr [RSP + 0x80] | 8b842480000000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715314 | 4 | MOV | EAX,dword ptr [RSP + 0x70] | 8b442470 | ffc73800 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715318 | 4 | MOV | dword ptr [RSP + 0x20],EAX | 89442420 | ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715327 | 2 | INC | EAX | ffc0 | fff8 | 0 | 1 | 0 |  | 9 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715329 | 4 | ADD | RSP,0x48 | 4883c448 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715349 | 1 | PUSH | RDI | 57 | f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715359 | 5 | CALL | 0x140001020 | e8bcf7ffff | ff00000000 | 4 | 1 | 0 | 5368713248 | 3 | sleigh | operands=1, flow=4, target=5368713248, pcode=0 |
| ram | 5368715364 | 5 | CALL | 0x140001040 | e8d7f7ffff | ff00000000 | 4 | 1 | 0 | 5368713280 | 3 | sleigh | operands=1, flow=4, target=5368713280, pcode=0 |
| ram | 5368715389 | 5 | CALL | 0x140001390 | e80efbffff | ff00000000 | 4 | 1 | 0 | 5368714128 | 3 | sleigh | operands=1, flow=4, target=5368714128, pcode=0 |
| ram | 5368715399 | 6 | MOV | ECX,dword ptr [0x140003000] | 8b0d73170000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715428 | 2 | MOV | EAX,EBX | 8bc3 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715432 | 2 | JZ | 0x1400018c6 | 741c | ff00 | 2 | 1 | 0 | 5368715462 | 1 | sleigh | operands=1, flow=2, target=5368715462, pcode=0 |
| ram | 5368715439 | 3 | CMP | EAX,0x1 | 83f801 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715444 | 7 | LEA | RAX,[0x140001100] | 488d0545f8ffff | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715462 | 7 | LEA | RAX,[0x1400010e0] | 488d0513f8ffff | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715477 | 7 | MOV | qword ptr [0x140003028],RAX | 4889054c170000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715497 | 2 | XOR | EAX,ECX | 33c1 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715499 | 6 | MOV | dword ptr [0x140003034],EAX | 890543170000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715505 | 3 | CMP | EBX,0x4 | 83fb04 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715510 | 5 | MOV | EDX,0x2 | ba02000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715550 | 4 | LEA | R9D,[RDX + 0x2] | 448d4a02 | f8ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715554 | 4 | LEA | R8D,[RDX + 0x1] | 448d4201 | f8ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715558 | 5 | CALL | 0x140001810 | e8e5feffff | ff00000000 | 4 | 1 | 0 | 5368715280 | 3 | sleigh | operands=1, flow=4, target=5368715280, pcode=0 |
| ram | 5368715575 | 2 | XOR | EAX,ECX | 33c1 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715577 | 3 | MOV | R8,RDI | 4c8bc7 | f8ffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715580 | 5 | LEA | RCX,[RSP + 0x40] | 488d4c2440 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715591 | 4 | LEA | EDX,[R9 + -0x11] | 418d51ef | f8ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715600 | 5 | MOV | EDX,0x7 | ba07000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715605 | 5 | LEA | RCX,[RSP + 0x40] | 488d4c2440 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715628 | 2 | XOR | ECX,ECX | 33c9 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715641 | 6 | MOV | ECX,dword ptr [0x140003034] | 8b0db5160000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715649 | 6 | MOV | dword ptr [0x140003034],EAX | 8905ad160000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715665 | 7 | MOV | RAX,qword ptr [0x140003038] | 488b05a0160000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715680 | 7 | MOV | qword ptr [0x140003038],RAX | 48890591160000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715694 | 3 | XOR | RAX,RDI | 4833c7 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |

### SQLite Symbols

- Total rows: 57
- Rows shown: 57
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
| ram | 5368721464 | engine_global_ticks |  | 0 |
| ram | 5368713392 | ?combine@overload_fixture@@YAHHH@Z |  | 0 |
| ram | 5368717976 | engine_midi |  | 0 |
| ram | 5368717460 | engine_non_ascii |  | 0 |
| ram | 5368717856 | engine_png |  | 0 |
| ram | 5368717784 | engine_pointer_data |  | 0 |
| ram | 5368721448 | engine_selected_callback |  | 0 |
| ram | 5368721408 | engine_selector |  | 0 |
| ram | 5368717436 | engine_short |  | 0 |
| ram | 5368721460 | engine_state |  | 0 |
| ram | 5368717776 | engine_table_sentinel |  | 0 |
| ram | 5368714448 | engine_tick |  | 0 |
| ram | 5368713408 | ?combine@overload_fixture@@YAMMM@Z |  | 0 |
| ram | 5368717448 | engine_unterminated |  | 0 |
| ram | 5368717928 | engine_wave |  | 0 |
| ram | 5368713216 | filler_engine_a |  | 0 |
| ram | 5368713248 | filler_engine_b |  | 0 |
| ram | 5368713280 | filler_engine_c |  | 0 |
| ram | 5368713312 | filler_engine_d |  | 0 |
| ram | 5368715344 | fixture_entry |  | 0 |
| ram | 5368713872 | invoke_callback |  | 0 |
| ram | 5368713600 | mutual_alpha |  | 0 |
| ram | 5368713648 | mutual_beta |  | 0 |
| ram | 5368713360 | ?scale@Calculator@demangle_fixture@@SAHH@Z |  | 0 |
| ram | 5368713504 | overloaded_sum |  | 0 |
| ram | 5368713520 | overloaded_sum_float |  | 0 |
| ram | 5368713552 | recursive_score |  | 0 |
| ram | 5368714224 | resource_lookup |  | 0 |
| ram | 5368714416 | shutdown_engine |  | 0 |
| ram | 5368714016 | snapshot_damage |  | 0 |
| ram | 5368715248 | snapshot_eight_argument_callee |  | 0 |
| ram | 5368715280 | snapshot_eight_argument_caller |  | 0 |
| ram | 5368713824 | sparse_mode |  | 0 |
| ram | 5368713696 | switch_mode |  | 0 |
| ram | 5368714080 | abort_path_one |  | 0 |
| ram | 5368714352 | system_calls |  | 0 |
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

- Total rows: 1
- Rows shown: 1
- Sampling: all

| Run | Status | Sequence |
| --- | --- | --- |
| analysis-3 | completed | 666 |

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

### `0x140001040` filler_engine_c

- Status: `complete`
- Read revision: 666
- Signature: `C source: void filler_engine_c(void)`
- Raw instructions: 4
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

void filler_engine_c(void)

{
  DAT_140003034 = DAT_140003034 + 0x33;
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
- Read revision: 666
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
- Read revision: 666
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
- Read revision: 666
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
- Read revision: 666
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

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001260` sparse_mode

- Status: `complete`
- Read revision: 666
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

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001300` update_entity_pointer

- Status: `complete`
- Read revision: 666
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

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001320` snapshot_damage

- Status: `complete`
- Read revision: 666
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
- Read revision: 666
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
- Read revision: 666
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

  if (DAT_140003000 == -1) {
    engine_abort();
    pcVar1 = (code *)userop_16(3);
    (*pcVar1)();
    return;
  }
  DAT_140003034 = DAT_140003034 + 1;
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

- Total items: 0
- Items shown: 0

- _none_

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_
