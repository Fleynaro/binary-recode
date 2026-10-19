/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: discover Ghidra processor pattern resources from configured
// source/install roots, load their decision files, and resolve selected pattern
// filenames to the first corpus resource. No machine-specific root is
// compiled into the analyzer; absent or incomplete configured roots fail closed.
export module analyzers_new.Patterns;
import std;
import analyzers_new.ProgramDecisionTree;
import analyzers_new.model;
import analyzers_new.ResourceFile;
import recode.observability.telemetry;

export namespace ghidra::app::analyzers {
/// Source-compatible pattern corpus discovery and language/compiler selection.
/// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/Patterns.java
class Patterns final {
    /// XML element holding one selected resource filename.
    static constexpr std::string_view PATTERN_FILE_NAME_XMLTAG = "patternfile";
    /// Relative layout used by processor language modules in either source or installation tree.
    static constexpr std::string_view PROCESSOR_PATTERNS_PATH = "Ghidra/Processors";

    /// Find one Application-equivalent processor module set from ordered environment roots.
    /// @return Processor `data/patterns` directories in deterministic module order from the first usable root.
    /// @throws std::runtime_error When a configured root cannot identify a Ghidra tree.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/Patterns.java (Application.findModuleSubDirectories)
    static std::vector<generic::jar::ResourceFile> findPatternDirectories() {
        for (auto const* variable : {"GHIDRA_INSTALL_DIR", "GHIDRA_SOURCE_DIR"}) {
            auto configured = std::getenv(variable);
            if (!configured || *configured == '\0') continue;
            std::filesystem::path root(configured);
            std::vector<std::filesystem::path> candidates;
            if (root.filename() == "Processors") candidates.push_back(root);
            else if (root.filename() == "Ghidra") candidates.push_back(root / "Processors");
            else {
                candidates.push_back(root / PROCESSOR_PATTERNS_PATH);
                candidates.push_back(root / "Processors");
            }
            std::optional<std::filesystem::path> processorRoot;
            for (auto const& candidate : candidates) {
                std::error_code error;
                if (std::filesystem::is_directory(candidate, error)) {
                    processorRoot = candidate;
                    break;
                }
            }
            if (!processorRoot) {
                throw std::runtime_error(std::string(variable) + " does not identify a Ghidra processor resource tree");
            }

            // One Ghidra Application owns one module layout; source and install roots are fallbacks, not additive module sets.
            std::vector<generic::jar::ResourceFile> rootDirectories;
            std::unordered_set<std::string> visited;
            std::error_code error;
            std::vector<std::filesystem::path> modules;
            for (std::filesystem::directory_iterator it(*processorRoot, error), end; !error && it != end; it.increment(error)) {
                if (it->is_directory(error) && !error) modules.push_back(it->path());
            }
            std::ranges::sort(modules, {}, [](auto const& path) { return path.generic_string(); });
            for (auto const& module : modules) {
                auto path = module / "data" / "patterns";
                error.clear();
                if (!std::filesystem::is_directory(path, error) || error) continue;
                auto key = std::filesystem::weakly_canonical(path, error).generic_string();
                if (error) key = std::filesystem::absolute(path, error).lexically_normal().generic_string();
                if (!visited.insert(key).second) continue;
                rootDirectories.emplace_back(path.string());
            }
            if (!rootDirectories.empty()) {
                return rootDirectories;
            }
        }
        throw std::runtime_error("No unpacked Ghidra processor pattern directories were found in the configured roots");
    }

    /// Find matching constraint files from each discovered processor resource directory.
    /// @param directories Ordered module pattern directories.
    /// @param filename Constraint XML filename requested by the analyzer phase.
    /// @return Existing matching files in original module traversal order.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/Patterns.java
    static std::vector<generic::jar::ResourceFile> findPatternConstraintFiles(
        std::vector<generic::jar::ResourceFile> const& directories, std::string_view filename) {
        std::vector<generic::jar::ResourceFile> result;
        for (auto const& directory : directories) {
            generic::jar::ResourceFile file(directory, std::string(filename));
            if (file.exists()) result.push_back(std::move(file));
        }
        return result;
    }

    /// Resolve one selected filename using source first-existing-directory semantics.
    /// @param directories Ordered processor pattern directories.
    /// @param filename Decision value from a matching constraint branch.
    /// @return First existing resource with the requested filename.
    /// @throws std::runtime_error If no corpus directory contains the selected file.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/Patterns.java
    static generic::jar::ResourceFile findPatternFile(
        std::vector<generic::jar::ResourceFile> const& directories, std::string const& filename) {
        for (auto const& directory : directories) {
            generic::jar::ResourceFile file(directory, filename);
            if (file.exists()) return file;
        }
        throw std::runtime_error("can't find pattern file: " + filename);
    }

public:
    /// Build the default pattern decision tree from every constraint file in one active module set.
    /// @return Shared loaded tree used by ordinary Function Start analyzer instances.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/Patterns.java
    static std::shared_ptr<ghidra::util::constraint::ProgramDecisionTree> getPatternDecisionTree() {
        return getPatternDecisionTree("patternconstraints.xml");
    }

    /// Build a source-specific decision tree from all matching modules in one active root.
    /// @param patternConstraintsFileName File name, such as patternconstraints.xml or prepatternconstraints.xml.
    /// @return Shared tree retaining all successfully loaded module decisions.
    /// @throws std::runtime_error If the active root lacks the constraint file or parsing fails.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/Patterns.java
    static std::shared_ptr<ghidra::util::constraint::ProgramDecisionTree> getPatternDecisionTree(
        std::string_view patternConstraintsFileName) {
        auto tree = std::make_shared<ghidra::util::constraint::ProgramDecisionTree>();
        tree->registerPropertyName(std::string(PATTERN_FILE_NAME_XMLTAG));
        recode::observability::telemetry::Span span("analyzer.function_start.pattern_constraints", {},
            recode::observability::telemetry::SpanKind::internal, "analyzer");
        span.attribute("recode.function_start.constraint_file", patternConstraintsFileName);
        std::string currentFileName;
        try {
            auto directories = findPatternDirectories();
            auto constraintFiles = findPatternConstraintFiles(directories, patternConstraintsFileName);
            if (constraintFiles.empty()) {
                throw std::runtime_error("No processor resource contains constraint file " + std::string(patternConstraintsFileName));
            }
            span.attribute("recode.function_start.constraint_file_count", static_cast<std::int64_t>(constraintFiles.size()));
            for (auto const& file : constraintFiles) {
                currentFileName = file.getName();
                tree->loadConstraints(file);
            }
            span.result("loaded");
            return tree;
        }
        catch (std::exception const& error) {
            // A partial tree would look like a legitimate no-match result to Function Start; retain the basename, not the absolute root.
            auto diagnostic = currentFileName.empty() ? std::string(error.what()) :
                "Failed to parse processor constraints " + currentFileName + ": " + error.what();
            span.exception("std.exception", diagnostic);
            span.result("error");
            throw std::runtime_error(std::move(diagnostic));
        }
    }

    /// Test whether the program has at least one selected pattern resource.
    /// @param program Program whose language/compiler metadata is tested.
    /// @param decisionTree Tree loaded from the corresponding pattern constraints file.
    /// @return True when traversal selects one or more patternfile decisions.
    /// @throws std::exception If the decision tree cannot evaluate the program metadata.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/Patterns.java
    static bool hasPatternFiles(ghidra::program::model::listing::Program const& program,
        std::shared_ptr<ghidra::util::constraint::ProgramDecisionTree> const& decisionTree) {
        recode::observability::telemetry::Span span("analyzer.function_start.pattern_selection", {},
            recode::observability::telemetry::SpanKind::internal, "analyzer");
        try {
            auto languageId = program.getLanguageID().getIdAsString();
            auto compilerId = program.getCompilerSpec().getCompilerSpecID().getIdAsString();
            auto decisions = decisionTree->getDecisionsSet(program, PATTERN_FILE_NAME_XMLTAG);
            auto const& filenames = decisions.getValues();
            // File basenames are enough to verify selection and avoid exposing configured resource paths.
            std::string joinedFilenames;
            for (auto const& filename : filenames) {
                if (!joinedFilenames.empty()) joinedFilenames.push_back(';');
                joinedFilenames += filename;
            }
            span.attribute("recode.function_start.language_id", languageId);
            span.attribute("recode.function_start.compiler_id", compilerId);
            span.attribute("recode.function_start.pattern_file_count", static_cast<std::int64_t>(filenames.size()));
            span.attribute("recode.function_start.pattern_files", joinedFilenames);
            auto matched = !filenames.empty();
            span.result(matched ? "matched" : "no_match");
            return matched;
        }
        catch (std::exception const& error) {
            // Report evaluator failure on the active CLI operation instead of mapping it to a false eligibility result.
            span.exception("std.exception", error.what());
            span.result("error");
            throw;
        }
    }

    /// Resolve every selected patternfile decision to an unpacked processor resource.
    /// @param program Program whose language/compiler metadata is tested.
    /// @param decisionTree Tree loaded from the corresponding constraints file.
    /// @return Pattern files preserving selected decision order and duplicate values.
    /// @throws std::runtime_error When a decision points to a missing resource.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/Patterns.java
    static std::vector<generic::jar::ResourceFile> findPatternFiles(
        ghidra::program::model::listing::Program const& program,
        std::shared_ptr<ghidra::util::constraint::ProgramDecisionTree> const& decisionTree) {
        recode::observability::telemetry::Span span("analyzer.function_start.pattern_resource_resolution", {},
            recode::observability::telemetry::SpanKind::internal, "analyzer");
        try {
            auto selected = decisionTree->getDecisionsSet(program, PATTERN_FILE_NAME_XMLTAG).getValues();
            auto directories = findPatternDirectories();
            std::vector<generic::jar::ResourceFile> result;
            result.reserve(selected.size());
            std::string joinedFilenames;
            for (auto const& filename : selected) {
                if (!joinedFilenames.empty()) joinedFilenames.push_back(';');
                joinedFilenames += filename;
                result.push_back(findPatternFile(directories, filename));
            }
            span.attribute("recode.function_start.pattern_file_count", static_cast<std::int64_t>(result.size()));
            span.attribute("recode.function_start.pattern_files", joinedFilenames);
            span.result("resolved");
            return result;
        }
        catch (std::exception const& error) {
            // Preserve the resource-resolution failure so the analyzer cannot silently search an empty file list.
            span.exception("std.exception", error.what());
            span.result("error");
            throw;
        }
    }
};
}
