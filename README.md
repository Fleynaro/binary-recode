# Binary ReCode C++23 Project

Binary ReCode is the autonomous C++23 implementation. Feature code is owned by `services`; there is no parallel `features` build graph.

## Navigation

- [`CMakeLists.txt`](CMakeLists.txt) defines core, runtime, services, bindings, application, and tests.
- [`core/README.md`](core/README.md) documents canonical domain values, contracts, and events.
- [`runtime/README.md`](runtime/README.md) documents workers, persistence, projections, scheduling, and lifecycle.
- [`services/README.md`](services/README.md) documents migrated feature services and their tests.
- [`bindings/cpp/README.md`](bindings/cpp/README.md) documents the native C++ facade. Python, JavaScript, and Go bindings are out of scope.
- [`services/debugger/win_dbg_eng/README.md`](services/debugger/win_dbg_eng/README.md) documents the generic debugger contract adapter and dedicated DbgEng engine thread.
- [`tests/README.md`](tests/README.md) documents root integration and replay tests.

## Build

Requirements are MSVC with C++23, CMake 3.28+, Ninja, vcpkg, and the packages in [`vcpkg.json`](vcpkg.json): GTest, pugixml, SQLite3, zlib, `opentelemetry-cpp[otlp-http]`, and Windows-only MinHook for the independent patch SDK.

When configuring through VS Code CMake Tools, select a Visual Studio MSVC x64
kit rather than an LLVM/Clang kit, then use **CMake: Delete Cache and
Reconfigure**. The project imports the MSVC `std.ixx` module and cannot use a
GNU-style Clang compiler. The repository wrapper selects the required MSVC
environment automatically.

```powershell
.\build.bat all --test
.\build.bat all --test --include-stress-tests
.\build.bat core --test
.\build.bat patch --test
.\build.bat runtime --test
.\build.bat services --test
.\build.bat project --test
.\build.bat integration --test
.\build.bat replay --test
.\build.bat decompiler
.\build.bat hello --test --profile
.\build.bat all --test --profile
.\build_rpc.bat --test
.\build.bat trace_recorder --test
.\build.bat ttd_replay --test
.\build.bat ttd_all --test
```

Every mode, including `all`, `rpc`, `decompiler`, and module-local wrappers, uses the shared build configuration. It defaults to `RelWithDebInfo` for optimized code with debug information; select `--config=Release` for maximum optimization or `--config=Debug` for unoptimized debugging. For example, use `build.bat rpc --config=Release`. Tests are disabled by default. Add `--test` to run the selected registered tests; compile-only builds need no extra option. `rpc_tests` is a focused RPC-only mode that omits the backend executable build dependency, useful when the backend is already running; process-launch tests still require a usable backend binary. The focused service modes preserve the existing names (`sleigh`, `pe`, `function_id`, `decompiler`, `bsim`, `hello`, and `analyzer`). Use `--clean` only when the build graph changes. Inspect registered tests with `ctest --test-dir build -N`.

High-cardinality and resource-intensive GoogleTests are filtered from registered CTest runs by default, including direct `ctest` runs after configuration. Use `build.bat all --test --include-stress-tests` to include them in the full backend run. The flag can also accompany `global_dfg` or `class_recovery` test modes for their focused stress tiers. The opt-in set covers the large Class Recovery relay, callsite fan-in, target-set, recursion, and 200,000-function inventory cases; million-node and large-recursion Global DFG cases; 40,000-type/200,000-function runtime indexing; the 44,168-global runtime RPC cache workload; one-million-row trace analysis; the 50,000-type closure limit; and the GZF archive diagnostic. Smaller Class Recovery correctness cases and its routine 10,000-function inventory sample remain in the default run even when their GoogleTest suite is named `Stress` or `Scale`. The wrapper reconfigures the cached `RECODE_ENABLE_STRESS_TESTS` option whenever the flag changes. Tests explicitly named `DISABLED_...` remain disabled by GoogleTest and are not enabled by this flag.

The `patch` mode builds and tests the independent Windows Patch SDK, including a real MinHook/trampoline/unhook cycle. It is built as a sibling target and is not linked into `recode-backend`. Use `format.bat patch` and `tidy.bat patch --check` for its source workflow. Runtime injection and the generated patch-DLL CMake project are covered by the focused `rpc` integration suite.

`ttd_all` is the explicit end-to-end Windows TTD workflow: it provisions local dependencies when needed, records a temporary multi-thread `.run`, and runs the full test suite through the recorder and Replay API. Plain `all` does not launch `ttd.exe` or record a process.

Intel VTune profiling is optional and disabled by default. Install Intel VTune Profiler and add the directory containing `vtune.exe` to `PATH`, or use the default oneAPI installation location checked by CMake. Add `--test --profile` to a test mode to run its selected CTest suite under Hotspots and save a function-level CSV plus the raw VTune result under `build/vtune/`. In a mode that runs GoogleTest executables, add `--test --gtest_filter=PATTERN` to run selected cases, either alone or with `--profile`; for example, `build.bat decompiler --test --gtest_filter=DecompilerDatatests.PortedForloop1 --profile`. The filter supports GoogleTest wildcards and positive/negative patterns, requires tests to be enabled, and is rejected in modes without GoogleTest executables. With this option, CTest selects only GoogleTest entries from the chosen mode but still starts each selected GoogleTest executable; a binary with no matching case runs zero cases. For an explicitly disabled Class Recovery stress case, add `--run-disabled` with an explicit filter; this invokes the test executable directly with GoogleTest's disabled-test flag and fails if no test matches. The DbgEng test executable is profiled, while VTune leaves the debuggee it launches under DbgEng's control. Focused suites run quickly but may produce few sampling points; use `all --test --profile` for a broader profile. The CMake option is `RECODE_ENABLE_VTUNE_PROFILING` and exposes the `recode_profile_tests` target.

The executable pipeline loads a PE through [`services/pe_loader`](services/pe_loader/README.md), decodes it through [`services/sleigh`](services/sleigh/README.md), schedules analyzer services through [`runtime/analysis`](runtime/analysis/README.md), and exposes decompilation through the native facade.

The decompiler source list is explicit in [`services/decompiler/CMakeLists.txt`](services/decompiler/CMakeLists.txt), including `src/fspec.cppm`; its tests live in [`services/decompiler/tests`](services/decompiler/tests).

Run `format.bat` and `tidy.bat` from this directory to format and validate the migrated C++ modules. MSVC module consumers are reported as skipped by tidy because clang-tidy cannot consume `.ifc` files directly.

## Observability

### Start and log in

1. Run `observability.bat` from the repository root. It starts the pinned Grafana, Loki, Tempo, and OpenTelemetry Collector containers and provisions the MCP Viewer account.
2. Open `http://127.0.0.1:3001` and log in with username `admin`. The password is the value of `GRAFANA_ADMIN_PASSWORD` in the repository-root `.env` file. The launcher creates this file with a random local password if it does not exist; open `.env` in the repository root to read it. The password is not printed in the terminal and `.env` is Git-ignored.
3. If `.env` already existed, the launcher preserves it. Ensure it contains a non-empty `GRAFANA_ADMIN_PASSWORD` entry. Changing that value after Grafana has initialized its persistent volume does not reset the existing Grafana password.

The Grafana UI port is `GRAFANA_PORT` in `.env` (defaults to `3001`). Datasources and the **ReCode Observability** dashboard are provisioned automatically. `GRAFANA_SERVICE_ACCOUNT_TOKEN` is a separate read-only Viewer token generated for MCP in the ignored `observability/.secrets/grafana-mcp-token`; it is not the Grafana UI password and should not be shared or committed.

The Grafana MCP server is registered for Kilo in [`.kilo/kilo.jsonc`](.kilo/kilo.jsonc). Install `uv`/`uvx` and restart Kilo to load it; the launcher passes the Viewer token only to the MCP process.

### Find a user operation

Filter Loki for its logical ID with `{service_name="recode-backend"} | recode_operation_id = "op_<uuid>"`. Open the matching Tempo trace by trace ID, or query it with `{ resource.service.name = "recode-backend" } | span.recode.operation_id = "op_<uuid>"`. The dashboard has an Operation ID field and views for both logs and traces. Validate the read-only MCP connection with `node observability\verify_grafana_mcp.mjs <operation_id> <trace_id> --verify-pipeline-spans`.

Stop the stack while preserving stored data with `docker compose --env-file .env -f observability\compose.yaml down`. Adding `-v` deletes the local Grafana/Loki/Tempo volumes and all saved telemetry.
