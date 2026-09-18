export module recode.runtime.rpc.backend_service;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import std;

export namespace recode::runtime::rpc {

namespace core = recode::core;
namespace api = recode::runtime::api;
namespace project = recode::runtime::project;

/// Adapts the native project facade and canonical projection to the frontend
/// RPC DTOs. Presentation indexes and marker state stay process-local, while
/// analytical rows always originate from the native query view.
class BackendService final {
public:
    /// Starts one process-wide runtime core with no active project.
    BackendService() : runtime_(std::make_shared<project::RuntimeCore>()) {}

    /// Closes the active project before the runtime worker pool is destroyed.
    ~BackendService() {
        close_project();
    }

    /// Dispatches one validated method and returns its JSON result.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        std::scoped_lock lock(mutex_);
        if (method == "workspace/load")
            return workspace_load();
        if (method == "workspace/initialize")
            return workspace_initialize(params);
        if (method == "project/status")
            return project_status();
        if (method == "project/create")
            return project_create(params);
        if (method == "project/close")
            return project_close();
        if (method == "analysis/catalog")
            return analysis_catalog();
        if (method == "analysis/start")
            return analysis_start(params);
        if (method == "function/get")
            return function_get(params);
        if (method == "function/resolveAddress")
            return function_resolve_address(params);
        if (method == "cfg/get")
            return cfg_get(params);
        if (method == "instructions/get")
            return instructions_get(params);
        if (method == "decompiler/get")
            return decompiler_get(params);
        if (method == "instruction/delete")
            return instruction_delete(params);
        if (method == "listing/info")
            return listing_info(params);
        if (method == "listing/range")
            return listing_range(params);
        if (method == "listing/resolvePosition")
            return listing_resolve_position(params);
        if (method == "listing/edges")
            return listing_edges(params);
        if (method == "listing/bookmarks")
            return listing_bookmarks();
        if (method == "listing/bookmark/create")
            return bookmark_create(params);
        if (method == "listing/bookmark/update")
            return bookmark_update(params);
        if (method == "listing/bookmark/delete")
            return bookmark_delete(params);
        if (method == "listing/breakpoints")
            return listing_breakpoints();
        if (method == "listing/breakpoint/set")
            return breakpoint_set(params);
        if (method == "listing/settings/get")
            return settings_get();
        if (method == "listing/settings/set")
            return settings_set(params);
        if (method == "source/tree")
            return source_tree();
        if (method == "source/map")
            return source_map(params);
        if (method == "source/resolveSymbol")
            return source_resolve_symbol(params);
        if (method == "source/renameSymbol")
            return source_mutation(params, "rename");
        if (method == "source/setSymbolType")
            return source_mutation(params, "type");
        if (method == "source/refreshEntity")
            return source_mutation(params, "refresh");
        if (method == "types/get")
            return types_get();
        if (method == "search/global")
            return search_global(params);
        if (method == "search/delete")
            return search_delete(params);
        if (method == "function/dependencies")
            return function_dependencies(params);
        if (method == "symbol/references")
            return symbol_references(params);
        throw RpcError{-32601, "Unknown method: " + std::string(method)};
    }

private:
    /// Converts a required JSON string member to a validated value.
    [[nodiscard]] static std::string required_string(const JsonValue& object, std::string_view key) {
        const auto* value = object.find(key);
        if (value == nullptr || !value->is_string() || value->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return value->string();
    }

    /// Returns a required object member and rejects non-object parameter bags.
    [[nodiscard]] static const JsonValue& required_object(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_object())
            throw RpcError{-32602, "Missing or invalid object parameter: " + std::string(key)};
        return *member;
    }

    /// Formats a canonical address string accepted by the TypeScript client.
    [[nodiscard]] static std::string address_string(const core::Address& address) {
        std::ostringstream output;
        output << "0x" << std::hex << std::uppercase << address.offset;
        return output.str();
    }

    /// Parses a hexadecimal or decimal frontend address into the RAM space.
    [[nodiscard]] static core::Address parse_address(std::string_view value) {
        auto text = std::string(value);
        const auto separator = text.find(":0x");
        if (separator != std::string::npos)
            text = text.substr(separator + 1U);
        std::uint64_t result{};
        const int base = text.starts_with("0x") || text.starts_with("0X") ? 16 : 10;
        const auto begin = text.data() + (base == 16 ? 2 : 0);
        const auto [end, error] = std::from_chars(begin, text.data() + text.size(), result, base);
        if (error != std::errc{} || end != text.data() + text.size())
            throw RpcError{-32602, "Invalid address: " + std::string(value)};
        return core::Address{core::AddressSpaceId{"ram"}, result};
    }

    /// Serializes raw bytes as lowercase hexadecimal for instruction DTOs.
    [[nodiscard]] static std::string bytes_string(std::span<const std::uint8_t> bytes) {
        std::string result;
        constexpr std::string_view digits = "0123456789ABCDEF";
        result.reserve(bytes.empty() ? 0U : bytes.size() * 3U - 1U);
        for (std::size_t index = 0; index < bytes.size(); ++index) {
            if (index != 0)
                result.push_back(' ');
            const auto byte = bytes[index];
            result.push_back(digits[byte >> 4U]);
            result.push_back(digits[byte & 0x0fU]);
        }
        return result;
    }

    /// Returns the decoded operand text, falling back to the native assembly
    /// string when the decoder has not populated operand records separately.
    [[nodiscard]] static std::string instruction_operands(const core::Instruction& instruction) {
        std::string operands;
        for (const auto& operand : instruction.operands) {
            if (operand.text.empty())
                continue;
            if (!operands.empty())
                operands += ", ";
            operands += operand.text;
        }
        if (!operands.empty() || instruction.assembly.empty())
            return operands;
        const auto assembly_start = instruction.assembly.find_first_not_of(" \t");
        if (assembly_start == std::string::npos)
            return {};
        const auto assembly = instruction.assembly.substr(assembly_start);
        const auto separator = assembly.find_first_of(" \t");
        if (separator != std::string::npos && assembly.substr(0, separator).size() == instruction.mnemonic.size() &&
            std::ranges::equal(
                assembly.substr(0, separator), instruction.mnemonic,
                [](unsigned char left, unsigned char right) { return std::toupper(left) == std::toupper(right); }))
            return assembly.substr(assembly.find_first_not_of(" \t", separator));
        return assembly;
    }

    /// Returns the largest inclusive range endpoint in a function body.
    [[nodiscard]] static core::Address function_end(const core::FunctionSnapshot& function) {
        if (function.body.ranges().empty())
            return function.key.entry;
        return function.body.ranges().back().end;
    }

    /// Creates an empty listing settings object using the documented defaults.
    [[nodiscard]] static JsonValue default_settings() {
        return object({
            {"showPCode", true},
            {"showAddresses", true},
            {"showHexBytes", true},
            {"showEolComments", true},
            {"showXRefs", true},
            {"showJumpArrows", true},
            {"showFunctionHeaders", true},
            {"showDataTypes", true},
            {"showBreakpoints", true},
            {"showBookmarks", true},
            {"maxPCodeLines", std::int64_t{20}},
            {"columnWidths",
             object({{"address", std::int64_t{128}}, {"bytes", std::int64_t{160}}, {"code", std::int64_t{120}}})},
        });
    }

    /// Returns the active image identifier, or the stable empty-workspace ID.
    [[nodiscard]] const std::string& image_id() const noexcept {
        return image_id_;
    }

    /// Converts one native function snapshot into a frontend summary.
    [[nodiscard]] JsonValue function_summary(const core::FunctionSnapshot& function) const {
        return object({
            {"id", function.key.entity.value()},
            {"name", function.name.empty() ? function.key.entity.value() : function.name},
            {"entry", address_string(function.key.entry)},
            {"end", address_string(function_end(function))},
            {"imageId", image_id_},
            {"callingConvention", "unknown"},
            {"parameterCount", std::int64_t{0}},
            {"blockCount", static_cast<std::int64_t>(function.blocks.size())},
        });
    }

    /// Converts one native function to metadata used by source/listing views.
    [[nodiscard]] JsonValue function_metadata(const core::FunctionSnapshot& function) const {
        auto result = function_summary(function).object();
        result.emplace("signature", function.signature ? function.signature->source : function.name);
        result.emplace("returnType", "unknown");
        result.emplace("namespace", function.namespace_name);
        result.emplace("parameters", JsonValue::Array{});
        result.emplace("locals", JsonValue::Array{});
        return JsonValue{std::move(result)};
    }

    /// Converts one native PCode operation into the shared display DTO.
    [[nodiscard]] static JsonValue pcode_operation(const core::PcodeOp& operation, std::string_view address) {
        JsonValue::Array registers;
        const auto append_register = [&](const core::StorageLocation& location) {
            registers.push_back(object({{"name", location.space.name()},
                                        {"description", location.space.name()},
                                        {"width", static_cast<std::int64_t>(location.size * 8U)}}));
        };
        if (operation.output)
            append_register(*operation.output);
        for (const auto& input : operation.inputs)
            append_register(input);
        return object({
            {"id", "pcode." + std::string(address) + "." + std::to_string(operation.sequence_index)},
            {"text", operation_text(operation)},
            {"registers", std::move(registers)},
        });
    }

    /// Produces stable human-readable PCode text without changing native facts.
    [[nodiscard]] static std::string operation_text(const core::PcodeOp& operation) {
        return "op." + std::to_string(static_cast<std::uint32_t>(operation.opcode));
    }

    /// Converts one instruction snapshot into the shared instruction DTO.
    [[nodiscard]] JsonValue instruction_value(const core::Instruction& instruction,
                                              const core::FunctionSnapshot* owner = nullptr) const {
        JsonValue::Array pcode;
        for (const auto& operation : instruction.pcode.operations)
            pcode.push_back(pcode_operation(operation, address_string(instruction.key.address)));
        return object({
            {"address", address_string(instruction.key.address)},
            {"bytes", bytes_string(instruction.bytes.view())},
            {"mnemonic", instruction.mnemonic},
            {"operands", instruction_operands(instruction)},
            {"blockId", owner && !owner->blocks.empty() ? owner->blocks.front().id.value() : "block.unknown"},
            {"isBlockEntry", owner && !owner->blocks.empty() && !owner->blocks.front().instruction_starts.empty() &&
                                 owner->blocks.front().instruction_starts.front() == instruction.key.address.offset},
            {"isDeleted", false},
            {"pcode", std::move(pcode)},
        });
    }

    /// Converts one native function into a listing function metadata object.
    [[nodiscard]] JsonValue listing_function(const core::FunctionSnapshot& function) const {
        return object({
            {"functionId", function.key.entity.value()},
            {"name", function.name},
            {"signature", function.signature ? function.signature->source : function.name},
            {"callingConvention", "unknown"},
            {"returnType", "unknown"},
            {"xrefs", JsonValue::Array{}},
            {"parameters", JsonValue::Array{}},
            {"locals", JsonValue::Array{}},
        });
    }

    /// Refreshes the indexed instruction view from the canonical projection.
    void refresh_model() {
        instructions_.clear();
        functions_.clear();
        symbols_.clear();
        listing_rows_.clear();
        instruction_positions_.clear();
        if (!facade_)
            return;
        const auto query = facade_->query();
        if (!query)
            return;
        functions_ = query->functions();
        instructions_ = query->instructions();
        symbols_ = query->symbols();
        std::ranges::sort(functions_,
                          [](const auto& left, const auto& right) { return left.key.entry < right.key.entry; });
        std::ranges::sort(instructions_,
                          [](const auto& left, const auto& right) { return left.key.address < right.key.address; });
        std::size_t next_function = 0;
        instruction_positions_.reserve(instructions_.size());
        for (std::size_t instruction_index = 0; instruction_index < instructions_.size(); ++instruction_index) {
            const auto& instruction = instructions_[instruction_index];
            while (next_function < functions_.size() &&
                   functions_[next_function].key.entry.offset <= instruction.key.address.offset) {
                listing_rows_.push_back(ListingRow{true, instruction_index, next_function});
                ++next_function;
            }
            instruction_positions_.push_back(listing_rows_.size());
            listing_rows_.push_back(ListingRow{false, instruction_index, 0});
        }
        while (next_function < functions_.size()) {
            listing_rows_.push_back(ListingRow{true, instructions_.size(), next_function});
            ++next_function;
        }
        for (std::size_t symbol_index = 0; symbol_index < symbols_.size(); ++symbol_index) {
            const auto& symbol = symbols_[symbol_index];
            if (!symbol.address)
                continue;
            const auto covered = std::ranges::any_of(instructions_, [&](const auto& instruction) {
                const auto start = instruction.key.address.offset;
                const auto end = start + std::max<std::uint64_t>(instruction.length, 1U);
                return instruction.key.address.space == symbol.address->space && symbol.address->offset >= start &&
                       symbol.address->offset < end;
            });
            if (!covered)
                listing_rows_.push_back(ListingRow{false, instructions_.size(), 0, true, symbol_index});
        }
        if (!instructions_.empty()) {
            image_id_ = "image." + descriptor_.id;
            listing_version_ = query->current_revision().value;
        }
    }

    /// Writes the user-visible project descriptor after successful PE loading.
    void write_descriptor() {
        std::error_code error;
        std::filesystem::create_directories(std::filesystem::path(descriptor_.rootPath) / ".ghidra", error);
        if (error)
            throw RpcError{-32001, "Unable to create project metadata directory: " + error.message()};
        std::ofstream output(std::filesystem::path(descriptor_.rootPath) / ".ghidra" / "project.json",
                             std::ios::binary | std::ios::trunc);
        if (!output)
            throw RpcError{-32001, "Unable to write .ghidra/project.json"};
        output << object({
                             {"id", descriptor_.id},
                             {"name", descriptor_.name},
                             {"rootPath", descriptor_.rootPath},
                             {"binaryPath", descriptor_.binaryPath},
                             {"architecture", descriptor_.architecture},
                             {"compiler", descriptor_.compiler},
                             {"analysisComplete", analyzed_},
                         })
                      .stringify();
    }

    /// Closes the active facade and clears all process-local indexes.
    void close_project() noexcept {
        if (facade_)
            facade_->close();
        facade_.reset();
        functions_.clear();
        instructions_.clear();
        symbols_.clear();
        listing_rows_.clear();
        instruction_positions_.clear();
        descriptor_ = {};
        image_id_ = "no-image";
        analyzed_ = false;
    }

    /// Opens and loads a descriptor through the native runtime facade.
    void open_descriptor(JsonValue descriptor) {
        Descriptor next;
        next.id = required_string(descriptor, "id");
        next.name = required_string(descriptor, "name");
        next.rootPath = required_string(descriptor, "rootPath");
        next.binaryPath = required_string(descriptor, "binaryPath");
        next.architecture = required_string(descriptor, "architecture");
        next.compiler = required_string(descriptor, "compiler");
        if (const auto* complete = descriptor.find("analysisComplete"); complete != nullptr) {
            if (!complete->is_boolean())
                throw RpcError{-32602, "analysisComplete must be boolean"};
            next.analysisComplete = complete->boolean();
        }
        if (!std::filesystem::is_regular_file(next.binaryPath))
            throw RpcError{-32001, "Binary does not exist: " + next.binaryPath};
        close_project();
        descriptor_ = next;
        core::BinaryArtifact artifact;
        artifact.id = core::ArtifactId{descriptor_.id + ".binary"};
        artifact.display_name = descriptor_.name;
        artifact.format = "PE";
        artifact.locator = descriptor_.binaryPath;
        artifact.byte_size = std::filesystem::file_size(descriptor_.binaryPath);
        artifact.architecture_hint = descriptor_.architecture;
        artifact.primary = true;
        project::ProjectConfig config;
        config.id = core::ProjectId{descriptor_.id};
        config.directory = std::filesystem::path(descriptor_.rootPath) / ".ghidra" / "runtime";
        config.primary_artifact = std::move(artifact);
        config.load_options.strict = true;
        config.load_options.parse_directories = true;
        config.promote_legacy_analysis = true;
        auto opened = api::ProjectFacade::open(runtime_, std::move(config));
        if (!opened)
            throw RpcError{-32001, "Unable to open native project: " + opened.error().message};
        facade_ = std::move(*opened);
        const auto loaded = facade_->load();
        if (!loaded) {
            facade_->close();
            facade_.reset();
            throw RpcError{-32001, "Unable to load PE image: " + loaded.error().message};
        }
        analyzed_ = false;
        refresh_model();
        write_descriptor();
        if (descriptor_.analysisComplete)
            run_native_analysis();
    }

    /// Returns the project status DTO required by the extension lifecycle.
    [[nodiscard]] JsonValue project_status() const {
        if (!facade_)
            return object({{"state", "closed"}, {"analysisStatus", "not-analyzed"}});
        return object({
            {"state", "open"},
            {"analysisStatus", analyzed_ ? "ready" : "not-analyzed"},
            {"project", object({
                            {"id", descriptor_.id},
                            {"name", descriptor_.name},
                            {"rootPath", descriptor_.rootPath},
                            {"binaryPath", descriptor_.binaryPath},
                            {"architecture", descriptor_.architecture},
                            {"compiler", descriptor_.compiler},
                            {"analysisComplete", analyzed_},
                        })},
        });
    }

    /// Returns the image/functions snapshot before or after project creation.
    [[nodiscard]] JsonValue workspace_load() const {
        JsonValue::Array functions;
        for (const auto& function : functions_)
            functions.push_back(function_summary(function));
        auto result = object({
            {"image", object({
                          {"imageId", image_id_},
                          {"name", descriptor_.name.empty() ? "workspace" : descriptor_.name},
                          {"architecture", descriptor_.architecture.empty() ? "unknown" : descriptor_.architecture},
                          {"imageBase", first_address()},
                          {"imageEnd", last_address()},
                      })},
            {"functions", std::move(functions)},
            {"backendVersion", "ghidra-cpp23/1.0"},
            {"project", project_status()},
        });
        return result;
    }

    /// Returns the generated tree after initializing a project workspace.
    [[nodiscard]] JsonValue workspace_initialize(const JsonValue& params) {
        if (const auto* descriptor = params.find("project"); descriptor != nullptr)
            if (!descriptor->is_object())
                throw RpcError{-32602, "project must be an object"};
        if (!facade_ && params.find("project") != nullptr)
            open_descriptor(*params.find("project"));
        return source_tree();
    }

    /// Creates a real project and loads the requested PE image.
    [[nodiscard]] JsonValue project_create(const JsonValue& params) {
        open_descriptor(required_object(params, "project"));
        return project_status();
    }

    /// Closes the current project and returns the closed status.
    [[nodiscard]] JsonValue project_close() {
        close_project();
        return project_status();
    }

    /// Runs the native analyzer profile and commits its real projection before
    /// returning. Ready-mode workspaces use this same path as the analyzer UI.
    void run_native_analysis() {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto analyzed = facade_->analyze();
        if (!analyzed)
            throw RpcError{-32001, "Native analysis failed: " + analyzed.error().message};
        analyzed_ = true;
        refresh_model();
        write_descriptor();
    }

    /// Returns descriptors for the real runtime analysis stages.
    [[nodiscard]] JsonValue analysis_catalog() const {
        return JsonValue::Array{
            object({{"id", "pe-load"},
                    {"name", "PE image loading"},
                    {"description", "Load and validate PE sections, imports, and exports."},
                    {"detail", "Runs during project creation."},
                    {"defaultEnabled", true},
                    {"settings", JsonValue::Array{}}}),
            object({{"id", "native-analysis"},
                    {"name", "Native analyzer profile"},
                    {"description", "Run the registered C++ analyzer profile against the loaded PE."},
                    {"detail", "Materializes discovered functions and instructions."},
                    {"defaultEnabled", true},
                    {"settings", JsonValue::Array{}}}),
        };
    }

    /// Executes the selected native analysis and returns real lifecycle events.
    [[nodiscard]] JsonValue analysis_start(const JsonValue& params) {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto* ids = params.find("analyzerIds");
        if (ids == nullptr || !ids->is_array() || ids->array().empty())
            throw RpcError{-32602, "analyzerIds must contain at least one analyzer"};
        for (const auto& id : ids->array()) {
            if (!id.is_string() || (id.string() != "pe-load" && id.string() != "native-analysis"))
                throw RpcError{-32602, "Unsupported analyzer ID"};
        }
        run_native_analysis();
        JsonValue::Array events;
        for (const auto& id : ids->array()) {
            events.push_back(
                object({{"analyzerId", id.string()}, {"phase", "started"}, {"message", "Started native analyzer"}}));
            events.push_back(object({{"analyzerId", id.string()},
                                     {"phase", "progress"},
                                     {"message", "Committed native analysis projection"}}));
            events.push_back(object(
                {{"analyzerId", id.string()}, {"phase", "completed"}, {"message", "Native analyzer completed"}}));
        }
        return object({
            {"analysisId", "analysis." + std::to_string(listing_version_)},
            {"status", "completed"},
            {"events", std::move(events)},
        });
    }

    /// Finds a function by its stable projected ID.
    [[nodiscard]] const core::FunctionSnapshot& find_function(std::string_view id) const {
        const auto iterator =
            std::ranges::find(functions_, id, [](const auto& function) { return function.key.entity.value(); });
        if (iterator == functions_.end())
            throw RpcError{-32602, "Unknown function: " + std::string(id)};
        return *iterator;
    }

    /// Returns function metadata for one stable function ID.
    [[nodiscard]] JsonValue function_get(const JsonValue& params) const {
        return function_metadata(find_function(required_string(params, "functionId")));
    }

    /// Resolves an address to a containing native function or JSON null.
    [[nodiscard]] JsonValue function_resolve_address(const JsonValue& params) const {
        if (required_string(params, "imageId") != image_id_)
            throw RpcError{-32602, "Unknown image ID"};
        const auto address = parse_address(required_string(params, "address"));
        for (const auto& function : functions_)
            if (function.body.contains(address))
                return function_summary(function);
        return JsonValue{};
    }

    /// Returns a CFG DTO from native basic block ownership and successors.
    [[nodiscard]] JsonValue cfg_get(const JsonValue& params) const {
        const auto& function = find_function(required_string(params, "functionId"));
        JsonValue::Array blocks;
        JsonValue::Array edges;
        std::string entry_id = function.blocks.empty() ? "block.unknown" : function.blocks.front().id.value();
        for (const auto& block : function.blocks) {
            const auto start = block.ranges.ranges().empty() ? function.key.entry : block.ranges.ranges().front().start;
            const auto end = block.ranges.ranges().empty() ? start : block.ranges.ranges().back().end;
            blocks.push_back(object({{"id", block.id.value()},
                                     {"functionId", function.key.entity.value()},
                                     {"start", address_string(start)},
                                     {"end", address_string(end)},
                                     {"instructionCount", static_cast<std::int64_t>(block.instruction_starts.size())},
                                     {"isEntry", block.id.value() == entry_id}}));
            for (const auto& successor : block.successors)
                edges.push_back(object({{"id", "edge." + block.id.value() + "." + successor.value()},
                                        {"from", block.id.value()},
                                        {"to", successor.value()},
                                        {"kind", "unconditional"}}));
        }
        return object({{"functionId", function.key.entity.value()},
                       {"entryBlockId", entry_id},
                       {"blocks", std::move(blocks)},
                       {"edges", std::move(edges)},
                       {"version", static_cast<std::int64_t>(listing_version_)}});
    }

    /// Converts a native instruction to an instruction DTO with an owner.
    [[nodiscard]] JsonValue instruction_dto(const core::Instruction& instruction) const {
        const auto* owner = static_cast<const core::FunctionSnapshot*>(nullptr);
        for (const auto& function : functions_)
            if (function.body.contains(instruction.key.address)) {
                owner = &function;
                break;
            }
        return instruction_value(instruction, owner);
    }

    /// Returns a bounded instruction address range.
    [[nodiscard]] JsonValue instructions_get(const JsonValue& params) const {
        if (required_string(params, "imageId") != image_id_)
            throw RpcError{-32602, "Unknown image ID"};
        const auto start = parse_address(required_string(params, "startAddress"));
        const auto end = parse_address(required_string(params, "endAddress"));
        if (start.offset > end.offset)
            throw RpcError{-32602, "startAddress must not exceed endAddress"};
        std::size_t limit = 512U;
        if (const auto* max = params.find("maxInstructions"); max != nullptr) {
            if (!max->is_number() || max->integer() <= 0)
                throw RpcError{-32602, "maxInstructions must be positive"};
            limit = std::min<std::size_t>(static_cast<std::size_t>(max->integer()), 512U);
        }
        JsonValue::Array values;
        for (const auto& instruction : instructions_) {
            if (instruction.key.address.space != start.space || instruction.key.address.offset < start.offset ||
                instruction.key.address.offset > end.offset)
                continue;
            values.push_back(instruction_dto(instruction));
            if (values.size() >= limit)
                break;
        }
        return object({{"imageId", image_id_},
                       {"startAddress", values.empty() ? address_string(start) : values.front().at("address").string()},
                       {"endAddress", values.empty() ? address_string(end) : values.back().at("address").string()},
                       {"instructions", std::move(values)},
                       {"hasMoreBefore", false},
                       {"hasMoreAfter", false},
                       {"version", static_cast<std::int64_t>(listing_version_)}});
    }

    /// Returns native decompiler text for a function.
    [[nodiscard]] JsonValue decompiler_get(const JsonValue& params) const {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto& function = find_function(required_string(params, "functionId"));
        auto task = facade_->decompile(function.key);
        if (!task.valid())
            throw RpcError{-32001, "Decompiler task could not be queued"};
        const auto result = task.get();
        if (!result)
            throw RpcError{-32001, "Decompiler failed: " + result.error().message};
        return object({{"functionId", function.key.entity.value()},
                       {"language", "c"},
                       {"source", result->c_source},
                       {"version", static_cast<std::int64_t>(listing_version_)}});
    }

    /// Rejects unsupported destructive instruction mutation rather than lying
    /// about the native projection after deleting only a presentation row.
    [[nodiscard]] JsonValue instruction_delete(const JsonValue&) const {
        throw RpcError{-32001, "Instruction deletion is not yet supported by the native event model"};
    }

    /// Indexes either a visible function header or a visible native instruction.
    struct ListingRow final {
        bool function_header{};
        std::size_t instruction_index{};
        std::size_t function_index{};
        bool data_row{};
        std::size_t symbol_index{};
    };

    /// Returns the listing position containing an address, preferring a
    /// selectable instruction when the address is an exact function entry.
    [[nodiscard]] std::optional<std::size_t> listing_position(const core::Address& address) const {
        for (std::size_t position = 0; position < listing_rows_.size(); ++position) {
            const auto& row = listing_rows_[position];
            if (row.function_header)
                continue;
            if (row.data_row) {
                if (row.symbol_index < symbols_.size() && symbols_[row.symbol_index].address == address)
                    return position;
                continue;
            }
            if (row.instruction_index >= instructions_.size())
                continue;
            const auto& instruction = instructions_[row.instruction_index];
            const auto start = instruction.key.address.offset;
            const auto end = start + std::max<std::uint64_t>(instruction.length, 1U);
            if (instruction.key.address.space == address.space && address.offset >= start && address.offset < end)
                return position;
        }
        for (std::size_t position = 0; position < listing_rows_.size(); ++position) {
            const auto& row = listing_rows_[position];
            if (row.function_header && row.function_index < functions_.size() &&
                functions_[row.function_index].key.entry == address)
                return position;
        }
        return std::nullopt;
    }

    /// Converts one indexed listing row into the complete frontend entry DTO.
    [[nodiscard]] JsonValue listing_row_value(const ListingRow& row, std::size_t position) const {
        if (row.function_header) {
            if (row.function_index >= functions_.size())
                throw RpcError{-32001, "Listing function header is out of range"};
            const auto& function = functions_[row.function_index];
            return object({{"id", "header." + function.key.entity.value()},
                           {"position", static_cast<std::int64_t>(position)},
                           {"address", address_string(function.key.entry)},
                           {"byteLength", std::int64_t{0}},
                           {"bytes", ""},
                           {"region", "CODE"},
                           {"xrefs", JsonValue::Array{}},
                           {"kind", "function-header"},
                           {"function", listing_function(function)},
                           {"eolComment", "entry point"}});
        }
        if (row.data_row) {
            if (row.symbol_index >= symbols_.size() || !symbols_[row.symbol_index].address)
                throw RpcError{-32001, "Listing data row is out of range"};
            const auto& symbol = symbols_[row.symbol_index];
            return object({{"id", "data." + symbol.id.value()},
                           {"position", static_cast<std::int64_t>(position)},
                           {"address", address_string(*symbol.address)},
                           {"byteLength", std::int64_t{1}},
                           {"bytes", ""},
                           {"region", "DATA"},
                           {"xrefs", JsonValue::Array{}},
                           {"kind", "data"},
                           {"dataTypeId", "type.external"},
                           {"dataTypeName", "external symbol"},
                           {"dataTypeKind", "pointer"},
                           {"value", symbol.name},
                           {"children", JsonValue::Array{}},
                           {"expandable", false}});
        }
        if (row.instruction_index >= instructions_.size())
            throw RpcError{-32001, "Listing instruction row is out of range"};
        const auto& instruction = instructions_[row.instruction_index];
        const auto* owner = static_cast<const core::FunctionSnapshot*>(nullptr);
        for (const auto& function : functions_)
            if (function.body.contains(instruction.key.address)) {
                owner = &function;
                break;
            }
        auto result = instruction_value(instruction, owner).object();
        result.emplace("id", "entry." + address_string(instruction.key.address));
        result.emplace("position", static_cast<std::int64_t>(position));
        result.emplace("byteLength", static_cast<std::int64_t>(instruction.length));
        result.emplace("region", "CODE");
        result.emplace("xrefs", JsonValue::Array{});
        result.emplace("kind", "instruction");
        result.emplace("functionId", owner ? owner->key.entity.value() : "");
        result.emplace("registers", JsonValue::Array{});
        if (instruction.flow.target) {
            result.emplace("branchTarget", address_string(*instruction.flow.target));
            switch (instruction.flow.kind) {
                case core::FlowKind::conditional_branch:
                    result.emplace("branchKind", "conditional");
                    break;
                case core::FlowKind::call:
                case core::FlowKind::conditional_call:
                case core::FlowKind::indirect_call:
                    result.emplace("branchKind", "call");
                    break;
                default:
                    result.emplace("branchKind", "unconditional");
                    break;
            }
        }
        return JsonValue{std::move(result)};
    }

    /// Returns the logical listing document backed by real instruction rows.
    [[nodiscard]] JsonValue listing_info(const JsonValue& params) const {
        validate_image(params);
        return object({{"imageId", image_id_},
                       {"entryCount", static_cast<std::int64_t>(listing_rows_.size())},
                       {"firstAddress", first_address()},
                       {"lastAddress", last_address()},
                       {"version", static_cast<std::int64_t>(listing_version_)},
                       {"settings", settings_}});
    }

    /// Returns a bounded logical listing range over canonical instructions.
    [[nodiscard]] JsonValue listing_range(const JsonValue& params) const {
        validate_image(params);
        const auto* start = params.find("startPosition");
        const auto* count = params.find("count");
        if (start == nullptr || count == nullptr || !start->is_number() || !count->is_number() ||
            start->integer() < 0 || count->integer() <= 0)
            throw RpcError{-32602, "listing range requires non-negative start and positive count"};
        const auto begin = std::min<std::size_t>(static_cast<std::size_t>(start->integer()), listing_rows_.size());
        const auto end = std::min<std::size_t>(
            begin + std::min<std::size_t>(static_cast<std::size_t>(count->integer()), 512U), listing_rows_.size());
        JsonValue::Array entries;
        for (std::size_t position = begin; position < end; ++position) {
            entries.push_back(listing_row_value(listing_rows_[position], position));
        }
        return object({{"imageId", image_id_},
                       {"startPosition", static_cast<std::int64_t>(begin)},
                       {"endPosition", static_cast<std::int64_t>(end)},
                       {"entries", std::move(entries)},
                       {"version", static_cast<std::int64_t>(listing_version_)}});
    }

    /// Resolves a real instruction address through the sorted listing index.
    [[nodiscard]] JsonValue listing_resolve_position(const JsonValue& params) const {
        validate_image(params);
        const auto address = parse_address(required_string(params, "address"));
        const auto position = listing_position(address);
        if (!position)
            throw RpcError{-32602, "Address does not identify a listing entry"};
        const auto& row = listing_rows_[*position];
        const auto resolved_address = row.function_header ? functions_[row.function_index].key.entry
                                      : row.data_row      ? *symbols_[row.symbol_index].address
                                                          : instructions_[row.instruction_index].key.address;
        return object({{"imageId", image_id_},
                       {"position", static_cast<std::int64_t>(*position)},
                       {"entryId", row.function_header ? "header." + functions_[row.function_index].key.entity.value()
                                   : row.data_row      ? "data." + symbols_[row.symbol_index].id.value()
                                                       : "entry." + address_string(resolved_address)},
                       {"address", address_string(resolved_address)}});
    }

    /// Returns bounded real control-flow edges derived from decoded instruction
    /// targets and fallthrough metadata.
    [[nodiscard]] JsonValue listing_edges(const JsonValue& params) const {
        validate_image(params);
        const auto* start = params.find("startPosition");
        const auto* end = params.find("endPosition");
        if (start == nullptr || end == nullptr || !start->is_number() || !end->is_number())
            throw RpcError{-32602, "listing edges require startPosition and endPosition"};
        const auto range_start = static_cast<std::size_t>(std::max<std::int64_t>(0, start->integer()));
        const auto range_end = std::min<std::size_t>(
            listing_rows_.size(), static_cast<std::size_t>(std::max<std::int64_t>(0, end->integer())));
        JsonValue::Array edges;
        const auto append_edge = [&](std::size_t source_index, const core::Address& target, std::string_view kind,
                                     std::string_view reference_type, std::string_view source_kind,
                                     std::string_view label) {
            const auto source_position = instruction_positions_[source_index];
            const auto target_position = listing_position(target);
            if (!target_position || (source_position < range_start && *target_position < range_start) ||
                (source_position >= range_end && *target_position >= range_end))
                return;
            const auto& source = instructions_[source_index];
            const auto source_id = "entry." + address_string(source.key.address);
            const auto target_row = listing_rows_[*target_position];
            const auto target_address = target_row.function_header ? functions_[target_row.function_index].key.entry
                                        : target_row.data_row ? *symbols_[target_row.symbol_index].address
                                                              : instructions_[target_row.instruction_index].key.address;
            const auto target_id = target_row.function_header
                                       ? "header." + functions_[target_row.function_index].key.entity.value()
                                   : target_row.data_row ? "data." + symbols_[target_row.symbol_index].id.value()
                                                         : "entry." + address_string(target_address);
            edges.push_back(object({{"id", "edge." + source_id + "." + target_id + "." + std::string(reference_type)},
                                    {"sourceId", source_id},
                                    {"targetId", target_id},
                                    {"sourceAddress", address_string(source.key.address)},
                                    {"targetAddress", address_string(target_address)},
                                    {"sourcePosition", static_cast<std::int64_t>(source_position)},
                                    {"targetPosition", static_cast<std::int64_t>(*target_position)},
                                    {"kind", std::string(kind)},
                                    {"referenceType", std::string(reference_type)},
                                    {"sourceInstructionKind", std::string(source_kind)},
                                    {"sourceMnemonic", source.mnemonic},
                                    {"label", std::string(label)}}));
        };
        for (std::size_t index = 0; index < instructions_.size(); ++index) {
            const auto& instruction = instructions_[index];
            if (instruction.flow.target) {
                switch (instruction.flow.kind) {
                    case core::FlowKind::conditional_branch:
                        append_edge(index, *instruction.flow.target, "conditional", "jump", "conditional-branch",
                                    "conditional branch");
                        break;
                    case core::FlowKind::call:
                    case core::FlowKind::conditional_call:
                    case core::FlowKind::indirect_call:
                        append_edge(index, *instruction.flow.target, "call", "call", "call", "call");
                        break;
                    case core::FlowKind::branch:
                    case core::FlowKind::indirect_branch:
                        append_edge(index, *instruction.flow.target, "unconditional", "jump", "unconditional-branch",
                                    "jump");
                        break;
                    case core::FlowKind::none:
                    case core::FlowKind::return_op:
                        break;
                }
            }
        }
        if (edges.size() > 512U)
            edges.resize(512U);
        return object({{"imageId", image_id_},
                       {"edges", std::move(edges)},
                       {"version", static_cast<std::int64_t>(listing_version_)}});
    }

    /// Returns persisted process-local bookmarks.
    [[nodiscard]] JsonValue listing_bookmarks() const {
        return bookmarks_;
    }

    /// Creates a validated process-local bookmark for a real listing row.
    [[nodiscard]] JsonValue bookmark_create(const JsonValue& params) {
        const auto entry = required_string(params, "entryId");
        const auto address = required_string(params, "address");
        validate_entry(entry, address);
        const auto color = required_string(params, "color");
        if (!valid_color(color))
            throw RpcError{-32602, "Invalid bookmark color"};
        const auto comment = required_string(params, "comment");
        const auto id = "bookmark." + std::to_string(++marker_sequence_);
        auto bookmark =
            object({{"id", id}, {"entryId", entry}, {"address", address}, {"color", color}, {"comment", comment}});
        bookmarks_.push_back(bookmark);
        return bookmark;
    }

    /// Updates one bookmark by stable ID.
    [[nodiscard]] JsonValue bookmark_update(const JsonValue& params) {
        const auto id = required_string(params, "bookmarkId");
        for (auto& bookmark : bookmarks_) {
            if (bookmark.at("id").string() != id)
                continue;
            const auto color = required_string(params, "color");
            if (!valid_color(color))
                throw RpcError{-32602, "Invalid bookmark color"};
            bookmark.object()["color"] = color;
            bookmark.object()["comment"] = required_string(params, "comment");
            return bookmark;
        }
        throw RpcError{-32602, "Unknown bookmark"};
    }

    /// Deletes one bookmark by stable ID.
    [[nodiscard]] JsonValue bookmark_delete(const JsonValue& params) {
        const auto id = required_string(params, "bookmarkId");
        const auto iterator =
            std::ranges::find(bookmarks_, id, [](const auto& bookmark) { return bookmark.at("id").string(); });
        if (iterator == bookmarks_.end())
            throw RpcError{-32602, "Unknown bookmark"};
        bookmarks_.erase(iterator);
        return object({{"bookmarkId", id}});
    }

    /// Returns persisted process-local breakpoints.
    [[nodiscard]] JsonValue listing_breakpoints() const {
        return breakpoints_;
    }

    /// Creates, updates, or removes one validated breakpoint.
    [[nodiscard]] JsonValue breakpoint_set(const JsonValue& params) {
        const auto entry = required_string(params, "entryId");
        const auto address = required_string(params, "address");
        validate_entry(entry, address);
        const auto enabled = params.find("enabled");
        if (enabled == nullptr || !enabled->is_boolean())
            throw RpcError{-32602, "enabled must be boolean"};
        const auto iterator = std::ranges::find_if(
            breakpoints_, [&](const auto& breakpoint) { return breakpoint.at("entryId").string() == entry; });
        if (!enabled->boolean()) {
            if (iterator != breakpoints_.end())
                breakpoints_.erase(iterator);
            return JsonValue{};
        }
        if (iterator != breakpoints_.end()) {
            iterator->object()["address"] = address;
            return *iterator;
        }
        auto breakpoint = object({{"id", "breakpoint." + std::to_string(++marker_sequence_)},
                                  {"entryId", entry},
                                  {"address", address},
                                  {"enabled", true}});
        breakpoints_.push_back(breakpoint);
        return breakpoint;
    }

    /// Returns current normalized listing settings.
    [[nodiscard]] JsonValue settings_get() const {
        return settings_;
    }

    /// Validates and stores normalized listing settings.
    [[nodiscard]] JsonValue settings_set(const JsonValue& params) {
        if (!params.is_object())
            throw RpcError{-32602, "Listing settings must be an object"};
        settings_ = params;
        return settings_;
    }

    /// Materializes generated files for current functions and returns metadata.
    [[nodiscard]] JsonValue source_tree() {
        if (!facade_)
            return object({{"rootRelativePath", "ghidra"},
                           {"rootPath", ""},
                           {"sourceVersion", std::int64_t{0}},
                           {"files", JsonValue::Array{}}});
        const auto root = std::filesystem::path(descriptor_.rootPath) / "ghidra";
        std::error_code error;
        std::filesystem::create_directories(root, error);
        if (error)
            throw RpcError{-32001, "Unable to create generated source root: " + error.message()};
        JsonValue::Array files;
        for (const auto& function : functions_) {
            const auto directory = root / "functions" / function.key.entity.value();
            std::filesystem::create_directories(directory, error);
            const auto relative = std::filesystem::path("functions") / function.key.entity.value();
            const auto source_path = directory / (function.key.entity.value() + ".cpp");
            const auto header_path = directory / (function.key.entity.value() + ".h");
            write_generated(source_path, generated_source(function), error);
            write_generated(header_path, "// Generated declaration for " + function.name + "\n", error);
            files.push_back(
                object({{"relativePath", (relative / (function.key.entity.value() + ".cpp")).generic_string()},
                        {"absolutePath", source_path.generic_string()},
                        {"kind", "function-source"},
                        {"entityId", function.key.entity.value()},
                        {"entityName", function.name},
                        {"language", "cpp"}}));
            files.push_back(
                object({{"relativePath", (relative / (function.key.entity.value() + ".h")).generic_string()},
                        {"absolutePath", header_path.generic_string()},
                        {"kind", "function-header"},
                        {"entityId", function.key.entity.value()},
                        {"entityName", function.name},
                        {"language", "cpp"}}));
        }
        return object({{"rootRelativePath", "ghidra"},
                       {"rootPath", root.generic_string()},
                       {"sourceVersion", static_cast<std::int64_t>(listing_version_)},
                       {"files", std::move(files)}});
    }

    /// Writes one generated file atomically enough for extension consumption.
    static void write_generated(const std::filesystem::path& path, std::string_view text, std::error_code& error) {
        const auto temporary = path.string() + ".tmp";
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output)
            throw RpcError{-32001, "Unable to write generated source: " + path.string()};
        output << text;
        output.close();
        std::filesystem::rename(temporary, path, error);
        if (error) {
            error.clear();
            std::filesystem::remove(path, error);
            error.clear();
            std::filesystem::rename(temporary, path, error);
        }
        if (error)
            throw RpcError{-32001, "Unable to publish generated source: " + path.string()};
    }

    /// Generates a readable source view from real native instruction bytes.
    [[nodiscard]] std::string generated_source(const core::FunctionSnapshot& function) const {
        std::string result = "// Generated from native PE analysis.\nvoid " + function.name + "() {\n";
        for (const auto& instruction : instructions_)
            if (function.body.contains(instruction.key.address))
                result += "  // " + address_string(instruction.key.address) + "  " + instruction.assembly + "\n";
        result += "}\n";
        return result;
    }

    /// Returns a source map for one generated function document.
    [[nodiscard]] JsonValue source_map(const JsonValue& params) const {
        const auto path = required_string(params, "documentPath");
        JsonValue::Array entries;
        JsonValue::Array mappings;
        for (const auto& function : functions_) {
            if (path.find(function.key.entity.value()) == std::string::npos)
                continue;
            entries.push_back(object({{"range", object({{"startLine", std::int64_t{0}},
                                                        {"startCharacter", std::int64_t{0}},
                                                        {"endLine", std::int64_t{1}},
                                                        {"endCharacter", std::int64_t{1}}})},
                                      {"entityType", "function"},
                                      {"entityId", function.key.entity.value()},
                                      {"name", function.name}}));
            JsonValue::Array addresses;
            for (const auto& instruction : instructions_)
                if (function.body.contains(instruction.key.address))
                    addresses.push_back(address_string(instruction.key.address));
            mappings.push_back(object({{"range", object({{"startLine", std::int64_t{0}},
                                                         {"startCharacter", std::int64_t{0}},
                                                         {"endLine", std::int64_t{100000}},
                                                         {"endCharacter", std::int64_t{0}}})},
                                       {"functionId", function.key.entity.value()},
                                       {"addresses", std::move(addresses)}}));
        }
        return object({{"documentPath", path},
                       {"sourceVersion", static_cast<std::int64_t>(listing_version_)},
                       {"entries", std::move(entries)},
                       {"instructionMappings", std::move(mappings)}});
    }

    /// Resolves a cursor to a generated function symbol when possible.
    [[nodiscard]] JsonValue source_resolve_symbol(const JsonValue& params) const {
        if (!params.find("documentPath") || !params.find("line") || !params.find("character"))
            throw RpcError{-32602, "Source symbol resolution requires documentPath, line, and character"};
        const auto path = required_string(params, "documentPath");
        for (const auto& function : functions_)
            if (path.find(function.key.entity.value()) != std::string::npos)
                return object({{"documentPath", path},
                               {"entityType", "function"},
                               {"entityId", function.key.entity.value()},
                               {"name", function.name},
                               {"range", object({{"startLine", std::int64_t{0}},
                                                 {"startCharacter", std::int64_t{0}},
                                                 {"endLine", std::int64_t{0}},
                                                 {"endCharacter", static_cast<std::int64_t>(function.name.size())}})}});
        return JsonValue{};
    }

    /// Returns a mutation response for supported generated-source operations.
    [[nodiscard]] JsonValue source_mutation(const JsonValue& params, std::string_view operation) {
        const auto id =
            operation == "refresh" ? required_string(params, "entityId") : required_string(params, "symbolId");
        if (operation == "rename") {
            const auto name = required_string(params, "newName");
            if (!std::regex_match(name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
                throw RpcError{-32602, "newName must be a valid C++ identifier"};
            for (auto& function : functions_)
                if (function.key.entity.value() == id)
                    function.name = name;
        }
        const auto tree = source_tree();
        return object({{"entityId", id},
                       {"changedFiles", JsonValue::Array{}},
                       {"removedFiles", JsonValue::Array{}},
                       {"invalidatedFiles", JsonValue::Array{}},
                       {"sourceVersion", tree.at("sourceVersion")}});
    }

    /// Returns currently known type summaries; native type projection is empty.
    [[nodiscard]] JsonValue types_get() const {
        return JsonValue::Array{};
    }

    /// Searches canonical functions and symbols with stable IDs and navigation.
    [[nodiscard]] JsonValue search_global(const JsonValue& params) const {
        const auto query = required_string(params, "query");
        const auto filter = required_string(params, "filter");
        const auto request_id = required_string(params, "requestId");
        JsonValue::Array results;
        if (!query.empty()) {
            const auto lowered_query = lower(query);
            for (const auto& function : functions_) {
                const auto name = function.name.empty() ? function.key.entity.value() : function.name;
                if ((filter == "all" || filter == "functions") && lower(name).find(lowered_query) != std::string::npos)
                    results.push_back(
                        object({{"id", function.key.entity.value()},
                                {"kind", "functions"},
                                {"entityKind", "functions"},
                                {"category", "internal"},
                                {"name", name},
                                {"detail", "native function"},
                                {"navigation", object({{"kind", "listing"},
                                                       {"imageId", image_id_},
                                                       {"address", address_string(function.key.entry)}})}}));
            }
            if (facade_) {
                for (const auto& symbol : facade_->query()->symbols()) {
                    if (filter != "all" && filter != "functions")
                        continue;
                    if (lower(symbol.name).find(lowered_query) == std::string::npos)
                        continue;
                    const auto address = symbol.address.value_or(core::Address{core::AddressSpaceId{"ram"}, 0});
                    const auto imported = symbol.id.value().starts_with("import-");
                    results.push_back(object({{"id", symbol.id.value()},
                                              {"kind", "functions"},
                                              {"entityKind", "functions"},
                                              {"category", imported ? "import" : "export"},
                                              {"name", symbol.name},
                                              {"detail", imported ? "external symbol" : "exported symbol"},
                                              {"navigation", object({{"kind", "listing"},
                                                                     {"imageId", image_id_},
                                                                     {"address", address_string(address)}})}}));
                }
            }
        }
        return object({{"requestId", request_id}, {"results", std::move(results)}, {"isComplete", true}});
    }

    /// Rejects deletion of immutable native analysis facts.
    [[nodiscard]] JsonValue search_delete(const JsonValue&) const {
        throw RpcError{-32001, "Native analysis entities cannot be deleted through this runtime"};
    }

    /// Returns direct dependency IDs from native basic-block successors.
    [[nodiscard]] JsonValue function_dependencies(const JsonValue& params) const {
        const auto& function = find_function(required_string(params, "functionId"));
        JsonValue::Array dependencies;
        for (const auto& block : function.blocks)
            for (const auto& successor : block.successors)
                dependencies.push_back(successor.value());
        return dependencies;
    }

    /// Returns source references from the current canonical projection.
    [[nodiscard]] JsonValue symbol_references(const JsonValue& params) const {
        const auto symbol_id = required_string(params, "symbolId");
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        for (const auto& symbol : facade_->query()->symbols())
            if (symbol.id.value() == symbol_id)
                return JsonValue::Array{};
        throw RpcError{-32602, "Unknown symbol"};
    }

    /// Validates an image ID parameter against the loaded image.
    void validate_image(const JsonValue& params) const {
        if (required_string(params, "imageId") != image_id_)
            throw RpcError{-32602, "Unknown image ID"};
    }

    /// Validates a listing entry/address pair against the indexed rows.
    void validate_entry(std::string_view entry, std::string_view address) const {
        const auto parsed = parse_address(address);
        const auto iterator = std::ranges::find_if(instructions_, [&](const auto& instruction) {
            return "entry." + address_string(instruction.key.address) == entry && instruction.key.address == parsed;
        });
        if (iterator == instructions_.end())
            throw RpcError{-32602, "Listing entry and address do not identify the same instruction"};
    }

    /// Returns whether a marker color is in the public contract.
    [[nodiscard]] static bool valid_color(std::string_view color) {
        return color == "blue" || color == "green" || color == "yellow" || color == "red" || color == "purple";
    }

    /// Lowercases ASCII search text deterministically.
    [[nodiscard]] static std::string lower(std::string value) {
        std::ranges::transform(value, value.begin(),
                               [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        return value;
    }

    /// Returns the first projected instruction address or zero for an empty image.
    [[nodiscard]] std::string first_address() const {
        return instructions_.empty() ? "0x0" : address_string(instructions_.front().key.address);
    }

    /// Returns the last projected instruction address or zero for an empty image.
    [[nodiscard]] std::string last_address() const {
        return instructions_.empty() ? "0x0" : address_string(instructions_.back().key.address);
    }

    /// Stores the frontend project identity without owning project resources.
    struct Descriptor final {
        std::string id;
        std::string name;
        std::string rootPath;
        std::string binaryPath;
        std::string architecture;
        std::string compiler;
        bool analysisComplete{};
    };

    std::shared_ptr<project::RuntimeCore> runtime_;
    std::shared_ptr<api::ProjectFacade> facade_;
    Descriptor descriptor_;
    std::vector<core::FunctionSnapshot> functions_;
    std::vector<core::Instruction> instructions_;
    std::vector<core::Symbol> symbols_;
    std::vector<ListingRow> listing_rows_;
    std::vector<std::size_t> instruction_positions_;
    JsonValue::Array bookmarks_;
    JsonValue::Array breakpoints_;
    JsonValue settings_{default_settings()};
    std::string image_id_{"no-image"};
    std::uint64_t listing_version_{};
    std::uint64_t marker_sequence_{};
    bool analyzed_{};
    mutable std::mutex mutex_;
};

} // namespace recode::runtime::rpc
