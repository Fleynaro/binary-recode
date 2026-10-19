/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: Transfer the original CPU pool-size default and its two Java
// system properties through explicit native run configuration, keeping malformed
// property fallback and overflow behavior visible instead of inventing env vars.
export module analyzers_new.concurrent:SystemUtilities;
import std;
import recode.observability.telemetry;
export namespace ghidra::util {
/// Selected source system utilities used by native pool creation and analysis setup.
class SystemUtilities final {
    /// Explicit Java system-property values supplied by native run configuration.
    inline static std::unordered_map<std::string,std::string> properties;
    /// Protects native registry publication and reads.
    inline static std::mutex propertyMutex;
    /// Read a nullable source property.
    /// @param key Exact original property name. @return Null when unconfigured.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/SystemUtilities.java (System.getProperty)
    static std::optional<std::string> getProperty(const std::string& key){std::lock_guard guard(propertyMutex);auto i=properties.find(key);return i==properties.end()?std::nullopt:std::optional(i->second);}
    /// Parse Java's ASCII signed decimal int without trimming its input.
    /// @param text Original numeric text. @return Signed int, or throws for malformed/overflow.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/SystemUtilities.java (Integer.parseInt)
    static std::int32_t parseInt(std::string_view text){
        if(text.empty())throw std::invalid_argument("For input string");
        bool negative=text.front()=='-';std::size_t i=(negative||text.front()=='+')?1U:0U;
        if(i==text.size())throw std::invalid_argument("For input string");
        std::uint64_t n=0,limit=negative?2147483648ULL:2147483647ULL;
        for(;i<text.size();++i){if(text[i]<'0'||text[i]>'9')throw std::invalid_argument("For input string");n=n*10+static_cast<unsigned>(text[i]-'0');if(n>limit)throw std::invalid_argument("For input string");}
        return std::bit_cast<std::int32_t>(negative?0U-static_cast<std::uint32_t>(n):static_cast<std::uint32_t>(n));
    }
    /// Read the source override and retain malformed-value debug fallback.
    /// @return Parsed override, including nonpositive values, or null.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/SystemUtilities.java
    static std::optional<std::int32_t> getCPUOverride(){auto s=getProperty("cpu.core.override");if(!s||std::ranges::all_of(*s,[](unsigned char c){return c<=32;}))return std::nullopt;try{return parseInt(*s);}catch(const std::exception&){recode::observability::telemetry::log(recode::observability::telemetry::Severity::debug,"analyzer","Unable to parse cpu.core.override value: "+*s);}return std::nullopt;}
    /// Read the source limit and retain malformed-value debug fallback.
    /// @return Parsed limiting value or null.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/SystemUtilities.java
    static std::optional<std::int32_t> getCPUCoreLimit(){auto s=getProperty("cpu.core.limit");if(!s||std::ranges::all_of(*s,[](unsigned char c){return c<=32;}))return std::nullopt;try{return parseInt(*s);}catch(const std::exception&){recode::observability::telemetry::log(recode::observability::telemetry::Severity::debug,"analyzer","Unable to parse cpu.core.limit value: "+*s);}return std::nullopt;}
public:
    /// Supply or clear an original Java property through explicit native configuration.
    /// @param key Source name. @param value Nullable original text, retained without trimming.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/SystemUtilities.java (native System.setProperty bridge)
    static void setProperty(std::string key,std::optional<std::string> value){std::lock_guard guard(propertyMutex);if(value)properties[std::move(key)]=std::move(*value);else properties.erase(key);}
    /// Compute the source default in its original override/default/cap/limit order.
    /// @return Override or processor-count-plus-one capped at ten and optional limit.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/SystemUtilities.java
    static std::int32_t getDefaultThreadPoolSize(){if(auto n=getCPUOverride())return *n;auto cpus=std::max(1U,std::thread::hardware_concurrency());auto n=std::max(1,std::bit_cast<std::int32_t>(cpus+1U));if(n>10)n=10;auto limit=getCPUCoreLimit();if(!limit)return n;return std::min(n,std::max(1,std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(*limit)+1U)));}
};
}
