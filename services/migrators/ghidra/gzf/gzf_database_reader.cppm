// Module purpose: This module ports the read-only DBHandle MasterTable path from Ghidra's DB framework. It reads
// logical buffers from the checked LocalBufferFile image, walks B-tree nodes, and decodes persisted records one row
// at a time. Ghidra's indirect ChainedBuffer rows are materialized only for their synchronous consumer, so large
// ProgramDB tables and their out-of-line records do not need to be retained as a complete in-memory archive.
module;

#include <nlohmann/json.hpp>

export module recode.services.migrators.ghidra.gzf.database_reader;

import std;
import recode.core.diagnostics;
import recode.services.migrators.ghidra.gzf.chained_buffer_reader;
import recode.services.migrators.ghidra.gzf.packed_item_reader;

export namespace recode::services::migrators::ghidra::gzf {

namespace core = recode::core;

/// Describes a Ghidra database table from the DBHandle MasterTable.
///
/// The descriptor keeps the source schema encodings intact so later readers can interpret records with version-aware
/// schemas rather than assuming one ProgramDB release.
struct GzfTableDescriptor final {
    /// MasterTable long key identifying this table in the source database.
    std::int64_t table_id{};
    /// Persisted Ghidra manager table name.
    std::string name;
    /// Schema version declared by the owning manager.
    std::int32_t schema_version{};
    /// Root B-tree buffer ID, or -1 when the table is empty.
    std::int32_t root_buffer_id{-1};
    /// Encoded primary-key Field type from Ghidra db.Field.
    std::uint8_t key_type{};
    /// Encoded field types, including any schema extension bytes.
    std::vector<std::uint8_t> field_types;
    /// Persisted key and column names in schema order.
    std::vector<std::string> field_names;
    /// Number of non-key columns before any persisted schema extension bytes.
    std::uint32_t field_count{};
    /// Indexed field column; -1 means the primary key is indexed.
    std::int32_t indexed_column{-1};
    /// Highest primary key ever assigned by this table.
    std::int64_t max_key{};
    /// Number of live records declared by the table.
    std::uint32_t record_count{};
};

/// Holds one primary-table row with its signed Ghidra long key and decoded named fields.
struct GzfDatabaseRecord final {
    /// Primary-key value in its lossless string form for numeric and variable-length Ghidra keys.
    std::string key;
    /// JSON array with one source-typed value per schema column, in Ghidra's stored order.
    std::string fields_json;
};

/// Reports the fixed worker and batch costs of one ordered parallel table traversal.
///
/// The record reader remains single-owner for B-tree and chained-buffer access. Only decoding of independent row
/// fields moves to workers, and the caller still receives rows in the original key order.
struct GzfParallelTableTraversalStats final {
    /// Number of source records synchronously accepted by the caller.
    std::uint64_t records_completed{};
    /// Number of field-decoding workers that actually started, including one for the serial fallback.
    std::size_t worker_count{1U};
    /// Sum of ordered batch waits for worker field decoding, measured in milliseconds.
    double decode_duration_ms{};
    /// Peak accounted raw-plus-decoded memory retained by one batch, including an isolated oversized source row.
    std::size_t peak_batch_accounted_bytes{};
};

/// Receives one decoded Ghidra record without retaining the table's completed rows; streaming traversal retains only
/// bounded buffers on the active B-tree path and validates key ranges to reject cycles and repeated child subtrees.
using GzfDatabaseRecordHandler = std::function<core::Result<void>(GzfDatabaseRecord)>;

/// Reads the DBHandle MasterTable catalog from an expanded Ghidra LocalBufferFile.
///
/// This initial storage-engine layer supports the long-key interior and variable-record leaf nodes used by
/// MasterTable. Unsupported node types fail explicitly so callers cannot mistake partial parsing for a full catalog.
class GzfDatabaseReader final {
public:
    /// Decodes all table descriptors from a validated Ghidra .gbf image.
    /// @param path Read-only LocalBufferFile produced by GzfPackedItemReader.
    /// @return Ordered table descriptors or a format, corruption, or I/O error.
    [[nodiscard]] static core::Result<std::vector<GzfTableDescriptor>> read_table_catalog(
        const std::filesystem::path& path) {
        const auto metadata = GzfPackedItemReader::inspect_buffer_file(path);
        if (!metadata)
            return std::unexpected(metadata.error());
        const auto parameters = GzfPackedItemReader::read_database_parameters(path);
        if (!parameters)
            return std::unexpected(parameters.error());
        if (parameters->master_table_root_buffer_id < 0)
            return std::vector<GzfTableDescriptor>{};

        std::ifstream input{path, std::ios::binary};
        if (!input)
            return std::unexpected(io_error("Unable to open the GZF database for MasterTable traversal"));
        Traversal traversal{input, *metadata};
        const auto records = traversal.read(parameters->master_table_root_buffer_id);
        if (!records)
            return std::unexpected(records.error());

        std::vector<GzfTableDescriptor> tables;
        tables.reserve(records->size());
        std::optional<std::int64_t> previous_key;
        for (const auto& record : *records) {
            if (previous_key && record.key <= *previous_key)
                return std::unexpected(invalid_database("The GZF MasterTable keys are not strictly increasing"));
            previous_key = record.key;
            auto table = decode_table_record(record);
            if (!table)
                return std::unexpected(table.error());
            tables.push_back(std::move(*table));
        }
        return tables;
    }

    /// Reads every record from one primary table whose key is a Ghidra LongField.
    /// @param path Expanded, validated LocalBufferFile database image.
    /// @param table Primary table descriptor returned by read_table_catalog; secondary index descriptors are rejected.
    /// @return Ordered rows with typed fields decoded according to the persisted DB Schema.
    [[nodiscard]] static core::Result<std::vector<GzfDatabaseRecord>> read_table_records(
        const std::filesystem::path& path, const GzfTableDescriptor& table) {
        std::vector<GzfDatabaseRecord> result;
        const auto streamed = for_each_table_record(path, table, [&](GzfDatabaseRecord record) {
            result.push_back(std::move(record));
            return core::Result<void>{};
        });
        if (!streamed)
            return std::unexpected(streamed.error());
        return result;
    }

    /// Visits a primary table in key order without materializing the table's records in memory.
    /// @param path Expanded, validated LocalBufferFile database image.
    /// @param table Primary table descriptor returned by read_table_catalog; secondary indexes are rejected.
    /// @param accept Synchronous receiver for each decoded row; an error stops the traversal immediately.
    /// @return Success after exactly the declared row count or a format, corruption, callback, or I/O diagnostic.
    [[nodiscard]] static core::Result<void> for_each_table_record(
        const std::filesystem::path& path, const GzfTableDescriptor& table,
        const GzfDatabaseRecordHandler& accept) {
        if (!accept)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A GZF table traversal requires a record receiver",
                "Provide a callback that consumes each decoded source row."));
        if (table.indexed_column != -1)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Secondary Ghidra index tables are not source entities",
                "Pass the primary table descriptor returned by GzfDatabaseReader."));
        if (table.root_buffer_id < 0) {
            if (table.record_count != 0U)
                return std::unexpected(invalid_database("An empty GZF table declares a nonzero record count"));
            return {};
        }
        if (table.key_type != 0U && table.key_type != 1U && table.key_type != 2U && table.key_type != 3U &&
            table.key_type != 4U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "The GZF table '" + table.name + "' uses unsupported primary-key Field type " +
                    std::to_string(table.key_type),
                "Add the corresponding Ghidra B-tree key layout to the native record reader."));
        const auto metadata = GzfPackedItemReader::inspect_buffer_file(path);
        if (!metadata)
            return std::unexpected(metadata.error());
        std::ifstream input{path, std::ios::binary};
        if (!input)
            return std::unexpected(io_error("Unable to open the GZF database for table-record traversal"));
        Traversal traversal{input, *metadata};
        std::size_t record_count{};
        const auto streamed = traversal.stream_table(table.root_buffer_id, table, [&](const RawRecord& record) {
            auto fields = decode_record_fields(table, record.bytes);
            if (!fields)
                return core::Result<void>{std::unexpected(fields.error())};
            ++record_count;
            return accept(GzfDatabaseRecord{
                record.has_string_key ? record.string_key : std::to_string(record.key), std::move(*fields)});
        });
        if (!streamed)
            return std::unexpected(streamed.error());
        if (record_count != table.record_count)
            return std::unexpected(invalid_database("The GZF table record count disagrees with its MasterTable descriptor"));
        return {};
    }

    /// Decodes independent row fields concurrently while keeping the packed database scan and sink in key order.
    /// @param path Expanded, validated LocalBufferFile database image.
    /// @param table Primary table descriptor returned by read_table_catalog; secondary indexes are rejected.
    /// @param requested_workers Bounded field-decoding concurrency selected by the consuming migration stage.
    /// @param accept Owner-thread receiver for each decoded row in original B-tree order.
    /// @return Completed row/worker/batch metrics or the first traversal, field, callback, or I/O diagnostic.
    [[nodiscard]] static core::Result<GzfParallelTableTraversalStats> for_each_table_record_parallel(
        const std::filesystem::path& path, const GzfTableDescriptor& table, std::size_t requested_workers,
        const GzfDatabaseRecordHandler& accept) {
        if (requested_workers < 2U) {
            const auto streamed = for_each_table_record(path, table, accept);
            if (!streamed)
                return std::unexpected(streamed.error());
            return GzfParallelTableTraversalStats{table.record_count, 1U, 0.0, 0U};
        }
        if (!accept)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A GZF parallel table traversal requires a record receiver",
                "Provide a callback that consumes each decoded source row."));
        if (table.indexed_column != -1)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Secondary Ghidra index tables are not source entities",
                "Pass the primary table descriptor returned by GzfDatabaseReader."));
        if (table.root_buffer_id < 0) {
            if (table.record_count != 0U)
                return std::unexpected(invalid_database("An empty GZF table declares a nonzero record count"));
            return GzfParallelTableTraversalStats{};
        }
        if (table.key_type != 0U && table.key_type != 1U && table.key_type != 2U && table.key_type != 3U &&
            table.key_type != 4U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "The GZF table '" + table.name + "' uses unsupported primary-key Field type " +
                    std::to_string(table.key_type),
                "Add the corresponding Ghidra B-tree key layout to the native record reader."));
        const auto metadata = GzfPackedItemReader::inspect_buffer_file(path);
        if (!metadata)
            return std::unexpected(metadata.error());
        std::ifstream input{path, std::ios::binary};
        if (!input)
            return std::unexpected(io_error("Unable to open the GZF database for table-record traversal"));
        Traversal traversal{input, *metadata};
        const auto transform = [&table](const RawRecord& record) -> core::Result<GzfDatabaseRecord> {
            const auto fields = decode_record_fields(table, record.bytes);
            if (!fields)
                return std::unexpected(fields.error());
            return GzfDatabaseRecord{
                record.has_string_key ? record.string_key : std::to_string(record.key), std::move(*fields)};
        };
        TableRecordDecodeWorkers workers{requested_workers, transform};
        GzfParallelTableTraversalStats stats;
        stats.worker_count = workers.worker_count();
        if (stats.worker_count < 2U) {
            const auto streamed = for_each_table_record(path, table, accept);
            if (!streamed)
                return std::unexpected(streamed.error());
            stats.records_completed = table.record_count;
            return stats;
        }

        // Raw GZF fields expand to JSON text as they decode. The four-megabyte source cap keeps both the copied
        // packed rows and their larger JSON counterparts inside a small working set; an outlier row runs alone.
        constexpr std::size_t maximum_batch_rows{4'096U};
        constexpr std::size_t maximum_batch_source_bytes{4U * 1024U * 1024U};
        std::vector<RawRecord> batch;
        batch.reserve(maximum_batch_rows);
        std::size_t batch_source_bytes{};
        const auto flush_batch = [&]() -> core::Result<void> {
            if (batch.empty())
                return {};
            const auto started = std::chrono::steady_clock::now();
            auto decoded_rows = workers.transform_batch(batch);
            stats.decode_duration_ms += std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - started).count();
            if (!decoded_rows)
                return std::unexpected(decoded_rows.error());
            std::size_t decoded_payload_bytes{};
            for (const auto& row : *decoded_rows)
                decoded_payload_bytes += row.key.size() + row.fields_json.size();
            const auto batch_overhead = batch.capacity() * sizeof(RawRecord) + decoded_rows->size() *
                (sizeof(std::optional<core::Result<GzfDatabaseRecord>>) + sizeof(GzfDatabaseRecord));
            stats.peak_batch_accounted_bytes = std::max(
                stats.peak_batch_accounted_bytes, batch_source_bytes + decoded_payload_bytes + batch_overhead);
            for (auto& row : *decoded_rows) {
                const auto accepted = accept(std::move(row));
                if (!accepted)
                    return std::unexpected(accepted.error());
                ++stats.records_completed;
            }
            batch.clear();
            batch_source_bytes = 0U;
            return {};
        };
        const auto streamed = traversal.stream_table(
            table.root_buffer_id, table, [&](const RawRecord& record) -> core::Result<void> {
                const auto row_bytes = sizeof(RawRecord) + record.bytes.size() + record.string_key.size();
                if (!batch.empty() && (batch.size() >= maximum_batch_rows ||
                                       row_bytes > maximum_batch_source_bytes -
                                           std::min(batch_source_bytes, maximum_batch_source_bytes))) {
                    const auto flushed = flush_batch();
                    if (!flushed)
                        return flushed;
                }
                batch.push_back(record);
                batch_source_bytes += row_bytes;
                return batch.size() >= maximum_batch_rows || batch_source_bytes >= maximum_batch_source_bytes
                           ? flush_batch()
                           : core::Result<void>{};
            });
        if (!streamed)
            return std::unexpected(streamed.error());
        const auto flushed = flush_batch();
        if (!flushed)
            return std::unexpected(flushed.error());
        if (stats.records_completed != table.record_count)
            return std::unexpected(invalid_database(
                "The GZF table record count disagrees with its parallel traversal result"));
        return stats;
    }

private:
    /// Holds the MasterTable long key and checked serialized fields copied from one leaf record.
    struct RawRecord final {
        /// Long primary key stored in the leaf index.
        std::int64_t key{};
        /// Inline row bytes or the current chained row's bytes, valid only while its synchronous consumer runs.
        std::vector<unsigned char> bytes;
        /// Variable-length UTF-8 key populated only by the VarKeyNode path.
        std::string string_key;
        /// True when the table primary key was decoded from a variable-length string Field.
        bool has_string_key{};
        /// Optional Ghidra ChainedBuffer ID for a DBRecord stored outside its B-tree leaf.
        std::optional<std::int32_t> chained_buffer_id;
    };

    /// Reuses a fixed group of threads to decode bounded record batches without changing source-table ordering.
    ///
    /// GZF table traversal owns the file stream and B-tree path, while independent schema-field decoding can use
    /// multiple cores. One caller publishes a batch and waits for all worker slots before consuming results, so no
    /// source rows or decoded payloads accumulate beyond the reader's explicit batch limits.
    class TableRecordDecodeWorkers final {
    public:
        /// Creates a persistent worker set and binds the immutable table-specific row decoder.
        /// @param requested_workers Maximum number of row decoders to start for this table.
        /// @param transform Decoder that converts one copied source row into its typed JSON fields.
        TableRecordDecodeWorkers(
            std::size_t requested_workers,
            std::function<core::Result<GzfDatabaseRecord>(const RawRecord&)> transform)
            : transform_(std::move(transform)) {
            const auto available = static_cast<std::size_t>(std::thread::hardware_concurrency());
            const auto worker_count = std::clamp(requested_workers, std::size_t{2U},
                                                 std::min(maximum_workers, std::max(available, std::size_t{2U})));
            workers_.reserve(worker_count);
            try {
                for (std::size_t index = 0U; index < worker_count; ++index)
                    workers_.emplace_back([this] { worker_loop(); });
            } catch (...) {
                {
                    std::lock_guard lock{mutex_};
                    stopping_ = true;
                }
                work_available_.notify_all();
                throw;
            }
        }

        /// Stops the worker group only after the owning traversal has finished its last batch.
        ~TableRecordDecodeWorkers() {
            {
                std::lock_guard lock{mutex_};
                stopping_ = true;
            }
            work_available_.notify_all();
        }

        /// Returns the fixed number of live decoder threads owned by this group.
        /// @return Worker count, which is always at least two after successful construction.
        [[nodiscard]] std::size_t worker_count() const noexcept {
            return workers_.size();
        }

        /// Decodes all rows in parallel and returns them in their original B-tree order.
        /// @param batch Stable source-row copies owned by the caller until this method returns.
        /// @return Ordered decoded rows, or the earliest worker error in source-row order.
        [[nodiscard]] core::Result<std::vector<GzfDatabaseRecord>> transform_batch(
            const std::vector<RawRecord>& batch) {
            if (batch.empty())
                return std::vector<GzfDatabaseRecord>{};
            std::unique_lock lock{mutex_};
            batch_ = &batch;
            results_.clear();
            results_.resize(batch.size());
            next_record_.store(0U, std::memory_order_relaxed);
            finished_workers_ = 0U;
            ++generation_;
            work_available_.notify_all();
            batch_finished_.wait(lock, [this] { return finished_workers_ == workers_.size(); });
            batch_ = nullptr;

            std::vector<GzfDatabaseRecord> decoded;
            decoded.reserve(results_.size());
            for (auto& result : results_) {
                if (!result)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unknown,
                        "A GZF field-decoding worker did not return its assigned row",
                        "Retry the migration; include the migration operation ID if the failure persists."));
                if (!*result)
                    return std::unexpected(result->error());
                decoded.push_back(std::move(**result));
            }
            return decoded;
        }

    private:
        /// Claims row indexes until the published batch is complete, preserving results by their source index.
        void worker_loop() {
            std::uint64_t observed_generation{};
            while (true) {
                std::unique_lock lock{mutex_};
                work_available_.wait(lock, [this, observed_generation] {
                    return stopping_ || generation_ != observed_generation;
                });
                if (stopping_)
                    return;
                observed_generation = generation_;
                const auto* batch = batch_;
                lock.unlock();

                while (true) {
                    const auto index = next_record_.fetch_add(1U, std::memory_order_relaxed);
                    if (index >= batch->size())
                        break;
                    try {
                        results_[index].emplace(transform_((*batch)[index]));
                    } catch (const std::exception& error) {
                        results_[index].emplace(std::unexpected(core::Error::make(
                            core::DiagnosticCode::parse_failure,
                            "Unexpected exception while decoding a GZF table row: " + std::string{error.what()},
                            "Verify the source archive and retry the migration.")));
                    } catch (...) {
                        results_[index].emplace(std::unexpected(core::Error::make(
                            core::DiagnosticCode::parse_failure,
                            "A GZF table-row decoder raised a non-standard exception",
                            "Verify the source archive and retry the migration.")));
                    }
                }

                lock.lock();
                if (++finished_workers_ == workers_.size())
                    batch_finished_.notify_one();
            }
        }

        /// Hard cap prevents a large machine from multiplying thread stacks across consecutive source tables.
        static constexpr std::size_t maximum_workers{8U};
        /// Immutable schema-specific conversion invoked independently for each row.
        std::function<core::Result<GzfDatabaseRecord>(const RawRecord&)> transform_;
        /// Persistent workers avoid per-batch thread creation across millions of source records.
        std::vector<std::jthread> workers_;
        /// Serializes batch publication and completion while workers fill disjoint result slots.
        std::mutex mutex_;
        /// Wakes workers when the owner publishes another batch or begins shutdown.
        std::condition_variable work_available_;
        /// Wakes the owner after every worker has drained the active batch.
        std::condition_variable batch_finished_;
        /// Batch storage is borrowed only while transform_batch is waiting for all workers to finish.
        const std::vector<RawRecord>* batch_{};
        /// One independently populated slot per input row preserves deterministic order and isolates errors.
        std::vector<std::optional<core::Result<GzfDatabaseRecord>>> results_;
        /// Workers claim unique slots without contending on the publication mutex.
        std::atomic<std::size_t> next_record_{};
        /// Monotonic signal generation prevents missed wakeups between adjacent batches.
        std::uint64_t generation_{};
        /// Number of workers that completed the currently published batch.
        std::size_t finished_workers_{};
        /// Requests worker shutdown after the owner stops publishing batches.
        bool stopping_{};
    };

    /// Traverses B-tree nodes with bounded block reads and separate cycle protection for catalog and table walks.
    class Traversal final {
        /// Carries only the ordering key needed to validate adjacent streamed B-tree ranges.
        struct StreamKey final {
            /// Numeric LongField or fixed-width primary key, ignored for string keys.
            std::int64_t numeric{};
            /// Variable-length StringField key, ignored for numeric keys.
            std::string text;
            /// Selects the string comparison rule used by this source table.
            bool is_string{};
        };

        /// Summarizes the first and last key emitted by one B-tree subtree.
        struct StreamRange final {
            /// First row key, absent only for a malformed empty leaf/subtree.
            std::optional<StreamKey> first;
            /// Last row key used to reject overlapping child ranges.
            std::optional<StreamKey> last;
        };

        /// Receives one leaf row while its source buffer is still alive.
        using RawRecordHandler = std::function<core::Result<void>(const RawRecord&)>;

    public:
        /// Connects the reader to the file and validated fixed-block layout.
        /// @param input Open database image stream owned by the parent catalog operation.
        /// @param metadata Verified block size and buffer count.
        Traversal(std::ifstream& input, const GzfBufferFileMetadata& metadata) : input_(input), metadata_(metadata) {
            // A valid tree has only a handful of nodes on its active path; reserve once so the hot streamed walk
            // avoids allocating and freeing a tree node for every visited B-tree page.
            active_stream_nodes_.reserve(16U);
        }

        /// Reads the MasterTable subtree from its DBHandle root.
        /// @param root_buffer_id Root buffer ID from parameter zero.
        /// @return All records in ascending B-tree child order.
        [[nodiscard]] core::Result<std::vector<RawRecord>> read(std::int32_t root_buffer_id) {
            auto records = visit(root_buffer_id, nullptr);
            if (!records)
                return std::unexpected(records.error());
            for (auto& record : *records) {
                const auto materialized = materialize_chained_record(record);
                if (!materialized)
                    return std::unexpected(materialized.error());
            }
            return records;
        }

        /// Reads one table tree using its persisted schema to choose a supported leaf layout.
        /// @param root_buffer_id Root node from the table's MasterTable descriptor.
        /// @param table Schema and count metadata for the selected primary table.
        /// @return Ordered serialized records, including decoded variable and fixed record payloads.
        [[nodiscard]] core::Result<std::vector<RawRecord>> read_table(
            std::int32_t root_buffer_id, const GzfTableDescriptor& table) {
            auto records = visit(root_buffer_id, &table);
            if (!records)
                return std::unexpected(records.error());
            for (auto& record : *records) {
                const auto materialized = materialize_chained_record(record);
                if (!materialized)
                    return std::unexpected(materialized.error());
            }
            return records;
        }

        /// Streams one primary table through its B-tree leaves without retaining completed rows.
        /// @param root_buffer_id Root node ID from the checked table descriptor.
        /// @param table Persisted schema that selects key and leaf layouts.
        /// @param accept Synchronous row receiver; callback failure aborts traversal.
        /// @return Success with key order and subtree ranges verified, or the first traversal/callback diagnostic.
        [[nodiscard]] core::Result<void> stream_table(
            std::int32_t root_buffer_id, const GzfTableDescriptor& table, const RawRecordHandler& accept) {
            const auto range = visit_stream(root_buffer_id, &table, accept);
            if (!range)
                return std::unexpected(range.error());
            if (!range->first || !range->last)
                return std::unexpected(invalid_database("A nonempty GZF table root emitted no records"));
            return {};
        }

    private:
        /// Reads a logical DataBuffer and verifies its physical slot and live-buffer prefix.
        /// @param buffer_id Nonnegative DB buffer identifier stored in a table node.
        /// @return Buffer bytes without the LocalBufferFile prefix.
        [[nodiscard]] core::Result<std::vector<unsigned char>> read_buffer(std::int32_t buffer_id) {
            if (buffer_id < 0 || static_cast<std::uint64_t>(buffer_id) >= metadata_.buffer_count)
                return std::unexpected(invalid_database("The GZF B-tree references a buffer outside the file"));
            const auto offset = (static_cast<std::uint64_t>(buffer_id) + 1U) * metadata_.block_size;
            std::array<unsigned char, 5U> prefix{};
            if (!read_at(offset, prefix))
                return std::unexpected(io_error("Unable to read a referenced GZF buffer prefix"));
            if ((prefix[0] & 0x01U) != 0U)
                return std::unexpected(invalid_database("The GZF B-tree references a free database buffer"));
            const auto stored_id = static_cast<std::int32_t>(big_endian(std::span{prefix}.subspan(1U, 4U)));
            if (stored_id != buffer_id)
                return std::unexpected(invalid_database("The GZF buffer prefix ID disagrees with its physical slot"));

            std::vector<unsigned char> data(metadata_.block_size - prefix.size());
            if (!read_at(offset + prefix.size(), data))
                return std::unexpected(io_error("Unable to read a referenced GZF database buffer"));
            return data;
        }

        /// Dispatches one checked node and forwards leaf rows immediately to a caller-owned sink.
        /// @param buffer_id ID of the current node.
        /// @param table Schema descriptor, or null for the MasterTable's long-key tree.
        /// @param accept Synchronous consumer that may stop traversal with a structured error.
        /// @return First/last subtree keys used by parents to verify persisted separator keys.
        [[nodiscard]] core::Result<StreamRange> visit_stream(
            std::int32_t buffer_id, const GzfTableDescriptor* table, const RawRecordHandler& accept) {
            if (std::ranges::find(active_stream_nodes_, buffer_id) != active_stream_nodes_.end())
                return std::unexpected(invalid_database("The GZF B-tree contains a repeated node or cycle"));
            active_stream_nodes_.push_back(buffer_id);
            // Completed sibling nodes do not need a retained global ID set: ordered child ranges reject aliases,
            // while this active-path set catches cycles using memory proportional only to B-tree height.
            const auto visit_node = [&]() -> core::Result<StreamRange> {
                const auto loaded = read_buffer(buffer_id);
                if (!loaded)
                    return std::unexpected(loaded.error());
                const auto& node = *loaded;
                if (node.size() < 5U)
                    return std::unexpected(invalid_database("A GZF B-tree node is shorter than its header"));
                const auto type = node[0];
                const auto count_offset = type == 3U || type == 4U ? 2U : 1U;
                if (count_offset + 4U > node.size())
                    return std::unexpected(
                        invalid_database("A GZF B-tree node is shorter than its type-specific header"));
                const auto count = big_endian(std::span{node}.subspan(count_offset, 4U));
                if (count > node.size())
                    return std::unexpected(invalid_database("A GZF B-tree node key count exceeds its buffer"));
                // Ghidra assigns each node code to a key encoding and leaf/interior layout; the selected schema must agree.
                if (type == 0U && (table == nullptr || table->key_type == 3U))
                    return visit_interior_stream(node, static_cast<std::uint32_t>(count), table, accept);
                if (type == 1U && (table == nullptr || table->key_type == 3U))
                    return stream_leaf(read_leaf(node, static_cast<std::uint32_t>(count)), accept);
                if (type == 2U && table != nullptr && table->key_type == 3U)
                    return stream_leaf(read_fixed_leaf(node, static_cast<std::uint32_t>(count), *table), accept);
                if (type == 3U && table != nullptr && table->key_type == node[1U])
                    return visit_variable_key_interior_stream(node, static_cast<std::uint32_t>(count), *table, accept);
                if (type == 4U && table != nullptr && table->key_type == node[1U])
                    return stream_leaf(read_variable_key_leaf(node, static_cast<std::uint32_t>(count), *table), accept);
                if (type == 5U && table != nullptr && fixed_key_width(table->key_type))
                    return visit_fixed_key_interior_stream(node, static_cast<std::uint32_t>(count), *table, accept);
                if (type == 6U && table != nullptr && fixed_key_width(table->key_type))
                    return stream_leaf(read_fixed_key_variable_leaf(node, static_cast<std::uint32_t>(count), *table), accept);
                if (type == 7U && table != nullptr && fixed_key_width(table->key_type))
                    return stream_leaf(read_fixed_key_fixed_leaf(node, static_cast<std::uint32_t>(count), *table), accept);
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "The GZF table uses a B-tree node type not supported by the native reader",
                    "Add the corresponding Ghidra DB NodeMgr layout to the native record reader."));
            };
            auto result = visit_node();
            active_stream_nodes_.pop_back();
            return result;
        }

        /// Delivers one already bounded leaf buffer and retains only its endpoint keys.
        /// @param rows Decoded source rows from a single LocalBufferFile block.
        /// @param accept Receiver invoked synchronously while the block-local row payload remains valid.
        /// @return Endpoint keys or the leaf decoder/callback error.
        [[nodiscard]] core::Result<StreamRange> stream_leaf(
            core::Result<std::vector<RawRecord>> rows, const RawRecordHandler& accept) {
            if (!rows)
                return std::unexpected(rows.error());
            StreamRange range;
            for (auto& row : *rows) {
                const bool chained = row.chained_buffer_id.has_value();
                const auto materialized = materialize_chained_record(row);
                if (!materialized)
                    return std::unexpected(materialized.error());
                const auto key = stream_key(row);
                if (range.last && !key_less(*range.last, key))
                    return std::unexpected(invalid_database("A GZF B-tree leaf has unordered or repeated keys"));
                const auto accepted = accept(row);
                if (!accepted)
                    return std::unexpected(accepted.error());
                // Chained data is kept only for this synchronous entity consumer, not for the rest of the leaf page.
                if (chained)
                    std::vector<unsigned char>{}.swap(row.bytes);
                if (!range.first)
                    range.first = key;
                range.last = key;
            }
            return range;
        }

        /// Resolves one indirect DBRecord from the already-open database stream.
        /// @param record Row whose leaf entry supplies the ChainedBuffer ID.
        /// @return Success with row bytes ready for parsing, or the first chain integrity diagnostic.
        [[nodiscard]] core::Result<void> materialize_chained_record(RawRecord& record) {
            if (!record.chained_buffer_id)
                return {};
            const auto chained = GzfChainedBufferReader::read(input_, metadata_, *record.chained_buffer_id);
            if (!chained)
                return std::unexpected(chained.error());
            record.bytes.assign(chained->begin(), chained->end());
            record.chained_buffer_id.reset();
            return {};
        }

        /// Traverses long-key interior children in persisted order and checks their separator keys.
        /// @param node Complete logical node bytes.
        /// @param count Child entry count from the node header.
        /// @param table Schema descriptor or null for the MasterTable.
        /// @param accept Row receiver passed down to leaf nodes.
        /// @return Combined range endpoints, or a malformed separator/child-range error.
        [[nodiscard]] core::Result<StreamRange> visit_interior_stream(
            std::span<const unsigned char> node, std::uint32_t count, const GzfTableDescriptor* table,
            const RawRecordHandler& accept) {
            constexpr std::size_t base{5U};
            constexpr std::size_t entry_size{12U};
            if (count == 0U || count > (node.size() - base) / entry_size)
                return std::unexpected(invalid_database("A GZF B-tree interior node has an invalid entry count"));
            StreamRange range;
            std::optional<std::int64_t> previous_min;
            for (std::uint32_t index = 0; index < count; ++index) {
                const auto offset = base + static_cast<std::size_t>(index) * entry_size;
                const auto child_min = std::bit_cast<std::int64_t>(big_endian(node.subspan(offset, 8U)));
                const auto child_id = std::bit_cast<std::int32_t>(
                    static_cast<std::uint32_t>(big_endian(node.subspan(offset + 8U, 4U))));
                if (previous_min && child_min <= *previous_min)
                    return std::unexpected(invalid_database("A GZF B-tree interior node has unordered child keys"));
                previous_min = child_min;
                const auto child = visit_stream(child_id, table, accept);
                if (!child)
                    return std::unexpected(child.error());
                if (!child->first || !child->last || child->first->is_string || child->first->numeric != child_min ||
                    (range.last && !key_less(*range.last, *child->first)))
                    return std::unexpected(invalid_database("A GZF B-tree child range disagrees with its separator key"));
                if (!range.first)
                    range.first = child->first;
                range.last = child->last;
            }
            return range;
        }

        /// Traverses fixed-width-key interior children while validating decoded separator boundaries.
        /// @param node Complete logical node bytes.
        /// @param count Child entry count from the node header.
        /// @param table Persisted descriptor containing the primitive key width.
        /// @param accept Row receiver passed down to leaf nodes.
        /// @return Combined key range endpoints or a malformed child-range diagnostic.
        [[nodiscard]] core::Result<StreamRange> visit_fixed_key_interior_stream(
            std::span<const unsigned char> node, std::uint32_t count, const GzfTableDescriptor& table,
            const RawRecordHandler& accept) {
            constexpr std::size_t base{5U};
            const auto key_width = *fixed_key_width(table.key_type);
            const auto entry_width = key_width + sizeof(std::int32_t);
            if (count == 0U || count > (node.size() - base) / entry_width)
                return std::unexpected(invalid_database("A GZF fixed-key interior node has an invalid entry count"));
            StreamRange range;
            std::optional<std::int64_t> previous_min;
            for (std::uint32_t index = 0U; index < count; ++index) {
                const auto offset = base + static_cast<std::size_t>(index) * entry_width;
                const auto child_min = decode_fixed_key(node.subspan(offset, key_width), table.key_type);
                const auto child_id = std::bit_cast<std::int32_t>(
                    static_cast<std::uint32_t>(big_endian(node.subspan(offset + key_width, sizeof(std::int32_t)))));
                if (previous_min && child_min <= *previous_min)
                    return std::unexpected(invalid_database("A GZF fixed-key interior node has unordered keys"));
                previous_min = child_min;
                const auto child = visit_stream(child_id, &table, accept);
                if (!child)
                    return std::unexpected(child.error());
                if (!child->first || !child->last || child->first->is_string || child->first->numeric != child_min ||
                    (range.last && !key_less(*range.last, *child->first)))
                    return std::unexpected(invalid_database("A GZF fixed-key child range disagrees with its separator"));
                if (!range.first)
                    range.first = child->first;
                range.last = child->last;
            }
            return range;
        }

        /// Traverses variable-length StringField child keys without collecting descendant records.
        /// @param node Complete logical node bytes.
        /// @param count Child entry count stored after the key-type byte.
        /// @param table Persisted descriptor whose key type matches the node.
        /// @param accept Row receiver passed down to leaf nodes.
        /// @return Combined string-key range or a malformed key/child boundary diagnostic.
        [[nodiscard]] core::Result<StreamRange> visit_variable_key_interior_stream(
            std::span<const unsigned char> node, std::uint32_t count, const GzfTableDescriptor& table,
            const RawRecordHandler& accept) {
            constexpr std::size_t base{6U};
            constexpr std::size_t entry_size{8U};
            if (count == 0U || count > (node.size() - base) / entry_size)
                return std::unexpected(invalid_database("A GZF variable-key interior node has an invalid entry count"));
            StreamRange range;
            std::optional<std::string> previous_key;
            for (std::uint32_t index = 0; index < count; ++index) {
                const auto entry = base + static_cast<std::size_t>(index) * entry_size;
                const auto key_offset = std::bit_cast<std::int32_t>(
                    static_cast<std::uint32_t>(big_endian(node.subspan(entry, 4U))));
                const auto child_id = std::bit_cast<std::int32_t>(
                    static_cast<std::uint32_t>(big_endian(node.subspan(entry + 4U, 4U))));
                if (key_offset < static_cast<std::int32_t>(base + count * entry_size) ||
                    static_cast<std::size_t>(key_offset) >= node.size())
                    return std::unexpected(invalid_database("A GZF variable-key interior offset exceeds its data area"));
                std::size_t key_cursor = static_cast<std::size_t>(key_offset);
                const auto key = GzfDatabaseReader::read_string(node, key_cursor);
                if (!key || (previous_key && *key <= *previous_key))
                    return std::unexpected(invalid_database("A GZF variable-key interior node has invalid key order"));
                previous_key = *key;
                const auto child = visit_stream(child_id, &table, accept);
                if (!child)
                    return std::unexpected(child.error());
                if (!child->first || !child->last || !child->first->is_string ||
                    child->first->text != *key || (range.last && !key_less(*range.last, *child->first)))
                    return std::unexpected(invalid_database("A GZF variable-key child range disagrees with its separator"));
                if (!range.first)
                    range.first = child->first;
                range.last = child->last;
            }
            return range;
        }

        /// Converts one raw B-tree key into the compact form retained between streamed child subtrees.
        /// @param record Source row whose primary key must be summarized.
        /// @return Numeric or variable-length string key without copying its record payload.
        [[nodiscard]] static StreamKey stream_key(const RawRecord& record) {
            return StreamKey{record.key, record.string_key, record.has_string_key};
        }

        /// Compares two keys from the same Ghidra table according to its persisted primary-key encoding.
        /// @param left First row key.
        /// @param right Second row key.
        /// @return True only when left precedes right in the table's key order.
        [[nodiscard]] static bool key_less(const StreamKey& left, const StreamKey& right) {
            return left.is_string == right.is_string &&
                   (left.is_string ? left.text < right.text : left.numeric < right.numeric);
        }

        /// Dispatches a checked node to its supported long-key interior or variable-record leaf decoder.
        /// @param buffer_id ID of the current node.
        /// @return Records in key order, rejecting cyclic or aliased node references.
        [[nodiscard]] core::Result<std::vector<RawRecord>> visit(
            std::int32_t buffer_id, const GzfTableDescriptor* table) {
            if (!visited_.insert(buffer_id).second)
                return std::unexpected(invalid_database("The GZF MasterTable B-tree contains a repeated node or cycle"));
            const auto loaded = read_buffer(buffer_id);
            if (!loaded)
                return std::unexpected(loaded.error());
            const auto& node = *loaded;
            if (node.size() < 5U)
                return std::unexpected(invalid_database("A GZF MasterTable node is shorter than its header"));
            const auto type = node[0];
            const auto count_offset = type == 3U || type == 4U ? 2U : 1U;
            if (count_offset + 4U > node.size())
                return std::unexpected(invalid_database("A GZF B-tree node is shorter than its type-specific header"));
            const auto count = big_endian(std::span{node}.subspan(count_offset, 4U));
            if (count > node.size())
                return std::unexpected(invalid_database("A GZF B-tree node key count exceeds its buffer"));
            if (type == 0U && (table == nullptr || table->key_type == 3U))
                return visit_interior(node, static_cast<std::uint32_t>(count), table);
            if (type == 1U && (table == nullptr || table->key_type == 3U))
                return read_leaf(node, static_cast<std::uint32_t>(count));
            if (type == 2U && table != nullptr && table->key_type == 3U)
                return read_fixed_leaf(node, static_cast<std::uint32_t>(count), *table);
            if (type == 3U && table != nullptr && table->key_type == node[1U])
                return visit_variable_key_interior(node, static_cast<std::uint32_t>(count), *table);
            if (type == 4U && table != nullptr && table->key_type == node[1U])
                return read_variable_key_leaf(node, static_cast<std::uint32_t>(count), *table);
            if (type == 5U && table != nullptr && fixed_key_width(table->key_type))
                return visit_fixed_key_interior(node, static_cast<std::uint32_t>(count), *table);
            if (type == 6U && table != nullptr && fixed_key_width(table->key_type))
                return read_fixed_key_variable_leaf(node, static_cast<std::uint32_t>(count), *table);
            if (type == 7U && table != nullptr && fixed_key_width(table->key_type))
                return read_fixed_key_fixed_leaf(node, static_cast<std::uint32_t>(count), *table);
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "The GZF MasterTable uses a B-tree node type not supported by the native reader",
                "Add the corresponding Ghidra DB NodeMgr layout to the native reader."));
        }

        /// Visits children from one type-zero long-key interior node.
        /// @param node Complete logical node bytes.
        /// @param count Child entry count from the node header.
        /// @return Concatenated child records with boundary ordering validated.
        [[nodiscard]] core::Result<std::vector<RawRecord>> visit_interior(
            std::span<const unsigned char> node, std::uint32_t count, const GzfTableDescriptor* table) {
            constexpr std::size_t base{5U};
            constexpr std::size_t entry_size{12U};
            if (count == 0U || count > (node.size() - base) / entry_size)
                return std::unexpected(invalid_database("A GZF MasterTable interior node has an invalid entry count"));
            std::vector<RawRecord> result;
            std::optional<std::int64_t> previous_min;
            for (std::uint32_t index = 0; index < count; ++index) {
                const auto offset = base + static_cast<std::size_t>(index) * entry_size;
                const auto child_min = std::bit_cast<std::int64_t>(big_endian(node.subspan(offset, 8U)));
                const auto child_id = std::bit_cast<std::int32_t>(
                    static_cast<std::uint32_t>(big_endian(node.subspan(offset + 8U, 4U))));
                if (previous_min && child_min <= *previous_min)
                    return std::unexpected(invalid_database("A GZF MasterTable interior node has unordered child keys"));
                previous_min = child_min;

                auto child = visit(child_id, table);
                if (!child)
                    return std::unexpected(child.error());
                if (child->empty() || child->front().key != child_min)
                    return std::unexpected(invalid_database("A GZF MasterTable child key does not match its first record"));
                if (!result.empty() && child->front().key <= result.back().key)
                    return std::unexpected(invalid_database("GZF MasterTable child ranges overlap or are unordered"));
                result.insert(result.end(), std::make_move_iterator(child->begin()), std::make_move_iterator(child->end()));
            }
            return result;
        }

        /// Visits child ranges from a fixed-width-key interior node using the persisted primitive Field width.
        /// @param node Complete logical node bytes.
        /// @param count Child entry count from the node header.
        /// @param table Table descriptor that identifies the signed fixed-width key type.
        /// @return Ordered child rows or an invalid key, link, or child-range diagnostic.
        [[nodiscard]] core::Result<std::vector<RawRecord>> visit_fixed_key_interior(
            std::span<const unsigned char> node, std::uint32_t count, const GzfTableDescriptor& table) {
            constexpr std::size_t base{5U};
            const auto key_width = *fixed_key_width(table.key_type);
            const auto entry_width = key_width + sizeof(std::int32_t);
            if (count == 0U || count > (node.size() - base) / entry_width)
                return std::unexpected(invalid_database("A GZF fixed-key interior node has an invalid entry count"));
            std::vector<RawRecord> result;
            std::optional<std::int64_t> previous_min;
            for (std::uint32_t index = 0U; index < count; ++index) {
                const auto offset = base + static_cast<std::size_t>(index) * entry_width;
                const auto child_min = decode_fixed_key(node.subspan(offset, key_width), table.key_type);
                const auto child_id = std::bit_cast<std::int32_t>(
                    static_cast<std::uint32_t>(big_endian(node.subspan(offset + key_width, sizeof(std::int32_t)))));
                if (previous_min && child_min <= *previous_min)
                    return std::unexpected(invalid_database("A GZF fixed-key interior node has unordered keys"));
                previous_min = child_min;
                auto child = visit(child_id, &table);
                if (!child)
                    return std::unexpected(child.error());
                if (child->empty() || child->front().key != child_min ||
                    (!result.empty() && child->front().key <= result.back().key))
                    return std::unexpected(invalid_database("A GZF fixed-key child range disagrees with its first row"));
                result.insert(result.end(), std::make_move_iterator(child->begin()), std::make_move_iterator(child->end()));
            }
            return result;
        }

        /// Decodes inline rows and records only buffer IDs for indirect type-one long-key rows.
        /// @param node Complete logical leaf bytes.
        /// @param count Number of leaf entries.
        /// @return Records in ascending key order with record ranges checked.
        [[nodiscard]] core::Result<std::vector<RawRecord>> read_leaf(
            std::span<const unsigned char> node, std::uint32_t count) {
            constexpr std::size_t header{13U};
            constexpr std::size_t entry_size{13U};
            if (node.size() < header || count > (node.size() - header) / entry_size)
                return std::unexpected(invalid_database("A GZF MasterTable variable leaf entry count exceeds its buffer"));
            const auto data_start = header + static_cast<std::size_t>(count) * entry_size;
            std::vector<std::int32_t> offsets;
            std::vector<RawRecord> result;
            offsets.reserve(count);
            result.reserve(count);
            std::optional<std::int64_t> previous_key;
            for (std::uint32_t index = 0; index < count; ++index) {
                const auto offset = header + static_cast<std::size_t>(index) * entry_size;
                const auto key = std::bit_cast<std::int64_t>(big_endian(node.subspan(offset, 8U)));
                const auto record_offset = std::bit_cast<std::int32_t>(
                    static_cast<std::uint32_t>(big_endian(node.subspan(offset + 8U, 4U))));
                if ((previous_key && key <= *previous_key) ||
                    record_offset < static_cast<std::int32_t>(data_start) ||
                    static_cast<std::size_t>(record_offset) >= node.size())
                    return std::unexpected(invalid_database("A GZF MasterTable leaf has an invalid key or record offset"));
                previous_key = key;
                offsets.push_back(record_offset);
                RawRecord record{key, {}};
                // Ghidra stores the chain's buffer ID in this slot when the indirect flag is set.
                if (node[offset + 12U] != 0U) {
                    const auto position = static_cast<std::size_t>(record_offset);
                    if (node.size() - position < sizeof(std::int32_t))
                        return std::unexpected(invalid_database(
                            "A GZF indirect long-key record has a truncated ChainedBuffer ID"));
                    record.chained_buffer_id = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(
                        big_endian(node.subspan(position, sizeof(std::int32_t)))));
                }
                result.push_back(std::move(record));
            }

            // Ghidra stores leaf records from the end of a buffer toward the entry array; adjacent offsets delimit data.
            for (std::size_t index = 0; index < result.size(); ++index) {
                const auto begin = static_cast<std::size_t>(offsets[index]);
                const auto end = index == 0U ? node.size() : static_cast<std::size_t>(offsets[index - 1U]);
                if (begin >= end)
                    return std::unexpected(invalid_database("A GZF MasterTable leaf has overlapping record payloads"));
                if (result[index].chained_buffer_id) {
                    if (end - begin < sizeof(std::int32_t))
                        return std::unexpected(invalid_database(
                            "A GZF indirect long-key record exceeds its leaf entry range"));
                    continue;
                }
                result[index].bytes.assign(node.begin() + static_cast<std::ptrdiff_t>(begin),
                                           node.begin() + static_cast<std::ptrdiff_t>(end));
            }
            return result;
        }

        /// Reads a type-three variable-key interior node and visits its string-keyed children in order.
        /// @param node Complete logical B-tree node.
        /// @param count Child entry count stored after the key-type byte.
        /// @param table Persisted descriptor whose key type must match the node.
        /// @return Ordered child records or a malformed offset, key, or child-link diagnostic.
        [[nodiscard]] core::Result<std::vector<RawRecord>> visit_variable_key_interior(
            std::span<const unsigned char> node, std::uint32_t count, const GzfTableDescriptor& table) {
            constexpr std::size_t base{6U};
            constexpr std::size_t entry_size{8U};
            if (count == 0U || count > (node.size() - base) / entry_size)
                return std::unexpected(invalid_database("A GZF variable-key interior node has an invalid entry count"));
            std::vector<RawRecord> result;
            std::optional<std::string> previous_key;
            for (std::uint32_t index = 0; index < count; ++index) {
                const auto entry = base + static_cast<std::size_t>(index) * entry_size;
                const auto key_offset = std::bit_cast<std::int32_t>(
                    static_cast<std::uint32_t>(big_endian(node.subspan(entry, 4U))));
                const auto child_id = std::bit_cast<std::int32_t>(
                    static_cast<std::uint32_t>(big_endian(node.subspan(entry + 4U, 4U))));
                if (key_offset < static_cast<std::int32_t>(base + count * entry_size) ||
                    static_cast<std::size_t>(key_offset) >= node.size())
                    return std::unexpected(invalid_database("A GZF variable-key interior offset exceeds its data area"));
                std::size_t key_cursor = static_cast<std::size_t>(key_offset);
                const auto key = GzfDatabaseReader::read_string(node, key_cursor);
                if (!key || (previous_key && *key <= *previous_key))
                    return std::unexpected(invalid_database("A GZF variable-key interior node has an invalid key order"));
                previous_key = *key;
                auto child = visit(child_id, &table);
                if (!child)
                    return std::unexpected(child.error());
                if (child->empty() || !child->front().has_string_key || child->front().string_key != *key ||
                    (!result.empty() && child->front().string_key <= result.back().string_key))
                    return std::unexpected(invalid_database("A GZF variable-key child range disagrees with its first record"));
                result.insert(result.end(), std::make_move_iterator(child->begin()), std::make_move_iterator(child->end()));
            }
            return result;
        }

        /// Reads a type-four variable-key leaf and separates keys from inline fields or indirect chain IDs.
        /// @param node Complete logical leaf buffer.
        /// @param count Number of variable key and record entries.
        /// @param table Persisted schema and primary-key encoding.
        /// @return String-keyed records in ascending order, or an offset/chain-ID error.
        [[nodiscard]] core::Result<std::vector<RawRecord>> read_variable_key_leaf(
            std::span<const unsigned char> node, std::uint32_t count, const GzfTableDescriptor& table) {
            constexpr std::size_t header{14U};
            constexpr std::size_t entry_size{5U};
            if (node.size() < header || count > (node.size() - header) / entry_size)
                return std::unexpected(invalid_database("A GZF variable-key leaf entry count exceeds its buffer"));
            const auto data_start = header + static_cast<std::size_t>(count) * entry_size;
            std::vector<std::int32_t> offsets;
            std::vector<RawRecord> result;
            offsets.reserve(count);
            result.reserve(count);
            std::optional<std::string> previous_key;
            for (std::uint32_t index = 0; index < count; ++index) {
                const auto entry = header + static_cast<std::size_t>(index) * entry_size;
                const auto key_offset = std::bit_cast<std::int32_t>(
                    static_cast<std::uint32_t>(big_endian(node.subspan(entry, 4U))));
                if (key_offset < static_cast<std::int32_t>(data_start) ||
                    static_cast<std::size_t>(key_offset) >= node.size())
                    return std::unexpected(invalid_database("A GZF variable-key leaf offset exceeds its data area"));
                std::size_t key_cursor = static_cast<std::size_t>(key_offset);
                const auto key = GzfDatabaseReader::read_string(node, key_cursor);
                if (!key || (previous_key && *key <= *previous_key))
                    return std::unexpected(invalid_database("A GZF variable-key leaf has an invalid key order"));
                previous_key = *key;
                offsets.push_back(key_offset);
                RawRecord record{0, {}, *key, true};
                // Defer the chain lookup until the serialized variable key has located the row-data slot.
                if (node[entry + 4U] != 0U)
                    record.chained_buffer_id = 0;
                result.push_back(std::move(record));
            }
            for (std::size_t index = 0; index < result.size(); ++index) {
                const auto begin = static_cast<std::size_t>(offsets[index]);
                const auto end = index == 0U ? node.size() : static_cast<std::size_t>(offsets[index - 1U]);
                std::size_t key_cursor = begin;
                const auto key = GzfDatabaseReader::read_string(node, key_cursor);
                if (!key || key_cursor >= end)
                    return std::unexpected(invalid_database("A GZF variable-key leaf record has no field payload"));
                if (result[index].chained_buffer_id) {
                    if (end - key_cursor < sizeof(std::int32_t))
                        return std::unexpected(invalid_database(
                            "A GZF indirect variable-key record has a truncated ChainedBuffer ID"));
                    result[index].chained_buffer_id = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(
                        big_endian(node.subspan(key_cursor, sizeof(std::int32_t)))));
                    continue;
                }
                result[index].bytes.assign(node.begin() + static_cast<std::ptrdiff_t>(key_cursor),
                                           node.begin() + static_cast<std::ptrdiff_t>(end));
            }
            return result;
        }

        /// Copies fixed-size records from a type-two long-key leaf using the persisted column widths.
        /// @param node Complete logical node bytes.
        /// @param count Number of fixed-width key/record entries.
        /// @param table Table schema used to calculate the fixed record width.
        /// @return Rows in ascending key order, or a schema/layout mismatch error.
        [[nodiscard]] core::Result<std::vector<RawRecord>> read_fixed_leaf(
            std::span<const unsigned char> node, std::uint32_t count, const GzfTableDescriptor& table) {
            constexpr std::size_t header{13U};
            if (node.size() < header)
                return std::unexpected(invalid_database("A GZF fixed-record leaf is shorter than its header"));
            const auto record_width = fixed_record_width(table);
            if (!record_width)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "A GZF fixed-record node has variable-length or extended fields",
                    "Use a variable-record node layout for this Ghidra table schema."));
            const auto entry_size = 8U + *record_width;
            if (entry_size == 0U || count > (node.size() - header) / entry_size)
                return std::unexpected(invalid_database("A GZF fixed-record leaf entry count exceeds its buffer"));
            std::vector<RawRecord> result;
            result.reserve(count);
            std::optional<std::int64_t> previous_key;
            for (std::uint32_t index = 0; index < count; ++index) {
                const auto offset = header + static_cast<std::size_t>(index) * entry_size;
                const auto key = std::bit_cast<std::int64_t>(big_endian(node.subspan(offset, 8U)));
                if (previous_key && key <= *previous_key)
                    return std::unexpected(invalid_database("A GZF fixed-record leaf has unordered keys"));
                previous_key = key;
                RawRecord record{key, {}};
                const auto field_begin = offset + 8U;
                record.bytes.assign(node.begin() + static_cast<std::ptrdiff_t>(field_begin),
                                    node.begin() + static_cast<std::ptrdiff_t>(field_begin + *record_width));
                result.push_back(std::move(record));
            }
            return result;
        }

        /// Reads fixed-key variable-record leaves, deferring Ghidra's indirect rows to the streaming callback.
        /// @param node Complete logical leaf buffer.
        /// @param count Number of key and record-offset entries.
        /// @param table Persisted schema used to decode keys and records.
        /// @return Ordered rows, or an invalid offset, indirect-storage, or record-range error.
        [[nodiscard]] core::Result<std::vector<RawRecord>> read_fixed_key_variable_leaf(
            std::span<const unsigned char> node, std::uint32_t count, const GzfTableDescriptor& table) {
            constexpr std::size_t header{13U};
            const auto key_width = *fixed_key_width(table.key_type);
            const auto entry_width = key_width + sizeof(std::int32_t) + 1U;
            if (node.size() < header || count > (node.size() - header) / entry_width)
                return std::unexpected(invalid_database("A GZF fixed-key variable leaf count exceeds its buffer"));
            const auto data_start = header + static_cast<std::size_t>(count) * entry_width;
            std::vector<std::size_t> offsets;
            std::vector<RawRecord> result;
            offsets.reserve(count);
            result.reserve(count);
            std::optional<std::int64_t> previous_key;
            for (std::uint32_t index = 0U; index < count; ++index) {
                const auto entry = header + static_cast<std::size_t>(index) * entry_width;
                const auto key = decode_fixed_key(node.subspan(entry, key_width), table.key_type);
                const auto record_offset = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(
                    big_endian(node.subspan(entry + key_width, sizeof(std::int32_t)))));
                if ((previous_key && key <= *previous_key) || record_offset < static_cast<std::int32_t>(data_start) ||
                    static_cast<std::size_t>(record_offset) >= node.size())
                    return std::unexpected(invalid_database("A GZF fixed-key variable leaf has an invalid key or offset"));
                previous_key = key;
                offsets.push_back(static_cast<std::size_t>(record_offset));
                RawRecord record{key, {}};
                // The row slot contains a buffer ID rather than inline schema bytes for indirect records.
                if (node[entry + key_width + sizeof(std::int32_t)] != 0U) {
                    const auto position = static_cast<std::size_t>(record_offset);
                    if (node.size() - position < sizeof(std::int32_t))
                        return std::unexpected(invalid_database(
                            "A GZF indirect fixed-key record has a truncated ChainedBuffer ID"));
                    record.chained_buffer_id = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(
                        big_endian(node.subspan(position, sizeof(std::int32_t)))));
                }
                result.push_back(std::move(record));
            }
            for (std::size_t index = 0U; index < result.size(); ++index) {
                const auto begin = offsets[index];
                const auto end = index == 0U ? node.size() : offsets[index - 1U];
                if (begin >= end)
                    return std::unexpected(invalid_database("A GZF fixed-key variable leaf has overlapping records"));
                if (result[index].chained_buffer_id) {
                    if (end - begin < sizeof(std::int32_t))
                        return std::unexpected(invalid_database(
                            "A GZF indirect fixed-key record exceeds its leaf entry range"));
                    continue;
                }
                result[index].bytes.assign(node.begin() + static_cast<std::ptrdiff_t>(begin),
                                           node.begin() + static_cast<std::ptrdiff_t>(end));
            }
            return result;
        }

        /// Reads fixed-width DBRecord leaves keyed by a Ghidra primitive fixed-width Field.
        /// @param node Complete logical leaf buffer.
        /// @param count Number of fixed key and record entries.
        /// @param table Descriptor supplying key and record widths.
        /// @return Ordered rows or a malformed node/schema error.
        [[nodiscard]] core::Result<std::vector<RawRecord>> read_fixed_key_fixed_leaf(
            std::span<const unsigned char> node, std::uint32_t count, const GzfTableDescriptor& table) {
            constexpr std::size_t header{13U};
            const auto key_width = *fixed_key_width(table.key_type);
            const auto record_width = fixed_record_width(table);
            if (node.size() < header)
                return std::unexpected(invalid_database("A GZF fixed-key fixed leaf is shorter than its header"));
            if (!record_width)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "A GZF fixed-key fixed leaf has variable or extended fields",
                    "Add the variable-record node interpretation for this Ghidra schema."));
            const auto entry_width = key_width + *record_width;
            if (count > (node.size() - header) / entry_width)
                return std::unexpected(invalid_database("A GZF fixed-key fixed leaf count exceeds its buffer"));
            std::vector<RawRecord> result;
            result.reserve(count);
            std::optional<std::int64_t> previous_key;
            for (std::uint32_t index = 0U; index < count; ++index) {
                const auto offset = header + static_cast<std::size_t>(index) * entry_width;
                const auto key = decode_fixed_key(node.subspan(offset, key_width), table.key_type);
                if (previous_key && key <= *previous_key)
                    return std::unexpected(invalid_database("A GZF fixed-key fixed leaf has unordered keys"));
                previous_key = key;
                RawRecord record{key, {}};
                const auto field_begin = offset + key_width;
                record.bytes.assign(node.begin() + static_cast<std::ptrdiff_t>(field_begin),
                                    node.begin() + static_cast<std::ptrdiff_t>(field_begin + *record_width));
                result.push_back(std::move(record));
            }
            return result;
        }

        /// Reads one exact database image byte range through the shared random-access stream.
        /// @param offset Absolute .gbf byte position.
        /// @param output Span receiving the requested bytes.
        /// @return True only if every requested byte was read.
        [[nodiscard]] bool read_at(std::uint64_t offset, std::span<unsigned char> output) {
            if (offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()) ||
                output.size() > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max()))
                return false;
            input_.clear();
            input_.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
            if (!input_)
                return false;
            input_.read(reinterpret_cast<char*>(output.data()), static_cast<std::streamsize>(output.size()));
            return input_.gcount() == static_cast<std::streamsize>(output.size());
        }

        /// Stream used for bounded reads of B-tree buffers.
        std::ifstream& input_;
        /// Validated fixed-block image layout.
        const GzfBufferFileMetadata& metadata_;
        /// IDs materialized by the small MasterTable catalog traversal, protecting it against cyclic or shared nodes.
        std::set<std::int32_t> visited_;
        /// IDs on the current streaming recursion path; vector storage is reused and bounded by B-tree height.
        std::vector<std::int32_t> active_stream_nodes_;
    };

    /// Returns the serialized key width for Ghidra's fixed-width primitive key Fields.
    /// @param key_type Persisted Ghidra Field key type from TableRecord.
    /// @return Byte, Short, or Int width, or no value for variable and long keys.
    [[nodiscard]] static std::optional<std::size_t> fixed_key_width(std::uint8_t key_type) noexcept {
        switch (key_type & 0x0fU) {
        case 0U:
            return 1U;
        case 1U:
            return 2U;
        case 2U:
            return 4U;
        default:
            return std::nullopt;
        }
    }

    /// Decodes a signed primitive key according to Ghidra ByteField, ShortField, and IntField comparison rules.
    /// @param bytes Big-endian key bytes copied from a fixed-key B-tree node.
    /// @param key_type Persisted primitive key type.
    /// @return Signed numeric key used for monotonicity and record identity checks.
    [[nodiscard]] static std::int64_t decode_fixed_key(
        std::span<const unsigned char> bytes, std::uint8_t key_type) noexcept {
        const auto raw = big_endian(bytes);
        switch (key_type & 0x0fU) {
        case 0U:
            return static_cast<std::int8_t>(raw);
        case 1U:
            return static_cast<std::int16_t>(raw);
        default:
            return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(raw));
        }
    }

    /// Computes the fixed-width byte size for a schema with no variable columns or extensions.
    /// @param table Ghidra table descriptor whose raw field encoding is checked.
    /// @return Byte count or no value when this schema cannot use a fixed-record node.
    [[nodiscard]] static std::optional<std::size_t> fixed_record_width(const GzfTableDescriptor& table) noexcept {
        if (table.field_types.size() != table.field_count)
            return std::nullopt;
        std::size_t result{};
        for (const auto encoded : table.field_types) {
            switch (encoded & 0x0fU) {
            case 0U:
            case 6U:
                result += 1U;
                break;
            case 1U:
                result += 2U;
                break;
            case 2U:
                result += 4U;
                break;
            case 3U:
                result += 8U;
                break;
            case 7U:
                result += 10U;
                break;
            default:
                return std::nullopt;
            }
        }
        return result;
    }

    /// Decodes one variable or fixed DBRecord payload into named JSON values using its persisted Ghidra schema.
    /// @param table Table descriptor providing source field names, widths, and sparse-column extensions.
    /// @param bytes Serialized record fields with the primary key already removed by the B-tree leaf reader.
    /// @return JSON array string or a malformed/unsupported field encoding error.
    [[nodiscard]] static core::Result<std::string> decode_record_fields(
        const GzfTableDescriptor& table, std::span<const unsigned char> bytes) {
        using Json = nlohmann::json;
        if (table.field_names.size() != static_cast<std::size_t>(table.field_count) + 1U ||
            table.field_types.size() < table.field_count)
            return std::unexpected(invalid_database("A GZF table descriptor has an inconsistent field schema"));

        std::set<std::size_t> sparse_columns;
        if (table.field_types.size() > table.field_count) {
            std::size_t extension_cursor = table.field_count;
            if (table.field_types[extension_cursor++] != 0xffU || extension_cursor >= table.field_types.size() ||
                table.field_types[extension_cursor++] != 1U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "The GZF table schema contains an unsupported field extension",
                    "Add the corresponding Ghidra Schema field extension to the native reader."));
            while (extension_cursor < table.field_types.size() && table.field_types[extension_cursor] != 0xffU) {
                const auto column = table.field_types[extension_cursor++];
                if (column > 0x7fU || column >= table.field_count || !sparse_columns.insert(column).second)
                    return std::unexpected(invalid_database("A GZF sparse-column extension contains an invalid index"));
            }
            if (extension_cursor != table.field_types.size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "The GZF table schema contains more than one field extension",
                    "Add the corresponding Ghidra Schema field extension to the native reader."));
        }

        std::vector<Json> values(table.field_count, Json{});
        std::size_t cursor{};
        for (std::size_t column = 0; column < table.field_count; ++column) {
            if (sparse_columns.contains(column))
                continue;
            const auto decoded = decode_field_value(table.field_types[column], bytes, cursor);
            if (!decoded)
                return std::unexpected(decoded.error());
            values[column] = *decoded;
        }
        if (!sparse_columns.empty()) {
            if (cursor >= bytes.size())
                return std::unexpected(invalid_database("A GZF sparse record is missing its sparse-field count"));
            const auto sparse_count = bytes[cursor++];
            if (sparse_count > sparse_columns.size())
                return std::unexpected(invalid_database("A GZF sparse record declares too many sparse columns"));
            std::set<std::size_t> observed_columns;
            for (std::uint8_t entry = 0; entry < sparse_count; ++entry) {
                if (cursor >= bytes.size())
                    return std::unexpected(invalid_database("A GZF sparse record is truncated before a column index"));
                const auto column = static_cast<std::size_t>(bytes[cursor++]);
                if (!sparse_columns.contains(column) || !observed_columns.insert(column).second)
                    return std::unexpected(invalid_database("A GZF sparse record references an invalid or repeated column"));
                const auto decoded = decode_field_value(table.field_types[column], bytes, cursor);
                if (!decoded)
                    return std::unexpected(decoded.error());
                values[column] = *decoded;
            }
        }
        // Variable-record leaf slots may include retained free-space bytes after schema fields. Ghidra DBRecord.read
        // stops after the schema-defined values, so these trailing leaf bytes are allocation slack, not extra fields.
        Json fields = Json::array();
        for (std::size_t column = 0; column < table.field_count; ++column)
            fields.push_back(Json{{"name", table.field_names[column + 1U]},
                                  {"type", table.field_types[column]},
                                  {"value", std::move(values[column])}});
        try {
            return fields.dump();
        } catch (const Json::exception&) {
            return std::unexpected(invalid_database("A GZF DBRecord contains a field value that cannot be encoded as JSON"));
        }
    }

    /// Decodes one Ghidra Field value and advances a checked DBRecord cursor.
    /// @param encoded Field type byte stored in the table schema.
    /// @param bytes Serialized record fields.
    /// @param cursor In/out offset into the record.
    /// @return JSON value or an unsupported-type/truncated-field diagnostic.
    [[nodiscard]] static core::Result<nlohmann::json> decode_field_value(
        std::uint8_t encoded, std::span<const unsigned char> bytes, std::size_t& cursor) {
        using Json = nlohmann::json;
        const auto type = static_cast<std::uint8_t>(encoded & 0x0fU);
        if (type == 4U || type == 5U) {
            const auto length = read_i32(bytes, cursor);
            if (!length)
                return std::unexpected(invalid_database("A GZF variable field is missing its four-byte length"));
            if (*length < 0)
                return Json{};
            if (cursor > bytes.size() || static_cast<std::uint64_t>(*length) > bytes.size() - cursor)
                return std::unexpected(invalid_database("A GZF variable field length exceeds its record payload"));
            const auto size = static_cast<std::size_t>(*length);
            if (type == 4U) {
                std::string value{reinterpret_cast<const char*>(bytes.data() + cursor), size};
                cursor += size;
                return Json{std::move(value)};
            }
            const auto value = hex_bytes(bytes.subspan(cursor, size));
            cursor += size;
            return Json{{"encoding", "hex"}, {"data", value}};
        }
        const std::size_t width = (type == 0U || type == 6U) ? 1U
                                  : type == 1U                 ? 2U
                                  : type == 2U                 ? 4U
                                  : type == 3U                 ? 8U
                                  : type == 7U                 ? 10U
                                                              : 0U;
        if (width == 0U || cursor > bytes.size() || width > bytes.size() - cursor)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "The GZF DBRecord contains an unsupported or truncated Field type",
                "Add the corresponding Ghidra Field encoding to the native record decoder."));
        if (type == 6U) {
            const bool value = bytes[cursor] != 0U;
            ++cursor;
            return Json{value};
        }
        if (type == 7U) {
            const auto value = hex_bytes(bytes.subspan(cursor, width));
            cursor += width;
            return Json{{"encoding", "hex"}, {"data", value}};
        }
        const auto value = big_endian(bytes.subspan(cursor, width));
        cursor += width;
        if (type == 0U)
            return Json{static_cast<std::int8_t>(value)};
        if (type == 1U)
            return Json{static_cast<std::int16_t>(value)};
        if (type == 2U)
            return Json{std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(value))};
        return Json{std::bit_cast<std::int64_t>(value)};
    }

    /// Converts binary Ghidra Field contents to a stable lowercase hexadecimal string.
    /// @param bytes Raw field bytes.
    /// @return Two hexadecimal digits for each input byte.
    [[nodiscard]] static std::string hex_bytes(std::span<const unsigned char> bytes) {
        constexpr std::string_view digits{"0123456789abcdef"};
        std::string result;
        result.reserve(bytes.size() * 2U);
        for (const auto byte : bytes) {
            result.push_back(digits[byte >> 4U]);
            result.push_back(digits[byte & 0x0fU]);
        }
        return result;
    }

    /// Decodes one record using the nine-field schema declared by Ghidra TableRecord.
    /// @param record MasterTable record payload and long key.
    /// @return Table descriptor or a malformed-record/schema error.
    [[nodiscard]] static core::Result<GzfTableDescriptor> decode_table_record(const RawRecord& record) {
        std::size_t cursor{};
        const auto name = read_string(record.bytes, cursor);
        const auto version = read_i32(record.bytes, cursor);
        const auto root = read_i32(record.bytes, cursor);
        const auto key_type = read_u8(record.bytes, cursor);
        const auto types = read_binary(record.bytes, cursor);
        const auto packed_names = read_string(record.bytes, cursor);
        const auto index_column = read_i32(record.bytes, cursor);
        const auto max_key = read_i64(record.bytes, cursor);
        const auto record_count = read_i32(record.bytes, cursor);
        if (!name || name->empty() || !version || !root || !key_type || !types || !packed_names || !index_column ||
            !max_key || !record_count || *root < -1 || *record_count < 0)
            return std::unexpected(invalid_database("A GZF MasterTable record does not match TableRecord's nine-field schema"));
        const auto names = split_names(*packed_names);
        if (!names)
            return std::unexpected(names.error());
        const auto field_count = count_schema_fields(*types);
        if (!field_count || names->size() != *field_count + 1U)
            return std::unexpected(invalid_database("A GZF table schema has different field-type and field-name counts"));
        return GzfTableDescriptor{record.key, *name, *version, *root, *key_type, std::move(*types),
                                  std::move(*names), static_cast<std::uint32_t>(*field_count), *index_column, *max_key,
                                  static_cast<std::uint32_t>(*record_count)};
    }

    /// Counts data columns before the optional 0xff schema extension marker.
    /// @param encoded Ghidra Schema.getEncodedFieldTypes output from the MasterTable record.
    /// @return The number of serialized DBRecord columns, excluding the primary key and extension payload.
    [[nodiscard]] static std::optional<std::size_t> count_schema_fields(
        std::span<const std::uint8_t> encoded) noexcept {
        const auto extension = std::ranges::find(encoded, std::uint8_t{0xffU});
        return static_cast<std::size_t>(std::distance(encoded.begin(), extension));
    }

    /// Reads a length-prefixed UTF-8 string field and advances the record cursor.
    /// @param bytes Serialized DBRecord fields.
    /// @param cursor In/out byte offset.
    /// @return String field or no value for a null/truncated field.
    [[nodiscard]] static std::optional<std::string> read_string(
        std::span<const unsigned char> bytes, std::size_t& cursor) {
        const auto length = read_i32(bytes, cursor);
        if (!length || *length < 0 || cursor > bytes.size() ||
            static_cast<std::uint64_t>(*length) > bytes.size() - cursor)
            return std::nullopt;
        std::string value{reinterpret_cast<const char*>(bytes.data() + cursor), static_cast<std::size_t>(*length)};
        cursor += static_cast<std::size_t>(*length);
        return value;
    }

    /// Reads a length-prefixed byte-array field and advances the record cursor.
    /// @param bytes Serialized DBRecord fields.
    /// @param cursor In/out byte offset.
    /// @return Field bytes or no value for a null/truncated field.
    [[nodiscard]] static std::optional<std::vector<std::uint8_t>> read_binary(
        std::span<const unsigned char> bytes, std::size_t& cursor) {
        const auto length = read_i32(bytes, cursor);
        if (!length || *length < 0 || cursor > bytes.size() ||
            static_cast<std::uint64_t>(*length) > bytes.size() - cursor)
            return std::nullopt;
        const auto end = cursor + static_cast<std::size_t>(*length);
        std::vector<std::uint8_t> value;
        value.reserve(static_cast<std::size_t>(*length));
        for (; cursor < end; ++cursor)
            value.push_back(bytes[cursor]);
        return value;
    }

    /// Splits a packed Ghidra schema name string into its key and column names.
    /// @param packed TableRecord FieldNames, whose first name describes the primary key.
    /// @return Nonempty ordered names or an invalid-schema error.
    [[nodiscard]] static core::Result<std::vector<std::string>> split_names(std::string_view packed) {
        std::vector<std::string> names;
        std::size_t first{};
        while (true) {
            const auto separator = packed.find(';', first);
            const auto last = separator == std::string_view::npos ? packed.size() : separator;
            // Ghidra uses StringTokenizer here, which skips empty tokens and the trailing separator emitted by
            // Schema.getPackedFieldNames; preserving that behavior avoids inventing a phantom final column.
            if (last != first)
                names.emplace_back(packed.substr(first, last - first));
            if (separator == std::string_view::npos)
                break;
            first = separator + 1U;
        }
        if (names.empty())
            return std::unexpected(invalid_database("A GZF schema contains no key-field name"));
        return names;
    }

    /// Reads a signed big-endian 32-bit field from a serialized record.
    /// @param bytes Serialized DBRecord fields.
    /// @param cursor In/out byte offset.
    /// @return Decoded integer or no value if the record is truncated.
    [[nodiscard]] static std::optional<std::int32_t> read_i32(
        std::span<const unsigned char> bytes, std::size_t& cursor) noexcept {
        if (cursor > bytes.size() || bytes.size() - cursor < 4U)
            return std::nullopt;
        const auto value = std::bit_cast<std::int32_t>(
            static_cast<std::uint32_t>(big_endian(bytes.subspan(cursor, 4U))));
        cursor += 4U;
        return value;
    }

    /// Reads a signed big-endian 64-bit field from a serialized record.
    /// @param bytes Serialized DBRecord fields.
    /// @param cursor In/out byte offset.
    /// @return Decoded integer or no value if the record is truncated.
    [[nodiscard]] static std::optional<std::int64_t> read_i64(
        std::span<const unsigned char> bytes, std::size_t& cursor) noexcept {
        if (cursor > bytes.size() || bytes.size() - cursor < 8U)
            return std::nullopt;
        const auto value = std::bit_cast<std::int64_t>(big_endian(bytes.subspan(cursor, 8U)));
        cursor += 8U;
        return value;
    }

    /// Reads a single encoded schema byte from a serialized record.
    /// @param bytes Serialized DBRecord fields.
    /// @param cursor In/out byte offset.
    /// @return Byte value or no value if the record is truncated.
    [[nodiscard]] static std::optional<std::uint8_t> read_u8(
        std::span<const unsigned char> bytes, std::size_t& cursor) noexcept {
        if (cursor >= bytes.size())
            return std::nullopt;
        return bytes[cursor++];
    }

    /// Decodes a big-endian unsigned integer from an exact-width source span.
    /// @param bytes One to eight bytes in Ghidra's big-endian field order.
    /// @return Unsigned integer retaining the encoded bit pattern.
    [[nodiscard]] static std::uint64_t big_endian(std::span<const unsigned char> bytes) noexcept {
        std::uint64_t value{};
        for (const auto byte : bytes)
            value = (value << 8U) | byte;
        return value;
    }

    /// Creates an actionable invalid-input diagnostic without exposing database payload bytes.
    /// @param message Structural failure found while reading the Ghidra MasterTable.
    /// @return Invalid-argument error recommending a fresh Program archive.
    [[nodiscard]] static core::Error invalid_database(std::string message) {
        return core::Error::make(core::DiagnosticCode::invalid_argument, std::move(message),
                                 "Open the source in Ghidra and create a fresh packed Program archive.");
    }

    /// Creates an actionable file-access diagnostic for the temporary database image.
    /// @param message I/O failure at a bounded random-access read.
    /// @return I/O error without source payload content.
    [[nodiscard]] static core::Error io_error(std::string message) {
        return core::Error::make(core::DiagnosticCode::io_failure, std::move(message),
                                 "Check source and temporary-directory access, then retry the migration.");
    }
};

} // namespace recode::services::migrators::ghidra::gzf
