/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: retain each source relocation record, including its loader-specific nullable payload.
// PE loader status and payload remain distinct from the parser's raw type/target data so exporters
// serialize only the fields Ghidra actually initializes for the default no-rebase load path.
export module analyzers_new.model:Relocation;
import std;
export import :ModelTypes;

export namespace ghidra::program::model::reloc {

class Relocation;
/// Nullable identity-bearing relocation entry retained by its owning table.
using RelocationPtr = std::shared_ptr<Relocation>;

/// One source relocation and the nullable diagnostic payload initialized by its loader.
class Relocation {
public:
    /// Source-compatible relocation outcome identifiers retained in persisted Ghidra records.
    enum class Status : std::int32_t {
        /// Unknown status; bytes may have been changed by an older loader record.
        UNKNOWN = 0,
        /// Relocation was deliberately skipped and is not a failure.
        SKIPPED = 1,
        /// Relocation kind had no supported application handler.
        UNSUPPORTED = 2,
        /// A supported relocation could not be applied.
        FAILURE = 3,
        /// Relocation succeeded but depends on a later relocation to modify memory.
        PARTIAL = 4,
        /// Relocation applied successfully and modified memory bytes.
        APPLIED = 5,
        /// Loader modified memory through a non-standard relocation operation.
        APPLIED_OTHER = 6
    };

private:
    /// Address where the loader records this relocation.
    address::AddressPtr address_;
    /// Exact loader outcome, not inferred from whether optional payload exists.
    Status status_;
    /// Relocation operation identifier defined by the owning loader.
    std::int32_t type_;
    /// Nullable loader-specific values; PE's preferred-base loader supplies null.
    std::optional<std::vector<std::int64_t>> values_;
    /// Nullable original affected bytes; skipped PE relocations have no captured bytes.
    std::optional<std::vector<std::int8_t>> bytes_;
    /// Nullable symbol identity text supplied by the loader.
    std::optional<std::string> symbolName_;

public:
    /// Retain the loader's exact relocation fields without deriving missing payload.
    /// @param address Non-null address at which the relocation is recorded.
    /// @param status Source relocation outcome.
    /// @param type Loader-defined relocation type value.
    /// @param values Optional loader-specific values, retained as signed Java long values.
    /// @param bytes Optional original affected bytes, retained as signed Java bytes.
    /// @param symbolName Optional symbol name supplied by the loader.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/reloc/Relocation.java
    Relocation(address::AddressPtr address, Status status, std::int32_t type,
               std::optional<std::vector<std::int64_t>> values,
               std::optional<std::vector<std::int8_t>> bytes,
               std::optional<std::string> symbolName)
        : address_(std::move(address)), status_(status), type_(type), values_(std::move(values)),
          bytes_(std::move(bytes)), symbolName_(std::move(symbolName)) {
        if (!address_) throw std::invalid_argument("Relocation address must not be null");
        static_cast<void>(getStatusValue(status_));
    }

    /// Resolve a persisted Ghidra status number without accepting invented values.
    /// @param value Persisted status integer.
    /// @return Matching source status.
    /// @throws std::invalid_argument When the integer is not a defined status.
    static Status getStatus(std::int32_t value) {
        switch (value) {
            case 0: return Status::UNKNOWN;
            case 1: return Status::SKIPPED;
            case 2: return Status::UNSUPPORTED;
            case 3: return Status::FAILURE;
            case 4: return Status::PARTIAL;
            case 5: return Status::APPLIED;
            case 6: return Status::APPLIED_OTHER;
            default: throw std::invalid_argument("Undefined relocation status value: " + std::to_string(value));
        }
    }

    /// Read the database-compatible numeric status value.
    /// @param status Source status enumerator.
    /// @return Stable persisted integer.
    /// @throws std::invalid_argument When passed an invalid enum representation.
    static std::int32_t getStatusValue(Status status) {
        switch (status) {
            case Status::UNKNOWN: return 0;
            case Status::SKIPPED: return 1;
            case Status::UNSUPPORTED: return 2;
            case Status::FAILURE: return 3;
            case Status::PARTIAL: return 4;
            case Status::APPLIED: return 5;
            case Status::APPLIED_OTHER: return 6;
            default: throw std::invalid_argument("Undefined relocation status enumerator");
        }
    }

    /// Test whether the source status describes bytes that may have been modified.
    /// @param status Source status enumerator.
    /// @return True for UNKNOWN, APPLIED, and APPLIED_OTHER only.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/reloc/Relocation.java (Status.hasBytes)
    static bool statusHasBytes(Status status) {
        return status == Status::UNKNOWN || status == Status::APPLIED || status == Status::APPLIED_OTHER;
    }

    /// Read this record's address.
    /// @return Retained relocation address.
    address::AddressPtr getAddress() const { return address_; }
    /// Read this record's exact loader outcome.
    /// @return Source status, independent of optional byte payload.
    Status getStatus() const { return status_; }
    /// Read the source enum name used by entity inventories.
    /// @return Uppercase Ghidra Status name matching this record's enumerator.
    std::string_view getStatusName() const {
        switch (status_) {
            case Status::UNKNOWN: return "UNKNOWN";
            case Status::SKIPPED: return "SKIPPED";
            case Status::UNSUPPORTED: return "UNSUPPORTED";
            case Status::FAILURE: return "FAILURE";
            case Status::PARTIAL: return "PARTIAL";
            case Status::APPLIED: return "APPLIED";
            case Status::APPLIED_OTHER: return "APPLIED_OTHER";
            default: throw std::invalid_argument("Undefined relocation status enumerator");
        }
    }
    /// Read the loader-defined relocation operation.
    /// @return Original type integer.
    std::int32_t getType() const { return type_; }
    /// Read values supplied by this loader.
    /// @return Null when the loader did not supply values; otherwise the retained array.
    const std::optional<std::vector<std::int64_t>>& getValues() const { return values_; }
    /// Read the original bytes supplied by this loader.
    /// @return Null when the loader did not capture bytes; otherwise the retained array.
    const std::optional<std::vector<std::int8_t>>& getBytes() const { return bytes_; }
    /// Read the symbol name supplied by this loader.
    /// @return Null when this relocation is not associated with a symbol name.
    const std::optional<std::string>& getSymbolName() const { return symbolName_; }
    /// Report the number of captured source bytes.
    /// @return Array length, or zero when bytes were not retained.
    std::int32_t getLength() const { return bytes_ ? static_cast<std::int32_t>(bytes_->size()) : 0; }
};

} // namespace ghidra::program::model::reloc
