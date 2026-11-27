/// This module disassembles Ghidra-style entry points and restores function records for external entries.
/// It owns the bridge from PE memory and export metadata into native flow decoding, then publishes the entry
/// functions that Ghidra's EntryPointAnalyzer creates after disassembly. Function body repair for loader placeholders
/// remains in this analyzer; other function discovery belongs to downstream analyzers.
export module analyzer_disassemble_entry_points;

import analyzer;
import analyzer_reference;
import recode.observability.telemetry;
import std;

/// Owns the entry-point disassembly analyzer declaration and implementation.
export namespace recode::analyzer {
class DisassembleEntryPointsAnalyzer final : public Analyzer {
public:
    /// Returns the Ghidra analyzer name and block-analysis priority.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Processes new memory and external-entry events.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;

namespace {

/// Reorders native PE addresses to match Java's current Ghidra `HashSet<Address>` traversal.
/// @param insertion_order Unique or repeated RAM addresses in the order they were inserted into the Java set.
/// @return Addresses in ascending Java HashMap bucket order, preserving insertion order within a bucket.
/// @remarks PE uses Ghidra's generic `ram` space (`"ram".hashCode() ^ TYPE_RAM == 0x1b81f`). The mirrored hash
///           and power-of-two table sizing match `GenericAddress`, `HashMap.hash()`, and the default HashSet load
///           factor; reproducing this order preserves which overlapping provider body wins during repair.
/// Reconstructs Java HashSet iteration for Ghidra's Address keys, including table growth and tree-bin splitting.
/// @param insertion_order Unique or repeated RAM addresses in the order they were added to the Java set.
/// @return Addresses in the final HashMap bucket and TreeNode linked-list traversal order.
/// @remarks GenericAddress.hashCode(), HashMap.hash(), the 0.75 load factor, treeification, and resize splitting are
///          modeled because Ghidra iterates these sets directly when disassembling and repairing functions.
class JavaAddressHashSetOrder final {
    static constexpr std::size_t no_node = std::numeric_limits<std::size_t>::max();
    static constexpr std::size_t treeify_threshold = 8U;
    static constexpr std::size_t untreeify_threshold = 6U;
    static constexpr std::size_t minimum_treeify_capacity = 64U;

    struct Node final {
        Address address{};
        std::uint32_t hash{};
        std::size_t parent{no_node};
        std::size_t left{no_node};
        std::size_t right{no_node};
        std::size_t previous{no_node};
        std::size_t next{no_node};
        bool red{};
    };

    struct Chain final {
        std::size_t head{no_node};
        std::size_t tail{no_node};
        std::size_t count{};
    };

public:
    /// Simulates insertion and returns the table's bucket/list walk.
    [[nodiscard]] std::vector<Address> order(std::span<const Address> insertion_order) {
        nodes_.reserve(insertion_order.size());
        for (const Address address : insertion_order) {
            insert(address);
        }

        std::vector<Address> result;
        result.reserve(nodes_.size());
        for (std::size_t bucket = 0U; bucket < table_.size(); ++bucket) {
            std::size_t visited{};
            for (std::size_t node = table_[bucket]; node != no_node && visited < nodes_.size();
                 node = nodes_[node].next, ++visited) {
                result.push_back(nodes_[node].address);
            }
        }
        // Keep analysis bounded if a future JDK behavior change invalidates this simulator's linked-list model.
        // Missing entries retain insertion order so a simulator regression cannot turn into an unbounded walk.
        if (result.size() != nodes_.size()) {
            std::unordered_set<Address> emitted(result.begin(), result.end());
            for (const Node& node : nodes_) {
                if (emitted.insert(node.address).second) {
                    result.push_back(node.address);
                }
            }
        }
        return result;
    }

private:
    [[nodiscard]] static std::uint32_t address_hash(Address address) noexcept {
        const auto low = static_cast<std::uint32_t>(address);
        const auto high = static_cast<std::uint32_t>(address >> 32U);
        // GenericAddress: ("ram".hashCode() ^ TYPE_RAM) << 16 ^ (offsetHigh ^ offsetLow).
        const std::uint32_t raw_hash = 0xB81F0000U ^ high ^ low;
        // HashMap.hash(): h ^ (h >>> 16).
        return raw_hash ^ (raw_hash >> 16U);
    }

    [[nodiscard]] int compare(std::size_t left, std::size_t right) const noexcept {
        // TreeNode compares hashes as signed Java ints, then Comparable Address keys within equal hashes.
        const std::uint32_t left_signed_order = nodes_[left].hash ^ 0x80000000U;
        const std::uint32_t right_signed_order = nodes_[right].hash ^ 0x80000000U;
        if (left_signed_order != right_signed_order) {
            return left_signed_order < right_signed_order ? -1 : 1;
        }
        return nodes_[left].address < nodes_[right].address ? -1
             : nodes_[left].address > nodes_[right].address ? 1
                                                            : 0;
    }

    [[nodiscard]] std::size_t rotate_left(std::size_t root, std::size_t pivot) noexcept {
        const std::size_t right = nodes_[pivot].right;
        nodes_[pivot].right = nodes_[right].left;
        if (nodes_[right].left != no_node) {
            nodes_[nodes_[right].left].parent = pivot;
        }
        nodes_[right].parent = nodes_[pivot].parent;
        if (nodes_[pivot].parent == no_node) {
            root = right;
        } else if (pivot == nodes_[nodes_[pivot].parent].left) {
            nodes_[nodes_[pivot].parent].left = right;
        } else {
            nodes_[nodes_[pivot].parent].right = right;
        }
        nodes_[right].left = pivot;
        nodes_[pivot].parent = right;
        return root;
    }

    [[nodiscard]] std::size_t rotate_right(std::size_t root, std::size_t pivot) noexcept {
        const std::size_t left = nodes_[pivot].left;
        nodes_[pivot].left = nodes_[left].right;
        if (nodes_[left].right != no_node) {
            nodes_[nodes_[left].right].parent = pivot;
        }
        nodes_[left].parent = nodes_[pivot].parent;
        if (nodes_[pivot].parent == no_node) {
            root = left;
        } else if (pivot == nodes_[nodes_[pivot].parent].right) {
            nodes_[nodes_[pivot].parent].right = left;
        } else {
            nodes_[nodes_[pivot].parent].left = left;
        }
        nodes_[left].right = pivot;
        nodes_[pivot].parent = left;
        return root;
    }

    [[nodiscard]] std::size_t balance_insertion(std::size_t root, std::size_t node) noexcept {
        nodes_[node].red = true;
        while (node != root && nodes_[node].parent != no_node && nodes_[nodes_[node].parent].red) {
            const std::size_t parent = nodes_[node].parent;
            const std::size_t grandparent = nodes_[parent].parent;
            if (grandparent == no_node) {
                break;
            }
            if (parent == nodes_[grandparent].left) {
                const std::size_t uncle = nodes_[grandparent].right;
                if (uncle != no_node && nodes_[uncle].red) {
                    nodes_[parent].red = false;
                    nodes_[uncle].red = false;
                    nodes_[grandparent].red = true;
                    node = grandparent;
                } else {
                    if (node == nodes_[parent].right) {
                        node = parent;
                        root = rotate_left(root, node);
                    }
                    const std::size_t current_parent = nodes_[node].parent;
                    const std::size_t current_grandparent = nodes_[current_parent].parent;
                    nodes_[current_parent].red = false;
                    nodes_[current_grandparent].red = true;
                    root = rotate_right(root, current_grandparent);
                }
            } else {
                const std::size_t uncle = nodes_[grandparent].left;
                if (uncle != no_node && nodes_[uncle].red) {
                    nodes_[parent].red = false;
                    nodes_[uncle].red = false;
                    nodes_[grandparent].red = true;
                    node = grandparent;
                } else {
                    if (node == nodes_[parent].left) {
                        node = parent;
                        root = rotate_right(root, node);
                    }
                    const std::size_t current_parent = nodes_[node].parent;
                    const std::size_t current_grandparent = nodes_[current_parent].parent;
                    nodes_[current_parent].red = false;
                    nodes_[current_grandparent].red = true;
                    root = rotate_left(root, current_grandparent);
                }
            }
        }
        nodes_[root].red = false;
        return root;
    }

    [[nodiscard]] std::size_t insert_tree_node(std::size_t root, std::size_t node, bool link_after_parent) {
        if (root == no_node) {
            nodes_[node].parent = no_node;
            nodes_[node].red = false;
            return node;
        }
        std::size_t parent = root;
        for (std::size_t depth = 0U; depth < nodes_.size(); ++depth) {
            const int order = compare(node, parent);
            if (order == 0) {
                return root;
            }
            const bool insert_left = order < 0;
            const std::size_t child = insert_left ? nodes_[parent].left : nodes_[parent].right;
            if (child == no_node) {
                nodes_[node].parent = parent;
                if (insert_left) {
                    nodes_[parent].left = node;
                } else {
                    nodes_[parent].right = node;
                }
                if (link_after_parent) {
                    nodes_[node].previous = parent;
                    nodes_[node].next = nodes_[parent].next;
                    if (nodes_[parent].next != no_node) {
                        nodes_[nodes_[parent].next].previous = node;
                    }
                    nodes_[parent].next = node;
                }
                return balance_insertion(root, node);
            }
            parent = child;
        }
        return root;
    }

    [[nodiscard]] std::size_t move_root_to_front(std::size_t root, std::size_t head) noexcept {
        if (root == no_node || root == head) {
            return head;
        }
        const std::size_t previous = nodes_[root].previous;
        const std::size_t next = nodes_[root].next;
        if (next != no_node) {
            nodes_[next].previous = previous;
        }
        if (previous != no_node) {
            nodes_[previous].next = next;
        }
        nodes_[root].previous = no_node;
        nodes_[root].next = head;
        if (head != no_node) {
            nodes_[head].previous = root;
        }
        return root;
    }

    void rebuild_tree_bin(std::size_t bucket) {
        std::size_t root = no_node;
        std::size_t node = table_[bucket];
        for (std::size_t visited = 0U; node != no_node && visited < nodes_.size(); ++visited) {
            const std::size_t next = nodes_[node].next;
            nodes_[node].parent = no_node;
            nodes_[node].left = no_node;
            nodes_[node].right = no_node;
            nodes_[node].red = false;
            root = insert_tree_node(root, node, false);
            node = next;
        }
        table_[bucket] = move_root_to_front(root, table_[bucket]);
        tree_bins_[bucket] = true;
    }

    void clear_tree_bin(std::size_t bucket) noexcept {
        std::size_t node = table_[bucket];
        for (std::size_t visited = 0U; node != no_node && visited < nodes_.size(); ++visited) {
            const std::size_t next = nodes_[node].next;
            nodes_[node].parent = no_node;
            nodes_[node].left = no_node;
            nodes_[node].right = no_node;
            nodes_[node].red = false;
            node = next;
        }
        tree_bins_[bucket] = false;
    }

    [[nodiscard]] std::pair<Chain, Chain> split_chain(std::size_t head, std::size_t bit) noexcept {
        Chain low;
        Chain high;
        std::size_t node = head;
        for (std::size_t visited = 0U; node != no_node && visited < nodes_.size(); ++visited) {
            const std::size_t next = nodes_[node].next;
            Chain& chain = (nodes_[node].hash & bit) != 0U ? high : low;
            nodes_[node].previous = chain.tail;
            nodes_[node].next = no_node;
            if (chain.tail != no_node) {
                nodes_[chain.tail].next = node;
            } else {
                chain.head = node;
            }
            chain.tail = node;
            ++chain.count;
            node = next;
        }
        return {low, high};
    }

    void set_split_chain(std::size_t bucket, const Chain& chain, bool tree) noexcept {
        table_[bucket] = chain.head;
        tree_bins_[bucket] = tree;
    }

    void resize_table() {
        constexpr std::size_t maximum_capacity = std::size_t{1U} << 30U;
        if (table_.size() >= maximum_capacity) {
            threshold_ = std::numeric_limits<std::size_t>::max();
            return;
        }
        const std::size_t old_capacity = table_.size();
        const std::size_t new_capacity = old_capacity == 0U ? 16U : old_capacity << 1U;
        std::vector<std::size_t> old_table = std::move(table_);
        std::vector<bool> old_tree_bins = std::move(tree_bins_);
        table_.assign(new_capacity, no_node);
        tree_bins_.assign(new_capacity, false);
        threshold_ = new_capacity - new_capacity / 4U;
        if (old_capacity == 0U) {
            return;
        }

        for (std::size_t bucket = 0U; bucket < old_capacity; ++bucket) {
            const std::size_t head = old_table[bucket];
            if (head == no_node) {
                continue;
            }
            const auto [low, high] = split_chain(head, static_cast<std::uint32_t>(old_capacity));
            const std::size_t high_bucket = bucket + old_capacity;
            if (!old_tree_bins[bucket]) {
                set_split_chain(bucket, low, false);
                set_split_chain(high_bucket, high, false);
                continue;
            }

            if (low.count == 0U || high.count == 0U) {
                const Chain& only = low.count == 0U ? high : low;
                const std::size_t only_bucket = low.count == 0U ? high_bucket : bucket;
                set_split_chain(only_bucket, only, true);
                continue;
            }

            set_split_chain(bucket, low, low.count > untreeify_threshold);
            set_split_chain(high_bucket, high, high.count > untreeify_threshold);
            if (low.count > untreeify_threshold) {
                rebuild_tree_bin(bucket);
            } else {
                clear_tree_bin(bucket);
            }
            if (high.count > untreeify_threshold) {
                rebuild_tree_bin(high_bucket);
            } else {
                clear_tree_bin(high_bucket);
            }
        }
    }

    void insert(Address address) {
        if (table_.empty()) {
            resize_table();
        }
        const std::uint32_t hash = address_hash(address);
        const std::size_t bucket = hash & (table_.size() - 1U);
        const std::size_t node = nodes_.size();
        nodes_.push_back(Node{.address = address, .hash = hash});

        if (table_[bucket] == no_node) {
            table_[bucket] = node;
        } else if (tree_bins_[bucket]) {
            std::size_t root = insert_tree_node(table_[bucket], node, true);
            table_[bucket] = move_root_to_front(root, table_[bucket]);
        } else {
            std::size_t tail = table_[bucket];
            std::size_t bin_count = 1U;
            while (nodes_[tail].next != no_node && bin_count <= nodes_.size()) {
                tail = nodes_[tail].next;
                ++bin_count;
            }
            nodes_[tail].next = node;
            nodes_[node].previous = tail;
            if (bin_count >= treeify_threshold) {
                if (table_.size() < minimum_treeify_capacity) {
                    resize_table();
                } else {
                    rebuild_tree_bin(bucket);
                }
            }
        }

        ++size_;
        if (size_ > threshold_) {
            resize_table();
        }
    }

    std::vector<Node> nodes_;
    std::vector<std::size_t> table_;
    std::vector<bool> tree_bins_;
    std::size_t size_{};
    std::size_t threshold_{};
};

/// Reorders a set's insertion sequence using the Ghidra/JDK HashSet iteration model.
[[nodiscard]] std::vector<Address> ghidra_address_set_iteration_order(std::vector<Address> insertion_order) {
    std::unordered_set<Address> seen;
    seen.reserve(insertion_order.size());
    std::erase_if(insertion_order, [&seen](Address address) { return !seen.insert(address).second; });
    return JavaAddressHashSetOrder{}.order(insertion_order);
}

/// Identifies reference types for which Ghidra's `ReferenceType.isJump()` returns true.
/// @param kind Native reference kind whose control-flow category should be tested.
/// @return True for conditional, unconditional, or computed jumps; calls and data references return false.
[[nodiscard]] bool is_ghidra_jump_reference(ReferenceKind kind) noexcept {
    return kind == ReferenceKind::conditional_jump || kind == ReferenceKind::unconditional_jump ||
           kind == ReferenceKind::computed_jump;
}

/// Indexes non-forwarded export labels for exact local-entry promotion.
/// @param context Loaded PE and listing state supplying stable exported-name storage.
/// @return Address-to-name views whose lifetime is bounded by the owning analysis context.
/// @remarks PE export aliases keep their first parser-order name; callers apply it only to the exact exported entry.
[[nodiscard]] std::unordered_map<Address, std::string_view> exported_function_names(const AnalysisContext& context) {
    std::unordered_map<Address, std::string_view> names;
    const auto& exports = context.image().exported_symbols();
    names.reserve(exports.size());
    for (const auto& symbol : exports) {
        if (!symbol.forwarded && symbol.name && !symbol.name->empty()) {
            names.try_emplace(symbol.address_va, *symbol.name);
        }
    }
    return names;
}

/// Records the same post-disassembly entry classification that Ghidra emits for each seed phase.
void report_disassembly_candidate(AnalysisContext& context, Address entry, std::string_view phase) {
    const bool instruction_decoded = context.instructions().contains(entry);
    // Ghidra marks the primary image-entry symbol as an external entry point even when it is not a PE export.
    const bool external_entry = context.external_entries().contains(entry) || context.image().entry_point_va() == entry;
    const Function* const owner = context.function_containing(entry);
    const std::string owner_entry = owner == nullptr ? std::string{} : std::format("{:x}", owner->entry);

    std::string_view outcome = "rejected";
    std::string_view reason = "entry_instruction_missing_after_disassembly";
    if (instruction_decoded) {
        if (!external_entry) {
            reason = "entry_is_not_external";
        } else if (owner != nullptr) {
            reason = "entry_already_owned_by_function";
        } else {
            outcome = "scheduled";
            reason = "decoded_external_entry_not_owned_by_function";
        }
    }

    const FunctionCandidateDecisionFacts facts{
        {"phase", std::string{phase}},
        {"instruction_decoded", instruction_decoded ? "true" : "false"},
        {"external_entry", external_entry ? "true" : "false"},
        {"owner_entry", owner_entry},
    };
    context.report_function_candidate_decision_with_facts(entry, "Disassemble Entry Points", outcome, reason,
                                                          facts);
}

} // namespace

/// Returns the EntryPointAnalyzer name and its byte-analysis priority.
AnalyzerDescriptor DisassembleEntryPointsAnalyzer::descriptor() const {
    return {"Disassemble Entry Points", 200, {EventKind::memory_added}, {}};
}

/// Disassembles newly covered seeds and promotes decoded external entries into functions.
/// @param context Shared listing, memory map, symbols, and executable metadata for this analysis run.
/// @param events Coalesced mutations; bulk memory ranges expose external entries anywhere in imported executable
///               blocks, while point events keep single-address scheduling bounded.
/// @param cancellation Cooperative cancellation state checked between entry-flow expansions.
/// @post Decoded instructions and references are committed; decoded external entries without an owning function are
///       promoted, and completed one-byte placeholder bodies are repaired.
void DisassembleEntryPointsAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                             CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    // Relevant methods: added(), doDisassembly(), processDoLaterSet().
    telemetry::Span span{"analyzer.disassemble_entry_points", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().disassemble_entry_points);
    span.attribute("recode.analyzer.machine", pe::machine_name(context.image().coff_header().machine));
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    std::size_t memory_events{};
    std::size_t memory_range_count{};
    std::size_t code_map_seed_count{};
    std::size_t code_map_instructions_decoded{};
    std::size_t range_covered_placeholder_count{};
    std::size_t requested_seed_addresses{};
    std::size_t duplicate_seed_addresses{};
    std::size_t executable_seeds{};
    std::size_t non_executable_instructions_added{};
    std::size_t range_external_entry_count{};
    std::size_t external_entry_functions_created{};
    std::size_t external_entry_function_names_applied{};
    std::size_t non_disassemblable_seeds{};
    std::size_t flow_attempts{};
    std::size_t seeds_with_new_instructions{};
    std::size_t reused_seed_flows{};
    std::size_t single_byte_function_candidates{};
    std::size_t single_byte_functions_without_code{};
    std::size_t single_byte_functions_with_incomplete_flow{};
    std::size_t function_body_repair_attempts{};
    std::size_t function_bodies_repaired{};
    std::size_t function_body_recreate_candidates{};
    std::size_t function_body_recreate_additional_candidates{};
    std::size_t progress_checkpoint_count{};
    std::size_t seeds_completed{};
    std::uint64_t flow_addresses_examined{};
    std::size_t instructions_before = context.instructions().size();
    std::size_t references_before = context.references().size();
    const std::uint64_t body_overlap_edits_before = context.rebuilt_body_overlap_owner_edit_count();
    bool cancelled = false;
    if (!context.options().disassemble_entry_points) {
        span.result("disabled");
        return;
    }
    std::set<Address> seeds;
    std::set<Address> external_entry_candidates;
    std::set<Address> placeholder_candidates;
    const auto is_preserved_metadata_seed = [&context](Address address) {
        if (context.image().entry_point_va() == address || context.external_entries().contains(address)) {
            return true;
        }
        if (const auto& tls = context.image().tls(); tls &&
            std::ranges::find(tls->callback_addresses, address) != tls->callback_addresses.end()) {
            return true;
        }
        return std::ranges::any_of(context.image().exception_functions(), [address](const auto& runtime) {
            return !runtime.chained_function && runtime.begin_va == address;
        });
    };
    // AutoAnalysisManager converts PE entry metadata and explicit caller seeds
    // into memory events. Consuming those addresses, rather than rebuilding a
    // global metadata set here, preserves EntryPointAnalyzer's event scope.
    for (const auto& event : events) {
        if (event.kind == EventKind::external_entry_added) {
            requested_seed_addresses += event.addresses.size();
            for (const Address address : event.addresses) {
                // A newly exported entry may arrive after its containing memory block was already analyzed.
                if (context.external_entries().contains(address) && context.image().is_executable(address)) {
                    external_entry_candidates.insert(address);
                    seeds.insert(address);
                }
            }
            continue;
        }
        if (event.kind != EventKind::memory_added) {
            continue;
        }
        ++memory_events;
        requested_seed_addresses += event.addresses.size();
        memory_range_count += event.memory_ranges.size();
        for (const Address address : event.addresses) {
            const bool memory_range_anchor = std::ranges::any_of(
                                            event.memory_ranges,
                                            [address](const AddressRange& range) { return range.start == address; }) ||
                                        std::ranges::any_of(
                                            event.external_memory_ranges,
                                            [address](const AddressRange& range) { return range.start == address; });
            if (memory_range_anchor && !is_preserved_metadata_seed(address)) {
                // Range starts announce newly mapped blocks in either address space; they are not PE code seeds
                // unless image metadata also names that exact address. Other event points remain explicit seeds.
                continue;
            }
            const auto old_size = seeds.size();
            seeds.insert(address);
            duplicate_seed_addresses += seeds.size() == old_size ? 1U : 0U;
        }
    }

    // Ghidra's PE loader marks the image entry point in Program.CODE_MAP_NAME. EntryPointAnalyzer decodes that
    // importer-provided code map before it scans placeholders or processes ordinary code symbols. The native PE
    // image currently exposes the same marker as entry_point_va(), so preserve the phase boundary explicitly.
    if (const auto code_map_entry = context.image().entry_point_va(); code_map_entry.has_value()) {
        ++code_map_seed_count;
        if (context.can_disassemble_entry_seed(*code_map_entry)) {
            ++executable_seeds;
            ++flow_attempts;
            const auto existing = context.instructions().find(*code_map_entry);
            reused_seed_flows += existing != context.instructions().end() && existing->second.flow_expanded ? 1U : 0U;
            const auto decoded = context.disassemble_flow(
                *code_map_entry, &cancellation,
                [&context, &flow_addresses_examined](const DisassemblyFlowProgress& progress) {
                    flow_addresses_examined = progress.addresses_examined;
                    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                        .analyzer = "Disassemble Entry Points",
                        .phase = "disassembling PE CodeMap entry",
                        .completed = progress.addresses_examined,
                        .total = 0U,
                        .instructions_examined = progress.instructions_decoded,
                        .references_examined = 0U,
                        .functions_examined = 0U,
                        .is_final = progress.finished || progress.cancelled,
                    });
                }, {}, true);
            code_map_instructions_decoded += decoded;
            seeds_with_new_instructions += decoded > 0U ? 1U : 0U;
            cancelled = cancellation.is_cancelled();
            // EntryPointAnalyzer.doDisassembly() creates a function for an external-entry seed in the importer
            // code map immediately after its flow is decoded. The PE code map currently has the image entry point
            // as its only seed; creating it here preserves the Java phase boundary and ensures later analyzers see
            // the same function_added event before ordinary external-symbol and reference work begins.
            const auto image_entry = context.image().entry_point_va();
            const bool code_map_seed_is_external_entry = context.external_entries().contains(*code_map_entry) ||
                                                          (image_entry && *image_entry == *code_map_entry);
            if (code_map_seed_is_external_entry && context.instructions().contains(*code_map_entry) &&
                context.function_containing(*code_map_entry) == nullptr) {
                context.report_function_candidate_decision(*code_map_entry, "Disassemble Entry Points", "scheduled",
                                                           "decoded_external_entry_not_owned_by_function");
                static_cast<void>(context.create_function(*code_map_entry, {}, "Disassemble Entry Points"));
            }
        } else {
            ++non_disassemblable_seeds;
        }
        report_disassembly_candidate(context, *code_map_entry, "code_map");
    }

    placeholder_candidates.insert(seeds.begin(), seeds.end());
    const auto has_single_byte_function_body = [](const Function& function) {
        return function.body_ranges.size() == 1U && function.body_ranges.front().start == function.entry &&
               function.body_ranges.front().end == function.entry;
    };
    for (const auto& event : events) {
        if (event.kind != EventKind::memory_added) {
            continue;
        }
        for (const AddressRange& range : event.memory_ranges) {
            auto external_entry = context.external_entries().lower_bound(range.start);
            while (external_entry != context.external_entries().end() && *external_entry <= range.end) {
                // Ghidra scans every external-entry symbol inside the newly added executable address set.
                if (context.image().is_executable(*external_entry)) {
                    external_entry_candidates.insert(*external_entry);
                    seeds.insert(*external_entry);
                    ++range_external_entry_count;
                }
                ++external_entry;
            }
            auto function = context.functions().lower_bound(range.start);
            while (function != context.functions().end() && function->first <= range.end) {
                // Ghidra's findDummyFunctions schedules only one-byte function bodies for later boundary repair.
                if (context.image().is_executable(function->first) &&
                    has_single_byte_function_body(function->second) &&
                    placeholder_candidates.insert(function->first).second) {
                    // Decode each covered placeholder before the shared body-repair phase.
                    seeds.insert(function->first);
                    ++range_covered_placeholder_count;
                }
                ++function;
            }
        }
        const auto included_in_memory_set = [&event](Address address) {
            return std::ranges::any_of(event.memory_ranges, [address](const AddressRange& range) {
                return address >= range.start && address <= range.end;
            });
        };
        // Ghidra's EntryPointAnalyzer searches the full imported AddressSet for code labels instead of receiving
        // PE metadata as extra point events. Recover the equivalent native seeds from image metadata here.
        if (const auto entry = context.image().entry_point_va(); entry &&
            context.image().is_executable(*entry) && included_in_memory_set(*entry)) {
            seeds.insert(*entry);
        }
        for (const auto& symbol : context.image().exported_symbols()) {
            if (!symbol.forwarded && context.image().is_executable(symbol.address_va) &&
                included_in_memory_set(symbol.address_va)) {
                seeds.insert(symbol.address_va);
            }
        }
        if (const auto& tls = context.image().tls(); tls) {
            for (const Address callback : tls->callback_addresses) {
                if (context.image().is_executable(callback) && included_in_memory_set(callback)) {
                    seeds.insert(callback);
                }
            }
        }
    }

    // Point events can name a placeholder outside a bulk range; Ghidra still places its one-byte body on the redo set.
    std::vector<Address> placeholder_function_entries;
    for (const Address candidate : placeholder_candidates) {
        const auto function = context.functions().find(candidate);
        if (function != context.functions().end() && has_single_byte_function_body(function->second)) {
            // Only the loader's one-byte dummy body is eligible for the later body-repair set.
            placeholder_function_entries.push_back(candidate);
        }
    }

    // Ghidra's dummy set contains the one-byte provider functions whose entry instruction was not defined when this
    // callback reached findDummyFunctions. Preserve that phase input before the following flows decode any entries.
    std::vector<Address> dummy_placeholder_entries;
    for (const Address entry : placeholder_function_entries) {
        if (!context.instructions().contains(entry)) {
            dummy_placeholder_entries.push_back(entry);
        }
    }
    const auto dummy_placeholder_decision_order = ghidra_address_set_iteration_order(dummy_placeholder_entries);

    // Ghidra fully disassembles its dummy-function set before it gathers and validates code-label seeds. Preserve
    // that phase boundary so an export reached from an existing placeholder flow is not promoted as a fresh entry.
    std::vector<Address> ordered_seeds;
    ordered_seeds.reserve(seeds.size());
    for (const Address entry : placeholder_function_entries) {
        if (seeds.contains(entry)) {
            ordered_seeds.push_back(entry);
        }
    }
    const std::size_t placeholder_seed_count = ordered_seeds.size();
    for (const Address entry : seeds) {
        if (!std::binary_search(placeholder_function_entries.begin(), placeholder_function_entries.end(), entry)) {
            ordered_seeds.push_back(entry);
        }
    }
    const bool single_external_entry_fast_path =
        std::ranges::any_of(events, [](const AnalysisEvent& event) { return event.kind == EventKind::memory_added; }) &&
        external_entry_candidates.size() == 1U && seeds.size() == 1U &&
        seeds.contains(*external_entry_candidates.begin());
    std::set<Address> predecoded_external_entries;
    const auto capture_predecoded_external_entries = [&context, &external_entry_candidates,
                                                      &predecoded_external_entries]() {
        for (const Address candidate : external_entry_candidates) {
            if (context.instructions().contains(candidate)) {
                predecoded_external_entries.insert(candidate);
            }
        }
    };
    const std::vector<Address> external_validation_order = ghidra_address_set_iteration_order(
        std::vector<Address>(external_entry_candidates.begin(), external_entry_candidates.end()));
    std::unordered_map<Address, std::string_view> exported_names;
    if (!external_entry_candidates.empty()) {
        exported_names = exported_function_names(context);
    }
    std::set<Address> pseudo_validated_external_entries;
    bool external_seed_validation_completed = false;
    const auto validate_external_entry_seeds = [&]() {
        if (cancelled || external_seed_validation_completed) {
            return;
        }
        for (const Address entry : external_entry_candidates) {
            const FunctionCandidateDecisionFacts facts{
                {"primary_symbol_source", "IMPORTED"},
                {"primary_symbol_type", context.function_at(entry) == nullptr ? "Label" : "Function"},
                {"primary_symbol_external_entry", "true"},
            };
            context.report_entry_point_seed_decision(entry, "discovery", "added_to_do_now",
                                                     "code_label_in_new_memory", facts);
        }
        if (single_external_entry_fast_path) {
            // EntryPointAnalyzer bypasses suspect-symbol validation when its doNow set contains exactly one external
            // entry. It still submits that address to the subsequent doDisassembly() callback.
            external_seed_validation_completed = true;
            return;
        }
        for (const Address entry : external_validation_order) {
            const bool already_defined = predecoded_external_entries.contains(entry) ||
                                        context.instructions().contains(entry) || context.data().contains(entry);
            if (already_defined) {
                const FunctionCandidateDecisionFacts facts{
                    {"primary_symbol_source", "IMPORTED"},
                    {"primary_symbol_type", context.function_at(entry) == nullptr ? "Label" : "Function"},
                    {"primary_symbol_external_entry", "true"},
                };
                // Outside Ghidra's one-entry fast path, preserve its traced removal while validating a multi-seed set.
                context.report_entry_point_seed_decision(entry, "validation", "skipped",
                                                         "entry_already_defined_before_seed_disassembly", facts);
                continue;
            }

            const auto proof = validate_pseudo_subroutine(context, entry, cancellation);
            if (proof.cancelled) {
                cancelled = true;
                break;
            }
            const FunctionCandidateDecisionFacts facts{
                {"primary_symbol_source", "IMPORTED"},
                {"primary_symbol_type", "Label"},
                {"primary_symbol_external_entry", "true"},
                {"pseudo_valid_instruction_count", std::to_string(proof.instruction_count)},
            };
            context.report_entry_point_seed_decision(
                entry, "validation", proof.valid ? "accepted" : "deferred",
                proof.valid ? "pseudo_subroutine_valid" : "pseudo_subroutine_invalid", facts);
            if (proof.valid) {
                pseudo_validated_external_entries.insert(entry);
            }
        }
        external_seed_validation_completed = true;
    };
    bool predecoded_entries_captured = false;
    std::vector<Address> completed_placeholder_flow_entries;
    completed_placeholder_flow_entries.reserve(placeholder_function_entries.size());
    auto last_progress_update = std::chrono::steady_clock::now();
    for (std::size_t seed_position = 0; seed_position < ordered_seeds.size(); ++seed_position) {
        if (!predecoded_entries_captured && seed_position == placeholder_seed_count) {
            capture_predecoded_external_entries();
            predecoded_entries_captured = true;
        }
        if (seed_position >= placeholder_seed_count) {
            validate_external_entry_seeds();
        }
        const Address seed = ordered_seeds[seed_position];
        const std::size_t seed_index = seeds_completed;
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        if (seed_position >= placeholder_seed_count && external_entry_candidates.contains(seed) &&
            predecoded_external_entries.contains(seed)) {
            // EntryPointAnalyzer.moveSuspectSymbolsToDoLaterSet removes a label whose instruction is already defined.
            ++seeds_completed;
            const auto now = std::chrono::steady_clock::now();
            if ((seeds_completed % 512U) == 0U || seed_position + 1U == ordered_seeds.size() ||
                now - last_progress_update >= std::chrono::seconds{1}) {
                context.report_disassembly_progress(DisassemblyProgressSnapshot{
                    .seeds_completed = seeds_completed,
                    .seed_count = ordered_seeds.size(),
                    .reused_seed_flows = reused_seed_flows,
                    .seeds_with_new_instructions = seeds_with_new_instructions,
                    .current_seed = seed,
                    .addresses_examined = flow_addresses_examined,
                    .current_seed_addresses_examined = 0U,
                    .current_seed_instructions_decoded = 0U,
                    .pending_addresses = 0U,
                });
                last_progress_update = now;
                ++progress_checkpoint_count;
            }
            continue;
        }
        if (seed_position >= placeholder_seed_count && external_entry_candidates.contains(seed) &&
            !single_external_entry_fast_path && !pseudo_validated_external_entries.contains(seed)) {
            // Ghidra moves a failed pseudo-subroutine proof to doLaterSet instead of decoding it immediately.
            ++seeds_completed;
            continue;
        }
        bool seed_progress_published{};
        if (context.can_disassemble_entry_seed(seed)) {
            ++executable_seeds;
            // Point seeds stay bounded; only placeholders covered by a bulk memory range are added here, matching
            // Ghidra's findDummyFunctions scan without decoding every byte in the memory block.
            ++flow_attempts;
            const auto existing_instruction = context.instructions().find(seed);
            reused_seed_flows += existing_instruction != context.instructions().end() &&
                                         existing_instruction->second.flow_expanded
                                     ? 1U
                                     : 0U;
            bool seed_flow_completed = existing_instruction != context.instructions().end() &&
                                       existing_instruction->second.flow_expanded;
            std::uint64_t current_flow_addresses_examined{};
            std::uint64_t current_flow_instructions_decoded{};
            std::size_t pending_flow_addresses{};
            const auto report_flow_progress = [&](const DisassemblyFlowProgress& flow_progress) {
                current_flow_addresses_examined = flow_progress.addresses_examined;
                current_flow_instructions_decoded = flow_progress.instructions_decoded;
                pending_flow_addresses = flow_progress.pending_addresses;
                seed_flow_completed = flow_progress.finished && !flow_progress.cancelled;
                const auto now = std::chrono::steady_clock::now();
                // Flow checkpoints can be frequent on large graphs; write and render at most once per second.
                const bool seed_batch_checkpoint = flow_progress.finished &&
                                                    ((seed_index + 1U) % 512U == 0U ||
                                                     seed_position + 1U == ordered_seeds.size());
                if (!flow_progress.cancelled && !seed_batch_checkpoint &&
                    now - last_progress_update < std::chrono::seconds{1}) {
                    return;
                }
                context.report_disassembly_progress(DisassemblyProgressSnapshot{
                    .seeds_completed = seed_index + (flow_progress.finished && !flow_progress.cancelled ? 1U : 0U),
                    .seed_count = seeds.size(),
                    .reused_seed_flows = reused_seed_flows,
                    .seeds_with_new_instructions =
                        seeds_with_new_instructions +
                        (flow_progress.finished && flow_progress.instructions_decoded > 0U ? 1U : 0U),
                    .current_seed = seed,
                    .addresses_examined = flow_addresses_examined + current_flow_addresses_examined,
                    .current_seed_addresses_examined = current_flow_addresses_examined,
                    .current_seed_instructions_decoded = current_flow_instructions_decoded,
                    .pending_addresses = pending_flow_addresses,
                });
                last_progress_update = now;
                ++progress_checkpoint_count;
                seed_progress_published = true;
            };
            seeds_with_new_instructions +=
                context.disassemble_flow(seed, &cancellation, report_flow_progress,
                                         [&context, &non_executable_instructions_added](Address address,
                                                                                        std::uint32_t) {
                                             // Count the compatibility-sensitive cases at aggregate scope; never log
                                             // one event per decoded instruction in the hot traversal loop.
                                             non_executable_instructions_added +=
                                                 context.image().is_executable(address) ? 0U : 1U;
                                         }, true) != 0U
                    ? 1U
                    : 0U;
            flow_addresses_examined += current_flow_addresses_examined;
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            // Publish body metadata only after a complete flow walk; interrupted work must not expose partial results.
            if (seed_flow_completed) {
                if (std::binary_search(placeholder_function_entries.begin(), placeholder_function_entries.end(), seed)) {
                    completed_placeholder_flow_entries.push_back(seed);
                }
            }
        } else {
            ++non_disassemblable_seeds;
            context.report_function_candidate_decision(seed, "Disassemble Entry Points", "rejected",
                                                       "entry_seed_cannot_be_disassembled");
        }
        ++seeds_completed;
        const auto now = std::chrono::steady_clock::now();
        if (!seed_progress_published &&
            ((seeds_completed % 512U) == 0U || seed_position + 1U == ordered_seeds.size() ||
             now - last_progress_update >= std::chrono::seconds{1})) {
            context.report_disassembly_progress(DisassemblyProgressSnapshot{
                .seeds_completed = seeds_completed,
                .seed_count = ordered_seeds.size(),
                .reused_seed_flows = reused_seed_flows,
                .seeds_with_new_instructions = seeds_with_new_instructions,
                .current_seed = seed,
                .addresses_examined = flow_addresses_examined,
                .current_seed_addresses_examined = 0U,
                .current_seed_instructions_decoded = 0U,
                .pending_addresses = 0U,
            });
            last_progress_update = now;
            ++progress_checkpoint_count;
        }
    }
    if (!predecoded_entries_captured) {
        capture_predecoded_external_entries();
        predecoded_entries_captured = true;
    }
    validate_external_entry_seeds();
    if (!cancelled) {
        for (const Address entry : dummy_placeholder_decision_order) {
            report_disassembly_candidate(context, entry, "placeholder");
        }
    }
    if (!cancelled) {
        // Ghidra's SymbolTable gives an exported label to the promoted Function. Keep the lookup linear in the number
        // of PE exports rather than rescanning the export table for every entry candidate.
        const auto apply_exported_name = [&context, &exported_names](Address entry) {
            const auto exported_name = exported_names.find(entry);
            return exported_name != exported_names.end() &&
                   context.set_function_name(entry, std::string{exported_name->second}, SymbolSource::imported);
        };
        std::vector<Address> entries_to_create;
        entries_to_create.reserve(external_entry_candidates.size());
        for (const Address entry : external_entry_candidates) {
            if (predecoded_external_entries.contains(entry) && exported_names.contains(entry)) {
                continue;
            }
            // Ghidra promotes only an exact decoded external entry that no current function body owns.
            if (!context.instructions().contains(entry)) {
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "rejected",
                                                           "external_entry_has_no_decoded_instruction");
                continue;
            }
            if (const Function* owner = context.function_containing(entry); owner != nullptr) {
                if (owner->entry == entry) {
                    // Provider metadata may have created the exact entry earlier; preserve the stronger PE export
                    // label on that existing function instead of treating it as an overlap conflict.
                    external_entry_function_names_applied += apply_exported_name(entry) ? 1U : 0U;
                    continue;
                }
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "rejected",
                                                           "external_entry_is_owned_before_candidate_batch",
                                                           owner->entry);
                continue;
            }
            // EntryPointAnalyzer first collects all decoded external entries with no current owner, then gives that
            // complete set to one CreateFunctionCmd. Snapshot eligibility before creating any function: an earlier
            // candidate can temporarily claim a later entry's bytes, but the later command must still run so
            // CreateFunctionCmd.subtractBodyFromExisting() can carve its entry back out of that body.
            entries_to_create.push_back(entry);
        }
        // Ghidra's doNowSet was sized while it still held all discovered labels. Removing already-defined seeds does
        // not shrink HashSet's table or rebuild a treeified collision bin, so traverse the original set and then keep
        // only the still-eligible entries. Reconstructing a smaller set changes both bucket and tree-bin order.
        auto do_now_decision_order = ghidra_address_set_iteration_order(
            std::vector<Address>(external_entry_candidates.begin(), external_entry_candidates.end()));
        std::erase_if(do_now_decision_order, [&entries_to_create, &external_entry_candidates,
                                               single_external_entry_fast_path](Address entry) {
            if (single_external_entry_fast_path && external_entry_candidates.contains(entry)) {
                // The one-external-entry fast path retains an already-decoded entry in Ghidra's doNowSet; the
                // doDisassembly callback emits its rejection even though CreateFunctionCmd is not run for it.
                return false;
            }
            return !std::binary_search(entries_to_create.begin(), entries_to_create.end(), entry);
        });
        for (const Address entry : do_now_decision_order) {
            report_disassembly_candidate(context, entry, "do_now");
        }
        for (const Address entry : entries_to_create) {
            // EntryPointAnalyzer creates a function only after disassembly produced an instruction at the export.
            const auto exported_name = exported_names.find(entry);
            const bool has_exported_name = exported_name != exported_names.end();
            const bool created = context.create_function(
                entry, has_exported_name ? std::string{exported_name->second} : std::string{}, {}, 0U, 0U, {},
                has_exported_name ? SymbolSource::imported : SymbolSource::default_source);
            const auto created_function = context.functions().find(entry);
            std::uint64_t body_address_count{};
            if (created && created_function != context.functions().end()) {
                for (const AddressRange& range : created_function->second.body_ranges) {
                    body_address_count += range.end - range.start + 1U;
                }
            }
            const FunctionCandidateDecisionFacts creation_facts{
                {"phase", "do_now"},
                {"body_address_count", std::to_string(body_address_count)},
            };
            context.report_function_candidate_decision_with_facts(
                entry, "Disassemble Entry Points", created ? "creation_observed" : "creation_failed",
                created ? "create_function_command_found_entry" : "create_function_command_did_not_create_entry",
                creation_facts);
            if (created) {
                external_entry_function_names_applied += has_exported_name ? 1U : 0U;
                ++external_entry_functions_created;
            }
        }
        std::vector<Address> ready_placeholder_entries;
        ready_placeholder_entries.reserve(placeholder_function_entries.size());
        for (const Address entry : placeholder_function_entries) {
            const auto instruction = context.instructions().find(entry);
            if (instruction == context.instructions().end()) {
                // Preserve the loader placeholder when decoding never produced a real instruction at its entry.
                ++single_byte_functions_without_code;
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "rejected",
                                                           "provider_placeholder_entry_has_no_decoded_instruction");
                continue;
            }
            if (!std::binary_search(completed_placeholder_flow_entries.begin(),
                                    completed_placeholder_flow_entries.end(), entry)) {
                // The entry may exist even when cancellation or a work bound left its reachable body incomplete.
                ++single_byte_functions_with_incomplete_flow;
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "deferred",
                                                           "provider_placeholder_flow_was_not_completed");
                continue;
            }
            ++single_byte_function_candidates;
            ready_placeholder_entries.push_back(entry);
        }

        // Ghidra's initial redo set iterates by Java HashMap bucket, not by address. Its second phase builds a fresh
        // set from each candidate's incoming references, then hashes that expanded candidate set again before repair.
        const auto redo_function_order = ghidra_address_set_iteration_order(ready_placeholder_entries);
        std::vector<Address> recreate_function_insertion_order;
        recreate_function_insertion_order.reserve(ready_placeholder_entries.size());
        std::unordered_set<Address> recreate_function_members;
        recreate_function_members.reserve(ready_placeholder_entries.size());
        const auto add_recreate_candidate = [&](Address entry) {
            if (recreate_function_members.insert(entry).second) {
                // Preserve first insertion so colliding Java buckets retain the same chain order.
                recreate_function_insertion_order.push_back(entry);
            }
        };

        // Ghidra checks each function's reverse-thunk list only when no non-jump reference already keeps it.
        std::unordered_set<Address> referenced_thunk_targets;
        for (const auto& [entry, function] : context.functions()) {
            static_cast<void>(entry);
            if (function.thunk && function.thunk_target) {
                referenced_thunk_targets.insert(*function.thunk_target);
            }
        }
        const auto& references = context.references();
        for (const Address entry : redo_function_order) {
            const auto incoming_indices = context.reference_indices_to(entry);
            bool found_non_jump_reference{};
            if (incoming_indices != nullptr) {
                for (const std::size_t reference_index : *incoming_indices) {
                    if (!is_ghidra_jump_reference(references[reference_index].kind)) {
                        found_non_jump_reference = true;
                        break;
                    }
                }
            }
            if (!found_non_jump_reference && referenced_thunk_targets.contains(entry)) {
                found_non_jump_reference = true;
            }

            if (context.external_entries().contains(entry) || found_non_jump_reference) {
                add_recreate_candidate(entry);
                continue;
            }

            // With only jump references, Ghidra refreshes their current callers and the function itself. Fall-through
            // references are included here as well, matching EntryPointAnalyzer's separate `getFallFrom()` check.
            if (incoming_indices != nullptr) {
                for (const std::size_t reference_index : *incoming_indices) {
                    const auto& reference = references[reference_index];
                    if (const Function* caller = context.function_containing(reference.source); caller != nullptr) {
                        add_recreate_candidate(caller->entry);
                    }
                }
            }
            add_recreate_candidate(entry);
        }

        const auto recreate_function_order = ghidra_address_set_iteration_order(recreate_function_insertion_order);
        function_body_recreate_candidates = recreate_function_order.size();
        for (const Address entry : recreate_function_order) {
            const auto function = context.functions().find(entry);
            if (function == context.functions().end() || !context.instructions().contains(entry)) {
                // Ghidra skips stale entries and functions with no instruction at their entry point.
                continue;
            }
            const bool is_placeholder = std::binary_search(placeholder_function_entries.begin(),
                                                           placeholder_function_entries.end(), entry);
            if (is_placeholder &&
                !std::binary_search(ready_placeholder_entries.begin(), ready_placeholder_entries.end(), entry)) {
                // The native run preserves its cancellation/work-bound guard for unfinished placeholder flows.
                continue;
            }
            ++function_body_repair_attempts;
            if (!is_placeholder) {
                ++function_body_recreate_additional_candidates;
            }
            const auto before_rebuild = context.functions().find(entry);
            const std::vector<AddressRange> old_body_ranges =
                before_rebuild == context.functions().end() ? std::vector<AddressRange>{}
                                                            : before_rebuild->second.body_ranges;
            const bool old_thunk = before_rebuild != context.functions().end() && before_rebuild->second.thunk;
            const std::optional<Address> old_thunk_target =
                before_rebuild == context.functions().end() ? std::nullopt : before_rebuild->second.thunk_target;
            static_cast<void>(context.rebuild_function_body(entry));
            const auto after_rebuild = context.functions().find(entry);
            // Ghidra's fixupFunctionBody returns false when getFunctionBody() is equal to the existing Listing body.
            // The native body rebuild also refreshes cached CFG blocks, so its return value can be true when only
            // those internal caches changed. Classify the comparable decision by Listing body membership (or a newly
            // resolved thunk), rather than by that broader native cache-change result.
            const bool body_membership_changed =
                after_rebuild != context.functions().end() && old_body_ranges != after_rebuild->second.body_ranges;
            const bool thunk_resolution_changed = after_rebuild != context.functions().end() &&
                                                  (old_thunk != after_rebuild->second.thunk ||
                                                   old_thunk_target != after_rebuild->second.thunk_target);
            const bool body_repaired = body_membership_changed || thunk_resolution_changed;
            if (body_repaired) {
                ++function_bodies_repaired;
                const FunctionCandidateDecisionFacts facts{{"phase", "fix_dummy_function_bodies"}};
                context.report_function_candidate_decision_with_facts(
                    entry, "Disassemble Entry Points", "accepted",
                    is_placeholder ? "provider_placeholder_body_rebuilt" : "referenced_function_body_rebuilt", facts);
            } else {
                const FunctionCandidateDecisionFacts facts{{"phase", "fix_dummy_function_bodies"}};
                context.report_function_candidate_decision_with_facts(
                    entry, "Disassemble Entry Points", "rejected",
                    is_placeholder ? "provider_placeholder_body_rebuild_failed"
                                   : "referenced_function_body_rebuild_failed",
                    facts);
            }
        }
    }
    const auto instruction_delta = static_cast<std::int64_t>(context.instructions().size()) -
                                  static_cast<std::int64_t>(instructions_before);
    const auto reference_delta = static_cast<std::int64_t>(context.references().size()) -
                                static_cast<std::int64_t>(references_before);
    const auto body_overlap_owner_edits = context.rebuilt_body_overlap_owner_edit_count() - body_overlap_edits_before;
    span.attribute("recode.analyzer.memory_event_count", static_cast<std::int64_t>(memory_events));
    span.attribute("recode.analyzer.memory_range_count", static_cast<std::int64_t>(memory_range_count));
    span.attribute("recode.analyzer.code_map_seed_count", static_cast<std::int64_t>(code_map_seed_count));
    span.attribute("recode.analyzer.code_map_instructions_decoded",
                   static_cast<std::int64_t>(code_map_instructions_decoded));
    span.attribute("recode.analyzer.range_covered_placeholder_count",
                   static_cast<std::int64_t>(range_covered_placeholder_count));
    span.attribute("recode.analyzer.function_body_overlap_owner_edit_count",
                   static_cast<std::int64_t>(body_overlap_owner_edits));
    span.attribute("recode.analyzer.requested_seed_count", static_cast<std::int64_t>(requested_seed_addresses));
    span.attribute("recode.analyzer.unique_seed_count", static_cast<std::int64_t>(seeds.size()));
    span.attribute("recode.analyzer.duplicate_seed_count", static_cast<std::int64_t>(duplicate_seed_addresses));
    span.attribute("recode.analyzer.executable_seed_count", static_cast<std::int64_t>(executable_seeds));
    span.attribute("recode.analyzer.non_executable_instructions_added",
                   static_cast<std::int64_t>(non_executable_instructions_added));
    span.attribute("recode.analyzer.range_external_entry_count",
                   static_cast<std::int64_t>(range_external_entry_count));
    span.attribute("recode.analyzer.external_entry_function_candidate_count",
                   static_cast<std::int64_t>(external_entry_candidates.size()));
    span.attribute("recode.analyzer.external_entry_functions_created",
                   static_cast<std::int64_t>(external_entry_functions_created));
    span.attribute("recode.analyzer.external_entry_function_names_applied",
                   static_cast<std::int64_t>(external_entry_function_names_applied));
    span.attribute("recode.analyzer.non_disassemblable_seed_count", static_cast<std::int64_t>(non_disassemblable_seeds));
    span.attribute("recode.analyzer.flow_attempt_count", static_cast<std::int64_t>(flow_attempts));
    span.attribute("recode.analyzer.seeds_decoded", static_cast<std::int64_t>(seeds_with_new_instructions));
    span.attribute("recode.analyzer.reused_seed_flow_count", static_cast<std::int64_t>(reused_seed_flows));
    span.attribute("recode.analyzer.single_byte_function_candidate_count",
                   static_cast<std::int64_t>(single_byte_function_candidates));
    span.attribute("recode.analyzer.single_byte_function_without_code_count",
                   static_cast<std::int64_t>(single_byte_functions_without_code));
    span.attribute("recode.analyzer.single_byte_function_incomplete_flow_count",
                   static_cast<std::int64_t>(single_byte_functions_with_incomplete_flow));
    span.attribute("recode.analyzer.function_body_repair_attempt_count",
                   static_cast<std::int64_t>(function_body_repair_attempts));
    span.attribute("recode.analyzer.function_body_recreate_candidate_count",
                   static_cast<std::int64_t>(function_body_recreate_candidates));
    span.attribute("recode.analyzer.function_body_recreate_additional_candidate_count",
                   static_cast<std::int64_t>(function_body_recreate_additional_candidates));
    span.attribute("recode.analyzer.function_body_repaired_count",
                   static_cast<std::int64_t>(function_bodies_repaired));
    span.attribute("recode.analyzer.flow_addresses_examined", static_cast<std::int64_t>(flow_addresses_examined));
    span.attribute("recode.analyzer.progress_checkpoint_count",
                   static_cast<std::int64_t>(progress_checkpoint_count));
    span.attribute("recode.analyzer.instructions_added", instruction_delta);
    span.attribute("recode.analyzer.references_added", reference_delta);
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled"
                                   : external_entry_functions_created != 0U ? "functions_created"
                                   : seeds_with_new_instructions != 0U        ? "instructions_added"
                                                                             : "no_decode";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : seeds_with_new_instructions != 0U ? telemetry::Severity::info
                                                                 : telemetry::Severity::debug,
                   "analyzer", "Entry-point disassembly completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.unique_seed_count",
                                               static_cast<std::int64_t>(seeds.size())},
                              telemetry::Field{"recode.analyzer.instructions_added", instruction_delta},
                              telemetry::Field{"recode.analyzer.non_executable_instructions_added",
                                               static_cast<std::int64_t>(non_executable_instructions_added)},
                              telemetry::Field{"recode.analyzer.references_added", reference_delta},
                              telemetry::Field{"recode.analyzer.range_external_entry_count",
                                               static_cast<std::int64_t>(range_external_entry_count)},
                               telemetry::Field{"recode.analyzer.function_body_overlap_owner_edit_count",
                                                static_cast<std::int64_t>(body_overlap_owner_edits)},
                              telemetry::Field{"recode.analyzer.external_entry_function_candidate_count",
                                               static_cast<std::int64_t>(external_entry_candidates.size())},
                              telemetry::Field{"recode.analyzer.external_entry_functions_created",
                                               static_cast<std::int64_t>(external_entry_functions_created)},
                              telemetry::Field{"recode.analyzer.external_entry_function_names_applied",
                                               static_cast<std::int64_t>(external_entry_function_names_applied)},
                              telemetry::Field{"recode.analyzer.reused_seed_flow_count",
                                               static_cast<std::int64_t>(reused_seed_flows)},
                              telemetry::Field{"recode.analyzer.single_byte_function_candidate_count",
                                               static_cast<std::int64_t>(single_byte_function_candidates)},
                              telemetry::Field{"recode.analyzer.function_body_repair_attempt_count",
                                               static_cast<std::int64_t>(function_body_repair_attempts)},
                              telemetry::Field{"recode.analyzer.function_body_recreate_candidate_count",
                                               static_cast<std::int64_t>(function_body_recreate_candidates)},
                              telemetry::Field{"recode.analyzer.function_body_recreate_additional_candidate_count",
                                               static_cast<std::int64_t>(function_body_recreate_additional_candidates)},
                              telemetry::Field{"recode.analyzer.function_body_repaired_count",
                                               static_cast<std::int64_t>(function_bodies_repaired)},
                              telemetry::Field{"recode.analyzer.flow_addresses_examined",
                                               static_cast<std::int64_t>(flow_addresses_examined)},
                              telemetry::Field{"recode.analyzer.progress_checkpoint_count",
                                               static_cast<std::int64_t>(progress_checkpoint_count)}});
}

} // namespace recode::analyzer
