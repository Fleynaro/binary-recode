// Module purpose: This small executable entry validates that all schema snapshot fixtures link into a standalone
// Windows executable, providing the compiled image used by function-name and entry-address lookups in integration tests.
// The standalone executable ensures each fixture has a linkable native body before recorder tests select it by name.
import std;
import recode.test_snapshot.fixtures;

/// Runs every compiled native fixture through its deterministic smoke wrapper.
/// @return Zero when every fixture has a nonzero entry and its smoke result matches the expected scenario.
int main() {
    using namespace recode::test_snapshot::fixtures;
    for (const auto& fixture : fixture_functions()) {
        if (fixture.address == 0U || fixture.exercise == nullptr || fixture.exercise() == 0U)
            return 1;
    }
    return 0;
}
