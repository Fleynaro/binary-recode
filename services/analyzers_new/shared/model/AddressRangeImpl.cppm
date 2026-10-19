/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: translate AddressRangeImpl's inclusive interval operations,
// constructor normalization, endpoint reference reuse and class-sensitive equality.
export module analyzers_new.model:AddressRangeImpl;
import std;
export import :AddressRange;

export namespace ghidra::program::model::address {
/// Immutable inclusive interval, retaining original endpoint reference identities.
class AddressRangeImpl : public AddressRange {
    /// Existing lower endpoint; retained rather than numerically reconstructed.
    const AddressPtr minAddress_;
    /// Existing upper endpoint; retained rather than numerically reconstructed.
    const AddressPtr maxAddress_;
public:
    /// Copy a source interval's endpoint references. @param range Existing immutable range.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    explicit AddressRangeImpl(const AddressRange& range) : minAddress_(range.getMinAddress()), maxAddress_(range.getMaxAddress()) {}
    /// Normalize endpoint order and reject incompatible namespaces. @param start First nonnull endpoint. @param end Second nonnull endpoint.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    AddressRangeImpl(AddressPtr start, AddressPtr end) : minAddress_(start && end && start->compareTo(end) < 0 ? start : end), maxAddress_(start && end && start->compareTo(end) < 0 ? end : start) { checkValidRange(minAddress_, maxAddress_); }
    /// Construct from source byte count. @param start Inclusive first address. @param length Java long byte length; source subtracts one without positivity validation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    AddressRangeImpl(AddressPtr start, std::int64_t length) : minAddress_(std::move(start)), maxAddress_(minAddress_->addNoWrap(std::bit_cast<std::int64_t>(std::uint64_t(length) - 1))) {}
    /// Test inclusive containment. @param addr Candidate address. @return True from lower through upper endpoint.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    bool contains(const AddressPtr& addr) const override { return minAddress_->compareTo(addr) <= 0 && maxAddress_->compareTo(addr) >= 0; }
    /// Read namespace. @return Lower endpoint's non-owning space reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    AddressSpace& getAddressSpace() const override { return minAddress_->getAddressSpace(); }
    /// Read retained lower endpoint. @return Existing immutable address object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    AddressPtr getMinAddress() const override { return minAddress_; }
    /// Read retained upper endpoint. @return Existing immutable address object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    AddressPtr getMaxAddress() const override { return maxAddress_; }
    /// Calculate Java long length. @return Wrapping end-start+1 bits; full 64-bit interval yields zero as in Java.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    std::int64_t getLength() const override { return std::bit_cast<std::int64_t>(std::uint64_t(maxAddress_->subtract(minAddress_)) + 1); }
    /// Compare exact-class interval values. @param range Candidate immutable interval. @return True for equal endpoint values.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    bool equals(const AddressRange& range) const override { return this == &range || (typeid(*this) == typeid(range) && minAddress_->equals(range.getMinAddress()) && maxAddress_->equals(range.getMaxAddress())); }
    /// Preserve source hash. @return Lower endpoint hash only.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    std::int32_t hashCode() const override { return minAddress_->hashCode(); }
    /// Compare candidate address to this interval. @param addr Candidate nonnull address. @return -1 beyond upper bound, +1 below lower bound, zero inside.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    int compareTo(const AddressPtr& addr) const override { if (maxAddress_->compareTo(addr) < 0) return -1; if (minAddress_->compareTo(addr) > 0) return 1; return 0; }
    /// Format source interval. @return Bracketed lower and upper text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    std::string toString() const override { return '[' + minAddress_->toString() + ", " + maxAddress_->toString() + ']'; }
    /// Test interval overlap. @param range Candidate interval. @return Source overlap predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    bool intersects(const AddressRange& range) const override { return intersects(range.getMinAddress(), range.getMaxAddress()); }
    /// Test endpoint overlap without normalization. @param start Candidate start. @param end Candidate end. @return Source order overlap.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    bool intersects(const AddressPtr& start, const AddressPtr& end) const override { return end->compareTo(minAddress_) >= 0 && start->compareTo(maxAddress_) <= 0; }
    /// Construct common range. @param range Other inclusive interval. @return New common interval or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    AddressRangePtr intersect(const AddressRange& range) const override { return intersectRange(range.getMinAddress(), range.getMaxAddress()); }
    /// Normalize candidate order and construct intersection. @param start First endpoint. @param end Other endpoint. @return New interval retaining selected endpoint objects or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    AddressRangePtr intersectRange(AddressPtr start, AddressPtr end) const override {
        if (start->compareTo(end) > 0) std::swap(start, end);
        auto min = minAddress_->compareTo(start) >= 0 ? minAddress_ : start;
        auto max = maxAddress_->compareTo(end) <= 0 ? maxAddress_ : end;
        return min->compareTo(max) <= 0 ? std::make_shared<AddressRangeImpl>(min, max) : nullptr;
    }
    /// Compare interval order. @param range Other range. @return Lower endpoint comparison, then upper endpoint comparison on a tie.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRangeImpl.java
    int compareTo(const AddressRange& range) const override { int result = minAddress_->compareTo(range.getMinAddress()); return result == 0 ? maxAddress_->compareTo(range.getMaxAddress()) : result; }
};
}
