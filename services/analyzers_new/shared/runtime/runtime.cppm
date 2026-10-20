// Module purpose: expose concrete NEW analyzer runtime adapters through one named-module import.
// Runtime implementation remains independent of the legacy analyzer service and composes with the shared source model.
export module analyzers_new.runtime;
export import analyzers_new.PseudoDisassemblerContext;
export import :InMemoryReference;
export import :InMemoryReferenceManager;
export import :InMemoryOptions;
export import :InMemoryAddressFactory;
export import :InMemoryServices;
export import :InMemoryInstruction;
export import :InMemoryFunctions;
export import :InMemoryListing;
export import :InMemoryPeStructureDataType;
export import :InMemoryProgram;
