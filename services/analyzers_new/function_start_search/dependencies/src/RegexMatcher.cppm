// Module purpose: represent the Java Matcher.matches boundary used by pattern
// section-name constraints. Literal programs are exact; nonliteral regular
// expressions require the original Java regex engine and are rejected explicitly
// at Pattern.compile rather than delegated to incompatible std::regex behavior.
export module analyzers_new.JavaRegex:Matcher;
import std;

export namespace java::util::regex {
/// Java Matcher boundary for the verified literal-expression subset.
class Matcher {
    /// Literal expression that must equal the entire input.
    std::string expression;
    /// Complete input region, matching the source's fresh matcher behavior.
    std::string input;
public:
    /// Bind an exact literal pattern to a complete input string.
    /// @param expression Literal regex source without metacharacters.
    /// @param input Whole Java String in native UTF-8 representation.
    /// Original use: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    Matcher(std::string expression, std::string input) : expression(std::move(expression)), input(std::move(input)) {}
    /// Apply the original whole-region matches contract for a literal expression.
    /// @return True only for complete literal equality.
    /// Original use: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java (Matcher.matches)
    bool matches() const { return expression == input; }
};
}
