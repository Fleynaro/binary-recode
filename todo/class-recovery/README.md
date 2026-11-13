# Class Recovery and Program Semantic Model Planning

This directory contains the design and required regression specification for a standalone service under
services/class-recovery. The service is intended to build a compact Program Semantic Model over the existing
Global DFG for type/layout recovery, contextual object interpretation and semantic tags.

- [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) is the implementation plan:
  architecture, current repository gaps, stable identities, rule execution, contextual guards and memory,
  packed fields, dynamic dispatch, compact persistence, tests, reports and staged acceptance gates.
- [RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md](RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md) is the supplied
  mandatory fixture specification, retained unchanged. Its SHA-256 is
  FF41BFD729D9013E1FF8344E6E75A2E2B0A1085C97C97A0B67C9679F43960588.
- [Global DFG](../../services/global_dfg/README.md) is the existing machine graph/query service consumed by the
  proposed model.
- [Simple class recovery](../../services/global_dfg/tests/simple_class_recovery/README.md) is a test-only example
  and baseline source; it is not the proposed production analyzer.
- [Task execution report](../../tasks/2026-10-16_02-36-28_semantic-evidence-index-plan.md) records the design work and
  documentation validation.
- [Parent planning directory](../) contains other repository design tasks.

The user's current request is planning only. No service implementation is included here. The design preserves
the fixture's machine/semantic cases while adapting its live incremental-update requirements to the user's
explicit acceptance of complete semantic rebuilds. Unchanged Global DFG bodies still remain reusable, and every
new generation must eliminate unsupported old conclusions.
