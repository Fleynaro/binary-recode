#include <windows.h>

/// Keeps the fixture process alive with no debugger-triggered exceptions for attach tests.
int main() {
    Sleep(300'000U);
    return 0;
}
