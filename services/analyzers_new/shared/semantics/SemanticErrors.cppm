// Module purpose: Re-export distinct source assertion and I/O error categories
// used by string analysis and shared-return commands without mixing their catches.
export module analyzers_new.semantic_errors;
export import analyzers_new.AssertException;
export import analyzers_new.IOException;
