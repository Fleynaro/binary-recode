// Module purpose: publish the class-per-file monitor and cancellation dependency
// family and construct TaskMonitor.DUMMY only after the original stub type exists.
export module analyzers_new.task;
import std;
export import :UsrException;
export import :CancelledException;
export import :DuplicateNameException;
export import :InvalidInputException;
export import :CancelledListener;
export import :TaskMonitor;
export import :StubTaskMonitor;
export import :TaskMonitorAdapter;

namespace ghidra::util::task {
/// Original shared singleton, rather than a new dummy monitor per call.
StubTaskMonitor originalDummyMonitor;
/// Resolve the original interface-to-implementation initialization cycle.
TaskMonitor& TaskMonitor::DUMMY = originalDummyMonitor;
}
