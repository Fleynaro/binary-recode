# ReCode Integration Report

- **Status:** PASS
- **Test:** `ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport`
- **Fixture:** `services/analyzers/tests/data/test_analyzers_integration.exe`
- **SQLite projection:** `build/test-reports/project/projection.sqlite`
- **Sampling seed:** `0x415243485f504531`
- **Limits:** functions=50, decompilations=10, instructions=1000, sqlite_instructions=200, text_chars=100
- **Load revision:** 102
- **Analysis revision:** 108
- **Analyzer profile:** full (35 registered)
- **Entity profile:** complete
- **SQLite checkpoint:** 108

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

- Revision: 108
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
| ram | 5368713280 | filler_engine_c |  | false | false | decoded | 4 | ram:5368713280-5368713295 | C source: type.undefined8 filler_engine_c(void) | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713312 | filler_engine_d |  | false | false | decoded | 4 | ram:5368713312-5368713327 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713328 | _add_Calculator_demangle_fixture_QEAAHHH_Z |  | false | false | decoded | 4 | ram:5368713328-5368713344 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713360 | _scale_Calculator_demangle_fixture_SAHH_Z |  | false | false | decoded | 4 | ram:5368713360-5368713375 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713392 | _combine_overload_fixture_YAHHH_Z |  | false | false | decoded | 3 | ram:5368713392-5368713397 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713408 | _combine_overload_fixture_YAMMM_Z |  | false | false | decoded | 4 | ram:5368713408-5368713424 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713440 | callback_add |  | false | false | decoded | 2 | ram:5368713440-5368713443 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713456 | callback_rotate |  | false | false | decoded | 3 | ram:5368713456-5368713461 | C source: type.undefined8 callback_rotate(uint4 param_1) | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713472 | callback_mask |  | false | false | decoded | 4 | ram:5368713472-5368713486 | C source: type.undefined8 callback_mask(uint4 param_1) | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713504 | overloaded_sum |  | false | false | decoded | 3 | ram:5368713504-5368713509 | C source: type.undefined8 overloaded_sum(int4 param_1,int4 param_2) | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713520 | overloaded_sum_float |  | false | false | decoded | 4 | ram:5368713520-5368713540 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713552 | recursive_score |  | false | false | decoded | 15 | ram:5368713552-5368713590 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368713600 | mutual_alpha |  | false | false | decoded | 11 | ram:5368713600-5368713631 | C source: type.undefined8 mutual_alpha(int4 param_1) | blocks=3, thunk=<none>, variables=0 |
| ram | 5368713648 | mutual_beta |  | false | false | decoded | 11 | ram:5368713648-5368713680 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368713696 | switch_mode |  | false | false | decoded | 9 | ram:5368713696-5368713722,ram:5368713771-5368713776 | <none> | blocks=3, thunk=<none>, variables=0 |
| ram | 5368713824 | sparse_mode |  | false | false | decoded | 13 | ram:5368713824-5368713862 | C source: type.undefined8 sparse_mode(int4 param_1) | blocks=6, thunk=<none>, variables=0 |
| ram | 5368713872 | invoke_callback |  | false | false | decoded | 6 | ram:5368713872-5368713892 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713904 | update_entity |  | false | false | decoded | 19 | ram:5368713904-5368713962 | <none> | blocks=1, thunk=<none>, variables=0 |
| ram | 5368713984 | update_entity_pointer |  | false | false | decoded | 6 | ram:5368713984-5368713999 | C source: type.undefined8 update_entity_pointer(int8 param_1,int4 param_2) | blocks=3, thunk=<none>, variables=0 |
| ram | 5368714016 | snapshot_damage |  | false | false | decoded | 8 | ram:5368714016-5368714035 | C source: type.undefined8 snapshot_damage(int8 param_1,int4 param_2) | blocks=3, thunk=<none>, variables=0 |
| ram | 5368714048 | engine_abort |  | false | false | decoded | 5 | ram:5368714048-5368714068 | C source: type.undefined8 engine_abort(void) | blocks=2, thunk=<none>, variables=0 |
| ram | 5368714080 | abort_path_one |  | false | false | decoded | 19 | ram:5368714080-5368714127 | C source: type.undefined8 abort_path_one(void) | blocks=3, thunk=<none>, variables=0 |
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

- Total rows: 8
- Rows shown: 8
- Sampling: all

| Event type | Rows |
| --- | --- |
| AnalysisRunStateChanged | 6 |
| FunctionStateChanged | 34 |
| ListingChunkPublished | 1 |
| MemoryStateChanged | 7 |
| NamespaceCreated | 2 |
| ProjectCreated | 1 |
| ProjectInputsChanged | 1 |
| SymbolStateChanged | 56 |

### SQLite Event History

- Total rows: 108
- Rows shown: 100
- Sampling: stable-random

| Sequence | Event type | Service | Summary |
| --- | --- | --- | --- |
| 1 | ProjectCreated | runtime |  |
| 2 | ProjectInputsChanged | pe_loader | fixture.exe |
| 3 | MemoryStateChanged | project_memory | Headers |
| 4 | MemoryStateChanged | project_memory | .text |
| 5 | MemoryStateChanged | project_memory | .rdata |
| 6 | MemoryStateChanged | project_memory | .data |
| 7 | MemoryStateChanged | project_memory | .pdata |
| 8 | MemoryStateChanged | project_memory | .rsrc |
| 9 | MemoryStateChanged | project_memory | .reloc |
| 10 | NamespaceCreated | user |  |
| 11 | NamespaceCreated | user |  |
| 12 | SymbolStateChanged | symbol | _add_Calculator_demangle_fixture_QEAAHHH_Z |
| 13 | SymbolStateChanged | symbol | _combine_overload_fixture_YAHHH_Z |
| 14 | SymbolStateChanged | symbol | _combine_overload_fixture_YAMMM_Z |
| 15 | SymbolStateChanged | symbol | _scale_Calculator_demangle_fixture_SAHH_Z |
| 16 | SymbolStateChanged | symbol | abort_path_one |
| 17 | SymbolStateChanged | symbol | abort_path_three |
| 18 | SymbolStateChanged | symbol | abort_path_two |
| 19 | SymbolStateChanged | symbol | callback_add |
| 20 | SymbolStateChanged | symbol | callback_mask |
| 21 | SymbolStateChanged | symbol | callback_rotate |
| 22 | SymbolStateChanged | symbol | engine_abort |
| 23 | SymbolStateChanged | symbol | engine_au |
| 24 | SymbolStateChanged | symbol | engine_banner |
| 25 | SymbolStateChanged | symbol | engine_callbacks |
| 26 | SymbolStateChanged | symbol | engine_config |
| 27 | SymbolStateChanged | symbol | engine_difficulty_levels |
| 28 | SymbolStateChanged | symbol | engine_format |
| 29 | SymbolStateChanged | symbol | engine_gif |
| 30 | SymbolStateChanged | symbol | engine_global_ticks |
| 31 | SymbolStateChanged | symbol | engine_midi |
| 32 | SymbolStateChanged | symbol | engine_non_ascii |
| 34 | SymbolStateChanged | symbol | engine_pointer_data |
| 35 | SymbolStateChanged | symbol | engine_selector |
| 36 | SymbolStateChanged | symbol | engine_short |
| 37 | SymbolStateChanged | symbol | engine_state |
| 38 | SymbolStateChanged | symbol | engine_table_sentinel |
| 39 | SymbolStateChanged | symbol | engine_tick |
| 40 | SymbolStateChanged | symbol | engine_unterminated |
| 41 | SymbolStateChanged | symbol | engine_wave |
| 42 | SymbolStateChanged | symbol | filler_engine_a |
| 43 | SymbolStateChanged | symbol | filler_engine_b |
| 44 | SymbolStateChanged | symbol | filler_engine_c |
| 45 | SymbolStateChanged | symbol | filler_engine_d |
| 46 | SymbolStateChanged | symbol | fixture_entry |
| 47 | SymbolStateChanged | symbol | invoke_callback |
| 48 | SymbolStateChanged | symbol | mutual_alpha |
| 49 | SymbolStateChanged | symbol | mutual_beta |
| 50 | SymbolStateChanged | symbol | overloaded_sum |
| 54 | SymbolStateChanged | symbol | shutdown_engine |
| 55 | SymbolStateChanged | symbol | snapshot_damage |
| 56 | SymbolStateChanged | symbol | snapshot_eight_argument_callee |
| 57 | SymbolStateChanged | symbol | snapshot_eight_argument_caller |
| 58 | SymbolStateChanged | symbol | sparse_mode |
| 59 | SymbolStateChanged | symbol | switch_mode |
| 60 | SymbolStateChanged | symbol | system_calls |
| 62 | SymbolStateChanged | symbol | update_entity_pointer |
| 63 | SymbolStateChanged | symbol | update_packet_control_flags |
| 64 | SymbolStateChanged | symbol | GetTickCount · KERNEL32_dll |
| 65 | SymbolStateChanged | symbol | ExitProcess · KERNEL32_dll |
| 66 | SymbolStateChanged | symbol | OutputDebugStringA · KERNEL32_dll |
| 67 | SymbolStateChanged | symbol | LoadStringW · USER32_dll |
| 68 | ListingChunkPublished | sleigh |  |
| 69 | FunctionStateChanged | sleigh | fixture_entry |
| 70 | FunctionStateChanged | sleigh | _add_Calculator_demangle_fixture_QEAAHHH_Z |
| 71 | FunctionStateChanged | sleigh | _combine_overload_fixture_YAHHH_Z |
| 72 | FunctionStateChanged | sleigh | _combine_overload_fixture_YAMMM_Z |
| 73 | FunctionStateChanged | sleigh | _scale_Calculator_demangle_fixture_SAHH_Z |
| 74 | FunctionStateChanged | sleigh | abort_path_one |
| 75 | FunctionStateChanged | sleigh | abort_path_three |
| 77 | FunctionStateChanged | sleigh | callback_add |
| 78 | FunctionStateChanged | sleigh | callback_mask |
| 79 | FunctionStateChanged | sleigh | callback_rotate |
| 81 | FunctionStateChanged | sleigh | engine_tick |
| 82 | FunctionStateChanged | sleigh | filler_engine_a |
| 83 | FunctionStateChanged | sleigh | filler_engine_b |
| 84 | FunctionStateChanged | sleigh | filler_engine_c |
| 85 | FunctionStateChanged | sleigh | filler_engine_d |
| 86 | FunctionStateChanged | sleigh | invoke_callback |
| 87 | FunctionStateChanged | sleigh | mutual_alpha |
| 88 | FunctionStateChanged | sleigh | mutual_beta |
| 89 | FunctionStateChanged | sleigh | overloaded_sum |
| 90 | FunctionStateChanged | sleigh | overloaded_sum_float |
| 91 | FunctionStateChanged | sleigh | recursive_score |
| 92 | FunctionStateChanged | sleigh | resource_lookup |
| 93 | FunctionStateChanged | sleigh | shutdown_engine |
| 95 | FunctionStateChanged | sleigh | snapshot_eight_argument_callee |
| 96 | FunctionStateChanged | sleigh | snapshot_eight_argument_caller |
| 97 | FunctionStateChanged | sleigh | sparse_mode |
| 98 | FunctionStateChanged | sleigh | switch_mode |
| 99 | FunctionStateChanged | sleigh | system_calls |
| 100 | FunctionStateChanged | sleigh | update_entity |
| 101 | FunctionStateChanged | sleigh | update_entity_pointer |
| 102 | FunctionStateChanged | sleigh | update_packet_control_flags |
| 103 | AnalysisRunStateChanged | runtime.analysis | started |
| 104 | AnalysisRunStateChanged | runtime.analysis | completed |
| 105 | AnalysisRunStateChanged | runtime.analysis | started |
| 106 | AnalysisRunStateChanged | runtime.analysis | completed |
| 107 | AnalysisRunStateChanged | runtime.analysis | started |
| 108 | AnalysisRunStateChanged | runtime.analysis | completed |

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
| ram | 5368713328 | 5368713344 | _add_Calculator_demangle_fixture_QEAAHHH_Z | decoded | sleigh |
| ram | 5368713360 | 5368713375 | _scale_Calculator_demangle_fixture_SAHH_Z | decoded | sleigh |
| ram | 5368713392 | 5368713397 | _combine_overload_fixture_YAHHH_Z | decoded | sleigh |
| ram | 5368713408 | 5368713424 | _combine_overload_fixture_YAMMM_Z | decoded | sleigh |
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

### Active Listing Chunk Candidates

- Candidate boundaries: 550
- Chunk-backed instructions are resolved from immutable listing objects; legacy per-instruction rows: 0

### Legacy SQLite Instructions

- Total rows: 0
- Rows shown: 0
- Sampling: all

| Space | Address | Length | Mnemonic | Assembly | Bytes | Mask | Flow | Fallthrough | Terminal | Target | P-code | Producer | Metadata |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| _none_ |

### SQLite Symbols

- Total rows: 56
- Rows shown: 56
- Sampling: all

| Space | Address | Name | Namespace | Priority |
| --- | --- | --- | --- | --- |
| ram | 5368713328 | _add_Calculator_demangle_fixture_QEAAHHH_Z |  | 0 |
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
| ram | 5368713392 | _combine_overload_fixture_YAHHH_Z |  | 0 |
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
| ram | 5368713408 | _combine_overload_fixture_YAMMM_Z |  | 0 |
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
| ram | 5368713360 | _scale_Calculator_demangle_fixture_SAHH_Z |  | 0 |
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
| ram | 5368717312 | GetTickCount | KERNEL32_dll | 0 |
| ram | 5368717320 | ExitProcess | KERNEL32_dll | 0 |
| ram | 5368717328 | OutputDebugStringA | KERNEL32_dll | 0 |
| ram | 5368717344 | LoadStringW | USER32_dll | 0 |

### SQLite Analysis Runs

- Total rows: 3
- Rows shown: 3
- Sampling: all

| Run | Status | Sequence |
| --- | --- | --- |
| analysis-7 | completed | 104 |
| analysis-9 | completed | 106 |
| analysis-11 | completed | 108 |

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
- Read revision: 108
- Signature: `C source: type.undefined8 filler_engine_c(void)`
- Raw instructions: 4
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

type.undefined8 filler_engine_c(void)

{
  engine_state = engine_state + 0x33;
  return (uint8)engine_state;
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
- Read revision: 108
- Signature: `C source: type.undefined8 callback_rotate(uint4 param_1)`
- Raw instructions: 3
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

type.undefined8 callback_rotate(uint4 param_1)

{
  return (uint8)(param_1 << 3 | param_1 >> 0x1d);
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
- Read revision: 108
- Signature: `C source: type.undefined8 callback_mask(uint4 param_1)`
- Raw instructions: 4
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

type.undefined8 callback_mask(uint4 param_1)

{
  return (uint8)((param_1 ^ 0xffa5a5a5) & 0xffffff);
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
- Read revision: 108
- Signature: `C source: type.undefined8 overloaded_sum(int4 param_1,int4 param_2)`
- Raw instructions: 3
- Control-flow chars: 48
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

type.undefined8 overloaded_sum(int4 param_1,int4 param_2)

{
  return (uint8)(uint4)(param_2 + 0x21 + param_1);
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
- Read revision: 108
- Signature: `C source: type.undefined8 mutual_alpha(int4 param_1)`
- Raw instructions: 11
- Control-flow chars: 169
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

type.undefined8 mutual_alpha(int4 param_1)

{
  int4 iVar1;

  if (param_1 < 1) {
    return 2;
  }
  iVar1 = mutual_beta(param_1 + -1);
  return (uint8)(iVar1 + 1);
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
- Read revision: 108
- Signature: `C source: type.undefined8 sparse_mode(int4 param_1)`
- Raw instructions: 13
- Control-flow chars: 449
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

type.undefined8 sparse_mode(int4 param_1)

{
  type.undefined8 tVar1;

  if (param_1 == -100) {
    return 1;
  }
  if (param_1 == 0x4d) {
    return 2;
  }
  tVar1 = 3;
  if (param_1 != 1000) {
    tVar1 = 0;
  }
  return tVar1;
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

- `tVar1:type.undefined8 @register:0x0:8 [source=native-high-symbol, isolated=false]`

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001300` update_entity_pointer

- Status: `complete`
- Read revision: 108
- Signature: `C source: type.undefined8 update_entity_pointer(int8 param_1,int4 param_2)`
- Raw instructions: 6
- Control-flow chars: 169
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

type.undefined8 update_entity_pointer(int8 param_1,int4 param_2)

{
  type.undefined8 tVar1;

  if (param_1 == 0) {
    return 0xffffffff;
  }
  tVar1 = update_entity(param_1,param_2 + 1);
  return tVar1;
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

- `tVar1:type.undefined8 @register:0x0:8 [source=native-high-symbol, isolated=false]`

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001320` snapshot_damage

- Status: `complete`
- Read revision: 108
- Signature: `C source: type.undefined8 snapshot_damage(int8 param_1,int4 param_2)`
- Raw instructions: 8
- Control-flow chars: 169
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

type.undefined8 snapshot_damage(int8 param_1,int4 param_2)

{
  uint4 uVar1;

  if (param_1 == 0) {
    return 0xffffffff;
  }
  uVar1 = *(int4 *)(param_1 + 0x18) - param_2;
  *(uint4 *)(param_1 + 0x18) = uVar1;
  return (uint8)uVar1;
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

- Total items: 1
- Items shown: 1

- `uVar1:uint4 @register:0x0:4 [source=native-high-symbol, isolated=false]`

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_

### `0x140001340` engine_abort

- Status: `complete`
- Read revision: 108
- Signature: `C source: type.undefined8 engine_abort(void)`
- Raw instructions: 5
- Control-flow chars: 141
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

type.undefined8 engine_abort(void)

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
- Read revision: 108
- Signature: `C source: type.undefined8 abort_path_one(void)`
- Raw instructions: 19
- Control-flow chars: 169
- Switches: 0
- Evidence: 0
- Cache identity: ``

```c

type.undefined8 abort_path_one(void)

{
  type.undefined8 tVar1;
  code *pcVar2;

  if (engine_selector == -1) {
    engine_abort();
    pcVar2 = (code *)swi(3);
    tVar1 = (*::re::unverified_call_target(reinterpret_cast<type.undefined8 (*)(void)>(pcVar2)))();
    return tVar1;
  }
  engine_state = engine_state + 1;
  return (uint8)engine_state;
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

- Total items: 2
- Items shown: 2

- `tVar1:type.undefined8 @register:0x0:8 [source=native-high-symbol, isolated=false]`
- `pcVar2: @unique:0x97f00:8 [source=native-high-symbol, isolated=false]`

#### Diagnostics

- Total items: 0
- Items shown: 0

- _none_
