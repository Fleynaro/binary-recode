# ASCII Strings Behavioral Fixture

> Generated automatically with PyGhidra.

## Input

- **File:** `test_ascii_strings.exe`
- **File size:** `2560` bytes

## Analysis Configuration

- **Enabled boolean analyzers:** `ASCII Strings`
- **Minimum string length:** `LEN_5`
- **Require null termination:** `true`
- **String start alignment:** `ALIGN_1`
- **String end alignment:** `4`
- **Create strings containing existing strings:** `true`
- **Create strings containing references:** `true`
- **Search only accessible memory blocks:** `true`
- **Defined alignment barrier:** `none`

## Isolated end-alignment probe

- **Candidate padding before analysis:** `{'address': '0x0000000140002033', 'byte': '0x00', 'unit': 'Data', 'defined': False, 'datatype': 'undefined', 'unit_start': '0x0000000140002033', 'unit_end': '0x0000000140002033'}`
- **Candidate padding after analysis:** `{'address': '0x0000000140002033', 'byte': '0x00', 'unit': 'Data', 'defined': True, 'datatype': 'string', 'unit_start': '0x000000014000202C', 'unit_end': '0x0000000140002033'}`

## Before target analysis

| Expected | Address | End | Defined | Data type | Value | Accepted as string |
| --- | --- | --- | --- | --- | --- | --- |
| `positive` | `0x0000000140002000` | `0x0000000140002000` | `false` | `undefined` | `` | `false` |
| `positive` | `0x000000014000202C` | `0x000000014000202C` | `false` | `undefined` | `` | `false` |
| `negative` | `0x0000000140002034` | `0x0000000140002034` | `false` | `undefined` | `` | `false` |
| `positive` | `0x0000000140002038` | `0x0000000140002038` | `false` | `undefined` | `` | `false` |
| `positive` | `0x0000000140002070` | `0x0000000140002070` | `false` | `undefined` | `` | `false` |
| `negative` | `0x00000001400020BC` | `0x00000001400020BC` | `false` | `undefined` | `` | `false` |
| `negative` | `0x00000001400020C0` | `0x00000001400020C0` | `false` | `undefined` | `` | `false` |

## After target analysis

| Expected | Address | End | Defined | Data type | Value | Accepted as string |
| --- | --- | --- | --- | --- | --- | --- |
| `positive` | `0x0000000140002000` | `0x000000014000202B` | `true` | `string` | `The quick brown fox jumps over the lazy dog` | `true` |
| `positive` | `0x000000014000202C` | `0x0000000140002033` | `true` | `string` | `Ghidra` | `true` |
| `negative` | `0x0000000140002034` | `0x0000000140002034` | `false` | `undefined` | `` | `false` |
| `positive` | `0x0000000140002038` | `0x000000014000206F` | `true` | `string` | `Ghidra ASCII string analysis discovers readable data` | `true` |
| `positive` | `0x0000000140002070` | `0x00000001400020BB` | `true` | `unicode` | `Wide strings use two-byte characters` | `true` |
| `negative` | `0x00000001400020BC` | `0x00000001400020BC` | `false` | `undefined` | `` | `false` |
| `negative` | `0x00000001400020C0` | `0x00000001400020C0` | `false` | `undefined` | `` | `false` |

## Delta

**Added rows**

- None

**Removed rows**

- None

**Changed rows**

- Before `positive` `ascii_alignment_probe` at `0x000000014000202C`: `False`, `undefined`, ``, `False`; after `positive` `ascii_alignment_probe` at `0x000000014000202C`: `True`, `string`, `Ghidra`, `True`
- Before `positive` `ascii_protocol` at `0x0000000140002038`: `False`, `undefined`, ``, `False`; after `positive` `ascii_protocol` at `0x0000000140002038`: `True`, `string`, `Ghidra ASCII string analysis discovers readable data`, `True`
- Before `positive` `ascii_welcome` at `0x0000000140002000`: `False`, `undefined`, ``, `False`; after `positive` `ascii_welcome` at `0x0000000140002000`: `True`, `string`, `The quick brown fox jumps over the lazy dog`, `True`
- Before `positive` `ascii_wide_text` at `0x0000000140002070`: `False`, `undefined`, ``, `False`; after `positive` `ascii_wide_text` at `0x0000000140002070`: `True`, `unicode`, `Wide strings use two-byte characters`, `True`

## Fixture-Owned Strings Created

| Symbol | Start | End | Data type | Value |
| --- | --- | --- | --- | --- |
| `ascii_welcome` | `0x0000000140002000` | `0x000000014000202B` | `string` | `The quick brown fox jumps over the lazy dog` |
| `ascii_alignment_probe` | `0x000000014000202C` | `0x0000000140002033` | `string` | `Ghidra` |
| `ascii_protocol` | `0x0000000140002038` | `0x000000014000206F` | `string` | `Ghidra ASCII string analysis discovers readable data` |
| `ascii_wide_text` | `0x0000000140002070` | `0x00000001400020BB` | `unicode` | `Wide strings use two-byte characters` |

## Negative Controls

| Symbol | Address | Defined data | Data type | Accepted as ASCII string |
| --- | --- | --- | --- | --- |
| `ascii_short` | `0x0000000140002034` | `false` | `undefined` | `false` |
| `ascii_unterminated` | `0x00000001400020BC` | `false` | `undefined` | `false` |
| `ascii_non_ascii` | `0x00000001400020C0` | `false` | `undefined` | `false` |

- **Fixture-owned strings created:** `4`.
- **Negative controls retained:** `3`.
- PE metadata, import names, and unrelated initialized text are excluded by symbol ownership rather than mistaken for fixture discoveries.
