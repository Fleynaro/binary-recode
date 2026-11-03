"""Focused regression tests for Ghidra-oracle comparison and quality classification."""

from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import compare_decompilation as comparator


class SimilarityScoringTest(unittest.TestCase):
    def test_fast_scan_uses_lightweight_canonical_tokens_only(self) -> None:
        ghidra = "uint8 FUN_1000(int1 param_1) { return param_1 + 1; }"
        generated = '#include "ignored.h"\nuint8 FUN_1000(int1 param_1) { return param_1 + 1; }'
        report_text = "## Decompiled C\n```c\n" + ghidra + "\n```\n"

        with patch.object(
            comparator,
            "canonicalize",
            side_effect=AssertionError("bulk fast scan must not run the full normalization pipeline"),
        ), patch.object(
            comparator,
            "inline_verified_this_pointer_aliases",
            side_effect=AssertionError("bulk fast scan must not run verified source normalizers"),
        ):
            ghidra_tokens, generated_tokens = comparator.load_pair(
                Path("FUN_1000.md"),
                Path("FUN_1000.cpp"),
                report_text=report_text,
                source_root=Path("unused-source-root"),
                generated_source_text=generated,
                fast_scan=True,
            )

        self.assertEqual(ghidra_tokens, generated_tokens)
        self.assertEqual(comparator.canonicalize(ghidra), ghidra_tokens)
        self.assertEqual(
            100.0,
            comparator.similarity(ghidra_tokens or [], generated_tokens or [])[0],
        )

    def test_struct_pointer_normalizer_skips_type_index_without_member_access(self) -> None:
        with patch.object(
            comparator,
            "cached_verified_pointer_struct_layouts",
            side_effect=AssertionError("unrelated functions must not scan generated type headers"),
        ):
            self.assertIsNone(
                comparator.normalize_verified_struct_pointer_accesses(
                    "void FUN_1000(int value) { return; }",
                    "void FUN_1000(int value) { return; }",
                    Path.cwd(),
                )
            )

    def test_local_class_normalizer_skips_type_index_without_data_member_access(self) -> None:
        with patch.object(
            comparator,
            "cached_verified_type_layouts",
            side_effect=AssertionError("unrelated functions must not scan generated type headers"),
        ):
            self.assertIsNone(
                comparator.normalize_verified_local_class_pointer_accesses(
                    "void FUN_1000(int value) { return; }",
                    "void FUN_1000(int value) { return; }",
                    Path.cwd(),
                )
            )

    def test_this_layout_helpers_skip_function_extraction_without_this_pointer(self) -> None:
        with patch.object(
            comparator,
            "extract_first_function",
            side_effect=AssertionError("functions without this pointers need no class layout parsing"),
        ):
            self.assertEqual((None, {}), comparator.verified_this_class_layout(Path.cwd(), "void f(void) {}"))
            self.assertEqual({}, comparator.verified_this_root_member_offsets(Path.cwd(), "void f(void) {}"))

    def test_direct_this_field_normalizer_skips_irrelevant_functions_before_parsing(self) -> None:
        with patch.object(
            comparator,
            "extract_first_function",
            side_effect=AssertionError("functions without synthetic this fields need no parsing"),
        ):
            self.assertEqual(
                {},
                comparator.verified_direct_this_field_offsets(
                    "void f(void) { return; }", "void f(void) { return; }", "", None
                ),
            )

    def test_ghidra_field_name_uses_only_verified_generated_offset_alias(self) -> None:
        ghidra = "&(this->CReplayInterface<CObject>_data).field_0xa70"
        verified_offsets = {
            ("CReplayInterface<CObject>_data", "offset_0xa70"): 0xB20,
        }

        normalized = comparator.normalize_this_memory_accesses(
            ghidra, verified_member_field_offsets=verified_offsets
        )
        unverified = comparator.normalize_this_memory_accesses(ghidra)

        self.assertEqual(normalized, "PTR(this, 0xB20)")
        self.assertEqual(unverified, ghidra)

    def test_this_address_call_arguments_share_pointer_offset_form(self) -> None:
        source = "void f(void) { consume((int8)this + 0xb20); }"

        normalized = comparator.normalize_this_memory_accesses(
            source,
            verified_member_field_offsets={("Replay_data", "offset_0x0"): 0},
        )

        self.assertIn("consume(PTR(this, 0xB20))", normalized)

    def test_this_field_subaccess_adds_to_verified_pointer_address(self) -> None:
        source = """void f(void) {
    *(undefined4 *)((longlong)PTR(this, 0x10) + 4) = 1;
    *(undefined4 *)((longlong)&MEM(this, 0x20) + 8) = 2;
}
"""

        normalized = comparator.normalize_this_memory_accesses(source)

        self.assertIn("MEM(this, 0x14) = 1", normalized)
        self.assertIn("MEM(this, 0x28) = 2", normalized)

    def test_inlines_only_unused_direct_pointer_alias_assignment(self) -> None:
        source = """void f(void) {
    undefined1 *local;
    local = PTR(this, 0xB20);
    first(local);
    second(local);
    return;
}
"""
        normalized = comparator.inline_verified_this_pointer_aliases(source)

        self.assertNotIn("local", normalized)
        self.assertIn("first(PTR(this, 0xB20))", normalized)
        self.assertIn("second(PTR(this, 0xB20))", normalized)

    def test_does_not_inline_pointer_alias_used_in_a_condition(self) -> None:
        source = """void f(void) {
    undefined1 *local;
    local = PTR(this, 0xB20);
    if (local != 0) first(local);
}
"""

        self.assertEqual(source.rstrip(), comparator.inline_verified_this_pointer_aliases(source))

    def test_pointer_to_vector_index_uses_its_sixteen_byte_stride(self) -> None:
        oracle = "void function(undefined8 *param_1) { consume(param_1[2]); consume(param_1 + 8); return; }"
        generated = "void function(undefined1 (*param_1)[16]) { consume(param_1[1]); consume(param_1 + 4); return; }"

        normalized_oracle = comparator.normalize_pointer_parameter_array_accesses(oracle)
        normalized_generated = comparator.normalize_pointer_parameter_array_accesses(generated)

        self.assertIn("MEM(param_1, 0x10)", normalized_oracle)
        self.assertIn("MEM(param_1, 0x10)", normalized_generated)
        self.assertIn("PTRADD(param_1, 0x40)", normalized_oracle)
        self.assertIn("PTRADD(param_1, 0x40)", normalized_generated)


    def _create_struct_fixture(self) -> None:
        self.temporary_directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary_directory.cleanup)
        self.source_root = Path(self.temporary_directory.name)
        header = self.source_root / "types" / "ghidra" / "sample" / "sample.h"
        header.parent.mkdir(parents=True)
        header.write_text(
            """namespace sample_h {
using PTEST_OBJECT = sample_h::_TEST_OBJECT*;
struct _TEST_OBJECT {
    unsigned long long First; // offset 0 | verified fixture
    unsigned long long Second; // offset 8 | verified fixture
};
static_assert(sizeof(_TEST_OBJECT) == 16, "fixture size");
static_assert(offsetof(_TEST_OBJECT, First) == 0, "fixture field");
static_assert(offsetof(_TEST_OBJECT, Second) == 8, "fixture field");
}
using LPTEST_OBJECT = sample_h::PTEST_OBJECT;
""",
            encoding="utf-8",
        )

    def test_matches_verified_struct_fields_to_native_byte_offsets(self) -> None:
        self._create_struct_fixture()
        ghidra = """void FUN_1000(LPTEST_OBJECT param_1) {
    if (param_1[1].Second != 0) consume(param_1[1].First);
    consume(&param_1[1].First);
    return;
}
"""
        generated = """void_t FUN_1000(int8 param_1) {
    if (*(undefined8 *)(param_1 + 0x18) != 0) consume(*(undefined8 *)(param_1 + 0x10));
    consume(param_1 + 0x10);
    return;
}
"""

        normalized = comparator.normalize_verified_struct_pointer_accesses(
            ghidra, generated, self.source_root
        )

        self.assertIsNotNone(normalized)
        ghidra_tokens = comparator.canonicalize(normalized[0])
        generated_tokens = comparator.canonicalize(normalized[1])
        self.assertEqual(ghidra_tokens, generated_tokens)
        self.assertIn("MEM(param_1, 0x18)", normalized[0])
        self.assertIn("ADDR(param_1, 0x10)", normalized[1])

    def test_only_rewrites_offsets_proven_by_the_oracle_and_type_header(self) -> None:
        self._create_struct_fixture()
        ghidra = """void FUN_1000(LPTEST_OBJECT param_1) {
    consume(&param_1[1].First);
    consume(param_1[1].Second);
    return;
}
"""
        generated = """void_t FUN_1000(int8 param_1) {
    consume(param_1 + 0x10);
    consume(*(undefined8 *)(param_1 + 0x20));
    return;
}
"""

        normalized = comparator.normalize_verified_struct_pointer_accesses(
            ghidra, generated, self.source_root
        )

        self.assertIsNotNone(normalized)
        self.assertIn("ADDR(param_1, 0x10)", normalized[1])
        self.assertIn("*(undefined8 *)(param_1 + 0x20)", normalized[1])
        self.assertNotIn("MEM(param_1, 0x20)", normalized[1])

    def test_load_pair_applies_verified_struct_pointer_normalization(self) -> None:
        self._create_struct_fixture()
        ghidra = """void FUN_1000(LPTEST_OBJECT param_1) {
    if (param_1[1].Second != 0) consume(param_1[1].First);
    consume(&param_1[1].First);
    return;
}
"""
        generated = """void_t FUN_1000(int8 param_1) {
    if (*(undefined8 *)(param_1 + 0x18) != 0) consume(*(undefined8 *)(param_1 + 0x10));
    consume(param_1 + 0x10);
    return;
}
"""
        report_text = "## Decompiled C\n```c\n" + ghidra + "```\n"
        metadata: dict[str, object] = {}

        ghidra_tokens, generated_tokens = comparator.load_pair(
            Path("FUN_1000.md"),
            Path("FUN_1000.cpp"),
            report_text=report_text,
            source_root=self.source_root,
            generated_source_text=generated,
            precise=True,
            normalization_metadata=metadata,
        )

        self.assertEqual(metadata.get("kind"), "verified_struct_pointer_accesses")
        self.assertEqual(
            100.0,
            comparator.similarity(ghidra_tokens or [], generated_tokens or [], precise=True)[0],
        )

    def test_struct_pointer_normalizer_leaves_implicit_this_to_class_layout_path(self) -> None:
        self._create_struct_fixture()
        ghidra = """void __thiscall FUN_1000(LPTEST_OBJECT this) {
    this->First = 1;
    return;
}
"""
        generated = """void_t __thiscall FUN_1000(void) {
    *(unsigned long long *)((int8)this + 0) = 1;
    return;
}
"""

        self.assertIsNone(
            comparator.normalize_verified_struct_pointer_accesses(ghidra, generated, self.source_root)
        )

    def test_rejects_a_field_offset_that_disagrees_with_static_assertion(self) -> None:
        self._create_struct_fixture()
        header = self.source_root / "types" / "ghidra" / "sample" / "sample.h"
        header.write_text(
            header.read_text(encoding="utf-8").replace(
                "offsetof(_TEST_OBJECT, Second) == 8", "offsetof(_TEST_OBJECT, Second) == 4"
            ),
            encoding="utf-8",
        )
        comparator.cached_verified_pointer_struct_layouts.cache_clear()
        ghidra = "void FUN_1000(LPTEST_OBJECT param_1) { consume(param_1[1].Second); }"
        generated = "void FUN_1000(int8 param_1) { consume(*(undefined8 *)(param_1 + 0x18)); }"

        self.assertIsNone(
            comparator.normalize_verified_struct_pointer_accesses(ghidra, generated, self.source_root)
        )

    def test_verified_this_class_layout_resolves_integer_template_type_names(self) -> None:
        self.temporary_directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary_directory.cleanup)
        self.source_root = Path(self.temporary_directory.name)
        header = self.source_root / "types" / "ghidra" / "classdatatypes" / "types_000.h"
        header.parent.mkdir(parents=True)
        header.write_text(
            """namespace ClassDataTypes { namespace rage {
struct alignas(8) netSyncData_Static_NoBuffers_32_110_0_ {
    void *vftablePtr; // offset 0 | verified fixture
};
static_assert(sizeof(netSyncData_Static_NoBuffers_32_110_0_) == 8, "fixture size");
static_assert(offsetof(netSyncData_Static_NoBuffers_32_110_0_, vftablePtr) == 0, "fixture field");
} }
""",
            encoding="utf-8",
        )
        ghidra = """void __thiscall rage::netSyncData_Static_NoBuffers<32,110,0>::vfunction20(
    rage::netSyncData_Static_NoBuffers<32,110,0> *this) {
    *(undefined4 *)&this[0x52c].vftablePtr = 0;
    this[0x52d].vftablePtr = (rage::netSyncData_Static_NoBuffers<32,110,0>_vftable *)0x0;
    this[0x52e].vftablePtr = (rage::netSyncData_Static_NoBuffers<32,110,0>_vftable *)0x0;
    return;
}
"""
        generated = """void_t __thiscall vfunction20(void) {
    *(undefined4 *)((int8)this + 0x2960) = 0;
    *(undefined8 *)((int8)this + 0x2968) = 0;
    *(undefined8 *)((int8)this + 0x2970) = 0;
    return;
}
"""

        class_size, member_offsets = comparator.verified_this_class_layout(self.source_root, ghidra)

        self.assertEqual(8, class_size)
        ghidra_tokens = comparator.canonicalize(
            ghidra,
            this_array_stride=class_size,
            verified_this_class_member_offsets=member_offsets,
        )
        generated_tokens = comparator.canonicalize(
            generated,
            this_array_stride=class_size,
            verified_this_class_member_offsets=member_offsets,
        )
        self.assertIn("INT:10592", ghidra_tokens)
        self.assertIn("INT:10592", generated_tokens)
        self.assertEqual(ghidra_tokens, generated_tokens)
        self.assertNotEqual(
            comparator.canonicalize("void f(void) { consume((object_t *)0x8); }"),
            comparator.canonicalize("void f(void) { consume(0x8); }"),
        )

    def test_verified_class_layout_name_resolves_type_template_arguments(self) -> None:
        self.assertEqual(
            "CReplayInterface_CObject_",
            comparator.verified_class_layout_name(
                "CReplayInterface<CObject>",
                {"CReplayInterface_CObject_": 0xB28},
                {},
            ),
        )
        self.assertIsNone(
            comparator.verified_class_layout_name(
                "CReplayInterface<namespace::CObject>",
                {"CReplayInterface_CObject_": 0xB28},
                {},
            )
        )

    def test_ghidra_global_aliases_and_generated_vector_lanes_share_address_identity(self) -> None:
        oracle = comparator.canonicalize("_DAT_141873ea0 + _UNK_141873ea4")
        generated = comparator.canonicalize("DAT_141873ea0 + DAT_141873ea0._4_4_")

        self.assertEqual(oracle, generated)

    def test_ghidra_pointer_global_alias_matches_generated_symbol_at_same_address(self) -> None:
        oracle = comparator.canonicalize("void oracle(void) { consume(PTR_DAT_141ce49e8); }")
        generated = comparator.canonicalize("void generated(void) { consume(DAT_141ce49e8); }")
        different_address = comparator.canonicalize("void generated(void) { consume(DAT_141ce49f0); }")

        self.assertEqual(oracle, generated)
        self.assertNotEqual(oracle, different_address)

    def test_ghidra_fram_address_alias_matches_generated_data_symbol(self) -> None:
        oracle = comparator.canonicalize("float function(void) { return fRam00000001423b9dcc; }")
        generated = comparator.canonicalize("float function(void) { return DAT_1423b9dcc; }")

        self.assertEqual(oracle, generated)

    def test_entrypoint_symbol_is_ignored_but_body_callee_is_retained(self) -> None:
        oracle = comparator.canonicalize("void OracleApiName(void) { ImportedCall(); return; }")
        generated = comparator.canonicalize("void FUN_140000010(void) { ImportedCall(); return; }")
        different_call = comparator.canonicalize("void FUN_140000010(void) { OtherCall(); return; }")

        self.assertEqual(oracle, generated)
        self.assertNotEqual(oracle, different_call)

    def test_canonical_imported_pointer_identity_and_dotted_header_namespace_match(self) -> None:
        oracle = "void function(PVOID param_1) { RtlUnwindEx(param_1); return; }"
        generated = (
            "void_t function(winnt.h::PVOID param_1) { "
            "type.pdb.primitive.void_pointer local_0; RtlUnwindEx(param_1); return; }"
        )

        oracle_tokens = comparator.canonicalize(oracle)
        generated_tokens = comparator.canonicalize(generated)

        self.assertIn("PVOID", generated_tokens)
        self.assertNotIn("winnt", generated_tokens)
        self.assertNotIn("type", generated_tokens)
        self.assertNotEqual(oracle_tokens, generated_tokens, "The extra local declaration remains meaningful input")
        self.assertEqual(
            comparator.canonicalize("void function(PVOID param_1) { return; }"),
            comparator.canonicalize("void function(winnt.h::PVOID param_1) { return; }"),
        )

    def test_known_pointer_array_access_matches_ghidra_this_byte_offset(self) -> None:
        ghidra = """void __thiscall function(void *this) {
    *(NmRsEffectorInputWrapper_vftable **)((longlong)this + 0x618) =
        &ART::NmRsEffectorInputWrapper::vftable;
}
"""
        generated = """void function(undefined8 *param_1) {
    param_1[0xc3] = 0x1419c7b78;
}
"""

        ghidra_tokens = comparator.canonicalize(ghidra)
        generated_tokens = comparator.canonicalize(generated)
        ghidra_lhs = ghidra_tokens[ghidra_tokens.index("{") + 1 : ghidra_tokens.index("=")]
        generated_lhs = generated_tokens[generated_tokens.index("{") + 1 : generated_tokens.index("=")]

        self.assertEqual(["MEM", "(", "ARG0", ",", "INT:1560", ")"], ghidra_lhs)
        self.assertEqual(ghidra_lhs, generated_lhs)

    def test_pointer_array_normalization_requires_static_index_and_known_element_width(self) -> None:
        source = """void function(undefined8 *param_1, void *param_2, int index) {
    param_1[3] = 1;
    param_1[index] = 2;
    param_2[3] = 3;
}
"""

        normalized = comparator.normalize_pointer_parameter_array_accesses(source)

        self.assertIn("MEM(param_1, 0x18) = 1", normalized)
        self.assertIn("param_1[index] = 2", normalized)
        self.assertIn("param_2[3] = 3", normalized)

    def test_verified_zero_fill_matches_scalar_and_vector_store_widths(self) -> None:
        ghidra = """undefined8 * FUN_140000000(undefined8 *param_1) {
    param_1[0] = 0;
    param_1[1] = 0;
    param_1[2] = 0;
    return param_1;
}
"""
        generated = """undefined1 (*) [16] FUN_140000000(undefined1 (*param_1) [16]) {
    *param_1 = ZEXT816(0);
    *(undefined8 *)param_1[1] = 0;
    return param_1;
}
"""

        normalized = comparator.normalize_verified_contiguous_zero_fill_pair(ghidra, generated)

        self.assertIsNotNone(normalized)
        assert normalized is not None
        left = comparator.canonicalize(normalized[0])
        right = comparator.canonicalize(normalized[1])
        self.assertEqual(left, right)
        self.assertEqual(100.0, comparator.similarity(left, right, precise=True)[0])

    def test_zero_fill_normalization_rejects_gaps_and_nonzero_effects(self) -> None:
        ghidra = """undefined8 * function(undefined8 *param_1) {
    param_1[0] = 0;
    param_1[2] = 0;
    return param_1;
}
"""
        generated_gap = """undefined8 * function(undefined8 *param_1) {
    param_1[0] = 0;
    param_1[2] = 0;
    return param_1;
}
"""
        generated_nonzero = """undefined8 * function(undefined8 *param_1) {
    param_1[0] = 0;
    param_1[1] = 1;
    return param_1;
}
"""

        self.assertIsNone(comparator.normalize_verified_contiguous_zero_fill_pair(ghidra, generated_gap))
        self.assertIsNone(comparator.normalize_verified_contiguous_zero_fill_pair(ghidra, generated_nonzero))

    def test_verified_constant_address_return_matches_named_global(self) -> None:
        report = """## Low p-code
- **Original instructions:** `2`

### `0x140914E88` `LEA RAX,[0x141c907f0]`

```text
RAX = COPY(0x141C907F0:8)
```

### `0x140914E8F` `RET`
"""
        ghidra = """TypeDescriptor * __thiscall vfunction4(void) {
    return &.P6APEAXAEAVfwGrassInstanceListDef@rage@@@Z::RTTI_Type_Descriptor;
}
"""
        generated = """ehdata_h::TypeDescriptor* __thiscall vfunction4(void) {
    return (ehdata_h::TypeDescriptor*)0x141c907f0;
}
"""

        normalized = comparator.normalize_verified_constant_address_return_pair(report, ghidra, generated)

        self.assertIsNotNone(normalized)
        assert normalized is not None
        left = comparator.canonicalize(normalized[0])
        right = comparator.canonicalize(normalized[1])
        self.assertEqual(left, right)
        self.assertEqual(100.0, comparator.similarity(left, right, precise=True)[0])

    def test_constant_address_return_normalization_requires_exact_pcode_target(self) -> None:
        report = """## Low p-code
- **Original instructions:** `2`
### `0x140000000` `LEA RAX,[0x141000000]`
RAX = COPY(0x141000000:8)
### `0x140000007` `RET`
"""
        ghidra = "TypeDescriptor* f(void) { return &global_symbol; }"
        generated = "TypeDescriptor* f(void) { return (TypeDescriptor*)0x141000008; }"

        self.assertIsNone(comparator.normalize_verified_constant_address_return_pair(report, ghidra, generated))

    def test_split_qword_field_return_matches_verified_qword_load(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            source_root = Path(temporary_directory)
            class_data_root = source_root / "types" / "ghidra" / "classdatatypes"
            class_data_root.mkdir(parents=True)
            (class_data_root / "types_000.h").write_text(
                "struct CScriptEntityExtension_data {\n"
                "    std::uint8_t recode_padding[72]; // offset 0 | layout fixture\n"
                "    undefined4 offset_0x48; // offset 72 | fixture\n"
                "    undefined4 offset_0x4c; // offset 76 | fixture\n"
                "};\n"
                'static_assert(sizeof(CScriptEntityExtension_data) == 80, "fixture size");\n'
                'static_assert(offsetof(CScriptEntityExtension_data, offset_0x48) == 72, "fixture field");\n'
                'static_assert(offsetof(CScriptEntityExtension_data, offset_0x4c) == 76, "fixture field");\n'
                "struct CScriptEntityExtension {\n"
                "    void *vftable0; // offset 0 | fixture\n"
                "    void *vftable1; // offset 8 | fixture\n"
                "    CScriptEntityExtension_data CScriptEntityExtension_data; // offset 16 | fixture\n"
                "};\n"
                'static_assert(sizeof(CScriptEntityExtension) == 96, "fixture size");\n'
                'static_assert(offsetof(CScriptEntityExtension, vftable0) == 0, "fixture field");\n'
                'static_assert(offsetof(CScriptEntityExtension, vftable1) == 8, "fixture field");\n'
                'static_assert(offsetof(CScriptEntityExtension, CScriptEntityExtension_data) == 16, "fixture field");\n',
                encoding="utf-8",
            )
            comparator.cached_verified_type_layouts.cache_clear()
            comparator.cached_verified_class_data_members_by_type.cache_clear()
            self.addCleanup(comparator.cached_verified_type_layouts.cache_clear)
            self.addCleanup(comparator.cached_verified_class_data_members_by_type.cache_clear)
            ghidra = """undefined8 __thiscall CScriptEntityExtension::vfunction15(CScriptEntityExtension *this) {
    undefined8 uVar1;
    uVar1._0_4_ = (this->CScriptEntityExtension_data).offset_0x48;
    uVar1._4_4_ = (this->CScriptEntityExtension_data).offset_0x4c;
    return uVar1;
}
"""
            generated = """undefined8 __thiscall vfunction15(void) {
    return *(undefined8 *)((int8)this + 0x58);
}
"""
            report = """## Low p-code
- **Original instructions:** `2`

### `0x1000` `MOV RAX,qword ptr [RCX + 0x58]`

```text
unique_1000:8 = INT_ADD(RCX, 0x58:8)
unique_2000:8 = LOAD(0x1B1:4, unique_1000:8)
RAX = COPY(unique_2000:8)
```

### `0x1004` `RET`

## Decompiled C

```c
""" + ghidra + "```\n"
            generated_path = source_root / "functions" / "FUN_1000" / "FUN_1000.cpp"
            generated_path.parent.mkdir(parents=True)
            generated_path.write_text(generated, encoding="utf-8")
            report_path = source_root / "FUN_1000.md"
            report_path.write_text(report, encoding="utf-8")
            metadata: dict[str, object] = {}

            ghidra_tokens, generated_tokens = comparator.load_pair(
                report_path,
                generated_path,
                report_text=report,
                source_root=source_root,
                generated_source_text=generated,
                precise=True,
                normalization_metadata=metadata,
            )

        self.assertEqual("verified_split_qword_field_return", metadata.get("kind"))
        self.assertEqual(100.0, comparator.similarity(ghidra_tokens or [], generated_tokens or [], precise=True)[0])

    def test_split_qword_field_return_rejects_unverified_ranges(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            source_root = Path(temporary_directory)
            class_data_root = source_root / "types" / "ghidra" / "classdatatypes"
            class_data_root.mkdir(parents=True)
            (class_data_root / "types_000.h").write_text(
                "struct CScriptEntityExtension_data {\n"
                "    std::uint8_t recode_padding[72]; // offset 0 | layout fixture\n"
                "    undefined4 offset_0x48; // offset 72 | fixture\n"
                "    undefined4 offset_0x4c; // offset 76 | fixture\n"
                "};\n"
                'static_assert(sizeof(CScriptEntityExtension_data) == 80, "fixture size");\n'
                'static_assert(offsetof(CScriptEntityExtension_data, offset_0x48) == 72, "fixture field");\n'
                'static_assert(offsetof(CScriptEntityExtension_data, offset_0x4c) == 76, "fixture field");\n'
                "struct CScriptEntityExtension {\n"
                "    void *vftable0; // offset 0 | fixture\n"
                "    void *vftable1; // offset 8 | fixture\n"
                "    CScriptEntityExtension_data CScriptEntityExtension_data; // offset 16 | fixture\n"
                "};\n"
                'static_assert(sizeof(CScriptEntityExtension) == 96, "fixture size");\n'
                'static_assert(offsetof(CScriptEntityExtension, vftable0) == 0, "fixture field");\n'
                'static_assert(offsetof(CScriptEntityExtension, vftable1) == 8, "fixture field");\n'
                'static_assert(offsetof(CScriptEntityExtension, CScriptEntityExtension_data) == 16, "fixture field");\n',
                encoding="utf-8",
            )
            comparator.cached_verified_type_layouts.cache_clear()
            comparator.cached_verified_class_data_members_by_type.cache_clear()
            self.addCleanup(comparator.cached_verified_type_layouts.cache_clear)
            self.addCleanup(comparator.cached_verified_class_data_members_by_type.cache_clear)
            ghidra = """undefined8 __thiscall CScriptEntityExtension::vfunction15(CScriptEntityExtension *this) {
    undefined8 uVar1;
    uVar1._0_4_ = (this->CScriptEntityExtension_data).offset_0x48;
    uVar1._4_4_ = (this->CScriptEntityExtension_data).offset_0x4c;
    return uVar1;
}
"""
            generated = """undefined8 __thiscall vfunction15(void) {
    return *(undefined8 *)((int8)this + 0x58);
}
"""
            report = """## Low p-code
- **Original instructions:** `2`

### `0x1000` `MOV RAX,qword ptr [RCX + 0x60]`

```text
unique_1000:8 = INT_ADD(RCX, 0x60:8)
unique_2000:8 = LOAD(0x1B1:4, unique_1000:8)
RAX = COPY(unique_2000:8)
```

### `0x1004` `RET`
"""

        self.assertIsNone(
            comparator.normalize_verified_split_qword_field_return_pair(
                report, ghidra, generated, source_root
            )
        )

    def test_nested_pointer_to_array_declarator_keeps_all_parameters(self) -> None:
        signature = (
            "void FUN_140000000(undefined8 param_1,undefined1 (*param_2) [16],"
            "float *param_3)"
        )

        self.assertEqual(
            ["param_1", "param_2", "param_3"],
            comparator.parameter_names(signature),
        )
        self.assertEqual(
            ["undefined8 param_1", "undefined1 (*param_2) [16]", "float *param_3"],
            comparator.parameter_chunks(signature),
        )

    def test_nested_pointer_to_array_arguments_normalize_by_position(self) -> None:
        ghidra = """void test(undefined8 param_1, undefined1 (*param_2) [16]) {
    param_1 = param_2[0];
}
"""
        generated = """void test(undefined8 arg_0, undefined1 (*arg_1) [16]) {
    arg_0 = arg_1[0];
}
"""

        self.assertEqual(
            comparator.canonicalize(ghidra),
            comparator.canonicalize(generated),
        )

    def test_generated_address_fallback_matches_ghidra_function_name(self) -> None:
        """A generated address-based callee name and Ghidra's FUN_<address> denote one target."""
        ghidra = "void FUN_140000000(void) { FUN_140001000(); return; }"
        generated = "void_t FUN_140000000(void) { func_0x000140001000(); return; }"

        self.assertEqual(comparator.canonicalize(ghidra), comparator.canonicalize(generated))

    def test_signed_zero_branch_swap_requires_matching_eax_flag_evidence(self) -> None:
        """Complementary signed-zero guards with terminal return bodies can be compared in one branch order."""
        ghidra = """void FUN_140000000(void) {
    undefined8 in_RAX;
    if (-1 < in_RAX) {
        FUN_140001000();
        return;
    }
    FUN_140002000();
    return;
}
"""
        generated = """void_t FUN_140000000(void) {
    int4 in_RAX;
    if (in_RAX < 0) {
        func_0x000140002000();
        return;
    }
    func_0x000140001000();
    return;
}
"""
        raw_report = "### `0x140000000` `TEST EAX,EAX`\n### `0x140000002` `JS 0x140000010`"

        normalized = comparator.normalize_signed_zero_return_branch_pair(ghidra, generated, raw_report)
        self.assertIsNotNone(normalized)
        assert normalized is not None
        left = comparator.canonicalize(normalized[0])
        right = comparator.canonicalize(normalized[1])
        self.assertEqual(left, right)
        self.assertEqual(100.0, comparator.similarity(left, right, precise=True)[0])
        self.assertIsNone(
            comparator.normalize_signed_zero_return_branch_pair(ghidra, generated, "no raw branch evidence")
        )

    def test_fast_shingles_resist_repeated_token_autojunk_pathology(self) -> None:
        left = ["float", "LOCAL_0", "=", "param_1", "+", "1", ";"] * 100
        right = left.copy()
        right[4] = "-"

        fast_score = comparator.similarity(left, right)[0]
        precise_score = comparator.similarity(left, right, precise=True)[0]
        old_autojunk_score = comparator.difflib.SequenceMatcher(None, left, right, autojunk=True).ratio() * 100.0

        self.assertLess(old_autojunk_score, 1.0)
        self.assertGreater(fast_score, 99.0)
        self.assertAlmostEqual(fast_score, precise_score, delta=1.0)

    def test_text_diff_keeps_repeated_tokens_as_valid_alignment_anchors(self) -> None:
        left = ["LOCAL"] * 300 + ["+"] + ["LOCAL"] * 300
        right = left.copy()
        right[300] = "-"

        differences = comparator.text_diff(left, right)

        self.assertEqual(1, len(differences))
        self.assertEqual("replace", differences[0]["kind"])
        self.assertEqual("+", differences[0]["ghidra"])
        self.assertEqual("-", differences[0]["generated"])

    def test_zero_diff_limit_returns_no_blocks(self) -> None:
        self.assertEqual([], comparator.text_diff(["return", ";"], ["halt_missing", "(", ")"], max_blocks=0))


class VerifiedRootThisFieldNormalizationTest(unittest.TestCase):
    ghidra = """void __thiscall Sample::vfunction2(Sample *this) {
    *(undefined2 *)&this->field_0x44 = 0;
    consume(&this->offset_0x90);
    consume(&this[-1].field_0x6d0);
}
"""
    generated = """void_t __thiscall vfunction2(void) {
    *(undefined2 *)((int8)this + 0x44) = 0;
    consume((int8)this + 0x98);
    consume((int8)this + -0x18);
}
"""
    report_text = """## Low p-code
### `0x1000` `MOV word ptr [RBX + 0x44],AX`
### `0x1004` `LEA RCX,[RBX + 0x98]`
### `0x1008` `LEA RCX,[RBX + -0x18]`
"""

    def setUp(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.source_root = Path(temporary.name)
        class_data = self.source_root / "types" / "ghidra" / "classdatatypes"
        class_data.mkdir(parents=True)
        (class_data / "types_001.h").write_text(
            "struct Sample {\n"
            "    void *vftablePtr; // offset 0 | fixture\n"
            "    undefined8 offset_0x90; // offset 152 | fixture\n"
            "};\n"
            'static_assert(sizeof(Sample) == 1768, "class size");\n'
            'static_assert(offsetof(Sample, vftablePtr) == 0, "vtable offset");\n'
            'static_assert(offsetof(Sample, offset_0x90) == 152, "field 90");\n',
            encoding="utf-8",
        )

    def test_root_class_fields_and_signed_array_addresses_match_asserted_byte_offsets(self) -> None:
        stride, _ = comparator.verified_this_class_layout(self.source_root, self.ghidra)
        offsets = comparator.verified_this_root_member_offsets(self.source_root, self.ghidra)

        self.assertEqual(stride, 1768)
        self.assertEqual(offsets["offset_0x90"], 0x98)
        evidence_offsets = comparator.verified_direct_this_field_offsets(
            self.ghidra, self.generated, self.report_text, stride
        )
        self.assertEqual(evidence_offsets, {"field_0x44": 0x44, "field_0x6d0": 0x6D0})
        offsets.update(evidence_offsets)

        oracle = comparator.normalize_this_memory_accesses(
            self.ghidra, stride, verified_this_class_member_offsets=offsets
        )
        generated = comparator.normalize_this_memory_accesses(
            self.generated, stride, verified_this_class_member_offsets=offsets
        )

        self.assertEqual(comparator.canonicalize(oracle), comparator.canonicalize(generated))
        self.assertIn("MEM(this, 0x44) = 0", oracle)
        self.assertIn("PTR(this, 0x98)", oracle)
        self.assertIn("PTR(this, -0x18)", oracle)

    def test_direct_root_field_names_remain_unmodified_without_verified_offsets(self) -> None:
        source = "void f(Sample *this) { consume(&this->offset_0x90); }"

        self.assertEqual(source, comparator.normalize_this_memory_accesses(source))

    def test_direct_field_name_requires_matching_pcode_and_generated_offsets(self) -> None:
        mismatched_generated = self.generated.replace("this + 0x44", "this + 0x48")

        verified = comparator.verified_direct_this_field_offsets(
            self.ghidra, mismatched_generated, self.report_text, 1768
        )

        self.assertNotIn("field_0x44", verified)


class VerifiedFunctionPointerArgumentNormalizationTest(unittest.TestCase):
    def test_low_pcode_lea_proves_function_symbol_for_generated_literal_argument(self) -> None:
        ghidra = "void caller(void) { FUN_100000000(&local_10, FUN_100123456); return; }"
        generated = "void caller(void) { FUN_100000000(&local_10, 0x100123456); return; }"
        report = """## Low p-code
- **Original instructions:** `2`
### `0x100` `LEA RDX,[0x100123456]`
### `0x105` `CALL 0x100000000`
"""

        normalized = comparator.normalize_verified_function_pointer_constants(ghidra, generated, report)

        self.assertIsNotNone(normalized)
        self.assertIn("FUN_100123456", normalized or "")
        self.assertNotIn("0x100123456", normalized or "")

    def test_function_pointer_literal_requires_complete_lea_evidence(self) -> None:
        ghidra = "void caller(void) { FUN_100000000(FUN_100123456); return; }"
        generated = "void caller(void) { FUN_100000000(0x100123456); return; }"
        report = """## Low p-code
- **Original instructions:** `2`
### `0x100` `MOV RDX,0x100123456`
### `0x105` `CALL 0x100000000`
"""

        self.assertIsNone(
            comparator.normalize_verified_function_pointer_constants(ghidra, generated, report)
        )


class VerifiedVirtualCallSlotNormalizationTest(unittest.TestCase):
    def test_indirect_this_calls_match_named_oracle_slots_in_instruction_order(self) -> None:
        ghidra = """void FUN_140000000(void *this, void *param_1) {
    int4 local_0;
    local_0 = (*this->vftablePtr->vfunction4)();
    (*this->vftablePtr->vfunction27)(this);
}
"""
        generated = """void FUN_140000000(void *this, void *param_1) {
    int4 local_0;
    local_0 = (**(code **)(*(int8 *)this + 0xc0))();
    (**(code **)(*(int8 *)this + 0xd0))(this);
}
"""
        report = """### `0x140000000` `CALL qword ptr [RAX + 0xc0]`
### `0x140000010` `CALL qword ptr [RAX + 0xd0]`
"""

        normalized = comparator.normalize_verified_virtual_call_slot_aliases(ghidra, generated, report)

        self.assertIsNotNone(normalized)
        assert normalized is not None
        self.assertIn("(*this->vftablePtr->vfunction4)()", normalized[1])
        self.assertIn("(*this->vftablePtr->vfunction27)(this)", normalized[1])

    def test_virtual_call_alias_rejects_slot_and_argument_mismatches(self) -> None:
        ghidra = "void f(void *this) { (*this->vftablePtr->vfunction4)(); }"
        report = "### `0x140000000` `CALL qword ptr [RAX + 0xc0]`"
        wrong_slot = "void f(void *this) { (**(code **)(*(int8 *)this + 0xd0))(); }"
        wrong_arguments = "void f(void *this) { (**(code **)(*(int8 *)this + 0xc0))(this); }"

        self.assertIsNone(comparator.normalize_verified_virtual_call_slot_aliases(ghidra, wrong_slot, report))
        self.assertIsNone(comparator.normalize_verified_virtual_call_slot_aliases(ghidra, wrong_arguments, report))


class VerifiedGlobalVtableCallNormalizationTest(unittest.TestCase):
    ghidra = """void FUN_140000000(undefined4 param_1) {
    (**(code **)(PTR_vftable_140001000 + 0x10))(&PTR_vftable_140001000, param_1);
    return;
}
"""
    generated = """void FUN_140000000(undefined4 param_1) {
    rage::strStreamingAllocator::vfunction3((rage::strStreamingAllocator *)0x140001000, param_1);
    return;
}
"""
    report = """### `0x140000000` `MOV RAX,qword ptr [0x140001000]`
### `0x140000005` `LEA RCX,[0x140001000]`
### `0x14000000C` `JMP qword ptr [RAX + 0x10]`
"""

    def make_source_root(self) -> Path:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        source_root = Path(temporary.name)
        type_directory = source_root / "types" / "ghidra" / "classdatatypes"
        type_directory.mkdir(parents=True)
        (type_directory / "types_001.h").write_text(
            """struct alignas(8) strStreamingAllocator_vftable {
    void_t (__thiscall *vfunction1)(void_t *this); // offset 0 | virtual function #1
    void_t (__thiscall *vfunction2)(void_t *this); // offset 8 | virtual function #2
    void_t (__thiscall *vfunction3)(void_t *this); // offset 16 | virtual function #3
    void_t (__thiscall *vfunction4)(void_t *this); // offset 24 | virtual function #4
};
static_assert(offsetof(strStreamingAllocator_vftable, vfunction1) == 0, "field offset");
static_assert(offsetof(strStreamingAllocator_vftable, vfunction2) == 8, "field offset");
static_assert(offsetof(strStreamingAllocator_vftable, vfunction3) == 16, "field offset");
static_assert(offsetof(strStreamingAllocator_vftable, vfunction4) == 24, "field offset");
""",
            encoding="utf-8",
        )
        return source_root

    def test_static_typed_call_matches_raw_oracle_dispatch_only_at_asserted_slot(self) -> None:
        source_root = self.make_source_root()
        slots = comparator.cached_verified_type_layouts(str(source_root.resolve()))[1]
        self.assertEqual(slots.get(("strStreamingAllocator_vftable", "vfunction3")), 16)

        normalized = comparator.normalize_verified_global_vtable_call_aliases(
            self.ghidra, self.generated, self.report, source_root
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        left, right = map(comparator.canonicalize, normalized)
        self.assertEqual(left, right)
        self.assertIn("verified_vcall_0x140001000_slot_0x10", normalized[0])

    def test_unrecovered_void_signature_preserves_untouched_tail_register_arguments(self) -> None:
        source_root = self.make_source_root()
        generated = """void FUN_140000000(void) {
    longlong in_RDX;
    undefined8 in_R8;
    uint in_R9;
    rage::strStreamingAllocator::vfunction3(
        (rage::strStreamingAllocator *)0x140001000, in_RDX, in_R8, in_R9);
    return;
}
"""

        normalized = comparator.normalize_verified_global_vtable_call_aliases(
            """void FUN_140000000(void) {
    (**(code **)(PTR_vftable_140001000 + 0x10))(&PTR_vftable_140001000);
    return;
}
""",
            generated,
            self.report,
            source_root,
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        self.assertIn("preserved_incoming_RDX, preserved_incoming_R8, preserved_incoming_R9", normalized[0])
        self.assertIn("preserved_incoming_RDX, preserved_incoming_R8, preserved_incoming_R9", normalized[1])
        self.assertIsNone(
            comparator.normalize_verified_global_vtable_call_aliases(
                """void FUN_140000000(void) {
    (**(code **)(PTR_vftable_140001000 + 0x10))(&PTR_vftable_140001000);
    return;
}
""",
                generated.replace("in_RDX, in_R8, in_R9", "in_R8, in_RDX, in_R9"),
                self.report,
                source_root,
            )
        )

    def test_global_vtable_alias_rejects_unproven_slot_address_and_argument_shape(self) -> None:
        source_root = self.make_source_root()
        wrong_slot_report = self.report.replace("+ 0x10", "+ 0x18").replace("+ 0x10]", "+ 0x18]")
        wrong_address = self.generated.replace("0x140001000", "0x140002000")
        wrong_arguments = self.generated.replace("param_1);", "param_1, 1);")

        self.assertIsNone(
            comparator.normalize_verified_global_vtable_call_aliases(
                self.ghidra, self.generated, wrong_slot_report, source_root
            )
        )
        self.assertIsNone(
            comparator.normalize_verified_global_vtable_call_aliases(
                self.ghidra, wrong_address, self.report, source_root
            )
        )
        self.assertIsNone(
            comparator.normalize_verified_global_vtable_call_aliases(
                self.ghidra, wrong_arguments, self.report, source_root
            )
        )
        self.assertIsNone(
            comparator.normalize_verified_global_vtable_call_aliases(
                self.ghidra, self.generated, self.report, None
            )
        )


class ComplementaryTerminalCallBranchNormalizationTest(unittest.TestCase):
    def test_inverted_equality_guard_with_swapped_return_calls_is_equivalent(self) -> None:
        ghidra = """void FUN_140000000(void) {
    longlong unaff_RBP;
    if (*(longlong *)(unaff_RBP + -0x70) !=
        *(longlong *)(unaff_RBP + -0x70) + (ulonglong)*(ushort *)(unaff_RBP + -0x68) * 8) {
        FUN_140001000();
        return;
    }
    FUN_140002000();
    return;
}
"""
        generated = """void_t FUN_140000000(void) {
    int8 unaff_RBP;
    if (*(int8 *)(unaff_RBP + -0x70) ==
        *(int8 *)(unaff_RBP + -0x70) + (uint8)*(uint2 *)(unaff_RBP + -0x68) * 8) {
        func_0x000140002000();
        return;
    }
    func_0x000140001000();
    return;
}
"""

        normalized = comparator.normalize_complementary_terminal_call_branches(ghidra, generated)

        self.assertIsNotNone(normalized)
        assert normalized is not None
        left, right = map(comparator.canonicalize, normalized)
        self.assertEqual(left, right)
        self.assertEqual(100.0, comparator.similarity(left, right, precise=True)[0])

    def test_logical_conjunction_is_not_treated_as_a_complementary_guard(self) -> None:
        ghidra = "void function(void) { if (left != right && enabled) { FUN_1(); return; } FUN_2(); return; }"
        generated = "void function(void) { if (left == right && enabled) { FUN_2(); return; } FUN_1(); return; }"

        self.assertIsNone(comparator.normalize_complementary_terminal_call_branches(ghidra, generated))

    def test_bitwise_condition_is_not_reassociated_as_a_boolean_complement(self) -> None:
        ghidra = "void function(void) { if ((left != right) & mask) { FUN_1(); return; } FUN_2(); return; }"
        generated = "void function(void) { if ((left == right) & mask) { FUN_2(); return; } FUN_1(); return; }"

        self.assertIsNone(comparator.normalize_complementary_terminal_call_branches(ghidra, generated))

    def test_extra_branch_side_effect_disables_the_rewrite(self) -> None:
        ghidra = "void function(void) { if (left != right) { state = 1; FUN_1(); return; } FUN_2(); return; }"
        generated = "void function(void) { if (left == right) { FUN_2(); return; } FUN_1(); return; }"

        self.assertIsNone(comparator.normalize_complementary_terminal_call_branches(ghidra, generated))


class VerifiedLocalThunkCallAliasTest(unittest.TestCase):
    def test_address_fallback_matches_a_reported_one_instruction_thunk_target(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            source_root = root / "source"
            report_root = root / "reports"
            helper_source = source_root / "functions" / "FUN_140000010" / "FUN_140000010.cpp"
            helper_report = report_root / "FUN_140000010.md"
            helper_source.parent.mkdir(parents=True)
            report_root.mkdir(parents=True)
            helper_source.write_text(
                "void_t FUN_140000010(void) { FUN_140000020(); return; }\n", encoding="utf-8"
            )
            helper_report.write_text(
                """# Function `thunk_FUN_140000020` at `0x140000010`

- **Body address count:** `4`
- **Thunk:** `true`

## Low p-code

- **Original instructions:** `1`

### `0x140000010` `JMP 0x140000020`

```text
BRANCH ram[0x140000020]:8
```

## Decompiled C

```c
void thunk_FUN_140000020(void) { FUN_140000020(); return; }
```
""",
                encoding="utf-8",
            )
            ghidra = "void FUN_140000001(void) { thunk_FUN_140000020(); return; }"
            generated = "void_t FUN_140000001(void) { func_0x000140000010(); return; }"

            normalized = comparator.normalize_verified_local_thunk_call_aliases(
                ghidra, generated, report_root / "FUN_140000001.md", source_root
            )

            self.assertIsNotNone(normalized)
            assert normalized is not None
            left, right = map(comparator.canonicalize, normalized)
            self.assertEqual(left, right)
            self.assertEqual(100.0, comparator.similarity(left, right, precise=True)[0])

    def test_non_forwarding_address_fallback_is_not_rewritten(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            source_root = root / "source"
            report_root = root / "reports"
            helper_source = source_root / "functions" / "FUN_140000010" / "FUN_140000010.cpp"
            helper_report = report_root / "FUN_140000010.md"
            helper_source.parent.mkdir(parents=True)
            report_root.mkdir(parents=True)
            helper_source.write_text(
                "void_t FUN_140000010(void) { FUN_140000030(); return; }\n", encoding="utf-8"
            )
            helper_report.write_text(
                """# Function `thunk_FUN_140000020` at `0x140000010`
- **Thunk:** `true`
## Low p-code
- **Original instructions:** `1`
### `0x140000010` `JMP 0x140000020`
## Decompiled C
```c
void thunk_FUN_140000020(void) { FUN_140000020(); return; }
```
""",
                encoding="utf-8",
            )

            self.assertIsNone(
                comparator.normalize_verified_local_thunk_call_aliases(
                    "void function(void) { thunk_FUN_140000020(); return; }",
                    "void function(void) { func_0x000140000010(); return; }",
                    report_root / "caller.md",
                    source_root,
                )
            )


class VerifiedImportedThunkCallNormalizationTest(unittest.TestCase):
    @staticmethod
    def create_case(root: Path, helper_source: str) -> tuple[Path, Path, str, str, str]:
        source_root = root / "source"
        report_root = root / "reports"
        helper_source_path = source_root / "functions" / "FUN_140000010" / "FUN_140000010.cpp"
        helper_report_path = report_root / "FUN_140000010.md"
        caller_report_path = report_root / "FUN_140000001.md"
        helper_source_path.parent.mkdir(parents=True)
        report_root.mkdir(parents=True)
        helper_source_path.write_text(helper_source, encoding="utf-8")
        helper_report_path.write_text(
            """# Function `RtlUnwindEx` at `0x140000010`
- **Function kind:** `thunk`
- **Thunk:** `true`
## Low p-code
- **Original instructions:** `1`
### `0x140000010` `JMP qword ptr [0x140001000]`
```text
BRANCHIND(ram[0x140001000]:8)
```
""",
            encoding="utf-8",
        )
        caller_report_text = """# Function `function` at `0x140000001`
## Call relationships
### Functions called
- [FUN_140000010.md](FUN_140000010.md) — `RtlUnwindEx` at `0x140000010`
### Calling functions
- None
"""
        caller_report_path.write_text(caller_report_text, encoding="utf-8")
        ghidra_source = "void function(void *param_1, void *param_2) { RtlUnwindEx(param_1, param_2); return; }"
        generated_source = "void_t function(void *param_1, void *param_2) { FUN_140000010(param_1, param_2); return; }"
        return source_root, caller_report_path, caller_report_text, ghidra_source, generated_source

    def test_expands_only_exact_generated_forwarder_to_reported_imported_thunk(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            helper = (
                "void_t FUN_140000010(void *param_1, void *param_2) { "
                "RtlUnwindEx(param_1, param_2); return; }"
            )
            source_root, report_path, report_text, ghidra, generated = self.create_case(root, helper)

            normalized = comparator.normalize_verified_import_thunk_call_pair(
                ghidra, generated, report_text, report_path, source_root
            )

            self.assertIsNotNone(normalized)
            assert normalized is not None
            left, right = map(comparator.canonicalize, normalized)
            self.assertEqual(left, right)
            self.assertEqual(100.0, comparator.similarity(left, right, precise=True)[0])

    def test_expands_address_case_variant_when_caller_has_several_local_callees(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            helper = (
                "void_t FUN_140000010(void *param_1, void *param_2) { "
                "RtlUnwindEx(param_1, param_2); return; }"
            )
            source_root, report_path, report_text, ghidra, generated = self.create_case(root, helper)
            additional_callees = "\n".join(
                f"- [FUN_1400000{address}.md](FUN_1400000{address}.md) — helper at `0x1400000{address}`"
                for address in ("11", "12", "13", "14")
            )
            report_text = report_text.replace("### Calling functions", additional_callees + "\n### Calling functions")
            report_path.write_text(report_text, encoding="utf-8")
            generated = generated.replace("FUN_140000010", "FUN_140000010".lower())

            normalized = comparator.normalize_verified_import_thunk_call_pair(
                ghidra, generated, report_text, report_path, source_root
            )

            self.assertIsNotNone(normalized)
            assert normalized is not None
            left, right = map(comparator.canonicalize, normalized)
            self.assertEqual(left, right)

    def test_counts_parenthesized_pointer_expression_as_one_call_argument(self) -> None:
        source = (
            "void caller(void *param_1) { "
            "FUN_1415d9864((winnt.h::PVOID)((int8)param_1 + 0x3528)); return; }"
        )

        self.assertEqual(1, comparator.direct_call_argument_count(source, "FUN_1415D9864"))

    def test_rejects_thunk_body_that_changes_arguments_or_has_extra_effects(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            helper = (
                "void_t FUN_140000010(void *param_1, void *param_2) { "
                "global_state = 1; RtlUnwindEx(param_1, param_2); return; }"
            )
            source_root, report_path, report_text, ghidra, generated = self.create_case(root, helper)

            normalized = comparator.normalize_verified_import_thunk_call_pair(
                ghidra, generated, report_text, report_path, source_root
            )

            self.assertIsNone(normalized)

    def test_rejects_when_oracle_and_generated_call_arity_disagree(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            helper = (
                "void_t FUN_140000010(void *param_1, void *param_2) { "
                "RtlUnwindEx(param_1, param_2); return; }"
            )
            source_root, report_path, report_text, ghidra, generated = self.create_case(root, helper)

            normalized = comparator.normalize_verified_import_thunk_call_pair(
                ghidra.replace("RtlUnwindEx(param_1, param_2)", "RtlUnwindEx(param_1)"),
                generated,
                report_text,
                report_path,
                source_root,
            )

            self.assertIsNone(normalized)


class VerifiedConditionalVectorCopyNormalizationTest(unittest.TestCase):
    ghidra = """undefined4 * __thiscall FUN_140000000(Test *this, undefined4 *param_1) {
    longlong lVar1;
    undefined4 *puVar2;
    undefined4 uVar3;
    undefined4 uVar4;
    undefined4 uVar5;
    undefined4 uVar6;
    lVar1 = (*this->vftablePtr->vfunction4)();
    if (lVar1 == 0) {
        puVar2 = (*this->vftablePtr->vfunction27)(this);
        uVar3 = *puVar2;
        uVar4 = puVar2[1];
        uVar5 = puVar2[2];
        uVar6 = puVar2[3];
    }
    else {
        uVar3 = *(undefined4 *)(lVar1 + 0x90);
        uVar4 = *(undefined4 *)(lVar1 + 0x94);
        uVar5 = *(undefined4 *)(lVar1 + 0x98);
        uVar6 = *(undefined4 *)(lVar1 + 0x9c);
    }
    *param_1 = uVar3;
    param_1[1] = uVar4;
    param_1[2] = uVar5;
    param_1[3] = uVar6;
    return param_1;
}
"""
    generated = """undefined4 * __thiscall FUN_140000000(undefined4 *param_1) {
    int8 iVar1;
    undefined1 (*paxVar2)[16];
    undefined4 xVar3;
    undefined4 xVar4;
    undefined4 xVar5;
    undefined4 xVar6;
    undefined1 axVar7 [16];
    iVar1 = (**(code **)(*(int8 *)this + 0xc0))();
    if (iVar1 == 0) {
        paxVar2 = (undefined1 (*) [16])(**(code **)(*(int8 *)this + 0xd0))(this);
        axVar7 = *paxVar2;
        xVar3 = axVar7._0_4_;
        xVar4 = axVar7._4_4_;
        xVar5 = axVar7._8_4_;
        xVar6 = axVar7._12_4_;
    }
    else {
        axVar7 = *(undefined1 (*) [16])(iVar1 + 0x90);
        xVar3 = axVar7._0_4_;
        xVar4 = axVar7._4_4_;
        xVar5 = axVar7._8_4_;
        xVar6 = axVar7._12_4_;
    }
    axVar7._4_4_ = xVar4;
    axVar7._0_4_ = xVar3;
    axVar7._8_4_ = xVar5;
    axVar7._12_4_ = xVar6;
    *(undefined1 (*) [16])param_1 = axVar7;
    return param_1;
}
"""
    report = """### `0x140000000` `CALL qword ptr [RAX + 0xc0]`
### `0x140000010` `MOVAPS XMM0,xmmword ptr [RAX + 0x90]`
### `0x140000020` `CALL qword ptr [RAX + 0xd0]`
### `0x140000030` `MOVAPS XMM0,xmmword ptr [RAX]`
### `0x140000040` `MOV RBX,RDX`
### `0x140000050` `MOVAPS xmmword ptr [RBX],XMM0`
"""

    def test_scalarized_oracle_lanes_match_the_verified_branch_vector_copy(self) -> None:
        calls = comparator.normalize_verified_virtual_call_slot_aliases(self.ghidra, self.generated, self.report)
        self.assertIsNotNone(calls)
        assert calls is not None

        normalized = comparator.normalize_verified_conditional_vector_copy_pair(*calls, self.report)

        self.assertIsNotNone(normalized)
        assert normalized is not None
        left, right = map(comparator.canonicalize, normalized)
        score = comparator.similarity(left, right, precise=True)[0]
        self.assertGreaterEqual(score, 90.0)

    def test_branch_vector_normalization_rejects_wrong_raw_offset_and_lane_mapping(self) -> None:
        wrong_instruction_offset = self.report.replace("+ 0x90", "+ 0x94")
        wrong_lane = self.generated.replace("xVar4 = axVar7._4_4_", "xVar4 = axVar7._8_4_")

        self.assertIsNone(
            comparator.normalize_verified_conditional_vector_copy_pair(
                self.ghidra, self.generated, wrong_instruction_offset
            )
        )
        self.assertIsNone(
            comparator.normalize_verified_conditional_vector_copy_pair(self.ghidra, wrong_lane, self.report)
        )


class VectorLaneNormalizationTest(unittest.TestCase):
    def test_branch_local_three_dword_vector_store_matches_scalar_oracle(self) -> None:
        ghidra = """void __thiscall function(void *this, undefined4 *param_1) {
    if (condition) {
        *(undefined4 *)(local_20 + 0x10) = *param_1;
        *(undefined4 *)(local_20 + 0x14) = param_1[1];
        *(undefined4 *)(local_20 + 0x18) = param_1[2];
        *(undefined4 *)(local_20 + 0x1c) = *(undefined4 *)(local_20 + 0x1c);
    }
}
"""
        generated = """void __thiscall function(undefined4 *param_1) {
    int8 local_20;
    undefined1 axVar1 [16];
    if (condition) {
        axVar1._12_4_ = *(undefined4 *)(local_20 + 0x1c);
        axVar1._0_12_ = SUB1612(*(undefined1 (*) [16])param_1,0);
        *(undefined1 (*) [16])(local_20 + 0x10) = axVar1;
    }
}
"""

        normalized = comparator.normalize_generated_branch_vector_stores(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertNotIn("SUB1612", normalized)
        self.assertIn("local_20 + 0x10) = param_1[0]", normalized)
        self.assertIn("local_20 + 0x14) = param_1[1]", normalized)
        self.assertIn("local_20 + 0x18) = param_1[2]", normalized)
        self.assertIn("local_20 + 0x1C) = *(undefined4 *)(local_20 + 0x1C)", normalized)
        ghidra_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(ghidra))
        generated_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(normalized))
        self.assertGreaterEqual(
            comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0], 95.0
        )

    def test_branch_vector_store_with_different_preserved_lane_is_not_normalized(self) -> None:
        ghidra = "void __thiscall function(void *this, undefined4 *param_1) { return; }"
        generated = """void __thiscall function(undefined4 *param_1) {
    undefined1 axVar1 [16];
    if (condition) {
        axVar1._12_4_ = *(undefined4 *)(local_20 + 0x20);
        axVar1._0_12_ = SUB1612(*(undefined1 (*) [16])param_1,0);
        *(undefined1 (*) [16])(local_20 + 0x10) = axVar1;
    }
}
"""

        self.assertEqual(
            generated,
            comparator.normalize_generated_branch_vector_stores(ghidra, generated),
        )

    def test_float4_indirect_access_uses_confirmed_sixteen_byte_parameter_stride(self) -> None:
        ghidra = """float *function(float *param_1, float *param_2, float param_3) {
    param_1[44] = param_3 * param_2[44];
    return param_1;
}
"""
        generated = """undefined1 (*) [16] function(
    undefined1 (*param_1) [16], undefined1 (*param_2) [16], float4 param_3) {
    undefined1 axVar1 [16];
    *(float4 *)param_1[0xb] = param_3 * *(float4 *)param_2[0xb];
    return param_1;
}
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertIn(
            "MEM(param_1, 0xB0) = param_3 * MEM(param_2, 0xB0)",
            normalized,
        )
        ghidra_tokens = comparator.canonicalize(ghidra)
        generated_tokens = comparator.canonicalize(normalized)
        score = comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0]
        self.assertGreaterEqual(score, 75.0)

    def test_vector_temporaries_passed_to_calls_keep_lane_computations(self) -> None:
        ghidra = """void function(float *param_1) {
    float fVar1;
    float fVar2;
    undefined1 auVar1 [16];
    undefined1 auVar2 [16];
    auVar1._0_4_ = *param_1;
    auVar1._4_4_ = param_1[1];
    auVar1._8_4_ = param_1[2];
    auVar1._12_4_ = param_1[3];
    fVar1 = auVar1._0_4_ - (float)(int)auVar1._0_4_;
    fVar2 = auVar1._4_4_ - (float)(int)auVar1._4_4_;
    auVar2._0_4_ = fVar1 * 2.0f;
    auVar2._4_4_ = fVar2 * 3.0f;
    auVar2._8_4_ = auVar1._8_4_ + 4.0f;
    auVar2._12_4_ = auVar1._12_4_ + 5.0f;
    divps(auVar2, auVar1);
    return;
}
"""
        generated = """void function(undefined1 (*param_1) [16]) {
    float4 fVar1;
    float4 fVar2;
    undefined1 axVar1 [16];
    undefined1 axVar2 [16];
    axVar1 = *param_1;
    fVar1 = axVar1._0_4_ - (float4)(int4)axVar1._0_4_;
    fVar2 = axVar1._4_4_ - (float4)(int4)axVar1._4_4_;
    axVar2._0_4_ = fVar1 * 2.0f;
    axVar2._4_4_ = fVar2 * 3.0f;
    axVar2._8_4_ = axVar1._8_4_ + 4.0f;
    axVar2._12_4_ = axVar1._12_4_ + 5.0f;
    divps(axVar2,axVar1);
    return;
}
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertIn("axVar1._0_4_ = MEM(param_1, 0x0)", normalized)
        self.assertIn("axVar1._12_4_ = MEM(param_1, 0xC)", normalized)
        self.assertIn("fVar1 = MEM(param_1, 0x0) - (float4)(int4)MEM(param_1, 0x0)", normalized)
        self.assertIn("axVar2._0_4_ = fVar1 * 2.0f", normalized)
        self.assertIn("axVar2._12_4_ = MEM(param_1, 0xC) + 5.0f", normalized)
        self.assertIn("divps(axVar2, axVar1)", normalized)

    def test_reused_scalar_temporary_chain_stays_bounded(self) -> None:
        ghidra = """float function(float *param_1) {
    float local_4;
    float local_8;
    local_4 = *param_1 * 1.25f;
    local_8 = local_4 * local_4 + local_4;
    return local_8 * local_8 + local_8;
}
"""
        generated = """float function(undefined1 (*param_1) [16]) {
    undefined1 axVar1 [16];
    float4 fVar1;
    float4 fVar2;
    axVar1 = *param_1;
    fVar1 = axVar1._0_4_ * 1.25f;
    fVar2 = fVar1 * fVar1 + fVar1;
    return fVar2 * fVar2 + fVar2;
}
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertIn("fVar1 = MEM(param_1, 0x0) * 1.25f", normalized)
        self.assertIn("fVar2 = fVar1 * fVar1 + fVar1", normalized)
        self.assertIn("return fVar2 * fVar2 + fVar2", normalized)
        self.assertLess(len(normalized), len(generated) * 2)

    def test_guarded_global_vector_stack_lanes_match_scalar_oracle_order(self) -> None:
        ghidra = """void function(void) {
    float local_30;
    float fStack_2c;
    float fStack_28;
    float fStack_24;
    float local_20;
    float fStack_1c;
    float fStack_18;
    float fStack_14;
    undefined4 local_4;
    if (DAT_2000 != '\\0') {
        local_30 = DAT_1000._0_4_ - fRam000000000000100C;
        fStack_2c = DAT_1000._4_4_ - fRam000000000000100C;
        fStack_28 = DAT_1000._8_4_ - fRam000000000000100C;
        fStack_24 = fRam000000000000100C - fRam000000000000100C;
        local_20 = DAT_1000._0_4_;
        fStack_1c = DAT_1000._4_4_;
        fStack_18 = DAT_1000._8_4_;
        fStack_14 = fRam000000000000100C;
        DAT_2000 = '\\0';
        local_4 = 1;
        FUN_3000(&local_30, 0);
    }
    return;
}
"""
        generated = """void function(void) {
    float4 fVar1;
    undefined1 axStack_30 [16];
    undefined1 axStack_20 [16];
    undefined4 xStack_4;
    if (DAT_2000 != '\\0') {
        fVar1 = DAT_1000._12_4_;
        axStack_20 = DAT_1000;
        DAT_2000 = '\\0';
        axStack_30._4_4_ = DAT_1000._4_4_ - fVar1;
        axStack_30._0_4_ = DAT_1000._0_4_ - fVar1;
        axStack_30._8_4_ = DAT_1000._8_4_ - fVar1;
        axStack_30._12_4_ = fVar1 - fVar1;
        xStack_4 = 1;
        FUN_3000(axStack_30, 0);
    }
    return;
}
"""
        report = """## Low p-code
- **Original instructions:** `7`
### `0x1000` `MOVAPS XMM0,xmmword ptr [0x1000]`
### `0x1004` `MOVAPS xmmword ptr [RSP + 0x70],XMM0`
### `0x1008` `SUBPS XMM1,XMM2`
### `0x100C` `MOVAPS xmmword ptr [RSP + 0x60],XMM1`
### `0x1010` `MOV byte ptr [0x2000],0x0`
### `0x1014` `CALL 0x3000`
### `0x1018` `RET`
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated, report_text=report)
        ghidra_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(ghidra))
        generated_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(normalized))

        self.assertNotEqual(generated, normalized)
        self.assertIn("STACK_30 = DAT_1000 - DAT_100C", normalized)
        self.assertLess(
            normalized.index("STACK_30 = DAT_1000 - DAT_100C"),
            normalized.index("DAT_2000 ="),
        )
        self.assertEqual(100.0, comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0])

    def test_vector_zero_and_lane_store_match_scalarized_float_array(self) -> None:
        ghidra = """float *function(float *param_1, float *param_2, float param_3) {
    param_1[0] = 0.0;
    param_1[1] = 0.0;
    param_1[2] = 0.0;
    param_1[3] = 0.0;
    param_1[4] = param_2[4] * param_3;
    param_1[5] = param_2[5] * param_3;
    param_1[6] = param_2[6] * param_3;
    param_1[7] = param_2[7] * param_3;
    return param_1;
}
"""
        generated = """undefined1 (*) [16] function(
    undefined1 (*param_1) [16], undefined1 (*param_2) [16], float4 param_3) {
    undefined1 axVar1 [16];
    *param_1 = ZEXT816(0);
    axVar1 = param_2[1];
    axVar1._0_4_ = axVar1._0_4_ * param_3;
    axVar1._4_4_ = axVar1._4_4_ * param_3;
    axVar1._8_4_ = axVar1._8_4_ * param_3;
    axVar1._12_4_ = axVar1._12_4_ * param_3;
    param_1[1] = axVar1;
    return param_1;
}
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertIn("MEM(param_1, 0x0) = 0.0", normalized)
        self.assertIn("MEM(param_1, 0x1C) = MEM(param_2, 0x1C) * param_3", normalized)
        ghidra_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(ghidra))
        generated_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(normalized))
        score = comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0]
        self.assertGreaterEqual(score, 75.0)

    def test_generated_float4_lanes_match_scalar_pointer_oracle(self) -> None:
        ghidra = """float * function(float *param_1, float *param_2) {
    float fVar1;
    fVar1 = param_2[1];
    *param_1 = *param_2 + *param_1;
    param_1[1] = fVar1 + param_1[1];
    param_1[2] = param_2[2] + param_1[2];
    param_1[3] = param_2[3] + param_1[3];
    return param_1;
}
"""
        generated = """undefined1 (*) [16] function(undefined1 (*param_1) [16], undefined1 (*param_2) [16]) {
    float4 fVar1;
    undefined1 axVar1 [16];
    undefined1 axVar2 [16];
    undefined1 axVar3 [16];
    axVar1 = *param_2;
    axVar2 = *param_1;
    axVar3._0_4_ = axVar1._0_4_ + axVar2._0_4_;
    axVar3._4_4_ = axVar1._4_4_ + axVar2._4_4_;
    axVar3._8_4_ = axVar1._8_4_ + axVar2._8_4_;
    axVar3._12_4_ = axVar1._12_4_ + axVar2._12_4_;
    *param_1 = axVar3;
    return param_1;
}
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertIn("float *param_1", normalized)
        self.assertIn("MEM(param_1, 0xC)", normalized)
        ghidra_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(ghidra))
        generated_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(normalized))
        score = comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0]
        self.assertGreaterEqual(score, 50.0)

    def test_vector_stack_lanes_and_direct_call_arguments_match_scalar_oracle(self) -> None:
        ghidra = """void function(float *param_1) {
    float local_20;
    float fStack_1c;
    float fStack_18;
    float fStack_14;
    float local_10;
    local_20 = *param_1;
    fStack_1c = param_1[1];
    fStack_18 = param_1[2];
    fStack_14 = param_1[3];
    local_10 = local_20 - fStack_1c;
    FUN_100(local_10,&local_20,&local_10);
    return;
}
"""
        generated = """void function(undefined1 (*param_1) [16]) {
    float4 fVar1;
    undefined1 axStack_20 [16];
    undefined1 axStack_10 [16];
    axStack_20 = *param_1;
    fVar1 = axStack_20._0_4_ - axStack_20._4_4_;
    axStack_10._0_4_ = fVar1;
    axStack_10._4_4_ = axStack_20._8_4_;
    axStack_10._8_4_ = axStack_20._12_4_;
    axStack_10._12_4_ = axStack_20._0_4_;
    FUN_100(fVar1,axStack_20,axStack_10);
    return;
}
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertIn("STACK_20 = MEM(param_1, 0x0)", normalized)
        self.assertIn("STACK_1C = MEM(param_1, 0x4)", normalized)
        self.assertIn("FUN_100(axStack_10, &axStack_20, &axStack_10)", normalized)
        ghidra_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(ghidra))
        generated_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(normalized))
        score = comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0]
        self.assertGreaterEqual(score, 50.0)

    def test_generated_vector_scalar_lane_argument_matches_scalarized_stack_local(self) -> None:
        ghidra = """void function(undefined4 *param_3) {
    undefined4 local_58;
    undefined4 uStack_54;
    undefined4 uStack_50;
    undefined4 uStack_4c;
    local_58 = *param_3;
    uStack_54 = param_3[1];
    uStack_50 = param_3[2];
    uStack_4c = param_3[3];
    FUN_100(local_58, &local_58);
    return;
}
"""
        generated = """void function(undefined1 (*param_3) [16]) {
    undefined1 axStack_58 [16];
    axStack_58 = *param_3;
    FUN_100(axStack_58._0_4_, axStack_58);
    return;
}
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertIn("FUN_100(STACK_58, &axStack_58)", normalized)
        ghidra_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(ghidra))
        generated_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(normalized))
        self.assertEqual(100.0, comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0])

    def test_verified_movaps_stack_argument_matches_four_scalar_oracle_lanes_around_guard(self) -> None:
        ghidra = """void __thiscall function(void *this, longlong param_1, undefined8 param_2, char param_3) {
    undefined4 local_18;
    undefined4 uStack_14;
    undefined4 uStack_10;
    undefined4 uStack_c;
    if (param_3 != '\\0') {
        *(uint1 *)((int8)this + 0x8f) = *(uint1 *)((int8)this + 0x8f) | 1;
    }
    local_18 = *(undefined4 *)(param_1 + 0x90);
    uStack_14 = *(undefined4 *)(param_1 + 0x94);
    uStack_10 = *(undefined4 *)(param_1 + 0x98);
    uStack_c = *(undefined4 *)(param_1 + 0x9c);
    FUN_1404a100c(this, &local_18, param_1, param_2);
    return this;
}
"""
        generated = """void __thiscall function(void *this, longlong param_1, undefined8 param_2, char param_3) {
    undefined1 axStack_18 [16];
    if (param_3 != '\\0') {
        *(uint1 *)((int8)this + 0x8f) = *(uint1 *)((int8)this + 0x8f) | 1;
    }
    axStack_18 = *(undefined1 (*) [16])(param_1 + 0x90);
    FUN_1404a100c(this, axStack_18, param_1, param_2);
    return this;
}
"""
        report = """## Low p-code

### `0x1000` `MOV RSI,RDX`
```text
RSI = COPY(RDX)
```
### `0x1010` `MOVAPS XMM0,xmmword ptr [RSI + 0x90]`
```text
unique_1:16 = LOAD(0x1B1:4, unique_2:8)
```
### `0x1018` `LEA RDX,[RSP + 0x20]`
```text
RDX = COPY(unique_3:8)
```
### `0x1020` `MOVAPS xmmword ptr [RSP + 0x20],XMM0`
```text
STORE(0x1B1:4, unique_3:8, unique_1:16)
```
### `0x1028` `CALL 0x1404a100c`
```text
CALL(ram[0x1404A100C]:8)
```
"""

        normalized = comparator.normalize_verified_vector_stack_copy_call_pair(ghidra, generated, report)

        self.assertIsNotNone(normalized)
        assert normalized is not None
        normalized_ghidra, normalized_generated = normalized
        normalized_ghidra = comparator.strip_local_declaration_statements(normalized_ghidra)
        normalized_generated = comparator.strip_local_declaration_statements(normalized_generated)
        ghidra_tokens = comparator.canonicalize(normalized_ghidra)
        generated_tokens = comparator.canonicalize(normalized_generated)
        self.assertEqual(
            100.0,
            comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0],
        )

        mismatched_load = report.replace("[RSI + 0x90]", "[RSI + 0x94]")
        mismatched_store = report.replace("[RSP + 0x20],XMM0", "[RSP + 0x20],XMM1")
        overwritten_vector = report.replace(
            "### `0x1018` `LEA RDX,[RSP + 0x20]`",
            "### `0x1014` `MOVAPS XMM0,XMM1`\n```text\nXMM0 = COPY(XMM1)\n```\n"
            "### `0x1018` `LEA RDX,[RSP + 0x20]`",
        )
        overwritten_output_address = report.replace(
            "### `0x1028` `CALL 0x1404a100c`",
            "### `0x1024` `MOV RDX,R8`\n```text\nRDX = COPY(R8)\n```\n"
            "### `0x1028` `CALL 0x1404a100c`",
        )
        self.assertIsNone(comparator.normalize_verified_vector_stack_copy_call_pair(ghidra, generated, mismatched_load))
        self.assertIsNone(comparator.normalize_verified_vector_stack_copy_call_pair(ghidra, generated, mismatched_store))
        self.assertIsNone(comparator.normalize_verified_vector_stack_copy_call_pair(ghidra, generated, overwritten_vector))
        self.assertIsNone(
            comparator.normalize_verified_vector_stack_copy_call_pair(
                ghidra, generated, overwritten_output_address
            )
        )

    def test_vector_pointer_copy_matches_two_scalar_qword_stack_lanes(self) -> None:
        """An opaque 16-byte value from an 8-byte pointer preserves both stack halves at a child call."""
        ghidra = """void function(undefined8 *param_2) {
    undefined8 local_38;
    undefined8 uStack_30;
    local_38 = *param_2;
    uStack_30 = param_2[1];
    FUN_100(&local_38);
    return;
}
"""
        generated = """void function(undefined1 (*param_2) [16]) {
    undefined1 axStack_38 [16];
    axStack_38 = *param_2;
    FUN_100(axStack_38);
    return;
}
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertIn("STACK_38 = MEM(param_2, 0x0)", normalized)
        self.assertIn("STACK_30 = MEM(param_2, 0x8)", normalized)
        self.assertIn("FUN_100(&STACK_38)", normalized)
        ghidra_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(ghidra))
        generated_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(normalized))
        self.assertEqual(100.0, comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0])

    def test_verified_stack_copy_prelude_matches_different_vector_lane_grouping(self) -> None:
        ghidra = """void function(undefined8 *param_2, undefined4 *param_3) {
    undefined8 local_18;
    undefined8 uStack_10;
    undefined8 local_40;
    undefined8 uStack_38;
    undefined4 local_30;
    undefined4 uStack_2c;
    undefined4 local_28;
    undefined4 uStack_24;
    local_18 = param_2[4];
    uStack_10 = param_2[5];
    local_40 = *(undefined8 *)(param_3 + 0xc);
    uStack_38 = *(undefined8 *)(param_3 + 0xe);
    local_30 = *param_3;
    uStack_2c = param_3[1];
    local_28 = param_3[2];
    uStack_24 = param_3[3];
    FUN_100(&local_18, &local_40, &local_30);
    return;
}
"""
        generated = """void function(undefined1 (*param_2) [16], undefined1 (*param_3) [16]) {
    undefined1 axStack_18 [16];
    undefined1 axStack_40 [16];
    undefined1 axStack_30 [16];
    axStack_18 = param_2[2];
    axStack_40 = param_3[3];
    axStack_30 = *param_3;
    FUN_100(axStack_18, axStack_40, axStack_30);
    return;
}
"""

        vector_normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)
        self.assertNotEqual(generated, vector_normalized)
        normalized_pair = comparator.normalize_verified_stack_memory_copy_pair(ghidra, vector_normalized)

        self.assertIsNotNone(normalized_pair)
        assert normalized_pair is not None
        ghidra_normalized, generated_normalized = normalized_pair
        ghidra_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(ghidra_normalized))
        generated_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(generated_normalized))
        self.assertEqual(100.0, comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0])

    def test_verified_stack_copy_prelude_rejects_different_source_ranges(self) -> None:
        ghidra = """void function(undefined4 *param_3) {
    undefined8 local_40;
    local_40 = *(undefined8 *)(param_3 + 0xc);
    FUN_100(&local_40);
    return;
}
"""
        generated = """void function(undefined4 *param_3) {
    STACK_40 = MEM(param_3, 0x34);
    STACK_3C = MEM(param_3, 0x38);
    FUN_100(&STACK_40);
    return;
}
"""

        self.assertIsNone(comparator.normalize_verified_stack_memory_copy_pair(ghidra, generated))

    def test_raw64_vector_lane_outside_qword_bounds_is_not_normalized(self) -> None:
        """An 8-byte pointer cannot borrow a nonexistent third lane from a 16-byte aggregate."""
        ghidra = """void function(undefined8 *param_2) {
    undefined8 local_38;
    undefined8 uStack_30;
    local_38 = *param_2;
    uStack_30 = param_2[1];
    return;
}
"""
        generated = """void function(undefined1 (*param_2) [16]) {
    undefined1 axStack_38 [16];
    float local_value;
    axStack_38 = *param_2;
    local_value = axStack_38._8_4_;
    return;
}
"""

        self.assertEqual(generated, comparator.normalize_generated_vector_lanes(ghidra, generated))

    def test_generated_raw32_vector_lanes_and_scalar_store_match_pointer_oracle(self) -> None:
        ghidra = """void function(undefined4 *param_1, undefined4 *param_2) {
    undefined4 uVar1;
    undefined4 uVar2;
    uVar1 = *param_1;
    uVar2 = param_2[2];
    param_2[0] = uVar1;
    param_2[1] = param_2[1];
    param_2[2] = uVar2;
    param_2[3] = param_2[3];
    param_2[16] = 0x42b40000;
    return;
}
"""
        generated = """void function(undefined4 *param_1, undefined1 (*param_2) [16]) {
    undefined4 xVar1;
    undefined4 xVar2;
    undefined1 axVar1 [16];
    xVar1 = *param_1;
    xVar2 = *(undefined4 *)(*param_2 + 8);
    axVar1._0_4_ = xVar1;
    axVar1._4_4_ = *(undefined4 *)(*param_2 + 4);
    axVar1._8_4_ = xVar2;
    axVar1._12_4_ = *(undefined4 *)(*param_2 + 0xc);
    *param_2 = axVar1;
    *(undefined4 *)param_2[4] = 0x42b40000;
    return;
}
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertIn("MEM(param_2, 0x40) = 0x42b40000", normalized)
        ghidra_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(ghidra))
        generated_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(normalized))
        score = comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0]
        self.assertGreaterEqual(score, 50.0)

    def test_control_flow_keeps_original_vector_source_unmodified(self) -> None:
        ghidra = "float *function(float *param_1) { if (param_1) return param_1; return 0; }"
        generated = """float4 *function(undefined1 (*param_1) [16]) {
    undefined1 axVar1 [16];
    axVar1 = *param_1;
    if (axVar1._0_4_ != 0) return param_1;
    return 0;
}
"""

        self.assertEqual(generated, comparator.normalize_generated_vector_lanes(ghidra, generated))

    def test_name_after_array_declarator_and_casted_vector_load_match_scalar_pointer(self) -> None:
        ghidra = """float * function(float *param_1) {
    param_1[0] = param_1[0] + 1.0;
    param_1[1] = param_1[1] + 1.0;
    param_1[2] = param_1[2] + 1.0;
    param_1[3] = param_1[3] + 1.0;
    return param_1;
}
"""
        generated = """undefined1(*)[16] function(undefined1(*)[16] param_1) {
    undefined1 axVar1 [16];
    axVar1 = *(undefined1 (*) [16])param_1;
    axVar1._0_4_ = axVar1._0_4_ + 1.0;
    axVar1._4_4_ = axVar1._4_4_ + 1.0;
    axVar1._8_4_ = axVar1._8_4_ + 1.0;
    axVar1._12_4_ = axVar1._12_4_ + 1.0;
    *param_1 = axVar1;
    return param_1;
}
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertIn("MEM(param_1, 0xC) = MEM(param_1, 0xC) + 1.0", normalized)
        self.assertGreaterEqual(
            comparator.similarity(comparator.canonicalize(ghidra), comparator.canonicalize(normalized), precise=True)[0],
            95.0,
        )

    def test_vector_pointer_return_matches_eight_byte_oracle_pointer(self) -> None:
        ghidra = """undefined8 * function(undefined8 *param_1) {
    undefined8 uVar1;
    uVar1 = param_1[1];
    *param_1 = *param_1;
    param_1[1] = uVar1;
    return param_1;
}
"""
        generated = """undefined1(*)[16] function(undefined1(*)[16] param_1) {
    undefined1 axVar1 [16];
    axVar1 = *param_1;
    *param_1 = axVar1;
    return param_1;
}
"""

        normalized = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertTrue(normalized.lstrip().startswith("undefined8 * function(undefined8 *param_1)"))
        score = comparator.similarity(
            comparator.canonicalize(comparator.strip_local_declaration_statements(ghidra)),
            comparator.canonicalize(comparator.strip_local_declaration_statements(normalized)),
            precise=True,
        )[0]
        self.assertGreaterEqual(score, 75.0)

    def test_report_verified_global_vector_load_matches_qword_stack_aliases(self) -> None:
        ghidra = """void function(float *param_1) {
    undefined8 local_10;
    undefined8 uStack_8;
    local_10 = _DAT_2000;
    uStack_8 = _DAT_2008;
    consume(&local_10);
    return;
}
"""
        generated = """void_t function(undefined1(*)[16] param_1) {
    undefined1 axStack_10 [16];
    axStack_10 = DAT_2000;
    consume(axStack_10);
    return;
}
"""
        report = "### `0x1000` `MOVAPS XMM0,xmmword ptr [0x2000]`\n"

        normalized = comparator.normalize_generated_vector_lanes(
            ghidra, generated, report_text=report
        )
        rejected = comparator.normalize_generated_vector_lanes(ghidra, generated)

        self.assertNotEqual(generated, normalized)
        self.assertEqual(generated, rejected)
        self.assertIn("STACK_10 = DAT_2000", normalized)
        self.assertIn("STACK_8 = DAT_2008", normalized)
        ghidra_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(ghidra))
        generated_tokens = comparator.canonicalize(comparator.strip_local_declaration_statements(normalized))
        self.assertEqual(100.0, comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0])


class VerifiedVectorPointerStackLayoutNormalizationTest(unittest.TestCase):
    ghidra = """void FUN_1000(undefined8 *param_1) {
    undefined8 local_10;
    undefined8 uStack_8;
    local_10 = param_1[2];
    uStack_8 = param_1[3];
    FUN_2000(&local_10);
    param_1[4] = param_1[8];
    param_1[5] = param_1[9];
    return;
}
"""
    generated = """void FUN_1000(undefined1 (*param_1)[16]) {
    undefined1 (*paxVar1)[16];
    undefined1 axStack_10[16];
    paxVar1 = param_1 + 4;
    axStack_10 = param_1[1];
    FUN_2000(axStack_10);
    param_1[2] = *paxVar1;
    return;
}
"""
    report = """# Function `FUN_1000` at `0x1000`

## Decompiled C

```c
""" + ghidra + "```\n\n" + """## Low p-code

- **Original instructions:** `2`

### `0x1000` `MOVAPS XMM0,xmmword ptr [RCX+0x10]`
### `0x1004` `MOVAPS xmmword ptr [RCX+0x20],XMM0`
"""

    def test_verified_vector_load_call_and_store_match_scalar_oracle_slots(self) -> None:
        normalized = comparator.normalize_verified_vector_pointer_stack_layout(
            self.ghidra, self.generated, self.report
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        oracle, generated = normalized
        self.assertIn("local_10 = MEM(param_1, 0x10)", generated)
        self.assertIn("uStack_8 = MEM(param_1, 0x18)", generated)
        self.assertIn("FUN_2000(&local_10)", generated)
        self.assertIn("MEM(param_1, 0x20) = MEM(param_1, 0x40)", generated)
        self.assertIn("MEM(param_1, 0x28) = MEM(param_1, 0x48)", generated)
        oracle_tokens = comparator.canonicalize(oracle)
        generated_tokens = comparator.canonicalize(generated)
        self.assertGreaterEqual(comparator.similarity(oracle_tokens, generated_tokens, precise=True)[0], 70.0)

    def test_normalization_requires_complete_instruction_report_and_argument_register_evidence(self) -> None:
        incomplete = self.report.replace("Original instructions:** `2`", "Original instructions:** `3`")
        wrong_register = self.report.replace("[RCX+0x10]", "[RDX+0x10]")

        self.assertIsNone(comparator.normalize_verified_vector_pointer_stack_layout(
            self.ghidra, self.generated, incomplete
        ))
        self.assertIsNone(comparator.normalize_verified_vector_pointer_stack_layout(
            self.ghidra, self.generated, wrong_register
        ))


class VerifiedForwardedVectorPointerCallNormalizationTest(unittest.TestCase):
    def setUp(self) -> None:
        self.caller_report = """# Function `FUN_1000` at `0x1000`

## Decompiled C

```c
undefined8 FUN_1000(undefined8 param_1, undefined4 param_2) {
    FUN_2000(local_10, param_2);
    return param_1;
}
```

## Call relationships

### Functions called

- [FUN_2000.md](FUN_2000.md) — `FUN_2000` at `0x2000`

### Calling functions

## Low p-code

### `0x1000` `MOV RAX,RSP`
### `0x1001` `MOV RSI,RCX`
### `0x1002` `CALL 0x2000`
### `0x1003` `RET`
"""
        self.generated = """undefined1(*)[16] FUN_1000(
    undefined1(*)[16] param_1, undefined1(*)[16] param_2) {
    FUN_2000(param_1,param_2);
    return param_1;
}
"""
        self.callee_report = """# Function `FUN_2000` at `0x2000`

## Decompiled C

```c
undefined8 * FUN_2000(undefined8 *param_1, float *param_2) {
    return param_1;
}
```
"""

    def test_linked_prototype_and_preserved_first_argument_correct_oracle_types(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            report_path = Path(temporary) / "FUN_1000.md"
            (Path(temporary) / "FUN_2000.md").write_text(self.callee_report, encoding="utf-8")

            normalized = comparator.normalize_verified_forwarded_vector_pointer_call(
                comparator.extract_ghidra_function(self.caller_report) or "",
                self.generated,
                self.caller_report,
                report_path,
            )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        self.assertIn("undefined8 * FUN_1000(undefined8 * param_1, float * param_2)", normalized[0])
        self.assertIn("FUN_2000(param_1, param_2)", normalized[0])
        self.assertEqual(self.generated, normalized[1])

    def test_rcx_clobber_before_linked_call_rejects_normalization(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            report_path = Path(temporary) / "FUN_1000.md"
            (Path(temporary) / "FUN_2000.md").write_text(self.callee_report, encoding="utf-8")
            invalid_report = self.caller_report.replace(
                "### `0x1002` `CALL 0x2000`",
                "### `0x1002` `MOV RCX,RAX`\n### `0x1003` `CALL 0x2000`",
            )

            normalized = comparator.normalize_verified_forwarded_vector_pointer_call(
                comparator.extract_ghidra_function(invalid_report) or "",
                self.generated,
                invalid_report,
                report_path,
            )

        self.assertIsNone(normalized)


class AggregateCopyNormalizationTest(unittest.TestCase):
    def test_matches_generated_sixteen_byte_array_copies_to_scalar_ghidra_lanes(self) -> None:
        ghidra = """undefined8 * FUN_140001000(undefined8 *param_1, undefined8 *param_2) {
    undefined8 uVar1;
    uVar1 = param_2[1];
    *param_1 = *param_2;
    param_1[1] = uVar1;
    uVar1 = param_2[3];
    param_1[2] = param_2[2];
    param_1[3] = uVar1;
    return param_1;
}
"""
        generated = """undefined1 (*) [16] FUN_140001000(
    undefined1 (*param_1) [16], undefined1 (*param_2) [16]) {
    *param_1 = *param_2;
    param_1[1] = param_2[1];
    return param_1;
}
"""

        normalized = comparator.normalize_16byte_aggregate_copy(ghidra, generated)

        self.assertIsNotNone(normalized)
        assert normalized is not None
        normalized_ghidra, normalized_generated = normalized
        self.assertNotEqual(generated, normalized_generated)
        self.assertEqual(comparator.canonicalize(normalized_ghidra), comparator.canonicalize(normalized_generated))
        self.assertEqual(100.0, comparator.similarity(
            comparator.canonicalize(normalized_ghidra),
            comparator.canonicalize(normalized_generated),
            precise=True,
        )[0])
        self.assertEqual(2, normalized_generated.count("BLOCK_COPY_16"))

    def test_rejects_aggregate_copy_with_mismatched_lane_indices(self) -> None:
        ghidra = """undefined8 * FUN_140001000(undefined8 *param_1, undefined8 *param_2) {
    undefined8 uVar1;
    uVar1 = param_2[1];
    *param_1 = *param_2;
    param_1[1] = uVar1;
    uVar1 = param_2[3];
    param_1[2] = param_2[2];
    param_1[3] = uVar1;
    return param_1;
}
"""
        generated = """undefined1 (*) [16] FUN_140001000(
    undefined1 (*param_1) [16], undefined1 (*param_2) [16]) {
    *param_1 = *param_2;
    param_1[1] = param_2[0];
    return param_1;
}
"""

        self.assertIsNone(comparator.normalize_16byte_aggregate_copy(ghidra, generated))


class GlobalVectorStoreNormalizationTest(unittest.TestCase):
    """Test that scalar global lanes are grouped only when raw XMM transfers prove the same bytes."""

    def test_global_qword_pairs_match_report_verified_vector_stores(self) -> None:
        """The report's MOVAPS load/store pairs authorize folding adjacent scalar global lanes."""
        ghidra = """void FUN_140001000(undefined8 *param_1) {
    if (param_1 != (undefined8 *)0x0) {
        _DAT_141c09be0 = param_1[0x28];
        uRam0000000141c09be8 = param_1[0x29];
        _DAT_141c09bf0 = param_1[0x2a];
        uRam0000000141c09bf8 = param_1[0x2b];
        DAT_1420cb410 = param_1;
    }
    return;
}
"""
        generated = """void FUN_140001000(undefined1 (*param_1) [16]) {
    if (param_1 != (undefined1 (*) [16])0x0) {
        DAT_141c09be0 = param_1[0x14];
        DAT_141c09bf0 = param_1[0x15];
        DAT_1420cb410 = param_1;
    }
    return;
}
"""
        report = """### `0x140001010` `MOVAPS XMM0,xmmword ptr [RCX + 0x140]`
### `0x140001017` `MOVAPS xmmword ptr [0x141c09be0],XMM0`
### `0x14000101E` `MOVAPS XMM1,xmmword ptr [RCX + 0x150]`
### `0x140001025` `MOVAPS xmmword ptr [0x141c09bf0],XMM1`
"""

        normalized = comparator.normalize_global_16byte_vector_writes(ghidra, generated, report)

        self.assertIsNotNone(normalized)
        assert normalized is not None
        self.assertEqual(normalized[0], normalized[1])
        left_tokens = comparator.canonicalize(normalized[0])
        right_tokens = comparator.canonicalize(normalized[1])
        self.assertEqual(left_tokens, right_tokens)
        self.assertEqual(100.0, comparator.similarity(left_tokens, right_tokens, precise=True)[0])
        self.assertEqual(2, normalized[0].count("COPY_16"))
        self.assertIn("STORE_POINTER(GLOBAL_0x1420CB410, ARG0)", normalized[0])

    def test_global_vector_copy_rejects_mismatched_instruction_evidence(self) -> None:
        """A source offset that disagrees with raw MOVAPS evidence must keep its original low-level score."""
        ghidra = """void function(undefined8 *param_1) {
    if (param_1 != (undefined8 *)0x0) {
        _DAT_141c09be0 = param_1[0x28];
        uRam0000000141c09be8 = param_1[0x29];
    }
    return;
}
"""
        generated = """void function(undefined1 (*param_1) [16]) {
    if (param_1 != (undefined1 (*) [16])0x0) {
        DAT_141c09be0 = param_1[0x15];
    }
    return;
}
"""
        report = """### `0x140001010` `MOVAPS XMM0,xmmword ptr [RCX + 0x140]`
### `0x140001017` `MOVAPS xmmword ptr [0x141c09be0],XMM0`
"""

        self.assertIsNone(comparator.normalize_global_16byte_vector_writes(ghidra, generated, report))


class ThisVectorCopyNormalizationTest(unittest.TestCase):
    ghidra = """void __thiscall rage::crCreatureComponentRoot::vfunction13(crCreatureComponentRoot *this) {
    (this->crCreatureComponent_data).offset_0x28 = (this->crCreatureComponent_data).offset_0x68;
    (this->crCreatureComponent_data).offset_0x30 = (this->crCreatureComponent_data).offset_0x70;
    (this->crCreatureComponent_data).offset_0x38 = (this->crCreatureComponent_data).offset_0x78;
    (this->crCreatureComponent_data).offset_0x40 = (this->crCreatureComponent_data).offset_0x80;
    (this->crCreatureComponent_data).offset_0x48 = (this->crCreatureComponent_data).offset_0x88;
    (this->crCreatureComponent_data).offset_0x50 = (this->crCreatureComponent_data).offset_0x90;
    (this->crCreatureComponent_data).offset_0x58 = (this->crCreatureComponent_data).offset_0x98;
    (this->crCreatureComponent_data).offset_0x60 = (this->crCreatureComponent_data).offset_0xa0;
    return;
}
"""
    generated = """void_t __thiscall vfunction13(void) {
    *(undefined1 (*) [16])((int8)this + 0x30) = *(undefined1 (*) [16])((int8)this + 0x70);
    *(undefined1 (*) [16])((int8)this + 0x40) = *(undefined1 (*) [16])((int8)this + 0x80);
    *(undefined1 (*) [16])((int8)this + 0x50) = *(undefined1 (*) [16])((int8)this + 0x90);
    *(undefined1 (*) [16])((int8)this + 0x60) = *(undefined1 (*) [16])((int8)this + 0xa0);
    return;
}
"""
    member_offsets = {"crCreatureComponent_data": 8}
    instructions = """## Low p-code

- **Original instructions:** `9`

### `0x141278080` `MOVAPS XMM0,xmmword ptr [RCX + 0x70]`
### `0x141278084` `MOVAPS xmmword ptr [RCX + 0x30],XMM0`
### `0x141278088` `MOVAPS XMM1,xmmword ptr [RCX + 0x80]`
### `0x14127808F` `MOVAPS xmmword ptr [RCX + 0x40],XMM1`
### `0x141278093` `MOVAPS XMM0,xmmword ptr [RCX + 0x90]`
### `0x14127809A` `MOVAPS xmmword ptr [RCX + 0x50],XMM0`
### `0x14127809E` `MOVAPS XMM1,xmmword ptr [RCX + 0xa0]`
### `0x1412780A5` `MOVAPS xmmword ptr [RCX + 0x60],XMM1`
### `0x1412780A9` `RET`
"""

    def test_scalarized_class_fields_match_verified_sixteen_byte_this_copies(self) -> None:
        normalized = comparator.normalize_verified_this_vector_copy_pair(
            self.ghidra, self.generated, self.instructions, self.member_offsets
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        ghidra, generated = normalized
        self.assertEqual(ghidra, generated)
        self.assertEqual(4, ghidra.count("BLOCK_COPY_16"))
        self.assertEqual(100.0, comparator.similarity(
            comparator.canonicalize(ghidra), comparator.canonicalize(generated), precise=True
        )[0])

    def test_scalarized_class_field_pair_requires_matching_byte_ranges(self) -> None:
        mismatched = self.ghidra.replace("offset_0x38 = (this->crCreatureComponent_data).offset_0x78",
                                         "offset_0x38 = (this->crCreatureComponent_data).offset_0x80")

        self.assertIsNone(comparator.normalize_verified_this_vector_copy_pair(
            mismatched, self.generated, self.instructions, self.member_offsets
        ))

    def test_class_vector_copy_requires_layout_and_complete_instruction_proof(self) -> None:
        broken_instructions = self.instructions.replace("[RCX + 0x40],XMM1", "[RCX + 0x48],XMM1")

        self.assertIsNone(comparator.normalize_verified_this_vector_copy_pair(
            self.ghidra, self.generated, self.instructions, {}
        ))
        self.assertIsNone(comparator.normalize_verified_this_vector_copy_pair(
            self.ghidra, self.generated, broken_instructions, self.member_offsets
        ))


class ThisVectorLaneStackPairNormalizationTest(unittest.TestCase):
    ghidra = """void __thiscall rage::phBoundCylinder::vfunction18(phBoundCylinder *this) {
    float local_28;
    float fStack_24;
    float fStack_20;
    float fStack_1c;
    float local_18;
    float fStack_14;
    float fStack_10;
    float fStack_c;
    local_18 = *(float *)&(this->phBound_data).offset_0x10 - (this->phBound_data).offset_0x30;
    local_28 = *(float *)((longlong)&(this->phBound_data).offset_0x10 + 4) -
               (this->phBound_data).offset_0x34;
    fStack_24 = local_28;
    fStack_20 = local_28;
    fStack_1c = local_28;
    fStack_14 = local_18;
    fStack_10 = local_18;
    fStack_c = local_18;
    FUN_2000(local_28, &local_18, &local_28);
    return;
}
"""
    generated = """void_t __thiscall vfunction18(void) {
    float4 fVar1;
    float4 fVar2;
    undefined1 axStack_28[16];
    undefined1 axStack_18[16];
    fVar1 = SUB164(*(undefined1 (*) [16])((int8)this + 0x20),0) -
            SUB164(*(undefined1 (*) [16])((int8)this + 0x40),0);
    fVar2 = SUB164(*(undefined1 (*) [16])((int8)this + 0x20),4) -
            SUB164(*(undefined1 (*) [16])((int8)this + 0x40),4);
    axStack_18._4_4_ = fVar1;
    axStack_18._0_4_ = fVar1;
    axStack_18._8_4_ = fVar1;
    axStack_18._12_4_ = fVar1;
    axStack_28._4_4_ = fVar2;
    axStack_28._0_4_ = fVar2;
    axStack_28._8_4_ = fVar2;
    axStack_28._12_4_ = fVar2;
    FUN_2000(fVar2, axStack_18, axStack_28);
    return;
}
"""
    report = """# Function `FUN_1000` at `0x1000`

## Decompiled C

```c
""" + ghidra + "```\n\n" + """## Low p-code

- **Original instructions:** `4`

### `0x1000` `MOVAPS XMM1,xmmword ptr [RCX + 0x20]`
### `0x1004` `SUBPS XMM1,xmmword ptr [RCX + 0x40]`
### `0x1008` `CALL 0x2000`
### `0x100d` `RET`
"""

    def setUp(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.source_root = Path(temporary.name)
        class_data = self.source_root / "types" / "ghidra" / "classdatatypes"
        class_data.mkdir(parents=True)
        (class_data / "types_001.h").write_text(
            "struct phBoundCylinder_data {\n"
            "    float offset_0x10; // offset 16 | No comment\n"
            "    float offset_0x30; // offset 48 | No comment\n"
            "    float offset_0x34; // offset 52 | No comment\n"
            "};\n"
            "struct phBoundCylinder {\n"
            "    void *vftablePtr; // offset 0 | No comment\n"
            "    uint64_t base; // offset 8 | No comment\n"
            "    phBoundCylinder_data phBound_data; // offset 16 | No comment\n"
            "};\n"
            'static_assert(sizeof(phBoundCylinder_data) == 64, "data size");\n'
            'static_assert(sizeof(phBoundCylinder) == 80, "class size");\n'
            'static_assert(offsetof(phBoundCylinder, phBound_data) == 16, "data member offset");\n'
            'static_assert(offsetof(phBoundCylinder_data, offset_0x10) == 16, "field 10");\n'
            'static_assert(offsetof(phBoundCylinder_data, offset_0x30) == 48, "field 30");\n'
            'static_assert(offsetof(phBoundCylinder_data, offset_0x34) == 52, "field 34");\n',
            encoding="utf-8",
        )

    def test_verified_xmm_lanes_and_replicated_stack_slots_match_scalar_oracle(self) -> None:
        normalized = comparator.normalize_verified_this_vector_lane_stack_pair(
            self.ghidra, self.generated, self.report, self.source_root
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        oracle, generated = normalized
        self.assertIn("MEM(this, 0x24)", generated)
        self.assertIn("FUN_2000(local_28, &local_18, &local_28)", generated)
        member_offsets = comparator.verified_this_member_field_offsets(self.source_root)
        _, class_offsets = comparator.verified_this_class_layout(self.source_root, self.ghidra)
        oracle_tokens = comparator.canonicalize(
            oracle, verified_member_field_offsets=member_offsets, verified_this_class_member_offsets=class_offsets
        )
        generated_tokens = comparator.canonicalize(
            generated, verified_member_field_offsets=member_offsets, verified_this_class_member_offsets=class_offsets
        )
        self.assertGreaterEqual(comparator.similarity(oracle_tokens, generated_tokens, precise=True)[0], 85.0)

    def test_vector_lane_normalization_rejects_incomplete_or_disagreeing_raw_instructions(self) -> None:
        incomplete = self.report.replace("Original instructions:** `4`", "Original instructions:** `5`")
        wrong_offset = self.report.replace("[RCX + 0x40]", "[RCX + 0x44]")

        self.assertIsNone(comparator.normalize_verified_this_vector_lane_stack_pair(
            self.ghidra, self.generated, incomplete, self.source_root
        ))
        self.assertIsNone(comparator.normalize_verified_this_vector_lane_stack_pair(
            self.ghidra, self.generated, wrong_offset, self.source_root
        ))


class ThisVectorZeroStoreNormalizationTest(unittest.TestCase):
    vector_offsets = (0x110, 0x100, 0xA0, 0x90, 0x220, 0x210, 0x200, 0x1F0, 0x1E0, 0x1D0)

    def setUp(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.source_root = Path(temporary.name)
        class_data = self.source_root / "types" / "ghidra" / "classdatatypes"
        class_data.mkdir(parents=True)
        field_offsets = sorted({offset - 8 for base in self.vector_offsets for offset in (base, base + 8)})
        fields = "\n".join(
            f"    uint64_t field_0x{offset:x}; // offset {offset} | No comment"
            for offset in field_offsets
        )
        field_assertions = "\n".join(
            f' static_assert(offsetof(phCollider_data, field_0x{offset:x}) == {offset}, "field offset");'
            for offset in field_offsets
        )
        (class_data / "types_001.h").write_text(
            "struct phCollider_data {\n" + fields + "\n};\n"
            "struct phCollider {\n"
            "    void *vftablePtr; // offset 0 | No comment\n"
            "    phCollider_data phCollider_data; // offset 8 | No comment\n"
            "};\n"
            "static_assert(sizeof(phCollider_data) == 608, \"data size\");\n"
            "static_assert(sizeof(phCollider) == 616, \"class size\");\n"
            "static_assert(offsetof(phCollider, vftablePtr) == 0, \"vftable offset\");\n"
            "static_assert(offsetof(phCollider, phCollider_data) == 8, \"data member offset\");\n"
            + field_assertions + "\n",
            encoding="utf-8",
        )

        oracle_stores: list[str] = []
        for index, base in enumerate(self.vector_offsets):
            for lane_offset in (base, base + 8):
                member_offset = lane_offset - 8
                if index == 0 and lane_offset == base:
                    oracle_stores.append(
                        f"    (this->phCollider_data).field_0x{member_offset:x} = 0;"
                    )
                else:
                    oracle_stores.append(
                        f"    *(undefined8 *)&(this->phCollider_data).field_0x{member_offset:x} = 0;"
                    )
        self.ghidra = (
            "void __thiscall rage::phCollider::vfunction6(phCollider *this) {\n"
            + "\n".join(oracle_stores)
            + "\n    return;\n}\n"
        )
        self.generated = (
            "void_t __thiscall vfunction6(void) {\n"
            + "\n".join(
                f"    *(undefined1 (*) [16])((int8)this + 0x{offset:x}) = ZEXT816(0);"
                for offset in self.vector_offsets
            )
            + "\n    return;\n}\n"
        )
        instructions = ["### `0x140001000` `XORPS XMM0,XMM0`"]
        instructions.extend(
            f"### `0x{0x140001003 + index * 7:X}` `MOVAPS xmmword ptr [RCX + 0x{offset:x}],XMM0`"
            for index, offset in enumerate(self.vector_offsets)
        )
        instructions.append(f"### `0x{0x140001003 + len(self.vector_offsets) * 7:X}` `RET`")
        self.report = (
            "## Low p-code\n\n- **Original instructions:** `12`\n\n"
            + "\n".join(instructions)
            + "\n\n## Decompiled C\n\n```c\n"
            + self.ghidra
            + "```\n"
        )

    def test_asserted_scalar_fields_match_exact_xmm_zero_stores(self) -> None:
        normalized = comparator.normalize_verified_this_vector_zero_store_pair(
            self.ghidra, self.generated, self.report, self.source_root
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        left, right = normalized
        self.assertEqual(left, right)
        self.assertEqual(len(self.vector_offsets), left.count("ZERO_16"))
        self.assertEqual(
            100.0,
            comparator.similarity(comparator.canonicalize(left), comparator.canonicalize(right), precise=True)[0],
        )

    def test_zero_store_normalization_rejects_changed_bytes_ranges_and_incomplete_layout(self) -> None:
        changed_value = self.ghidra.replace("field_0x108 = 0", "field_0x108 = 1", 1)
        changed_generated_range = self.generated.replace("+ 0x110", "+ 0x118", 1)
        changed_instruction_range = self.report.replace("[RCX + 0x110]", "[RCX + 0x118]", 1)
        incomplete_report = self.report.replace("Original instructions:", "Original instruction:")

        self.assertIsNone(comparator.normalize_verified_this_vector_zero_store_pair(
            changed_value, self.generated, self.report, self.source_root
        ))
        self.assertIsNone(comparator.normalize_verified_this_vector_zero_store_pair(
            self.ghidra, changed_generated_range, self.report, self.source_root
        ))
        self.assertIsNone(comparator.normalize_verified_this_vector_zero_store_pair(
            self.ghidra, self.generated, changed_instruction_range, self.source_root
        ))
        self.assertIsNone(comparator.normalize_verified_this_vector_zero_store_pair(
            self.ghidra, self.generated, incomplete_report, self.source_root
        ))

    def test_zero_store_normalization_requires_asserted_nested_field_widths(self) -> None:
        class_data = self.source_root / "types" / "ghidra" / "classdatatypes" / "types_001.h"
        text = class_data.read_text(encoding="utf-8")
        text = text.replace("offsetof(phCollider, phCollider_data) == 8", "offsetof(phCollider, phCollider_data) == 9")
        class_data.write_text(text, encoding="utf-8")

        self.assertIsNone(comparator.normalize_verified_this_vector_zero_store_pair(
            self.ghidra, self.generated, self.report, self.source_root
        ))


class ContiguousPointerCopyNormalizationTest(unittest.TestCase):
    ghidra = """undefined8 * copy_func(undefined8 *param_1, undefined8 *param_2) {
    undefined8 uVar2;
    undefined8 *puVar1;
    undefined8 *puVar3;
    longlong lVar4;
    uVar2 = param_2[1];
    *param_1 = *param_2;
    param_1[1] = uVar2;
    puVar3 = param_1 + 2;
    lVar4 = 2;
    do {
        puVar1 = (undefined8 *)(((longlong)param_2 - (longlong)param_1) + (longlong)puVar3);
        uVar2 = puVar1[1];
        *puVar3 = *puVar1;
        puVar3[1] = uVar2;
        puVar3 = puVar3 + 2;
        lVar4 = lVar4 + -1;
    } while (lVar4 != 0);
    return param_1;
}
"""
    generated = """undefined1 (*) [16] copy_func(
    undefined1 (*param_1) [16], undefined1 (*param_2) [16]) {
    undefined1 (*paxVar1) [16];
    int8 iVar2;
    *param_1 = *param_2;
    paxVar1 = param_1 + 1;
    iVar2 = 2;
    do {
        *paxVar1 = *(undefined1 (*) [16])(((int8)param_2 - (int8)param_1) + (int8)paxVar1);
        paxVar1 = paxVar1 + 1;
        iVar2 = iVar2 + -1;
    } while (iVar2 != 0);
    return param_1;
}
"""
    report = """# Function `copy_func` at `0x1000`

## Low p-code

- **Original instructions:** `3`

### `0x1000` `MOVAPS XMM0,xmmword ptr [RDX]`
### `0x1004` `JNZ 0x1000`
### `0x1006` `RET`
"""

    def test_scalar_qword_and_vector_loops_match_the_same_contiguous_copy(self) -> None:
        normalized = comparator.normalize_verified_contiguous_pointer_copy_pair(
            self.ghidra, self.generated, self.report
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        ghidra, generated = normalized
        self.assertEqual(ghidra, generated)
        self.assertIn("COPY_BYTES(destination, 0, source, 0, 0x30)", ghidra)
        self.assertEqual(100.0, comparator.similarity(
            comparator.canonicalize(ghidra), comparator.canonicalize(generated), precise=True
        )[0])

    def test_fast_pair_loader_applies_the_verified_copy_proof(self) -> None:
        report_text = self.report.replace(
            "## Low p-code",
            f"## Decompiled C\n```c\n{self.ghidra}```\n\n## Low p-code",
        )
        oracle_tokens, generated_tokens = comparator.load_pair(
            Path("copy_func.md"),
            Path("copy_func.cpp"),
            report_text=report_text,
            generated_source_text=self.generated,
            precise=False,
        )

        self.assertIsNotNone(oracle_tokens)
        self.assertEqual(oracle_tokens, generated_tokens)
        self.assertEqual(100.0, comparator.similarity(oracle_tokens or [], generated_tokens or [])[0])

    def test_copy_normalization_rejects_a_different_loop_extent_or_oracle_source(self) -> None:
        shorter_generated = self.generated.replace("iVar2 = 2;", "iVar2 = 1;")
        shifted_oracle = self.ghidra.replace("param_2[1]", "param_2[2]", 1)
        reordered_oracle = self.ghidra.replace(
            "uVar2 = param_2[1];\n    *param_1 = *param_2;",
            "*param_1 = *param_2;\n    uVar2 = param_2[1];",
        )

        self.assertIsNone(comparator.normalize_verified_contiguous_pointer_copy_pair(
            self.ghidra, shorter_generated, self.report
        ))
        self.assertIsNone(comparator.normalize_verified_contiguous_pointer_copy_pair(
            shifted_oracle, self.generated, self.report
        ))
        self.assertIsNone(comparator.normalize_verified_contiguous_pointer_copy_pair(
            reordered_oracle, self.generated, self.report
        ))


class VerifiedGlobalPointerInitializerNormalizationTest(unittest.TestCase):
    def setUp(self) -> None:
        self.ghidra = """void FUN_1000(void) {
    PTR_LAB_1000 = &LAB_2000;
    PTR_LAB_1008 = imported_handler;
    return;
}
"""
        self.generated = """void_t FUN_1000(void) {
    DAT_1000 = 0x2000;
    DAT_1008 = 0x3000;
    return;
}
"""
        self.report = """## Low p-code

### `0x1000` `LEA RAX,[0x2000]`

```text
RAX = COPY(0x2000:8)
```

### `0x1007` `MOV qword ptr [0x1000],RAX`

```text
ram[0x1000]:8 = COPY(RAX)
```

### `0x100e` `LEA RCX,[0x3000]`

```text
RCX = COPY(0x3000:8)
```

### `0x1015` `MOV qword ptr [0x1008],RCX`

```text
ram[0x1008]:8 = COPY(RCX)
```
"""

    def test_named_labels_and_imports_match_raw_pointer_constants(self) -> None:
        normalized = comparator.normalize_verified_global_pointer_initializers(
            self.ghidra, self.generated, self.report
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        self.assertEqual(comparator.canonicalize(normalized[0]), comparator.canonicalize(normalized[1]))

    def test_initializer_normalization_rejects_wrong_destination_or_value(self) -> None:
        wrong_destination = self.ghidra.replace("PTR_LAB_1008", "PTR_LAB_1010")
        wrong_value = self.generated.replace("0x3000", "0x3008")

        self.assertIsNone(
            comparator.normalize_verified_global_pointer_initializers(wrong_destination, self.generated, self.report)
        )
        self.assertIsNone(
            comparator.normalize_verified_global_pointer_initializers(self.ghidra, wrong_value, self.report)
        )

    def test_named_vtable_pointer_matches_raw_constant_and_ignores_unused_thiscall(self) -> None:
        ghidra = """void __thiscall FUN_1000(void) {
    PTR_vftable_1000 = (undefined *)&rage::scriptIdBase::vftable;
    return;
}
"""
        generated = """void_t FUN_1000(void) {
    DAT_1000 = 0x2000;
    return;
}
"""
        report = """## Low p-code

- **Original instructions:** `3`

### `0x1000` `LEA RAX,[0x2000]`

```text
RAX = COPY(0x2000:8)
```

### `0x1007` `MOV qword ptr [0x1000],RAX`

```text
ram[0x1000]:8 = COPY(RAX)
```
"""

        normalized = comparator.normalize_verified_global_pointer_initializers(ghidra, generated, report)

        self.assertIsNotNone(normalized)
        assert normalized is not None
        self.assertNotIn("__thiscall", normalized[0])
        self.assertEqual(
            comparator.canonicalize(normalized[0]),
            comparator.canonicalize(normalized[1]),
        )
        self.assertIsNone(
            comparator.normalize_verified_global_pointer_initializers(
                ghidra, generated.replace("0x2000", "0x2008"), report
            )
        )


class ExpandedComparisonReportPairingTest(unittest.TestCase):
    def test_matching_target_oracle_report_supplies_its_raw_instruction_evidence(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            reports = root / "reports"
            reports.mkdir()
            original_path = reports / "FUN_1000.md"
            target_path = reports / "FUN_2000.md"
            comparison_source = root / "functions" / "FUN_2000" / "FUN_2000.cpp"
            original = """# Function `thunk_FUN_2000` at `0x1000`

## Decompiled C

```c
void thunk_FUN_2000(void) { store_value(); return; }
```
"""
            target = """# Function `FUN_2000` at `0x2000`

## Decompiled C

```c
void FUN_2000(void) { store_value(); return; }
```
"""
            original_path.write_text(original, encoding="utf-8")
            target_path.write_text(target, encoding="utf-8")

            report_path, report_text = comparator.comparison_report_for_expanded_source(
                original_path, original, comparison_source, reports
            )

            self.assertEqual(target_path, report_path)
            self.assertEqual(target, report_text)

            mismatched_target = target.replace("store_value", "different_value")
            target_path.write_text(mismatched_target, encoding="utf-8")
            report_path, report_text = comparator.comparison_report_for_expanded_source(
                original_path, original, comparison_source, reports
            )
            self.assertEqual(original_path, report_path)
            self.assertEqual(original, report_text)


class VerifiedUnrecoveredIndirectThunkComparisonTest(unittest.TestCase):
    def test_verified_forwarder_compares_with_the_declared_thunk_target(self) -> None:
        tick = chr(96)
        report = f"""# Function `thunk_FUN_140000020` at `0x140000010`

## Function information

- **Body address count:** `4`
- **Function kind:** `thunk`
- **Thunk:** `true`

## Low p-code

- **Original instructions:** `1`

### `0x140000010` `JMP qword ptr [RSP + -0x8]`

## Decompiled C

```c
void thunk_FUN_140000020(void)
{{
  undefined8 UNRECOVERED_JUMPTABLE;
  /* WARNING: Could not recover jumptable at 0x140000010. Too many branches */
  /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)();
  return;
}}
```
"""
        target_source = "void FUN_140000020(int4 param_1) { store_value(param_1); return; }\n"
        target_report = (
            "# Function `FUN_140000020` at `0x140000020`\n\n"
            "## Decompiled C\n\n```c\n"
            + target_source
            + "```\n"
        )

        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source_root = root / "source"
            reports_root = root / "reports"
            wrapper_path = comparator.source_path(source_root, "140000010")
            target_path = comparator.source_path(source_root, "140000020")
            wrapper_report_path = reports_root / "FUN_140000010.md"
            target_report_path = reports_root / "FUN_140000020.md"
            wrapper_path.parent.mkdir(parents=True)
            target_path.parent.mkdir(parents=True)
            reports_root.mkdir(parents=True)
            wrapper_path.write_text(
                "void FUN_140000010(int4 param_1) { "
                "FUN_140000020(param_1); return; }\n",
                encoding="utf-8",
            )
            target_path.write_text(target_source, encoding="utf-8")
            wrapper_report_path.write_text(report, encoding="utf-8")
            target_report_path.write_text(target_report, encoding="utf-8")

            self.assertEqual("ghidra_unrecovered_control_flow", comparator.ghidra_report_status(report))
            self.assertEqual("140000020", comparator.direct_thunk_target_address(report))
            self.assertTrue(comparator.is_unrecovered_indirect_thunk_stub(report, "140000020"))

            comparison_source = comparator.expanded_thunk_comparison_source(
                report, wrapper_path, source_root, reports_root
            )
            self.assertEqual(target_path, comparison_source)

            comparison_report_path, comparison_report = comparator.comparison_report_for_expanded_source(
                wrapper_report_path, report, target_path, reports_root, source_root
            )
            self.assertEqual(target_report_path, comparison_report_path)
            self.assertEqual(target_report, comparison_report)

            ghidra_tokens, generated_tokens = comparator.load_pair(
                target_report_path,
                target_path,
                report_text=target_report,
                source_root=source_root,
            )
            self.assertIsNotNone(ghidra_tokens)
            self.assertEqual(100.0, comparator.similarity(ghidra_tokens or [], generated_tokens or [])[0])

    def test_does_not_expand_a_thunk_with_extra_generated_effects(self) -> None:
        tick = chr(96)
        report = f"""# Function `thunk_FUN_140000020` at `0x140000010`
- **Thunk:** `true`

## Low p-code
- **Original instructions:** `1`
### `0x140000010` `JMP qword ptr [RSP + -0x8]`

## Decompiled C
```c
void thunk_FUN_140000020(void) {{
  undefined8 UNRECOVERED_JUMPTABLE;
  /* WARNING: Could not recover jumptable at 0x140000010. Too many branches */
  (*UNRECOVERED_JUMPTABLE)();
  return;
}}
```
"""
        with tempfile.TemporaryDirectory() as temporary:
            source_root = Path(temporary)
            wrapper = comparator.source_path(source_root, "140000010")
            target = comparator.source_path(source_root, "140000020")
            wrapper.parent.mkdir(parents=True)
            target.parent.mkdir(parents=True)
            wrapper.write_text(
                "void FUN_140000010(int4 param_1) { log_value(param_1); "
                "FUN_140000020(param_1); return; }\n",
                encoding="utf-8",
            )
            target.write_text("void FUN_140000020(int4 param_1) { return; }\n", encoding="utf-8")

            self.assertIsNone(
                comparator.expanded_thunk_comparison_source(report, wrapper, source_root)
            )


    def test_does_not_expand_when_forwarder_drops_target_arguments(self) -> None:
        report = """# Function `thunk_FUN_140000020` at `0x140000010`
- **Thunk:** `true`

## Low p-code
- **Original instructions:** `1`
### `0x140000010` `JMP qword ptr [RSP + -0x8]`

## Decompiled C
```c
void thunk_FUN_140000020(void) {
  undefined8 UNRECOVERED_JUMPTABLE;
  /* WARNING: Could not recover jumptable at 0x140000010. Too many branches */
  (*UNRECOVERED_JUMPTABLE)();
  return;
}
```
"""
        with tempfile.TemporaryDirectory() as temporary:
            source_root = Path(temporary)
            wrapper = comparator.source_path(source_root, "140000010")
            target = comparator.source_path(source_root, "140000020")
            wrapper.parent.mkdir(parents=True)
            target.parent.mkdir(parents=True)
            wrapper.write_text(
                "void FUN_140000010(void) { FUN_140000020(); return; }\n",
                encoding="utf-8",
            )
            target.write_text(
                "void FUN_140000020(void* param_1, int4 param_2) { "
                "store_value(param_1, param_2); return; }\n",
                encoding="utf-8",
            )

            self.assertFalse(
                comparator.generated_forwarder_argument_count_matches_target(
                    wrapper.read_text(encoding="utf-8"), target.read_text(encoding="utf-8")
                )
            )
            self.assertIsNone(
                comparator.expanded_thunk_comparison_source(report, wrapper, source_root)
            )


class GeneratedReturnTemporaryThunkExpansionTest(unittest.TestCase):
    def test_expands_return_temporary_wrapper_when_ghidra_expands_direct_jmp_body(self) -> None:
        target_source = "int4 FUN_140000020(int4 param_1) { return param_1; }\n"
        wrapper_report = """# Function `thunk_FUN_140000020` at `0x140000010`
- **Thunk:** `true`

## Low p-code
- **Original instructions:** `1`
### `0x140000010` `JMP 0x140000020`

## Decompiled C
```c
int4 thunk_FUN_140000020(int4 param_1) { return param_1; }
```
"""
        target_report = (
            "# Function `FUN_140000020` at `0x140000020`\n\n"
            "## Decompiled C\n\n```c\n"
            + target_source
            + "```\n"
        )

        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source_root = root / "source"
            reports_root = root / "reports"
            wrapper_path = comparator.source_path(source_root, "140000010")
            target_path = comparator.source_path(source_root, "140000020")
            wrapper_report_path = reports_root / "FUN_140000010.md"
            target_report_path = reports_root / "FUN_140000020.md"
            wrapper_path.parent.mkdir(parents=True)
            target_path.parent.mkdir(parents=True)
            reports_root.mkdir(parents=True)
            wrapper_source = """int4 FUN_140000010(int4 param_1) {
  int4 iVar1;
  iVar1 = FUN_140000020(param_1);
  return iVar1;
}
"""
            wrapper_path.write_text(wrapper_source, encoding="utf-8")
            target_path.write_text(target_source, encoding="utf-8")
            wrapper_report_path.write_text(wrapper_report, encoding="utf-8")
            target_report_path.write_text(target_report, encoding="utf-8")

            self.assertTrue(comparator.is_direct_forwarding_thunk(wrapper_source, "140000020"))
            self.assertEqual("140000020", comparator.direct_forwarding_target_address(wrapper_source))

            comparison_source = comparator.expanded_thunk_comparison_source(
                wrapper_report, wrapper_path, source_root, reports_root
            )
            self.assertEqual(target_path, comparison_source)

            comparison_report_path, comparison_report = comparator.comparison_report_for_expanded_source(
                wrapper_report_path, wrapper_report, target_path, reports_root, source_root
            )
            self.assertEqual(target_report_path, comparison_report_path)
            ghidra_tokens, generated_tokens = comparator.load_pair(
                target_report_path,
                target_path,
                report_text=comparison_report,
                source_root=source_root,
            )
            self.assertIsNotNone(ghidra_tokens)
            self.assertEqual(100.0, comparator.similarity(ghidra_tokens or [], generated_tokens or [])[0])

    def test_rejects_return_temporary_wrapper_with_extra_effects(self) -> None:
        wrapper_source = """int4 FUN_140000010(int4 param_1) {
  int4 iVar1;
  audit(param_1);
  iVar1 = FUN_140000020(param_1);
  return iVar1;
}
"""

        self.assertFalse(comparator.is_direct_forwarding_thunk(wrapper_source, "140000020"))
        self.assertIsNone(comparator.direct_forwarding_target_address(wrapper_source))


class VerifiedGlobalTableLoadNormalizationTest(unittest.TestCase):
    def setUp(self) -> None:
        self.ghidra = """undefined8 FUN_1405256a8(ulonglong param_1) {
    return (&DAT_1420cd558)[param_1 & 0xffffffff];
}
"""
        self.generated = """undefined8 FUN_1405256a8(uint8 param_1) {
    return *(undefined8 *)((param_1 & 0xffffffff) * 8 + 0x1420cd558);
}
"""
        self.report = """### `0x1405256A8` `MOV EAX,ECX`
### `0x1405256AA` `LEA RCX,[0x1420cd558]`
### `0x1405256B1` `MOV RAX,qword ptr [RCX + RAX*0x8]`
"""

    def test_table_index_and_load_scale_match_instruction_evidence(self) -> None:
        normalized = comparator.normalize_verified_global_table_load(
            self.ghidra, self.generated, self.report
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        self.assertEqual(
            comparator.canonicalize(normalized[0]),
            comparator.canonicalize(normalized[1]),
        )

    def test_mismatched_global_base_or_index_is_not_normalized(self) -> None:
        wrong_base = self.report.replace("0x1420cd558", "0x1420cd560")
        wrong_index = self.generated.replace("0xffffffff", "0xfffffffe")

        self.assertIsNone(comparator.normalize_verified_global_table_load(self.ghidra, self.generated, wrong_base))
        self.assertIsNone(comparator.normalize_verified_global_table_load(self.ghidra, wrong_index, self.report))


class VerifiedGlobalArrayAccessNormalizationTest(unittest.TestCase):
    def setUp(self) -> None:
        self.ghidra = """int4 FUN_140001000(int4 index) {
    return (&DAT_140000100)[index];
}
"""
        self.generated = """int4 FUN_140001000(int4 index) {
    return *(int4 *)((int8)(int4)index * 4 + 0x140000100);
}
"""
        self.report = """### `0x140001000` `LEA RDI,[0x140000000]`
### `0x140001007` `MOV EAX,dword ptr [RDI + RCX*0x4 + 0x100]`
"""

    def test_array_syntax_matches_instruction_verified_raw_pointer_load(self) -> None:
        normalized = comparator.normalize_verified_global_array_accesses(
            self.ghidra, self.generated, self.report
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        self.assertEqual(
            comparator.canonicalize(normalized[0]),
            comparator.canonicalize(normalized[1]),
        )

    def test_mismatched_base_index_or_stride_is_not_normalized(self) -> None:
        wrong_base_evidence = self.report.replace("+ 0x100", "+ 0x104")
        clobbered_base = self.report.replace(
            "### `0x140001007`",
            "### `0x140001004` `MOV EDI,ECX`\n### `0x140001007`",
        )
        wrong_index = self.generated.replace("index * 4", "other_index * 4")
        wrong_stride = self.generated.replace("index * 4", "index * 8")

        self.assertIsNone(
            comparator.normalize_verified_global_array_accesses(
                self.ghidra, self.generated, wrong_base_evidence
            )
        )
        self.assertIsNone(
            comparator.normalize_verified_global_array_accesses(
                self.ghidra, self.generated, clobbered_base
            )
        )
        self.assertIsNone(
            comparator.normalize_verified_global_array_accesses(
                self.ghidra, wrong_index, self.report
            )
        )
        self.assertIsNone(
            comparator.normalize_verified_global_array_accesses(
                self.ghidra, wrong_stride, self.report
            )
        )

    def test_indexed_array_stores_are_not_rewritten_as_loads(self) -> None:
        ghidra_store = """void FUN_140001000(int4 index, int4 value) {
    (&DAT_140000100)[index] = value;
}
"""
        generated_store = """void FUN_140001000(int4 index, int4 value) {
    *(int4 *)((int8)index * 4 + 0x140000100) = value;
}
"""

        self.assertIsNone(
            comparator.normalize_verified_global_array_accesses(
                ghidra_store, generated_store, self.report
            )
        )


class VerifiedParameterClassDataAccessNormalizationTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary_directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary_directory.cleanup)
        self.source_root = Path(self.temporary_directory.name)
        header = self.source_root / "types" / "ghidra" / "classdatatypes" / "types_000.h"
        header.parent.mkdir(parents=True)
        header.write_text(
            """namespace ClassDataTypes {
struct ClipUID_data {
    uint64_t offset_0x10; // offset 16 | verified fixture
    uint32_t offset_0x18; // offset 24 | verified fixture
};
static_assert(sizeof(ClipUID_data) == 32, "fixture size");
static_assert(offsetof(ClipUID_data, offset_0x10) == 16, "fixture field");
static_assert(offsetof(ClipUID_data, offset_0x18) == 24, "fixture field");
struct ClipUID {
    uint64_t vftablePtr; // offset 0 | verified fixture
    ClipUID_data ClipUID_data; // offset 8 | verified fixture
};
static_assert(sizeof(ClipUID) == 40, "fixture size");
static_assert(offsetof(ClipUID, vftablePtr) == 0, "fixture field");
static_assert(offsetof(ClipUID, ClipUID_data) == 8, "fixture field");
}
""",
            encoding="utf-8",
        )
        comparator.cached_verified_type_layouts.cache_clear()
        self.addCleanup(comparator.cached_verified_type_layouts.cache_clear)
        self.ghidra = """undefined8 FUN_1000(ClipUID *param_1) {
    *(undefined8 *)&(param_1->ClipUID_data).field_0x10 = 0;
    (param_1->ClipUID_data).offset_0x18 = 0;
    return 0;
}
"""
        self.generated = """undefined8 FUN_1000(ClipUID *param_1) {
    *(undefined8 *)((int8)param_1 + 0x18) = 0;
    *(undefined4 *)((int8)param_1 + 0x20) = 0;
    return 0;
}
"""

    def test_nested_class_data_fields_match_verified_raw_parameter_offsets(self) -> None:
        normalized = comparator.normalize_verified_parameter_class_data_accesses(
            self.ghidra, self.generated, self.source_root
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        self.assertEqual(
            comparator.canonicalize(normalized[0]),
            comparator.canonicalize(normalized[1]),
        )
        self.assertIn("MEM8(param_1, 0x18)", normalized[0])
        self.assertIn("MEM4(param_1, 0x20)", normalized[1])

    def test_unmatched_offset_and_unasserted_member_are_left_untouched(self) -> None:
        wrong_access = self.generated.replace("+ 0x18", "+ 0x1c")
        normalized = comparator.normalize_verified_parameter_class_data_accesses(
            self.ghidra, wrong_access, self.source_root
        )
        self.assertIsNotNone(normalized)
        assert normalized is not None
        self.assertIn("+ 0x1c", normalized[1])
        self.assertIn("field_0x10", normalized[0])

        header = self.source_root / "types" / "ghidra" / "classdatatypes" / "types_000.h"
        header.write_text(
            header.read_text(encoding="utf-8").replace(
                "offsetof(ClipUID, ClipUID_data) == 8", "offsetof(ClipUID, ClipUID_data) == 4"
            ),
            encoding="utf-8",
        )
        comparator.cached_verified_type_layouts.cache_clear()
        self.assertIsNone(
            comparator.normalize_verified_parameter_class_data_accesses(
                self.ghidra, self.generated, self.source_root
            )
        )


class IndexedGlobalVectorCopyNormalizationTest(unittest.TestCase):
    def setUp(self) -> None:
        self.ghidra = """void FUN_140557c9c(undefined8 *param_1, undefined8 *param_2,
        undefined8 *param_3, undefined8 *param_4) {
    undefined8 *puVar1;
    undefined8 uVar2;
    longlong lVar3;
    lVar3 = (longlong)(int)DAT_1420cde08;
    if (DAT_1420cde08 < 0xe0d) {
        uVar2 = param_1[1];
        puVar1 = (undefined8 *)(DAT_1420cd9d8 + lVar3 * 0x10);
        *puVar1 = *param_1;
        puVar1[1] = uVar2;
        uVar2 = param_2[1];
        puVar1 = (undefined8 *)(DAT_1420cd9d8 + (lVar3 + 1) * 0x10);
        *puVar1 = *param_2;
        puVar1[1] = uVar2;
        uVar2 = param_3[1];
        puVar1 = (undefined8 *)(DAT_1420cd9d8 + (lVar3 + 2) * 0x10);
        *puVar1 = *param_3;
        puVar1[1] = uVar2;
        uVar2 = param_4[1];
        puVar1 = (undefined8 *)(DAT_1420cd9d8 + (lVar3 + 3) * 0x10);
        *puVar1 = *param_4;
        puVar1[1] = uVar2;
        DAT_1420cde08 = DAT_1420cde08 + 4;
    }
    return;
}
"""
        self.generated = """void FUN_140557c9c(undefined1 (*param_1) [16], undefined1 (*param_2) [16],
        undefined1 (*param_3) [16], undefined1 (*param_4) [16]) {
    int8 iVar1;
    iVar1 = (int8)(int4)DAT_1420cde08;
    if (DAT_1420cde08 < 0xe0d) {
        *(undefined1 (*) [16])(DAT_1420cd9d8 + iVar1 * 0x10) = *param_1;
        *(undefined1 (*) [16])(DAT_1420cd9d8 + (iVar1 + 1) * 0x10) = *param_2;
        *(undefined1 (*) [16])(DAT_1420cd9d8 + (iVar1 + 2) * 0x10) = *param_3;
        *(undefined1 (*) [16])(DAT_1420cd9d8 + (iVar1 + 3) * 0x10) = *param_4;
        DAT_1420cde08 = DAT_1420cde08 + 4;
    }
    return;
}
"""
        self.report = """### `0x140557CAA` `MOVAPS XMM0,xmmword ptr [RCX]`
### `0x140557CC4` `MOVAPS xmmword ptr [RAX + R10*0x8],XMM0`
### `0x140557CC9` `MOVAPS XMM0,xmmword ptr [RDX]`
### `0x140557CD3` `MOVAPS xmmword ptr [RAX + RCX*0x8],XMM0`
### `0x140557CD7` `MOVAPS XMM0,xmmword ptr [R8]`
### `0x140557CE1` `MOVAPS xmmword ptr [RAX + RDX*0x8],XMM0`
### `0x140557CE5` `MOVAPS XMM0,xmmword ptr [R9]`
### `0x140557CEF` `MOVAPS xmmword ptr [RAX + R8*0x8],XMM0`
### `0x140557CB3` `MOV RAX,qword ptr [0x1420cd9d8]`
### `0x140557CCC` `MOV RAX,qword ptr [0x1420cd9d8]`
"""

    def test_matches_four_scalarized_qword_pairs_to_verified_vector_stores(self) -> None:
        normalized = comparator.normalize_verified_indexed_global_vector_writes(
            self.ghidra, self.generated, self.report
        )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        normalized_ghidra, normalized_generated = normalized
        self.assertEqual(4, normalized_ghidra.count("BLOCK_COPY_16"))
        self.assertEqual(
            comparator.canonicalize(normalized_ghidra),
            comparator.canonicalize(normalized_generated),
        )

    def test_rejects_copy_when_raw_vector_store_evidence_is_incomplete(self) -> None:
        incomplete_report = self.report.replace(
            "MOVAPS xmmword ptr [RAX + R8*0x8],XMM0", "MOVAPS xmmword ptr [RBX + R8*0x8],XMM0"
        )

        self.assertIsNone(
            comparator.normalize_verified_indexed_global_vector_writes(
                self.ghidra, self.generated, incomplete_report
            )
        )


class TypedPointerReturnNormalizationTest(unittest.TestCase):
    """Test pointer-index scaling only when a generated ABI header and oracle LEA prove its byte stride."""

    def test_typed_this_return_matches_verified_generated_byte_offset(self) -> None:
        """A class pointer increment can be compared as bytes when sizeof and low-pcode LEA agree."""
        ghidra = """CEntityDrawDataPedProps<6,3> * FUN_140001000(
    CEntityDrawDataPedProps<6,3> *this) {
    return this + 0xd0;
}
"""
        generated = """ClassDataTypes::CEntityDrawDataPedProps_6_3_::CEntityDrawDataPedProps_6_3_*
FUN_140001000(void) {
    return (ClassDataTypes::CEntityDrawDataPedProps_6_3_::CEntityDrawDataPedProps_6_3_*)
           ((int8)this + 0x680);
}
"""
        raw_report = "### `0x140001000` `LEA RAX,[RCX + 0x680]`"
        with tempfile.TemporaryDirectory() as temporary:
            source_root = Path(temporary)
            header_path = source_root / "functions" / "FUN_140001000" / "FUN_140001000.h"
            type_path = source_root / "types" / "ghidra" / "classdatatypes" / "types_001.h"
            header_path.parent.mkdir(parents=True)
            type_path.parent.mkdir(parents=True)
            header_path.write_text('#include "types/ghidra/classdatatypes/types_001.h"\n', encoding="utf-8")
            type_path.write_text(
                "static_assert(sizeof(CEntityDrawDataPedProps_6_3_) == 8, \"verified stride\");\n",
                encoding="utf-8",
            )

            normalized = comparator.normalize_verified_typed_pointer_return(
                ghidra, generated, raw_report, header_path.with_suffix(".cpp"), source_root
            )
            mismatched_report = "### `0x140001000` `LEA RAX,[RCX + 0x678]`"
            rejected = comparator.normalize_verified_typed_pointer_return(
                ghidra, generated, mismatched_report, header_path.with_suffix(".cpp"), source_root
            )

        self.assertIsNotNone(normalized)
        assert normalized is not None
        left = comparator.canonicalize(normalized[0])
        right = comparator.canonicalize(normalized[1])
        self.assertEqual(left, right)
        self.assertEqual(100.0, comparator.similarity(left, right, precise=True)[0])
        self.assertIsNone(rejected)


class GhidraReportStatusTest(unittest.TestCase):
    def test_push_only_metadata_does_not_score_c_body_with_following_logic(self) -> None:
        report = """# Function `FUN_140000000` at `0x140000000`

## Function information

- **Signature:** `undefined FUN_140000000(void)`
- **Body ranges:** `0x140000000-0x140000000`
- **Body address count:** `1`

## Low p-code

- **Original instructions:** `1`

### `0x140000000` `PUSH RBP`

```text
STORE(0x1B1:8, RSP, RBP)
```

## Decompiled C

```c
void FUN_140000000(longlong *param_1) {
    if (param_1[10] != 0) {
        call_virtual();
    }
    return;
}
```
"""

        self.assertEqual("ghidra_body_extent_mismatch", comparator.ghidra_report_status(report))

    def test_two_address_push_only_metadata_does_not_score_wrapper_body(self) -> None:
        report = """# Function `FUN_140000000` at `0x140000000`

## Function information

- **Body address count:** `2`

## Low p-code

- **Original instructions:** `1`

### `0x140000000` `PUSH RBP`

## Decompiled C

```c
void FUN_140000000(longlong param_1, undefined8 param_2) {
    FUN_140000010(param_2, *(undefined8 *)(param_1 + 0xa0),
                  *(undefined4 *)(param_1 + 0x130));
    return;
}
```
"""

        self.assertEqual("ghidra_body_extent_mismatch", comparator.ghidra_report_status(report))

    def test_trivial_push_only_body_remains_comparable(self) -> None:
        report = """## Function information

- **Body address count:** `1`

## Low p-code

- **Original instructions:** `1`

### `0x140000000` `PUSH RBP`

## Decompiled C

```c
void function(void) { return; }
```
"""

        self.assertIsNone(comparator.ghidra_report_status(report))

    def test_unrecovered_jumptable_warning_is_scored_and_kept_as_a_triage_flag(self) -> None:
        report = """## Decompiled C

```c
void function(void)
{
    /* WARNING: Could not recover jumptable at 0x140000000. Too many branches */
    /* WARNING: Treating indirect jump as call */
    target();
}
```
"""
        status = comparator.ghidra_report_status(report)
        self.assertEqual("ghidra_unrecovered_control_flow", status)
        self.assertTrue(comparator.ghidra_report_is_scoreable(status))

    def test_only_missing_or_failed_ghidra_c_output_is_unscoreable(self) -> None:
        self.assertFalse(comparator.ghidra_report_is_scoreable("missing_ghidra_code"))
        self.assertFalse(comparator.ghidra_report_is_scoreable("ghidra_decompilation_failed"))
        self.assertTrue(comparator.ghidra_report_is_scoreable("ghidra_partial_resolution_warning"))
        self.assertTrue(comparator.ghidra_report_is_scoreable("ghidra_body_extent_mismatch"))
        self.assertTrue(comparator.ghidra_report_is_scoreable(None))

    def test_partial_resolution_warning_is_classified(self) -> None:
        report = """## Decompiled C

```c
void function(void)
{
    /* WARNING: Ignoring partial resolution of indirect call at 0x140000000 */
    target();
}
```
"""
        self.assertEqual("ghidra_partial_resolution_warning", comparator.ghidra_report_status(report))

    def test_ordinary_decompilation_remains_comparable(self) -> None:
        report = """## Decompiled C

```c
void function(void)
{
    target();
}
```
"""
        self.assertIsNone(comparator.ghidra_report_status(report))

    def test_target_source_is_used_only_when_ghidra_expands_the_thunk(self) -> None:
        report = """# Function `thunk_FUN_14000132c` at `0x14000102C`

- **Thunk:** `true`

## Decompiled C

```c
void thunk_FUN_14000132c(longlong param_1) {
    if (param_1 != 0) {
        param_1 = param_1 + 8;
    }
    return;
}
```
"""
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            wrapper = comparator.source_path(root, "14000102C")
            target = comparator.source_path(root, "14000132C")
            wrapper.parent.mkdir(parents=True)
            target.parent.mkdir(parents=True)
            wrapper.write_text(
                "void FUN_14000102c(int8 param_1) { FUN_14000132c(param_1); return; }\n",
                encoding="utf-8",
            )
            target.write_text(
                "void FUN_14000132c(int8 param_1) { if (param_1 != 0) { param_1 = param_1 + 8; } return; }\n",
                encoding="utf-8",
            )

            self.assertEqual(
                target,
                comparator.expanded_thunk_comparison_source(report, wrapper, root),
            )

            wrapper_report = report.replace(
                "void thunk_FUN_14000132c(longlong param_1) {\n"
                "    if (param_1 != 0) {\n"
                "        param_1 = param_1 + 8;\n"
                "    }\n"
                "    return;\n"
                "}",
                "void thunk_FUN_14000132c(void) { FUN_14000132c(); return; }",
            )
            wrapper.write_text(
                "void FUN_14000102c(void) { FUN_14000132c(); return; }\n",
                encoding="utf-8",
            )
            self.assertEqual(
                wrapper,
                comparator.expanded_thunk_comparison_source(wrapper_report, wrapper, root),
            )

            wrapper.write_text(
                "void FUN_14000102c(int8 param_1) { FUN_14000132c(); return; }\n",
                encoding="utf-8",
            )
            self.assertEqual(
                wrapper,
                comparator.expanded_thunk_comparison_source(wrapper_report, wrapper, root),
            )
            self.assertIsNone(comparator.expanded_thunk_comparison_source(report, wrapper, root))

    def test_single_direct_jmp_expanded_by_ghidra_compares_against_generated_target(self) -> None:
        report = """# Function `FUN_14000102c` at `0x14000102C`

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

### `0x14000102C` `JMP 0x14000132c`

```text
BRANCH(ram[0x14000132C]:8)
```

## Decompiled C

```c
void FUN_14000102c(void) {
    if (condition) {
        target_effect();
    }
    return;
}
```
"""
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            wrapper = comparator.source_path(root, "14000102C")
            target = comparator.source_path(root, "14000132C")
            wrapper.parent.mkdir(parents=True)
            target.parent.mkdir(parents=True)
            wrapper.write_text(
                "void FUN_14000102c(void) { FUN_14000132c(); return; }\n",
                encoding="utf-8",
            )
            target.write_text(
                "void FUN_14000132c(void) { if (condition) { target_effect(); } return; }\n",
                encoding="utf-8",
            )

            self.assertEqual("14000132C", comparator.direct_single_jmp_target_address(report))
            self.assertEqual(
                target,
                comparator.expanded_thunk_comparison_source(report, wrapper, root),
            )

    def test_expanded_thunk_follows_multiple_generated_forwarding_hops(self) -> None:
        report = """# Function `thunk_FUN_14000132c` at `0x14000102C`

## Function information

- **Body address count:** `5`
- **Function kind:** `thunk`
- **Thunk:** `true`

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

### `0x14000102C` `JMP 0x140001100`

```text
BRANCH(ram[0x140001100]:8)
```

## Decompiled C

```c
void thunk_FUN_14000132c(void) {
    if (condition) {
        target_effect();
    }
    return;
}
```
"""
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            wrapper = comparator.source_path(root, "14000102C")
            middle = comparator.source_path(root, "140001100")
            target = comparator.source_path(root, "14000132C")
            for path in (wrapper, middle, target):
                path.parent.mkdir(parents=True)
            wrapper.write_text(
                "void FUN_14000102c(void) { FUN_140001100(); return; }\n", encoding="utf-8"
            )
            middle.write_text(
                "void FUN_140001100(void) { FUN_14000132c(); return; }\n", encoding="utf-8"
            )
            target.write_text(
                "void FUN_14000132c(void) { if (condition) { target_effect(); } return; }\n",
                encoding="utf-8",
            )

            self.assertEqual(
                target,
                comparator.expanded_thunk_comparison_source(report, wrapper, root, root / "reports"),
            )

    def test_expanded_thunk_accepts_verified_alias_to_end_of_ghidra_jmp_chain(self) -> None:
        oracle_body = """void FUN_14000102c(int8 param_1) {
    if (param_1 != 0) {
        target_effect(param_1);
    }
    return;
}"""
        root_report = f"""# Function `FUN_14000102c` at `0x14000102C`

## Low p-code

- **Original instructions:** `1`

### `0x14000102C` `JMP 0x140001100`

```text
BRANCH(ram[0x140001100]:8)
```

## Decompiled C

```c
{oracle_body}
```
"""
        middle_report = f"""# Function `thunk_FUN_140001400` at `0x140001100`

- **Thunk:** `true`

## Low p-code

- **Original instructions:** `1`

### `0x140001100` `JMP 0x140001200`

```text
BRANCH(ram[0x140001200]:8)
```

## Decompiled C

```c
{oracle_body.replace('FUN_14000102c', 'thunk_FUN_140001400')}
```
"""
        final_thunk_report = f"""# Function `thunk_FUN_140001400` at `0x140001200`

- **Thunk:** `true`

## Low p-code

- **Original instructions:** `1`

### `0x140001200` `JMP 0x140001400`

```text
BRANCH(ram[0x140001400]:8)
```

## Decompiled C

```c
{oracle_body.replace('FUN_14000102c', 'thunk_FUN_140001400')}
```
"""
        terminal_report = f"""# Function `FUN_140001400` at `0x140001400`

## Decompiled C

```c
{oracle_body.replace('FUN_14000102c', 'FUN_140001400')}
```
"""
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source_root = root / "sources"
            reports_root = root / "reports"
            reports_root.mkdir()
            wrapper = comparator.source_path(source_root, "14000102C")
            middle = comparator.source_path(source_root, "140001100")
            final_thunk = comparator.source_path(source_root, "140001200")
            terminal = comparator.source_path(source_root, "140001400")
            for path in (wrapper, middle, final_thunk, terminal):
                path.parent.mkdir(parents=True)
            wrapper.write_text(
                "void FUN_14000102c(int8 param_1) { FUN_140001100(param_1); return; }\n", encoding="utf-8"
            )
            middle.write_text(
                "void FUN_140001100(int8 param_1) { FUN_140001200(param_1); return; }\n", encoding="utf-8"
            )
            final_thunk.write_text(
                "void FUN_140001200(int8 param_1) { FUN_140001400(param_1); return; }\n", encoding="utf-8"
            )
            terminal.write_text(
                "void FUN_140001400(int8 param_1) { if (param_1 != 0) { target_effect(param_1); } return; }\n",
                encoding="utf-8",
            )
            (reports_root / "FUN_140001100.md").write_text(middle_report, encoding="utf-8")
            (reports_root / "FUN_140001200.md").write_text(final_thunk_report, encoding="utf-8")
            (reports_root / "FUN_140001400.md").write_text(terminal_report, encoding="utf-8")

            self.assertTrue(comparator.ghidra_direct_jmp_chain_reaches("140001200", "140001400", reports_root))
            self.assertEqual(
                terminal,
                comparator.expanded_thunk_comparison_source(root_report, wrapper, source_root, reports_root),
            )

            # If any raw JMP in the chain fails to reach the alias named by Ghidra, retain the immediate wrapper.
            (reports_root / "FUN_140001200.md").write_text(
                final_thunk_report.replace("JMP 0x140001400", "JMP 0x140001500").replace(
                    "ram[0x140001400]", "ram[0x140001500]"
                ),
                encoding="utf-8",
            )
            self.assertFalse(comparator.ghidra_direct_jmp_chain_reaches("140001200", "140001400", reports_root))
            self.assertEqual(
                middle,
                comparator.expanded_thunk_comparison_source(root_report, wrapper, source_root, reports_root),
            )

    def test_verified_thunk_alias_matches_generated_forwarding_chain(self) -> None:
        report = """# Function `thunk_FUN_14000132c` at `0x14000102C`

- **Function kind:** `thunk`
- **Thunk:** `true`

## Low p-code

- **Original instructions:** `1`

### `0x14000102C` `JMP 0x140001100`

```text
BRANCH(ram[0x140001100]:8)
```

## Decompiled C

```c
void thunk_FUN_14000132c(void) {
    thunk_FUN_14000132c();
    return;
}
```
"""
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            wrapper = comparator.source_path(root, "14000102C")
            middle = comparator.source_path(root, "140001100")
            target = comparator.source_path(root, "14000132C")
            for path in (wrapper, middle, target):
                path.parent.mkdir(parents=True)
            wrapper.write_text(
                "void_t FUN_14000102c(void) { FUN_140001100(); return; }\n", encoding="utf-8"
            )
            middle.write_text(
                "void_t FUN_140001100(void) { FUN_14000132c(); return; }\n", encoding="utf-8"
            )
            target.write_text("void_t FUN_14000132c(void) { return; }\n", encoding="utf-8")

            report_path = root / "reports" / "FUN_14000102C.md"
            ghidra_tokens, generated_tokens = comparator.load_pair(
                report_path, wrapper, report_text=report, source_root=root
            )

            self.assertIsNotNone(ghidra_tokens)
            self.assertIsNotNone(generated_tokens)
            assert ghidra_tokens is not None and generated_tokens is not None
            score = comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0]
            self.assertGreaterEqual(score, 75.0)

            middle.write_text(
                "void_t FUN_140001100(void) { FUN_140001200(); return; }\n", encoding="utf-8"
            )
            comparator.source_path(root, "140001200").parent.mkdir(parents=True)
            comparator.source_path(root, "140001200").write_text(
                "void_t FUN_140001200(void) { return; }\n", encoding="utf-8"
            )
            source = wrapper.read_text(encoding="utf-8")
            self.assertIsNone(
                comparator.normalize_verified_thunk_forwarder_pair(report, comparator.extract_ghidra_function(report),
                                                                     source, wrapper, root)
            )

    def test_direct_jmp_expansion_requires_one_complete_instruction(self) -> None:
        report = """## Low p-code

- **Original instructions:** `2`

### `0x14000102C` `JMP 0x14000132c`
"""
        self.assertIsNone(comparator.direct_single_jmp_target_address(report))

    def test_single_direct_jmp_keeps_wrapper_comparison_when_ghidra_keeps_wrapper(self) -> None:
        report = """## Low p-code

- **Original instructions:** `1`

### `0x14000102C` `JMP 0x14000132c`

## Decompiled C

```c
void FUN_14000102c(void) { FUN_14000132c(); return; }
```
"""
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            wrapper = comparator.source_path(root, "14000102C")
            target = comparator.source_path(root, "14000132C")
            wrapper.parent.mkdir(parents=True)
            target.parent.mkdir(parents=True)
            wrapper.write_text(
                "void FUN_14000102c(void) { FUN_14000132c(); return; }\n",
                encoding="utf-8",
            )
            target.write_text(
                "void FUN_14000132c(void) { target_effect(); extra_effect(); return; }\n",
                encoding="utf-8",
            )

            self.assertEqual(
                wrapper,
                comparator.expanded_thunk_comparison_source(report, wrapper, root),
            )

    def test_direct_jmp_chain_expands_only_to_oracle_identical_body(self) -> None:
        oracle_body = """void FUN_14000102c(void) {
    LOCK();
    UNLOCK();
    (*(code *)&LAB_140001400)();
    return;
}
"""
        report = f"""# Function `FUN_14000102c` at `0x14000102C`

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

### `0x14000102C` `JMP 0x14000132c`

```text
BRANCH(ram[0x14000132C]:8)
```

## Decompiled C

```c
{oracle_body}```
"""
        intermediate_report = f"""# Function `thunk_FUN_140001330` at `0x14000132C`

- **Thunk:** `true`

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

### `0x14000132C` `JMP 0x140001330`

```text
BRANCH(ram[0x140001330]:8)
```

## Decompiled C

```c
{oracle_body.replace('FUN_14000102c', 'FUN_140001330')}```
"""
        terminal_report = f"""# Function `FUN_140001330` at `0x140001330`

## Decompiled C

```c
{oracle_body.replace('FUN_14000102c', 'FUN_140001330')}```
"""
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source_root = root / "sources"
            reports_root = root / "reports"
            wrapper = comparator.source_path(source_root, "14000102C")
            intermediate = comparator.source_path(source_root, "14000132C")
            terminal = comparator.source_path(source_root, "140001330")
            wrapper.parent.mkdir(parents=True)
            intermediate.parent.mkdir(parents=True)
            terminal.parent.mkdir(parents=True)
            reports_root.mkdir()
            wrapper.write_text("void FUN_14000102c(void) { FUN_14000132c(); return; }\n", encoding="utf-8")
            intermediate.write_text("void FUN_14000132c(void) { FUN_140001330(); return; }\n", encoding="utf-8")
            terminal.write_text("void_t FUN_140001330(void) { LOCK(); UNLOCK(); halt_missing(); }\n", encoding="utf-8")
            (reports_root / "FUN_14000132C.md").write_text(intermediate_report, encoding="utf-8")
            (reports_root / "FUN_140001330.md").write_text(terminal_report, encoding="utf-8")

            self.assertEqual(
                terminal,
                comparator.expanded_thunk_comparison_source(report, wrapper, source_root, reports_root),
            )

            different_body = terminal_report.replace("LAB_140001400", "LAB_140001500")
            (reports_root / "FUN_140001330.md").write_text(different_body, encoding="utf-8")
            self.assertEqual(
                intermediate,
                comparator.expanded_thunk_comparison_source(report, wrapper, source_root, reports_root),
            )


class NamedGhidraThunkChainExpansionTest(unittest.TestCase):
    def _write_named_thunk_report(self, reports_root: Path, entry: str, target: str, body: str) -> Path:
        report = f"""# Function `rand` at `0x{entry}`

## Function information

- **Body address count:** `5`
- **Function kind:** `thunk`
- **Thunk:** `true`

## Low p-code

- **Original instructions:** `1`

### `0x{entry}` `JMP 0x{target}`

```text
BRANCH(ram[0x{target}]:8)
```

## Decompiled C

```c
{body}
```
"""
        path = reports_root / f"FUN_{entry}.md"
        path.write_text(report, encoding="utf-8")
        return path

    def test_named_thunks_follow_only_matching_generated_jmp_edges_to_expanded_body(self) -> None:
        first, middle, target = "140001000", "140001100", "140001200"
        oracle_body = """int __cdecl rand(void) {
    uint value;
    value = 1;
    return value;
}"""
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source_root = root / "sources"
            reports_root = root / "reports"
            reports_root.mkdir()
            wrapper = comparator.source_path(source_root, first)
            middle_source = comparator.source_path(source_root, middle)
            terminal = comparator.source_path(source_root, target)
            for path in (wrapper, middle_source, terminal):
                path.parent.mkdir(parents=True)
            wrapper.write_text(
                f"int FUN_{first}(void) {{ int iVar1; iVar1 = FUN_{middle}(); return iVar1; }}\n",
                encoding="utf-8",
            )
            middle_source.write_text(
                f"int FUN_{middle}(void) {{ int iVar1; iVar1 = FUN_{target}(); return iVar1; }}\n",
                encoding="utf-8",
            )
            terminal.write_text(f"int FUN_{target}(void) {{ return 1; }}\n", encoding="utf-8")
            root_report = self._write_named_thunk_report(reports_root, first, middle, oracle_body)
            self._write_named_thunk_report(reports_root, middle, target, oracle_body)
            terminal_report = reports_root / f"FUN_{target}.md"
            terminal_report.write_text(
                f"# Function `rand` at `0x{target}`\n\n## Decompiled C\n\n```c\n{oracle_body}\n```\n",
                encoding="utf-8",
            )

            root_text = root_report.read_text(encoding="utf-8")
            self.assertIsNone(comparator.direct_thunk_target_address(root_text))
            self.assertEqual(middle, comparator.direct_single_jmp_target_address(root_text))
            self.assertEqual(
                terminal,
                comparator.expanded_thunk_comparison_source(root_text, wrapper, source_root, reports_root),
            )

            # The same oracle-only alias is insufficient if generated code adds an observable side effect.
            middle_source.write_text(
                f"int FUN_{middle}(void) {{ record_effect(); return FUN_{target}(); }}\n",
                encoding="utf-8",
            )
            self.assertEqual(
                middle_source,
                comparator.expanded_thunk_comparison_source(root_text, wrapper, source_root, reports_root),
            )

    def test_named_thunk_can_follow_exact_low_pcode_edge_to_matching_import_symbol(self) -> None:
        first, middle, target = "140002000", "140002100", "141705A10"
        oracle_body = """int __cdecl rand(void) {
    uint value;
    value = 1;
    return value;
}"""
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source_root = root / "sources"
            reports_root = root / "reports"
            reports_root.mkdir()
            wrapper = comparator.source_path(source_root, first)
            middle_source = comparator.source_path(source_root, middle)
            terminal = comparator.source_path(source_root, target)
            for path in (wrapper, middle_source, terminal):
                path.parent.mkdir(parents=True)
            wrapper.write_text(
                f"int FUN_{first}(void) {{ int iVar1; iVar1 = FUN_{middle}(); return iVar1; }}\n",
                encoding="utf-8",
            )
            middle_source.write_text(
                f"int4 __cdecl FUN_{middle}(void) {{ int4 iVar1; iVar1 = rand(); return iVar1; }}\n",
                encoding="utf-8",
            )
            terminal.write_text(
                "int4 __cdecl rand(void) { uint4 value; value = 1; return value; }\n",
                encoding="utf-8",
            )
            root_report = self._write_named_thunk_report(reports_root, first, middle, oracle_body)
            self._write_named_thunk_report(reports_root, middle, target, oracle_body)
            (reports_root / f"FUN_{target}.md").write_text(
                f"# Function `rand` at `0x{target}`\n\n"
                "## Function information\n\n- **Thunk:** `false`\n\n"
                f"## Decompiled C\n\n```c\n{oracle_body}\n```\n",
                encoding="utf-8",
            )

            root_text = root_report.read_text(encoding="utf-8")
            self.assertEqual(
                terminal,
                comparator.expanded_thunk_comparison_source(root_text, wrapper, source_root, reports_root),
            )

            middle_source.write_text(
                f"int4 __cdecl FUN_{middle}(void) {{ return other_rand(); }}\n",
                encoding="utf-8",
            )
            self.assertEqual(
                middle_source,
                comparator.expanded_thunk_comparison_source(root_text, wrapper, source_root, reports_root),
            )

            middle_source.write_text(
                f"int4 __cdecl FUN_{middle}(void) {{ int4 iVar1; iVar1 = rand(); return iVar1; }}\n",
                encoding="utf-8",
            )
            target_report = reports_root / f"FUN_{target}.md"
            target_report.write_text(
                target_report.read_text(encoding="utf-8").replace(
                    f"0x{target}", "0x141705A11", 1
                ),
                encoding="utf-8",
            )
            self.assertEqual(
                middle_source,
                comparator.expanded_thunk_comparison_source(root_text, wrapper, source_root, reports_root),
            )

            target_report.write_text(
                f"# Function `rand` at `0x{target}`\n\n"
                "## Function information\n\n- **Thunk:** `false`\n\n"
                f"## Decompiled C\n\n```c\n{oracle_body}\n```\n",
                encoding="utf-8",
            )
            middle_source.write_text(
                f"int4 __cdecl FUN_{middle}(void) {{ record_effect(); return rand(); }}\n",
                encoding="utf-8",
            )
            self.assertEqual(
                middle_source,
                comparator.expanded_thunk_comparison_source(root_text, wrapper, source_root, reports_root),
            )


class VerifiedDirectJmpConstantReturnNormalizationTest(unittest.TestCase):
    def _write_fixture(
        self,
        root: Path,
        *,
        wrapper_body: str | None = None,
        target_value: int = 1,
        target_instructions: str | None = None,
    ) -> tuple[Path, Path, Path]:
        source_root = root / "sources"
        reports_root = root / "reports"
        wrapper = comparator.source_path(source_root, "140000000")
        target = comparator.source_path(source_root, "140001000")
        wrapper.parent.mkdir(parents=True)
        target.parent.mkdir(parents=True)
        reports_root.mkdir()
        if wrapper_body is None:
            wrapper_body = """undefined1 uVar1;
  uVar1 = rage::sysMemAllocator::vfunction19(this);
  return uVar1;"""
        wrapper.write_text(
            "undefined1 __thiscall FUN_140000000(rage::sysMemAllocator * this) {\n"
            + wrapper_body
            + "\n}\n",
            encoding="utf-8",
        )
        target.write_text(
            f"undefined1 __thiscall vfunction19(void) {{ return {target_value}; }}\n",
            encoding="utf-8",
        )
        root_report = """# Function `FUN_140000000` at `0x140000000`

## Low p-code

- **Original instructions:** `1`

### `0x140000000` `JMP 0x140001000`

```text
BRANCH(ram[0x140001000]:8)
```

## Decompiled C

```c
undefined FUN_140000000(void) {
  return 1;
}
```
"""
        if target_instructions is None:
            target_instructions = """### `0x140001000` `MOV AL,0x1`

```text
AL = COPY(0x1:1)
```

### `0x140001002` `RET`

```text
RIP = LOAD(0x1B1:8, RSP)
RETURN(RIP)
```
"""
        target_report = f"""# Function `vfunction19` at `0x140001000`

- **Namespace:** `rage::sysMemAllocator (GhidraClass)`
- **Calling convention:** `__thiscall`

## Low p-code

- **Original instructions:** `2`

{target_instructions}
## Decompiled C

```c
undefined1 __thiscall rage::sysMemAllocator::vfunction19(void) {{
  return {target_value};
}}
```
"""
        report_path = reports_root / "FUN_140000000.md"
        report_path.write_text(root_report, encoding="utf-8")
        (reports_root / "FUN_140001000.md").write_text(target_report, encoding="utf-8")
        return report_path, wrapper, source_root

    def test_folds_direct_jmp_to_matching_pure_constant_return_leaf(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            report_path, wrapper, source_root = self._write_fixture(Path(temporary))
            report = report_path.read_text(encoding="utf-8")
            ghidra_tokens, generated_tokens = comparator.load_pair(
                report_path, wrapper, report_text=report, source_root=source_root, precise=True
            )

            self.assertIsNotNone(ghidra_tokens)
            self.assertIsNotNone(generated_tokens)
            assert ghidra_tokens is not None and generated_tokens is not None
            self.assertEqual(ghidra_tokens, generated_tokens)
            self.assertEqual(100.0, comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0])

    def test_rejects_side_effects_in_the_generated_forwarding_wrapper(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            report_path, wrapper, source_root = self._write_fixture(
                Path(temporary),
                wrapper_body="""audit(this);
  undefined1 uVar1;
  uVar1 = rage::sysMemAllocator::vfunction19(this);
  return uVar1;""",
            )
            report = report_path.read_text(encoding="utf-8")

            self.assertIsNone(
                comparator.normalize_verified_direct_jmp_constant_return_pair(
                    report,
                    comparator.extract_ghidra_function(report) or "",
                    wrapper.read_text(encoding="utf-8"),
                    report_path,
                    source_root,
                    report_path.parent,
                )
            )

    def test_rejects_target_when_generated_constant_disagrees_with_oracle(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            report_path, wrapper, source_root = self._write_fixture(Path(temporary), target_value=2)
            report = report_path.read_text(encoding="utf-8")
            target = comparator.source_path(source_root, "140001000")
            target.write_text("undefined1 __thiscall vfunction19(void) { return 1; }\n", encoding="utf-8")

            self.assertIsNone(
                comparator.normalize_verified_direct_jmp_constant_return_pair(
                    report,
                    comparator.extract_ghidra_function(report) or "",
                    wrapper.read_text(encoding="utf-8"),
                    report_path,
                    source_root,
                    report_path.parent,
                )
            )

    def test_rejects_target_machine_body_with_a_call(self) -> None:
        unsafe_instructions = """### `0x140001000` `CALL 0x140002000`

```text
CALL(ram[0x140002000]:8)
```

### `0x140001005` `RET`

```text
RETURN(RIP)
```
"""
        with tempfile.TemporaryDirectory() as temporary:
            report_path, wrapper, source_root = self._write_fixture(
                Path(temporary), target_instructions=unsafe_instructions
            )
            report = report_path.read_text(encoding="utf-8")

            self.assertIsNone(
                comparator.normalize_verified_direct_jmp_constant_return_pair(
                    report,
                    comparator.extract_ghidra_function(report) or "",
                    wrapper.read_text(encoding="utf-8"),
                    report_path,
                    source_root,
                    report_path.parent,
                )
            )


class GeneratedMemberThunkExpansionTest(unittest.TestCase):
    def test_keeps_a_member_thunk_wrapper_when_both_tools_emit_one_forwarding_call(self) -> None:
        report = """# Function `vfunction3` at `0x1000`

- **Function kind:** `thunk`
- **Thunk:** `true`

## Low p-code

- **Original instructions:** `1`

### `0x1000` `JMP 0x2000`

## Decompiled C

```c
void __thiscall rage::audEntity::vfunction3(rage::audEntity *this) {
    vfunction3(this);
    return;
}
```
"""
        target_body = "void_t __thiscall vfunction3(void) { target_effect(); return; }\n"
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source_root = root / "source"
            reports_root = root / "reports"
            wrapper = comparator.source_path(source_root, "1000")
            target = comparator.source_path(source_root, "2000")
            wrapper.parent.mkdir(parents=True)
            target.parent.mkdir(parents=True)
            reports_root.mkdir(parents=True)
            wrapper.write_text(
                "void __thiscall FUN_1000(rage::audEntity * this) { "
                "rage::audEntity::vfunction3(this); return; }\n",
                encoding="utf-8",
            )
            target.write_text(target_body, encoding="utf-8")
            report_path = reports_root / "FUN_1000.md"
            report_path.write_text(report, encoding="utf-8")

            comparison_source = comparator.expanded_thunk_comparison_source(
                report, wrapper, source_root, reports_root
            )
            self.assertEqual(wrapper, comparison_source)

            ghidra_tokens, generated_tokens, _, _ = comparator.compare_pair(
                report_path,
                wrapper,
                report_text=report,
                source_root=source_root,
                reports_root=reports_root,
                precise=True,
            )
            score = comparator.similarity(ghidra_tokens, generated_tokens, precise=True)[0]
            self.assertGreaterEqual(score, 70.0)

            wrapper.write_text(
                "void __thiscall FUN_1000(rage::audEntity * this) { "
                "rage::otherEntity::vfunction3(this); return; }\n",
                encoding="utf-8",
            )
            self.assertIsNone(
                comparator.expanded_thunk_comparison_source(report, wrapper, source_root, reports_root)
            )

    def test_expanded_thunk_resolves_exact_thiscall_member_method_to_target_source(self) -> None:
        target_body = """void_t __thiscall vfunction3(void) {
    if (condition) {
        target_effect();
    }
    return;
}
"""
        report = """# Function `vfunction3` at `0x1000`

- **Function kind:** `thunk`
- **Thunk:** `true`

## Low p-code

- **Original instructions:** `1`

### `0x1000` `JMP 0x2000`

## Decompiled C

```c
""" + target_body + "```\n"

        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source_root = root / "source"
            reports_root = root / "reports"
            wrapper = comparator.source_path(source_root, "1000")
            target = comparator.source_path(source_root, "2000")
            target_report = reports_root / "FUN_2000.md"
            wrapper.parent.mkdir(parents=True)
            target.parent.mkdir(parents=True)
            reports_root.mkdir(parents=True)
            wrapper.write_text(
                "void __thiscall FUN_1000(rage::audEntity * this) { "
                "rage::audEntity::vfunction3(this); return; }\n",
                encoding="utf-8",
            )
            target.write_text(target_body, encoding="utf-8")
            target_report.write_text(
                "# Function `FUN_2000` at `0x2000`\n\n## Decompiled C\n\n```c\n" + target_body + "```\n",
                encoding="utf-8",
            )

            comparison_source = comparator.expanded_thunk_comparison_source(
                report, wrapper, source_root, reports_root
            )
            comparison_report_path, comparison_report = comparator.comparison_report_for_expanded_source(
                root / "reports" / "FUN_1000.md", report, comparison_source or wrapper, reports_root
            )

            self.assertEqual(target, comparison_source)
            self.assertEqual(target_report, comparison_report_path)
            self.assertIn("target_effect", comparison_report)

            wrapper.write_text(
                "void __thiscall FUN_1000(rage::audEntity * this) { "
                "rage::otherEntity::vfunction3(this); return; }\n",
                encoding="utf-8",
            )
            self.assertIsNone(
                comparator.expanded_thunk_comparison_source(report, wrapper, source_root, reports_root)
            )


class VerifiedGeneratedTailWrapperExpansionTest(unittest.TestCase):
    def _write_fixture(
        self,
        root: Path,
        *,
        entry_target: str = "2000",
        wrapper_body: str = "FUN_2000(param_1); return;",
        target_body: str = "set_flag(param_1); return;",
        target_parameter: str = "int4 param_1",
        wrapper_parameter: str = "int4 param_1",
        oracle_parameter: str | None = None,
    ) -> tuple[Path, Path, Path, str]:
        source_root = root / "source"
        reports_root = root / "reports"
        wrapper_path = comparator.source_path(source_root, "1000")
        target_path = comparator.source_path(source_root, "2000")
        wrapper_report_path = reports_root / "FUN_1000.md"
        wrapper_path.parent.mkdir(parents=True)
        target_path.parent.mkdir(parents=True)
        reports_root.mkdir(parents=True)
        oracle_parameter = oracle_parameter or wrapper_parameter

        wrapper_path.write_text(
            f"void FUN_1000({wrapper_parameter}) {{ " + wrapper_body + " }\n",
            encoding="utf-8",
        )
        target_path.write_text(
            f"void FUN_2000({target_parameter}) {{ {target_body} }}\n",
            encoding="utf-8",
        )
        report = f"""# Function `FUN_1000` at `0x1000`

## Function information

- **Entry address:** `0x1000`
- **Signature:** `void FUN_1000({oracle_parameter})`
- **Body ranges:** `0x1000-0x1004, 0x1020-0x1024, 0x1040-0x1044`
- **Body address count:** `15`
- **Function kind:** `ordinary`
- **Thunk:** `false`

## Low p-code

- **Original instructions:** `3`

### `0x1000` `JMP 0x{entry_target}`

### `0x1020` `JMP 0x3000`

### `0x1040` `JMP 0x4000`

## Decompiled C

```c
void FUN_1000({oracle_parameter}) {{
  set_flag(param_1);
  return;
}}
```
"""
        wrapper_report_path.write_text(report, encoding="utf-8")
        target_report = f"""# Function `FUN_2000` at `0x2000`

## Function information

- **Entry address:** `0x2000`
- **Signature:** `void FUN_2000({target_parameter})`

## Decompiled C

```c
void FUN_2000({target_parameter}) {{
  {target_body}
}}
```
"""
        (reports_root / "FUN_2000.md").write_text(target_report, encoding="utf-8")
        return wrapper_report_path, wrapper_path, source_root, report

    def test_expands_only_the_entry_jmp_to_a_verified_matching_callee_body(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            report_path, wrapper_path, source_root, report = self._write_fixture(Path(temporary))
            metadata: dict[str, object] = {}
            ghidra_tokens, generated_tokens, targets, raw_score = comparator.compare_pair(
                report_path,
                wrapper_path,
                report_text=report,
                source_root=source_root,
                reports_root=report_path.parent,
                precise=True,
                normalization_metadata=metadata,
            )

            self.assertEqual([], targets)
            self.assertIsNotNone(raw_score)
            score = comparator.similarity(ghidra_tokens or [], generated_tokens or [], precise=True)[0]
            self.assertGreater(score, raw_score or 0.0)
            self.assertGreaterEqual(score, 90.0)
            self.assertEqual("verified_generated_tail_wrapper_expansion", metadata.get("kind"))
            self.assertEqual("0x2000", metadata.get("target"))
            self.assertGreaterEqual(float(metadata["target_self_similarity_percent"]), 90.0)
            self.assertGreaterEqual(float(metadata["caller_body_similarity_percent"]), 90.0)

    def test_rejects_a_different_entry_jmp_target_or_extra_wrapper_effect(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            report_path, wrapper_path, source_root, report = self._write_fixture(root, entry_target="3000")
            self.assertIsNone(
                comparator.verified_generated_tail_wrapper_expansion(
                    report, wrapper_path.read_text(encoding="utf-8"), source_root, report_path.parent
                )
            )

        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            report_path, wrapper_path, source_root, report = self._write_fixture(
                root, wrapper_body="record_call(param_1); FUN_2000(param_1); return;"
            )
            self.assertIsNone(
                comparator.verified_generated_tail_wrapper_expansion(
                    report, wrapper_path.read_text(encoding="utf-8"), source_root, report_path.parent
                )
            )

    def test_rejects_a_callee_abi_mismatch(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            report_path, wrapper_path, source_root, report = self._write_fixture(
                root, target_parameter="uint8 param_1"
            )
            self.assertIsNone(
                comparator.verified_generated_tail_wrapper_expansion(
                    report, wrapper_path.read_text(encoding="utf-8"), source_root, report_path.parent
                )
            )

    def test_accepts_verified_signed_byte_and_char_forwarding(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            report_path, wrapper_path, source_root, report = self._write_fixture(
                root,
                wrapper_parameter="int1 param_1",
                oracle_parameter="char param_1",
                target_parameter="char param_1",
            )
            expansion = comparator.verified_generated_tail_wrapper_expansion(
                report, wrapper_path.read_text(encoding="utf-8"), source_root, report_path.parent
            )

            self.assertIsNotNone(expansion)
            self.assertEqual("2000", expansion[1])
            self.assertGreaterEqual(expansion[2], 90.0)
            self.assertGreaterEqual(expansion[3], 90.0)

    def test_rejects_unsigned_byte_as_char_forwarding(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            report_path, wrapper_path, source_root, report = self._write_fixture(
                root,
                wrapper_parameter="uint1 param_1",
                oracle_parameter="char param_1",
                target_parameter="char param_1",
            )
            self.assertIsNone(
                comparator.verified_generated_tail_wrapper_expansion(
                    report, wrapper_path.read_text(encoding="utf-8"), source_root, report_path.parent
                )
            )


class ThisArrayNormalizationTest(unittest.TestCase):
    def _write_verified_owner_type(self, root: Path, *, include_size_assertion: bool = True) -> None:
        class_data_root = root / "types" / "ghidra" / "classdatatypes"
        class_data_root.mkdir(parents=True)
        size_assertion = (
            'static_assert(sizeof(SoftRasterizer) == 4080, "ReCode type size mismatch: SoftRasterizer");\n'
            if include_size_assertion
            else ""
        )
        (class_data_root / "types_001.h").write_text(
            """struct alignas(8) SoftRasterizer {
    void *vftablePtr; // offset 0 | No comment
    Data datBase_data; // offset 8 | No comment
    Data SoftRasterizer_data; // offset 1160 | No comment
};
static_assert(offsetof(SoftRasterizer, vftablePtr) == 0, "vftable offset");
static_assert(offsetof(SoftRasterizer, datBase_data) == 8, "base data offset");
static_assert(offsetof(SoftRasterizer, SoftRasterizer_data) == 1160, "derived data offset");
""" + size_assertion,
            encoding="utf-8",
        )

    def test_verified_sizeof_and_member_offsets_normalize_array_and_base_fields(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            source_root = Path(temporary)
            self._write_verified_owner_type(source_root)
            ghidra = """void test(SoftRasterizer *this) {
    *(undefined8 *)&this[1].SoftRasterizer_data.field_0x30 = 1;
    *(undefined8 *)&(this->SoftRasterizer_data).field_0x30 = 2;
}
"""
            generated = """void test(SoftRasterizer *this) {
    *(undefined8 *)((longlong)this + 0x14a8) = 1;
    *(undefined8 *)((longlong)this + 0x4b8) = 2;
}
"""

            stride, member_offsets = comparator.verified_this_class_layout(source_root, ghidra)

            self.assertEqual(4080, stride)
            self.assertEqual({"datBase_data": 8, "SoftRasterizer_data": 1160}, member_offsets)
            self.assertEqual(
                comparator.canonicalize(ghidra, stride, verified_this_class_member_offsets=member_offsets),
                comparator.canonicalize(generated, stride, verified_this_class_member_offsets=member_offsets),
            )

    def test_array_stride_is_not_assumed_without_sizeof_assertion(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            source_root = Path(temporary)
            self._write_verified_owner_type(source_root, include_size_assertion=False)

            stride, member_offsets = comparator.verified_this_class_layout(
                source_root,
                "void test(SoftRasterizer *this) { this[1].datBase_data.field_0x30 = 1; }",
            )

            self.assertIsNone(stride)
            self.assertEqual({"datBase_data": 8, "SoftRasterizer_data": 1160}, member_offsets)

    def test_hex_indexed_class_fields_match_generated_raw_this_offsets(self) -> None:
        ghidra_body = [
            "    *(undefined8 *)&this[0x39].sample_data.offset_0x8 = 0;",
            "    *(undefined4 *)((longlong)&this[0x39].sample_data.offset_0xc + 4) = 1;",
            "    *(undefined4 *)&this[0x3b].sample_data.offset_0x1c = 2;",
            "    this[0x3d].sample_data.offset_0x1c = 3;",
            "    this[0x3f].sample_data.offset_0x8 = 4;",
            "    *(undefined4 *)&this[0x40].sample_data.offset_0x0 = 5;",
            "    *(undefined2 *)((longlong)&this[0x3e].vftablePtr + 2) = 6;",
            "    *(undefined8 *)&this[0x3f].vftablePtr = 7;",
            "    this[0x3f].sample_data.offset_0x10 = 8;",
        ]
        offsets = (0xC88, 0xC90, 0xD0C, 0xD7C, 0xDD8, 0xE08, 0xD92, 0xDC8, 0xDE0)
        generated_body = [
            f"    *(undefined{width} *)((int8)this + 0x{offset:X}) = {value};"
            for width, offset, value in zip((8, 4, 4, 4, 4, 4, 2, 8, 4), offsets, range(9))
        ]
        ghidra = "void test(void) {\n" + "\n".join(ghidra_body) + "\n}"
        generated = "void test(void) {\n" + "\n".join(generated_body) + "\n}"

        stride = comparator.infer_this_array_stride(ghidra, generated)

        self.assertEqual(0x38, stride)
        self.assertEqual(
            comparator.canonicalize(ghidra, stride),
            comparator.canonicalize(generated, stride),
        )

    def test_does_not_infer_this_stride_from_sparse_hex_fields(self) -> None:
        ghidra = """void test(void) {
    this[0x10].sample_data.offset_0x8 = 0;
    this[0x11].sample_data.offset_0x10 = 1;
}"""
        generated = """void test(void) {
    *(undefined4 *)((int8)this + 0x390) = 0;
    *(undefined4 *)((int8)this + 0x3D0) = 1;
}"""

        self.assertIsNone(comparator.infer_this_array_stride(ghidra, generated))


class VerifiedNestedThisFieldNormalizationTest(unittest.TestCase):
    def _write_type_headers(
        self,
        root: Path,
        *,
        outer_comment_offset: int = 176,
        outer_asserted_offset: int = 176,
        inner_comment_offset: int = 32,
        inner_asserted_offset: int | None = 32,
    ) -> None:
        class_data_root = root / "types" / "ghidra" / "classdatatypes"
        class_data_root.mkdir(parents=True)
        (class_data_root / "types_001.h").write_text(
            """struct alignas(8) NestedOwner {
    Nested__data Nested<Thing>_data; // offset OUTER_COMMENT | No comment
};
static_assert(offsetof(NestedOwner, Nested<Thing>_data) == OUTER_ASSERT, "field offset");

struct alignas(1) Nested__data {
    undefined8 offset_0x20; // offset INNER_COMMENT | No comment
};
INNER_ASSERT
""".replace("OUTER_COMMENT", str(outer_comment_offset))
            .replace("OUTER_ASSERT", str(outer_asserted_offset))
            .replace("INNER_COMMENT", str(inner_comment_offset))
            .replace(
                "INNER_ASSERT",
                "" if inner_asserted_offset is None else (
                    f'static_assert(offsetof(Nested__data, offset_0x20) == {inner_asserted_offset}, "field offset");'
                ),
            ),
            encoding="utf-8",
        )

    def test_asserted_nested_field_offset_matches_raw_load_and_pointer_argument(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            source_root = Path(temp_dir)
            self._write_type_headers(source_root)
            verified_offsets = comparator.verified_this_member_field_offsets(source_root)
            self.assertEqual(0xD0, verified_offsets[("Nested<Thing>_data", "offset_0x20")])
            self.assertIs(verified_offsets, comparator.verified_this_member_field_offsets(source_root))

            ghidra = """void test(void) {
    *(undefined8 *)&(this->Nested<Thing>_data).offset_0x20 = 1;
    consume(&(this->Nested<Thing>_data).offset_0x20);
}
"""
            generated = """void test(void) {
    *(undefined8 *)((int8)this + 0xd0) = 1;
    consume((int8 *)((int8)this + 0xd0));
}
"""

            self.assertEqual(
                comparator.canonicalize(ghidra, verified_member_field_offsets=verified_offsets),
                comparator.canonicalize(generated, verified_member_field_offsets=verified_offsets),
            )

    def test_unconfirmed_or_conflicting_offsets_remain_unnormalized(self) -> None:
        cases = (
            {"outer_asserted_offset": 184},
            {"inner_asserted_offset": 40},
            {"inner_asserted_offset": None},
        )
        ghidra = "void test(void) { *(undefined8 *)&(this->Nested<Thing>_data).offset_0x20 = 1; }"
        for header_options in cases:
            with self.subTest(header_options=header_options), tempfile.TemporaryDirectory() as temp_dir:
                source_root = Path(temp_dir)
                self._write_type_headers(source_root, **header_options)
                verified_offsets = comparator.verified_this_member_field_offsets(source_root)
                self.assertNotIn(("Nested<Thing>_data", "offset_0x20"), verified_offsets)
                normalized = comparator.normalize_this_memory_accesses(
                    ghidra, verified_member_field_offsets=verified_offsets
                )
                self.assertIn("Nested<Thing>_data", normalized)


class VerifiedSingleUnderscoreDataLayoutTest(unittest.TestCase):
    def test_single_underscore_data_types_use_asserted_absolute_field_offsets(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            source_root = Path(temp_dir)
            class_data_root = source_root / "types" / "ghidra" / "classdatatypes"
            class_data_root.mkdir(parents=True)
            (class_data_root / "types_001.h").write_text(
                """struct alignas(1) phConstraintDistance_data {
    undefined4 offset_0x0; // offset 0 | No comment
    undefined4 offset_0x4; // offset 4 | No comment
};
static_assert(offsetof(phConstraintDistance_data, offset_0x0) == 0, "field 0");
static_assert(offsetof(phConstraintDistance_data, offset_0x4) == 4, "field 4");

struct alignas(8) phConstraintDistance {
    void *vftablePtr; // offset 0 | No comment
    phConstraintDistance_data phConstraintDistance_data; // offset 48 | No comment
};
static_assert(offsetof(phConstraintDistance, vftablePtr) == 0, "vftable");
static_assert(offsetof(phConstraintDistance, phConstraintDistance_data) == 48, "member");
""",
                encoding="utf-8",
            )

            offsets = comparator.verified_this_member_field_offsets(source_root)
            self.assertEqual(0x30, offsets[("phConstraintDistance_data", "offset_0x0")])
            self.assertEqual(0x34, offsets[("phConstraintDistance_data", "offset_0x4")])

            ghidra = """void test(void) {
    *(undefined4 *)&(this->phConstraintDistance_data).offset_0x4 = 3;
}
"""
            generated = """void test(void) {
    *(undefined4 *)((int8)this + 0x34) = 3;
}
"""
            self.assertEqual(
                comparator.canonicalize(ghidra, verified_member_field_offsets=offsets),
                comparator.canonicalize(generated, verified_member_field_offsets=offsets),
            )

    def test_local_scalar_pointer_matches_asserted_class_fields_and_adjacent_qword(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            source_root = Path(temp_dir)
            class_data_root = source_root / "types" / "ghidra" / "classdatatypes"
            class_data_root.mkdir(parents=True)
            (class_data_root / "types_001.h").write_text(
                """struct alignas(1) Base_data {
    undefined1 offset_0x20; // offset 32 | No comment
    undefined1 offset_0x21; // offset 33 | No comment
};
static_assert(offsetof(Base_data, offset_0x20) == 32, "base field 20");
static_assert(offsetof(Base_data, offset_0x21) == 33, "base field 21");

struct alignas(1) Derived_data {
    undefined4 offset_0x0; // offset 0 | No comment
    int4 offset_0x4; // offset 4 | No comment
};
static_assert(offsetof(Derived_data, offset_0x0) == 0, "derived field 0");
static_assert(offsetof(Derived_data, offset_0x4) == 4, "derived field 4");

struct alignas(8) Owner {
    Base_data Base_data; // offset 8 | No comment
    Derived_data Derived_data; // offset 48 | No comment
};
static_assert(offsetof(Owner, Base_data) == 8, "base member");
static_assert(offsetof(Owner, Derived_data) == 48, "derived member");
static_assert(sizeof(Owner) == 56, "owner size");
""",
                encoding="utf-8",
            )
            ghidra = """void test(void) {
    Owner *object;
    if ((char)(object->Base_data).offset_0x20 != 2) return;
    *(undefined1 *)&(object->Base_data).offset_0x21 = 1;
    local_10 = *(longlong *)&object->Derived_data;
    local_18._0_4_ = (object->Derived_data).offset_0x0;
    local_18._4_4_ = (object->Derived_data).offset_0x4;
    consume(local_18);
}
"""
            generated = """void test(void) {
    int8 *object;
    if ((char)object[5] != 2) return;
    *(uint1 *)((int8)object + 0x29) = 1;
    local_10 = object[6];
    consume(object[6]);
}
"""

            normalized = comparator.normalize_verified_local_class_pointer_accesses(
                ghidra, generated, source_root
            )

            self.assertIsNotNone(normalized)
            normalized_ghidra, normalized_generated = normalized
            for expected in (
                "MEM1(object, 0x28)",
                "MEM1(object, 0x29)",
                "MEM8(object, 0x30)",
            ):
                self.assertIn(expected, normalized_ghidra)
                self.assertIn(expected, normalized_generated)

    def test_local_class_pointer_alias_matches_same_allocator_call(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            source_root = Path(temp_dir)
            class_data_root = source_root / "types" / "ghidra" / "classdatatypes"
            class_data_root.mkdir(parents=True)
            (class_data_root / "types_001.h").write_text(
                """struct alignas(1) Owner_data {
    undefined4 offset_0x0; // offset 0 | No comment
};
static_assert(sizeof(Owner_data) == 4, "data size");
static_assert(offsetof(Owner_data, offset_0x0) == 0, "data field");

struct alignas(8) Owner {
    void *vftablePtr; // offset 0 | No comment
    Owner_data Owner_data; // offset 8 | No comment
};
static_assert(sizeof(Owner) == 16, "owner size");
static_assert(offsetof(Owner, Owner_data) == 8, "owner member");
""",
                encoding="utf-8",
            )
            ghidra = """void test(void) {
    Owner *pCVar2;
    pCVar2 = (Owner *)FUN_1000(0x10);
    *(undefined8 *)&(pCVar2->Owner_data).offset_0x0 = 3;
}
"""
            generated = """void test(void) {
    int8 *pxVar2;
    pxVar2 = (int8 *)FUN_1000(0x10);
    *(undefined8 *)((int8)pxVar2 + 0x8) = 3;
}
"""

            normalized = comparator.normalize_verified_local_class_pointer_accesses(
                ghidra, generated, source_root
            )

            self.assertIsNotNone(normalized)
            self.assertIn("MEM8(pCVar2, 0x8)", normalized[0])
            self.assertIn("MEM8(pCVar2, 0x8)", normalized[1])

    def test_local_class_pointer_alias_rejects_ambiguous_allocator_results(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            source_root = Path(temp_dir)
            ghidra = """void test(void) {
    Owner *pCVar2;
    pCVar2 = (Owner *)FUN_1000(0x10);
    *(undefined4 *)&(pCVar2->Owner_data).offset_0x0 = 3;
}
"""
            generated = """void test(void) {
    int8 *pxVar2;
    int8 *pxVar3;
    pxVar2 = (int8 *)FUN_1000(0x10);
    pxVar3 = (int8 *)FUN_1000(0x10);
    *(undefined4 *)((int8)pxVar2 + 0x8) = 3;
}
"""

            self.assertIsNone(
                comparator.normalize_verified_local_class_pointer_accesses(
                    ghidra, generated, source_root
                )
            )

    def test_local_class_pointer_without_asserted_field_layout_is_unchanged(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            source_root = Path(temp_dir)
            class_data_root = source_root / "types" / "ghidra" / "classdatatypes"
            class_data_root.mkdir(parents=True)
            (class_data_root / "types_001.h").write_text(
                """struct alignas(8) Owner {
    Unknown_data Unknown_data; // offset 8 | No comment
};
static_assert(sizeof(Owner) == 16, "owner size");
""",
                encoding="utf-8",
            )
            ghidra = "void test(void) { Owner *object; return; }"
            generated = "void test(void) { int8 *object; return; }"

            self.assertIsNone(
                comparator.normalize_verified_local_class_pointer_accesses(
                    ghidra, generated, source_root
                )
            )


class ParameterObjectArrayNormalizationTest(unittest.TestCase):
    def test_infers_repeated_parameter_object_stride_and_matches_raw_offsets(self) -> None:
        array_fields = (0x10, 0x18, 0x20, 0x28, 0x30, 0x38)
        base_fields = (0x40, 0x48)
        ghidra_body = [
            f"    if (*(short *)&param_1[1].sample_data.field_0x{offset:x} != 0) touch();"
            for offset in array_fields
        ]
        ghidra_body.extend(
            f"    if (*(short *)&param_1->sample_data.field_0x{offset:x} != 0) touch();"
            for offset in base_fields
        )
        generated_body = [
            f"    if (*(int2 *)((int8)param_1 + 0x{0x100 + 8 + offset:x}) != 0) touch();"
            for offset in array_fields
        ]
        generated_body.extend(
            f"    if (*(int2 *)((int8)param_1 + 0x{8 + offset:x}) != 0) touch();"
            for offset in base_fields
        )
        ghidra = "void test(Type *param_1) {\n" + "\n".join(ghidra_body) + "\n}"
        generated = "void test(Type *param_1) {\n" + "\n".join(generated_body) + "\n}"

        strides = comparator.infer_parameter_object_array_strides(ghidra, generated)

        self.assertEqual({"param_1": 0x100}, strides)
        normalized_ghidra = comparator.normalize_parameter_object_array_accesses(ghidra, "param_1", 0x100)
        normalized_generated = comparator.normalize_parameter_object_array_accesses(generated, "param_1", 0x100)
        self.assertEqual(comparator.canonicalize(normalized_ghidra), comparator.canonicalize(normalized_generated))
        verified_only = comparator.normalize_parameter_object_array_accesses(
            generated, "param_1", 0x100, {0x118}
        )
        self.assertIn("MEM(param_1, 0x118)", verified_only)
        self.assertIn("param_1 + 0x120", verified_only)

    def test_infers_stride_from_hexadecimal_array_indices_and_normalizes_offsets(self) -> None:
        array_fields = (0x348, 0x33A, 0x330)
        base_fields = (0x90, 0x80, 0x82, 0x84, 0x78)
        ghidra_body = [
            f"    if (*(short *)&param_1[0xb].sample_data.field_0x{offset:x} != 0) touch();"
            for offset in array_fields
        ]
        ghidra_body.extend(
            f"    if (*(longlong *)&(param_1->sample_data).offset_0x{offset:x} != 0) touch();"
            for offset in base_fields
        )
        generated_offsets = [0x3528, 0x351A, 0x3510, 0x98, 0x88, 0x8A, 0x8C, 0x80]
        generated_body = [
            f"    if (*(int2 *)((int8)param_1 + 0x{offset:x}) != 0) touch();"
            for offset in generated_offsets
        ]
        ghidra = "void test(Type *param_1) {\n" + "\n".join(ghidra_body) + "\n}"
        generated = "void test(Type *param_1) {\n" + "\n".join(generated_body) + "\n}"

        strides = comparator.infer_parameter_object_array_strides(ghidra, generated)

        self.assertEqual({"param_1": 0x488}, strides)
        normalized_ghidra = comparator.normalize_parameter_object_array_accesses(
            ghidra, "param_1", strides["param_1"], set(generated_offsets)
        )
        normalized_generated = comparator.normalize_parameter_object_array_accesses(
            generated, "param_1", strides["param_1"], set(generated_offsets)
        )
        self.assertEqual(
            comparator.canonicalize(normalized_ghidra), comparator.canonicalize(normalized_generated)
        )

    def test_does_not_infer_stride_from_too_few_field_matches(self) -> None:
        ghidra = """void test(Type *param_1) {
    if (*(short *)&param_1[1].sample_data.field_0x10 != 0) touch();
    if (*(short *)&param_1->sample_data.field_0x20 != 0) touch();
}
"""
        generated = """void test(Type *param_1) {
    if (*(int2 *)((int8)param_1 + 0x118) != 0) touch();
    if (*(int2 *)((int8)param_1 + 0x28) != 0) touch();
}
"""

        self.assertEqual({}, comparator.infer_parameter_object_array_strides(ghidra, generated))


class VerifiedOutlinedHelperExpansionTest(unittest.TestCase):
    def _write_pair(self, root: Path, *, called_local: bool = False) -> tuple[Path, Path, Path]:
        reports_root = root / "reports"
        reports_root.mkdir(parents=True)
        source_root = root / "generated"
        caller_path = comparator.source_path(source_root, "140001000")
        helper_path = comparator.source_path(source_root, "140001100")
        caller_path.parent.mkdir(parents=True)
        helper_path.parent.mkdir(parents=True)

        helper_body = """    undefined8 unaff_RBP;
    unaff_RBP = *(undefined8 *)(unaff_RBP + 0x10);
    if (unaff_RBP != 0) {
        *(undefined4 *)(unaff_RBP + 0x20) = 7;
    }
    helper_effect(unaff_RBP, 3, 4, 5, 6);
    return;
"""
        caller_path.write_text(
            "void_t FUN_140001000(void) { func_0x000140001100(); return; }\n",
            encoding="utf-8",
        )
        helper_path.write_text(
            f"void_t FUN_140001100(void) {{\n{helper_body}}}\n",
            encoding="utf-8",
        )
        called_section = (
            "### Functions called\n\n- [FUN_140001100.md](FUN_140001100.md)\n\n"
            if called_local
            else "### Functions called\n\n- None\n\n"
        )
        caller_report = (
            "# Function `FUN_140001000` at `0x140001000`\n\n"
            + called_section
            + "## Decompiled C\n\n```c\nvoid FUN_140001000(void) {\n"
            + helper_body
            + "}\n```\n"
        )
        helper_report = (
            "# Function `FUN_140001100` at `0x140001100`\n\n"
            "## Decompiled C\n\n```c\nvoid FUN_140001100(void) {\n"
            + helper_body
            + "}\n```\n"
        )
        caller_report_path = reports_root / "FUN_140001000.md"
        caller_report_path.write_text(caller_report, encoding="utf-8")
        (reports_root / "FUN_140001100.md").write_text(helper_report, encoding="utf-8")
        return caller_report_path, caller_path, source_root

    def _write_stack_tail_pair(
        self,
        root: Path,
        *,
        thunk_target: str = "140001200",
        trailing_call: bool = False,
    ) -> tuple[Path, Path, Path]:
        reports_root = root / "reports"
        reports_root.mkdir(parents=True)
        source_root = root / "generated"
        caller_path = comparator.source_path(source_root, "140001000")
        helper_path = comparator.source_path(source_root, "140001200")
        caller_path.parent.mkdir(parents=True)
        helper_path.parent.mkdir(parents=True)

        helper_body = """    int8 in_stack_00000040;
    in_stack_00000040 = *(int8 *)(in_stack_00000040 + 0x10);
    if (in_stack_00000040 != 0) {
        *(int4 *)(in_stack_00000040 + 0x20) = 7;
    }
    helper_effect(in_stack_00000040, 3, 4, 5, 6);
    return;
"""
        trailing = "    trailing_effect();\n    return;\n" if trailing_call else "    return;\n"
        caller_path.write_text(
            "void_t FUN_140001000(void) {\n"
            "    if (*(int4 *)in_RAX == 0) {\n"
            "        FUN_140001300();\n"
            "        return;\n"
            "    }\n"
            "    func_0x000140001200();\n"
            + trailing
            + "}\n",
            encoding="utf-8",
        )
        helper_path.write_text(
            f"void_t FUN_140001200(void) {{\n{helper_body}}}\n",
            encoding="utf-8",
        )

        caller_report = (
            "# Function `FUN_140001000` at `0x140001000`\n\n"
            "## Call relationships\n\n- **Called local functions:** `1`\n\n"
            "### Functions called\n\n- [FUN_140001300.md](FUN_140001300.md)\n\n"
            "### Calling functions\n\n- None\n\n"
            "## Low p-code\n\n- **Original instructions:** `3`\n\n"
            "### `0x140001000` `CMP dword ptr [RAX],0x0`\n\n"
            "### `0x140001003` `JNZ 0x140001100`\n\n"
            "### `0x140001005` `JMP 0x140001300`\n\n"
            "## Decompiled C\n\n```c\nvoid FUN_140001000(void) {\n"
            "    if (*(int4 *)in_RAX == 0) {\n"
            "        FUN_140001300();\n"
            "        return;\n"
            "    }\n"
            + helper_body
            + "}\n```\n"
        )
        caller_report_path = reports_root / "FUN_140001000.md"
        caller_report_path.write_text(caller_report, encoding="utf-8")
        thunk_report = (
            "# Function `thunk_FUN_"
            + thunk_target
            + "` at `0x140001100`\n\n"
            "## Low p-code\n\n- **Original instructions:** `1`\n\n"
            f"### `0x140001100` `JMP 0x{thunk_target}`\n\n"
            "## Decompiled C\n\n```c\n"
            f"void thunk_FUN_{thunk_target}(void) {{ FUN_{thunk_target}(); return; }}\n"
            "```\n"
        )
        (reports_root / "FUN_140001100.md").write_text(thunk_report, encoding="utf-8")
        helper_report = (
            "# Function `FUN_140001200` at `0x140001200`\n\n"
            "## Decompiled C\n\n```c\nvoid FUN_140001200(void) {\n"
            + helper_body
            + "}\n```\n"
        )
        (reports_root / "FUN_140001200.md").write_text(helper_report, encoding="utf-8")
        return caller_report_path, caller_path, source_root

    def test_precise_pair_expands_helper_only_when_oracle_inlines_its_body(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            report_path, caller_path, source_root = self._write_pair(root)
            report_text = report_path.read_text(encoding="utf-8")

            ghidra_tokens, generated_tokens, targets, raw_score = comparator.compare_pair(
                report_path,
                caller_path,
                report_text,
                source_root,
                root / "reports",
                precise=True,
            )

            normalized_score = comparator.similarity(
                ghidra_tokens or [], generated_tokens or [], precise=True
            )[0]
            self.assertIsNotNone(ghidra_tokens)
            self.assertEqual(["140001100"], targets)
            self.assertIsNotNone(raw_score)
            self.assertLess(raw_score or 100.0, normalized_score)
            self.assertGreaterEqual(normalized_score, 90.0)

    def test_precise_pair_keeps_call_when_oracle_lists_the_helper(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            report_path, caller_path, source_root = self._write_pair(root, called_local=True)

            _, _, targets, raw_score = comparator.compare_pair(
                report_path,
                caller_path,
                report_path.read_text(encoding="utf-8"),
                source_root,
                root / "reports",
                precise=True,
            )

            self.assertEqual([], targets)
            self.assertIsNone(raw_score)

    def test_precise_pair_expands_stack_helper_when_raw_jmp_chain_proves_tail_transfer(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            report_path, caller_path, source_root = self._write_stack_tail_pair(root)

            ghidra_tokens, generated_tokens, targets, raw_score = comparator.compare_pair(
                report_path,
                caller_path,
                report_path.read_text(encoding="utf-8"),
                source_root,
                root / "reports",
                precise=True,
            )

            normalized_score = comparator.similarity(
                ghidra_tokens or [], generated_tokens or [], precise=True
            )[0]
            self.assertEqual(["140001200"], targets)
            self.assertIsNotNone(raw_score)
            self.assertGreater(normalized_score, raw_score or 0.0)
            self.assertGreaterEqual(normalized_score, 90.0)

    def test_stack_helper_expansion_rejects_a_mismatched_raw_jmp_chain(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            report_path, caller_path, source_root = self._write_stack_tail_pair(
                root, thunk_target="140001400"
            )

            _, _, targets, raw_score = comparator.compare_pair(
                report_path,
                caller_path,
                report_path.read_text(encoding="utf-8"),
                source_root,
                root / "reports",
                precise=True,
            )

            self.assertEqual([], targets)
            self.assertIsNone(raw_score)

    def test_stack_helper_expansion_rejects_a_nonterminal_fallback_call(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            report_path, caller_path, source_root = self._write_stack_tail_pair(
                root, trailing_call=True
            )

            _, _, targets, raw_score = comparator.compare_pair(
                report_path,
                caller_path,
                report_path.read_text(encoding="utf-8"),
                source_root,
                root / "reports",
                precise=True,
            )

            self.assertEqual([], targets)
            self.assertIsNone(raw_score)


class VerifiedOracleCallArgumentNormalizationTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary_directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary_directory.cleanup)
        self.root = Path(self.temporary_directory.name)
        self.reports_root = self.root / "reports"
        self.source_root = self.root / "source"
        self.functions_root = self.source_root / "functions"
        self.reports_root.mkdir(parents=True)
        self.functions_root.mkdir(parents=True)
        comparator.verified_local_callee_parameter_count.cache_clear()

    def _write_callee(self, oracle_parameters: str, generated_parameters: str) -> None:
        report = self.reports_root / "FUN_2000.md"
        report.write_text(
            "## Decompiled C\n```c\nvoid FUN_2000(" + oracle_parameters + ") { return; }\n```\n",
            encoding="utf-8",
        )
        callee_directory = self.functions_root / "FUN_2000"
        callee_directory.mkdir(exist_ok=True)
        (callee_directory / "FUN_2000.h").write_text(
            "#pragma once\nvoid FUN_2000(" + generated_parameters + ");\n",
            encoding="utf-8",
        )

    def test_call_parser_counts_nested_arguments_and_ignores_literals(self) -> None:
        calls = comparator.c_call_sites(
            'void f(void) { const char *s = "FUN_3000(fake, call)"; '
            "FUN_1000(make_pair(1, 2), values[3]); FUN_2000(); }"
        )

        self.assertEqual([2], [site[2] for site in calls["FUN_1000"]])
        self.assertEqual([0], [site[2] for site in calls["FUN_2000"]])
        self.assertNotIn("FUN_3000", calls)

    def test_load_pair_marks_only_prototype_verified_missing_oracle_arguments(self) -> None:
        self._write_callee("int *node, int owner", "int8 *node, int8 owner")
        caller_report = self.reports_root / "FUN_1000.md"
        caller_report.write_text(
            "## Decompiled C\n```c\nvoid FUN_1000(int value) { FUN_2000(); return; }\n```\n",
            encoding="utf-8",
        )
        caller_source = self.functions_root / "FUN_1000" / "FUN_1000.cpp"
        caller_source.parent.mkdir()
        generated = "void_t FUN_1000(int4 value) { FUN_2000(value, (int8)value); return; }"
        metadata: dict[str, object] = {}

        oracle_tokens, generated_tokens = comparator.load_pair(
            caller_report,
            caller_source,
            source_root=self.source_root,
            generated_source_text=generated,
            precise=True,
            normalization_metadata=metadata,
        )

        self.assertEqual(
            comparator.canonicalize(
                "void FUN_1000(int value) { FUN_2000(ORACLE_ARGUMENTS_UNRECOVERED_2); return; }"
            ),
            oracle_tokens,
        )
        self.assertEqual(oracle_tokens, generated_tokens)
        self.assertEqual("verified_oracle_call_argument_omissions", metadata["kind"])
        evidence = metadata["verified_additional_normalizations"][0]
        self.assertEqual(["FUN_2000"], evidence["callees"])
        self.assertEqual(1, evidence["call_sites"])
        self.assertEqual(2, evidence["unrecovered_argument_values"])

    def test_rejects_call_normalization_when_callee_prototypes_disagree(self) -> None:
        self._write_callee("int *node", "int8 *node, int8 owner")
        normalized = comparator.normalize_verified_oracle_missing_call_arguments(
            "void FUN_1000(void) { FUN_2000(); }",
            "void FUN_1000(void) { FUN_2000(node, owner); }",
            self.reports_root / "FUN_1000.md",
            self.source_root,
        )

        self.assertIsNone(normalized)

    def test_rejects_call_normalization_when_callsite_counts_differ(self) -> None:
        self._write_callee("int *node, int owner", "int8 *node, int8 owner")
        normalized = comparator.normalize_verified_oracle_missing_call_arguments(
            "void FUN_1000(void) { FUN_2000(); }",
            "void FUN_1000(void) { FUN_2000(node, owner); FUN_2000(node, owner); }",
            self.reports_root / "FUN_1000.md",
            self.source_root,
        )

        self.assertIsNone(normalized)


class FastScanPipelineTest(unittest.TestCase):
    def test_fast_scan_verifies_small_constant_address_return_with_full_pcode(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            report_path = root / "FUN_140914E88.md"
            generated_path = root / "FUN_140914E88.cpp"
            report = """# Function `FUN_140914E88` at `0x140914E88`

## Function information

- **Body address count:** `8`

## Low p-code
- **Original instructions:** `2`

""" + ("P-code detail omitted from the fast excerpt.\n" * 110) + """

### `0x140914E88` `LEA RAX,[0x141c907f0]`

```text
RAX = COPY(0x141C907F0:8)
```

### `0x140914E8F` `RET`

## Decompiled C

```c
TypeDescriptor * __thiscall vfunction4(void) {
    return &RTTI_Type_Descriptor;
}
```
"""
            generated = """ehdata_h::TypeDescriptor* __thiscall vfunction4(void) {
    return (ehdata_h::TypeDescriptor*)0x141c907f0;
}
"""
            report_path.write_text(report, encoding="utf-8")
            generated_path.write_text(generated, encoding="utf-8")
            fast_report = comparator.read_fast_scan_report(report_path)
            metadata: dict[str, object] = {}

            ghidra_tokens, generated_tokens = comparator.load_pair(
                report_path,
                generated_path,
                report_text=fast_report,
                fast_scan=True,
                normalization_metadata=metadata,
            )

        self.assertNotIn("LEA RAX", fast_report)
        self.assertEqual("verified_constant_address_return", metadata.get("kind"))
        self.assertEqual(
            100.0,
            comparator.similarity(ghidra_tokens or [], generated_tokens or [], precise=False)[0],
        )

    def test_fast_report_reader_skips_large_low_pcode_middle(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            report_path = Path(temporary_directory) / "FUN_1000.md"
            code = "void FUN_1000(void) {\n  // ## Decompiled C\n  return;\n}"
            report = (
                "# Function `FUN_1000` at `0x1000`\n\n"
                "## Function information\n\n"
                "- **Body address count:** `8`\n"
                "- **Thunk:** `false`\n\n"
                "## Low p-code\n\n"
                + ("### `0x1000` `MOV RAX,RBX`\n`RAX = RBX`\n" * 20_000)
                + "\n## Decompiled C\n\n```c\n"
                + code
                + "\n```\n"
            )
            report_path.write_text(report, encoding="utf-8")

            fast_report = comparator.read_fast_scan_report(report_path)

        self.assertEqual(code, comparator.extract_ghidra_function(fast_report).strip())
        self.assertEqual(
            comparator.ghidra_report_status(report),
            comparator.ghidra_report_status(fast_report),
        )
        self.assertLess(len(fast_report), len(report) // 100)

    def test_fast_report_reader_keeps_full_report_for_push_extent_check(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            report_path = Path(temporary_directory) / "FUN_1000.md"
            report = (
                "# Function `FUN_1000` at `0x1000`\n\n"
                "## Function information\n\n"
                "- **Body address count:** `1`\n\n"
                "## Low p-code\n"
                "- **Original instructions:** `1`\n"
                "### `0x1000` `PUSH RBP`\n\n"
                "## Decompiled C\n\n```c\n"
                "void FUN_1000(void) { one(); two(); three(); }\n"
                "```\n"
            )
            report_path.write_text(report, encoding="utf-8")

            fast_report = comparator.read_fast_scan_report(report_path)

        self.assertEqual(report, fast_report)
        self.assertEqual("ghidra_body_extent_mismatch", comparator.ghidra_report_status(fast_report))

    def test_fast_scan_cli_skips_semantic_normalizers_for_scan_and_candidate_output(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            reports_root = root / "reports"
            functions_root = root / "source" / "functions" / "FUN_1000"
            reports_root.mkdir()
            functions_root.mkdir(parents=True)
            (reports_root / "FUN_1000.md").write_text(
                "## Decompiled C\n```c\nvoid FUN_1000(void) { return; }\n```\n",
                encoding="utf-8",
            )
            (functions_root / "FUN_1000.cpp").write_text(
                '#include "FUN_1000.h"\nvoid_t FUN_1000(void) { return; }\n',
                encoding="utf-8",
            )
            arguments = [
                "compare_decompilation.py",
                "--reports-root",
                str(reports_root),
                "--source-root",
                str(root / "source"),
                "--fast-scan",
                "--top",
                "1",
                "--show-diff",
                "1",
            ]

            with patch.object(comparator.sys, "argv", arguments), patch.object(
                comparator,
                "canonicalize",
                side_effect=AssertionError("fast scan must not rerun full normalization for top candidates"),
            ), patch.object(
                comparator,
                "expanded_thunk_comparison_source",
                side_effect=AssertionError("fast scan must not inspect thunk chains per report"),
            ), patch.object(comparator, "read_fast_scan_report", wraps=comparator.read_fast_scan_report) as reader:
                self.assertEqual(0, comparator.main())
                reader.assert_called_once()


if __name__ == "__main__":
    unittest.main()
