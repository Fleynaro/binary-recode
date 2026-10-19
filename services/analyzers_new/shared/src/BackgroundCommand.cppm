/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve BackgroundCommand's lifecycle, nullable status, and
// monitor forwarding. The generic run method accepts a native tool implementing
// executeBackgroundCommand; importing the Java GUI framework is unnecessary.
export module analyzers_new.command:BackgroundCommand;
import std;
export import :Command;
import analyzers_new.task;

export namespace ghidra::framework::cmd {
/// Background-capable typed mutation; its owner decides scheduling. @tparam T Domain object type.
template<class T> class BackgroundCommand : public Command<T> {
    /// Original human-readable command name.
    std::string name_;
    /// Whether the command can estimate its progress.
    bool hasProgress_;
    /// Whether a GUI/tool may expose cancellation for this command.
    bool canCancel_;
    /// Whether competing tool commands must wait.
    bool isModal_;
    /// Optional failure/status message; null initially.
    std::optional<std::string> statusMsg_;
protected:
    /// Store command status. @param statusMsg Nullable explanatory text retained verbatim.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    void setStatusMsg(std::optional<std::string> statusMsg) { statusMsg_ = std::move(statusMsg); }
public:
    /// Construct original unnamed noninteractive command defaults.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    BackgroundCommand() : BackgroundCommand("no-name", false, false, false) {}
    /// Preserve command flags. @param name Lifecycle label. @param hasProgress Numeric-progress support.
    /// @param canCancel Cancellation support. @param isModal Whether the tool should exclude other work.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    BackgroundCommand(std::string name, bool hasProgress, bool canCancel, bool isModal)
        : name_(std::move(name)), hasProgress_(hasProgress), canCancel_(canCancel), isModal_(isModal) {}
    /// Forward monitorless calls to the one shared DUMMY. @param obj Mutable domain. @return Concrete result.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    bool applyTo(T& obj) final { return applyTo(obj, ghidra::util::task::TaskMonitor::DUMMY); }
    /// Execute a concrete mutation. @param obj Mutable domain. @param monitor Non-owning progress/cancellation monitor.
    /// @return Whether the concrete command succeeded; cancellation policy remains the original command's.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    virtual bool applyTo(T& obj, ghidra::util::task::TaskMonitor& monitor) = 0;
    /// @return Stable original command name.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    std::string getName() const override { return name_; }
    /// @return Whether progress display was requested at construction.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    bool hasProgress() const { return hasProgress_; }
    /// @return Whether cancel display was requested at construction.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    bool canCancel() const { return canCancel_; }
    /// @return Whether tool execution is modal.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    bool isModal() const { return isModal_; }
    /// Default disposal has no side effects, exactly as in the source.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    virtual void dispose() {}
    /// Default completion has no side effects, exactly as in the source.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    virtual void taskCompleted() {}
    /// @return Original nullable status value.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    std::optional<std::string> getStatusMsg() const override { return statusMsg_; }
    /// @return Virtual getName result, preserving overrides.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    virtual std::string toString() const { return this->getName(); }
    /// Delegate scheduling to a tool. @tparam Tool Native tool contract. @param tool Scheduling tool.
    /// @param obj Domain object whose lifetime is retained by the tool's execution contract.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/BackgroundCommand.java
    template<class Tool> void run(Tool& tool, T& obj) { tool.executeBackgroundCommand(this, obj); }
};
}
