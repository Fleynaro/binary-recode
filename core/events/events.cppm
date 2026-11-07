// Module purpose: This is the public aggregate import for typed project-change events and envelopes, giving persistence
// and projection code one consistent event vocabulary.
export module recode.core.events;

export import recode.core.events.schema_registry;
export import recode.core.events.event;
export import recode.core.events.project;
export import recode.core.events.memory;
export import recode.core.events.data_object;
export import recode.core.events.code;
export import recode.core.events.reference;
export import recode.core.events.function;
export import recode.core.events.symbol;
export import recode.core.events.type;
export import recode.core.events.namespace_path;
export import recode.core.events.generated_source;
export import recode.core.events.analysis;
export import recode.core.events.migration;
export import recode.core.events.bookmark;
