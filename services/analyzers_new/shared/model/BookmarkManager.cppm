/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve analysis/error bookmarks and source removal boundaries.
// These are original abstract model contracts; concrete storage and behavioral
// dependencies remain explicit and cannot produce successful placeholder results.
export module analyzers_new.model:BookmarkManager;
import std;
export import :ModelTypes;
export import :JavaIterator;
export import analyzers_new.task;

export namespace ghidra::program::model::listing {

/// Preserve analysis/error bookmarks and source removal boundaries.
class BookmarkManager {
public:
    /// Destroy a concrete BookmarkManager through its source interface.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/BookmarkManager.java
    virtual ~BookmarkManager() = default;
    /// Read exact bookmark key. @param addr Address. @param type Source bookmark type. @param category Source category. @return Existing bookmark or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/BookmarkManager.java
    virtual BookmarkPtr getBookmark(const address::AddressPtr& addr, std::string_view type, std::string_view category) const = 0;
    /// Create/update source bookmark with notifications. @param addr Location. @param type Type. @param category Category. @param comment Diagnostic. @return Stored bookmark.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/BookmarkManager.java
    virtual BookmarkPtr setBookmark(const address::AddressPtr& addr, std::string_view type, std::string category, std::string comment) = 0;
    /// Remove source bookmarks with cancellation checks. @param set Address restriction. @param type Source bookmark type. @param monitor Cancellation/progress monitor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/BookmarkManager.java
    virtual void removeBookmarks(const address::AddressSetView& set, std::string_view type, ghidra::util::task::TaskMonitor& monitor) = 0;
    /// Remove bookmarks matching both source kind and category within a range.
    /// @param set Address restriction. @param type Exact bookmark type. @param category Exact category.
    /// @param monitor Cancellation/progress monitor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/BookmarkManager.java (removeBookmarks(AddressSetView,String,String,TaskMonitor))
    virtual void removeBookmarks(const address::AddressSetView& set, std::string_view type,
        std::string_view category, ghidra::util::task::TaskMonitor& monitor) = 0;
    /// Iterate all retained bookmark types, preserving their exact address/type/category/comment records.
    /// @return Snapshot cursor over manager-owned bookmark identities; no synthetic empty category is substituted.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/BookmarkManager.java (getBookmarksIterator)
    virtual ghidra::util::datastruct::JavaIterator<BookmarkPtr> getBookmarksIterator() const = 0;
};
}
