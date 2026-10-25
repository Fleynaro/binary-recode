// Module purpose: This module separates content-addressed object identity from logical artifact identity so callers
// can deduplicate identical bytes without confusing where or why an object is used.
export module recode.runtime.storage.objects.identity;

import std;
import recode.core;

export namespace recode::runtime::storage::objects {

namespace core = recode::core;

/// Tags an immutable object's content digest so it cannot be passed where a logical artifact identity is required.
struct ObjectIdTag;

/// Identifies canonical object bytes by their lowercase SHA-256 digest; it never encodes artifact or scope identity.
using ObjectId = core::StrongIdentifier<ObjectIdTag>;

} // namespace recode::runtime::storage::objects
