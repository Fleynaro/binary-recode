# ReCode Integration Report

- **Status:** PARTIAL
- **Test:** `ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport`
- **Fixture:** `services/analyzers/tests/data/test_analyzers_integration.exe`
- **SQLite projection:** `build/test-reports/project/projection.sqlite`
- **Sampling seed:** `0x415243485f504531`
- **Limits:** functions=50, decompilations=10, instructions=1000, sqlite_instructions=200, text_chars=100
- **Load revision:** 612
- **Analysis revision:** 618
- **Analyzer profile:** full (35 registered)
- **Entity profile:** missing references/data
- **SQLite checkpoint:** 618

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

- Revision: 618
- Functions: 34
- Instructions: 513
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
| ram | 5368714080 | abort_path_one |  | false | false | decoded | 11 | ram:5368714080-5368714119 | C source: void abort_path_one(void) | blocks=3, thunk=<none>, variables=0 |
| ram | 5368714128 | abort_path_two |  | false | false | decoded | 11 | ram:5368714128-5368714168 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368714176 | abort_path_three |  | false | false | decoded | 11 | ram:5368714176-5368714216 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368714224 | resource_lookup |  | false | false | decoded | 27 | ram:5368714224-5368714343 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368714352 | system_calls |  | false | false | decoded | 10 | ram:5368714352-5368714398 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368714416 | shutdown_engine |  | false | false | decoded | 4 | ram:5368714416-5368714432 | <none> | blocks=1, thunk=<none>, variables=0 |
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
| ListingStateChanged | 513 |
| MemoryStateChanged | 7 |
| ProjectCreated | 1 |
| ProjectInputsChanged | 1 |
| SymbolStateChanged | 56 |

### SQLite Event Records

- Total rows: 618
- Rows shown: 100
- Sampling: stable-random

| Sequence | Event type | Service | Payload |
| --- | --- | --- | --- |
| 11 | SymbolStateChanged | symbol | id=export-2;address=5368713392;address_space=ram;external_identity=;name=?combine@overload_fixtur... |
| 16 | SymbolStateChanged | symbol | id=export-7;address=5368714128;address_space=ram;external_identity=;name=abort_path_two;namespace... |
| 27 | SymbolStateChanged | symbol | id=export-18;address=5368717808;address_space=ram;external_identity=;name=engine_gif;namespace=;k... |
| 35 | SymbolStateChanged | symbol | id=export-26;address=5368721452;address_space=ram;external_identity=;name=engine_state;namespace=... |
| 36 | SymbolStateChanged | symbol | id=export-27;address=5368717776;address_space=ram;external_identity=;name=engine_table_sentinel;n... |
| 38 | SymbolStateChanged | symbol | id=export-29;address=5368717448;address_space=ram;external_identity=;name=engine_unterminated;nam... |
| 51 | SymbolStateChanged | symbol | id=export-42;address=5368714224;address_space=ram;external_identity=;name=resource_lookup;namespa... |
| 52 | SymbolStateChanged | symbol | id=export-43;address=5368714416;address_space=ram;external_identity=;name=shutdown_engine;namespa... |
| 63 | SymbolStateChanged | symbol | id=import-1;address=5368717320;address_space=ram;external_identity=KERNEL32.dll!ExitProcess;name=... |
| 65 | SymbolStateChanged | symbol | id=import-3;address=5368717344;address_space=ram;external_identity=USER32.dll!LoadStringW;name=Lo... |
| 79 | ListingStateChanged | sleigh | id=instruction-ram-5368715405;space=ram;address=5368715405;length=7;mnemonic=LEA;assembly=RDI,[0x... |
| 87 | ListingStateChanged | sleigh | id=instruction-ram-5368715446;space=ram;address=5368715446;length=2;mnemonic=MOV;assembly=ECX,EBX... |
| 90 | ListingStateChanged | sleigh | id=instruction-ram-5368715459;space=ram;address=5368715459;length=2;mnemonic=INC;assembly=EBX;byt... |
| 108 | ListingStateChanged | sleigh | id=instruction-ram-5368715544;space=ram;address=5368715544;length=5;mnemonic=LEA;assembly=RCX,[RS... |
| 111 | ListingStateChanged | sleigh | id=instruction-ram-5368715559;space=ram;address=5368715559;length=5;mnemonic=CALL;assembly=0x1400... |
| 114 | ListingStateChanged | sleigh | id=instruction-ram-5368715574;space=ram;address=5368715574;length=5;mnemonic=CALL;assembly=0x1400... |
| 117 | ListingStateChanged | sleigh | id=instruction-ram-5368715590;space=ram;address=5368715590;length=2;mnemonic=XOR;assembly=EAX,ECX... |
| 127 | ListingStateChanged | sleigh | id=instruction-ram-5368715639;space=ram;address=5368715639;length=5;mnemonic=LEA;assembly=RCX,[RS... |
| 133 | ListingStateChanged | sleigh | id=instruction-ram-5368715673;space=ram;address=5368715673;length=5;mnemonic=MOV;assembly=RBX,qwo... |
| 134 | ListingStateChanged | sleigh | id=instruction-ram-5368715678;space=ram;address=5368715678;length=4;mnemonic=ADD;assembly=RSP,0x6... |
| 135 | ListingStateChanged | sleigh | id=instruction-ram-5368715682;space=ram;address=5368715682;length=1;mnemonic=POP;assembly=RDI;byt... |
| 152 | ListingStateChanged | sleigh | id=instruction-ram-5368713360;space=ram;address=5368713360;length=3;mnemonic=LEA;assembly=EAX,[RC... |
| 153 | ListingStateChanged | sleigh | id=instruction-ram-5368713363;space=ram;address=5368713363;length=6;mnemonic=MOV;assembly=dword p... |
| 156 | FunctionStateChanged | sleigh | block.0.id=function-5368713360.block.0;block.0.instruction.0=5368713360;block.0.instruction.1=536... |
| 157 | ListingStateChanged | sleigh | id=instruction-ram-5368714080;space=ram;address=5368714080;length=4;mnemonic=SUB;assembly=RSP,0x2... |
| 176 | ListingStateChanged | sleigh | id=instruction-ram-5368714206;space=ram;address=5368714206;length=4;mnemonic=ADD;assembly=RSP,0x2... |
| 177 | ListingStateChanged | sleigh | id=instruction-ram-5368714210;space=ram;address=5368714210;length=1;mnemonic=RET;assembly=;bytes=... |
| 181 | ListingStateChanged | sleigh | id=instruction-ram-5368714128;space=ram;address=5368714128;length=4;mnemonic=SUB;assembly=RSP,0x2... |
| 190 | ListingStateChanged | sleigh | id=instruction-ram-5368714163;space=ram;address=5368714163;length=5;mnemonic=CALL;assembly=0x1400... |
| 208 | ListingStateChanged | sleigh | id=instruction-ram-5368714061;space=ram;address=5368714061;length=6;mnemonic=MOV;assembly=dword p... |
| 216 | ListingStateChanged | sleigh | id=instruction-ram-5368714460;space=ram;address=5368714460;length=2;mnemonic=PUSH;assembly=R12;by... |
| 218 | ListingStateChanged | sleigh | id=instruction-ram-5368714464;space=ram;address=5368714464;length=2;mnemonic=PUSH;assembly=R14;by... |
| 219 | ListingStateChanged | sleigh | id=instruction-ram-5368714466;space=ram;address=5368714466;length=2;mnemonic=PUSH;assembly=R15;by... |
| 239 | ListingStateChanged | sleigh | id=instruction-ram-5368714567;space=ram;address=5368714567;length=8;mnemonic=MOV;assembly=dword p... |
| 253 | ListingStateChanged | sleigh | id=instruction-ram-5368714641;space=ram;address=5368714641;length=2;mnemonic=MOV;assembly=ECX,EDI... |
| 261 | ListingStateChanged | sleigh | id=instruction-ram-5368714676;space=ram;address=5368714676;length=5;mnemonic=CALL;assembly=0x1400... |
| 264 | ListingStateChanged | sleigh | id=instruction-ram-5368714691;space=ram;address=5368714691;length=3;mnemonic=MOV;assembly=R12D,EA... |
| 270 | ListingStateChanged | sleigh | id=instruction-ram-5368714719;space=ram;address=5368714719;length=8;mnemonic=LEA;assembly=RCX,[RS... |
| 271 | ListingStateChanged | sleigh | id=instruction-ram-5368714727;space=ram;address=5368714727;length=3;mnemonic=AND;assembly=EBP,0x3... |
| 272 | ListingStateChanged | sleigh | id=instruction-ram-5368714730;space=ram;address=5368714730;length=2;mnemonic=MOV;assembly=EDX,EBP... |
| 285 | ListingStateChanged | sleigh | id=instruction-ram-5368714789;space=ram;address=5368714789;length=3;mnemonic=ADD;assembly=R13D,EA... |
| 286 | ListingStateChanged | sleigh | id=instruction-ram-5368714792;space=ram;address=5368714792;length=5;mnemonic=CALL;assembly=0x1400... |
| 287 | ListingStateChanged | sleigh | id=instruction-ram-5368714797;space=ram;address=5368714797;length=6;mnemonic=MOV;assembly=R8D,0x5... |
| 293 | ListingStateChanged | sleigh | id=instruction-ram-5368714826;space=ram;address=5368714826;length=3;mnemonic=MOV;assembly=R14D,EA... |
| 294 | ListingStateChanged | sleigh | id=instruction-ram-5368714829;space=ram;address=5368714829;length=5;mnemonic=CALL;assembly=0x1400... |
| 311 | ListingStateChanged | sleigh | id=instruction-ram-5368714901;space=ram;address=5368714901;length=3;mnemonic=CVTDQ2PS;assembly=XM... |
| 317 | ListingStateChanged | sleigh | id=instruction-ram-5368714922;space=ram;address=5368714922;length=5;mnemonic=MOV;assembly=EDX,0x3... |
| 319 | ListingStateChanged | sleigh | id=instruction-ram-5368714929;space=ram;address=5368714929;length=2;mnemonic=MOV;assembly=EBX,EAX... |
| 333 | ListingStateChanged | sleigh | id=instruction-ram-5368714979;space=ram;address=5368714979;length=2;mnemonic=XOR;assembly=ECX,EDI... |
| 334 | ListingStateChanged | sleigh | id=instruction-ram-5368714981;space=ram;address=5368714981;length=6;mnemonic=MOV;assembly=dword p... |
| 341 | ListingStateChanged | sleigh | id=instruction-ram-5368715016;space=ram;address=5368715016;length=5;mnemonic=LEA;assembly=RCX,[RS... |
| 343 | ListingStateChanged | sleigh | id=instruction-ram-5368715026;space=ram;address=5368715026;length=8;mnemonic=LEA;assembly=RCX,[RS... |
| 344 | ListingStateChanged | sleigh | id=instruction-ram-5368715034;space=ram;address=5368715034;length=5;mnemonic=CALL;assembly=0x1400... |
| 345 | ListingStateChanged | sleigh | id=instruction-ram-5368715039;space=ram;address=5368715039;length=5;mnemonic=LEA;assembly=RCX,[RS... |
| 353 | ListingStateChanged | sleigh | id=instruction-ram-5368715078;space=ram;address=5368715078;length=2;mnemonic=POP;assembly=R13;byt... |
| 356 | ListingStateChanged | sleigh | id=instruction-ram-5368715083;space=ram;address=5368715083;length=1;mnemonic=POP;assembly=RSI;byt... |
| 376 | ListingStateChanged | sleigh | id=instruction-ram-5368713318;space=ram;address=5368713318;length=3;mnemonic=ADD;assembly=EAX,0x4... |
| 378 | ListingStateChanged | sleigh | id=instruction-ram-5368713327;space=ram;address=5368713327;length=1;mnemonic=RET;assembly=;bytes=... |
| 385 | ListingStateChanged | sleigh | id=instruction-ram-5368713890;space=ram;address=5368713890;length=3;mnemonic=JMP;assembly=RAX;byt... |
| 403 | ListingStateChanged | sleigh | id=instruction-ram-5368713661;space=ram;address=5368713661;length=4;mnemonic=ADD;assembly=RSP,0x2... |
| 404 | ListingStateChanged | sleigh | id=instruction-ram-5368713665;space=ram;address=5368713665;length=1;mnemonic=RET;assembly=;bytes=... |
| 406 | ListingStateChanged | sleigh | id=instruction-ram-5368713668;space=ram;address=5368713668;length=5;mnemonic=CALL;assembly=0x1400... |
| 423 | ListingStateChanged | sleigh | id=instruction-ram-5368713560;space=ram;address=5368713560;length=3;mnemonic=CMP;assembly=ECX,0x1... |
| 427 | ListingStateChanged | sleigh | id=instruction-ram-5368713574;space=ram;address=5368713574;length=1;mnemonic=POP;assembly=RBX;byt... |
| 440 | ListingStateChanged | sleigh | id=instruction-ram-5368714242;space=ram;address=5368714242;length=5;mnemonic=MOVUPS;assembly=xmmw... |
| 445 | ListingStateChanged | sleigh | id=instruction-ram-5368714263;space=ram;address=5368714263;length=4;mnemonic=LEA;assembly=EDX,[R9... |
| 453 | ListingStateChanged | sleigh | id=instruction-ram-5368714299;space=ram;address=5368714299;length=5;mnemonic=LEA;assembly=R8,[RSP... |
| 460 | ListingStateChanged | sleigh | id=instruction-ram-5368714330;space=ram;address=5368714330;length=6;mnemonic=MOV;assembly=dword p... |
| 461 | ListingStateChanged | sleigh | id=instruction-ram-5368714336;space=ram;address=5368714336;length=7;mnemonic=ADD;assembly=RSP,0xa... |
| 462 | ListingStateChanged | sleigh | id=instruction-ram-5368714343;space=ram;address=5368714343;length=1;mnemonic=RET;assembly=;bytes=... |
| 475 | ListingStateChanged | sleigh | id=instruction-ram-5368714032;space=ram;address=5368714032;length=3;mnemonic=MOV;assembly=dword p... |
| 476 | ListingStateChanged | sleigh | id=instruction-ram-5368714035;space=ram;address=5368714035;length=1;mnemonic=RET;assembly=;bytes=... |
| 481 | ListingStateChanged | sleigh | id=instruction-ram-5368715257;space=ram;address=5368715257;length=4;mnemonic=ADD;assembly=EAX,dwo... |
| 485 | ListingStateChanged | sleigh | id=instruction-ram-5368715273;space=ram;address=5368715273;length=1;mnemonic=RET;assembly=;bytes=... |
| 491 | ListingStateChanged | sleigh | id=instruction-ram-5368715302;space=ram;address=5368715302;length=4;mnemonic=MOV;assembly=dword p... |
| 492 | ListingStateChanged | sleigh | id=instruction-ram-5368715306;space=ram;address=5368715306;length=4;mnemonic=MOV;assembly=EAX,dwo... |
| 493 | ListingStateChanged | sleigh | id=instruction-ram-5368715310;space=ram;address=5368715310;length=4;mnemonic=MOV;assembly=dword p... |
| 508 | ListingStateChanged | sleigh | id=instruction-ram-5368713847;space=ram;address=5368713847;length=3;mnemonic=CMOVNZ;assembly=EAX,... |
| 515 | ListingStateChanged | sleigh | id=instruction-ram-5368713696;space=ram;address=5368713696;length=3;mnemonic=CMP;assembly=ECX,0x7... |
| 519 | ListingStateChanged | sleigh | id=instruction-ram-5368713711;space=ram;address=5368713711;length=7;mnemonic=MOV;assembly=ECX,dwo... |
| 522 | ListingStateChanged | sleigh | id=instruction-ram-5368713771;space=ram;address=5368713771;length=5;mnemonic=MOV;assembly=EAX,0xf... |
| 528 | ListingStateChanged | sleigh | id=instruction-ram-5368714369;space=ram;address=5368714369;length=6;mnemonic=CALL;assembly=qword ... |
| 530 | ListingStateChanged | sleigh | id=instruction-ram-5368714382;space=ram;address=5368714382;length=2;mnemonic=MOV;assembly=EAX,EAX... |
| 539 | ListingStateChanged | sleigh | id=instruction-ram-5368713914;space=ram;address=5368713914;length=3;mnemonic=MOV;assembly=RAX,qwo... |
| 546 | ListingStateChanged | sleigh | id=instruction-ram-5368713933;space=ram;address=5368713933;length=6;mnemonic=MOV;assembly=EDX,dwo... |
| 549 | ListingStateChanged | sleigh | id=instruction-ram-5368713947;space=ram;address=5368713947;length=2;mnemonic=MOV;assembly=EAX,EDI... |
| 555 | FunctionStateChanged | sleigh | block.0.id=function-5368713904.block.0;block.0.instruction.0=5368713904;block.0.instruction.1=536... |
| 571 | ListingStateChanged | sleigh | id=instruction-ram-5368715123;space=ram;address=5368715123;length=3;mnemonic=MOV;assembly=ECX,R8D... |
| 574 | ListingStateChanged | sleigh | id=instruction-ram-5368715132;space=ram;address=5368715132;length=3;mnemonic=SHL;assembly=ECX,0x3... |
| 578 | ListingStateChanged | sleigh | id=instruction-ram-5368715145;space=ram;address=5368715145;length=2;mnemonic=ADD;assembly=ECX,ECX... |
| 582 | ListingStateChanged | sleigh | id=instruction-ram-5368715155;space=ram;address=5368715155;length=3;mnemonic=OR;assembly=ECX,0x1;... |
| 586 | ListingStateChanged | sleigh | id=instruction-ram-5368715168;space=ram;address=5368715168;length=3;mnemonic=MOV;assembly=R8D,dwo... |
| 594 | ListingStateChanged | sleigh | id=instruction-ram-5368715190;space=ram;address=5368715190;length=3;mnemonic=AND;assembly=ECX,0x7... |
| 596 | ListingStateChanged | sleigh | id=instruction-ram-5368715196;space=ram;address=5368715196;length=3;mnemonic=AND;assembly=EAX,0xf... |
| 598 | ListingStateChanged | sleigh | id=instruction-ram-5368715201;space=ram;address=5368715201;length=3;mnemonic=MOV;assembly=EAX,R9D... |
| 602 | ListingStateChanged | sleigh | id=instruction-ram-5368715213;space=ram;address=5368715213;length=2;mnemonic=ADD;assembly=EDX,EAX... |
| 609 | ListingStateChanged | sleigh | id=instruction-ram-5368715232;space=ram;address=5368715232;length=3;mnemonic=ADD;assembly=EAX,R9D... |
| 612 | FunctionStateChanged | sleigh | block.0.id=function-5368715104.block.0;block.0.instruction.0=5368715104;block.0.instruction.1=536... |
| 613 | AnalysisRunStateChanged | runtime.analysis | run=analysis-3;status=started; |
| 615 | AnalysisRunStateChanged | runtime.analysis | run=analysis-5;status=started; |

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
| ram | 5368714080 | 5368714119 | abort_path_one | decoded | sleigh |
| ram | 5368714128 | 5368714168 | abort_path_two | decoded | sleigh |
| ram | 5368714176 | 5368714216 | abort_path_three | decoded | sleigh |
| ram | 5368714224 | 5368714343 | resource_lookup | decoded | sleigh |
| ram | 5368714352 | 5368714398 | system_calls | decoded | sleigh |
| ram | 5368714416 | 5368714432 | shutdown_engine | decoded | sleigh |
| ram | 5368714448 | 5368715085 | engine_tick | decoded | sleigh |
| ram | 5368715104 | 5368715238 | update_packet_control_flags | decoded | sleigh |
| ram | 5368715248 | 5368715273 | snapshot_eight_argument_callee | decoded | sleigh |
| ram | 5368715280 | 5368715333 | snapshot_eight_argument_caller | decoded | sleigh |
| ram | 5368715344 | 5368715683 | fixture_entry | decoded | sleigh |

### SQLite Instructions

- Total rows: 513
- Rows shown: 200
- Sampling: stable-random

| Space | Address | Length | Mnemonic | Assembly | Bytes | Mask | Flow | Fallthrough | Terminal | Target | P-code | Producer | Metadata |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ram | 5368713216 | 6 | MOV | EAX,dword ptr [0x14000302c] | 8b0526200000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713222 | 3 | ADD | EAX,0x11 | 83c011 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713225 | 6 | MOV | dword ptr [0x14000302c],EAX | 89051d200000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713231 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713289 | 6 | MOV | dword ptr [0x14000302c],EAX | 8905dd1f0000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713295 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713327 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713328 | 4 | LEA | EAX,[RDX + R8*0x1] | 428d0402 | f8ffc700 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713338 | 6 | MOV | EAX,dword ptr [0x14000302c] | 8b05ac1f0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713360 | 3 | LEA | EAX,[RCX + RCX*0x2] | 8d0449 | ffc700 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713375 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713420 | 4 | ADDSS | XMM0, XMM1 | f30f58c1 | ffffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713443 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713456 | 3 | ROL | ECX,0x3 | c1c103 | fff800 | 0 | 1 | 0 |  | 24 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713461 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713472 | 6 | XOR | ECX,0xffa5a5a5 | 81f1a5a5a5ff | fff800000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713478 | 6 | AND | ECX,0xffffff | 81e1ffffff00 | fff800000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713504 | 3 | LEA | EAX,[RDX + 0x21] | 8d4221 | ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713507 | 2 | ADD | EAX,ECX | 03c1 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713536 | 4 | ADDSS | XMM0, XMM1 | f30f58c1 | ffffffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713540 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713552 | 2 | PUSH | RBX | 4053 | f8f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713565 | 5 | MOV | EAX,0x1 | b801000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713570 | 4 | ADD | RSP,0x20 | 4883c420 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713583 | 2 | ADD | EAX,EBX | 03c3 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713585 | 4 | ADD | RSP,0x20 | 4883c420 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713606 | 2 | JG | 0x140001192 | 7f0a | ff00 | 2 | 1 | 0 | 5368713618 | 4 | sleigh | operands=1, flow=2, target=5368713618, pcode=0 |
| ram | 5368713613 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713620 | 5 | CALL | 0x1400011b0 | e817000000 | ff00000000 | 4 | 1 | 0 | 5368713648 | 3 | sleigh | operands=1, flow=4, target=5368713648, pcode=0 |
| ram | 5368713627 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713652 | 2 | TEST | ECX,ECX | 85c9 | ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713654 | 2 | JG | 0x1400011c2 | 7f0a | ff00 | 2 | 1 | 0 | 5368713666 | 4 | sleigh | operands=1, flow=2, target=5368713666, pcode=0 |
| ram | 5368713656 | 5 | MOV | EAX,0x3 | b803000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713665 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713666 | 2 | DEC | ECX | ffc9 | fff8 | 0 | 1 | 0 |  | 9 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713680 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713696 | 3 | CMP | ECX,0x7 | 83f907 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713771 | 5 | MOV | EAX,0xffffffff | b8ffffffff | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713776 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713824 | 3 | CMP | ECX,-0x64 | 83f99c | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713850 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713857 | 5 | MOV | EAX,0x1 | b801000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713872 | 2 | MOV | EAX,ECX | 8bc1 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713874 | 7 | LEA | RCX,[0x1400021b0] | 488d0d170f0000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713884 | 4 | MOV | RAX,qword ptr [RCX + RAX*0x8] | 488b04c1 | f8ffc700 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713890 | 3 | JMP | RAX | 48ffe0 | f8fff8 | 5 | 0 | 1 |  | 1 | sleigh | operands=1, flow=5, target=<none>, pcode=0 |
| ram | 5368713909 | 1 | PUSH | RDI | 57 | f8 | 0 | 1 | 0 |  | 3 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368713914 | 3 | MOV | RAX,qword ptr [RCX] | 488b01 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713917 | 3 | MOV | RBX,RCX | 488bd9 | f8ffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713922 | 3 | MOV | RDX,qword ptr [RBX] | 488b13 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713933 | 6 | MOV | EDX,dword ptr [0x14000302c] | 8b15591d0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713939 | 5 | MOV | RBX,qword ptr [RSP + 0x30] | 488b5c2430 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713947 | 2 | MOV | EAX,EDI | 8bc7 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368713962 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368713987 | 2 | JNZ | 0x140001309 | 7504 | ff00 | 2 | 1 | 0 | 5368713993 | 2 | sleigh | operands=1, flow=2, target=5368713993, pcode=0 |
| ram | 5368713989 | 3 | LEA | EAX,[RCX + -0x1] | 8d41ff | ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714016 | 3 | TEST | RCX,RCX | 4885c9 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714019 | 2 | JNZ | 0x14000132b | 7506 | ff00 | 2 | 1 | 0 | 5368714027 | 2 | sleigh | operands=1, flow=2, target=5368714027, pcode=0 |
| ram | 5368714021 | 5 | MOV | EAX,0xffffffff | b8ffffffff | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714030 | 2 | SUB | EAX,EDX | 2bc2 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714035 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368714067 | 2 | JMP | 0x140001342 | ebed | ff00 | 1 | 0 | 1 | 5368714050 | 1 | sleigh | operands=1, flow=1, target=5368714050, pcode=0 |
| ram | 5368714080 | 4 | SUB | RSP,0x28 | 4883ec28 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714084 | 6 | MOV | EAX,dword ptr [0x140003000] | 8b05961c0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714109 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714114 | 5 | CALL | 0x140001340 | e8b9ffffff | ff00000000 | 4 | 1 | 0 | 5368714048 | 3 | sleigh | operands=1, flow=4, target=5368714048, pcode=0 |
| ram | 5368714128 | 4 | SUB | RSP,0x28 | 4883ec28 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714141 | 2 | JZ | 0x1400013b3 | 7414 | ff00 | 2 | 1 | 0 | 5368714163 | 1 | sleigh | operands=1, flow=2, target=5368714163, pcode=0 |
| ram | 5368714143 | 6 | MOV | EAX,dword ptr [0x14000302c] | 8b05871c0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714149 | 3 | ADD | EAX,0x2 | 83c002 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714162 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368714176 | 4 | SUB | RSP,0x28 | 4883ec28 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714180 | 6 | MOV | EAX,dword ptr [0x140003000] | 8b05361c0000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714186 | 3 | CMP | EAX,-0x3 | 83f8fd | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714210 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368714216 | 1 | INT3 |  | cc | ff | 6 | 0 | 1 |  | 3 | sleigh | operands=0, flow=6, target=<none>, pcode=0 |
| ram | 5368714224 | 3 | MOV | RAX,RSP | 488bc4 | f8ffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714242 | 5 | MOVUPS | xmmword ptr [RSP + 0x20], XMM0 | 0f11442420 | ffffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714267 | 4 | MOVUPS | xmmword ptr [RAX + -0x58], XMM0 | 0f1140a8 | ffffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714287 | 6 | CALL | qword ptr [0x140002020] | ff15eb0b0000 | ffff00000000 | 6 | 1 | 0 |  | 4 | sleigh | operands=1, flow=6, target=<none>, pcode=0 |
| ram | 5368714312 | 4 | LEA | EDX,[R9 + 0x26] | 418d5126 | f8ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714343 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368714363 | 6 | CALL | qword ptr [0x140002010] | ff158f0b0000 | ffff00000000 | 6 | 1 | 0 |  | 4 | sleigh | operands=1, flow=6, target=<none>, pcode=0 |
| ram | 5368714375 | 7 | MOV | RCX,qword ptr [0x140003030] | 488b0da21b0000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714384 | 3 | ADD | RCX,RAX | 4803c8 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714394 | 4 | ADD | RSP,0x28 | 4883c428 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714448 | 5 | MOV | qword ptr [RSP + 0x10],RBX | 48895c2410 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714477 | 8 | MOVAPS | xmmword ptr [RSP + 0xc0], XMM6 | 0f29b424c0000000 | ffffc73800000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714490 | 6 | MOV | R9D,0x5a | 41b95a000000 | f8f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714506 | 7 | MOV | EAX,dword ptr [RSP + 0x128] | 8b842428010000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714515 | 7 | MOV | R8,qword ptr [0x140003030] | 4c8b05161b0000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714527 | 3 | ADD | R8,RAX | 4c03c0 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714530 | 5 | MOV | qword ptr [RSP + 0x30],R8 | 4c89442430 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714538 | 7 | MOV | EAX,dword ptr [RSP + 0x128] | 8b842428010000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714556 | 5 | CALL | 0x140001ac0 | e87f050000 | ff00000000 | 4 | 1 | 0 | 5368715968 | 3 | sleigh | operands=1, flow=4, target=5368715968, pcode=0 |
| ram | 5368714575 | 3 | MOV | R8,RBX | 4c8bc3 | f8ffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714595 | 6 | MOV | R9D,0x20 | 41b920000000 | f8f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714620 | 5 | MOV | EDX,0x7002 | ba02700000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714625 | 5 | LEA | RCX,[RSP + 0x48] | 488d4c2448 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714630 | 6 | MOV | R8D,0x1000 | 41b800100000 | f8f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714636 | 5 | CALL | 0x140001a50 | e8bf040000 | ff00000000 | 4 | 1 | 0 | 5368715856 | 3 | sleigh | operands=1, flow=4, target=5368715856, pcode=0 |
| ram | 5368714653 | 3 | AND | ECX,0x1 | 83e101 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714666 | 5 | MOV | qword ptr [RSP + 0x40],RAX | 4889442440 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714671 | 5 | MOV | RCX,qword ptr [RSP + RCX*0x8 + 0x38] | 488b4ccc38 | f8ffc70000 | 0 | 1 | 0 |  | 5 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714681 | 5 | MOV | EDX,0x5 | ba05000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714686 | 5 | LEA | RCX,[RSP + 0x78] | 488d4c2478 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714704 | 8 | LEA | RCX,[RSP + 0x98] | 488d8c2498000000 | f8ffc73800000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714719 | 8 | LEA | RCX,[RSP + 0x98] | 488d8c2498000000 | f8ffc73800000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714754 | 5 | LEA | RCX,[RSP + 0x60] | 488d4c2460 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714762 | 5 | CALL | 0x140001c40 | e831060000 | ff00000000 | 4 | 1 | 0 | 5368716352 | 3 | sleigh | operands=1, flow=4, target=5368716352, pcode=0 |
| ram | 5368714775 | 5 | CALL | 0x140001c20 | e804060000 | ff00000000 | 4 | 1 | 0 | 5368716320 | 3 | sleigh | operands=1, flow=4, target=5368716320, pcode=0 |
| ram | 5368714780 | 7 | MOV | EDX,dword ptr [RSP + 0x128] | 8b942428010000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714787 | 2 | MOV | ECX,EDI | 8bcf | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714813 | 3 | MOV | R15D,EAX | 448bf8 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714826 | 3 | MOV | R14D,EAX | 448bf0 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714829 | 5 | CALL | 0x140001090 | e83efaffff | ff00000000 | 4 | 1 | 0 | 5368713360 | 3 | sleigh | operands=1, flow=4, target=5368713360, pcode=0 |
| ram | 5368714834 | 6 | MOV | ECX,dword ptr [0x140003000] | 8b0da8190000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714848 | 6 | MOV | ECX,dword ptr [0x140003000] | 8b0d9a190000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714854 | 2 | MOV | EDI,EAX | 8bf8 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714856 | 5 | CALL | 0x140001260 | e8f3fbffff | ff00000000 | 4 | 1 | 0 | 5368713824 | 3 | sleigh | operands=1, flow=4, target=5368713824, pcode=0 |
| ram | 5368714861 | 2 | ADD | EDI,EAX | 03f8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714871 | 2 | MOV | ECX,EBP | 8bcd | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714875 | 5 | CALL | 0x140001180 | e800fbffff | ff00000000 | 4 | 1 | 0 | 5368713600 | 3 | sleigh | operands=1, flow=4, target=5368713600, pcode=0 |
| ram | 5368714880 | 7 | MOV | EBP,dword ptr [RSP + 0x110] | 8bac2410010000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714911 | 3 | MOV | ECX,R12D | 418bcc | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714917 | 5 | CALL | 0x140001120 | e876faffff | ff00000000 | 4 | 1 | 0 | 5368713504 | 3 | sleigh | operands=1, flow=4, target=5368713504, pcode=0 |
| ram | 5368714929 | 2 | MOV | EBX,EAX | 8bd8 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714936 | 8 | MOVZX | ECX,byte ptr [RSP + 0x120] | 0fb68c2420010000 | ffffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714944 | 2 | ADD | EBX,EAX | 03d8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714951 | 2 | ADD | EBX,ECX | 03d9 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714976 | 3 | ADD | EDI,R13D | 4103fd | f8ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714981 | 6 | MOV | dword ptr [0x140003038],ECX | 890d4d190000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714996 | 3 | ADD | RDX,RCX | 4803d1 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368714999 | 5 | LEA | RCX,[RSP + 0x48] | 488d4c2448 | f8ffc73800 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715004 | 7 | MOV | qword ptr [0x140003030],RDX | 4889152d190000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715011 | 5 | CALL | 0x140001b50 | e848040000 | ff00000000 | 4 | 1 | 0 | 5368716112 | 3 | sleigh | operands=1, flow=4, target=5368716112, pcode=0 |
| ram | 5368715034 | 5 | CALL | 0x140001b30 | e811040000 | ff00000000 | 4 | 1 | 0 | 5368716080 | 3 | sleigh | operands=1, flow=4, target=5368716080, pcode=0 |
| ram | 5368715057 | 2 | MOV | EAX,EDI | 8bc7 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715059 | 8 | MOVAPS | XMM6, xmmword ptr [RSP + 0xc0] | 0f28b424c0000000 | ffffc73800000000 | 0 | 1 | 0 |  | 7 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715067 | 7 | ADD | RSP,0xd0 | 4881c4d0000000 | f8fff800000000 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715074 | 2 | POP | R15 | 415f | f8f8 | 0 | 1 | 0 |  | 4 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715110 | 2 | JNZ | 0x14000176b | 7503 | ff00 | 2 | 1 | 0 | 5368715115 | 2 | sleigh | operands=1, flow=2, target=5368715115, pcode=0 |
| ram | 5368715114 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368715115 | 3 | MOV | R9D,dword ptr [RCX] | 448b09 | f8ffc0 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715118 | 2 | MOV | EAX,EDX | 8bc2 | ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715129 | 3 | ADD | R8B,DL | 4402c2 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715135 | 2 | OR | ECX,EAX | 0bc8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715140 | 5 | AND | EAX,0xffffff01 | 2501ffffff | ff00000000 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715147 | 2 | OR | ECX,EAX | 0bc8 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715152 | 3 | SHR | EAX,0x8 | c1e808 | fff800 | 0 | 1 | 0 |  | 42 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715158 | 3 | MOVZX | EDX,AL | 0fb6d0 | ffffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715168 | 3 | MOV | R8D,dword ptr [R10] | 458b02 | f8ffc0 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715171 | 3 | MOV | EAX,R8D | 418bc0 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715183 | 2 | ADD | EDX,EAX | 03d0 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715190 | 3 | AND | ECX,0x7 | 83e107 | fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715193 | 3 | SHR | EAX,0x4 | c1e804 | fff800 | 0 | 1 | 0 |  | 42 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715199 | 2 | ADD | EDX,EAX | 03d0 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715206 | 4 | AND | R9D,0x1 | 4183e101 | f8fff800 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715215 | 3 | MOV | EAX,R8D | 418bc0 | f8ffc0 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715218 | 3 | SHR | EAX,0x4 | c1e804 | fff800 | 0 | 1 | 0 |  | 42 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715228 | 2 | ADD | EAX,EDX | 03c2 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715238 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368715248 | 3 | LEA | EAX,[RCX + RDX*0x1] | 8d0411 | ffc700 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715273 | 1 | RET |  | c3 | ff | 7 | 0 | 1 |  | 3 | sleigh | operands=0, flow=7, target=<none>, pcode=0 |
| ram | 5368715280 | 4 | SUB | RSP,0x48 | 4883ec48 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715284 | 7 | MOV | EAX,dword ptr [RSP + 0x88] | 8b842488000000 | ffc73800000000 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715306 | 4 | MOV | EAX,dword ptr [RSP + 0x78] | 8b442478 | ffc73800 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715310 | 4 | MOV | dword ptr [RSP + 0x28],EAX | 89442428 | ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715314 | 4 | MOV | EAX,dword ptr [RSP + 0x70] | 8b442470 | ffc73800 | 0 | 1 | 0 |  | 4 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715322 | 5 | CALL | 0x1400017f0 | e8b1ffffff | ff00000000 | 4 | 1 | 0 | 5368715248 | 3 | sleigh | operands=1, flow=4, target=5368715248, pcode=0 |
| ram | 5368715329 | 4 | ADD | RSP,0x48 | 4883c448 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715344 | 5 | MOV | qword ptr [RSP + 0x8],RBX | 48895c2408 | f8ffc73800 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715350 | 4 | SUB | RSP,0x60 | 4883ec60 | f8fff800 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715354 | 5 | CALL | 0x140001000 | e8a1f7ffff | ff00000000 | 4 | 1 | 0 | 5368713216 | 3 | sleigh | operands=1, flow=4, target=5368713216, pcode=0 |
| ram | 5368715369 | 5 | CALL | 0x140001060 | e8f2f7ffff | ff00000000 | 4 | 1 | 0 | 5368713312 | 3 | sleigh | operands=1, flow=4, target=5368713312, pcode=0 |
| ram | 5368715389 | 5 | CALL | 0x140001390 | e80efbffff | ff00000000 | 4 | 1 | 0 | 5368714128 | 3 | sleigh | operands=1, flow=4, target=5368714128, pcode=0 |
| ram | 5368715415 | 5 | CALL | 0x1400014d0 | e834fcffff | ff00000000 | 4 | 1 | 0 | 5368714448 | 3 | sleigh | operands=1, flow=4, target=5368714448, pcode=0 |
| ram | 5368715426 | 2 | XOR | EBX,EBX | 33db | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715428 | 4 | NOP | dword ptr [RAX] | 0f1f4000 | fffff8ff | 0 | 1 | 0 |  | 0 | sleigh | operands=1, flow=0, target=<none>, pcode=0 |
| ram | 5368715448 | 5 | CALL | 0x140001290 | e8d3f9ffff | ff00000000 | 4 | 1 | 0 | 5368713872 | 3 | sleigh | operands=1, flow=4, target=5368713872, pcode=0 |
| ram | 5368715453 | 6 | MOV | ECX,dword ptr [0x14000302c] | 8b0d69170000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715463 | 6 | MOV | dword ptr [0x14000302c],EAX | 89055f170000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715479 | 8 | MOV | dword ptr [RSP + 0x38],0x8 | c744243808000000 | ffff380000000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715487 | 8 | MOV | dword ptr [RSP + 0x30],0x7 | c744243007000000 | ffff380000000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715495 | 8 | MOV | dword ptr [RSP + 0x28],0x6 | c744242806000000 | ffff380000000000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715515 | 4 | LEA | R8D,[RDX + 0x1] | 448d4201 | f8ffc000 | 0 | 1 | 0 |  | 3 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715539 | 2 | XOR | EAX,ECX | 33c1 | ffc0 | 0 | 1 | 0 |  | 10 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715541 | 3 | MOV | R8,RDI | 4c8bc7 | f8ffc0 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715549 | 6 | MOV | dword ptr [0x14000302c],EAX | 890509170000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715559 | 5 | CALL | 0x1400019f0 | e8c4000000 | ff00000000 | 4 | 1 | 0 | 5368715760 | 3 | sleigh | operands=1, flow=4, target=5368715760, pcode=0 |
| ram | 5368715564 | 5 | MOV | EDX,0x7 | ba07000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715574 | 5 | CALL | 0x140001320 | e8e5f9ffff | ff00000000 | 4 | 1 | 0 | 5368714016 | 3 | sleigh | operands=1, flow=4, target=5368714016, pcode=0 |
| ram | 5368715579 | 6 | MOV | ECX,dword ptr [0x14000302c] | 8b0deb160000 | ffc700000000 | 0 | 1 | 0 |  | 2 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715585 | 5 | MOV | EDX,0x7 | ba07000000 | f800000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715600 | 5 | CALL | 0x140001320 | e8cbf9ffff | ff00000000 | 4 | 1 | 0 | 5368714016 | 3 | sleigh | operands=1, flow=4, target=5368714016, pcode=0 |
| ram | 5368715613 | 6 | MOV | dword ptr [0x14000302c],EAX | 8905c9160000 | ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715629 | 7 | MOV | RAX,qword ptr [0x140003030] | 488b05bc160000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715636 | 3 | XOR | RAX,RCX | 4833c1 | f8ffc0 | 0 | 1 | 0 |  | 9 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715651 | 7 | MOV | RAX,qword ptr [0x140003030] | 488b05a6160000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |
| ram | 5368715661 | 7 | MOV | qword ptr [0x140003030],RAX | 4889059c160000 | f8ffc700000000 | 0 | 1 | 0 |  | 1 | sleigh | operands=2, flow=0, target=<none>, pcode=0 |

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
| analysis-3 | completed | 614 |
| analysis-5 | completed | 616 |
| analysis-7 | completed | 618 |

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
- Read revision: 618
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
- Read revision: 618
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
- Read revision: 618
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
- Read revision: 618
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
- Read revision: 618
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
- Read revision: 618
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
- Read revision: 618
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
- Read revision: 618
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
- Read revision: 618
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
- Read revision: 618
- Signature: `C source: void abort_path_one(void)`
- Raw instructions: 11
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
