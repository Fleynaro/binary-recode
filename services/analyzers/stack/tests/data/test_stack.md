# Stack Behavioral Fixture

> Generated from actual Ghidra stack-variable and reference snapshots around the target analyzer.

## Input

- **Executable:** `test_stack.exe`
- **Executable bytes:** `2560`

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
| `0x0000000140001058` | `entry` | Disassembly/fixture prerequisite |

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
| `0x0000000140001000` | `FUN_140001000` | Post-target stack state |
| `0x0000000140001058` | `entry` | Post-target stack state |
| `0x0000000140001090` | `FUN_140001090` | Post-target stack state |
| `0x00000001400010BE` | `FUN_1400010be` | Post-target stack state |
| `0x00000001400010E0` | `FUN_1400010e0` | Post-target stack state |
| `0x00000001400010F5` | `FUN_1400010f5` | Post-target stack state |
| `0x0000000140001105` | `FUN_140001105` | Post-target stack state |
| `0x000000014000111A` | `FUN_14000111a` | Post-target stack state |
| `0x0000000140001147` | `FUN_140001147` | Post-target stack state |
| `0x000000014000116C` | `__chkstk` | Post-target stack state |
| `0x000000014000116D` | `FUN_14000116d` | Post-target stack state |

#### Stack variables

| Function entry | Function | Name | Storage | Data type | Provenance |
| --- | --- | --- | --- | --- | --- |
| `0x0000000140001000` | `FUN_140001000` | `local_res10` | `Stack[0x10]:4` | `undefined4` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `local_res18` | `Stack[0x18]:4` | `undefined4` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `local_res20` | `Stack[0x20]:8` | `undefined8` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `local_res8` | `Stack[0x8]:1` | `undefined1` | Post-target stack state |
| `0x0000000140001090` | `FUN_140001090` | `local_10` | `Stack[-0x10]:4` | `undefined4` | Post-target stack state |
| `0x0000000140001090` | `FUN_140001090` | `local_18` | `Stack[-0x18]:4` | `undefined4` | Post-target stack state |
| `0x00000001400010BE` | `FUN_1400010be` | `local_18` | `Stack[-0x18]:1` | `undefined` | Post-target stack state |
| `0x00000001400010BE` | `FUN_1400010be` | `local_20` | `Stack[-0x20]:4` | `undefined4` | Post-target stack state |
| `0x00000001400010BE` | `FUN_1400010be` | `local_9` | `Stack[-0x9]:4` | `undefined4` | Post-target stack state |
| `0x00000001400010F5` | `FUN_1400010f5` | `local_f8` | `Stack[-0xf8]:4` | `undefined4` | Post-target stack state |
| `0x0000000140001105` | `FUN_140001105` | `local_f8` | `Stack[-0xf8]:4` | `undefined4` | Post-target stack state |
| `0x000000014000111A` | `FUN_14000111a` | `local_1427` | `Stack[-0x1427]:1` | `undefined1` | Post-target stack state |
| `0x000000014000111A` | `FUN_14000111a` | `local_res18` | `Stack[0x18]:8` | `undefined8` | Post-target stack state |
| `0x000000014000111A` | `FUN_14000111a` | `local_res8` | `Stack[0x8]:8` | `undefined8` | Post-target stack state |
| `0x0000000140001147` | `FUN_140001147` | `local_140f` | `Stack[-0x140f]:1` | `undefined1` | Post-target stack state |
| `0x0000000140001147` | `FUN_140001147` | `local_1410` | `Stack[-0x1410]:1` | `undefined` | Post-target stack state |
| `0x000000014000116D` | `FUN_14000116d` | `local_28` | `Stack[-0x28]:4` | `undefined4` | Post-target stack state |
| `0x000000014000116D` | `FUN_14000116d` | `local_38` | `Stack[-0x38]:1` | `undefined` | Post-target stack state |

#### Stack references

| Function entry | Function | Source | Target | Provenance |
| --- | --- | --- | --- | --- |
| `0x0000000140001000` | `FUN_140001000` | `0x0000000140001003` | `Stack[0x10]` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `0x0000000140001007` | `Stack[0x10]` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `0x000000014000100E` | `Stack[0x18]` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `0x0000000140001012` | `Stack[0x8]` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `0x0000000140001016` | `Stack[0x10]` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `0x000000014000101E` | `Stack[0x20]` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `0x0000000140001029` | `Stack[0x18]` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `0x0000000140001035` | `Stack[0x20]` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `0x000000014000103A` | `Stack[0x8]` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `0x000000014000103F` | `Stack[0x18]` | Post-target stack state |
| `0x0000000140001000` | `FUN_140001000` | `0x0000000140001049` | `Stack[0x10]` | Post-target stack state |
| `0x0000000140001090` | `FUN_140001090` | `0x0000000140001097` | `Stack[-0x18]` | Post-target stack state |
| `0x0000000140001090` | `FUN_140001090` | `0x000000014000109B` | `Stack[-0x18]` | Post-target stack state |
| `0x0000000140001090` | `FUN_140001090` | `0x00000001400010A9` | `Stack[-0x10]` | Post-target stack state |
| `0x0000000140001090` | `FUN_140001090` | `0x00000001400010B2` | `Stack[-0x10]` | Post-target stack state |
| `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010C2` | `Stack[-0x8]` | Post-target stack state |
| `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010C6` | `Stack[-0x9]` | Post-target stack state |
| `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010CA` | `Stack[-0x9]` | Post-target stack state |
| `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010CE` | `Stack[-0x18]` | Post-target stack state |
| `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010D3` | `Stack[-0x20]` | Post-target stack state |
| `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010D8` | `Stack[-0x20]` | Post-target stack state |
| `0x00000001400010E0` | `FUN_1400010e0` | `0x00000001400010E0` | `Stack[0x28]` | Post-target stack state |
| `0x00000001400010F5` | `FUN_1400010f5` | `0x00000001400010FD` | `Stack[-0xf8]` | Post-target stack state |
| `0x0000000140001105` | `FUN_140001105` | `0x0000000140001112` | `Stack[-0xf8]` | Post-target stack state |
| `0x000000014000111A` | `FUN_14000111a` | `0x000000014000111A` | `Stack[0x8]` | Post-target stack state |
| `0x000000014000111A` | `FUN_14000111a` | `0x000000014000111F` | `Stack[0x18]` | Post-target stack state |
| `0x000000014000111A` | `FUN_14000111a` | `0x0000000140001135` | `Stack[-0x1427]` | Post-target stack state |
| `0x0000000140001147` | `FUN_140001147` | `0x0000000140001154` | `Stack[-0x1410]` | Post-target stack state |
| `0x0000000140001147` | `FUN_140001147` | `0x0000000140001160` | `Stack[-0x140f]` | Post-target stack state |
| `0x000000014000116D` | `FUN_14000116d` | `0x000000014000117A` | `Stack[-0x38]` | Post-target stack state |
| `0x000000014000116D` | `FUN_14000116d` | `0x000000014000119C` | `Stack[-0x28]` | Post-target stack state |
| `0x000000014000116D` | `FUN_14000116d` | `0x00000001400011A1` | `Stack[-0x28]` | Post-target stack state |

## Delta

The target boundary is `project.analyze(program)`. Existing functions, variables, and references are retained as before-state artifacts; only these exact keyed changes are attributed to Stack.

### Function delta

| Change | Entry | Name |
| --- | --- | --- |
| Added | `0x0000000140001000` | `FUN_140001000` |
| Added | `0x0000000140001090` | `FUN_140001090` |
| Added | `0x00000001400010BE` | `FUN_1400010be` |
| Added | `0x00000001400010E0` | `FUN_1400010e0` |
| Added | `0x00000001400010F5` | `FUN_1400010f5` |
| Added | `0x0000000140001105` | `FUN_140001105` |
| Added | `0x000000014000111A` | `FUN_14000111a` |
| Added | `0x0000000140001147` | `FUN_140001147` |
| Added | `0x000000014000116C` | `__chkstk` |
| Added | `0x000000014000116D` | `FUN_14000116d` |
### Stack variable delta

| Change | Function entry | Function | Name | Storage | Data type |
| --- | --- | --- | --- | --- | --- |
| Added | `0x0000000140001000` | `FUN_140001000` | `local_res8` | `Stack[0x8]:1` | `undefined1` |
| Added | `0x0000000140001090` | `FUN_140001090` | `local_18` | `Stack[-0x18]:4` | `undefined4` |
| Added | `0x00000001400010BE` | `FUN_1400010be` | `local_9` | `Stack[-0x9]:4` | `undefined4` |
| Added | `0x00000001400010F5` | `FUN_1400010f5` | `local_f8` | `Stack[-0xf8]:4` | `undefined4` |
| Added | `0x0000000140001105` | `FUN_140001105` | `local_f8` | `Stack[-0xf8]:4` | `undefined4` |
| Added | `0x000000014000111A` | `FUN_14000111a` | `local_res8` | `Stack[0x8]:8` | `undefined8` |
| Added | `0x0000000140001147` | `FUN_140001147` | `local_1410` | `Stack[-0x1410]:1` | `undefined` |
| Added | `0x000000014000116D` | `FUN_14000116d` | `local_38` | `Stack[-0x38]:1` | `undefined` |
### Stack reference delta

| Change | Function entry | Function | Source | Target |
| --- | --- | --- | --- | --- |
| Added | `0x0000000140001000` | `FUN_140001000` | `0x0000000140001003` | `Stack[0x10]` |
| Added | `0x0000000140001000` | `FUN_140001000` | `0x0000000140001007` | `Stack[0x10]` |
| Added | `0x0000000140001000` | `FUN_140001000` | `0x000000014000100E` | `Stack[0x18]` |
| Added | `0x0000000140001000` | `FUN_140001000` | `0x0000000140001012` | `Stack[0x8]` |
| Added | `0x0000000140001000` | `FUN_140001000` | `0x0000000140001016` | `Stack[0x10]` |
| Added | `0x0000000140001000` | `FUN_140001000` | `0x000000014000101E` | `Stack[0x20]` |
| Added | `0x0000000140001000` | `FUN_140001000` | `0x0000000140001029` | `Stack[0x18]` |
| Added | `0x0000000140001000` | `FUN_140001000` | `0x0000000140001035` | `Stack[0x20]` |
| Added | `0x0000000140001000` | `FUN_140001000` | `0x000000014000103A` | `Stack[0x8]` |
| Added | `0x0000000140001000` | `FUN_140001000` | `0x000000014000103F` | `Stack[0x18]` |
| Added | `0x0000000140001000` | `FUN_140001000` | `0x0000000140001049` | `Stack[0x10]` |
| Added | `0x0000000140001090` | `FUN_140001090` | `0x0000000140001097` | `Stack[-0x18]` |
| Added | `0x0000000140001090` | `FUN_140001090` | `0x000000014000109B` | `Stack[-0x18]` |
| Added | `0x0000000140001090` | `FUN_140001090` | `0x00000001400010A9` | `Stack[-0x10]` |
| Added | `0x0000000140001090` | `FUN_140001090` | `0x00000001400010B2` | `Stack[-0x10]` |
| Added | `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010C2` | `Stack[-0x8]` |
| Added | `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010C6` | `Stack[-0x9]` |
| Added | `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010CA` | `Stack[-0x9]` |
| Added | `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010CE` | `Stack[-0x18]` |
| Added | `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010D3` | `Stack[-0x20]` |
| Added | `0x00000001400010BE` | `FUN_1400010be` | `0x00000001400010D8` | `Stack[-0x20]` |
| Added | `0x00000001400010E0` | `FUN_1400010e0` | `0x00000001400010E0` | `Stack[0x28]` |
| Added | `0x00000001400010F5` | `FUN_1400010f5` | `0x00000001400010FD` | `Stack[-0xf8]` |
| Added | `0x0000000140001105` | `FUN_140001105` | `0x0000000140001112` | `Stack[-0xf8]` |
| Added | `0x000000014000111A` | `FUN_14000111a` | `0x000000014000111A` | `Stack[0x8]` |
| Added | `0x000000014000111A` | `FUN_14000111a` | `0x000000014000111F` | `Stack[0x18]` |
| Added | `0x000000014000111A` | `FUN_14000111a` | `0x0000000140001135` | `Stack[-0x1427]` |
| Added | `0x0000000140001147` | `FUN_140001147` | `0x0000000140001154` | `Stack[-0x1410]` |
| Added | `0x0000000140001147` | `FUN_140001147` | `0x0000000140001160` | `Stack[-0x140f]` |
| Added | `0x000000014000116D` | `FUN_14000116d` | `0x000000014000117A` | `Stack[-0x38]` |
| Added | `0x000000014000116D` | `FUN_14000116d` | `0x000000014000119C` | `Stack[-0x28]` |
| Added | `0x000000014000116D` | `FUN_14000116d` | `0x00000001400011A1` | `Stack[-0x28]` |

### Delta conclusion

- **Exact stack delta rows:** `50`.
- Stack references and variables are reported from Ghidra's listing and function model; source-level local names are not assumed.
