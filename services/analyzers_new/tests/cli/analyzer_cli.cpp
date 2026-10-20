// Module purpose: Run the selected translated analyzers against a PE image through
// the existing PE loader and Sleigh services, then export real Program-owned state.
// Configuration omissions and aborted queue work remain explicit in build artifacts;
// this runner never imports results from the Java entity oracle or legacy analyzers.
#include <nlohmann/json.hpp>
#include <openssl/evp.h>

import std;
import recode.core;
import recode.observability.telemetry;
import recode.runtime.workers.pool;
import recode.service.pe_loader;
import recode.service.sleigh;
import sleigh_runtime;
import analyzers_new.analysis;
import analyzers_new.runtime;
import analyzers_new.analyzer;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.EntryPointAnalyzer;
import analyzers_new.FunctionAnalyzer;
import analyzers_new.CreateThunkAnalyzer;
import analyzers_new.FunctionStartAnalyzer;
import analyzers_new.AddressTableAnalyzer;
import analyzers_new.OperandReferenceAnalyzer;
import analyzers_new.DataOperandReferenceAnalyzer;
import analyzers_new.X86Analyzer;
import analyzers_new.StringsAnalyzer;
import analyzers_new.CallFixupAnalyzer;
import analyzers_new.SharedReturnAnalyzer;

namespace {
using Json = nlohmann::json;
namespace telemetry = recode::observability::telemetry;
using ghidra::app::plugin::core::analysis::AutoAnalysisManager;
using ghidra::app::services::Analyzer;
using ghidra::framework::options::Options;
using ghidra::program::model::address::AddressPtr;
using ghidra::program::model::address::AddressSetView;
using ghidra::program::model::listing::Program;
using ghidra::util::task::TaskMonitorAdapter;

/// Carries one configuration-backed analyzer registration into the manager.
struct AnalyzerSpec {
    /// Stable config key from the existing profile schema.
    std::string id;
    /// Source display name used by the original global option group.
    std::string displayName;
    /// Construct one fresh source analyzer instance for this Program.
    std::function<std::shared_ptr<Analyzer>()> create;
};

/// Stores the per-category integrity summary written beside its JSONL records.
struct CategoryResult {
    /// Number of complete native entity records emitted.
    std::uint64_t count = 0;
    /// SHA-256 of the exact newline-delimited file bytes.
    std::string sha256;
    /// File path relative to the phase directory.
    std::string file;
};

/// Stream a file through OpenSSL so large native inventories do not accumulate in memory.
/// @param path Existing file whose bytes are hashed in order.
/// @return Lowercase SHA-256 digest, or an exception when the file or digest provider fails.
std::string hashFile(const std::filesystem::path& path) {
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    if (!context || EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1)
        throw std::runtime_error("Could not initialize SHA-256 for CLI output integrity.");
    std::ifstream stream(path, std::ios::binary);
    stream.exceptions(std::ios::badbit);
    if (!stream) throw std::runtime_error("Could not read CLI output file for integrity verification.");
    // The Windows executable has a 1 MiB default stack; keep the streaming chunk on the heap.
    std::vector<char> buffer(1U << 20U);
    while (stream.read(buffer.data(), static_cast<std::streamsize>(buffer.size())) || stream.gcount() > 0) {
        if (EVP_DigestUpdate(context.get(), buffer.data(), static_cast<std::size_t>(stream.gcount())) != 1)
            throw std::runtime_error("Could not update SHA-256 for CLI output integrity.");
    }
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int digestSize = 0;
    if (EVP_DigestFinal_ex(context.get(), digest.data(), &digestSize) != 1)
        throw std::runtime_error("Could not finalize SHA-256 for CLI output integrity.");
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    result.reserve(digestSize * 2U);
    for (unsigned int index = 0; index < digestSize; ++index) {
        result.push_back(digits[digest[index] >> 4U]);
        result.push_back(digits[digest[index] & 0x0fU]);
    }
    return result;
}

/// Atomically replace progress/manifest metadata so interruption leaves valid JSON.
/// @param path Destination JSON file.
/// @param value Complete serializable metadata snapshot.
void writeJsonAtomically(const std::filesystem::path& path, const Json& value) {
    auto temporary = path;
    temporary += ".tmp";
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        stream.exceptions(std::ios::failbit | std::ios::badbit);
        stream << value.dump(2) << '\n';
    }
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    if (error) {
        // Windows rename does not replace an existing destination, so retry only after removal.
        std::filesystem::remove(path, error);
        error.clear();
        std::filesystem::rename(temporary, path, error);
        if (error) throw std::filesystem::filesystem_error("Could not publish CLI JSON metadata", temporary, path, error);
    }
}

/// Format one address using the oracle's space-qualified unsigned 64-bit representation.
/// @param address Nullable source address.
/// @return Stable `space:016hex` text or JSON null for a missing address.
Json addressJson(const AddressPtr& address) {
    if (!address) return nullptr;
    std::ostringstream text;
    text << address->getAddressSpace().getName() << ':' << std::hex << std::nouppercase
         << std::setw(16) << std::setfill('0') << address->getUnsignedOffset();
    return text.str();
}

/// Serialize symbol scope identities in Java Symbol.getPath order.
/// @param symbol Native symbol whose local name and owning namespace form its full path.
/// @return Path components from the global child through the symbol's own name.
Json symbolPath(const ghidra::program::model::symbol::Symbol& symbol) {
    std::vector<std::string> components{symbol.getName(false)};
    auto parent = symbol.getParentNamespace();
    while (parent && !parent->isGlobal()) {
        components.push_back(parent->getName());
        parent = parent->getParentNamespace();
    }
    std::ranges::reverse(components);
    return components;
}

/// Preserve every discontiguous inclusive range instead of replacing bodies with an envelope.
/// @param set Source address set whose iterator remains valid during serialization.
/// @return Ordered inclusive endpoint pairs matching the entity-oracle shape.
Json rangesJson(const AddressSetView& set) {
    Json ranges = Json::array();
    auto iterator = set.getAddressRanges();
    while (iterator.hasNext()) {
        const auto range = iterator.next();
        ranges.push_back(Json::array({addressJson(range->getMinAddress()), addressJson(range->getMaxAddress())}));
    }
    return ranges;
}

/// Encode exact byte bits without treating native signed bytes as text.
/// @param bytes Source byte sequence.
/// @return Lowercase two-hex-digit representation for each byte.
std::string bytesHex(std::span<const std::int8_t> bytes) {
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    result.reserve(bytes.size() * 2U);
    for (const auto byte : bytes) {
        const auto value = static_cast<unsigned char>(byte);
        result.push_back(digits[value >> 4U]);
        result.push_back(digits[value & 0x0fU]);
    }
    return result;
}

/// Preserve the Java enum identity used by the entity oracle, not UI display text.
/// @param source Original fixed SourceType value.
/// @return Stable Java enum spelling corresponding to its serialized source ID.
std::string sourceName(const ghidra::program::model::symbol::SourceType& source) {
    constexpr std::string_view names[] = {"ANALYSIS", "USER_DEFINED", "DEFAULT", "IMPORTED", "AI"};
    const auto id = source.getStorageId();
    if (id < 0 || static_cast<std::size_t>(id) >= std::size(names))
        throw std::logic_error("SourceType contained an unsupported serialized identity.");
    return std::string(names[id]);
}

/// Render the serialized flow-override ordinal as its Java enum name.
/// @param ordinal Original FlowOverride value.
/// @return Stable enum spelling, or NONE for an unknown native ordinal.
std::string flowOverrideName(int ordinal) {
    constexpr std::string_view names[] = {"NONE", "BRANCH", "CALL", "CALL_RETURN", "RETURN"};
    return ordinal >= 0 && static_cast<std::size_t>(ordinal) < std::size(names)
        ? std::string(names[ordinal]) : std::string("NONE");
}

/// Write one source category as sorted-key JSONL and report exact file integrity.
/// @param directory Build-tree phase directory.
/// @param name Stable entity category name.
/// @param produce Visitor that emits one native record at a time.
/// @tparam Producer Callable that streams complete source records to the writer.
/// @return Exact record count, file name and SHA-256; failures abort the export.
template<class Producer>
CategoryResult writeCategory(const std::filesystem::path& directory, std::string name, Producer&& produce) {
    const auto filename = name + ".jsonl";
    const auto path = directory / filename;
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    stream.exceptions(std::ios::failbit | std::ios::badbit);
    std::uint64_t count = 0;
    produce([&](const Json& row) {
        stream << row.dump(-1, ' ', true, Json::error_handler_t::replace) << '\n';
        ++count;
    });
    stream.close();
    return CategoryResult{count, hashFile(path), filename};
}

/// Export one complete Program-owned entity inventory using only implemented model APIs.
/// @param program Program after loader seeding or a fully drained analyzer run.
/// @param destination Fresh phase directory in the requested output tree.
/// @return Category count/checksum metadata; exceptions are surfaced as run failures.
Json exportEntities(Program& program, const std::filesystem::path& destination) {
    std::filesystem::create_directories(destination);
    Json manifest = Json::object();
    const auto allAddresses = program.getAddressFactory().getAddressSet();
    const auto write = [&](std::string name, auto&& producer) {
            const auto result = writeCategory(destination, std::move(name), std::forward<decltype(producer)>(producer));
        manifest[result.file.substr(0, result.file.size() - 6)] = Json{
            {"count", result.count}, {"sha256", result.sha256}, {"file", result.file}};
    };

    write("memory", [&](const auto& emit) {
        for (const auto& block : program.getMemory().getBlocks()) {
            std::optional<std::string> digest;
            if (block->isInitialized()) {
                // Uninitialized blocks have no byte content to hash; null avoids inventing zero-filled bytes.
                std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
                if (!context || EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1)
                    throw std::runtime_error("Could not initialize mapped-memory SHA-256.");
                constexpr std::size_t chunkSize = 1U << 16U;
                std::vector<std::int8_t> bytes(chunkSize);
                std::int64_t consumed = 0;
                while (consumed < block->getSize()) {
                    const auto count = static_cast<std::size_t>(std::min<std::int64_t>(
                        static_cast<std::int64_t>(chunkSize), block->getSize() - consumed));
                    const auto start = block->getStart()->add(consumed);
                    const auto copied = block->getBytes(start, std::span<std::int8_t>(bytes.data(), count));
                    if (copied != static_cast<int>(count))
                        throw std::runtime_error("Could not read complete initialized memory block for native export.");
                    if (EVP_DigestUpdate(context.get(), bytes.data(), count) != 1)
                        throw std::runtime_error("Could not update mapped-memory SHA-256.");
                    consumed += copied;
                }
                std::array<unsigned char, EVP_MAX_MD_SIZE> hash{};
                unsigned int hashSize = 0;
                if (EVP_DigestFinal_ex(context.get(), hash.data(), &hashSize) != 1)
                    throw std::runtime_error("Could not finalize mapped-memory SHA-256.");
                constexpr char digits[] = "0123456789abcdef";
                std::string text;
                for (unsigned int index = 0; index < hashSize; ++index) {
                    text.push_back(digits[hash[index] >> 4U]);
                    text.push_back(digits[hash[index] & 0x0fU]);
                }
                digest = std::move(text);
            }
            emit(Json{{"name", block->getName()}, {"start", addressJson(block->getStart())},
                {"end", addressJson(block->getEnd())}, {"initialized", block->isInitialized()},
                {"read", block->isRead()}, {"write", block->isWrite()}, {"execute", block->isExecute()},
                {"volatile", block->isVolatile()}, {"artificial", block->isArtificial()}, {"overlay", block->isOverlay()},
                {"loaded", block->isLoaded()}, {"bytes_sha256", digest}});
        }
    });
    write("functions", [&](const auto& emit) {
        auto iterator = program.getFunctionManager().getFunctions(true);
        while (iterator.hasNext()) {
            const auto function = iterator.next();
            const auto symbol = function->getSymbol();
            const auto thunk = function->isThunk() ? function->getThunkedFunction(false) : nullptr;
            emit(Json{{"entry", addressJson(function->getEntryPoint())}, {"body", rangesJson(function->getBody())},
                {"name", function->getName()}, {"path", symbol ? symbolPath(*symbol) : Json(nullptr)},
                {"source", symbol ? Json(sourceName(symbol->getSource())) : Json(nullptr)},
                {"external", function->isExternal()}, {"inline", function->isInline()},
                {"calling_convention", function->getCallingConventionName()},
                {"signature", function->getSignatureText()}, {"no_return", function->hasNoReturn()},
                {"call_fixup", function->getCallFixup() ? Json(*function->getCallFixup()) : Json(nullptr)},
                {"thunk_target", thunk ? addressJson(thunk->getEntryPoint()) : Json(nullptr)}});
        }
    });
    write("instructions", [&](const auto& emit) {
        const auto& memory = program.getMemory();
        auto iterator = program.getListing().getInstructions(allAddresses, true);
        while (iterator.hasNext()) {
            const auto instruction = iterator.next();
            std::vector<std::int8_t> bytes(static_cast<std::size_t>(instruction->getLength()));
            const auto copied = memory.getBytes(instruction->getMinAddress(), std::span<std::int8_t>(bytes));
            if (copied != instruction->getLength())
                throw std::runtime_error("Could not read complete bytes for a native instruction record.");
            Json flows = Json::array();
            for (const auto& flow : instruction->getFlows()) flows.push_back(addressJson(flow));
            emit(Json{{"address", addressJson(instruction->getMinAddress())}, {"length", instruction->getLength()},
                {"parsed_length", instruction->getParsedLength()},
                {"bytes", bytesHex(std::span<const std::int8_t>(bytes))}, {"flow_type", instruction->getFlowType().getName()},
                {"override", flowOverrideName(instruction->getFlowOverride().ordinal())}, {"fallthrough", addressJson(instruction->getFallThrough())},
                {"default_fallthrough", addressJson(instruction->getDefaultFallThrough())}, {"flows", std::move(flows)}});
        }
    });
    write("references", [&](const auto& emit) {
        auto sources = program.getReferenceManager().getReferenceSourceIterator(
            program.getAddressFactory().getAddressSet(), true);
        while (sources.hasNext()) {
            const auto source = sources.next();
            for (const auto& reference : program.getReferenceManager().getReferencesFrom(source)) {
                const auto associated = program.getSymbolTable().getSymbol(reference);
                emit(Json{{"from", addressJson(reference->getFromAddress())}, {"to", addressJson(reference->getToAddress())},
                    {"operand", reference->getOperandIndex()}, {"type", static_cast<int>(reference->getReferenceType().getValue())},
                    {"source", sourceName(reference->getSource())}, {"primary", reference->isPrimary()},
                    {"symbol_path", associated ? symbolPath(*associated) : Json(nullptr)}});
            }
        }
    });
    write("data", [&](const auto& emit) {
        auto iterator = program.getListing().getDefinedData(allAddresses, true);
        while (iterator.hasNext()) {
            const auto data = iterator.next();
            const auto datatype = data->getDataType();
            const auto displayName = datatype ? datatype->getDisplayName() : std::string{};
            const bool canContainString = displayName.find("string") != std::string::npos ||
                displayName.find("String") != std::string::npos || displayName.find("Unicode") != std::string::npos ||
                displayName.find("unicode") != std::string::npos;
            Json stringValue = nullptr;
            // Aggregate and pointer value decoders are not string queries and may intentionally reject unsupported layouts.
            if (canContainString) {
                const auto value = data->getValue();
                if (const auto* text = std::get_if<std::string>(&value)) stringValue = *text;
            }
            emit(Json{{"address", addressJson(data->getMinAddress())}, {"end", addressJson(data->getMaxAddress())},
                {"length", data->getLength()}, {"datatype", datatype ? datatype->getPathName() : ""},
                {"string", !stringValue.is_null()}, {"string_value", std::move(stringValue)}});
        }
    });
    write("symbols", [&](const auto& emit) {
        const ghidra::program::model::symbol::SymbolType* const kinds[] = {
            &ghidra::program::model::symbol::SymbolType::LABEL,
            &ghidra::program::model::symbol::SymbolType::LIBRARY,
            &ghidra::program::model::symbol::SymbolType::NAMESPACE,
            &ghidra::program::model::symbol::SymbolType::CLASS,
            &ghidra::program::model::symbol::SymbolType::FUNCTION,
            &ghidra::program::model::symbol::SymbolType::PARAMETER,
            &ghidra::program::model::symbol::SymbolType::LOCAL_VAR,
            &ghidra::program::model::symbol::SymbolType::GLOBAL_VAR,
            &ghidra::program::model::symbol::SymbolType::GLOBAL};
        std::unordered_set<const ghidra::program::model::symbol::Symbol*> seen;
        for (const auto* kind : kinds) {
            auto iterator = program.getSymbolTable().getSymbols(allAddresses, *kind, true);
            while (iterator.hasNext()) {
                const auto symbol = iterator.next();
                if (!symbol || !seen.insert(symbol.get()).second) continue;
                // The complete path already retains the name; emit exactly the oracle's field set.
                emit(Json{{"address", addressJson(symbol->getAddress())},
                    {"path", symbolPath(*symbol)}, {"type", symbol->getSymbolType().toString()}, {"source", sourceName(symbol->getSource())},
                    {"primary", symbol->isPrimary()}, {"external_entry", symbol->isExternalEntryPoint()},
                    {"dynamic", symbol->isDynamic()}});
            }
        }
    });
    write("context", [&](const auto& emit) {
        auto& context = program.getProgramContext();
        for (const auto& reg : context.getRegistersWithValues()) {
            auto ranges = context.getRegisterValueAddressRanges(reg);
            while (ranges.hasNext()) {
                const auto range = ranges.next();
                const auto value = context.getRegisterValue(reg, range->getMinAddress());
                // A range from the explicit-value iterator must have its retained mask/value at the start.
                if (!value) throw std::logic_error("Explicit context range has no register value");
                const auto bytes = value->toBytes();
                emit(Json{{"register", reg->getName()}, {"start", addressJson(range->getMinAddress())},
                    {"end", addressJson(range->getMaxAddress())},
                    {"mask_value_bytes", bytesHex(std::span<const std::int8_t>(bytes))}});
            }
        }
    });
    write("relocations", [&](const auto& emit) {
        using Relocation = ghidra::program::model::reloc::Relocation;
        auto records = program.getRelocationTable().getRelocations();
        while (records.hasNext()) {
            const auto record = records.next();
            std::string status;
            switch (record->getStatus()) {
                case Relocation::Status::UNKNOWN: status = "UNKNOWN"; break;
                case Relocation::Status::SKIPPED: status = "SKIPPED"; break;
                case Relocation::Status::UNSUPPORTED: status = "UNSUPPORTED"; break;
                case Relocation::Status::FAILURE: status = "FAILURE"; break;
                case Relocation::Status::PARTIAL: status = "PARTIAL"; break;
                case Relocation::Status::APPLIED: status = "APPLIED"; break;
                case Relocation::Status::APPLIED_OTHER: status = "APPLIED_OTHER"; break;
                default: throw std::logic_error("Relocation has an undefined source status");
            }
            const auto& values = record->getValues();
            const auto& bytes = record->getBytes();
            const auto& symbol = record->getSymbolName();
            emit(Json{{"address", addressJson(record->getAddress())}, {"status", status},
                {"type", record->getType()}, {"values", values ? Json(*values) : Json(nullptr)},
                {"bytes", bytes ? Json(bytesHex(std::span<const std::int8_t>(*bytes))) : Json(nullptr)},
                {"symbol", symbol ? Json(*symbol) : Json(nullptr)}});
        }
    });
    write("bookmarks", [&](const auto& emit) {
        auto bookmarks = program.getBookmarkManager().getBookmarksIterator();
        while (bookmarks.hasNext()) {
            const auto bookmark = bookmarks.next();
            emit(Json{{"address", addressJson(bookmark->getAddress())}, {"type", bookmark->getType()},
                {"category", bookmark->getCategory()}, {"comment", bookmark->getComment()}});
        }
    });
    return manifest;
}

/// Return source registration factories for the ten translated analyzer entries.
/// @return Stable profile-key/display-name/factory tuples; early-thunk remains a second source registration.
std::vector<AnalyzerSpec> analyzerSpecs() {
    using namespace ghidra::app::plugin::core;
    return {
        {"disassemble_entry_points", "Disassemble Entry Points", [] { return std::make_shared<disassembler::EntryPointAnalyzer>(); }},
        {"subroutine_references", "Subroutine References", [] { return std::make_shared<function::FunctionAnalyzer>(); }},
        {"subroutine_references", "Subroutine References", [] { return std::make_shared<function::CreateThunkAnalyzer>(); }},
        {"function_start_search", "Function Start Search", [] { return std::make_shared<ghidra::app::analyzers::FunctionStartAnalyzer>(); }},
        {"create_address_tables", "Create Address Tables", [] { return std::make_shared<disassembler::AddressTableAnalyzer>(); }},
        {"reference", "Reference", [] { return std::make_shared<analysis::OperandReferenceAnalyzer>(); }},
        {"data_reference", "Data Reference", [] { return std::make_shared<analysis::DataOperandReferenceAnalyzer>(); }},
        {"x86_constant_reference", "x86 Constant Reference Analyzer", [] { return std::make_shared<analysis::X86Analyzer>(); }},
        {"ascii_strings", "ASCII Strings", [] { return std::make_shared<string::StringsAnalyzer>(); }},
        {"call_fixup_installer", "Call-Fixup Installer", [] { return std::make_shared<disassembler::CallFixupAnalyzer>(); }},
        {"shared_return_calls", "Shared Return Calls", [] { return std::make_shared<function::SharedReturnAnalyzer>(); }}
    };
}

/// Resolve profile and explicit analyzer selections without enabling untranslated legacy entries.
/// @param config Loaded JSON configuration or an empty object.
/// @param selected Output map from supported profile key to effective requested enablement.
/// @param omitted Output names of enabled analyzer keys that this independent port does not register.
void resolveSelection(const Json& config, std::map<std::string, bool>& selected, Json& omitted) {
    constexpr std::string_view supported[] = {"disassemble_entry_points", "subroutine_references",
        "function_start_search", "create_address_tables", "reference", "data_reference",
        "x86_constant_reference", "ascii_strings", "call_fixup_installer", "shared_return_calls"};
    const auto profile = config.value("profile", std::string("default"));
    const bool profileDefault = profile != "minimal";
    for (const auto key : supported) selected.emplace(key, profileDefault);
    if (profile == "minimal") {
        selected["disassemble_entry_points"] = true;
        selected["function_start_search"] = true;
        selected["reference"] = true;
        selected["subroutine_references"] = true;
        selected["create_address_tables"] = false;
        selected["data_reference"] = false;
        selected["ascii_strings"] = false;
        selected["call_fixup_installer"] = false;
        selected["shared_return_calls"] = false;
        selected["x86_constant_reference"] = false;
    } else if (profile != "default" && profile != "all") {
        throw std::invalid_argument("Unknown profile; expected all, default, or minimal.");
    }
    if (const auto analyzers = config.find("analyzers"); analyzers != config.end()) {
        if (analyzers->is_array()) {
            for (auto& [key, value] : selected) value = false;
            for (const auto& item : *analyzers) {
                if (!item.is_string()) throw std::invalid_argument("Analyzer array values must be strings.");
                const auto name = item.get<std::string>();
                if (selected.contains(name)) selected[name] = true;
                else omitted.push_back(name);
            }
        } else if (analyzers->is_object()) {
            if (const auto all = analyzers->find("all"); all != analyzers->end()) {
                if (!all->is_boolean()) throw std::invalid_argument("analyzers.all must be Boolean.");
                for (auto& [key, value] : selected) value = all->get<bool>();
            }
            for (auto iterator = analyzers->begin(); iterator != analyzers->end(); ++iterator) {
                if (iterator.key() == "all") continue;
                if (!iterator.value().is_boolean()) throw std::invalid_argument("Analyzer selections must be Boolean.");
                if (selected.contains(iterator.key())) selected[iterator.key()] = iterator.value().get<bool>();
                else if (iterator.value().get<bool>()) omitted.push_back(iterator.key());
            }
        } else {
            throw std::invalid_argument("analyzers must be an array or object.");
        }
    }
}

/// Set one translated analyzer option with the exact registered source storage type.
/// @param root Program-wide analysis Options container.
/// @param analyzer Exact display-name subgroup registered by AnalysisScheduler.
/// @param key Source option name.
/// @param value JSON value of a compatible primitive type.
/// @param kind Expected storage type: bool, int, long, or string.
void setOption(Options& root, std::string_view analyzer, std::string_view key, const Json& value, std::string_view kind) {
    auto& options = root.getOptions(analyzer);
    if (kind == "bool" && value.is_boolean()) options.setBoolean(key, value.get<bool>());
    else if (kind == "int" && value.is_number_integer()) options.setInt(key, value.get<std::int32_t>());
    else if (kind == "long" && value.is_number_integer()) options.setLong(key, value.get<std::int64_t>());
    else if (kind == "string" && value.is_string()) options.setString(key, value.get<std::string>());
    else throw std::invalid_argument("Invalid value type for analyzer option " + std::string(key));
}

/// Apply profile fields that map to registered source analyzer options and report the rest.
/// @param program Program whose option tree was populated by manager registrations.
/// @param config Profile JSON containing optional analyzer-specific overrides.
/// @param selected Effective analyzer enablement used to avoid setting absent groups.
/// @param registeredGroups Applicable source analyzer groups accepted by the manager.
/// @return Schema option keys that have no translated source option mapping.
Json applyOptions(Program& program, const Json& config, const std::map<std::string, bool>& selected,
                  const std::unordered_set<std::string>& registeredGroups) {
    Json ignored = Json::array();
    const auto optionsIterator = config.find("options");
    if (optionsIterator == config.end()) return ignored;
    if (!optionsIterator->is_object()) throw std::invalid_argument("options must be a JSON object.");
    auto& root = program.getOptions(Program::ANALYSIS_PROPERTIES);
    const auto isSelected = [&](std::string_view id) { const auto found = selected.find(std::string(id)); return found != selected.end() && found->second; };
    for (auto item = optionsIterator->begin(); item != optionsIterator->end(); ++item) {
        const auto& key = item.key();
        const auto& value = item.value();
        bool applied = false;
        const auto assign = [&](bool enabled, std::string_view id, std::string_view group, std::string_view name, std::string_view kind) {
            if (enabled && isSelected(id) && registeredGroups.contains(std::string(group))) {
                setOption(root, group, name, value, kind);
                applied = true;
            }
        };
        assign(key == "respect_execute_flag", "disassemble_entry_points", "Disassemble Entry Points", "Respect Execute Flag", "bool");
        assign(key == "create_analysis_bookmarks", "create_address_tables", "Create Address Tables", "Create Analysis Bookmarks", "bool");
        assign(key == "create_analysis_bookmarks", "function_start_search", "Function Start Search", "Bookmark Functions", "bool");
        assign(key == "address_table_minimum_entries", "create_address_tables", "Create Address Tables", "Minimum Table Size", "int");
        assign(key == "address_table_alignment", "create_address_tables", "Create Address Tables", "Table Alignment", "int");
        assign(key == "address_table_pointer_alignment", "create_address_tables", "Create Address Tables", "Pointer Alignment", "int");
        assign(key == "address_table_minimum_pointer_address", "create_address_tables", "Create Address Tables", "Minimum Pointer Address", "long");
        assign(key == "address_table_maximum_distance", "create_address_tables", "Create Address Tables", "Maxmimum Pointer Distance", "long");
        assign(key == "address_table_auto_label", "create_address_tables", "Create Address Tables", "Auto Label Table", "bool");
        assign(key == "address_table_relocation_guide", "create_address_tables", "Create Address Tables", "Relocation Table Guide", "bool");
        assign(key == "address_table_allow_offcuts", "create_address_tables", "Create Address Tables", "Allow Offcut References", "bool");
        assign(key == "address_table_create_bookmarks", "create_address_tables", "Create Address Tables", "Create Analysis Bookmarks", "bool");
        assign(key == "reference_ascii_strings", "reference", "Reference", "Ascii String References", "bool");
        assign(key == "reference_unicode_strings", "reference", "Reference", "Unicode String References", "bool");
        assign(key == "reference_pointer_references", "reference", "Reference", "References to Pointers", "bool");
        assign(key == "reference_relocation_guide", "reference", "Reference", "Relocation Table Guide", "bool");
        assign(key == "reference_align_strings", "reference", "Reference", "Align End of Strings", "bool");
        assign(key == "reference_minimum_string_length", "reference", "Reference", "Minimum String Length", "int");
        assign(key == "ascii_minimum_length", "ascii_strings", "ASCII Strings", "Minimum String Length", "int");
        assign(key == "ascii_alignment", "ascii_strings", "ASCII Strings", "String Start Alignment", "int");
        assign(key == "ascii_end_alignment", "ascii_strings", "ASCII Strings", "String end alignment", "int");
        assign(key == "ascii_require_null_termination", "ascii_strings", "ASCII Strings", "Require Null Termination for String", "bool");
        assign(key == "ascii_allow_middle_references", "ascii_strings", "ASCII Strings", "Create Strings Containing References", "bool");
        assign(key == "ascii_allow_existing_substrings", "ascii_strings", "ASCII Strings", "Create Strings Containing Existing Strings", "bool");
        assign(key == "ascii_search_accessible_memory", "ascii_strings", "ASCII Strings", "Search Only in Accessible Memory Blocks", "bool");
        assign(key == "ascii_force_model_reload", "ascii_strings", "ASCII Strings", "Force Model Reload", "bool");
        assign(key == "ascii_model_file", "ascii_strings", "ASCII Strings", "Model File", "string");
        assign(key == "shared_return_assume_contiguous_functions_only", "shared_return_calls", "Shared Return Calls", "Assume Contiguous Functions Only", "bool");
        assign(key == "shared_return_allow_conditional_jumps", "shared_return_calls", "Shared Return Calls", "Allow Conditional Jumps", "bool");
        if (!applied) ignored.push_back(key);
    }
    return ignored;
}

/// Parse the input-driven CLI's explicit paths and optional profile/limit overrides.
/// @param argc Process argument count.
/// @param argv Process argument values.
/// @return Validated options; missing paths and malformed numbers throw usage errors.
Json parseArguments(int argc, char* argv[]) {
    Json args{{"max_tasks", 0}, {"constant_threads", 2},
        {"max_tasks_explicit", false}, {"constant_threads_explicit", false}};
    for (int index = 1; index < argc; ++index) {
        const std::string_view key(argv[index]);
        if (key == "--help") return Json{{"help", true}};
        if (index + 1 >= argc) throw std::invalid_argument("Missing value after " + std::string(key));
        const std::string value(argv[++index]);
        if (key == "--input") args["input"] = value;
        else if (key == "--sla") args["sla"] = value;
        else if (key == "--output") args["output"] = value;
        else if (key == "--config") args["config"] = value;
        else if (key == "--max-tasks") {
            if (!value.empty() && value.front() == '-') throw std::invalid_argument("--max-tasks must be a non-negative integer.");
            args["max_tasks"] = std::stoull(value);
            args["max_tasks_explicit"] = true;
        }
        else if (key == "--constant-threads") { args["constant_threads"] = std::stoul(value); args["constant_threads_explicit"] = true; }
        else throw std::invalid_argument("Unknown CLI option: " + std::string(key));
    }
    if (args["constant_threads"].get<std::uint64_t>() == 0 || args["constant_threads"].get<std::uint64_t>() > 64)
        throw std::invalid_argument("--constant-threads must be between 1 and 64.");
    return args;
}

/// Load and validate an optional existing-format profile JSON document.
/// @param args Parsed CLI values; --config is optional.
/// @return Empty object for built-in defaults, otherwise the parsed profile object.
Json loadConfiguration(const Json& args) {
    if (!args.contains("config")) return Json::object();
    std::ifstream stream(args.at("config").get<std::string>(), std::ios::binary);
    stream.exceptions(std::ios::badbit);
    if (!stream) throw std::runtime_error("Could not open analyzer profile JSON.");
    Json config;
    stream >> config;
    if (!config.is_object()) throw std::invalid_argument("Analyzer profile must contain a JSON object.");
    return config;
}

} // namespace

/// Run one real PE/Sleigh analysis and retain truthful initial/final progress artifacts.
/// @param argc Process token count.
/// @param argv Process tokens including explicit PE, SLA and output paths.
/// @return Zero after queue completion, two for CLI/configuration errors, one for failed analysis/export.
int runAnalyzerCli(int argc, char* argv[]) {
    if (argc == 1) {
        std::cerr << "Expected --input PATH --sla PATH --output DIR [--config JSON] [--max-tasks N].\n";
        return 2;
    }
    Json args;
    Json config;
    Json omittedAnalyzers = Json::array();
    Json ignoredProfileFields = Json::array();
    std::map<std::string, bool> selected;
    try {
        args = parseArguments(argc, argv);
        if (args.value("help", false)) {
            std::cout << "Usage: analyzers_new_cli --input PATH --sla PATH --output DIR [--config JSON] [--max-tasks N] [--constant-threads N]\n";
            return 0;
        }
        config = loadConfiguration(args);
        for (const auto key : {"input", "sla", "output"}) {
            if (!args.contains(key) && config.contains(key) && config.at(key).is_string()) args[key] = config.at(key);
            if (!args.contains(key)) throw std::invalid_argument("Supply --" + std::string(key) + " PATH or set it in --config.");
        }
        if (!args.at("max_tasks_explicit").get<bool>() && config.contains("maximum_tasks")) args["max_tasks"] = config.at("maximum_tasks");
        if (!args.at("constant_threads_explicit").get<bool>() && config.contains("constant_threads")) args["constant_threads"] = config.at("constant_threads");
        if (!args.at("max_tasks").is_number_integer() ||
            (!args.at("max_tasks").is_number_unsigned() && args.at("max_tasks").get<std::int64_t>() < 0))
            throw std::invalid_argument("maximum_tasks must be a non-negative integer.");
        (void)args.at("max_tasks").get<std::uint64_t>();
        if (!args.at("constant_threads").is_number_integer() || args.at("constant_threads").get<std::uint64_t>() == 0 ||
            args.at("constant_threads").get<std::uint64_t>() > 64)
            throw std::invalid_argument("constant_threads must be between 1 and 64.");
        resolveSelection(config, selected, omittedAnalyzers);
        for (const auto key : {"repeat_count", "allowed_oracle_errors", "require_all_functions", "oracle_path",
                               "progress_json", "summary_json", "trace_addresses"}) {
            if (config.contains(key)) ignoredProfileFields.push_back(key);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 2;
    }

    std::filesystem::path input;
    std::filesystem::path sla;
    std::filesystem::path output;
    try {
        input = std::filesystem::absolute(args.at("input").get<std::string>());
        sla = sleigh_runtime::resolve_sla_path(args.at("sla").get<std::string>());
        output = std::filesystem::absolute(args.at("output").get<std::string>());
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 2;
    }
    Json state{{"schema_version", 1}, {"status", "starting"}, {"phase", "startup"},
        {"input", input.string()}, {"sla", sla.string()}, {"initial", Json::object()},
        {"invocation_count", 0}, {"pending_tasks", 0}, {"pending_at_abort", nullptr},
        {"pending_work_disposed", false},
        {"errors", Json::array()}, {"omitted_entity_categories", Json::array()},
        {"omitted_entity_reasons", Json{
            {"functions.external_functions", "FunctionManager exposes the loaded-function iterator; external Function objects remain pending."},
            {"references.offset_shift_payload", "Offset base/shifted value payload is not completely retained in the current reference model."}}},
        {"omitted_entity_fields", Json{
            {"functions", Json::array({"external_functions"})},
            {"references", Json::array({"offset_fields", "shift_fields"})}}}};
    const auto started = std::chrono::steady_clock::now();
    const auto progressPath = output / "progress.json";
    const auto updateProgress = [&](std::string phase) {
        state["phase"] = std::move(phase);
        state["elapsed_seconds"] = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        writeJsonAtomically(progressPath, state);
    };
    std::shared_ptr<ghidra::program::model::listing::InMemoryProgram> program;
    AutoAnalysisManager* manager = nullptr;
    bool managerDisposed = false;
    std::unique_ptr<telemetry::Span> span;
    try {
        if (!std::filesystem::is_regular_file(input)) throw std::invalid_argument("Input PE path is not a regular file.");
        if (!std::filesystem::is_regular_file(sla)) throw std::invalid_argument("Compiled Sleigh SLA path is not a regular file.");
        if (std::filesystem::exists(output) && !std::filesystem::is_empty(output))
            throw std::invalid_argument("Output directory must be fresh; refusing to overwrite prior CLI artifacts.");
        std::filesystem::create_directories(output);
        state["input_sha256"] = hashFile(input);
        state["sla_sha256"] = hashFile(sla);
        updateProgress("pe_load");
        telemetry::initialize("recode-analyzers-new-cli");
        const auto operationId = telemetry::make_operation_id();
        span = std::make_unique<telemetry::Span>("analyzers_new.cli_run", operationId,
            telemetry::SpanKind::internal, "analyzer");
        state["operation_id"] = operationId.value();
        state["trace_id"] = span->trace_id();
        try {
            recode::services::pe_loader::PeLoaderService loader;
            auto image = loader.open(input);
            if (!image) throw std::runtime_error(image.error().message);
            auto workerPool = std::make_shared<recode::runtime::workers::WorkerPool>();
            auto decoder = recode::services::sleigh::SleighService::open(sla, workerPool);
            if (!decoder) throw std::runtime_error(decoder.error().message);
            program = std::make_shared<ghidra::program::model::listing::InMemoryProgram>(
                std::shared_ptr<const recode::services::pe_loader::PeImage>(*image), *decoder);

            const auto specs = analyzerSpecs();
            Json registrations = Json::array();
            manager = &AutoAnalysisManager::getAnalysisManager(*program);
            auto& globalOptions = program->getOptions(Program::ANALYSIS_PROPERTIES);
            std::unordered_set<std::string> registeredNames;
            for (const auto& spec : specs) {
                const bool enabled = selected.at(spec.id);
                if (!enabled) continue;
                auto analyzer = spec.create();
                const bool applicable = manager->addAnalyzer(analyzer);
                registrations.push_back(Json{{"id", spec.id}, {"name", spec.displayName},
                    {"enabled", applicable}, {"applicable", applicable}});
                if (applicable) {
                    globalOptions.setBoolean(spec.displayName, true);
                    registeredNames.insert(spec.displayName);
                } else {
                    omittedAnalyzers.push_back(spec.id + " (not applicable to program language)");
                }
            }
            for (const auto& spec : specs) {
                if (selected.at(spec.id) || registeredNames.contains(spec.displayName)) continue;
                registrations.push_back(Json{{"id", spec.id}, {"name", spec.displayName},
                    {"enabled", false}, {"applicable", nullptr}});
            }
            auto ignoredOptions = applyOptions(*program, config, selected, registeredNames);
            if (selected.at("x86_constant_reference") && registeredNames.contains("x86 Constant Reference Analyzer")) {
                globalOptions.getOptions("x86 Constant Reference Analyzer").setInt(
                    "Max Threads", args.at("constant_threads").get<std::int32_t>());
            }
            manager->initializeOptions();
            state["profile"] = config.value("profile", std::string("default"));
            state["selected_analyzers"] = registrations;
            state["omitted_analyzers"] = omittedAnalyzers;
            state["ignored_profile_options"] = ignoredOptions;
            state["ignored_profile_fields"] = ignoredProfileFields;
            state["constant_threads"] = args.at("constant_threads");
            state["maximum_tasks"] = args.at("max_tasks");
            state["runtime"] = Json{{"language_id", program->getLanguageID().toString()},
                {"executable_format", program->getExecutableFormat()}};

            updateProgress("initial_export");
            state["initial"] = exportEntities(*program, output / "initial");
            updateProgress("analysis");
            TaskMonitorAdapter monitor;
            try {
                manager->analyze(program->getMemory().getLoadedAndInitializedAddressSet(), monitor,
                    args.at("max_tasks").get<std::uint64_t>());
            } catch (const std::exception& error) {
                state["errors"].push_back(Json{{"category", "analysis"}, {"message", error.what()}});
                state["pending_tasks"] = manager->pendingTasks();
                // AutoAnalysisManager disposes queued tasks on failure; its final queue is not the pre-abort size.
                state["pending_at_abort"] = nullptr;
                state["pending_work_disposed"] = true;
                state["invocation_count"] = manager->invocationCount();
                throw;
            }
            state["invocation_count"] = manager->invocationCount();
            state["task_invocations"] = manager->invocationCounts();
            state["pending_tasks"] = manager->pendingTasks();
            state["pending_work_disposed"] = false;
            updateProgress("final_export");
            state["final"] = exportEntities(*program, output / "final");
            manager->dispose();
            managerDisposed = true;
            state["status"] = omittedAnalyzers.empty() && ignoredOptions.empty() && ignoredProfileFields.empty() &&
                state["omitted_entity_categories"].empty() && state["omitted_entity_fields"].empty()
                ? "completed" : "completed_with_omissions";
            span->attribute("recode.analyzer.invocation_count", static_cast<std::int64_t>(state["invocation_count"].get<std::uint64_t>()));
            span->attribute("recode.analyzer.pending_tasks", static_cast<std::int64_t>(state["pending_tasks"].get<int>()));
            span->attribute("recode.analyzer.registration_count", static_cast<std::int64_t>(registrations.size()));
            span->attribute("recode.analyzer.enabled_registration_count", static_cast<std::int64_t>(
                std::ranges::count_if(registrations, [](const Json& registration) { return registration.value("enabled", false); })));
            span->result(state["status"].get<std::string>());
            telemetry::log(telemetry::Severity::info, "analyzer", "Translated analyzer CLI run completed");
            updateProgress("completed");
            writeJsonAtomically(output / "manifest.json", state);
            std::cout << "Native analysis " << state["status"].get<std::string>()
                      << "; invocation_count=" << state["invocation_count"]
                      << "; pending_tasks=" << state["pending_tasks"]
                      << "; operation_id=" << operationId.value() << " trace_id=" << span->trace_id() << '\n';
            span.reset();
            telemetry::shutdown();
            return 0;
        } catch (...) {
            if (span) span->fail("Translated analyzer CLI run failed");
            telemetry::log_required(telemetry::Severity::error, "analyzer", "Translated analyzer CLI run failed");
            span.reset();
            throw;
        }
    } catch (const std::exception& error) {
        if (manager && !managerDisposed) {
            state["pending_tasks"] = manager->pendingTasks();
            state["invocation_count"] = manager->invocationCount();
            state["task_invocations"] = manager->invocationCounts();
            manager->dispose();
            managerDisposed = true;
        }
        state["status"] = "failed";
        const bool alreadyRecorded = std::ranges::any_of(state["errors"], [&](const Json& record) {
            return record.value("message", std::string{}) == error.what();
        });
        if (!alreadyRecorded) state["errors"].push_back(Json{{"category", "cli_or_runtime"}, {"message", error.what()}});
        try {
            if (std::filesystem::exists(output)) {
                updateProgress("failed");
                writeJsonAtomically(output / "manifest.json", state);
            }
        } catch (const std::exception& reportError) {
            std::cerr << "Could not write failure report: " << reportError.what() << '\n';
        }
        if (span) {
            span->fail("Translated analyzer CLI run failed");
            telemetry::log_required(telemetry::Severity::error, "analyzer", "Translated analyzer CLI run failed");
            span.reset();
        }
        telemetry::shutdown();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
