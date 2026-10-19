/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: expose the identity-bearing callback used by Ghidra task monitors.
// Monitor adapters retain weak references so a listener cannot keep a task alive.
export module analyzers_new.task:CancelledListener;
import std;

export namespace ghidra::util::task {
/// Observer owned by its caller; notification can reenter a monitor.
class CancelledListener {
public:
    /// Allow derived listeners to release resources when their caller drops ownership.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/CancelledListener.java
    virtual ~CancelledListener() = default;
    /// Observe cancellation-state change; the original adapter also invokes this on clearing.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/CancelledListener.java
    virtual void cancelled() = 0;
};
}
