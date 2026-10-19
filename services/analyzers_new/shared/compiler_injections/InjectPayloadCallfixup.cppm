// Module purpose: define the model contract for compiler call-fixup payloads.
// The target list is source-ordered because the Call-Fixup Installer consumes
// that order when resolving duplicate function aliases.
export module analyzers_new.model:InjectPayloadCallfixup;
import std;
export import :InjectPayload;

export namespace ghidra::program::model::lang {

/// Model the source-specific call-fixup target list consumed by analyzer matching.
/// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/InjectPayloadCallfixup.java
class InjectPayloadCallfixup : public InjectPayload {
public:
    /// Destroy a call-fixup payload through the shared source payload contract.
    virtual ~InjectPayloadCallfixup() = default;

    /// Return exact target symbol names in compiler-spec declaration order.
    /// @return Ordered, case-sensitive target names owned by this immutable payload.
    virtual std::vector<std::string> getTargets() const = 0;
};
}
