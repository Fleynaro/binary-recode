// Module purpose: This module defines register descriptors and storage identity used by decoding and debugging. Keeping
// this vocabulary in core lets services and persistence exchange the same meaning without coupling values to project
// lifecycle or native implementations. `register` is a C++ keyword, so the source path uses the architecture catalog
// name while the compiled module uses an equivalent legal module identifier.
export module recode.core.register_descriptor;

export import recode.core.storage_location;

export namespace recode::core {

/// Provides the catalog name for register descriptors while retaining one storage representation.
using Register = RegisterDescriptor;

} // namespace recode::core
