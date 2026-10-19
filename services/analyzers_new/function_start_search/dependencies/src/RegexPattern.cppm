// Module purpose: expose the Java Pattern.compile/matcher boundary consumed by
// FunctionStart section constraints. Literal patterns have exact whole-string
// semantics; every metacharacter/escape requiring the pending original Java regex
// engine fails explicitly. This module is a partial compatibility boundary.
export module analyzers_new.JavaRegex:Pattern;
import std;
export import :Matcher;

export namespace java::util::regex {
/// Java regular-expression boundary with a deliberately explicit pending engine.
class Pattern {
    /// Original literal pattern text, retained without locale conversion.
    std::string expression;
public:
    /// Retain a previously validated literal program.
    /// @param expression Literal regex text containing no Java regex operators.
    /// Original use: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    explicit Pattern(std::string expression) : expression(std::move(expression)) {}
    /// Compile the verified literal grammar, rejecting all pending Java regex operators.
    /// @param expression Original section-name regex.
    /// @return Shared pattern object for a literal expression.
    /// @throws std::runtime_error When original Java regex engine behavior is required.
    /// Original use: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java (Pattern.compile)
    static std::shared_ptr<Pattern> compile(std::string expression) {
        if (expression.find_first_of("\\.^$|?*+()[]{}") != std::string::npos)
            throw std::runtime_error("Java regular-expression engine dependency is pending for nonliteral section constraints");
        return std::make_shared<Pattern>(std::move(expression));
    }
    /// Construct a fresh whole-input matcher for the retained literal pattern.
    /// @param input Memory-block name to match.
    /// @return Matcher owning its input and pattern text.
    /// Original use: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java (Pattern.matcher)
    Matcher matcher(std::string input) const { return Matcher(expression, std::move(input)); }
};
}
