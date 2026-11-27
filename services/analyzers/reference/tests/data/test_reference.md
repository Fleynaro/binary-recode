# Reference Behavioral Fixture

> Generated from actual Ghidra reference-manager snapshots around the target analyzer.

## Input

- **Executable:** `test_reference.exe`
- **Executable bytes:** `3584`

## Analysis Configuration

| Enabled boolean option |
| --- |
| `Create Address Tables` |
| `Reference` |

## Before target analysis
### References visible before target analysis

| Source | Target | Operand | Type | Ghidra source | Provenance |
| --- | --- | --- | --- | --- | --- |
| `0x0000000140001000` | `0x0000000140002018` | `1` | `READ` | `DEFAULT` | Pre-existing disassembler reference |
| `0x0000000140001011` | `0x0000000140002000` | `1` | `READ` | `DEFAULT` | Pre-existing disassembler reference |
| `0x000000014000101C` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Pre-existing disassembler reference |
| `0x0000000140001026` | `0x0000000140003000` | `0` | `WRITE` | `DEFAULT` | Pre-existing disassembler reference |
| `0x000000014000102D` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Pre-existing disassembler reference |
| `0x0000000140001070` | `0x0000000140002130` | `1` | `READ` | `DEFAULT` | Pre-existing disassembler reference |
| `0x0000000140001077` | `0x0000000140002138` | `1` | `READ` | `DEFAULT` | Pre-existing disassembler reference |
| `0x0000000140001091` | `0x0000000140003000` | `0` | `WRITE` | `DEFAULT` | Pre-existing disassembler reference |
| `0x0000000140001098` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Pre-existing disassembler reference |
| `0x00000001400010A4` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Pre-existing disassembler reference |
| `0x00000001400010AE` | `0x0000000140003000` | `0` | `WRITE` | `DEFAULT` | Pre-existing disassembler reference |
| `0x00000001400010BA` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Pre-existing disassembler reference |
| `0x00000001400010CB` | `0x0000000140003000` | `0` | `WRITE` | `DEFAULT` | Pre-existing disassembler reference |
| `0x00000001400010D2` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Pre-existing disassembler reference |
| `0x00000001400010E0` | `0x0000000140003028` | `0` | `WRITE` | `DEFAULT` | Pre-existing disassembler reference |

## After target analysis
### References visible after target analysis

| Source | Target | Operand | Type | Ghidra source | Provenance |
| --- | --- | --- | --- | --- | --- |
| `0x0000000140001000` | `0x0000000140002018` | `1` | `READ` | `DEFAULT` | Post-target reference state |
| `0x0000000140001011` | `0x0000000140002000` | `1` | `READ` | `DEFAULT` | Post-target reference state |
| `0x000000014000101C` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Post-target reference state |
| `0x0000000140001026` | `0x0000000140003000` | `0` | `WRITE` | `DEFAULT` | Post-target reference state |
| `0x000000014000102D` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Post-target reference state |
| `0x0000000140001070` | `0x0000000140002130` | `1` | `READ` | `DEFAULT` | Post-target reference state |
| `0x0000000140001077` | `0x0000000140002138` | `1` | `READ` | `DEFAULT` | Post-target reference state |
| `0x0000000140001091` | `0x0000000140003000` | `0` | `WRITE` | `DEFAULT` | Post-target reference state |
| `0x0000000140001098` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Post-target reference state |
| `0x00000001400010A4` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Post-target reference state |
| `0x00000001400010AE` | `0x0000000140003000` | `0` | `WRITE` | `DEFAULT` | Post-target reference state |
| `0x00000001400010BA` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Post-target reference state |
| `0x00000001400010CB` | `0x0000000140003000` | `0` | `WRITE` | `DEFAULT` | Post-target reference state |
| `0x00000001400010D2` | `0x0000000140003000` | `1` | `READ` | `DEFAULT` | Post-target reference state |
| `0x00000001400010E0` | `0x0000000140003028` | `0` | `WRITE` | `DEFAULT` | Post-target reference state |

## Delta

The delta is keyed by source, target, operand, and reference type; a changed Ghidra source is reported as changed rather than silently merged.

| Change | Source | Target | Operand | Type | Before source | After source |
| --- | --- | --- | --- | --- | --- | --- |
| _(none)_ | | | | | | |

## Referenced ASCII string Listing effect

`Reference` enables ASCII string references by default. This fixture row records the exact data extent it creates before any separate `ASCII Strings` analyzer runs.

| Phase | Address | End | Length | Data type | Value |
| --- | --- | --- | ---: | --- | --- |
| Before | _(not defined)_ | | | | |
| After | `0x140002000` | `0x140002011` | 18 | `string` | `reference-fixture` |

## Referenced UTF-16 string Listing effect

`Reference` also enables Unicode String References by default. The fixture's `unicode-fixture` row records the exact two-byte-unit extent.

| Phase | Address | End | Length | Data type | Value |
| --- | --- | --- | ---: | --- | --- |
| Before | _(not defined)_ | | | | |
| After | `0x140002018` | `0x140002037` | 32 | `unicode` | `unicode-fixture` |

## Overlapping instruction-reference candidate

Two disassembled reads target the base and byte offset eight of one literal. `Reference` should see both incoming edges before deciding whether the base is a standalone string.

| Phase | Address | End | Length | Value |
| --- | --- | --- | ---: | --- |
| Before | _(neither candidate defined)_ | | | |
| After | `0x140002138` | `0x140002150` | 25 | `interior-reference-probe` |

## Strings referenced only by pointer-table data

These four literals have no instruction reference in the fixture. Their Listing extents show whether `Reference` visits references sourced by data code units before a later standalone `ASCII Strings` pass.

| Phase | Address | End | Length | Value |
| --- | --- | ---: | ---: | --- |
| Before | _(not defined)_ | | | |
| After | `0x140002050` | `0x140002063` | 20 | `pointer-table-alpha` |
| After | `0x140002068` | `0x14000207B` | 20 | `pointer-table-bravo` |
| After | `0x140002080` | `0x140002095` | 22 | `pointer-table-charlie` |
| After | `0x140002098` | `0x1400020AB` | 20 | `pointer-table-delta` |

## Strings referenced by writable pointer-table data

These literals are referenced only from the exported pointer table in writable `.data`; the source cells are not instruction operands.

| Phase | Address | End | Length | Value |
| --- | --- | --- | ---: | --- |
| Before | _(not defined)_ | | | |
| After | `0x1400020B0` | `0x1400020C4` | 21 | `writable-table-alpha` |
| After | `0x1400020C8` | `0x1400020DC` | 21 | `writable-table-bravo` |
| After | `0x1400020E0` | `0x1400020F6` | 23 | `writable-table-charlie` |
| After | `0x1400020F8` | `0x14000210C` | 21 | `writable-table-delta` |

### Pointer-table Listing facts

```json
{
  "read_only": {
    "before": {
      "found": true,
      "address": "0x140002158",
      "memory_block": ".rdata",
      "writable": false,
      "cells": [
        {
          "address": "0x140002158",
          "data_type": "undefined",
          "length": 1,
          "references": []
        },
        {
          "address": "0x140002160",
          "data_type": "undefined",
          "length": 1,
          "references": []
        },
        {
          "address": "0x140002168",
          "data_type": "undefined",
          "length": 1,
          "references": []
        },
        {
          "address": "0x140002170",
          "data_type": "undefined",
          "length": 1,
          "references": []
        },
        {
          "address": "0x140002178",
          "data_type": "undefined",
          "length": 1,
          "references": []
        }
      ]
    },
    "after": {
      "found": true,
      "address": "0x140002158",
      "memory_block": ".rdata",
      "writable": false,
      "cells": [
        {
          "address": "0x140002158",
          "data_type": "pointer",
          "length": 8,
          "references": [
            {
              "target": "0x140002050",
              "type": "DATA",
              "source": "DEFAULT"
            }
          ]
        },
        {
          "address": "0x140002160",
          "data_type": "undefined *",
          "length": 8,
          "references": [
            {
              "target": "0x140002068",
              "type": "DATA",
              "source": "DEFAULT"
            }
          ]
        },
        {
          "address": "0x140002168",
          "data_type": "undefined *",
          "length": 8,
          "references": [
            {
              "target": "0x140002080",
              "type": "DATA",
              "source": "DEFAULT"
            }
          ]
        },
        {
          "address": "0x140002170",
          "data_type": "undefined *",
          "length": 8,
          "references": [
            {
              "target": "0x140002098",
              "type": "DATA",
              "source": "DEFAULT"
            }
          ]
        },
        {
          "address": "0x140002178",
          "data_type": "undefined *",
          "length": 8,
          "references": [
            {
              "target": "0x140002130",
              "type": "DATA",
              "source": "DEFAULT"
            }
          ]
        }
      ]
    }
  },
  "writable": {
    "before": {
      "found": true,
      "address": "0x140003008",
      "memory_block": ".data",
      "writable": true,
      "cells": [
        {
          "address": "0x140003008",
          "data_type": "undefined",
          "length": 1,
          "references": []
        },
        {
          "address": "0x140003010",
          "data_type": "undefined",
          "length": 1,
          "references": []
        },
        {
          "address": "0x140003018",
          "data_type": "undefined",
          "length": 1,
          "references": []
        },
        {
          "address": "0x140003020",
          "data_type": "undefined",
          "length": 1,
          "references": []
        }
      ]
    },
    "after": {
      "found": true,
      "address": "0x140003008",
      "memory_block": ".data",
      "writable": true,
      "cells": [
        {
          "address": "0x140003008",
          "data_type": "pointer",
          "length": 8,
          "references": [
            {
              "target": "0x1400020B0",
              "type": "DATA",
              "source": "DEFAULT"
            }
          ]
        },
        {
          "address": "0x140003010",
          "data_type": "undefined *",
          "length": 8,
          "references": [
            {
              "target": "0x1400020C8",
              "type": "DATA",
              "source": "DEFAULT"
            }
          ]
        },
        {
          "address": "0x140003018",
          "data_type": "undefined *",
          "length": 8,
          "references": [
            {
              "target": "0x1400020E0",
              "type": "DATA",
              "source": "DEFAULT"
            }
          ]
        },
        {
          "address": "0x140003020",
          "data_type": "undefined *",
          "length": 8,
          "references": [
            {
              "target": "0x1400020F8",
              "type": "DATA",
              "source": "DEFAULT"
            }
          ]
        }
      ]
    }
  }
}
```

### Literal storage facts

```json
{
  "before": {
    "address": "0x140002000",
    "block": ".rdata",
    "unit": "DataDB",
    "unit_start": "0x140002000",
    "unit_end": "0x140002000",
    "defined": false,
    "data_type": "undefined",
    "incoming_references": [
      {
        "source": "0x140000204",
        "type": "DATA",
        "operand": 0
      },
      {
        "source": "0x140001011",
        "type": "READ",
        "operand": 1
      }
    ]
  },
  "after": {
    "address": "0x140002000",
    "block": ".rdata",
    "unit": "DataDB",
    "unit_start": "0x140002000",
    "unit_end": "0x140002011",
    "defined": true,
    "data_type": "string",
    "incoming_references": [
      {
        "source": "0x140000204",
        "type": "DATA",
        "operand": 0
      },
      {
        "source": "0x140001011",
        "type": "READ",
        "operand": 1
      }
    ]
  }
}
```

## Unscoped data-reference callback scope

After normal CTA plus Reference analysis, the harness adds one synthetic pointer Data unit outside every address table. It sends no auto-analysis `codeDefined` notification for that cell. An empty Reference callback leaves the target undefined; a callback whose address set contains the pointer source creates the string.

```json
{
  "source": "0x1400003F8",
  "target": "0x140002110",
  "source_code_unit_type": "pointer",
  "table_entry_count": 1,
  "before_callback": null,
  "after_empty_callback": null,
  "after_source_callback": {
    "address": "0x140002110",
    "end_address": "0x140002129",
    "length": 26,
    "data_type": "string",
    "value": "unscoped-reference-target"
  },
  "note": "No manager codeDefined event was sent for this non-table pointer cell during normal analysis."
}
```

### Delta conclusion

- **References before target analysis:** `15`.
- **References after target analysis:** `15`.
- **References added:** `0`; removed: `0`; changed: `0`.
- `DEFAULT` rows present in both snapshots are loader/disassembler artifacts, not Reference-analyzer deltas.
