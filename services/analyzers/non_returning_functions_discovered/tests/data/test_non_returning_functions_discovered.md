# Non-Returning Functions Discovered Behavioral Fixture

> Generated from the saved MSVC x64 PE program with PyGhidra.

## Input

- **File:** `test_non_returning_functions_discovered.exe`
- **File size:** `3584` bytes
- **Evidence:** three real `INT3` instructions after direct calls to `discovered_target`, plus three after indirect `GetModuleHandleA` IAT calls
- **Target-only fallback case:** one caller places `INT3` after `discovered_returning_import_wrapper`; that wrapper calls returning `GetModuleHandleA` and has an ordinary return path
- **Expected import behavior:** Ghidra has no function flow target for the IAT slots, so those calls do not count as discovered no-return evidence

## Analysis Configuration

- **Enabled analyzer:** `Non-Returning Functions - Discovered`
- **Function Non-return Threshold:** `3`
- **Repair Flow Damage:** `false`
- **Create Analysis Bookmarks:** `true`

## Exported Function State

| Entry offset | Name | No Return |
| --- | --- | --- |
| `0x0000000140001000` | `discovered_target` | `true` |
| `0x0000000140001014` | `discovered_caller_one` | `false` |
| `0x0000000140001038` | `discovered_caller_two` | `false` |
| `0x000000014000105C` | `discovered_caller_three` | `false` |
| `0x0000000140001080` | `discovered_returning_caller` | `false` |
| `0x00000001400010A4` | `discovered_import_caller_one` | `false` |
| `0x00000001400010CC` | `discovered_import_caller_two` | `false` |
| `0x00000001400010F4` | `discovered_import_caller_three` | `false` |
| `0x000000014000111C` | `discovered_returning_import_wrapper` | `false` |
| `0x0000000140001150` | `discovered_returning_import_single_evidence_caller` | `false` |

## Call Evidence And Flow Overrides

| Call offset | Target offset | Flow override |
| --- | --- | --- |
| `0x0000000140001018` | `0x0000000140001000` | `CALL_RETURN` |
| `0x000000014000103C` | `0x0000000140001000` | `CALL_RETURN` |
| `0x0000000140001060` | `0x0000000140001000` | `CALL_RETURN` |
| `0x0000000140001084` | `0x0000000140001000` | `CALL_RETURN` |
| `0x00000001400010AA` | `0x0000000140002000` | `NONE` |
| `0x00000001400010D2` | `0x0000000140002000` | `NONE` |
| `0x00000001400010FA` | `0x0000000140002000` | `NONE` |
| `0x0000000140001122` | `0x0000000140002000` | `NONE` |
| `0x0000000140001154` | `0x000000014000111C` | `NONE` |
| `0x0000000140001178` | `0x0000000140001014` | `NONE` |
| `0x000000014000117D` | `0x0000000140001038` | `NONE` |
| `0x0000000140001182` | `0x000000014000105C` | `NONE` |
| `0x0000000140001187` | `0x0000000140001080` | `NONE` |
| `0x000000014000118C` | `0x00000001400010A4` | `NONE` |
| `0x0000000140001191` | `0x00000001400010CC` | `NONE` |
| `0x0000000140001196` | `0x00000001400010F4` | `NONE` |
| `0x000000014000119B` | `0x000000014000111C` | `NONE` |

## Non-Returning Function Bookmarks

| Entry offset | Comment |
| --- | --- |
| `0x0000000140001000` | `Non-Returning Function Found` |

## Before target analysis

### Data

| Key | State |
| --- | --- |
| `Call 0x0000000140001018` | `target 0x0000000140001000 \| flow override: NONE` |
| `Call 0x000000014000103C` | `target 0x0000000140001000 \| flow override: NONE` |
| `Call 0x0000000140001060` | `target 0x0000000140001000 \| flow override: NONE` |
| `Call 0x0000000140001084` | `target 0x0000000140001000 \| flow override: NONE` |
| `Call 0x00000001400010AA` | `target 0x0000000140002000 \| flow override: NONE` |
| `Call 0x00000001400010D2` | `target 0x0000000140002000 \| flow override: NONE` |
| `Call 0x00000001400010FA` | `target 0x0000000140002000 \| flow override: NONE` |
| `Call 0x0000000140001122` | `target 0x0000000140002000 \| flow override: NONE` |
| `Call 0x0000000140001154` | `target 0x000000014000111C \| flow override: NONE` |
| `Call 0x0000000140001178` | `target 0x0000000140001014 \| flow override: NONE` |
| `Call 0x000000014000117D` | `target 0x0000000140001038 \| flow override: NONE` |
| `Call 0x0000000140001182` | `target 0x000000014000105C \| flow override: NONE` |
| `Call 0x0000000140001187` | `target 0x0000000140001080 \| flow override: NONE` |
| `Call 0x000000014000118C` | `target 0x00000001400010A4 \| flow override: NONE` |
| `Call 0x0000000140001191` | `target 0x00000001400010CC \| flow override: NONE` |
| `Call 0x0000000140001196` | `target 0x00000001400010F4 \| flow override: NONE` |
| `Call 0x000000014000119B` | `target 0x000000014000111C \| flow override: NONE` |

### Functions

| Key | State |
| --- | --- |
| `0x0000000140001000` | `discovered_target \| no-return: false` |
| `0x0000000140001014` | `discovered_caller_one \| no-return: false` |
| `0x0000000140001038` | `discovered_caller_two \| no-return: false` |
| `0x000000014000105C` | `discovered_caller_three \| no-return: false` |
| `0x0000000140001080` | `discovered_returning_caller \| no-return: false` |
| `0x00000001400010A4` | `discovered_import_caller_one \| no-return: false` |
| `0x00000001400010CC` | `discovered_import_caller_two \| no-return: false` |
| `0x00000001400010F4` | `discovered_import_caller_three \| no-return: false` |
| `0x000000014000111C` | `discovered_returning_import_wrapper \| no-return: false` |
| `0x0000000140001150` | `discovered_returning_import_single_evidence_caller \| no-return: false` |

### Bookmarks

| Key | State |
| --- | --- |
| `(none)` | `No rows observed` |

### Options

| Key | State |
| --- | --- |
| `Create Analysis Bookmarks` | `true` |
| `Function Non-return Threshold` | `3` |
| `Non-Returning Functions - Discovered` | `true` |
| `Repair Flow Damage` | `false` |


## After target analysis

### Data

| Key | State |
| --- | --- |
| `Call 0x0000000140001018` | `target 0x0000000140001000 \| flow override: CALL_RETURN` |
| `Call 0x000000014000103C` | `target 0x0000000140001000 \| flow override: CALL_RETURN` |
| `Call 0x0000000140001060` | `target 0x0000000140001000 \| flow override: CALL_RETURN` |
| `Call 0x0000000140001084` | `target 0x0000000140001000 \| flow override: CALL_RETURN` |
| `Call 0x00000001400010AA` | `target 0x0000000140002000 \| flow override: NONE` |
| `Call 0x00000001400010D2` | `target 0x0000000140002000 \| flow override: NONE` |
| `Call 0x00000001400010FA` | `target 0x0000000140002000 \| flow override: NONE` |
| `Call 0x0000000140001122` | `target 0x0000000140002000 \| flow override: NONE` |
| `Call 0x0000000140001154` | `target 0x000000014000111C \| flow override: NONE` |
| `Call 0x0000000140001178` | `target 0x0000000140001014 \| flow override: NONE` |
| `Call 0x000000014000117D` | `target 0x0000000140001038 \| flow override: NONE` |
| `Call 0x0000000140001182` | `target 0x000000014000105C \| flow override: NONE` |
| `Call 0x0000000140001187` | `target 0x0000000140001080 \| flow override: NONE` |
| `Call 0x000000014000118C` | `target 0x00000001400010A4 \| flow override: NONE` |
| `Call 0x0000000140001191` | `target 0x00000001400010CC \| flow override: NONE` |
| `Call 0x0000000140001196` | `target 0x00000001400010F4 \| flow override: NONE` |
| `Call 0x000000014000119B` | `target 0x000000014000111C \| flow override: NONE` |

### Functions

| Key | State |
| --- | --- |
| `0x0000000140001000` | `discovered_target \| no-return: true` |
| `0x0000000140001014` | `discovered_caller_one \| no-return: false` |
| `0x0000000140001038` | `discovered_caller_two \| no-return: false` |
| `0x000000014000105C` | `discovered_caller_three \| no-return: false` |
| `0x0000000140001080` | `discovered_returning_caller \| no-return: false` |
| `0x00000001400010A4` | `discovered_import_caller_one \| no-return: false` |
| `0x00000001400010CC` | `discovered_import_caller_two \| no-return: false` |
| `0x00000001400010F4` | `discovered_import_caller_three \| no-return: false` |
| `0x000000014000111C` | `discovered_returning_import_wrapper \| no-return: false` |
| `0x0000000140001150` | `discovered_returning_import_single_evidence_caller \| no-return: false` |

### Bookmarks

| Key | State |
| --- | --- |
| `0x0000000140001000 Non-Returning Function` | `Non-Returning Function Found` |

### Options

| Key | State |
| --- | --- |
| `Create Analysis Bookmarks` | `true` |
| `Function Non-return Threshold` | `3` |
| `Non-Returning Functions - Discovered` | `true` |
| `Repair Flow Damage` | `false` |


## Delta

### Data

| Change | Key | Before | After |
| --- | --- | --- | --- |
| `Changed` | `Call 0x0000000140001018` | `target 0x0000000140001000 \| flow override: NONE` | `target 0x0000000140001000 \| flow override: CALL_RETURN` |
| `Changed` | `Call 0x000000014000103C` | `target 0x0000000140001000 \| flow override: NONE` | `target 0x0000000140001000 \| flow override: CALL_RETURN` |
| `Changed` | `Call 0x0000000140001060` | `target 0x0000000140001000 \| flow override: NONE` | `target 0x0000000140001000 \| flow override: CALL_RETURN` |
| `Changed` | `Call 0x0000000140001084` | `target 0x0000000140001000 \| flow override: NONE` | `target 0x0000000140001000 \| flow override: CALL_RETURN` |

### Functions

| Change | Key | Before | After |
| --- | --- | --- | --- |
| `Changed` | `0x0000000140001000` | `discovered_target \| no-return: false` | `discovered_target \| no-return: true` |

### Bookmarks

| Change | Key | Before | After |
| --- | --- | --- | --- |
| `Added` | `0x0000000140001000 Non-Returning Function` | `` | `Non-Returning Function Found` |

### Options

No changes observed.

## Fixture Assertions

- **Discovered target rows:** `1`.
- **Discovered target marked no-return:** `1`.
- **Returning import wrapper rows:** `1`.
- **Returning import wrapper marked no-return:** `0`.
- **Analyzer bookmarks:** `1`.
