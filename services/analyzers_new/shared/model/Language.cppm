/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve language identity, processor spaces, alignment and processor properties.
// Abstract source contracts remain explicit until concrete native state semantics
// are transferred; unavailable behavior cannot return successful empty substitutes.
export module analyzers_new.model:Language;
import std;
export import :ModelTypes;
export import :LanguageID;
export import :Processor;

export namespace ghidra::program::model::lang {

/// Preserve language identity, processor spaces, alignment and processor properties.
class Language {
public:
    /// Destroy a concrete Language through its source boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual ~Language() = default;
    /// Read original language value ID. @return Source immutable identifier.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual LanguageID getLanguageID() const = 0;
    /// Read processor registry identity. @return Language-owned/source registry processor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual const Processor& getProcessor() const = 0;
    /// Read default instruction space. @return Stable source space reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual address::AddressSpace& getDefaultSpace() const = 0;
    /// Read default data space. @return Stable source space; identity may differ for Harvard languages.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual address::AddressSpace& getDefaultDataSpace() const = 0;
    /// Read language source namespace factory. @return Stable factory reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual address::AddressFactory& getAddressFactory() const = 0;
    /// Read processor data order. @return Source endian flag.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual bool isBigEndian() const = 0;
    /// Read instruction alignment. @return Source byte alignment.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual int getInstructionAlignment() const = 0;
    /// Read processor-supplied default label metadata. @return Source-order language-owned list.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual const std::vector<AddressLabelInfoPtr>& getDefaultSymbols() const = 0;
    /// Read processor Boolean property. @param key Source property key. @param defaultBoolean Fallback when absent/unparseable. @return Source property policy.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual bool getPropertyAsBoolean(std::string_view key, bool defaultBoolean) const = 0;
    /// Read processor integer property. @param key Source property key. @param defaultInt Fallback. @return Source policy value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual int getPropertyAsInt(std::string_view key, int defaultInt) const = 0;
    /// Read raw processor property. @param key Source key. @return Original text or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual std::optional<std::string> getProperty(std::string_view key) const = 0;
    /// Read selected language default compiler model. @return Stable compiler specification.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual CompilerSpec& getDefaultCompilerSpec() const = 0;
    /// Look up language register. @param name Source name. @return Register identity or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual RegisterPtr getRegister(std::string_view name) const = 0;
    /// Look up processor register storage. @param addr Register-space address. @param size Byte length. @return Source matching register or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual RegisterPtr getRegister(const address::AddressPtr& addr, int size) const = 0;
    /// Read processor register list. @return Source register order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual std::vector<RegisterPtr> getRegisters() const = 0;
    /// Read program-counter register. @return Source register or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual RegisterPtr getProgramCounter() const = 0;
    /// Read base context register. @return Source masked-context register or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Language.java
    virtual RegisterPtr getContextBaseRegister() const = 0;
};
}

