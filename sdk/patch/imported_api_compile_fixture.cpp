// Module purpose: Keeps a standalone consumer of migrated KERNEL32 prototypes in the materialized-source executable.
// It proves generated declarations and the resolver compose without Windows SDK headers; its calls are compile/link
// coverage and the executable is not run as part of source validation.
#include "types/libs/kernel32.h"

/// Compile-checks representative timer, file, handle, and write APIs through their migrated declarations.
/// @return A deterministic process status if someone runs the compile-only fixture manually.
int main() {
    const auto tick = KERNEL32_DLL::GetTickCount();
    const ::winnt_h::LPCWSTR file_name{};
    const auto file = KERNEL32_DLL::CreateFileW(file_name, {}, {}, {}, {}, {}, {});
    const auto write_result = KERNEL32_DLL::WriteFile(file, {}, {}, {}, {});
    const auto close_result = KERNEL32_DLL::CloseHandle(file);
    return static_cast<int>((tick == 0U && write_result && close_result) ? 1 : 0);
}
