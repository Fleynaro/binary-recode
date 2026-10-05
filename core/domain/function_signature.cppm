// Module purpose: This module defines the canonical return, ordered-parameter, calling-convention, and ABI-storage
// model shared by analyzed functions and explicit signature types.
export module recode.core.function_signature;

import std;
import recode.core.data_type;
import recode.core.storage_location;

export namespace recode::core {

/// Describes one parameter in a recovered or user-assigned signature.
struct FunctionParameter {
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Type descriptor associated with the value.
    DataTypeId type;
    /// Storage location assigned to the represented variable or value.
    std::vector<StorageLocation> storage;
    /// Zero-based position of this parameter in the signature.
    std::uint32_t ordinal{};
    /// Whether the parameter is passed indirectly through its storage.
    bool indirect{};
    /// Human-authored comment attached to the function or parameter.
    std::string comment;
    /// Stable signature-local row identity retained when parameters change order.
    std::string id;
};

/// Names an ABI calling convention and its stable resource identity.
struct CallingConvention {
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Compiler specification identity used to select ABI rules.
    std::string compiler_spec_id;
};

/// Stores an immutable function prototype, including its documentation and ABI assignments.
struct FunctionSignature {
    /// Ordered parameters represented by the signature.
    std::vector<FunctionParameter> parameters;
    /// User documentation rendered above the generated function declaration.
    std::string comment;
    /// Return data type in the function signature.
    DataTypeId return_type;
    /// ABI storage assigned to the return value.
    std::vector<StorageLocation> return_storage;
    /// Calling convention that determines parameter and return storage.
    CallingConvention calling_convention;
    /// Whether the function accepts a variable number of arguments.
    bool variadic{};
    /// Whether the function is known not to return to its caller.
    bool no_return{};
    /// Whether the signature marks the function as a candidate for inlining.
    bool inline_hint{};
    /// Whether the calling convention passes an implicit this pointer.
    bool this_call{};
    /// Origin label for the signature, such as analysis or user input.
    std::string source;
};

} // namespace recode::core
