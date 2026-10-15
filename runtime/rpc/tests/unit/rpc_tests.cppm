// Module purpose: Re-exports the production RPC interfaces consumed across the focused RPC unit-test modules.
// It provides one stable test-only import boundary while scenario ownership stays in neighboring small test modules.
export module recode.runtime.rpc.tests;

export import recode.runtime.rpc.json;
export import recode.runtime.rpc.http.authentication;
export import recode.runtime.rpc.http.request_parser;
export import recode.runtime.rpc.server;
export import recode.runtime.rpc.transport;
export import recode.runtime.rpc.protocol.parameters;
export import recode.runtime.rpc.protocol.methods;
export import recode.runtime.rpc.service.source.type_rendering;
export import recode.runtime.rpc.service.source.artifact_change_set;
export import recode.runtime.rpc.service.source.generated_source_repository;
export import recode.runtime.rpc.service.source.generated_function_artifact;
export import recode.runtime.rpc.service.source.function_artifact_builder;
export import recode.runtime.rpc.service.source.tree;
export import recode.runtime.rpc.service.source.text_builder;
export import recode.runtime.rpc.service.functions;
export import recode.runtime.rpc.service.runtime_patch;
export import recode.runtime.rpc.protocol.error;
export import recode.runtime.rpc.debugger.dto;
export import recode.runtime.api.project;
export import recode.runtime.project.config;
export import recode.runtime.project.runtime_core;
export import recode.core;
import std;
