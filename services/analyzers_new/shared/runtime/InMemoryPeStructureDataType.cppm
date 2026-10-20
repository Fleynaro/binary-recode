// Module purpose: retain a fixed-size PE loader aggregate's canonical datatype path and identity.
// This adapter lets loader-created code units occupy their exact source ranges; it deliberately does not
// claim field/component access until the corresponding PE StructureDataType behavior is ported.
export module analyzers_new.runtime:InMemoryPeStructureDataType;
import std;
import analyzers_new.model;

export namespace ghidra::program::model::data {

/// Opaque fixed-size PE structure identity used for loader header markup.
/// DataTypeManager owns the shared instance; immutable path/length invariants make it safe to share across data units.
class InMemoryPeStructureDataType final : public DataType {
    /// Canonical absolute path copied from the Ghidra PE datatype registry.
    std::string pathName_;
    /// Final path component returned by getName and getDisplayName.
    std::string name_;
    /// Positive fixed width used when Listing creates the aggregate code unit.
    int length_;

public:
    /// Construct one opaque structure descriptor with a stable category path and byte length.
    /// @param pathName Absolute Ghidra datatype path; it must contain a nonempty final component.
    /// @param length Positive mapped structure width in bytes.
    /// @throws std::invalid_argument when the path or fixed width is invalid.
    InMemoryPeStructureDataType(std::string pathName, int length)
        : pathName_(std::move(pathName)), length_(length) {
        if (pathName_.size() < 2 || pathName_.front() != '/' || pathName_.back() == '/' || length_ <= 0) {
            throw std::invalid_argument("PE structure datatype requires an absolute path and positive length");
        }
        name_ = pathName_.substr(pathName_.find_last_of('/') + 1);
        if (name_.empty()) throw std::invalid_argument("PE structure datatype path has no name");
    }

    /// Return the source category-independent type name.
    /// @return Final path component.
    std::string getName() const override { return name_; }

    /// Return the source display text for this aggregate.
    /// @return Final path component without a category prefix.
    std::string getDisplayName() const override { return name_; }

    /// Return the exact canonical path emitted by Ghidra's listing exporter.
    /// @return Absolute root/category/name datatype path.
    std::string getPathName() const override { return pathName_; }

    /// Return the source default data-label prefix for the modeled PE identity.
    /// @return Stable source prefix, or empty when the datatype has no default label.
    std::optional<std::string> getDefaultLabelPrefix() const override {
        if (pathName_ == "/ImageBaseOffset32") return "DAT";
        if (pathName_ == "/word") return "WORD";
        if (pathName_ == "/dword") return "DWORD";
        if (pathName_ == "/qword") return "QWORD";
        if (pathName_ == "/PEx64_UnwindInfo") return "UNWIND_INFO";
        if (pathName_ == "/PascalUnicode") return "s";
        if (pathName_ == "/DialogResource") return "Dialog";
        if (pathName_ == "/MenuResource") return "Menu";
        if (pathName_.starts_with("/byte[")) return "BYTE_ARR";
        return name_;
    }

    /// Return the source fixed byte size.
    /// @return Positive structure width.
    int getLength() const override { return length_; }

    /// Compare immutable path and size identity without confusing distinct same-named PE structures.
    /// @param candidate Candidate datatype, possibly null.
    /// @return True only for an equivalent descriptor of this adapter type.
    bool isEquivalent(const DataTypePtr& candidate) const override {
        const auto structure = std::dynamic_pointer_cast<InMemoryPeStructureDataType>(candidate);
        return structure && structure->pathName_ == pathName_ && structure->length_ == length_;
    }
};

}
