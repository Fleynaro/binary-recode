# REPORT-REFERENCE-SUPPORT - Independent whole-set oracle

The evaluator repeatedly scans declared records; it does not call the registry eligibility routine.

### initial AND support

| Hypothesis | Reference eligible | Production eligible | Match |
|---|---|---|---|
| H0 (hyp-sha256-v1-7be8e240f738e3f638237f5a5e1d2728) | yes | yes | match |
| H1 (hyp-sha256-v1-b05184903b2b4a30125e5114df609727) | yes | yes | match |
| H2 (hyp-sha256-v1-29fa7df9f48d2f999efa4feeb69832a5) | yes | yes | match |
| H3 (hyp-sha256-v1-8255d72beeba0421bb617d556b6ed925) | yes | yes | match |
| H4 (hyp-sha256-v1-5bea7f6f5b50c4d8d29f0fb44afb6827) | yes | yes | match |

| Recipe | Reference eligible | Production eligible | Match |
|---|---|---|---|
| R0 (drv-sha256-v1-bddd22a7f8a6a61597a807202d2b9ad9) | yes | yes | match |
| R1 (drv-sha256-v1-b2f388de5426273cf279eca88db79a78) | yes | yes | match |
| R2 (drv-sha256-v1-f0a5f66e34889a56601728169e8ed553) | yes | yes | match |
| R3 (drv-sha256-v1-3b13bd993a68c73a4df7e8c636020cb9) | yes | yes | match |
| R4 (drv-sha256-v1-53881e671b69ff72149e7e5909f543b1) | yes | yes | match |
| R5 (drv-sha256-v1-a50fe85caed49a7bef355d7d1de8375d) | no | no | match |

### activate OR alternative

| Hypothesis | Reference eligible | Production eligible | Match |
|---|---|---|---|
| H0 (hyp-sha256-v1-7be8e240f738e3f638237f5a5e1d2728) | yes | yes | match |
| H1 (hyp-sha256-v1-b05184903b2b4a30125e5114df609727) | yes | yes | match |
| H2 (hyp-sha256-v1-29fa7df9f48d2f999efa4feeb69832a5) | yes | yes | match |
| H3 (hyp-sha256-v1-8255d72beeba0421bb617d556b6ed925) | yes | yes | match |
| H4 (hyp-sha256-v1-5bea7f6f5b50c4d8d29f0fb44afb6827) | yes | yes | match |

| Recipe | Reference eligible | Production eligible | Match |
|---|---|---|---|
| R0 (drv-sha256-v1-bddd22a7f8a6a61597a807202d2b9ad9) | yes | yes | match |
| R1 (drv-sha256-v1-b2f388de5426273cf279eca88db79a78) | yes | yes | match |
| R2 (drv-sha256-v1-f0a5f66e34889a56601728169e8ed553) | yes | yes | match |
| R3 (drv-sha256-v1-3b13bd993a68c73a4df7e8c636020cb9) | yes | yes | match |
| R4 (drv-sha256-v1-53881e671b69ff72149e7e5909f543b1) | yes | yes | match |
| R5 (drv-sha256-v1-a50fe85caed49a7bef355d7d1de8375d) | yes | yes | match |

### withdraw one AND premise

| Hypothesis | Reference eligible | Production eligible | Match |
|---|---|---|---|
| H0 (hyp-sha256-v1-7be8e240f738e3f638237f5a5e1d2728) | yes | yes | match |
| H1 (hyp-sha256-v1-b05184903b2b4a30125e5114df609727) | no | no | match |
| H2 (hyp-sha256-v1-29fa7df9f48d2f999efa4feeb69832a5) | yes | yes | match |
| H3 (hyp-sha256-v1-8255d72beeba0421bb617d556b6ed925) | yes | yes | match |
| H4 (hyp-sha256-v1-5bea7f6f5b50c4d8d29f0fb44afb6827) | yes | yes | match |

| Recipe | Reference eligible | Production eligible | Match |
|---|---|---|---|
| R0 (drv-sha256-v1-bddd22a7f8a6a61597a807202d2b9ad9) | yes | yes | match |
| R1 (drv-sha256-v1-b2f388de5426273cf279eca88db79a78) | no | no | match |
| R2 (drv-sha256-v1-f0a5f66e34889a56601728169e8ed553) | yes | yes | match |
| R3 (drv-sha256-v1-3b13bd993a68c73a4df7e8c636020cb9) | yes | yes | match |
| R4 (drv-sha256-v1-53881e671b69ff72149e7e5909f543b1) | no | no | match |
| R5 (drv-sha256-v1-a50fe85caed49a7bef355d7d1de8375d) | yes | yes | match |

### withdraw OR premise support

| Hypothesis | Reference eligible | Production eligible | Match |
|---|---|---|---|
| H0 (hyp-sha256-v1-7be8e240f738e3f638237f5a5e1d2728) | yes | yes | match |
| H1 (hyp-sha256-v1-b05184903b2b4a30125e5114df609727) | no | no | match |
| H2 (hyp-sha256-v1-29fa7df9f48d2f999efa4feeb69832a5) | yes | yes | match |
| H3 (hyp-sha256-v1-8255d72beeba0421bb617d556b6ed925) | no | no | match |
| H4 (hyp-sha256-v1-5bea7f6f5b50c4d8d29f0fb44afb6827) | no | no | match |

| Recipe | Reference eligible | Production eligible | Match |
|---|---|---|---|
| R0 (drv-sha256-v1-bddd22a7f8a6a61597a807202d2b9ad9) | yes | yes | match |
| R1 (drv-sha256-v1-b2f388de5426273cf279eca88db79a78) | no | no | match |
| R2 (drv-sha256-v1-f0a5f66e34889a56601728169e8ed553) | yes | yes | match |
| R3 (drv-sha256-v1-3b13bd993a68c73a4df7e8c636020cb9) | no | no | match |
| R4 (drv-sha256-v1-53881e671b69ff72149e7e5909f543b1) | no | no | match |
| R5 (drv-sha256-v1-a50fe85caed49a7bef355d7d1de8375d) | no | no | match |

### withdraw final OR proof

| Hypothesis | Reference eligible | Production eligible | Match |
|---|---|---|---|
| H0 (hyp-sha256-v1-7be8e240f738e3f638237f5a5e1d2728) | yes | yes | match |
| H1 (hyp-sha256-v1-b05184903b2b4a30125e5114df609727) | no | no | match |
| H2 (hyp-sha256-v1-29fa7df9f48d2f999efa4feeb69832a5) | yes | yes | match |
| H3 (hyp-sha256-v1-8255d72beeba0421bb617d556b6ed925) | no | no | match |
| H4 (hyp-sha256-v1-5bea7f6f5b50c4d8d29f0fb44afb6827) | no | no | match |

| Recipe | Reference eligible | Production eligible | Match |
|---|---|---|---|
| R0 (drv-sha256-v1-bddd22a7f8a6a61597a807202d2b9ad9) | yes | yes | match |
| R1 (drv-sha256-v1-b2f388de5426273cf279eca88db79a78) | no | no | match |
| R2 (drv-sha256-v1-f0a5f66e34889a56601728169e8ed553) | yes | yes | match |
| R3 (drv-sha256-v1-3b13bd993a68c73a4df7e8c636020cb9) | no | no | match |
| R4 (drv-sha256-v1-53881e671b69ff72149e7e5909f543b1) | no | no | match |
| R5 (drv-sha256-v1-a50fe85caed49a7bef355d7d1de8375d) | no | no | match |

- Retired activation retry: rejected; the one-shot tag cannot resurrect support.
