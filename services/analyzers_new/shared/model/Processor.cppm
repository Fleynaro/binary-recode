/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve the original processor-name registry, lazy creation,
// synchronized identity reuse and case-sensitive equality. Case-insensitive ordering
// retains ASCII language-name behavior; Java Unicode case tables remain explicit pending work.
export module analyzers_new.model:Processor;
import std;
import :JavaStringSupport;

export namespace ghidra::program::model::lang {
/// Immutable named processor identity retained by a process-wide synchronized source registry.
class Processor {
    /// Source's lazily initialized processor registry; iteration is not an exposed API.
    static inline std::optional<std::map<std::string, std::shared_ptr<Processor>>> instances_;
    /// Source synchronized methods may invoke one another, requiring recursive ownership.
    static inline std::recursive_mutex mutex_;
    /// Original registration callback; no hook means only the registry is updated.
    static inline std::function<void(std::string_view)> registerHook_;
    /// Original immutable processor text, represented as UTF-8.
    const std::string name_;
    /// Initialize the source registry exactly once under the synchronized method lock.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Processor.java
    static void initialize() { std::lock_guard lock(mutex_); if (!instances_) instances_.emplace(); }
    /// Construct only through source registration. @param name Exact case-sensitive registry key.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Processor.java
    explicit Processor(std::string name) : name_(std::move(name)) {}
    /// Register a new source identity (Java register is a C++ keyword). @param name Processor key. @return Registry-retained object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Processor.java
    static Processor& registerProcessor(std::string name) {
        std::lock_guard lock(mutex_);
        initialize();
        if (registerHook_) registerHook_(name);
        auto p = std::shared_ptr<Processor>(new Processor(name));
        (*instances_)[std::move(name)] = p;
        return *p;
    }
public:
    /// Find an existing exact name or create its original singleton. @param name Processor registry key. @return Stable identity retained by the registry.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Processor.java
    static const Processor& findOrPossiblyCreateProcessor(std::string name) {
        std::lock_guard lock(mutex_);
        initialize();
        if (!instances_->contains(name)) registerProcessor(name);
        return *instances_->at(name);
    }
    /// Find an initialized processor without creating one. @param name Exact processor name. @return Registry identity; missing processors throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Processor.java
    static const Processor& toProcessor(std::string_view name) {
        std::lock_guard lock(mutex_);
        initialize();
        auto it = instances_->find(std::string(name));
        if (it == instances_->end()) throw std::out_of_range("Processor not found: " + std::string(name));
        return *it->second;
    }
    /// Read exact source name. @return Original processor text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Processor.java
    const std::string& toString() const { return name_; }
    /// Compute source object hash. @return 31 plus original UTF-16 String hash, wrapping at 32 bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Processor.java
    std::int32_t hashCode() const { return std::bit_cast<std::int32_t>(31U + std::uint32_t(internal::javaStringHash(name_))); }
    /// Compare source processor values. @param processor Other registry value. @return True for exact case-sensitive names and classes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Processor.java
    bool equals(const Processor& processor) const { return typeid(*this) == typeid(processor) && name_ == processor.name_; }
    /// Preserve source ASCII case-insensitive lexical ordering. @param processor Nullable other value. @return -1 for null, otherwise original ASCII character/length difference; non-ASCII fails explicitly.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Processor.java
    int compareTo(const Processor* processor) const {
        if (!processor) return -1;
        const auto& other = processor->name_;
        for (std::size_t i = 0; i < std::min(name_.size(), other.size()); ++i) {
            unsigned char a = name_[i], b = other[i];
            if (a >= 128 || b >= 128) throw std::logic_error("Processor Java Unicode case mapping is pending");
            auto lowerA = a >= 'A' && a <= 'Z' ? int(a + 32) : int(a);
            auto lowerB = b >= 'A' && b <= 'Z' ? int(b + 32) : int(b);
            if (lowerA != lowerB) return lowerA - lowerB;
        }
        return int(name_.size()) - int(other.size());
    }
};
}
