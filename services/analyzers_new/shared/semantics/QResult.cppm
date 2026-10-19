/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: Preserve queue results independently from task execution,
// separating cancellation from ordinary worker errors and retaining nullable
// callback results exactly as returned by propagation callbacks.
export module analyzers_new.concurrent:QResult;
import std;
export import :QCallback;
export namespace generic::concurrent {
/// Immutable source item result; error retains original native exception identity.
/// @tparam I Input type. @tparam R Callback result type, normally a nullable handle.
template<class I,class R>class QResult {
    /// Original item identity/value retained for client completion callbacks.
    I item;
    /// Successful result, default/null after a failed/cancelled future.
    R result{};
    /// Original Future.get exception, including cancellation category.
    std::exception_ptr error;
public:
    /// Read one completed source future and preserve success/error separately.
    /// @tparam Future FutureTaskMonitor or compatible original future adapter.
    /// @param item Original submitted item. @param future Completed future to query.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QResult.java
    template<class Future>QResult(I item,Future& future):item(std::move(item)){try{result=future.get();}catch(...){error=std::current_exception();result=R{};}}
    /// Expose the exact original submitted item.
    /// @return Source item identity/value.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QResult.java
    I getItem()const{return item;}
    /// Return success/null cancellation or rethrow an ordinary future error.
    /// @return Original callback result, default/null for cancellation.
    /// @throws Original captured exception for hasError().
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QResult.java
    R getResult()const{if(hasError())std::rethrow_exception(error);return result;}
    /// Expose ordinary errors while suppressing the cancellation category.
    /// @return Original exception or null.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QResult.java
    std::exception_ptr getError()const{return hasError()?error:std::exception_ptr{};}
    /// Test the source ordinary-error predicate.
    /// @return True when error exists and is not a future cancellation.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QResult.java
    bool hasError()const{return error&&!isCancelled();}
    /// Distinguish future cancellation from a callback-thrown CancelledException.
    /// @return True only for the source CancellationException category.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QResult.java
    bool isCancelled()const{if(!error)return false;try{std::rethrow_exception(error);}catch(const CancellationException&){return true;}catch(...){return false;}}
};
}
