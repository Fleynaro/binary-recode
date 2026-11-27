# Aggressive Instruction Finder Behavioral Fixture

> Generated automatically with PyGhidra.

## Input

- **File:** `test_aggressive_instruction_finder.exe`
- **File size:** `5120` bytes

- **Candidate entries:** `0x1400013D0`, `0x140001490`

## Analysis Configuration

- **Enabled boolean analyzers:** `Aggressive Instruction Finder, Aggressive Instruction Finder.Create Analysis Bookmarks`
- **Create Analysis Bookmarks:** `true`
- **Minimum function count required by Java:** `20`

## Before target analysis

| Kind | Address | Value | Comment |
| --- | --- | --- | --- |
| `function` | `140001000` | `seed_00` | `` |
| `function` | `140001020` | `seed_01` | `` |
| `function` | `140001040` | `seed_02` | `` |
| `function` | `140001060` | `seed_03` | `` |
| `function` | `140001080` | `seed_04` | `` |
| `function` | `1400010a0` | `seed_05` | `` |
| `function` | `1400010c0` | `seed_06` | `` |
| `function` | `1400010e0` | `seed_07` | `` |
| `function` | `140001100` | `seed_08` | `` |
| `function` | `140001120` | `seed_09` | `` |
| `function` | `140001140` | `seed_10` | `` |
| `function` | `140001160` | `seed_11` | `` |
| `function` | `140001180` | `seed_12` | `` |
| `function` | `1400011a0` | `seed_13` | `` |
| `function` | `1400011c0` | `seed_14` | `` |
| `function` | `1400011e0` | `seed_15` | `` |
| `function` | `140001200` | `seed_16` | `` |
| `function` | `140001220` | `seed_17` | `` |
| `function` | `140001240` | `seed_18` | `` |
| `function` | `140001260` | `seed_19` | `` |
| `function` | `140001280` | `seed_20` | `` |
| `function` | `1400012a0` | `seed_21` | `` |
| `function` | `1400012c0` | `seed_22` | `` |
| `function` | `1400012e0` | `seed_23` | `` |
| `function` | `140001320` | `aggressive_instruction_finder_entry` | `` |
| `function` | `14000142d` | `seed_zero_00` | `` |
| `function` | `14000143b` | `seed_zero_01` | `` |
| `function` | `140001449` | `seed_zero_02` | `` |
| `function` | `140001457` | `seed_zero_03` | `` |
| `function` | `14000147e` | `seed_bad_callee` | `` |

## After target analysis

| Kind | Address | Value | Comment |
| --- | --- | --- | --- |
| `bookmark` | `1400013d0` | `Aggressive Instruction Finder` | `Found code` |
| `bookmark` | `140001490` | `Aggressive Instruction Finder` | `Found code` |
| `function` | `140001000` | `seed_00` | `` |
| `function` | `140001020` | `seed_01` | `` |
| `function` | `140001040` | `seed_02` | `` |
| `function` | `140001060` | `seed_03` | `` |
| `function` | `140001080` | `seed_04` | `` |
| `function` | `1400010a0` | `seed_05` | `` |
| `function` | `1400010c0` | `seed_06` | `` |
| `function` | `1400010e0` | `seed_07` | `` |
| `function` | `140001100` | `seed_08` | `` |
| `function` | `140001120` | `seed_09` | `` |
| `function` | `140001140` | `seed_10` | `` |
| `function` | `140001160` | `seed_11` | `` |
| `function` | `140001180` | `seed_12` | `` |
| `function` | `1400011a0` | `seed_13` | `` |
| `function` | `1400011c0` | `seed_14` | `` |
| `function` | `1400011e0` | `seed_15` | `` |
| `function` | `140001200` | `seed_16` | `` |
| `function` | `140001220` | `seed_17` | `` |
| `function` | `140001240` | `seed_18` | `` |
| `function` | `140001260` | `seed_19` | `` |
| `function` | `140001280` | `seed_20` | `` |
| `function` | `1400012a0` | `seed_21` | `` |
| `function` | `1400012c0` | `seed_22` | `` |
| `function` | `1400012e0` | `seed_23` | `` |
| `function` | `140001320` | `aggressive_instruction_finder_entry` | `` |
| `function` | `14000142d` | `seed_zero_00` | `` |
| `function` | `14000143b` | `seed_zero_01` | `` |
| `function` | `140001449` | `seed_zero_02` | `` |
| `function` | `140001457` | `seed_zero_03` | `` |
| `function` | `14000147e` | `seed_bad_callee` | `` |

## Delta

**Added rows**

- `bookmark` at `1400013d0`: `Aggressive Instruction Finder; Found code`
- `bookmark` at `140001490`: `Aggressive Instruction Finder; Found code`

**Removed rows**

- None

**Changed rows**

- None

## Candidate instruction listing

| State | Address | Length | Mnemonic | Bytes |
| --- | --- | ---: | --- | --- |
| `before` | — | — | — | — |
| `after` | `1400013d0` | `6` | `MOV` | `8b052a1c0000` |
| `after` | `1400013d6` | `6` | `MOV` | `8905241c0000` |
| `after` | `1400013dc` | `6` | `MOV` | `8b051e1c0000` |
| `after` | `1400013e2` | `6` | `MOV` | `8905181c0000` |
| `after` | `1400013e8` | `5` | `MOV` | `b901000000` |
| `after` | `1400013ed` | `6` | `MOV` | `8b050d1c0000` |
| `after` | `1400013f3` | `5` | `MOV` | `b902000000` |
| `after` | `1400013f8` | `6` | `MOV` | `8b05021c0000` |
| `after` | `1400013fe` | `5` | `MOV` | `b903000000` |
| `after` | `140001403` | `6` | `MOV` | `8b05f71b0000` |
| `after` | `140001409` | `5` | `MOV` | `b904000000` |
| `after` | `14000140e` | `6` | `MOV` | `8b05ec1b0000` |
| `after` | `140001414` | `5` | `MOV` | `b905000000` |
| `after` | `140001419` | `6` | `MOV` | `8b05e11b0000` |
| `after` | `14000141f` | `4` | `SUB` | `4883ec28` |
| `after` | `140001423` | `5` | `CALL` | `e856000000` |
| `after` | `140001428` | `4` | `ADD` | `4883c428` |
| `after` | `14000142c` | `1` | `RET` | `c3` |

- **Candidate instructions before analysis:** `0`.
- **Candidate instructions after analysis:** `18`.
- **Candidate instruction delta:** `18`.

### Additional candidate `140001490`

| State | Address | Length | Mnemonic | Bytes |
| --- | --- | ---: | --- | --- |
| `before` | `none` | `none` | `none` | `none` |
| `after` | `140001490` | `6` | `MOV` | `8b056a1b0000` |
| `after` | `140001496` | `6` | `MOV` | `8905641b0000` |
| `after` | `14000149c` | `6` | `MOV` | `8b055e1b0000` |
| `after` | `1400014a2` | `6` | `MOV` | `8905581b0000` |
| `after` | `1400014a8` | `5` | `MOV` | `b901000000` |
| `after` | `1400014ad` | `6` | `MOV` | `8b054d1b0000` |
| `after` | `1400014b3` | `5` | `MOV` | `b902000000` |
| `after` | `1400014b8` | `6` | `MOV` | `8b05421b0000` |
| `after` | `1400014be` | `5` | `MOV` | `b903000000` |
| `after` | `1400014c3` | `6` | `MOV` | `8b05371b0000` |
| `after` | `1400014c9` | `5` | `MOV` | `b904000000` |
| `after` | `1400014ce` | `6` | `MOV` | `8b052c1b0000` |
| `after` | `1400014d4` | `5` | `MOV` | `b905000000` |
| `after` | `1400014d9` | `6` | `MOV` | `8b05211b0000` |
| `after` | `1400014df` | `4` | `SUB` | `4883ec28` |
| `after` | `1400014e3` | `5` | `CALL` | `e896ffffff` |
| `after` | `1400014e8` | `4` | `ADD` | `4883c428` |
| `after` | `1400014ec` | `1` | `RET` | `c3` |

## Discovery Observation

- **Functions before analysis:** `30`
- **Functions after analysis:** `30`

| Bookmark address | Category | Comment |
| --- | --- | --- |
| `1400013d0` | `Aggressive Instruction Finder` | `Found code` |
| `140001490` | `Aggressive Instruction Finder` | `Found code` |

- **Bookmarks before target analysis:** `0`.
- **Aggressive-discovery bookmarks:** `2`.

## AIF masked signature keys

The Java analyzer concatenates the first two masked instruction encodings and constructs a signed `BigInteger`; these rows expose the exact bytes and key values used by this fixture.

| Export | Entry | First masked instruction | Second masked instruction | Concatenated bytes | Signed key |
| --- | --- | --- | --- | --- | ---: |
| `aggressive_candidate` | `1400013d0` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_00` | `140001000` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_01` | `140001020` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_02` | `140001040` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_03` | `140001060` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_04` | `140001080` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_05` | `1400010a0` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_06` | `1400010c0` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_07` | `1400010e0` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_08` | `140001100` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_09` | `140001120` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_10` | `140001140` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_11` | `140001160` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_12` | `140001180` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_13` | `1400011a0` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_14` | `1400011c0` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_15` | `1400011e0` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_16` | `140001200` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_17` | `140001220` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_18` | `140001240` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_19` | `140001260` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_20` | `140001280` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_21` | `1400012a0` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_22` | `1400012c0` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_23` | `1400012e0` | `8b0500000000` | `890500000000` | `8b0500000000890500000000` | `-36203701519999149240358010880` |
| `seed_bad_callee` | `14000147e` | `90` | `90` | `9090` | `-28528` |
| `seed_zero_00` | `14000142d` | `0000` | `0000` | `00000000` | `0` |
| `seed_zero_01` | `14000143b` | `0000` | `0000` | `00000000` | `0` |
| `seed_zero_02` | `140001449` | `0000` | `0000` | `00000000` | `0` |
| `seed_zero_03` | `140001457` | `0000` | `0000` | `00000000` | `0` |

**Equal signed-key groups**

- `aggressive_candidate, seed_00, seed_01, seed_02, seed_03, seed_04, seed_05, seed_06, seed_07, seed_08, seed_09, seed_10, seed_11, seed_12, seed_13, seed_14, seed_15, seed_16, seed_17, seed_18, seed_19, seed_20, seed_21, seed_22, seed_23`
- `seed_zero_00, seed_zero_01, seed_zero_02, seed_zero_03`
