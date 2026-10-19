/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve ordered compound command dispatch, monitor forwarding
// and first-failure status propagation without importing Java GUI/domain services.
export module analyzers_new.CompoundBackgroundCommand;
import std;
import analyzers_new.command;
import analyzers_new.task;
export namespace ghidra::framework::cmd {
/// Retains typed commands in insertion order; callers keep the target domain alive for dispatch.
/// @tparam T Mutable domain object passed to every child command.
template<class T> class CompoundBackgroundCommand final : public BackgroundCommand<T> {
    /// Retained source list order and polymorphic command identity.
    std::vector<std::shared_ptr<Command<T>>> commands_;
public:
    /// Construct source flags and empty child list.
    /// @param name Stable command title. @param modal Original exclusion flag. @param canCancel Original cancel flag.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/CompoundBackgroundCommand.java (<init>)
    CompoundBackgroundCommand(std::string name, bool modal, bool canCancel)
        : BackgroundCommand<T>(std::move(name), false, canCancel, modal) {}
    /// Dispatch children in order, forwarding the monitor only to background-capable commands.
    /// @param object Borrowed mutable domain. @param monitor Borrowed cancellation monitor.
    /// @return False at cancellation/first failed child, preserving its nullable source status.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/CompoundBackgroundCommand.java (applyTo)
    bool applyTo(T& object, ghidra::util::task::TaskMonitor& monitor) override {
        for (const auto& command : commands_) {
            if (monitor.isCancelled()) { this->setStatusMsg(std::string("Cancelled")); return false; }
            const auto background = std::dynamic_pointer_cast<BackgroundCommand<T>>(command);
            const bool success = background ? background->applyTo(object, monitor) : command->applyTo(object);
            if (!success) { this->setStatusMsg(command->getStatusMsg()); return false; }
        }
        return true;
    }
    /// Retain one source command at the end of the dispatch sequence.
    /// @param command Non-null typed child command.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/CompoundBackgroundCommand.java (add)
    void add(std::shared_ptr<Command<T>> command) {
        if (!command) throw std::invalid_argument("Compound command child cannot be null");
        commands_.push_back(std::move(command));
    }
    /// Read source child count. @return Number of retained children.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/CompoundBackgroundCommand.java (size)
    int size() const { return static_cast<int>(commands_.size()); }
    /// Test source list emptiness. @return True before any child is added.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/CompoundBackgroundCommand.java (isEmpty)
    bool isEmpty() const { return commands_.empty(); }
};
}
