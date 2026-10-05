// Module purpose: This test module verifies that canonical function signatures are projected into the native
// decompiler prototype provider without losing storage-piece order or prototype behavior flags.
module;

#include <gtest/gtest.h>

export module recode.service.decompiler.tests.provider;

import std;
import recode.core;
import recode.service.decompiler;

namespace recode::services::decompiler::tests {

/// Preserves all ABI inputs represented by a root signature and records a separate miss without a project query.
TEST(DecompilerServicePrototypeProvider, PreservesRootSignatureStorageAndBehaviorFlags) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"prototype-provider-root"}, core::Address{code_space, 0x1000U}};
    root.name = "aggregate_call";
    root.no_return = true;

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"Pair"};
    signature.return_storage = {core::StorageLocation{"register", 0x10U, 8U},
                                core::StorageLocation{"register", 0U, 8U}};
    signature.calling_convention = core::CallingConvention{"windows-x64", "x64-test"};
    signature.no_return = true;
    signature.inline_hint = true;
    signature.variadic = true;

    core::FunctionParameter split_parameter;
    split_parameter.name = "split_value";
    split_parameter.type = core::DataTypeId{"Pair"};
    split_parameter.storage = {core::StorageLocation{"register", 0x20U, 8U}, core::StorageLocation{"stack", 0x28U, 8U}};
    split_parameter.ordinal = 0U;
    signature.parameters.push_back(split_parameter);

    core::FunctionParameter scalar_parameter;
    scalar_parameter.name = "count";
    scalar_parameter.type = core::DataTypeId{"uint32_t"};
    scalar_parameter.storage = {core::StorageLocation{"register", 0x30U, 4U}};
    scalar_parameter.ordinal = 1U;
    scalar_parameter.indirect = true;
    signature.parameters.push_back(scalar_parameter);
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto projected = provider.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->calling_convention, "windows-x64");
    EXPECT_EQ(projected->return_type, "Pair");
    EXPECT_FALSE(projected->return_storage);
    EXPECT_EQ(projected->return_storage_pieces,
              (std::vector<recode::decompiler::Storage>{{"register", 0x10U, 8U}, {"register", 0U, 8U}}));
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].storage_pieces,
              (std::vector<recode::decompiler::Storage>{{"register", 0x20U, 8U}, {"stack", 0x28U, 8U}}));
    EXPECT_EQ(projected->parameters[1].storage, (recode::decompiler::Storage{"register", 0x30U, 4U}));
    EXPECT_TRUE(projected->parameters[1].indirect_storage);
    EXPECT_TRUE(projected->no_return);
    EXPECT_TRUE(projected->inline_function);
    EXPECT_TRUE(projected->variadic);

    EXPECT_FALSE(provider.prototype_at(0x2000U));
    const auto captured = provider.captured_prototype_assumptions();
    ASSERT_TRUE(captured);
    ASSERT_EQ(captured->size(), 2U);
    EXPECT_EQ((*captured)[0].function_address, root.key.entry);
    ASSERT_TRUE((*captured)[0].prototype);
    EXPECT_EQ((*captured)[0].prototype->parameters[0].storage_pieces, signature.parameters[0].storage);
    EXPECT_FALSE((*captured)[1].prototype);
    EXPECT_EQ((*captured)[1].function_address.offset, 0x2000U);
}

} // namespace recode::services::decompiler::tests
