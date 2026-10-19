/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: load implicit processor-context settings from the PSPEC mapped
// to the exact loaded SLA language. These are decoder defaults, not explicit
// ProgramContext database rows; caller overrides are applied last at decode time.
module;
#include <pugixml.hpp>
export module analyzers_new.ProcessorContextDefaults;
import std;
import recode.core.processor_context;
import recode.observability.telemetry;
export namespace ghidra::program::model::lang {
/// Language-owned default processor state, retained in source XML group order.
class ProcessorContextDefaults final {
    /// One source context_set, with optional inclusive address bounds.
    struct Range {
        /// Actual source address space to which these defaults apply.
        std::string space;
        /// Nullable lower bound; absence means the whole space.
        std::optional<std::uint64_t> first;
        /// Nullable upper bound; absence means the whole space.
        std::optional<std::uint64_t> last;
        /// Named context bit-fields and their source values.
        std::vector<std::pair<std::string, std::uint64_t>> values;
    };
    /// Defaults are not inserted into the explicit ProgramContext range inventory.
    std::vector<Range> ranges_;
    /// Parse the supported source nonnegative XML integer form without trailing input.
    /// @param text XML numeric spelling. @return Exact unsigned64bit value.
    /// @throws std::runtime_error On malformed or out-of-range values.
    /// Original: native XML numeric bridge for SleighLanguage.readProcessorSpec.
    static std::uint64_t number(std::string_view text) {
        int radix = 10;
        if (text.starts_with("0x") || text.starts_with("0X")) { text.remove_prefix(2); radix = 16; }
        std::uint64_t value{};
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value, radix);
        if (text.empty() || result.ec != std::errc{} || result.ptr != text.data() + text.size())
            throw std::runtime_error("Processor context value is not a representable unsigned integer");
        return value;
    }
public:
    /// Resolve the processor specification from the loaded SLA's own language directory.
    /// @param slaPath Actual loaded compiled language resource.
    /// @param languageId Exact language definition identity selected by the Program.
    /// @throws std::runtime_error For missing/ambiguous resource mappings or malformed defaults.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighLanguage.java (readProcessorSpec/applyContextSettings)
    ProcessorContextDefaults(const std::filesystem::path& slaPath, std::string_view languageId) {
        namespace telemetry = recode::observability::telemetry;
        telemetry::Span span{"analyzer.processor_context.resource_load", {}, telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.language_id", languageId);
        try {
            std::vector<std::filesystem::path> definitions;
            for (const auto& file : std::filesystem::directory_iterator(slaPath.parent_path()))
                if (file.is_regular_file() && file.path().extension() == ".ldefs") definitions.push_back(file.path());
            std::ranges::sort(definitions);
            std::optional<std::filesystem::path> pspec;
            for (const auto& definition : definitions) {
                pugi::xml_document document;
                if (!document.load_file(definition.string().c_str()))
                    throw std::runtime_error("Unable to parse processor language definitions");
                for (const auto language : document.child("language_definitions").children("language")) {
                    if (std::string_view(language.attribute("id").value()) != languageId) continue;
                    const std::string name = language.attribute("processorspec").value();
                    if (name.empty()) throw std::runtime_error("Language definition has no processor specification");
                    const auto candidate = (definition.parent_path() / name).lexically_normal();
                    if (pspec && *pspec != candidate) throw std::runtime_error("Ambiguous processor specification mapping");
                    pspec = candidate;
                }
            }
            if (!pspec) throw std::runtime_error("Loaded SLA has no matching processor language definition");
            pugi::xml_document document;
            if (!document.load_file(pspec->string().c_str())) throw std::runtime_error("Unable to parse processor specification");
            for (const auto group : document.child("processor_spec").child("context_data").children("context_set")) {
                Range range{group.attribute("space").value(), std::nullopt, std::nullopt, {}};
                if (range.space.empty()) throw std::runtime_error("Processor context group has no address space");
                if (group.attribute("first")) range.first = number(group.attribute("first").value());
                if (group.attribute("last")) range.last = number(group.attribute("last").value());
                if (range.first && range.last && *range.first > *range.last)
                    throw std::runtime_error("Processor context range endpoints are reversed");
                for (const auto setting : group.children("set")) {
                    const std::string name = setting.attribute("name").value();
                    if (name.empty() || !setting.attribute("val")) throw std::runtime_error("Processor context field is incomplete");
                    range.values.emplace_back(name, number(setting.attribute("val").value()));
                }
                ranges_.push_back(std::move(range));
            }
            span.attribute("recode.context_default.range_count", static_cast<std::int64_t>(ranges_.size()));
            span.result("loaded");
        } catch (...) { span.fail("Processor context resource load failed"); throw; }
    }
    /// Apply source defaults first and actual caller/context overrides last.
    /// @param space Actual instruction namespace. @param offset Unsigned byte offset.
    /// @param overrides Named source fields from temporary or explicit Program context.
    /// @return Immutable primitive decoder context, without writing persistent range records.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighLanguage.java (applyContextSettings)
    recode::core::ProcessorContext apply(std::string_view space, std::uint64_t offset,
        const recode::core::ProcessorContext& overrides) const {
        recode::core::ProcessorContextBuilder builder;
        for (const auto& range : ranges_) {
            if (range.space != space || (range.first && offset < *range.first) || (range.last && offset > *range.last)) continue;
            for (const auto& [name, value] : range.values) builder.set(name, value);
        }
        for (const auto& [name, value] : overrides.values) builder.set(name, value);
        return std::move(builder).build();
    }
};
}
