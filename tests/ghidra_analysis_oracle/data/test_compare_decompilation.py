"""Focused regression tests for Ghidra-oracle comparison and quality classification."""

from pathlib import Path
import tempfile
import unittest

import compare_decompilation as comparator


class SimilarityScoringTest(unittest.TestCase):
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


class VectorLaneNormalizationTest(unittest.TestCase):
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

    def test_unrecovered_jumptable_warning_is_not_scored_as_a_normal_result(self) -> None:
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
        self.assertEqual("ghidra_unrecovered_control_flow", comparator.ghidra_report_status(report))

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


class ThisArrayNormalizationTest(unittest.TestCase):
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


if __name__ == "__main__":
    unittest.main()
