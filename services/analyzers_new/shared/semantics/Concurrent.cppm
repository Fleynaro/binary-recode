// Module purpose: Export the source-compatible native queue dependency graph.
// Named partitions retain the original queue/FutureTaskMonitor reciprocal template
// relation without putting multiple independent primary classes in one source file.
export module analyzers_new.concurrent;
export import :ReentrantLock;
export import :ProgressTracker;
export import :SystemUtilities;
export import :GThreadPool;
export import :QCallback;
export import :QResult;
export import :QItemListener;
export import :QProgressListener;
export import :FutureTaskMonitor;
export import :ConcurrentQ;
export import :ConcurrentQBuilder;

export namespace generic::concurrent {
/// Resolve the headless source Analysis shared pool while AutoAnalysisManager is ported.
/// @return Original named pool with SystemUtilities default size applied.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java
inline std::shared_ptr<GThreadPool> getSharedAnalsysThreadPool(){auto pool=GThreadPool::getSharedThreadPool("Analysis");pool->setMaxThreadCount(ghidra::util::SystemUtilities::getDefaultThreadPoolSize());return pool;}
}
