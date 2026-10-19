/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: Retain the source completion listener including failures and
// cancellation, independently from optional result collection.
export module analyzers_new.concurrent:QItemListener;
import std;
export import :QResult;
export namespace generic::concurrent {
/// Queue completion observer, owned by caller/queue through shared handles.
/// @tparam I Input type. @tparam R Callback result type.
template<class I,class R>class QItemListener {
public:
    /// Release concrete observers through the interface.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QItemListener.java (C++ lifetime bridge)
    virtual ~QItemListener()=default;
    /// Observe completion before the owning queue updates its counters.
    /// @param result Original completed result object.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QItemListener.java
    virtual void itemProcessed(const QResult<I,R>& result)=0;
};
}
