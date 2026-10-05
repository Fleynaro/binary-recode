# IR-09: complete High P-Code graph invariant mutation matrix

## Scenario and contract

A complete native graph bundle must preserve CFG endpoint/slot integrity, unique SSA definitions, ordered inputs, exact phi routes, instruction provenance, and matching export identity. An independent test oracle scans the constructed bundle directly; the production codecs and bundle validator must also reject every deliberately corrupted candidate.

## Inputs

- Valid fixture: three High CFG blocks, two merge edges, five SSA values, two operations, and two instruction provenance rows.
- Positive contract: the unmodified bundle has no structural violations and the production validator accepts it.
- Mutation policy: each candidate starts from the same valid pair and changes one named invariant.

## Invariant results

| Candidate | Independent structural findings | Production bundle result | Oracle expectation |
|---|---|---|---|
| `valid_bundle` | None | accepts | PASS |
| `duplicate_cfg_block_id` | duplicate_cfg_block_id, missing_cfg_edge_endpoint, missing_cfg_edge_endpoint, missing_operation_parent_block | rejects | PASS |
| `missing_cfg_edge_endpoint` | missing_cfg_edge_endpoint, phi_route_not_in_cfg | rejects | PASS |
| `reused_cfg_incoming_slot` | reused_cfg_incoming_slot, phi_route_not_in_cfg | rejects | PASS |
| `zero_width_value` | zero_width_value | rejects | PASS |
| `duplicate_value_id` | duplicate_value_id | rejects | PASS |
| `duplicate_operation_id` | duplicate_operation_id, value_definition_backreference_mismatch, instruction_references_missing_operation | rejects | PASS |
| `missing_input_value` | missing_input_value | rejects | PASS |
| `multiple_ssa_definitions` | multiple_ssa_definitions, value_definition_backreference_mismatch | rejects | PASS |
| `value_definition_backreference_mismatch` | value_definition_backreference_mismatch | rejects | PASS |
| `missing_operation_parent_block` | missing_operation_parent_block, phi_route_not_in_cfg, phi_route_not_in_cfg | rejects | PASS |
| `phi_route_count_mismatch` | phi_route_count_mismatch | rejects | PASS |
| `phi_operand_ordinal_mismatch` | phi_operand_ordinal_mismatch | rejects | PASS |
| `phi_route_not_in_cfg` | phi_route_not_in_cfg | rejects | PASS |
| `non_phi_operation_has_routes` | non_phi_operation_has_routes, phi_route_not_in_cfg | rejects | PASS |
| `instruction_references_missing_operation` | instruction_references_missing_operation | rejects | PASS |
| `shared_export_fingerprint_mismatch` | shared_export_fingerprint_mismatch | rejects | PASS |
| `changed_cfg_content_under_old_digest` | None | rejects | PASS |
| `wrong_cfg_digest` | None | rejects | PASS |

## Oracle scope and limits

- The independent scan checks duplicate block/value/operation IDs, CFG endpoints and slot reuse, value widths and definition back-references, operation inputs/owners, ordered phi mappings against exact CFG edges, and instruction-to-operation references.
- Exact canonical CFG payload digest mutations are intentionally outside that structural scan; the production bundle validator must reject both changed CFG bytes under an old digest and a wrong stored digest.
- **PASS**: the valid graph is accepted, every structural mutation has an independent finding, and all mutations are rejected by the production codec/bundle boundary.
