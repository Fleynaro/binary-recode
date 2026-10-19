/* ###
 * IP: GHIDRA
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: retain every original event enum constant and its per-run compact
// identity. Portable event comparisons use names because Java IDs vary by run.
export module analyzers_new.model:ProgramEvent;
import std;
export import :EventType;
import :DomainObjectEventIdGenerator;

export namespace ghidra::program::util {
/// Immutable Java enum handles for ProgramEvent; fixed objects have process lifetime.
class ProgramEvent final : public ghidra::framework::model::EventType {
    /// Original enum identifier, retained as portable event metadata.
    std::string_view name_;
    /// Unique compact identity shared with every other registered event family.
    std::int32_t id_;
    /// Register the source enum instance. @param name Original enum identifier.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramEvent.java
    explicit ProgramEvent(std::string_view name) : name_(name), id_(ghidra::framework::model::DomainObjectEventIdGenerator::next()) {}
public:
    /// memory block added
    static const ProgramEvent MEMORY_BLOCK_ADDED;
    /// memory block removed
    static const ProgramEvent MEMORY_BLOCK_REMOVED;
    /// memory block property changed
    static const ProgramEvent MEMORY_BLOCK_CHANGED;
    /// memory block start address changed
    static const ProgramEvent MEMORY_BLOCK_MOVED;
    /// memory block split into two blocks
    static const ProgramEvent MEMORY_BLOCK_SPLIT;
    /// memory blocks joined into one block
    static const ProgramEvent MEMORY_BLOCKS_JOINED;
    /// memory bytes changed
    static const ProgramEvent MEMORY_BYTES_CHANGED;
    /// image base changed
    static const ProgramEvent IMAGE_BASE_CHANGED;
    /// instructions or data set at an address
    static const ProgramEvent CODE_ADDED;
    /// instructions or data cleared at an address
    static const ProgramEvent CODE_REMOVED;
    /// the instruction or data type at an address was changed
    static const ProgramEvent CODE_REPLACED;
    /// a property map value changed
    static const ProgramEvent CODE_UNIT_PROPERTY_CHANGED;
    /// a property map was removed
    static const ProgramEvent CODE_UNIT_PROPERTY_ALL_REMOVED;
    /// a ranges of values was removed
    static const ProgramEvent CODE_UNIT_PROPERTY_RANGE_REMOVED;
    /// a symbol was added
    static const ProgramEvent SYMBOL_ADDED;
    /// a symbol was removed
    static const ProgramEvent SYMBOL_REMOVED;
    /// a symbol's source was changed
    static const ProgramEvent SYMBOL_SOURCE_CHANGED;
    /// a symbol's pinned status was changed
    static const ProgramEvent SYMBOL_ANCHOR_FLAG_CHANGED;
    /// a symbol primary status changed
    static const ProgramEvent SYMBOL_PRIMARY_STATE_CHANGED;
    /// a symbol was renamed
    static const ProgramEvent SYMBOL_RENAMED;
    /// the set of addresses associated with a symbol changed
    static const ProgramEvent SYMBOL_SCOPE_CHANGED;
    /// a symbol association was added to a reference
    static const ProgramEvent SYMBOL_ASSOCIATION_ADDED;
    /// a symbol association was removed from a reference
    static const ProgramEvent SYMBOL_ASSOCIATION_REMOVED;
    /// some symbol property was changed
    static const ProgramEvent SYMBOL_DATA_CHANGED;
    /// the symbol's address changed (only applies to param and variables)
    static const ProgramEvent SYMBOL_ADDRESS_CHANGED;
    /// an external entry point was added (i.e., Export)
    static const ProgramEvent EXTERNAL_ENTRY_ADDED;
    /// an external entry point was removed (i.e., Export)
    static const ProgramEvent EXTERNAL_ENTRY_REMOVED;
    /// an external program name was added
    static const ProgramEvent EXTERNAL_NAME_ADDED;
    /// an external program name was removed
    static const ProgramEvent EXTERNAL_NAME_REMOVED;
    /// the name of an external program was changed
    static const ProgramEvent EXTERNAL_NAME_CHANGED;
    /// an external reference was added
    static const ProgramEvent EXTERNAL_REFERENCE_ADDED;
    /// an external reference was removed
    static const ProgramEvent EXTERNAL_REFERENCE_REMOVED;
    /// a memory reference was added
    static const ProgramEvent REFERENCE_ADDED;
    /// a memory reference was removed
    static const ProgramEvent REFERENCE_REMOVED;
    /// a memory reference's type was changed
    static const ProgramEvent REFERENCE_TYPE_CHANGED;
    /// a memory reference was made to be primary
    static const ProgramEvent REFERNCE_PRIMARY_SET;
    /// a memory reference was made to be no longer primary
    static const ProgramEvent REFERENCE_PRIMARY_REMOVED;
    /// an equate was created
    static const ProgramEvent EQUATE_ADDED;
    /// an equate was deleted
    static const ProgramEvent EQUATE_REMOVED;
    /// a reference to an equate was created
    static const ProgramEvent EQUATE_REFERENCE_ADDED;
    /// a reference to an equate was deleted
    static const ProgramEvent EQUATE_REFERENCE_REMOVED;
    /// an equate was renamed
    static const ProgramEvent EQUATE_RENAMED;
    /// a new program tree was created
    static const ProgramEvent PROGRAM_TREE_CREATED;
    /// a program tree was deleted
    static const ProgramEvent PROGRAM_TREE_REMOVED;
    /// Original PROGRAM_TREE_RENAMED event category.
    static const ProgramEvent PROGRAM_TREE_RENAMED;
    /// a module or fragment was created in a program tree
    static const ProgramEvent GROUP_ADDED;
    /// a module or fragment was removed from a program tree
    static const ProgramEvent GROUP_REMOVED;
    /// a module or fragment was renamed
    static const ProgramEvent GROUP_RENAMED;
    /// the comment for a module or fragment was changed
    static const ProgramEvent GROUP_COMMENT_CHANGED;
    /// the alias for a module or fragment was changed
    static const ProgramEvent GROUP_ALIAS_CHANGED;
    /// a module or fragment's parent changed
    static const ProgramEvent GROUP_REPARENTED;
    /// the children of a module changed order
    static const ProgramEvent MODULE_REORDERED;
    /// a fragment was moved
    static const ProgramEvent FRAGMENT_MOVED;
    /// the addresses in a fragment were changed
    static const ProgramEvent FRAGMENT_CHANGED;
    /// a comment was changed
    static const ProgramEvent COMMENT_CHANGED;
    /// a new data type category was created
    static const ProgramEvent DATA_TYPE_CATEGORY_ADDED;
    /// a data type category was deleted
    static const ProgramEvent DATA_TYPE_CATEGORY_REMOVED;
    /// a data type category was renamed
    static const ProgramEvent DATA_TYPE_CATEGORY_RENAMED;
    /// a data type category was moved (reparented)
    static const ProgramEvent DATA_TYPE_CATEGORY_MOVED;
    /// a data type was created
    static const ProgramEvent DATA_TYPE_ADDED;
    /// a data type was deleted
    static const ProgramEvent DATA_TYPE_REMOVED;
    /// a data type was renamed
    static const ProgramEvent DATA_TYPE_RENAMED;
    /// a data type was moved
    static const ProgramEvent DATA_TYPE_MOVED;
    /// a data type was changed
    static const ProgramEvent DATA_TYPE_CHANGED;
    /// a data type's settings changed (default or at specific address)
    static const ProgramEvent DATA_TYPE_SETTING_CHANGED;
    /// a data type was replaced
    static const ProgramEvent DATA_TYPE_REPLACED;
    /// a new data type source archive was defined
    static const ProgramEvent SOURCE_ARCHIVE_ADDED;
    /// a data type source archive was changed
    static const ProgramEvent SOURCE_ARCHIVE_CHANGED;
    /// a new bookmark type was defined
    static const ProgramEvent BOOKMARK_TYPE_ADDED;
    /// a bookmark type was deleted
    static const ProgramEvent BOOKMARK_TYPE_REMOVED;
    /// a bookmark was added
    static const ProgramEvent BOOKMARK_ADDED;
    /// a bookmark was removed
    static const ProgramEvent BOOKMARK_REMOVED;
    /// a bookmark was changed
    static const ProgramEvent BOOKMARK_CHANGED;
    /// the program's language was changed
    static const ProgramEvent LANGUAGE_CHANGED;
    /// the value of a register changed over some address range
    static const ProgramEvent REGISTER_VALUES_CHANGED;
    /// a new overlay address space was created
    static const ProgramEvent OVERLAY_SPACE_ADDED;
    /// an overlay address space was deleted
    static const ProgramEvent OVERLAY_SPACE_REMOVED;
    /// an overlay address space was renamed
    static const ProgramEvent OVERLAY_SPACE_RENAMED;
    /// a function tag was created
    static const ProgramEvent FUNCTION_TAG_CREATED;
    /// a function tag was changed
    static const ProgramEvent FUNCTION_TAG_CHANGED;
    /// a function tag was deleted
    static const ProgramEvent FUNCTION_TAG_DELETED;
    /// a function tag was applied to a function
    static const ProgramEvent FUNCTION_TAG_APPLIED;
    /// a function tag was removed from a function
    static const ProgramEvent FUNCTION_TAG_UNAPPLIED;
    /// a function was created
    static const ProgramEvent FUNCTION_ADDED;
    /// a function was removed
    static const ProgramEvent FUNCTION_REMOVED;
    /// a function's body (address set) changed
    static const ProgramEvent FUNCTION_BODY_CHANGED;
    /// one of many function attributes changed. See FunctionSubEvents Enum
    static const ProgramEvent FUNCTION_CHANGED;
    /// a function variable reference was added
    static const ProgramEvent VARIABLE_REFERENCE_ADDED;
    /// a function variable reference was removed
    static const ProgramEvent VARIABLE_REFERENCE_REMOVED;
    /// a fallthrough address was changed for an instruction
    static const ProgramEvent FALLTHROUGH_CHANGED;
    /// the flow override was changed for an instruction
    static const ProgramEvent FLOW_OVERRIDE_CHANGED;
    /// the instruction length override was changed for an instruction
    static const ProgramEvent LENGTH_OVERRIDE_CHANGED;
    /// an address set property map was created
    static const ProgramEvent ADDRESS_PROPERTY_MAP_ADDED;
    /// an address set property map was deleted
    static const ProgramEvent ADDRESS_PROPERTY_MAP_REMOVED;
    /// an address set property map was changed
    static const ProgramEvent ADDRESS_PROPERTY_MAP_CHANGED;
    /// an int property map was created
    static const ProgramEvent INT_PROPERTY_MAP_ADDED;
    /// an int property map was removed
    static const ProgramEvent INT_PROPERTY_MAP_REMOVED;
    /// an int property map was changed
    static const ProgramEvent INT_PROPERTY_MAP_CHANGED;
    /// user data has changed for some code unit
    static const ProgramEvent CODE_UNIT_USER_DATA_CHANGED;
    /// general user data has changed at some address
    static const ProgramEvent USER_DATA_CHANGED;
    /// a relocation entry was added
    static const ProgramEvent RELOCATION_ADDED;
    /// a source file was added
    static const ProgramEvent SOURCE_FILE_ADDED;
    /// a source file was removed
    static const ProgramEvent SOURCE_FILE_REMOVED;
    /// source map information was changed
    static const ProgramEvent SOURCE_MAP_CHANGED;
    /// @return Original compact per-run identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramEvent.java
    std::int32_t getId() const override { return id_; }
    /// @return Original enum identifier used by Enum.toString.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramEvent.java
    std::string_view toString() const override { return name_; }
    /// Retain Java enum identity after caller handles are released. @return Owning copied identity handle.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramEvent.java
    std::shared_ptr<const ghidra::framework::model::EventType> retain() const override { return std::make_shared<ProgramEvent>(*this); }
    /// Compare copied enum handles. @param other Event from this family. @return Original enum identity equality.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramEvent.java
    bool operator==(const ProgramEvent& other) const { return id_ == other.id_; }
    /// @return Every original enum instance in declaration order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramEvent.java
    static std::array<const ProgramEvent*, 104> values() { return {&MEMORY_BLOCK_ADDED, &MEMORY_BLOCK_REMOVED, &MEMORY_BLOCK_CHANGED, &MEMORY_BLOCK_MOVED, &MEMORY_BLOCK_SPLIT, &MEMORY_BLOCKS_JOINED, &MEMORY_BYTES_CHANGED, &IMAGE_BASE_CHANGED, &CODE_ADDED, &CODE_REMOVED, &CODE_REPLACED, &CODE_UNIT_PROPERTY_CHANGED, &CODE_UNIT_PROPERTY_ALL_REMOVED, &CODE_UNIT_PROPERTY_RANGE_REMOVED, &SYMBOL_ADDED, &SYMBOL_REMOVED, &SYMBOL_SOURCE_CHANGED, &SYMBOL_ANCHOR_FLAG_CHANGED, &SYMBOL_PRIMARY_STATE_CHANGED, &SYMBOL_RENAMED, &SYMBOL_SCOPE_CHANGED, &SYMBOL_ASSOCIATION_ADDED, &SYMBOL_ASSOCIATION_REMOVED, &SYMBOL_DATA_CHANGED, &SYMBOL_ADDRESS_CHANGED, &EXTERNAL_ENTRY_ADDED, &EXTERNAL_ENTRY_REMOVED, &EXTERNAL_NAME_ADDED, &EXTERNAL_NAME_REMOVED, &EXTERNAL_NAME_CHANGED, &EXTERNAL_REFERENCE_ADDED, &EXTERNAL_REFERENCE_REMOVED, &REFERENCE_ADDED, &REFERENCE_REMOVED, &REFERENCE_TYPE_CHANGED, &REFERNCE_PRIMARY_SET, &REFERENCE_PRIMARY_REMOVED, &EQUATE_ADDED, &EQUATE_REMOVED, &EQUATE_REFERENCE_ADDED, &EQUATE_REFERENCE_REMOVED, &EQUATE_RENAMED, &PROGRAM_TREE_CREATED, &PROGRAM_TREE_REMOVED, &PROGRAM_TREE_RENAMED, &GROUP_ADDED, &GROUP_REMOVED, &GROUP_RENAMED, &GROUP_COMMENT_CHANGED, &GROUP_ALIAS_CHANGED, &GROUP_REPARENTED, &MODULE_REORDERED, &FRAGMENT_MOVED, &FRAGMENT_CHANGED, &COMMENT_CHANGED, &DATA_TYPE_CATEGORY_ADDED, &DATA_TYPE_CATEGORY_REMOVED, &DATA_TYPE_CATEGORY_RENAMED, &DATA_TYPE_CATEGORY_MOVED, &DATA_TYPE_ADDED, &DATA_TYPE_REMOVED, &DATA_TYPE_RENAMED, &DATA_TYPE_MOVED, &DATA_TYPE_CHANGED, &DATA_TYPE_SETTING_CHANGED, &DATA_TYPE_REPLACED, &SOURCE_ARCHIVE_ADDED, &SOURCE_ARCHIVE_CHANGED, &BOOKMARK_TYPE_ADDED, &BOOKMARK_TYPE_REMOVED, &BOOKMARK_ADDED, &BOOKMARK_REMOVED, &BOOKMARK_CHANGED, &LANGUAGE_CHANGED, &REGISTER_VALUES_CHANGED, &OVERLAY_SPACE_ADDED, &OVERLAY_SPACE_REMOVED, &OVERLAY_SPACE_RENAMED, &FUNCTION_TAG_CREATED, &FUNCTION_TAG_CHANGED, &FUNCTION_TAG_DELETED, &FUNCTION_TAG_APPLIED, &FUNCTION_TAG_UNAPPLIED, &FUNCTION_ADDED, &FUNCTION_REMOVED, &FUNCTION_BODY_CHANGED, &FUNCTION_CHANGED, &VARIABLE_REFERENCE_ADDED, &VARIABLE_REFERENCE_REMOVED, &FALLTHROUGH_CHANGED, &FLOW_OVERRIDE_CHANGED, &LENGTH_OVERRIDE_CHANGED, &ADDRESS_PROPERTY_MAP_ADDED, &ADDRESS_PROPERTY_MAP_REMOVED, &ADDRESS_PROPERTY_MAP_CHANGED, &INT_PROPERTY_MAP_ADDED, &INT_PROPERTY_MAP_REMOVED, &INT_PROPERTY_MAP_CHANGED, &CODE_UNIT_USER_DATA_CHANGED, &USER_DATA_CHANGED, &RELOCATION_ADDED, &SOURCE_FILE_ADDED, &SOURCE_FILE_REMOVED, &SOURCE_MAP_CHANGED}; }
};
inline const ProgramEvent ProgramEvent::MEMORY_BLOCK_ADDED{"MEMORY_BLOCK_ADDED"};
inline const ProgramEvent ProgramEvent::MEMORY_BLOCK_REMOVED{"MEMORY_BLOCK_REMOVED"};
inline const ProgramEvent ProgramEvent::MEMORY_BLOCK_CHANGED{"MEMORY_BLOCK_CHANGED"};
inline const ProgramEvent ProgramEvent::MEMORY_BLOCK_MOVED{"MEMORY_BLOCK_MOVED"};
inline const ProgramEvent ProgramEvent::MEMORY_BLOCK_SPLIT{"MEMORY_BLOCK_SPLIT"};
inline const ProgramEvent ProgramEvent::MEMORY_BLOCKS_JOINED{"MEMORY_BLOCKS_JOINED"};
inline const ProgramEvent ProgramEvent::MEMORY_BYTES_CHANGED{"MEMORY_BYTES_CHANGED"};
inline const ProgramEvent ProgramEvent::IMAGE_BASE_CHANGED{"IMAGE_BASE_CHANGED"};
inline const ProgramEvent ProgramEvent::CODE_ADDED{"CODE_ADDED"};
inline const ProgramEvent ProgramEvent::CODE_REMOVED{"CODE_REMOVED"};
inline const ProgramEvent ProgramEvent::CODE_REPLACED{"CODE_REPLACED"};
inline const ProgramEvent ProgramEvent::CODE_UNIT_PROPERTY_CHANGED{"CODE_UNIT_PROPERTY_CHANGED"};
inline const ProgramEvent ProgramEvent::CODE_UNIT_PROPERTY_ALL_REMOVED{"CODE_UNIT_PROPERTY_ALL_REMOVED"};
inline const ProgramEvent ProgramEvent::CODE_UNIT_PROPERTY_RANGE_REMOVED{"CODE_UNIT_PROPERTY_RANGE_REMOVED"};
inline const ProgramEvent ProgramEvent::SYMBOL_ADDED{"SYMBOL_ADDED"};
inline const ProgramEvent ProgramEvent::SYMBOL_REMOVED{"SYMBOL_REMOVED"};
inline const ProgramEvent ProgramEvent::SYMBOL_SOURCE_CHANGED{"SYMBOL_SOURCE_CHANGED"};
inline const ProgramEvent ProgramEvent::SYMBOL_ANCHOR_FLAG_CHANGED{"SYMBOL_ANCHOR_FLAG_CHANGED"};
inline const ProgramEvent ProgramEvent::SYMBOL_PRIMARY_STATE_CHANGED{"SYMBOL_PRIMARY_STATE_CHANGED"};
inline const ProgramEvent ProgramEvent::SYMBOL_RENAMED{"SYMBOL_RENAMED"};
inline const ProgramEvent ProgramEvent::SYMBOL_SCOPE_CHANGED{"SYMBOL_SCOPE_CHANGED"};
inline const ProgramEvent ProgramEvent::SYMBOL_ASSOCIATION_ADDED{"SYMBOL_ASSOCIATION_ADDED"};
inline const ProgramEvent ProgramEvent::SYMBOL_ASSOCIATION_REMOVED{"SYMBOL_ASSOCIATION_REMOVED"};
inline const ProgramEvent ProgramEvent::SYMBOL_DATA_CHANGED{"SYMBOL_DATA_CHANGED"};
inline const ProgramEvent ProgramEvent::SYMBOL_ADDRESS_CHANGED{"SYMBOL_ADDRESS_CHANGED"};
inline const ProgramEvent ProgramEvent::EXTERNAL_ENTRY_ADDED{"EXTERNAL_ENTRY_ADDED"};
inline const ProgramEvent ProgramEvent::EXTERNAL_ENTRY_REMOVED{"EXTERNAL_ENTRY_REMOVED"};
inline const ProgramEvent ProgramEvent::EXTERNAL_NAME_ADDED{"EXTERNAL_NAME_ADDED"};
inline const ProgramEvent ProgramEvent::EXTERNAL_NAME_REMOVED{"EXTERNAL_NAME_REMOVED"};
inline const ProgramEvent ProgramEvent::EXTERNAL_NAME_CHANGED{"EXTERNAL_NAME_CHANGED"};
inline const ProgramEvent ProgramEvent::EXTERNAL_REFERENCE_ADDED{"EXTERNAL_REFERENCE_ADDED"};
inline const ProgramEvent ProgramEvent::EXTERNAL_REFERENCE_REMOVED{"EXTERNAL_REFERENCE_REMOVED"};
inline const ProgramEvent ProgramEvent::REFERENCE_ADDED{"REFERENCE_ADDED"};
inline const ProgramEvent ProgramEvent::REFERENCE_REMOVED{"REFERENCE_REMOVED"};
inline const ProgramEvent ProgramEvent::REFERENCE_TYPE_CHANGED{"REFERENCE_TYPE_CHANGED"};
inline const ProgramEvent ProgramEvent::REFERNCE_PRIMARY_SET{"REFERNCE_PRIMARY_SET"};
inline const ProgramEvent ProgramEvent::REFERENCE_PRIMARY_REMOVED{"REFERENCE_PRIMARY_REMOVED"};
inline const ProgramEvent ProgramEvent::EQUATE_ADDED{"EQUATE_ADDED"};
inline const ProgramEvent ProgramEvent::EQUATE_REMOVED{"EQUATE_REMOVED"};
inline const ProgramEvent ProgramEvent::EQUATE_REFERENCE_ADDED{"EQUATE_REFERENCE_ADDED"};
inline const ProgramEvent ProgramEvent::EQUATE_REFERENCE_REMOVED{"EQUATE_REFERENCE_REMOVED"};
inline const ProgramEvent ProgramEvent::EQUATE_RENAMED{"EQUATE_RENAMED"};
inline const ProgramEvent ProgramEvent::PROGRAM_TREE_CREATED{"PROGRAM_TREE_CREATED"};
inline const ProgramEvent ProgramEvent::PROGRAM_TREE_REMOVED{"PROGRAM_TREE_REMOVED"};
inline const ProgramEvent ProgramEvent::PROGRAM_TREE_RENAMED{"PROGRAM_TREE_RENAMED"};
inline const ProgramEvent ProgramEvent::GROUP_ADDED{"GROUP_ADDED"};
inline const ProgramEvent ProgramEvent::GROUP_REMOVED{"GROUP_REMOVED"};
inline const ProgramEvent ProgramEvent::GROUP_RENAMED{"GROUP_RENAMED"};
inline const ProgramEvent ProgramEvent::GROUP_COMMENT_CHANGED{"GROUP_COMMENT_CHANGED"};
inline const ProgramEvent ProgramEvent::GROUP_ALIAS_CHANGED{"GROUP_ALIAS_CHANGED"};
inline const ProgramEvent ProgramEvent::GROUP_REPARENTED{"GROUP_REPARENTED"};
inline const ProgramEvent ProgramEvent::MODULE_REORDERED{"MODULE_REORDERED"};
inline const ProgramEvent ProgramEvent::FRAGMENT_MOVED{"FRAGMENT_MOVED"};
inline const ProgramEvent ProgramEvent::FRAGMENT_CHANGED{"FRAGMENT_CHANGED"};
inline const ProgramEvent ProgramEvent::COMMENT_CHANGED{"COMMENT_CHANGED"};
inline const ProgramEvent ProgramEvent::DATA_TYPE_CATEGORY_ADDED{"DATA_TYPE_CATEGORY_ADDED"};
inline const ProgramEvent ProgramEvent::DATA_TYPE_CATEGORY_REMOVED{"DATA_TYPE_CATEGORY_REMOVED"};
inline const ProgramEvent ProgramEvent::DATA_TYPE_CATEGORY_RENAMED{"DATA_TYPE_CATEGORY_RENAMED"};
inline const ProgramEvent ProgramEvent::DATA_TYPE_CATEGORY_MOVED{"DATA_TYPE_CATEGORY_MOVED"};
inline const ProgramEvent ProgramEvent::DATA_TYPE_ADDED{"DATA_TYPE_ADDED"};
inline const ProgramEvent ProgramEvent::DATA_TYPE_REMOVED{"DATA_TYPE_REMOVED"};
inline const ProgramEvent ProgramEvent::DATA_TYPE_RENAMED{"DATA_TYPE_RENAMED"};
inline const ProgramEvent ProgramEvent::DATA_TYPE_MOVED{"DATA_TYPE_MOVED"};
inline const ProgramEvent ProgramEvent::DATA_TYPE_CHANGED{"DATA_TYPE_CHANGED"};
inline const ProgramEvent ProgramEvent::DATA_TYPE_SETTING_CHANGED{"DATA_TYPE_SETTING_CHANGED"};
inline const ProgramEvent ProgramEvent::DATA_TYPE_REPLACED{"DATA_TYPE_REPLACED"};
inline const ProgramEvent ProgramEvent::SOURCE_ARCHIVE_ADDED{"SOURCE_ARCHIVE_ADDED"};
inline const ProgramEvent ProgramEvent::SOURCE_ARCHIVE_CHANGED{"SOURCE_ARCHIVE_CHANGED"};
inline const ProgramEvent ProgramEvent::BOOKMARK_TYPE_ADDED{"BOOKMARK_TYPE_ADDED"};
inline const ProgramEvent ProgramEvent::BOOKMARK_TYPE_REMOVED{"BOOKMARK_TYPE_REMOVED"};
inline const ProgramEvent ProgramEvent::BOOKMARK_ADDED{"BOOKMARK_ADDED"};
inline const ProgramEvent ProgramEvent::BOOKMARK_REMOVED{"BOOKMARK_REMOVED"};
inline const ProgramEvent ProgramEvent::BOOKMARK_CHANGED{"BOOKMARK_CHANGED"};
inline const ProgramEvent ProgramEvent::LANGUAGE_CHANGED{"LANGUAGE_CHANGED"};
inline const ProgramEvent ProgramEvent::REGISTER_VALUES_CHANGED{"REGISTER_VALUES_CHANGED"};
inline const ProgramEvent ProgramEvent::OVERLAY_SPACE_ADDED{"OVERLAY_SPACE_ADDED"};
inline const ProgramEvent ProgramEvent::OVERLAY_SPACE_REMOVED{"OVERLAY_SPACE_REMOVED"};
inline const ProgramEvent ProgramEvent::OVERLAY_SPACE_RENAMED{"OVERLAY_SPACE_RENAMED"};
inline const ProgramEvent ProgramEvent::FUNCTION_TAG_CREATED{"FUNCTION_TAG_CREATED"};
inline const ProgramEvent ProgramEvent::FUNCTION_TAG_CHANGED{"FUNCTION_TAG_CHANGED"};
inline const ProgramEvent ProgramEvent::FUNCTION_TAG_DELETED{"FUNCTION_TAG_DELETED"};
inline const ProgramEvent ProgramEvent::FUNCTION_TAG_APPLIED{"FUNCTION_TAG_APPLIED"};
inline const ProgramEvent ProgramEvent::FUNCTION_TAG_UNAPPLIED{"FUNCTION_TAG_UNAPPLIED"};
inline const ProgramEvent ProgramEvent::FUNCTION_ADDED{"FUNCTION_ADDED"};
inline const ProgramEvent ProgramEvent::FUNCTION_REMOVED{"FUNCTION_REMOVED"};
inline const ProgramEvent ProgramEvent::FUNCTION_BODY_CHANGED{"FUNCTION_BODY_CHANGED"};
inline const ProgramEvent ProgramEvent::FUNCTION_CHANGED{"FUNCTION_CHANGED"};
inline const ProgramEvent ProgramEvent::VARIABLE_REFERENCE_ADDED{"VARIABLE_REFERENCE_ADDED"};
inline const ProgramEvent ProgramEvent::VARIABLE_REFERENCE_REMOVED{"VARIABLE_REFERENCE_REMOVED"};
inline const ProgramEvent ProgramEvent::FALLTHROUGH_CHANGED{"FALLTHROUGH_CHANGED"};
inline const ProgramEvent ProgramEvent::FLOW_OVERRIDE_CHANGED{"FLOW_OVERRIDE_CHANGED"};
inline const ProgramEvent ProgramEvent::LENGTH_OVERRIDE_CHANGED{"LENGTH_OVERRIDE_CHANGED"};
inline const ProgramEvent ProgramEvent::ADDRESS_PROPERTY_MAP_ADDED{"ADDRESS_PROPERTY_MAP_ADDED"};
inline const ProgramEvent ProgramEvent::ADDRESS_PROPERTY_MAP_REMOVED{"ADDRESS_PROPERTY_MAP_REMOVED"};
inline const ProgramEvent ProgramEvent::ADDRESS_PROPERTY_MAP_CHANGED{"ADDRESS_PROPERTY_MAP_CHANGED"};
inline const ProgramEvent ProgramEvent::INT_PROPERTY_MAP_ADDED{"INT_PROPERTY_MAP_ADDED"};
inline const ProgramEvent ProgramEvent::INT_PROPERTY_MAP_REMOVED{"INT_PROPERTY_MAP_REMOVED"};
inline const ProgramEvent ProgramEvent::INT_PROPERTY_MAP_CHANGED{"INT_PROPERTY_MAP_CHANGED"};
inline const ProgramEvent ProgramEvent::CODE_UNIT_USER_DATA_CHANGED{"CODE_UNIT_USER_DATA_CHANGED"};
inline const ProgramEvent ProgramEvent::USER_DATA_CHANGED{"USER_DATA_CHANGED"};
inline const ProgramEvent ProgramEvent::RELOCATION_ADDED{"RELOCATION_ADDED"};
inline const ProgramEvent ProgramEvent::SOURCE_FILE_ADDED{"SOURCE_FILE_ADDED"};
inline const ProgramEvent ProgramEvent::SOURCE_FILE_REMOVED{"SOURCE_FILE_REMOVED"};
inline const ProgramEvent ProgramEvent::SOURCE_MAP_CHANGED{"SOURCE_MAP_CHANGED"};
}
