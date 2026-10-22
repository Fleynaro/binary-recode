// Module purpose: This module verifies that GZF source selection rejects malformed containers before invoking Ghidra
// and accepts the checked-in packed Program used by migration integration coverage.
module;

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

export module recode.services.migrators.ghidra.gzf.tests;

import recode.services.migrators.ghidra.gzf.archive_reader;
import recode.services.migrators.ghidra.gzf.chained_buffer_reader;
import recode.services.migrators.ghidra.gzf.database_reader;
import recode.services.migrators.ghidra.gzf.entity_extractor;
import recode.services.migrators.ghidra.gzf.packed_item_reader;
import recode.core.contracts.migration;
import std;

namespace recode::services::migrators::ghidra::gzf::tests {

namespace gzf = recode::services::migrators::ghidra::gzf;

/// Extracts a single decoded schema field for test-side checks of Ghidra's stored-record joins.
/// @param fields_json JSON array emitted by the native record reader for one source row.
/// @param field_name Persisted field name as defined by the row's MasterTable schema.
/// @return Scalar field value, null for a sparse value, or an empty JSON value when the field is absent.
[[nodiscard]] nlohmann::json field_value(std::string_view fields_json, std::string_view field_name) {
    const auto fields = nlohmann::json::parse(fields_json, nullptr, false);
    if (!fields.is_array())
        return nullptr;
    for (const auto& field : fields) {
        if (field.value("name", std::string{}) != field_name)
            continue;
        const auto value = field.value("value", nlohmann::json{});
        return value.is_array() && !value.empty() ? value.front() : value;
    }
    return nullptr;
}

/// Owns isolated temporary GZF fixtures so malformed-input checks never edit the checked-in archive.
class GzfArchiveReaderTest : public ::testing::Test {
protected:
    /// Owns one unique output file and removes it even when a fatal test assertion exits early.
    class TemporaryFile final {
    public:
        /// Retains a new test-owned output path.
        /// @param path Unique path that this test may create and remove.
        explicit TemporaryFile(std::filesystem::path path) : path_(std::move(path)) {}

        /// Removes only this fixture's output so test failures do not leave temporary database files behind.
        ~TemporaryFile() {
            std::error_code error;
            std::filesystem::remove(path_, error);
        }

        /// Returns the owned path passed to native GZF extraction.
        /// @return Unique temporary `.gbf` destination.
        [[nodiscard]] const std::filesystem::path& path() const noexcept {
            return path_;
        }

    private:
        /// Unique test-created path removed at fixture scope exit.
        std::filesystem::path path_;
    };

    /// Creates a unique test-owned file path under the operating-system temporary directory.
    /// @param suffix Filename suffix that selects the intended format-validation branch.
    /// @return A path that does not exist yet and is owned by this fixture.
    [[nodiscard]] std::filesystem::path temporary_path(std::string_view suffix) const {
        const auto id = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        return std::filesystem::temp_directory_path() / ("recode-gzf-" + id + std::string{suffix});
    }
};

/// Rewrites one row as an indirect DBRecord and checks BufferSubMemoryBlock reads the same chained logical bytes.
TEST_F(GzfArchiveReaderTest, ReadsIndirectLongKeyRecordsThroughChainedBuffers) {
    const TemporaryFile database{temporary_path("-indirect-record.gbf")};
    const auto unpacked = gzf::GzfPackedItemReader::extract_database_file(GZF_TEST_FIXTURE_PATH, database.path());
    ASSERT_TRUE(unpacked.has_value()) << (unpacked ? "" : unpacked.error().message);
    const auto catalog = gzf::GzfDatabaseReader::read_table_catalog(database.path());
    ASSERT_TRUE(catalog.has_value()) << (catalog ? "" : catalog.error().message);
    const auto original_layout = gzf::GzfPackedItemReader::inspect_buffer_file(database.path());
    ASSERT_TRUE(original_layout.has_value()) << (original_layout ? "" : original_layout.error().message);

    // The synthetic leaf and DBBuffer use Ghidra's network-order integer encoding.
    const auto read_u32 = [](std::span<const unsigned char> bytes) {
        return (static_cast<std::uint32_t>(bytes[0]) << 24U) | (static_cast<std::uint32_t>(bytes[1]) << 16U) |
               (static_cast<std::uint32_t>(bytes[2]) << 8U) | static_cast<std::uint32_t>(bytes[3]);
    };
    const auto write_u32 = [](std::span<unsigned char> bytes, std::uint32_t value) {
        bytes[0] = static_cast<unsigned char>(value >> 24U);
        bytes[1] = static_cast<unsigned char>(value >> 16U);
        bytes[2] = static_cast<unsigned char>(value >> 8U);
        bytes[3] = static_cast<unsigned char>(value);
    };

    std::optional<gzf::GzfTableDescriptor> selected_table;
    std::optional<gzf::GzfDatabaseRecord> expected_record;
    std::vector<unsigned char> leaf_node;
    std::size_t record_offset{};
    for (const auto& table : *catalog) {
        // Select a primary long-key table whose whole tree is one leaf so the fixture mutation stays minimal.
        if (table.indexed_column != -1 || table.key_type != 3U || table.record_count == 0U ||
            table.root_buffer_id < 0)
            continue;
        const auto rows = gzf::GzfDatabaseReader::read_table_records(database.path(), table);
        ASSERT_TRUE(rows.has_value()) << table.name << ": " << (rows ? "" : rows.error().message);
        if (rows->empty())
            continue;

        std::ifstream input{database.path(), std::ios::binary};
        ASSERT_TRUE(input.good());
        const auto block_offset =
            (static_cast<std::uint64_t>(table.root_buffer_id) + 1U) * original_layout->block_size;
        input.seekg(static_cast<std::streamoff>(block_offset + 5U), std::ios::beg);
        std::vector<unsigned char> candidate(original_layout->block_size - 5U);
        input.read(reinterpret_cast<char*>(candidate.data()), static_cast<std::streamsize>(candidate.size()));
        ASSERT_EQ(input.gcount(), static_cast<std::streamsize>(candidate.size()));
        if (candidate[0] != 1U || read_u32(std::span{candidate}.subspan(1U, 4U)) == 0U)
            continue;

        constexpr std::size_t leaf_header_size{13U};
        constexpr std::size_t entry_size{13U};
        constexpr std::size_t record_offset_in_entry{8U};
        constexpr std::size_t indirect_flag_in_entry{12U};
        const auto entry = leaf_header_size;
        const auto encoded_offset = std::bit_cast<std::int32_t>(read_u32(
            std::span{candidate}.subspan(entry + record_offset_in_entry, sizeof(std::int32_t))));
        if (candidate[entry + indirect_flag_in_entry] != 0U || encoded_offset < 0 ||
            static_cast<std::size_t>(encoded_offset) >= candidate.size())
            continue;
        const auto payload_offset = static_cast<std::size_t>(encoded_offset);
        const auto payload_size = candidate.size() - payload_offset;
        const auto one_page_payload_limit = original_layout->block_size - 5U - 5U;
        if (payload_size == 0U || payload_size > one_page_payload_limit)
            continue;

        selected_table = table;
        expected_record = rows->front();
        leaf_node = std::move(candidate);
        record_offset = payload_offset;
        break;
    }
    ASSERT_TRUE(selected_table.has_value()) << "The checked-in fixture must contain a single-page long-key leaf row";
    ASSERT_TRUE(expected_record.has_value());
    ASSERT_FALSE(leaf_node.empty());

    const auto indirect_buffer_id = static_cast<std::uint32_t>(original_layout->buffer_count);
    ASSERT_LE(indirect_buffer_id, static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()));
    std::vector<unsigned char> chained_node(original_layout->block_size - 5U);
    chained_node[0] = 9U;
    const auto serialized_record = std::span<const unsigned char>{leaf_node}.subspan(record_offset);
    write_u32(std::span{chained_node}.subspan(1U, sizeof(std::uint32_t)),
              static_cast<std::uint32_t>(serialized_record.size()));
    std::copy(serialized_record.begin(), serialized_record.end(), chained_node.begin() + 5);
    std::array<unsigned char, 5U> buffer_prefix{};
    write_u32(std::span{buffer_prefix}.subspan(1U), indirect_buffer_id);

    // Append one allocated Data node; the record leaf will then point to its DBBuffer ID.
    {
        std::ofstream append{database.path(), std::ios::binary | std::ios::app};
        ASSERT_TRUE(append.good());
        append.write(reinterpret_cast<const char*>(buffer_prefix.data()),
                     static_cast<std::streamsize>(buffer_prefix.size()));
        append.write(reinterpret_cast<const char*>(chained_node.data()),
                     static_cast<std::streamsize>(chained_node.size()));
        append.close();
        ASSERT_TRUE(append.good());
    }
    const auto full_buffer = gzf::GzfChainedBufferReader::read_database_buffer(
        database.path(), static_cast<std::int32_t>(indirect_buffer_id), serialized_record.size());
    ASSERT_TRUE(full_buffer.has_value()) << (full_buffer ? "" : full_buffer.error().message);
    EXPECT_TRUE(std::ranges::equal(*full_buffer, serialized_record));
    ASSERT_GT(serialized_record.size(), 1U);
    const auto partial_buffer = gzf::GzfChainedBufferReader::read_database_buffer(
        database.path(), static_cast<std::int32_t>(indirect_buffer_id), serialized_record.size() - 1U);
    ASSERT_TRUE(partial_buffer.has_value()) << (partial_buffer ? "" : partial_buffer.error().message);
    EXPECT_TRUE(std::ranges::equal(*partial_buffer, serialized_record.first(serialized_record.size() - 1U)));
    {
        std::fstream patch{database.path(), std::ios::binary | std::ios::in | std::ios::out};
        ASSERT_TRUE(patch.good());
        const auto leaf_physical_offset =
            (static_cast<std::uint64_t>(selected_table->root_buffer_id) + 1U) * original_layout->block_size + 5U;
        std::array<unsigned char, 4U> encoded_buffer_id{};
        write_u32(encoded_buffer_id, indirect_buffer_id);
        patch.seekp(static_cast<std::streamoff>(leaf_physical_offset + record_offset), std::ios::beg);
        patch.write(reinterpret_cast<const char*>(encoded_buffer_id.data()),
                    static_cast<std::streamsize>(encoded_buffer_id.size()));
        constexpr std::size_t entry_size{13U};
        constexpr std::size_t indirect_flag_in_entry{12U};
        const auto flag_offset = leaf_physical_offset + entry_size + indirect_flag_in_entry;
        patch.seekp(static_cast<std::streamoff>(flag_offset), std::ios::beg);
        const unsigned char indirect_flag{1U};
        patch.write(reinterpret_cast<const char*>(&indirect_flag), 1);
        patch.close();
        ASSERT_TRUE(patch.good());
    }

    const auto expanded_layout = gzf::GzfPackedItemReader::inspect_buffer_file(database.path());
    ASSERT_TRUE(expanded_layout.has_value()) << (expanded_layout ? "" : expanded_layout.error().message);
    ASSERT_EQ(expanded_layout->buffer_count, original_layout->buffer_count + 1U);
    const auto decoded_rows = gzf::GzfDatabaseReader::read_table_records(database.path(), *selected_table);
    ASSERT_TRUE(decoded_rows.has_value()) << (decoded_rows ? "" : decoded_rows.error().message);
    ASSERT_EQ(decoded_rows->size(), selected_table->record_count);
    const auto decoded = std::ranges::find_if(*decoded_rows, [&](const auto& row) {
        return row.key == expected_record->key;
    });
    ASSERT_NE(decoded, decoded_rows->end());
    EXPECT_EQ(decoded->fields_json, expected_record->fields_json);
}

/// Verifies native decompression, DBHandle parameters, and MasterTable schemas against the real GZF payload.
TEST_F(GzfArchiveReaderTest, ExtractsAndValidatesNativeBufferFile) {
    const TemporaryFile output{temporary_path(".gbf")};
    const auto extracted = gzf::GzfPackedItemReader::extract_database_file(GZF_TEST_FIXTURE_PATH, output.path());
    ASSERT_TRUE(extracted.has_value()) << (extracted ? "" : extracted.error().message);
    EXPECT_EQ(extracted->file_size_bytes, 0x00650000ULL);
    EXPECT_GT(extracted->file_id, 0U);
    EXPECT_GE(extracted->block_size, 128U);
    EXPECT_GT(extracted->buffer_count, 0U);
    EXPECT_LE(extracted->parameter_count, 16U);
    EXPECT_EQ(std::filesystem::file_size(output.path()), extracted->file_size_bytes);
    const auto database_parameters = gzf::GzfPackedItemReader::read_database_parameters(output.path());
    ASSERT_TRUE(database_parameters.has_value())
        << (database_parameters ? "" : database_parameters.error().message);
    EXPECT_GE(database_parameters->master_table_root_buffer_id, 0);
    const auto table_catalog = gzf::GzfDatabaseReader::read_table_catalog(output.path());
    ASSERT_TRUE(table_catalog.has_value()) << (table_catalog ? "" : table_catalog.error().message);
    EXPECT_GT(table_catalog->size(), 10U);
    EXPECT_TRUE(std::ranges::any_of(*table_catalog, [](const auto& table) {
        return table.name.find("Program") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::all_of(*table_catalog, [&](const auto& table) {
        return table.schema_version >= 0 &&
               (table.root_buffer_id < 0 || static_cast<std::uint64_t>(table.root_buffer_id) < extracted->buffer_count) &&
               table.field_names.size() == static_cast<std::size_t>(table.field_count) + 1U;
    }));

    // The largest frequently-read table is consumed one decoded row at a time so callers need not retain its full
    // record set merely to validate the archive or persist its migration entities.
    const auto instruction_table = std::ranges::find_if(*table_catalog, [](const auto& table) {
        return table.name == "Instructions" && table.indexed_column == -1;
    });
    ASSERT_NE(instruction_table, table_catalog->end());
    std::uint64_t streamed_instruction_count{};
    std::size_t largest_streamed_record{};
    const auto streamed_instructions = gzf::GzfDatabaseReader::for_each_table_record(
        output.path(), *instruction_table, [&](gzf::GzfDatabaseRecord record) {
            ++streamed_instruction_count;
            largest_streamed_record = std::max(largest_streamed_record, record.fields_json.size());
            return recode::core::Result<void>{};
        });
    ASSERT_TRUE(streamed_instructions.has_value())
        << (streamed_instructions ? "" : streamed_instructions.error().message);
    EXPECT_EQ(streamed_instruction_count, 11178U);
    EXPECT_LT(largest_streamed_record, 1024U * 1024U);

    // Resolve persisted symbol IDs to function records before comparing the saved count with Ghidra's public API.
    const auto read_primary_table = [&](std::string_view table_name) {
        const auto descriptor = std::ranges::find_if(*table_catalog, [&](const auto& table) {
            return table.name == table_name && table.indexed_column == -1;
        });
        EXPECT_NE(descriptor, table_catalog->end()) << table_name;
        if (descriptor == table_catalog->end())
            return std::vector<gzf::GzfDatabaseRecord>{};
        const auto rows = gzf::GzfDatabaseReader::read_table_records(output.path(), *descriptor);
        EXPECT_TRUE(rows.has_value()) << table_name << ": " << (rows ? "" : rows.error().message);
        return rows ? std::move(*rows) : std::vector<gzf::GzfDatabaseRecord>{};
    };
    const auto symbols = read_primary_table("Symbols");
    const auto function_data = read_primary_table("Function Data");
    std::map<std::string, std::string> function_symbol_ids;
    std::size_t user_named_function_symbols{};
    for (const auto& symbol : symbols) {
        if (field_value(symbol.fields_json, "Symbol Type") == 5) {
            function_symbol_ids.emplace(symbol.key, field_value(symbol.fields_json, "Name").get<std::string>());
            const auto flags = field_value(symbol.fields_json, "Flags").get<std::uint8_t>();
            user_named_function_symbols += (flags & 0x03U) == 0x03U ? 1U : 0U;
        }
    }
    std::size_t valid_function_rows{};
    for (const auto& function : function_data)
        valid_function_rows += function_symbol_ids.contains(function.key) ? 1U : 0U;
    EXPECT_EQ(function_data.size(), 408U);
    EXPECT_EQ(function_symbol_ids.size(), 408U);
    EXPECT_EQ(valid_function_rows, 408U);
    EXPECT_EQ(user_named_function_symbols, 408U);
    EXPECT_TRUE(std::ranges::any_of(function_symbol_ids, [](const auto& entry) {
        return entry.second == "recursive_score";
    }));
    EXPECT_TRUE(std::ranges::any_of(function_symbol_ids, [](const auto& entry) {
        return entry.second == "mutual_alpha";
    }));

    // Match each defined-data type ID against Ghidra's built-in String/Unicode data-type records.
    const auto built_in_types = read_primary_table("Built-in datatypes");
    const auto defined_data = read_primary_table("Data");
    std::set<std::string> string_type_ids;
    for (const auto& type : built_in_types) {
        const auto class_name = field_value(type.fields_json, "Class Name");
        if (class_name.is_string() &&
            (class_name.get<std::string>().find("String") != std::string::npos ||
             class_name.get<std::string>().find("Unicode") != std::string::npos))
            string_type_ids.insert(type.key);
    }
    std::size_t typed_strings{};
    for (const auto& data : defined_data) {
        const auto type_id = field_value(data.fields_json, "Data Type ID");
        if (!type_id.is_number_integer())
            continue;
        typed_strings += string_type_ids.contains(std::to_string(type_id.get<std::int64_t>())) ? 1U : 0U;
    }
    EXPECT_EQ(string_type_ids.size(), 4U);
    EXPECT_EQ(typed_strings, 775U);

    std::uint64_t decoded_primary_rows{};
    for (const auto& table : *table_catalog) {
        if (table.indexed_column != -1 || table.key_type > 4U)
            continue;
        const auto records = gzf::GzfDatabaseReader::read_table_records(output.path(), table);
        ASSERT_TRUE(records.has_value()) << table.name << ": "
                                         << (records ? "" : records.error().message);
        ASSERT_EQ(records->size(), table.record_count) << table.name;
        decoded_primary_rows += records->size();
        for (const auto& record : *records) {
            const auto fields = nlohmann::json::parse(record.fields_json, nullptr, false);
            ASSERT_TRUE(fields.is_array()) << table.name << " key=" << record.key;
            ASSERT_EQ(fields.size(), table.field_count) << table.name << " key=" << record.key;
            for (std::size_t field_index = 0; field_index < fields.size(); ++field_index) {
                EXPECT_EQ(fields[field_index].value("name", std::string{}), table.field_names[field_index + 1U]);
                EXPECT_TRUE(fields[field_index].contains("type"));
                EXPECT_TRUE(fields[field_index].contains("value"));
            }
        }
    }
    EXPECT_GT(decoded_primary_rows, 30000U);
    const auto calling_conventions = read_primary_table("Calling Conventions");
    ASSERT_EQ(calling_conventions.size(), 5U);
    EXPECT_TRUE(std::ranges::any_of(calling_conventions, [](const auto& record) {
        return field_value(record.fields_json, "Name") == "__stdcall";
    }));
}

/// Verifies native ProgramDB extraction emits its complete common type catalog as individual category-preserving
/// headers, along with saved function parameters, direct control-flow targets, and manager records.
TEST_F(GzfArchiveReaderTest, ExtractsNativeProgramEntitiesAndProgress) {
    const TemporaryFile output{temporary_path("-entities.gbf")};
    const auto unpacked = gzf::GzfPackedItemReader::extract_database_file(GZF_TEST_FIXTURE_PATH, output.path());
    ASSERT_TRUE(unpacked.has_value()) << (unpacked ? "" : unpacked.error().message);
    const auto archive = gzf::GzfArchiveReader::inspect(GZF_TEST_FIXTURE_PATH);
    ASSERT_TRUE(archive.has_value()) << (archive ? "" : archive.error().message);

    recode::core::contracts::MigrationSourceInspection inspection;
    inspection.format = recode::core::contracts::MigrationFormat{
        "ghidra.gzf", "Ghidra (GZF)",
        {recode::core::contracts::MigrationSourceKind::file}, {".gzf"}};
    inspection.path = std::filesystem::canonical(GZF_TEST_FIXTURE_PATH);
    inspection.source_kind = recode::core::contracts::MigrationSourceKind::file;
    inspection.source_name = archive->item_name;
    inspection.source_size_bytes = archive->source_size_bytes;
    inspection.metadata_json = "{}";

    std::vector<recode::core::contracts::MigrationEntity> entities;
    std::vector<recode::core::contracts::MigrationProgressSnapshot> progress;
    // The callback retains each entity and returns a successful project-sink result for this extraction-only test.
    const recode::core::contracts::MigrationEntityHandler accept =
        [&](recode::core::contracts::MigrationEntity entity) -> recode::core::Result<void> {
            entities.push_back(std::move(entity));
            return {};
        };
    const recode::core::contracts::MigrationProgressHandler report =
        [&](const auto& snapshot) { progress.push_back(snapshot); };
    const auto manifest =
        gzf::GzfEntityExtractor::extract(output.path(), inspection, accept, report);
    ASSERT_TRUE(manifest.has_value()) << (manifest ? "" : manifest.error().message);

    std::map<std::string, std::size_t> counts;
    std::set<std::string> function_names;
    std::set<std::string> data_type_kinds;
    std::set<std::string> data_type_ids;
    std::map<std::string, nlohmann::json> data_type_models_by_id;
    std::map<std::string, std::string> data_type_file_ids_by_type_id;
    std::map<std::string, std::string> data_type_file_paths_by_type_id;
    std::set<std::string> imported_type_file_ids;
    std::set<std::string> imported_type_file_paths;
    std::size_t pointer_type_count{};
    bool named_global_symbol_found{};
    std::string named_global_payload;
    bool normalized_void_type_found{};
    bool function_signature_link_found{};
    bool imported_type_file_found{};
    std::size_t imported_type_file_members{};
    bool update_entity_pointer_parameters_found{};
    bool qsort_parameters_found{};
    bool direct_tail_target_found{};
    bool incoming_reference_to_engine_state_found{};
    std::set<std::string> engine_state_reference_sources;
    std::size_t named_function_count{};
    std::size_t decoded_instruction_count{};
    std::size_t decoded_string_count{};
    bool known_fixture_string_found{};
    std::string known_string_record{"No string entity had the Ghidra address 0x14000c290"};
    bool image_header_bytes_found{};
    bool source_file_header_bytes_found{};
    std::string program_payload;
    nlohmann::json update_entity_pointer_model;
    nlohmann::json qsort_model;
    for (const auto& entity : entities) {
        ++counts[entity.kind];
        if (entity.kind == "function") {
            const auto payload = nlohmann::json::parse(entity.payload_json);
            const auto name = payload.value("name", std::string{});
            EXPECT_FALSE(name.empty()) << entity.source_id;
            ASSERT_TRUE(payload.at("namespace").is_string()) << entity.source_id;
            ASSERT_TRUE(payload.at("body_ranges").is_array()) << entity.source_id;
            for (const auto& range : payload.at("body_ranges")) {
                ASSERT_TRUE(range.is_object()) << entity.source_id << ": " << range.dump();
                ASSERT_TRUE(range.at("start").is_string()) << entity.source_id << ": " << range.dump();
                ASSERT_TRUE(range.at("end").is_string()) << entity.source_id << ": " << range.dump();
            }
            named_function_count += !name.empty() ? 1U : 0U;
            function_names.insert(name);
            if (name == "filler_engine_a")
                function_signature_link_found = payload.value("return_type_id", std::string{}) == "type.void";
            if (name == "update_entity_pointer") {
                update_entity_pointer_model = payload;
                ASSERT_TRUE(payload.contains("parameters")) << payload.dump();
                const auto& parameters = payload.at("parameters");
                ASSERT_TRUE(parameters.is_array()) << payload.dump();
                ASSERT_EQ(parameters.size(), 2U) << payload.dump();
                EXPECT_EQ(parameters[0].value("name", std::string{}), "param_1") << payload.dump();
                EXPECT_EQ(parameters[1].value("name", std::string{}), "param_2") << payload.dump();
                EXPECT_TRUE(parameters[0].contains("type_id")) << payload.dump();
                EXPECT_TRUE(parameters[1].contains("type_id")) << payload.dump();
                update_entity_pointer_parameters_found = true;
            }
            if (name == "qsort") {
                qsort_model = payload;
                ASSERT_TRUE(payload.contains("parameters")) << payload.dump();
                const auto& parameters = payload.at("parameters");
                ASSERT_TRUE(parameters.is_array()) << payload.dump();
                ASSERT_EQ(parameters.size(), 4U) << payload.dump();
                for (std::size_t index{}; index < parameters.size(); ++index) {
                    EXPECT_EQ(parameters[index].value("name", std::string{}), "param_" + std::to_string(index + 1U))
                        << payload.dump();
                    EXPECT_FALSE(parameters[index].value("type_id", std::string{}).empty()) << payload.dump();
                    EXPECT_EQ(parameters[index].value("ordinal", 0U), index) << payload.dump();
                }
                qsort_parameters_found = true;
            }
        } else if (entity.kind == "symbol") {
            const auto payload = nlohmann::json::parse(entity.payload_json);
            ASSERT_TRUE(payload.at("name").is_string()) << entity.source_id;
            EXPECT_FALSE(payload.at("name").get<std::string>().empty()) << entity.source_id;
            ASSERT_TRUE(payload.at("namespace").is_string()) << entity.source_id;
            ASSERT_TRUE(payload.at("symbol_type").is_string()) << entity.source_id;
            ASSERT_TRUE(payload.at("source").is_string()) << entity.source_id;
            EXPECT_TRUE(payload.at("name_status") == "source_name" ||
                        payload.at("name_status") == "source_name_missing") << entity.source_id;
            if (payload.value("name", std::string{}) == "engine_state")
                named_global_payload = payload.dump();
            named_global_symbol_found |= payload.value("name", std::string{}) == "engine_state" &&
                                         payload.value("address", std::string{}) == "0x140017ab4";
        } else if (entity.kind == "data_type") {
            const auto payload = nlohmann::json::parse(entity.payload_json);
            ASSERT_TRUE(payload.contains("model")) << entity.source_id;
            const auto& model = payload.at("model");
            ASSERT_TRUE(model.is_object()) << entity.source_id;
            ASSERT_TRUE(model.at("id").is_string()) << entity.source_id;
            ASSERT_TRUE(model.at("name").is_string()) << entity.source_id;
            ASSERT_TRUE(model.at("kind").is_string()) << entity.source_id;
            data_type_kinds.emplace(model.at("kind").get<std::string>());
            data_type_ids.emplace(model.at("id").get<std::string>());
            data_type_models_by_id.emplace(model.at("id").get<std::string>(), model);
            EXPECT_TRUE(model.value("file_id", std::string{}).starts_with("type-file.ghidra.")) << entity.source_id;
            normalized_void_type_found |= model.at("id") == "type.void" && model.at("name") == "void_t" &&
                                          model.at("kind") == "void";
            if (model.at("kind") == "pointer") {
                // Ghidra's negative default pointer width is metadata, not a byte count; the target architecture
                // must choose the native pointer size when the normalized descriptor keeps this value at zero.
                ++pointer_type_count;
                EXPECT_LE(model.value("size", 0U), 16U) << entity.source_id << ": " << model.dump();
                EXPECT_LE(model.value("alignment", 0U), 16U) << entity.source_id << ": " << model.dump();
            }
        } else if (entity.kind == "data_type_file") {
            const auto payload = nlohmann::json::parse(entity.payload_json);
            const auto& model = payload.at("model");
            ASSERT_TRUE(model.at("id").is_string());
            ASSERT_TRUE(model.at("relative_path").is_string());
            ASSERT_TRUE(model.at("type_ids").is_array());
            ASSERT_EQ(model.at("type_ids").size(), 1U) << model.dump();
            const auto file_id = model.at("id").get<std::string>();
            const auto relative_path = model.at("relative_path").get<std::string>();
            const auto type_id = model.at("type_ids").front().get<std::string>();
            EXPECT_TRUE(file_id.starts_with("type-file.ghidra.")) << model.dump();
            EXPECT_TRUE(relative_path.starts_with("types/ghidra/")) << model.dump();
            EXPECT_TRUE(relative_path.ends_with(".h")) << model.dump();
            EXPECT_EQ(relative_path.find(".."), std::string::npos) << model.dump();
            EXPECT_EQ(relative_path.find('\\'), std::string::npos) << model.dump();
            EXPECT_TRUE(imported_type_file_ids.emplace(file_id).second) << model.dump();
            EXPECT_TRUE(imported_type_file_paths.emplace(relative_path).second) << model.dump();
            EXPECT_TRUE(data_type_file_ids_by_type_id.emplace(type_id, file_id).second) << model.dump();
            EXPECT_TRUE(data_type_file_paths_by_type_id.emplace(type_id, relative_path).second) << model.dump();
            imported_type_file_members += model.at("type_ids").size();
            imported_type_file_found = true;
        } else if (entity.kind == "reference") {
            const auto payload = nlohmann::json::parse(entity.payload_json);
            ASSERT_TRUE(payload.at("source_address").is_string()) << entity.source_id;
            ASSERT_TRUE(payload.at("target_address").is_string()) << entity.source_id;
            ASSERT_TRUE(payload.at("kind").is_string()) << entity.source_id;
            incoming_reference_to_engine_state_found |= payload.at("target_address") == "0x140017ab4";
            if (payload.at("target_address") == "0x140017ab4")
                engine_state_reference_sources.insert(payload.at("source_address").get<std::string>());
        } else if (entity.kind == "program") {
            program_payload = entity.payload_json;
        } else if (entity.kind == "instruction") {
            const auto payload = nlohmann::json::parse(entity.payload_json);
            ASSERT_TRUE(payload.at("address").is_string()) << entity.source_id;
            ASSERT_TRUE(payload.at("length").is_number_unsigned() || payload.at("length").is_number_integer())
                << entity.source_id;
            EXPECT_GT(payload.at("length").get<std::size_t>(), 0U) << entity.source_id;
            EXPECT_LE(payload.at("length").get<std::size_t>(), 16U) << entity.source_id;
            ASSERT_TRUE(payload.at("bytes_hex").is_string()) << entity.source_id;
            EXPECT_EQ(payload.at("bytes_hex").get<std::string>().size(),
                      payload.at("length").get<std::size_t>() * 2U) << entity.source_id;
            ASSERT_TRUE(payload.at("mnemonic").is_string()) << entity.source_id;
            EXPECT_FALSE(payload.at("mnemonic").get<std::string>().empty()) << entity.source_id;
            ASSERT_TRUE(payload.at("operands").is_array()) << entity.source_id;
            ASSERT_TRUE(payload.at("flow_type").is_string()) << entity.source_id;
            if (payload.at("address") == "0x14000130b" && payload.at("flow_type") == "UNCONDITIONAL_JUMP") {
                ASSERT_TRUE(payload.contains("flow_target")) << payload.dump();
                EXPECT_EQ(payload.at("flow_target"), "0x1400012b0") << payload.dump();
                direct_tail_target_found = true;
            }
            if (payload.at("decode_status") == "decoded")
                ++decoded_instruction_count;
        } else if (entity.kind == "string") {
            const auto payload = nlohmann::json::parse(entity.payload_json);
            if (payload.value("address", std::string{}) == "0x14000c290")
                known_string_record = payload.dump();
            ASSERT_TRUE(payload.at("string_value_status").is_string()) << entity.source_id;
            const auto status = payload.at("string_value_status").get<std::string>();
            EXPECT_TRUE(status == "decoded_from_saved_memory" || status == "memory_bytes_unavailable")
                << entity.source_id;
            if (status == "decoded_from_saved_memory") {
                ASSERT_TRUE(payload.at("string_value").is_string()) << entity.source_id;
                ++decoded_string_count;
                known_fixture_string_found |= payload.value("address", std::string{}) == "0x14000c290" &&
                    payload.at("string_value") == "GTA-like native analysis integration fixture";
            }
        } else if (entity.kind == "memory_bytes") {
            const auto payload = nlohmann::json::parse(entity.payload_json);
            ASSERT_TRUE(payload.at("address").is_string()) << entity.source_id;
            ASSERT_TRUE(payload.at("length").is_number_unsigned() || payload.at("length").is_number_integer())
                << entity.source_id;
            ASSERT_TRUE(payload.at("bytes_hex").is_string()) << entity.source_id;
            EXPECT_EQ(payload.at("bytes_hex").get<std::string>().size(),
                      payload.at("length").get<std::size_t>() * 2U) << entity.source_id;
            image_header_bytes_found |= payload.at("address") == "0x140000000" &&
                payload.at("bytes_hex").get<std::string>().starts_with("4d5a90000300000004000000ffff0000");
        } else if (entity.kind == "memory_file_bytes") {
            const auto payload = nlohmann::json::parse(entity.payload_json);
            ASSERT_TRUE(payload.at("original_bytes_hex").is_string()) << entity.source_id;
            ASSERT_TRUE(payload.at("modified_bytes_hex").is_string()) << entity.source_id;
            source_file_header_bytes_found =
                payload.at("original_bytes_hex").get<std::string>().starts_with("4d5a90000300000004000000ffff0000");
        }
    }

    EXPECT_EQ(manifest->format_id, "ghidra.gzf");
    EXPECT_EQ(counts["program"], 1U);
    EXPECT_EQ(counts["function"], 408U);
    EXPECT_EQ(counts["symbol"], 4'828U);
    EXPECT_EQ(counts["data_type"], 4'837U);
    EXPECT_EQ(counts["data_type_file"], data_type_ids.size());
    EXPECT_EQ(counts["defined_data"], 3'179U);
    EXPECT_EQ(counts["string"], 800U);
    EXPECT_GT(decoded_string_count, 0U);
    EXPECT_TRUE(known_fixture_string_found) << known_string_record;
    EXPECT_EQ(counts["instruction"], 11'178U);
    EXPECT_GT(decoded_instruction_count, 0U);
    EXPECT_EQ(counts["bookmark"], 19U);
    EXPECT_EQ(counts["comment"], 940U);
    EXPECT_EQ(counts["memory_block"], 10U);
    EXPECT_EQ(counts["memory_sub_block"], 11U);
    EXPECT_EQ(counts["memory_file_bytes"], 1U);
    EXPECT_GT(counts["memory_bytes"], 0U);
    EXPECT_GT(counts["reference"], 0U);
    EXPECT_TRUE(named_global_symbol_found) << named_global_payload;
    EXPECT_TRUE(normalized_void_type_found);
    EXPECT_GT(pointer_type_count, 0U);
    EXPECT_TRUE(function_signature_link_found);
    EXPECT_TRUE(imported_type_file_found);
    EXPECT_EQ(imported_type_file_members, data_type_ids.size());
    EXPECT_EQ(imported_type_file_ids.size(), data_type_ids.size());
    EXPECT_EQ(data_type_file_ids_by_type_id.size(), data_type_ids.size());
    EXPECT_EQ(imported_type_file_paths.size(), data_type_ids.size());
    EXPECT_TRUE(std::ranges::all_of(data_type_ids, [&](const auto& type_id) {
        const auto model = data_type_models_by_id.find(type_id);
        const auto binding = data_type_file_ids_by_type_id.find(type_id);
        return model != data_type_models_by_id.end() && binding != data_type_file_ids_by_type_id.end() &&
               binding->second == model->second.value("file_id", std::string{});
    }));
    bool entity_type_has_category_path{};
    for (const auto& [type_id, model] : data_type_models_by_id) {
        if (model.value("name", std::string{}) != "Entity" ||
            model.value("namespace_name", std::string{}) != "engine")
            continue;
        const auto type_path = data_type_file_paths_by_type_id.find(type_id);
        ASSERT_NE(type_path, data_type_file_paths_by_type_id.end());
        EXPECT_EQ(type_path->second, "types/ghidra/engine/Entity.h");
        entity_type_has_category_path = true;
        break;
    }
    EXPECT_TRUE(entity_type_has_category_path);
    EXPECT_EQ(data_type_ids.size(), counts["data_type"]);
    // Built-in DB rows omit widths that Ghidra resolves through Program DataOrganization; these concrete assertions
    // protect the fields used by Entity layout and the scalar types referenced by imported function signatures.
    ASSERT_TRUE(data_type_models_by_id.contains("ghidra.type.115"));
    EXPECT_EQ(data_type_models_by_id.at("ghidra.type.115").at("name"), "int");
    EXPECT_EQ(data_type_models_by_id.at("ghidra.type.115").at("kind"), "signed_integer");
    EXPECT_EQ(data_type_models_by_id.at("ghidra.type.115").at("size"), 4U);
    ASSERT_TRUE(data_type_models_by_id.contains("ghidra.type.120"));
    EXPECT_EQ(data_type_models_by_id.at("ghidra.type.120").at("name"), "longlong");
    EXPECT_EQ(data_type_models_by_id.at("ghidra.type.120").at("kind"), "signed_integer");
    EXPECT_EQ(data_type_models_by_id.at("ghidra.type.120").at("size"), 8U);
    ASSERT_TRUE(data_type_models_by_id.contains("ghidra.type.72057594037927958"));
    const auto& entity_type = data_type_models_by_id.at("ghidra.type.72057594037927958");
    EXPECT_EQ(entity_type.at("name"), "Entity");
    EXPECT_EQ(entity_type.at("namespace_name"), "engine");
    EXPECT_EQ(entity_type.at("size"), 24U);
    ASSERT_EQ(entity_type.at("fields").size(), 3U);
    EXPECT_EQ(entity_type.at("fields")[0].at("offset"), 0U);
    EXPECT_EQ(entity_type.at("fields")[0].at("type_id"), "ghidra.type.120");
    EXPECT_EQ(entity_type.at("fields")[1].at("offset"), 8U);
    EXPECT_EQ(entity_type.at("fields")[1].at("type_id"), "ghidra.type.115");
    EXPECT_EQ(entity_type.at("fields")[2].at("offset"), 16U);
    const auto entity_name_type_id = entity_type.at("fields")[2].at("type_id").get<std::string>();
    ASSERT_TRUE(data_type_models_by_id.contains(entity_name_type_id));
    EXPECT_EQ(data_type_models_by_id.at(entity_name_type_id).at("kind"), "pointer");
    EXPECT_EQ(data_type_models_by_id.at(entity_name_type_id).at("size"), 0U);
    ASSERT_TRUE(update_entity_pointer_model.is_object());
    EXPECT_EQ(update_entity_pointer_model.value("return_type_id", std::string{}), "ghidra.type.115");
    EXPECT_EQ(update_entity_pointer_model.value("calling_convention", std::string{}), "__cdecl");
    const auto& update_parameters = update_entity_pointer_model.at("parameters");
    ASSERT_EQ(update_parameters.size(), 2U);
    const auto update_entity_pointer_type_id = update_parameters[0].at("type_id").get<std::string>();
    ASSERT_TRUE(data_type_models_by_id.contains(update_entity_pointer_type_id));
    const auto& update_entity_pointer_type = data_type_models_by_id.at(update_entity_pointer_type_id);
    EXPECT_EQ(update_entity_pointer_type.at("kind"), "pointer");
    EXPECT_EQ(update_entity_pointer_type.at("element_type"), entity_type.at("id"));
    EXPECT_EQ(update_parameters[1].at("type_id"), "ghidra.type.115");

    ASSERT_TRUE(qsort_model.is_object());
    const auto& qsort_parameters = qsort_model.at("parameters");
    ASSERT_EQ(qsort_parameters.size(), 4U);
    EXPECT_EQ(qsort_model.value("return_type_id", std::string{}), "type.void");
    EXPECT_EQ(qsort_model.value("calling_convention", std::string{}), "__cdecl");
    const auto qsort_size_type_id = qsort_parameters[1].at("type_id").get<std::string>();
    ASSERT_TRUE(data_type_models_by_id.contains(qsort_size_type_id));
    const auto& qsort_size_alias = data_type_models_by_id.at(qsort_size_type_id);
    EXPECT_EQ(qsort_size_alias.at("kind"), "typedef");
    EXPECT_EQ(qsort_size_alias.at("name"), "ulong64");
    ASSERT_TRUE(data_type_models_by_id.contains(qsort_size_alias.at("element_type").get<std::string>()));
    const auto& qsort_size_base =
        data_type_models_by_id.at(qsort_size_alias.at("element_type").get<std::string>());
    EXPECT_EQ(qsort_size_base.at("kind"), "unsigned_integer");
    EXPECT_EQ(qsort_size_base.at("size"), 8U);
    const auto callback_pointer_id = qsort_parameters[3].at("type_id").get<std::string>();
    ASSERT_TRUE(data_type_models_by_id.contains(callback_pointer_id));
    const auto& callback_pointer = data_type_models_by_id.at(callback_pointer_id);
    EXPECT_EQ(callback_pointer.at("kind"), "pointer");
    ASSERT_TRUE(data_type_models_by_id.contains(callback_pointer.at("element_type").get<std::string>()));
    const auto& callback_signature =
        data_type_models_by_id.at(callback_pointer.at("element_type").get<std::string>());
    EXPECT_EQ(callback_signature.at("kind"), "function_definition");
    EXPECT_EQ(callback_signature.at("namespace_name"), "");
    ASSERT_TRUE(callback_signature.at("function_signature").is_object());
    EXPECT_EQ(callback_signature.at("function_signature").at("return_type"), "ghidra.type.115");
    EXPECT_EQ(callback_signature.at("function_signature").at("calling_convention"), "__cdecl");
    ASSERT_EQ(callback_signature.at("function_signature").at("parameters").size(), 2U);
    EXPECT_EQ(callback_signature.at("source_archive"), "ghidra.gzf");
    EXPECT_TRUE(data_type_kinds.contains("structure"));
    EXPECT_TRUE(data_type_kinds.contains("enumeration"));
    EXPECT_TRUE(data_type_kinds.contains("function_definition"));
    EXPECT_TRUE(data_type_kinds.contains("typedef"));
    EXPECT_TRUE(data_type_kinds.contains("pointer"));
    EXPECT_TRUE(data_type_kinds.contains("array"));
    EXPECT_TRUE(update_entity_pointer_parameters_found);
    EXPECT_TRUE(qsort_parameters_found);
    EXPECT_TRUE(direct_tail_target_found);
    EXPECT_TRUE(incoming_reference_to_engine_state_found);
    EXPECT_TRUE(engine_state_reference_sources.contains("0x140001000"));
    EXPECT_TRUE(engine_state_reference_sources.contains("0x140001009"));
    EXPECT_TRUE(image_header_bytes_found);
    EXPECT_TRUE(source_file_header_bytes_found);
    EXPECT_TRUE(function_names.contains("recursive_score"));
    EXPECT_TRUE(function_names.contains("mutual_alpha"));
    EXPECT_EQ(named_function_count, 408U);
    EXPECT_GE(function_names.size(), 356U);
    ASSERT_FALSE(program_payload.empty());
    const auto program = nlohmann::json::parse(program_payload);
    EXPECT_EQ(program.at("image_base"), "0x140000000");
    EXPECT_EQ(program.at("language_id"), "x86:LE:64:default");

    ASSERT_FALSE(progress.empty());
    // Extractor completion is intermediate; only the migration service may publish the terminal complete phase.
    EXPECT_EQ(progress.back().phase, "extraction");
    EXPECT_EQ(progress.back().completed_work, progress.back().total_work);
    EXPECT_TRUE(std::ranges::all_of(progress.back().entities, [](const auto& family) {
        return family.complete && family.completed == family.total;
    }));
    const auto manifest_total = std::accumulate(
        manifest->entities.begin(), manifest->entities.end(), std::uint64_t{},
        [](std::uint64_t total, const auto& family) { return total + family.completed; });
    EXPECT_EQ(manifest_total, entities.size());
}

/// Verifies native unpacking rejects a corrupt streamed ZIP descriptor and removes its partial database output.
TEST_F(GzfArchiveReaderTest, RejectsCorruptDataDescriptor) {
    const TemporaryFile damaged{temporary_path("-damaged.gzf")};
    const TemporaryFile output{temporary_path("-damaged.gbf")};
    std::ifstream input{GZF_TEST_FIXTURE_PATH, std::ios::binary};
    ASSERT_TRUE(input);
    std::vector<char> bytes(std::filesystem::file_size(GZF_TEST_FIXTURE_PATH));
    input.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    ASSERT_EQ(input.gcount(), static_cast<std::streamsize>(bytes.size()));
    bytes.back() ^= 0x01;
    {
        std::ofstream corrupted{damaged.path(), std::ios::binary};
        ASSERT_TRUE(corrupted);
        corrupted.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        ASSERT_TRUE(corrupted);
    }

    const auto extracted = gzf::GzfPackedItemReader::extract_database_file(damaged.path(), output.path());
    ASSERT_FALSE(extracted.has_value());
    EXPECT_NE(extracted.error().message.find("data descriptor"), std::string::npos);
    EXPECT_FALSE(std::filesystem::exists(output.path()));
}

/// Verifies the checked-in source uses the expected Ghidra Program container and retains its declared expansion size.
TEST_F(GzfArchiveReaderTest, AcceptsPackedProgramHeader) {
    const auto inspected = gzf::GzfArchiveReader::inspect(GZF_TEST_FIXTURE_PATH);
    ASSERT_TRUE(inspected.has_value()) << (inspected ? "" : inspected.error().message);
    EXPECT_EQ(inspected->content_type, "Program");
    EXPECT_EQ(inspected->item_name, "test_analyzers_integration.exe");
        EXPECT_EQ(inspected->uncompressed_size_bytes, 0x00650000ULL);
    EXPECT_GT(inspected->zip_offset, 0U);
    EXPECT_EQ(inspected->source_size_bytes, 1396560U);
}

/// Verifies a misleading `.gzf` suffix cannot bypass the Java stream and packed-item signature checks.
TEST_F(GzfArchiveReaderTest, RejectsWrongPackedItemMagic) {
    const auto path = temporary_path(".gzf");
    {
        std::ofstream output(path, std::ios::binary);
        ASSERT_TRUE(output);
        std::array<char, 96U> bytes{};
        bytes.fill('x');
        output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    const auto inspected = gzf::GzfArchiveReader::inspect(path);
    std::error_code cleanup_error;
    std::filesystem::remove(path, cleanup_error);
    ASSERT_FALSE(inspected.has_value());
    EXPECT_NE(inspected.error().message.find("ObjectStream header"), std::string::npos);
}

/// Verifies the GZF provider accepts only one file and does not mistake a folder for an archive source.
TEST_F(GzfArchiveReaderTest, RejectsDirectorySources) {
    const auto path = std::filesystem::temp_directory_path() /
                      ("recode-gzf-folder-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    ASSERT_TRUE(std::filesystem::create_directory(path, filesystem_error));
    const auto inspected = gzf::GzfArchiveReader::inspect(path);
    std::filesystem::remove(path, filesystem_error);
    ASSERT_FALSE(inspected.has_value());
    EXPECT_NE(inspected.error().message.find("regular file"), std::string::npos);
}

} // namespace recode::services::migrators::ghidra::gzf::tests
