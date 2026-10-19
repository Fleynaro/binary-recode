/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: identify a private event queue by object identity. The original
// class is intentionally empty; queue ownership and buffering belong to Program.
export module analyzers_new.model:EventQueueID;
import std;

export namespace ghidra::framework::model {
/// Opaque queue identity; use a shared handle and compare pointer identity, never an integer surrogate.
class EventQueueID final {};
}
