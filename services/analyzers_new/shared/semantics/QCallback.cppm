/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: Retain the source process(item,monitor) callback boundary as a
// native callable, plus forward declarations needed for the original queue/task
// template cycle. Callable captures retain the same borrowed Program lifetime.
export module analyzers_new.concurrent:QCallback;
import std;
export import analyzers_new.task;
export namespace generic::concurrent {
/// Source QCallback.process expressed as a C++ owning callable.
/// @tparam I Input item. @tparam R Nullable/result value returned by the callback.
/// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QCallback.java
template<class I,class R>using QCallback=std::function<R(I,ghidra::util::task::TaskMonitor&)>;
/// Forward declaration preserves the original reciprocal queue/task relationship.
template<class I,class R>class ConcurrentQ;
/// Forward declaration for queue-owned worker task monitors.
template<class I,class R>class FutureTaskMonitor;
/// Java future cancellation category, distinct from a callback's CancelledException.
class CancellationException:public std::runtime_error {
public:
    /// Construct source Future.get cancellation category.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QResult.java (java.util.concurrent.CancellationException)
    CancellationException():std::runtime_error("CancellationException"){}
};
}
