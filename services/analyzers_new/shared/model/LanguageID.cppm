/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve LanguageID's immutable value, null/default behavior,
// UTF-16 Java hash and exact lexical comparison independently of pointer identity.
export module analyzers_new.model:LanguageID;
import std;
export import :JavaStringSupport;

export namespace ghidra::program::model::lang {
/// Immutable source identifier; native copies preserve value semantics of this Java value object.
class LanguageID {
    /// Original identifier text represented as native UTF-8.
    std::string id_;
public:
    /// Construct a source identifier with original validation/default rules. @param id Source identifier.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/LanguageID.java
    explicit LanguageID(std::string id) : id_(std::move(id)) { if (id_.empty()) throw std::invalid_argument("empty id not allowed"); }
    /// Reject Java null language ID. @param id Explicit source null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/LanguageID.java
    explicit LanguageID(std::nullptr_t id) { (void)id; throw std::invalid_argument("id == null not allowed"); }
    /// Read original identity text. @return String owned by this value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/LanguageID.java
    const std::string& getIdAsString() const { return id_; }
    /// Compute original Java object hash. @return 31 plus Java String hash, wrapping at 32 bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/LanguageID.java
    std::int32_t hashCode() const { return std::bit_cast<std::int32_t>(31U + std::uint32_t(internal::javaStringHash(id_))); }
    /// Compare source identifier values. @param other Same identifier type. @return True for equal exact text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/LanguageID.java
    bool equals(const LanguageID& other) const { return id_ == other.id_; }
    /// Format exact original identity. @return Identifier text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/LanguageID.java
    std::string toString() const { return id_; }
    /// Compare Java String lexical order. @param other Same identifier type. @return Exact UTF-16 first-unit or length difference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/LanguageID.java
    int compareTo(const LanguageID& other) const { return internal::javaStringCompare(id_, other.id_); }
};
}

