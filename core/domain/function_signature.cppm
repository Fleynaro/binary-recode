export module recode.core.function_signature;

import std;
import recode.core.data_type;
import recode.core.storage_location;

export namespace recode::core {

/// Describes one parameter in a recovered or user-assigned signature.
struct FunctionParameter {
    std::string name;
    DataTypeId type;
    std::vector<StorageLocation> storage;
    std::uint32_t ordinal{};
    bool indirect{};
    std::string comment;
    /// Stable signature-local row identity retained when parameters change order.
    std::string id;
};

/// Names an ABI calling convention and its stable resource identity.
struct CallingConvention {
    std::string name;
    std::string compiler_spec_id;
};

/// Stores an immutable function prototype, including its documentation and ABI assignments.
struct FunctionSignature {
    std::vector<FunctionParameter> parameters;
    /// User documentation rendered above the generated function declaration.
    std::string comment;
    DataTypeId return_type;
    std::vector<StorageLocation> return_storage;
    CallingConvention calling_convention;
    bool variadic{};
    bool no_return{};
    bool inline_hint{};
    bool this_call{};
    std::string source;
};

} // namespace recode::core
