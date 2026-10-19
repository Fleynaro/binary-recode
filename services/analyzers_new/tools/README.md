# Source Inventory Tools

[SourceInventory.java](SourceInventory.java) uses the JDK's real javac syntax tree parser to inventory constructors, overloaded methods, nested actions and anonymous callbacks without compiling Ghidra. This tool is used during the [parent port plan](../PLAN.md); it is not an analyzer dependency or a substitute for translating source.

From the repository root, with a JDK and `GHIDRA_SOURCE_DIR` available:

```powershell
java services/analyzers_new/tools/SourceInventory.java $env:GHIDRA_SOURCE_DIR services/analyzers_new/SOURCES.txt build/analyzers_new/source-inventory.json
```

The output records the source Git revision, LF-normalized file and complete-method SHA-256, method signatures and source lines, owners, imports and packages. It contains portable source-relative identities and excludes machine paths. Unknown Ghidra types do not prevent syntax parsing; invalid Java or missing source fails the command. This is an inventory of the listed sources, not proof of transitive dependency closure or C++ behavioral equivalence. The [source list](../SOURCES.txt) must grow whenever another dependency is discovered.

Build integration is unnecessary: JDK source-file launching runs the development utility directly. No packages, source checkout modifications, analyzer tests or shared Ghidra build output are required. Generated artifacts belong under `build/`; reviewed source locks live in the parent module.

[ContractProbe.java](ContractProbe.java) calls actual original Java classes. [verify_contracts.py](verify_contracts.py) compiles the seven locked helper sources and compares complete typed JSON against the native CLI. Only SourceType/RefType imports used solely by JavaDoc are removed in generated build-tree copies; method bodies are unchanged. The probe covers priority identity/overflow, signed-priority FIFO/LIFO/null queue behavior, source precedence, all 33 reference-type predicate/identity combinations and all six analyzer event categories. Each subprocess has a 120-second synchronous timeout and retains a command log and measured duration.

```powershell
python services/analyzers_new/tools/verify_contracts.py --native build/analyzers_new_cli.exe --output build/analyzers_new/contracts
```

The [CLI directory](../tests/cli/README.md) also owns the instrumented PyGhidra exporter and full-entity comparator; these are development/oracle tools, not native analyzer implementations.
