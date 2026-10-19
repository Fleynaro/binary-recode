// Module purpose: load compiler call-fixup metadata from the active Ghidra
// processor resources and expose the same sorted-name/ordered-target lookups as
// PcodeInjectLibrary. It deliberately does not compile or execute injected p-code.
module;
#include <pugixml.hpp>

export module analyzers_new.compiler_injections;
import std;
import analyzers_new.model;
import recode.observability.telemetry;

export namespace ghidra::program::model::lang {

/// Immutable source-backed call-fixup metadata and its exact final flow category.
/// P-code text is retained for downstream compilation, but this type does not
/// materialize Sleigh ConstructTpls or execute injected operations.
class CompilerCallfixupPayload final : public InjectPayloadCallfixup {
    /// Exact compiler-spec fixup name used by function call-fixup assignments.
    std::string name_;
    /// Alias symbols in source declaration order.
    std::vector<std::string> targets_;
    /// Original Sleigh injection body retained verbatim after XML decoding.
    std::string pcodeBody_;
    /// Fallthrough result computed from the final source Sleigh statement.
    bool fallthrough_;
public:
    /// Retain parsed compiler metadata after validating the body control-flow form.
    /// @param name Exact case-sensitive `<callfixup name>`.
    /// @param targets Target aliases in XML declaration order.
    /// @param pcodeBody Decoded Sleigh p-code body, excluding CDATA/XML wrappers.
    /// @throws std::invalid_argument When required names, targets, or body are absent.
    /// @throws std::runtime_error When the final p-code statement has unknown flow.
    CompilerCallfixupPayload(std::string name, std::vector<std::string> targets,
        std::string pcodeBody);

    /// Return the exact source call-fixup name.
    /// @return Case-sensitive compiler registry key.
    std::string getName() const override { return name_; }

    /// Return the original call-fixup injection category.
    /// @return `InjectPayload::CALLFIXUP_TYPE`.
    int getType() const override { return InjectPayload::CALLFIXUP_TYPE; }

    /// Report the flow category computed from the last Sleigh p-code statement.
    /// @return False for final `goto`/`return`; true for a supported nonterminal op.
    bool isFallThru() const override { return fallthrough_; }

    /// Return call-target aliases without changing the compiler-spec order.
    /// @return Immutable source-ordered alias copy.
    std::vector<std::string> getTargets() const override { return targets_; }

    /// Return the source text retained for a future Sleigh injection compiler.
    /// @return Decoded p-code body; this text is metadata and is not executable here.
    const std::string& getPcodeBody() const { return pcodeBody_; }
};

/// Source-backed registry for compiler-spec call-fixup payload metadata.
/// Registry name iteration is lexicographically sorted like Ghidra's TreeMap;
/// each payload separately preserves source target ordering.
class CompilerPcodeInjectLibrary final : public PcodeInjectLibrary {
    /// Call-fixup payloads keyed in the same lexical order as the source TreeMap.
    std::map<std::string, std::shared_ptr<CompilerCallfixupPayload>, std::less<>> callFixups_;
    /// Compiler file resolved from the requested `.ldefs` language/compiler mapping.
    std::filesystem::path compilerSpecPath_;

    /// Resolve the compiler specification selected by one language definition.
    /// @param definitionsFile Ghidra x86 `.ldefs` resource.
    /// @param languageId Exact Ghidra language ID, e.g. `x86:LE:64:default`.
    /// @param compilerId Exact compiler ID from that language, e.g. `windows`.
    /// @return Existing `.cspec` path relative to the definitions resource.
    /// @throws std::runtime_error When XML mapping or the mapped resource is absent.
    static std::filesystem::path resolveCompilerSpec(const std::filesystem::path& definitionsFile,
        std::string_view languageId, std::string_view compilerId);

    /// Load all active compiler call-fixups while enforcing source duplicate rules.
    /// @param compilerSpecFile Ghidra compiler-spec XML selected through `.ldefs`.
    /// @throws std::runtime_error For malformed or unsupported compiler resources.
    void loadCompilerSpec(const std::filesystem::path& compilerSpecFile);
public:
    /// Resolve `.ldefs` and `.cspec` resources from configured Ghidra roots.
    /// @param languageId Exact processor language identity selected for the binary.
    /// @param compilerId Exact compiler ID selected from that language definition.
    /// @return Shared registry retaining metadata from the mapped compiler spec.
    /// @throws std::runtime_error When neither configured Ghidra root supplies the mapping.
    static std::shared_ptr<CompilerPcodeInjectLibrary> loadFromEnvironment(
        std::string languageId, std::string compilerId);

    /// Load a registry directly from an `.ldefs` file, primarily for deterministic tests.
    /// @param definitionsFile Ghidra x86 language definitions file.
    /// @param languageId Exact language ID to select.
    /// @param compilerId Exact compiler ID to select.
    CompilerPcodeInjectLibrary(const std::filesystem::path& definitionsFile,
        std::string_view languageId, std::string_view compilerId);

    /// Return compiler fixup names in Ghidra's lexical registry iteration order.
    /// @return Sorted names; no synthetic or fallback entries are introduced.
    std::vector<std::string> getCallFixupNames() const override;

    /// Resolve only registered call-fixup payloads, matching source null semantics.
    /// @param type Original injection category.
    /// @param name Optional exact fixup name; null is a missing lookup.
    /// @return Source-backed payload or null for unsupported type/missing name.
    InjectPayloadPtr getPayload(int type, const std::optional<std::string>& name) const override;

    /// Identify the mapped compiler resource for diagnostics and validation.
    /// @return Existing compiler-spec path selected through `.ldefs`.
    const std::filesystem::path& getCompilerSpecPath() const { return compilerSpecPath_; }
};

namespace compiler_injection_detail {

/// Trim whitespace around XML text while preserving internal body spelling.
/// @param text Input view.
/// @return View over the non-whitespace interval.
std::string_view trim(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) text.remove_prefix(1);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.remove_suffix(1);
    return text;
}

/// Read a compiler resource completely and diagnose inaccessible paths.
/// @param path Resource path.
/// @return UTF-8 resource content.
/// @throws std::runtime_error When the file cannot be opened or read.
std::string readFile(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open Ghidra compiler resource: " + path.string());
    std::string contents(std::istreambuf_iterator<char>(input), {});
    if (input.bad()) throw std::runtime_error("Failed reading Ghidra compiler resource: " + path.string());
    return contents;
}

/// Parse XML with the repository's vcpkg pugixml dependency.
/// @param document Destination DOM, whose lifetime owns all parsed node values.
/// @param xml Complete UTF-8 XML document.
/// @param context Resource description included in parse errors.
/// @throws std::runtime_error When XML is malformed.
void parseXml(pugi::xml_document& document, const std::string& xml, std::string_view context) {
    const auto result = document.load_buffer(xml.data(), xml.size(), pugi::parse_default, pugi::encoding_utf8);
    if (!result) throw std::runtime_error("Invalid " + std::string(context) + " XML: " + result.description());
}

/// Locate the x86 language definition by resource identity beneath a Ghidra root.
/// @param installationRoot Ghidra installation or source checkout root.
/// @return Lexically first matching unpacked `x86.ldefs`, or null when unavailable.
std::optional<std::filesystem::path> findX86DefinitionsFile(const std::filesystem::path& installationRoot) {
    const auto processors = installationRoot / "Ghidra" / "Processors";
    std::error_code error;
    if (!std::filesystem::is_directory(processors, error) || error) return std::nullopt;

    std::vector<std::filesystem::path> matches;
    std::filesystem::recursive_directory_iterator current(processors,
        std::filesystem::directory_options::skip_permission_denied, error);
    const std::filesystem::recursive_directory_iterator end;
    while (current != end) {
        if (!error && current->is_regular_file(error) && current->path().filename() == "x86.ldefs") {
            matches.push_back(current->path());
        }
        error.clear();
        current.increment(error);
        // Permission failures are skipped so a readable Ghidra tree remains usable.
        if (error) error.clear();
    }
    if (matches.empty()) return std::nullopt;
    std::ranges::sort(matches);
    return matches.front();
}

/// Determine whether the final source statement lowers to terminal p-code flow.
/// @param body Decoded Sleigh body.
/// @return Exact Ghidra fallthrough classification for supported final statements.
/// @throws std::runtime_error For empty bodies or unrecognized final statements.
bool computeFallthrough(std::string_view body) {
    std::string uncommented;
    for (std::size_t cursor = 0; cursor < body.size();) {
        if (body.substr(cursor).starts_with("//")) {
            auto end = body.find('\n', cursor + 2);
            cursor = end == std::string_view::npos ? body.size() : end + 1;
        }
        else if (body.substr(cursor).starts_with("/*")) {
            auto end = body.find("*/", cursor + 2);
            if (end == std::string_view::npos) throw std::runtime_error("Unterminated comment in call-fixup p-code");
            cursor = end + 2;
        }
        else uncommented.push_back(body[cursor++]);
    }
    auto end = uncommented.find_last_not_of(" \t\r\n;");
    if (end == std::string::npos) throw std::runtime_error("Call-fixup p-code body is empty");
    auto start = uncommented.find_last_of(';', end);
    auto statement = trim(std::string_view(uncommented).substr(start == std::string::npos ? 0 : start + 1, end - (start == std::string::npos ? 0 : start + 1) + 1));
    const auto startsWithWord = [statement](std::string_view word) {
        return statement.starts_with(word) && (statement.size() == word.size() ||
            std::isspace(static_cast<unsigned char>(statement[word.size()])) || statement[word.size()] == '(' || statement[word.size()] == '[');
    };
    // Only these final Sleigh statements lower to the unconditional terminal p-code opcodes.
    if (startsWithWord("goto") || startsWithWord("return")) return false;
    // CALL/CALLOTHER do not terminate injection flow; `if ... goto` lowers to CBRANCH and falls through.
    if (startsWithWord("call") || startsWithWord("callother") || startsWithWord("if")) return true;
    // Assignment bodies lower to ordinary data-flow p-code; comparisons are RHS-only.
    const auto assignment = statement.find('=');
    if (assignment != std::string_view::npos && assignment > 0 && assignment + 1 < statement.size()) {
        const bool comparison = (assignment > 0 && (statement[assignment - 1] == '=' || statement[assignment - 1] == '!' || statement[assignment - 1] == '<' || statement[assignment - 1] == '>'));
        if (!comparison) return true;
    }
    throw std::runtime_error("Cannot determine final flow opcode for call-fixup statement: " + std::string(statement));
}

/// Read one required compiler-resource attribute without changing its spelling.
/// @param element XML element node.
/// @param attributeName Required attribute spelling.
/// @param context Diagnostic resource context.
/// @return Exact decoded non-empty attribute value.
/// @throws std::runtime_error When the required attribute is absent or empty.
std::string requiredAttribute(const pugi::xml_node& element, const char* attributeName, std::string_view context) {
    const auto attribute = element.attribute(attributeName);
    if (!attribute || !*attribute.value()) {
        throw std::runtime_error(std::string(context) + " is missing required attribute '" + attributeName + "'");
    }
    return attribute.value();
}
}

CompilerCallfixupPayload::CompilerCallfixupPayload(std::string name,
    std::vector<std::string> targets, std::string pcodeBody)
    : name_(std::move(name)), targets_(std::move(targets)), pcodeBody_(std::move(pcodeBody)),
      fallthrough_(compiler_injection_detail::computeFallthrough(pcodeBody_)) {
    if (name_.empty()) throw std::invalid_argument("Call-fixup name cannot be empty");
    if (targets_.empty()) throw std::invalid_argument("Call-fixup must declare at least one target: " + name_);
}

std::filesystem::path CompilerPcodeInjectLibrary::resolveCompilerSpec(
    const std::filesystem::path& definitionsFile, std::string_view languageId,
    std::string_view compilerId) {
    pugi::xml_document document;
    compiler_injection_detail::parseXml(document, compiler_injection_detail::readFile(definitionsFile), ".ldefs");
    const auto definitions = document.child("language_definitions");
    for (const auto language : definitions.children("language")) {
        if (compiler_injection_detail::requiredAttribute(language, "id", "<language>") != languageId) continue;
        for (const auto compiler : language.children("compiler")) {
            if (compiler_injection_detail::requiredAttribute(compiler, "id", "<compiler>") != compilerId) continue;
            const auto specAttribute = compiler.attribute("spec");
            if (!specAttribute || !*specAttribute.value()) throw std::runtime_error("Ghidra .ldefs compiler mapping has no spec file");
            auto specPath = definitionsFile.parent_path() / specAttribute.value();
            if (!std::filesystem::is_regular_file(specPath)) throw std::runtime_error("Mapped Ghidra compiler spec does not exist: " + specPath.string());
            return specPath;
        }
        throw std::runtime_error("Compiler ID '" + std::string(compilerId) + "' is not mapped for language '" + std::string(languageId) + "'");
    }
    throw std::runtime_error("Language ID '" + std::string(languageId) + "' is not present in " + definitionsFile.string());
}

void CompilerPcodeInjectLibrary::loadCompilerSpec(const std::filesystem::path& compilerSpecFile) {
    compilerSpecPath_ = compilerSpecFile;
    pugi::xml_document document;
    compiler_injection_detail::parseXml(document, compiler_injection_detail::readFile(compilerSpecFile), ".cspec");
    for (const auto callfixup : document.child("compiler_spec").children("callfixup")) {
        const auto name = compiler_injection_detail::requiredAttribute(callfixup, "name", "<callfixup>");
        std::vector<std::string> targets;
        for (const auto target : callfixup.children("target")) {
            targets.push_back(compiler_injection_detail::requiredAttribute(target, "name", "<target>"));
        }
        const auto pcode = callfixup.children("pcode");
        if (pcode.begin() == pcode.end() || std::next(pcode.begin()) != pcode.end()) {
            throw std::runtime_error("Call-fixup '" + name + "' must contain exactly one <pcode>");
        }
        const auto bodies = pcode.begin()->children("body");
        if (bodies.begin() == bodies.end() || std::next(bodies.begin()) != bodies.end()) {
            throw std::runtime_error("Call-fixup '" + name + "' must contain exactly one <body>");
        }
        const std::string body = bodies.begin()->text().as_string();
        auto payload = std::make_shared<CompilerCallfixupPayload>(name, std::move(targets), body);
        if (!callFixups_.emplace(name, std::move(payload)).second) {
            throw std::runtime_error("Call-fixup registered more than once: " + name);
        }
    }
}

std::shared_ptr<CompilerPcodeInjectLibrary> CompilerPcodeInjectLibrary::loadFromEnvironment(
    std::string languageId, std::string compilerId) {
    recode::observability::telemetry::Span span("analyzer.compiler_injection.resource_load", {},
        recode::observability::telemetry::SpanKind::internal, "analyzer");
    span.attribute("recode.compiler_injection.language_id", languageId);
    span.attribute("recode.compiler_injection.compiler_id", compilerId);
    std::vector<std::string> diagnostics;
    try {
        for (const char* variable : {"GHIDRA_INSTALL_DIR", "GHIDRA_SOURCE_DIR"}) {
            const char* configured = std::getenv(variable);
            if (configured == nullptr || *configured == '\0') {
                diagnostics.push_back(std::string(variable) + " is not set");
                continue;
            }
            const auto definitionsFile = compiler_injection_detail::findX86DefinitionsFile(configured);
            if (!definitionsFile) {
                diagnostics.push_back(std::string(variable) + " does not contain an unpacked x86.ldefs under Ghidra/Processors");
                continue;
            }
            try {
                auto library = std::make_shared<CompilerPcodeInjectLibrary>(*definitionsFile, languageId, compilerId);
                span.attribute("recode.compiler_injection.payload_count",
                    static_cast<std::int64_t>(library->getCallFixupNames().size()));
                span.result("loaded");
                return library;
            }
            catch (const std::exception& error) {
                diagnostics.push_back(std::string(variable) + ": " + error.what());
            }
        }
        std::string message = "Unable to load x86 compiler call-fixups; configure GHIDRA_INSTALL_DIR or GHIDRA_SOURCE_DIR with a complete Ghidra resource tree.";
        for (const auto& diagnostic : diagnostics) message += "\n- " + diagnostic;
        throw std::runtime_error(message);
    }
    catch (const std::exception&) {
        // Resource paths and p-code text stay out of span attributes and exception events.
        span.fail("Compiler injection resource lookup failed");
        span.exception("std.exception", "Compiler injection resource lookup failed");
        span.result("failed");
        throw;
    }
}

CompilerPcodeInjectLibrary::CompilerPcodeInjectLibrary(
    const std::filesystem::path& definitionsFile, std::string_view languageId,
    std::string_view compilerId) {
    loadCompilerSpec(resolveCompilerSpec(definitionsFile, languageId, compilerId));
}

std::vector<std::string> CompilerPcodeInjectLibrary::getCallFixupNames() const {
    std::vector<std::string> names;
    names.reserve(callFixups_.size());
    for (const auto& [name, payload] : callFixups_) {
        (void)payload;
        names.push_back(name);
    }
    return names;
}

InjectPayloadPtr CompilerPcodeInjectLibrary::getPayload(
    int type, const std::optional<std::string>& name) const {
    if (type != InjectPayload::CALLFIXUP_TYPE || !name) return nullptr;
    const auto payload = callFixups_.find(*name);
    return payload == callFixups_.end() ? nullptr : payload->second;
}
}
