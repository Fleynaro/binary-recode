# Stack Behavioral Fixture

> Generated from actual Ghidra stack-variable and reference snapshots around the target analyzer.

## Input

- **Executable:** `test_stack_parser.exe`
- **Executable bytes:** `1536`

## Analysis Configuration

| Enabled boolean option |
| --- |
| `Call-Fixup Installer` |
| `Stack` |
| `Stack.Create Local Variables` |
| `Subroutine References` |

## Before target analysis
### Stack artifacts visible before target analysis

#### Functions

| Entry | Name | Provenance |
| --- | --- | --- |
| _(none)_ | | |

#### Stack variables

| Function entry | Function | Name | Storage | Data type | Provenance |
| --- | --- | --- | --- | --- | --- |
| _(none)_ | | | | | |

#### Stack references

| Function entry | Function | Source | Target | Provenance |
| --- | --- | --- | --- | --- |
| _(none)_ | | | | |

## After target analysis
### Stack artifacts visible after target analysis

#### Functions

| Entry | Name | Provenance |
| --- | --- | --- |
| `0x0000000140001010` | `FUN_140001010` | Post-target stack state |

#### Stack variables

| Function entry | Function | Name | Storage | Data type | Provenance |
| --- | --- | --- | --- | --- | --- |
| _(none)_ | | | | | |

#### Stack references

| Function entry | Function | Source | Target | Provenance |
| --- | --- | --- | --- | --- |
| _(none)_ | | | | |

## Delta

The target boundary is `project.analyze(program)`. Existing functions, variables, and references are retained as before-state artifacts; only these exact keyed changes are attributed to Stack.

### Function delta

| Change | Entry | Name |
| --- | --- | --- |
| Added | `0x0000000140001010` | `FUN_140001010` |
### Stack variable delta

| Change | Function entry | Function | Name | Storage | Data type |
| --- | --- | --- | --- | --- | --- |
| _(none)_ |  |  |  |  |  |
### Stack reference delta

| Change | Function entry | Function | Source | Target |
| --- | --- | --- | --- | --- |
| _(none)_ |  |  |  |  |

### Delta conclusion

- **Exact stack delta rows:** `1`.
- Stack references and variables are reported from Ghidra's listing and function model; source-level local names are not assumed.
