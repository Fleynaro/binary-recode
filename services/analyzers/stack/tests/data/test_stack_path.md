# Stack Behavioral Fixture

> Generated from actual Ghidra stack-variable and reference snapshots around the target analyzer.

## Input

- **Executable:** `test_stack_path.exe`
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
| `0x0000000140001020` | `FUN_140001020` | Post-target stack state |
| `0x0000000140001050` | `FUN_140001050` | Post-target stack state |
| `0x0000000140001080` | `FUN_140001080` | Post-target stack state |

#### Stack variables

| Function entry | Function | Name | Storage | Data type | Provenance |
| --- | --- | --- | --- | --- | --- |
| `0x0000000140001020` | `FUN_140001020` | `local_18` | `Stack[-0x18]:1` | `undefined` | Post-target stack state |
| `0x0000000140001020` | `FUN_140001020` | `local_1c` | `Stack[-0x1c]:4` | `undefined4` | Post-target stack state |
| `0x0000000140001050` | `FUN_140001050` | `local_1c` | `Stack[-0x1c]:4` | `undefined4` | Post-target stack state |
| `0x0000000140001050` | `FUN_140001050` | `local_20` | `Stack[-0x20]:4` | `undefined4` | Post-target stack state |
| `0x0000000140001080` | `FUN_140001080` | `local_18` | `Stack[-0x18]:4` | `undefined4` | Post-target stack state |

#### Stack references

| Function entry | Function | Source | Target | Provenance |
| --- | --- | --- | --- | --- |
| `0x0000000140001020` | `FUN_140001020` | `0x0000000140001025` | `Stack[-0x18]` | Post-target stack state |
| `0x0000000140001020` | `FUN_140001020` | `0x0000000140001036` | `Stack[-0x1c]` | Post-target stack state |
| `0x0000000140001020` | `FUN_140001020` | `0x0000000140001039` | `Stack[-0x1c]` | Post-target stack state |
| `0x0000000140001050` | `FUN_140001050` | `0x0000000140001054` | `Stack[-0x20]` | Post-target stack state |
| `0x0000000140001050` | `FUN_140001050` | `0x000000014000105E` | `Stack[-0x20]` | Post-target stack state |
| `0x0000000140001050` | `FUN_140001050` | `0x0000000140001060` | `Stack[-0x1c]` | Post-target stack state |
| `0x0000000140001080` | `FUN_140001080` | `0x0000000140001084` | `Stack[-0x18]` | Post-target stack state |
| `0x0000000140001080` | `FUN_140001080` | `0x0000000140001088` | `Stack[-0x1a]` | Post-target stack state |

## Delta

The target boundary is `project.analyze(program)`. Existing functions, variables, and references are retained as before-state artifacts; only these exact keyed changes are attributed to Stack.

### Function delta

| Change | Entry | Name |
| --- | --- | --- |
| Added | `0x0000000140001020` | `FUN_140001020` |
| Added | `0x0000000140001050` | `FUN_140001050` |
| Added | `0x0000000140001080` | `FUN_140001080` |
### Stack variable delta

| Change | Function entry | Function | Name | Storage | Data type |
| --- | --- | --- | --- | --- | --- |
| Added | `0x0000000140001020` | `FUN_140001020` | `local_1c` | `Stack[-0x1c]:4` | `undefined4` |
| Added | `0x0000000140001050` | `FUN_140001050` | `local_20` | `Stack[-0x20]:4` | `undefined4` |
| Added | `0x0000000140001080` | `FUN_140001080` | `local_18` | `Stack[-0x18]:4` | `undefined4` |
### Stack reference delta

| Change | Function entry | Function | Source | Target |
| --- | --- | --- | --- | --- |
| Added | `0x0000000140001020` | `FUN_140001020` | `0x0000000140001025` | `Stack[-0x18]` |
| Added | `0x0000000140001020` | `FUN_140001020` | `0x0000000140001036` | `Stack[-0x1c]` |
| Added | `0x0000000140001020` | `FUN_140001020` | `0x0000000140001039` | `Stack[-0x1c]` |
| Added | `0x0000000140001050` | `FUN_140001050` | `0x0000000140001054` | `Stack[-0x20]` |
| Added | `0x0000000140001050` | `FUN_140001050` | `0x000000014000105E` | `Stack[-0x20]` |
| Added | `0x0000000140001050` | `FUN_140001050` | `0x0000000140001060` | `Stack[-0x1c]` |
| Added | `0x0000000140001080` | `FUN_140001080` | `0x0000000140001084` | `Stack[-0x18]` |
| Added | `0x0000000140001080` | `FUN_140001080` | `0x0000000140001088` | `Stack[-0x1a]` |

### Delta conclusion

- **Exact stack delta rows:** `14`.
- Stack references and variables are reported from Ghidra's listing and function model; source-level local names are not assumed.
