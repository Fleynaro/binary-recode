# Class Recovery Fixtures

Fixture source sketches describe expected intent for human readers. Analysis input consists only of decoded
instruction flow and canonical Low P-code submitted to Global DFG.

- [Mandatory stress specification](../../../../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md)
  defines the complete required scenario matrix.
- [Fixture tests](../class_recovery_tests.cppm) build machine facts without supplying object-family labels or roots.
- The stress suite's typed fixture manifest separates raw machine preconditions from required/prohibited semantic
  relations and explicit unresolved frontiers; it anchors each expected access to its actual Low P-code instruction
  address and ordinal, and can additionally require the exact Low P-code opcode, address space, call kind, and direct
  target. Raw validation returns a `testing::AssertionResult`; callers assert it before building the semantic model, so
  missing machine evidence stops the scenario at the prerequisite boundary. The oracle's graph-only input keeps it
  available to interprocedural test modules without importing report-rendering fixtures.
- [Test directory](../README.md) describes coverage, report generation, and focused execution.
