# Patch SDK Headers

This directory is the public include root copied into generated ReCode projects. It contains no backend or DbgEng dependency.

- [`recode/`](recode/README.md) contains the macro header used next to generated hook implementations.
- The SDK module interfaces and MinHook dependency are registered by [`../CMakeLists.txt`](../CMakeLists.txt).

