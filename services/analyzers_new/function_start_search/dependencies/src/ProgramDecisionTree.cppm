/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: load Ghidra pattern-constraint XML and select property values
// against a Program's language, compiler, and executable-format identity. The
// installed corpus uses nested language/compiler decisions; unsupported tags
// fail explicitly rather than silently selecting a broader pattern set.
export module analyzers_new.ProgramDecisionTree;
import std;
import analyzers_new.model;
import analyzers_new.NonThreadedXmlPullParserImpl;
import analyzers_new.ResourceFile;
import analyzers_new.XmlPullParser;

export namespace ghidra::util::constraint {
/// Value set returned by constraint traversal, retaining XML decision order.
class DecisionSet {
    /// Ordered property values emitted by the most-specific satisfied branches.
    std::vector<std::string> values_;
public:
    /// Test whether the source decision traversal found a matching property.
    /// @return True when no decision value was selected.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/constraint/DecisionSet.java
    bool isEmpty() const { return values_.empty(); }
    /// Read selected property values without sorting or deduplicating.
    /// @return Values in source constraint-file and branch traversal order.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/constraint/DecisionSet.java
    const std::vector<std::string>& getValues() const { return values_; }
    /// Append one selected XML value while keeping insertion order.
    /// @param value XML property content.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/constraint/DecisionSet.java
    void add(std::string value) { values_.push_back(std::move(value)); }
};

/// Ghidra-style property decision tree for the shipped processor pattern corpus.
/// The current corpus's `language` and `compiler` constraints are evaluated with
/// source wildcard/fallback semantics; executable-format constraints are also
/// supported for future files. Instances may load multiple ordered XML files.
class ProgramDecisionTree {
    /// The source tree has a synthetic root whose children are alternative constraints.
    enum class ConstraintKind {
        root,                ///< Always-satisfied synthetic root with top-level alternatives.
        language,            ///< Colon-token language identity with per-token `*` wildcards.
        compiler,            ///< Compiler ID and optional source-name substring constraint.
        executable_format,   ///< Exact executable-format string constraint.
    };
    /// One constraint or property value in the source nested decision tree.
    struct Node {
        /// Constraint represented by this node; root is always satisfied.
        ConstraintKind kind = ConstraintKind::root;
        /// Constraint identifier or source pattern text.
        std::string id;
        /// Optional source compiler-name substring condition.
        std::optional<std::string> name;
        /// One property held by this node; descendants shadow it if they decide.
        std::optional<std::pair<std::string, std::string>> property;
        /// Ordered alternatives/constraints nested under this node.
        std::vector<Node> children;
    };

    /// Root shared by all loaded constraint files.
    Node root_;
    /// Property names explicitly accepted by this tree.
    std::unordered_set<std::string> property_names_;

    /// Compare source colon-delimited language components, where each `*` consumes one token.
    /// @param constraint Ghidra language ID pattern from XML.
    /// @param language Program language ID.
    /// @return True only when token counts and every non-wildcard component match.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/util/constraint/LanguageConstraint.java
    static bool matchesLanguage(std::string_view constraint, std::string_view language) {
        auto split = [](std::string_view value) {
            std::vector<std::string_view> parts;
            std::size_t start = 0;
            while (start < value.size()) {
                auto end = value.find(':', start);
                if (end == std::string_view::npos) end = value.size();
                if (end != start) parts.push_back(value.substr(start, end - start));
                start = end + 1;
            }
            return parts;
        };
        auto expected = split(constraint);
        auto actual = split(language);
        if (expected.size() != actual.size()) return false;
        for (std::size_t i = 0; i < expected.size(); ++i) {
            if (expected[i] != "*" && expected[i] != actual[i]) return false;
        }
        return true;
    }

    /// Test one constraint using only metadata exposed by the current Program contract.
    /// @param node Candidate tree node.
    /// @param program Program identity being matched.
    /// @return Whether the constraint is satisfied.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/util/constraint/{LanguageConstraint,CompilerConstraint,ExecutableFormatConstraint}.java
    static bool satisfied(Node const& node, ghidra::program::model::listing::Program const& program) {
        using namespace ghidra::program::model::listing;
        switch (node.kind) {
        case ConstraintKind::root: return true;
        case ConstraintKind::language:
            return matchesLanguage(node.id, program.getLanguageID().getIdAsString());
        case ConstraintKind::compiler: {
            auto match = node.id.empty() || node.id == program.getCompilerSpec().getCompilerSpecID().getIdAsString();
            if (node.name) match = match && node.name->find(program.getCompiler()) != std::string::npos;
            return match;
        }
        case ConstraintKind::executable_format:
            return node.id == program.getExecutableFormat();
        }
        return false;
    }

    /// Find or append an equal sibling constraint, as the generic source tree does.
    /// @param parent Parent receiving the child.
    /// @param kind Constraint type.
    /// @param id Constraint identifier/value.
    /// @param name Optional compiler display-name substring.
    /// @return Existing equal child or newly appended child.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/constraint/DecisionNode.java
    static Node& childFor(Node& parent, ConstraintKind kind, std::string id, std::optional<std::string> name) {
        auto existing = std::ranges::find_if(parent.children, [&](Node const& child) {
            return child.kind == kind && child.id == id && child.name == name;
        });
        if (existing != parent.children.end()) return *existing;
        parent.children.push_back(Node{kind, std::move(id), std::move(name), std::nullopt, {}});
        return parent.children.back();
    }

    /// Consume constraint and property elements until the matching parent end token.
    /// @param parser Parser whose cursor is immediately after the parent's start token.
    /// @param parent Tree node receiving the parsed child/property values.
    /// @param parentName Exact XML parent element name.
    /// @return No value; malformed or unsupported XML throws with the resource parser's diagnostic.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/constraint/DecisionTree.java
    void readChildren(ghidra::xml::XmlPullParser& parser, Node& parent, std::string_view parentName) {
        auto element = parser.next();
        while (!(element.isEnd() && element.getName() == parentName)) {
            if (!element.isStart()) throw std::runtime_error("Unexpected content in pattern constraint XML");
            auto tag = element.getName();
            Node* destination = nullptr;
            if (tag == "language") {
                auto id = element.getAttribute("id");
                if (!id) throw std::runtime_error("Language constraint is missing its id attribute");
                destination = &childFor(parent, ConstraintKind::language, std::move(*id), std::nullopt);
            }
            else if (tag == "compiler") {
                auto id = element.getAttribute("id").value_or("");
                auto name = element.getAttribute("name");
                if (id.empty() && !name) throw std::runtime_error("Compiler constraint requires id or name");
                destination = &childFor(parent, ConstraintKind::compiler, std::move(id), std::move(name));
            }
            else if (tag == "executable_format") {
                auto name = element.getAttribute("name");
                if (!name) throw std::runtime_error("Executable-format constraint is missing its name attribute");
                destination = &childFor(parent, ConstraintKind::executable_format, std::move(*name), std::nullopt);
            }
            else if (property_names_.contains(tag)) {
                auto value = parser.next();
                if (!value.isEnd() || value.getName() != tag) throw std::runtime_error("Expected end tag for property " + tag);
                if (parent.property) throw std::runtime_error("Attempted to overwrite property value " + tag);
                parent.property = std::pair{tag, value.getText().value_or("")};
                element = parser.next();
                continue;
            }
            else {
                throw std::runtime_error("Unknown element tag: " + tag);
            }
            readChildren(parser, *destination, tag);
            element = parser.next();
        }
    }

    /// Traverse satisfied branches, allowing a parent property only when no child decides.
    /// @param node Current tree node.
    /// @param program Program metadata tested by each constraint.
    /// @param propertyName Property whose values are requested.
    /// @param output Ordered decision accumulator.
    /// @return True when this branch emitted a more-specific or local decision.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/constraint/DecisionNode.java
    static bool collect(Node const& node, ghidra::program::model::listing::Program const& program,
        std::string_view propertyName, DecisionSet& output) {
        if (!satisfied(node, program)) return false;
        bool found = false;
        for (auto const& child : node.children) found = collect(child, program, propertyName, output) || found;
        if (!found && node.property && node.property->first == propertyName) {
            output.add(node.property->second);
            found = true;
        }
        return found;
    }

public:
    /// Register an XML property name accepted by subsequent loads.
    /// @param propertyName Exact element name treated as a decision value.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/constraint/DecisionTree.java
    void registerPropertyName(std::string propertyName) { property_names_.insert(std::move(propertyName)); }

    /// Load and append decisions from one unpacked constraint XML resource.
    /// @param file Existing constraint resource.
    /// @throws std::runtime_error For malformed XML or unsupported constraints.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/constraint/DecisionTree.java
    void loadConstraints(generic::jar::ResourceFile const& file) {
        ghidra::xml::NonThreadedXmlPullParserImpl parser(file, false);
        parser.start("patternconstraints");
        readChildren(parser, root_, "patternconstraints");
    }

    /// Select the most-specific decisions matching a source Program.
    /// @param program Program whose language/compiler/format are evaluated.
    /// @param propertyName Registered pattern property to collect.
    /// @return Ordered values from the original fallback traversal.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/constraint/DecisionTree.java
    DecisionSet getDecisionsSet(ghidra::program::model::listing::Program const& program, std::string_view propertyName) const {
        DecisionSet result;
        collect(root_, program, propertyName, result);
        return result;
    }
};
}
