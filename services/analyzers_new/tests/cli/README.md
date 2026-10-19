# Independent Analyzer CLI

The optional CLI has two isolated purposes: [main.cpp](main.cpp) retains dependency-contract and `Msg` telemetry probes, while [analyzer_cli.cpp](analyzer_cli.cpp) imports a PE directly through `ReCode::PeLoaderService`, constructs `InMemoryProgram` with the existing `ReCode::Sleigh` decoder, registers only the ten translated analyzer profile keys, drains `AutoAnalysisManager`, and exports native Program state. Neither runner invokes the legacy `services/analyzers` algorithms or reads entities from the Java oracle. [CMakeLists.txt](CMakeLists.txt) links the existing PE, Sleigh, worker-pool, telemetry, JSON, and OpenSSL targets; it adds no vendored dependencies.

From the repository root, build the opt-in target and run the retained helper contracts:

```powershell
build.bat analyzers_new
build/analyzers_new_cli.exe --contracts-json build/analyzers_new/native-contracts.json
build/analyzers_new_cli.exe --msg-telemetry-contract
```

Run a real analysis with explicit paths, optionally applying one of the existing profile JSON files:

```powershell
build/analyzers_new_cli.exe --input path/to/sample.exe --sla path/to/x86.sla --output build/analyzers_new/native --config services/analyzers_new/tests/cli/minimal.json
```

Alternatively, put `input`, `sla`, and `output` in a configuration JSON and pass only `--config path/to/run.json`. `--input`, `--sla`, and `--output` arguments override matching JSON paths. Output must be a fresh directory. `--max-tasks N` (or `maximum_tasks` in JSON) bounds scheduler tasks; zero drains the queue. `--constant-threads N` (or `constant_threads`) sets the x86 propagation worker option, defaulting to two.

Existing profile selection keys are retained. Since this independent implementation currently registers only the ten translated analyzers, any enabled legacy-only analyzer keys, unsupported option fields, and oracle/repeat/trace profile fields are listed in `progress.json` and `manifest.json`; a run with omissions is labeled `completed_with_omissions`, not full-profile parity. The `minimal` profile selects entry disassembly, function-start search, reference, and subroutine-reference analysis. The `default` and `all` profiles enable all ten supported keys; non-x86 programs report the x86 analyzer as not applicable.

Each successful run writes atomic `progress.json` and `manifest.json` reports plus `initial/` and `final/` JSONL inventories. Native memory, functions, instructions, references, defined data, and symbols are streamed to files with actual record counts and SHA-256 digests. The manifest explicitly lists entity categories and per-category fields that the available model cannot export, including context, bookmarks, relocations, external-function iteration, symbol entry flags, instruction parsed length, and reference association details. Symbol namespace paths are composed from actual parent-namespace identities. Errors, invocation count, remaining queue size, and disposed pending-work state are retained rather than inferred from entity counts. These inventories are direct native runtime observations, not a claim of complete Ghidra entity equivalence.

The dependency probe emits an `analyzer.contract_probe` span and correlated completion/error logs. The real-run path emits one `analyzers_new.cli_run` span around PE loading, analysis and native export, with bounded analyzer counts and truthful success/failure lifecycle logs. The separate telemetry mode captures a mandatory ERROR record in memory and verifies stable attribution/category plus exception-payload redaction. `build.bat analyzers_new --test` runs the registered contract checks; real PE analysis is an explicit CLI smoke operation, not an analyzer-specific unit test. See [parent validation](../README.md), [port evidence](../../GHIDRA_PORT.md), [source inventory tool](../../tools/README.md), and [acceptance plan](../../PLAN.md).

[verify_native_run.py](verify_native_run.py) is the `analyzers_new_native_pipeline` CLI integration CTest. It imports the actual PE fixture through this executable, requires all ten analyzer callback names in the real dispatch counters, and rejects errors, omitted analyzers, capped/remaining work, or empty function/instruction/reference/data outputs. It retains artifacts under the build tree and uses `GHIDRA_INSTALL_DIR` for the existing compiled SLA. Export omissions remain visible; the test does not assert equivalence with Java or replace the requested oracle comparison.

## Transferred runner configuration

The configuration artifacts from the earlier benchmark CLI are retained here: [schema](analyzer_config.schema.json), [all](all.json), [default](default.json), [minimal](minimal.json), [GTA V default unbounded](gta5_default_unbounded.json), [GTA V minimal smoke](gta5_minimal_smoke.json), and the [analyzer-specific differential profiles](.). The runner consumes the existing `profile`, `analyzers`, and `options` shapes, applying only translated options and reporting ignored fields. It does not compile or call the old `analyzer_context` / `analyzer_manager` runner modules.

## Instrumented Java entity oracle

[oracle_entities.py](oracle_entities.py) runs the exact ten displayed names, using `x86 Constant Reference Analyzer` for the requested x86 constant-propagation feature. It preserves the original early-thunk default and both Call-Fixup registrations. Invoke it only through the repository wrapper, with `GHIDRA_INSTALL_DIR` pointing to the independently staged and verified instrumented Ghidra 12.3 installation:

```powershell
scripts/run_ghidra_python.bat services/analyzers_new/tests/cli/oracle_entities.py --input path/to/sample.exe --output build/analyzers_new/fresh-oracle --heap-mib 12288
```

Use a fresh output directory for each run. The default maximum Java heap is retained when `--heap-mib` is omitted; the measured launcher default here was 8,172 MiB, which failed on the GTA V analysis. `--constant-threads N` changes the Java worker count; its default is two and the effective value is recorded. Options, input hash, language/compiler identity, JVM heap, phase timings, category counts and full-file hashes are written to `progress.json`. The existing Java helper supplies `ghidra-trace.jsonl` and OTLP logs/spans. On fatal Java heap exhaustion, the process retains failure artifacts and its temporary project and exits promptly instead of letting a failed DB checkpoint mask the root error.

Each completed oracle run exports initial/final JSONL for functions (including external functions), exact discontiguous bodies and attributes, all instructions/bytes/flow overrides, references/operand/type/source/primary/association identity, defined data and full string values, static/dynamic symbols, explicit context ranges, bookmarks, relocation evidence and memory-block flags/byte hashes. These selected fields do not serialize every Ghidra datatype definition, property map or transient scheduler state; their complete transfer remains an acceptance dependency. A failed analysis has no valid final inventory and cannot serve as a completed oracle.

## Entity comparison

The current native export includes real stored bookmarks and uses source-model queries for symbol external-entry and reference-associated path fields. Context ranges, relocation payloads, external function iteration, signature/ABI and other declared fields still require source-backed model support. Full-category comparison remains strict and must not be weakened to match a projection of either engine.

[compare_entities.py](compare_entities.py) compares entire exported JSON records as multisets. It retains duplicate counts, checks payload equality on hash collisions, ignores file/JSON-object-key ordering, preserves array order and reports complete missing/unexpected totals. Its bounded sample list is explanatory only; all records contribute to the verdict. Scratch SQLite is comparison storage, not a native analyzer database.

```powershell
python services/analyzers_new/tests/cli/compare_entities.py --expected build/analyzers_new/oracle/final --actual build/analyzers_new/native/final --report build/analyzers_new/entity-comparison.json
```

A control run over the completed integration oracle matched every exported record. A separate control changed one function-body endpoint by one byte and was rejected with one missing and one unexpected function record despite identical function counts. This validates the comparator, not native analyzer parity. Equal exported records alone do not prove equal effective options, complete category coverage, semantic event ordering or whole-Program equivalence; check manifests and [the acceptance plan](../../PLAN.md).
