// Module purpose: This is the public runtime import for backend lifecycle and infrastructure entry points, exposing
// composition without merging component ownership.
export module recode.runtime;

export import recode.runtime.workers;
export import recode.runtime.event_bus;
export import recode.runtime.event_store;
export import recode.runtime.projections;
export import recode.runtime.analysis;
export import recode.runtime.task_queue.sqlite_store;
export import recode.runtime.task_queue.dependency_index;
export import recode.runtime.task_queue.dispatcher;
export import recode.runtime.task_queue.decompilation_snapshot;
