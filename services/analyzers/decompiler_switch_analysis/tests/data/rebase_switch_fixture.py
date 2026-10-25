"""Rebase the switch-map PE to the GTA5 function and table RVAs for differential fixture runs.

The analyzer fixture uses a tiny PE rather than a GTA5 code slice, but the switch under test depends on address-valued
tables and image-base arithmetic. Matching the source RVA makes that arithmetic and the resulting indirect targets
identical while keeping the fixture file small and self-contained.
"""

from __future__ import annotations

import argparse
import struct
from pathlib import Path


TARGET_SECTION_RVA = 0x69A000
TARGET_ENTRY_RVA = 0x69A0B0
IMAGE_BASE = 0x140000000
FUNCTION_SECTION_OFFSET = 0xB0
MINIMUM_EXECUTABLE_VIRTUAL_SIZE = 0x03000000


def align_up(value: int, alignment: int) -> int:
    """Round an RVA boundary up to the PE section alignment.

    Args:
        value: Exclusive end RVA to round.
        alignment: Positive power-of-two alignment from the PE optional header.

    Returns:
        The first aligned RVA at or above ``value``.

    Raises:
        ValueError: If ``alignment`` is not a positive power of two.
    """
    if alignment <= 0 or alignment & (alignment - 1):
        raise ValueError(f"Invalid PE section alignment: {alignment:#x}")
    return (value + alignment - 1) & ~(alignment - 1)


def write_u32(buffer: bytearray, offset: int, value: int) -> None:
    """Write one unsigned 32-bit PE field after checking its representable range.

    Args:
        buffer: Mutable PE file contents being patched in place.
        offset: File offset of the target field.
        value: Unsigned 32-bit value to encode.

    Returns:
        Nothing; the four little-endian bytes at ``offset`` are replaced.

    Raises:
        ValueError: If the field value is outside the PE 32-bit RVA range.
    """
    if not 0 <= value <= 0xFFFFFFFF:
        raise ValueError(f"PE RVA does not fit in 32 bits: {value:#x}")
    struct.pack_into("<I", buffer, offset, value)


def rva_to_file_offset(rva: int, sections: list[dict[str, int | str]]) -> int:
    """Translate a linker-produced RVA to its raw file offset before section relocation.

    Args:
        rva: Relative virtual address stored in a PE metadata directory.
        sections: Parsed section records retaining their original virtual and raw ranges.

    Returns:
        File offset for the RVA inside a section's raw data.

    Raises:
        ValueError: If the RVA is outside raw-backed section data.
    """
    for section in sections:
        virtual_address = int(section["virtual_address"])
        raw_size = int(section["raw_size"])
        if virtual_address <= rva < virtual_address + raw_size:
            return int(section["raw_pointer"]) + rva - virtual_address
    raise ValueError(f"PE RVA {rva:#x} has no raw-backed section")


def rebase_fixture(path: Path) -> tuple[int, int]:
    """Move all fixture sections to the GTA5 RVA window and patch its three switch-table addresses.

    Args:
        path: Existing linker-produced PE whose entry function begins at section offset ``0xB0``.

    Returns:
        A pair containing the final entry RVA and final image size in bytes.

    Raises:
        OSError: If the input PE cannot be read or replaced.
        ValueError: If the input is not the expected PE32+ fixture or its layout differs from the contract.

    Side effects:
        Rewrites only the supplied fixture executable. The code section moves while metadata sections and their data
        directory RVAs remain in place; code/table operands are validated before update so source drift fails closed.
    """
    image = bytearray(path.read_bytes())
    if image[:2] != b"MZ":
        raise ValueError("Fixture is missing the DOS MZ signature")
    pe_offset = struct.unpack_from("<I", image, 0x3C)[0]
    if image[pe_offset:pe_offset + 4] != b"PE\0\0":
        raise ValueError("Fixture is missing the PE signature")

    file_header = pe_offset + 4
    section_count = struct.unpack_from("<H", image, file_header + 2)[0]
    optional_size = struct.unpack_from("<H", image, file_header + 16)[0]
    optional_header = file_header + 20
    if struct.unpack_from("<H", image, optional_header)[0] != 0x20B:
        raise ValueError("Switch fixture must use the PE32+ optional header")

    image_base = struct.unpack_from("<Q", image, optional_header + 24)[0]
    section_alignment = struct.unpack_from("<I", image, optional_header + 32)[0]
    if image_base != IMAGE_BASE:
        raise ValueError(f"Expected preferred image base {IMAGE_BASE:#x}, found {image_base:#x}")

    section_table = optional_header + optional_size
    sections: list[dict[str, int | str]] = []
    text_section: dict[str, int | str] | None = None
    for index in range(section_count):
        header = section_table + index * 40
        name = bytes(image[header:header + 8]).rstrip(b"\0").decode("ascii", "replace")
        virtual_size, virtual_address, raw_size, raw_pointer = struct.unpack_from("<IIII", image, header + 8)
        section = {
            "header": header,
            "name": name,
            "virtual_size": virtual_size,
            "virtual_address": virtual_address,
            "raw_size": raw_size,
            "raw_pointer": raw_pointer,
        }
        sections.append(section)
        if name == ".text":
            text_section = section
    if text_section is None:
        raise ValueError("Switch fixture is missing its .text section")

    old_text_rva = int(text_section["virtual_address"])
    if old_text_rva != 0x1000:
        raise ValueError(f"Expected linker .text RVA 0x1000, found {old_text_rva:#x}")
    delta = TARGET_SECTION_RVA - old_text_rva
    if delta <= 0 or TARGET_ENTRY_RVA != TARGET_SECTION_RVA + FUNCTION_SECTION_OFFSET:
        raise ValueError("Fixture rebase constants are inconsistent")

    text_raw = int(text_section["raw_pointer"])
    function_raw = text_raw + FUNCTION_SECTION_OFFSET
    prefix = bytes.fromhex("4885d27403c6020081f9bc010000772b4c8d05")
    if image[function_raw:function_raw + len(prefix)] != prefix:
        raise ValueError("Switch function bytes changed; update this rebase contract with the assembly fixture")
    if bytes(image[function_raw + 0x40:function_raw + 0x4C]) != struct.pack("<III", 0x10E0, 0x10E8, 0x10EB):
        raise ValueError("Expected relative switch destinations at function offsets 0x40..0x4B")

    # The native analyzer seeds exported entry points rather than the optional-header entrypoint alone. Keep the
    # export directory in its original section and update only its address-table entries that point into moved .text.
    export_directory_rva = struct.unpack_from("<I", image, optional_header + 112)[0]
    updated_exports = 0
    if export_directory_rva != 0:
        export_directory = rva_to_file_offset(export_directory_rva, sections)
        number_of_functions = struct.unpack_from("<I", image, export_directory + 20)[0]
        functions_rva = struct.unpack_from("<I", image, export_directory + 28)[0]
        functions_offset = rva_to_file_offset(functions_rva, sections)
        text_raw_extent = max(int(text_section["virtual_size"]), int(text_section["raw_size"]))
        for index in range(number_of_functions):
            slot = functions_offset + index * 4
            function_rva = struct.unpack_from("<I", image, slot)[0]
            if old_text_rva <= function_rva < old_text_rva + text_raw_extent:
                write_u32(image, slot, function_rva + delta)
                updated_exports += 1
    if updated_exports == 0:
        raise ValueError("The fixture must export its entry function so the native pipeline can seed it")

    # Keep loader metadata, including debug-directory RVAs, at its linker-produced address; only the code section
    # needs the target location because the table and function are colocated in .text.
    write_u32(image, int(text_section["header"]) + 12, TARGET_SECTION_RVA)
    text_section["virtual_address"] = TARGET_SECTION_RVA
    # Ghidra's failed GTA5 decompile explores byte-map outputs as relative table indices. Preserve the same executable
    # image envelope so speculative values such as image-base + 0x02000000 remain mapped during that analysis.
    virtual_size = max(int(text_section["virtual_size"]), MINIMUM_EXECUTABLE_VIRTUAL_SIZE)
    write_u32(image, int(text_section["header"]) + 8, virtual_size)
    text_section["virtual_size"] = virtual_size

    write_u32(image, optional_header + 16, TARGET_ENTRY_RVA)
    base_of_code = struct.unpack_from("<I", image, optional_header + 20)[0]
    if base_of_code != 0:
        write_u32(image, optional_header + 20, base_of_code + delta)
    max_image_end = max(
        int(section["virtual_address"]) + max(int(section["virtual_size"]), int(section["raw_size"]))
        for section in sections
    )
    final_image_size = align_up(max_image_end, section_alignment)
    write_u32(image, optional_header + 56, final_image_size)

    # The image-base LEA displacement is the only instruction-relative value affected by relocating .text.
    struct.pack_into("<i", image, function_raw + 0x13, -((TARGET_ENTRY_RVA + 0x17)))
    # The indexed loads retain the same instruction shape but now address the GTA5-matched lookup RVAs.
    write_u32(image, function_raw + 0x1F, 0x69A0FC)
    write_u32(image, function_raw + 0x27, 0x69A0F0)
    # The table's dwords are RVAs relative to the image base, matching the GTA5 case destinations exactly.
    struct.pack_into("<III", image, function_raw + 0x40, 0x69A0E0, 0x69A0E8, 0x69A0EB)

    path.write_bytes(image)
    return TARGET_ENTRY_RVA, final_image_size


def main() -> int:
    """Validate the command line and patch the built switch fixture PE.

    Args:
        None; the executable path is parsed from ``sys.argv``.

    Returns:
        Process exit status ``0`` after a successful rebase, or ``2`` for invalid input.

    Side effects:
        Delegates all validation and file replacement to :func:`rebase_fixture`.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path, help="linker-produced switch fixture PE to rebase")
    arguments = parser.parse_args()
    try:
        entry_rva, image_size = rebase_fixture(arguments.executable)
    except (OSError, ValueError, struct.error) as error:
        print(f"ERROR: Cannot rebase switch fixture: {error}")
        return 2
    print(f"Rebased switch fixture entry to RVA {entry_rva:#010x}; image size {image_size:#x} bytes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
