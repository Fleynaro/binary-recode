/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain the original address-bearing extension of Match, with
// address value equality in addition to the source superclass's class/start checks.
export module analyzers_new.byte_patterns:AddressMatch;
import std;
export import :Match;
import analyzers_new.model;

export namespace ghidra::util::bytesearch {
/// Original program-memory match descriptor.
/// @tparam T Byte-pattern family retained by the superclass.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AddressMatch.java
template<class T> class AddressMatch : public Match<T> {
    /// Program location of the pattern's official mark.
    ghidra::program::model::address::AddressPtr address;
public:
    /// Bind raw buffer match coordinates to their program address.
    /// @param pattern Original matched pattern.
    /// @param offset Buffer-relative effective mark offset.
    /// @param length Full pattern byte size.
    /// @param address Program location of the mark.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AddressMatch.java
    AddressMatch(std::shared_ptr<T> pattern, std::int64_t offset, std::int32_t length,
        ghidra::program::model::address::AddressPtr address)
        : Match<T>(std::move(pattern), offset, length), address(std::move(address)) {}
    /// Read the program match address. @return Original shared address object.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AddressMatch.java
    ghidra::program::model::address::AddressPtr getAddress() const { return address; }
    /// Render source address-match text. @return Pattern text followed by formatted address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AddressMatch.java
    std::string toString() const override { return this->getPattern()->toString() + " @ " + address->toString(); }
    /// Add address hash with Java-int wrapping. @return Original subclass hash.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AddressMatch.java
    std::int32_t hashCode() const override { return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(Match<T>::hashCode()) + static_cast<std::uint32_t>(address->hashCode())); }
    /// Require source superclass equality and equal program addresses.
    /// @param obj Nullable other match object, verified by superclass concrete-class check.
    /// @return Original subclass equality result.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AddressMatch.java
    bool equals(Match<T> const* obj) const override {
        if (!Match<T>::equals(obj)) return false;
        auto other = static_cast<AddressMatch const*>(obj);
        return address->equals(other->address);
    }
};
}
