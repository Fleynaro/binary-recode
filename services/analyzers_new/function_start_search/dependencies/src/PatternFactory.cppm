/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain original named action/rule construction as a factory
// interface, keeping pattern parser decisions separate from analyzer actions.
export module analyzers_new.byte_patterns:PatternFactory;
import std;
export import :PatternTypes;
export import :PostRule;
export import :MatchAction;

export namespace ghidra::util::bytesearch {
/// Original factory for stateful actions and post-match rules.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternFactory.java
class PatternFactory {
public:
    /// Destroy the factory through its interface without owning returned actions here.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternFactory.java (native lifetime mapping)
    virtual ~PatternFactory() = default;
    /// Instantiate a named original action. @param nm Case-sensitive action name. @return Action or null.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternFactory.java
    virtual std::shared_ptr<MatchAction> getMatchActionByName(std::string const& nm) = 0;
    /// Instantiate a named original rule. @param nm Case-sensitive rule name. @return Rule or null.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternFactory.java
    virtual std::shared_ptr<PostRule> getPostRuleByName(std::string const& nm) = 0;
};
}
