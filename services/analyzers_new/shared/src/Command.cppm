/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: expose Ghidra's domain-mutation command contract independently of
// persistence and GUI tooling. The domain type is a template parameter, preserving
// command type safety without importing Program into the generic command layer.
export module analyzers_new.command:Command;
import std;

export namespace ghidra::framework::cmd {
/// Typed mutation owned by the caller or analysis queue. @tparam T Domain object type.
template<class T> class Command {
public:
    /// Destroy concrete commands through queue-owned pointers.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/Command.java
    virtual ~Command() = default;
    /// Apply a mutation. @param obj Mutable domain object. @return Source success result.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/Command.java
    virtual bool applyTo(T& obj) = 0;
    /// Read explanatory status. @return Null unless a concrete command sets status.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/Command.java
    virtual std::optional<std::string> getStatusMsg() const = 0;
    /// Read command name. @return Stable lifecycle label.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/Command.java
    virtual std::string getName() const = 0;
};
}
