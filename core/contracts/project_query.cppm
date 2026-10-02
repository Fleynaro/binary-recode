// Module purpose: This module declares the revision-stamped, read-only project query surface. It keeps shared callers independent of runtime infrastructure so implementations can be composed or replaced without changing the core interface.
export module recode.core.contracts.project_query;

import std;
import recode.core.address;
import recode.core.address_range;
import recode.core.data_object;
import recode.core.function;
import recode.core.identifiers;
import recode.core.instruction;
import recode.core.memory_region;
import recode.core.reference;
import recode.core.symbol;
import recode.core.data_type;

export namespace recode::core::contracts {

/// Provides a revision-stamped read-only view over the current projection.
class IProjectQuery {
public:
    /// Releases a query provider through its contract.
    virtual ~IProjectQuery() = default;

    /// Returns the revision represented by this query view.
    [[nodiscard]] virtual Revision current_revision() const = 0;

    /// Returns the latest persisted event timestamp for an entity, in Unix milliseconds.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    [[nodiscard]] virtual std::optional<std::uint64_t> last_modified_at(std::string_view entity_id) const = 0;

    /// Returns one instruction at an exact address.
    /// @param address Exact address of the instruction to retrieve.
    [[nodiscard]] virtual std::optional<Instruction> instruction_at(Address address) const = 0;

    /// Returns one function at an entry address.
    /// @param address Entry address of the function to retrieve.
    [[nodiscard]] virtual std::optional<FunctionSnapshot> function_at(Address address) const = 0;

    /// Returns the function containing an address, if known.
    /// @param address Address to locate inside a function body.
    [[nodiscard]] virtual std::optional<FunctionSnapshot> function_containing(Address address) const = 0;

    /// Returns all current functions in deterministic entry order.
    [[nodiscard]] virtual std::vector<FunctionSnapshot> functions() const = 0;

    /// Returns all current instructions in deterministic address order.
    [[nodiscard]] virtual std::vector<Instruction> instructions() const = 0;

    /// Returns matching instructions in address order without copying unrelated project instructions.
    /// It returns one copied instruction per projected address contained by the normalized ranges.
    /// @param ranges Address ranges that bound the operation.
    [[nodiscard]] virtual std::vector<Instruction> instructions_in(const AddressRangeSet& ranges) const = 0;

    /// Returns all current data objects.
    [[nodiscard]] virtual std::vector<DataObject> data_objects() const = 0;

    /// Returns references originating at an address.
    /// @param address Source address whose outgoing references are requested.
    [[nodiscard]] virtual std::vector<Reference> references_from(Address address) const = 0;

    /// Returns current symbols.
    [[nodiscard]] virtual std::vector<Symbol> symbols() const = 0;

    /// Returns current mapped memory regions.
    [[nodiscard]] virtual std::vector<MemoryRegion> memory_regions() const = 0;

    /// Returns all current canonical data-type descriptors in stable ID order.
    [[nodiscard]] virtual std::vector<DataTypeDescriptor> data_types() const = 0;

    /// Returns one canonical data type by stable identity, if it exists.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] virtual std::optional<DataTypeDescriptor> data_type(std::string_view id) const = 0;

    /// Returns all generated type-file bindings in deterministic path order.
    [[nodiscard]] virtual std::vector<DataTypeFileBinding> data_type_files() const = 0;
};

} // namespace recode::core::contracts
