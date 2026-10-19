// Module purpose: verify source compiler-spec call-fixup mapping and metadata
// contracts using temporary resources, independently of a local Ghidra install.
module;

#include <gtest/gtest.h>

export module analyzers_new_compiler_injection_tests;
import std;
import analyzers_new.compiler_injections;
import analyzers_new.model;

namespace ghidra::program::model::lang::tests {

/// Own an isolated Ghidra-like resource tree for compiler injection tests.
/// Each instance removes only the uniquely named directory it created.
class TemporaryCompilerResources {
    /// Root of this test's generated resource hierarchy.
    std::filesystem::path root_;
    /// Resource path passed to the explicit `.ldefs` library constructor.
    std::filesystem::path definitionsFile_;

    /// Write one generated test resource and diagnose filesystem setup errors.
    /// @param path Destination beneath this fixture's unique temporary root.
    /// @param contents XML text used by the registry under test.
    static void writeResource(const std::filesystem::path& path, std::string_view contents) {
        std::ofstream output(path, std::ios::binary);
        if (!output) throw std::runtime_error("Unable to create compiler injection test resource");
        output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
        if (!output) throw std::runtime_error("Unable to write compiler injection test resource");
    }

public:
    /// Create a self-contained 64-bit Windows mapping and ordered fixup fixture.
    TemporaryCompilerResources() {
        static std::atomic_uint64_t sequence{};
        root_ = std::filesystem::temp_directory_path() /
            ("recode-compiler-injections-" + std::to_string(
                std::chrono::steady_clock::now().time_since_epoch().count()) + "-" +
                std::to_string(sequence.fetch_add(1, std::memory_order_relaxed)));
        const auto languageDirectory = root_ / "Ghidra" / "Processors" / "x86" / "data" / "languages";
        std::filesystem::create_directories(languageDirectory);
        definitionsFile_ = languageDirectory / "x86.ldefs";
        writeResource(definitionsFile_, R"xml(<?xml version="1.0"?>
<language_definitions>
  <language id="x86:LE:64:default">
    <compiler id="windows" spec="test-windows.cspec"/>
  </language>
</language_definitions>)xml");
        writeResource(languageDirectory / "test-windows.cspec", R"xml(<?xml version="1.0"?>
<compiler_spec>
  <!-- Commented definitions must not be registered.
  <callfixup name="disabled"><target name="disabled"/><pcode><body>RAX = 0;</body></pcode></callfixup>
  -->
  <callfixup name="z_last">
    <target name="target-second"/><target name="target-first"/>
    <pcode><body><![CDATA[RSP = RSP + 8;]]></body></pcode>
  </callfixup>
  <callfixup name="a_first">
    <target name="_alias"/><pcode><body><![CDATA[goto [RAX];]]></body></pcode>
  </callfixup>
  <callfixup name="returning">
    <target name="_returning"/><pcode><body><![CDATA[return [RAX];]]></body></pcode>
  </callfixup>
  <callfixup name="calling">
    <target name="_calling"/><pcode><body><![CDATA[call [RAX];]]></body></pcode>
  </callfixup>
</compiler_spec>)xml");
    }

    /// Remove only the generated test resources after registry destruction.
    ~TemporaryCompilerResources() {
        std::error_code ignored;
        std::filesystem::remove_all(root_, ignored);
    }

    /// Return the generated language definitions path.
    /// @return Existing temporary `.ldefs` file.
    const std::filesystem::path& definitionsFile() const { return definitionsFile_; }
};

/// Verify `.ldefs` mapping, sorted registry iteration, target order, and lookup identity.
TEST(CompilerPcodeInjectLibraryTest, PreservesMappingRegistryAndTargetOrder) {
    TemporaryCompilerResources resources;
    CompilerPcodeInjectLibrary library(resources.definitionsFile(), "x86:LE:64:default", "windows");

    const auto names = library.getCallFixupNames();
    ASSERT_EQ(names, (std::vector<std::string>{"a_first", "calling", "returning", "z_last"}));
    const auto payload = std::dynamic_pointer_cast<InjectPayloadCallfixup>(
        library.getPayload(InjectPayload::CALLFIXUP_TYPE, std::string("z_last")));
    ASSERT_NE(payload, nullptr);
    EXPECT_EQ(payload->getTargets(), (std::vector<std::string>{"target-second", "target-first"}));
    EXPECT_EQ(payload->getName(), "z_last");
    EXPECT_EQ(library.getPayload(InjectPayload::CALLFIXUP_TYPE, std::nullopt), nullptr);
    EXPECT_EQ(library.getPayload(InjectPayload::CALLOTHERFIXUP_TYPE, std::string("z_last")), nullptr);
}

/// Verify terminal and nonterminal source statements without inventing unknown flow.
TEST(CompilerPcodeInjectLibraryTest, ComputesFallthroughAndRejectsUnknownStatements) {
    TemporaryCompilerResources resources;
    CompilerPcodeInjectLibrary library(resources.definitionsFile(), "x86:LE:64:default", "windows");
    // The source body is guaranteed by this fixture; keeping typed payloads exposes their flow contract.
    const auto lookup = [&library](const std::string& name) {
        return std::dynamic_pointer_cast<CompilerCallfixupPayload>(
            library.getPayload(InjectPayload::CALLFIXUP_TYPE, name));
    };

    const auto assignment = lookup("z_last");
    const auto call = lookup("calling");
    const auto branch = lookup("a_first");
    const auto returns = lookup("returning");
    ASSERT_NE(assignment, nullptr);
    ASSERT_NE(call, nullptr);
    ASSERT_NE(branch, nullptr);
    ASSERT_NE(returns, nullptr);
    EXPECT_TRUE(assignment->isFallThru());
    EXPECT_TRUE(call->isFallThru());
    EXPECT_FALSE(branch->isFallThru());
    EXPECT_FALSE(returns->isFallThru());
    EXPECT_THROW(CompilerCallfixupPayload("unknown", {"target"}, "unrecognized terminal form;"), std::runtime_error);
}
}
