"""Generate an MSVC MASM PE fixture with a 127-entry relative switch table and one call-bearing case."""

from __future__ import annotations

import argparse
from pathlib import Path


CASE_COUNT = 127
CALL_CASE = 64


def assembly_source() -> str:
    """Return a deterministic dispatch fixture with one duplicate case target."""
    lines = [
        "; Generated fixture: the dispatch ends a short body range; table cases live in unowned executable code.",
        "option casemap:none",
        "EXTERN __ImageBase:BYTE",
        ".code",
        "PUBLIC switch_call_gap_127_entry",
        "switch_call_gap_127_entry PROC",
        "    movzx eax, byte ptr [rcx]",
        f"    cmp eax, {CASE_COUNT - 1}",
        "    ja default_case",
        "    lea r8, __ImageBase",
        "    mov ecx, dword ptr [r8 + rax*4 + IMAGEREL switch_table]",
        "    add rcx, r8",
        "    jmp rcx",
        "switch_call_gap_127_entry ENDP",
        "",
        "; Cases are deliberately unreachable to ordinary flow disassembly before the table is recovered.",
    ]
    for index in range(CASE_COUNT - 1):
        lines.append(f"case_{index}:")
        lines.extend((f"    mov eax, {index + 1}", "    test eax, 1", f"    jz case_{index}_even",
                      "    add eax, 3", f"    jmp case_{index}_join", f"case_{index}_even:",
                      "    sub eax, 2", f"case_{index}_join:"))
        if index == CALL_CASE:
            lines.extend(("    sub rsp, 28h", "    call switch_call_gap_127_target", "    add rsp, 28h"))
        lines.append("    jmp shared_case_exit")
    lines.extend(("shared_case_exit:", "    ret", "default_case:", "    xor eax, eax", "    ret", "",
                  "switch_call_gap_127_target PROC",
                  "    mov eax, 1", "    ret", "switch_call_gap_127_target ENDP", "", ".code",
                  "ALIGN 4", "switch_table LABEL DWORD"))
    table_targets = [*range(CASE_COUNT - 1), 0]
    for offset in range(0, len(table_targets), 4):
        group = table_targets[offset:offset + 4]
        lines.append("    dd " + ", ".join(f"IMAGEREL case_{index}" for index in group))
    lines.append("")
    lines.append("END")
    return "\n".join(lines) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="path for generated MASM source")
    args = parser.parse_args()
    args.output.write_text(assembly_source(), encoding="utf-8", newline="\n")
    print(f"Generated {CASE_COUNT}-entry switch fixture source at {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
