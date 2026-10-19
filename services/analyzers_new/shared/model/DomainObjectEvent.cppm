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
export module analyzers_new.model:DomainObjectEvent;
import std;
export import :EventType;
import :DomainObjectEventIdGenerator;

export namespace ghidra::framework::model {
/// Immutable Java enum handles for DomainObjectEvent; fixed objects have process lifetime.
class DomainObjectEvent final : public ghidra::framework::model::EventType {
    /// Original enum identifier, retained as portable event metadata.
    std::string_view name_;
    /// Unique compact identity shared with every other registered event family.
    std::int32_t id_;
    /// Register the source enum instance. @param name Original enum identifier.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectEvent.java
    explicit DomainObjectEvent(std::string_view name) : name_(name), id_(ghidra::framework::model::DomainObjectEventIdGenerator::next()) {}
public:
    /// the DomainObject was saved
    static const DomainObjectEvent SAVED;
    /// the associated DomainFile changed (file moved, renamed, etc.)
    static const DomainObjectEvent FILE_CHANGED;
    /// the DomainObject was renamed
    static const DomainObjectEvent RENAMED;
    /// the DomainObject was changed, all data should be assumed stale
    static const DomainObjectEvent RESTORED;
    /// a generic property of this DomainObject changed
    static const DomainObjectEvent PROPERTY_CHANGED;
    /// the DomainObject was closed
    static const DomainObjectEvent CLOSED;
    /// a fatal error occurred
    static const DomainObjectEvent ERROR;
    /// @return Original compact per-run identity.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectEvent.java
    std::int32_t getId() const override { return id_; }
    /// @return Original enum identifier used by Enum.toString.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectEvent.java
    std::string_view toString() const override { return name_; }
    /// Retain Java enum identity after caller handles are released. @return Owning copied identity handle.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectEvent.java
    std::shared_ptr<const ghidra::framework::model::EventType> retain() const override { return std::make_shared<DomainObjectEvent>(*this); }
    /// Compare copied enum handles. @param other Event from this family. @return Original enum identity equality.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectEvent.java
    bool operator==(const DomainObjectEvent& other) const { return id_ == other.id_; }
    /// @return Every original enum instance in declaration order.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectEvent.java
    static std::array<const DomainObjectEvent*, 7> values() { return {&SAVED, &FILE_CHANGED, &RENAMED, &RESTORED, &PROPERTY_CHANGED, &CLOSED, &ERROR}; }
};
inline const DomainObjectEvent DomainObjectEvent::SAVED{"SAVED"};
inline const DomainObjectEvent DomainObjectEvent::FILE_CHANGED{"FILE_CHANGED"};
inline const DomainObjectEvent DomainObjectEvent::RENAMED{"RENAMED"};
inline const DomainObjectEvent DomainObjectEvent::RESTORED{"RESTORED"};
inline const DomainObjectEvent DomainObjectEvent::PROPERTY_CHANGED{"PROPERTY_CHANGED"};
inline const DomainObjectEvent DomainObjectEvent::CLOSED{"CLOSED"};
inline const DomainObjectEvent DomainObjectEvent::ERROR{"ERROR"};
}
