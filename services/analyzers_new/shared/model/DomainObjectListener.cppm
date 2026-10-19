/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve the original domain change callback boundary. Program
// retains listener identities and controls private queue delivery and flushing.
export module analyzers_new.model:DomainObjectListener;
export import :DomainObjectChangedEvent;

export namespace ghidra::framework::model {
/// Identity-bearing observer owned by the subscribing service.
class DomainObjectListener {
public:
    /// Release concrete listeners after all subscriptions and delivery snapshots are released.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectListener.java
    virtual ~DomainObjectListener() = default;
    /// Observe a transient batch. @param ev Ordered delivery envelope valid only during this call.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectListener.java
    virtual void domainObjectChanged(const DomainObjectChangedEvent& ev) = 0;
};
}
