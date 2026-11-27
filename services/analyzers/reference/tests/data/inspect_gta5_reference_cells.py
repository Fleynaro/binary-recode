"""Inspect import-time Ghidra relocation and ReferenceManager state at known GTA5 code seeds."""

from __future__ import annotations

import json
import shutil
import sys
import tempfile
import time
from pathlib import Path


PROBE_ADDRESSES = (
    # These are the native/Ghidra one-instruction count deltas and string-read sources selected by the current report.
    "0x140001D14",
    "0x1400025E5",
    "0x140003004",
    "0x14001E81F",
    "0x1414BE661",
    "0x1414D59B9",
    "0x141632058",
    "0x142DC1108",
    "0x142DC1114",
    "0x14129C274",
    "0x14129C2A0",
    "0x14129C434",
    "0x1414EC345",
    "0x141632058",
    "0x14185EF08",
    # This loader-time data edge is present before analysis and targets a one-byte provider function in GTA5.
    "0x142CFE114",
    # The final IBO32 component reveals whether Ghidra also imports an unwind-info data reference.
    "0x142CFE11C",
)


def describe_address(program: object, address_text: str) -> dict[str, object]:
    """Capture one imported address's references, relocations, Listing owner, bytes, and memory block.

    Args:
        program: Imported Ghidra program before auto-analysis runs.
        address_text: Absolute hexadecimal GTA5 address to inspect.

    Returns:
        JSON-compatible facts that distinguish loader-created references from analyzer-created references.
    """
    address = program.getAddressFactory().getDefaultAddressSpace().getAddress(int(address_text, 16))
    listing = program.getListing()
    unit = listing.getCodeUnitContaining(address)
    instruction_at = listing.getInstructionAt(address)
    instruction_containing = listing.getInstructionContaining(address)
    function_at = program.getFunctionManager().getFunctionAt(address)
    function_containing = program.getFunctionManager().getFunctionContaining(address)
    block = program.getMemory().getBlock(address)
    memory = program.getMemory()
    byte_values = []
    for offset in range(16):
        try:
            byte_values.append(f"0x{memory.getByte(address.add(offset)) & 0xFF:02X}")
        except Exception:
            break

    references = []
    # Ghidra returns an array here rather than the ReferenceIterator used by getReferencesTo().
    for reference in program.getReferenceManager().getReferencesFrom(address):
        references.append(
            {
                "source": f"0x{int(reference.getFromAddress().getOffset()):X}",
                "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                "type": str(reference.getReferenceType()),
                "source_kind": str(reference.getSource()),
                "operand_index": int(reference.getOperandIndex()),
            }
        )

    relocations = []
    for relocation in program.getRelocationTable().getRelocations(address):
        relocation_values = relocation.getValues()
        relocation_bytes = relocation.getBytes()
        relocations.append(
            {
                "address": f"0x{int(relocation.getAddress().getOffset()):X}",
                "type": int(relocation.getType()),
                "status": str(relocation.getStatus()),
                "values": [int(value) for value in relocation_values] if relocation_values is not None else None,
                "symbol_name": relocation.getSymbolName(),
                "bytes": [f"0x{value & 0xFF:02X}" for value in relocation_bytes]
                if relocation_bytes is not None
                else None,
            }
        )

    row: dict[str, object] = {
        "address": address_text,
        "bytes": byte_values,
        "memory_block": str(block.getName()) if block is not None else None,
        "memory_block_start": f"0x{int(block.getStart().getOffset()):X}" if block is not None else None,
        "memory_block_end": f"0x{int(block.getEnd().getOffset()):X}" if block is not None else None,
        "memory_block_read": bool(block.isRead()) if block is not None else None,
        "memory_block_write": bool(block.isWrite()) if block is not None else None,
        "memory_block_execute": bool(block.isExecute()) if block is not None else None,
        "listing_unit": type(unit).__name__ if unit is not None else None,
        "listing_unit_start": f"0x{int(unit.getMinAddress().getOffset()):X}" if unit is not None else None,
        "listing_unit_end": f"0x{int(unit.getMaxAddress().getOffset()):X}" if unit is not None else None,
        "instruction_at": str(instruction_at) if instruction_at is not None else None,
        "instruction_containing": str(instruction_containing) if instruction_containing is not None else None,
        "instruction_containing_start": f"0x{int(instruction_containing.getMinAddress().getOffset()):X}"
        if instruction_containing is not None
        else None,
        "function_at": f"0x{int(function_at.getEntryPoint().getOffset()):X}" if function_at is not None else None,
        "function_containing": f"0x{int(function_containing.getEntryPoint().getOffset()):X}"
        if function_containing is not None
        else None,
        "data_type": str(listing.getDataAt(address).getDataType().getName())
        if listing.getDataAt(address) is not None
        else None,
        "data_length": int(listing.getDataAt(address).getLength()) if listing.getDataAt(address) is not None else None,
        "references_from": references,
        "relocations": relocations,
    }
    return row


def main() -> int:
    """Import GTA5 without running analyzers and export loader-created pointer evidence.

    Args:
        None: This standalone diagnostic reads command-line paths from ``sys.argv``.

    Returns:
        Zero after the import-time source facts are written.

    Raises:
        RuntimeError: If invocation paths are missing or Ghidra cannot import the executable.
    """
    if len(sys.argv) != 3:
        raise RuntimeError("Usage: inspect_gta5_reference_cells.py <input.exe> <output.json>")

    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    executable = Path(sys.argv[1]).resolve()
    output_path = Path(sys.argv[2]).resolve()
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_gta5_reference_cells_"))
    project = None
    started = time.perf_counter()
    try:
        project = GhidraProject.createProject(str(temporary_project), "gta5_reference_cells", False)
        program = project.importProgram(File(str(executable)))
        if program is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        result = {
            "input": str(executable),
            "analysis_started": False,
            "import_seconds": round(time.perf_counter() - started, 3),
            "relocation_count": int(program.getRelocationTable().getSize()),
            "addresses": [describe_address(program, address) for address in PROBE_ADDRESSES],
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
