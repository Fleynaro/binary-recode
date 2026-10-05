// Module purpose: This module defines immutable, content-addressed Boolean expressions for later CFG guard analysis.
// It keeps typed P-Code comparisons and exact value or memory-version observations as atoms, canonicalizes only safe
// Boolean structure, and places epistemic unknown in a separate precision-bearing guard summary.
module;

#include <nlohmann/json.hpp>

export module recode.core.condition_expression;

import std;
import recode.core.decompilation;
import recode.core.hypothesis;
import recode.core.high_pcode_graph;
import recode.core.identifiers;
import recode.core.pcode_opcode;

export namespace recode::core {

/// Stable hypothesis kind for one DFG-owned branch-condition expression or explicit unknown summary.
inline constexpr std::string_view condition_expression_hypothesis_kind{"ConditionExpressionHypothesis.v1"};
/// Stable hypothesis kind for one normalized CFG edge guard owned by its exact graph pair.
inline constexpr std::string_view condition_edge_guard_hypothesis_kind{"ConditionEdgeGuardHypothesis.v1"};
/// Hard ceiling for one persisted Boolean DAG, even when a caller requests a larger builder budget.
inline constexpr std::size_t condition_expression_max_node_count{4096U};
/// Hard ceiling for one encoded JSON DAG payload before parsing or serialization.
inline constexpr std::size_t condition_expression_max_payload_bytes{4U * 1024U * 1024U};

/// Identifies the observation namespace used by one condition atom operand.
struct ConditionValueObservation final {
    /// Exact DFG hypothesis containing the graph-local value ID.
    HypothesisId graph_id;
    /// Graph-local SSA value identity; IDs from another graph are unrelated.
    std::uint32_t value_id{};
    /// Width of the observed value in bits, preserved independently of its inferred source type.
    std::uint32_t bit_width{};

    /// Compares the graph owner, SSA identity, and exact bit width.
    friend bool operator==(const ConditionValueObservation&, const ConditionValueObservation&) = default;
};

/// Identifies one load result together with the memory version that supplied its bytes.
struct ConditionMemoryObservation final {
    /// Exact DFG hypothesis containing the load operation and version identity.
    HypothesisId graph_id;
    /// Graph-local load operation whose value is used by the condition.
    std::uint64_t operation_id{};
    /// Stable version of memory observed by this load; equal addresses at different versions remain distinct.
    std::uint64_t memory_version_id{};
    /// Width of the loaded value in bits, preserved independently of any recovered type.
    std::uint32_t bit_width{};

    /// Compares the graph owner, load operation, memory version, and exact width.
    friend bool operator==(const ConditionMemoryObservation&, const ConditionMemoryObservation&) = default;
};

/// Names the exact graph observation supplying one condition operand.
using ConditionOperandRef = std::variant<ConditionValueObservation, ConditionMemoryObservation>;

/// Distinguishes nonzero tests from opcode-typed comparisons.
enum class ConditionAtomKind : std::uint8_t {
    /// Tests whether one exact value is nonzero using its captured bit width.
    nonzero,
    /// Compares one or two exact observations using the original comparison opcode.
    comparison
};

/// Stores the typed observation facts needed to distinguish semantically different predicates.
struct ConditionAtom final {
    /// Whether this atom tests a value directly or represents a comparison operation.
    ConditionAtomKind kind{ConditionAtomKind::nonzero};
    /// Exact original comparison opcode; nonzero atoms require the unknown sentinel.
    PcodeOpcode opcode{PcodeOpcode::unknown};
    /// Signedness or floating-point ordering domain assigned to the original opcode.
    PcodeComparisonDomain comparison_domain{PcodeComparisonDomain::none};
    /// Left or sole observation consumed by the predicate.
    ConditionOperandRef left;
    /// Right observation for binary comparisons; FLOAT_NAN is unary.
    std::optional<ConditionOperandRef> right;
    /// Width at which the comparison operation evaluates its operands, in bits.
    std::uint32_t comparison_width_bits{};

    /// Compares every opcode, observation, width, and interpretation field.
    friend bool operator==(const ConditionAtom&, const ConditionAtom&) = default;
};

/// Selects the node form stored in an immutable condition-expression DAG.
enum class ConditionExpressionKind : std::uint8_t {
    /// A Boolean constant node with its value in the constant field.
    constant,
    /// A typed predicate whose exact observations and opcode are in the atom field.
    atom,
    /// Negates exactly one child without rewriting its comparison opcode.
    negate,
    /// Conjoins two or more canonically ordered children.
    conjunction,
    /// Disjoins two or more canonically ordered children while preserving route alternatives.
    disjunction
};

/// Stores one immutable, stable-ID Boolean expression node.
struct ConditionExpressionNode final {
    /// Content-derived identity of this node, stable across equivalent builder insertion orders.
    ConditionExpressionId id;
    /// Boolean structure represented by this node.
    ConditionExpressionKind kind{ConditionExpressionKind::constant};
    /// Value carried only by constant nodes; other node kinds keep it false.
    bool constant_value{};
    /// Typed predicate carried only by atom nodes.
    std::optional<ConditionAtom> atom;
    /// Child references; logical n-ary nodes are sorted, flattened by kind, and deduplicated.
    std::vector<ConditionExpressionId> children;

    /// Compares stable identity and the complete immutable expression structure.
    friend bool operator==(const ConditionExpressionNode&, const ConditionExpressionNode&) = default;
};

} // namespace recode::core

namespace recode::core::condition_detail {

/// Appends one unambiguous component to a content identity.
/// @param target Canonical byte sequence under construction.
/// @param value Exact component bytes to frame.
void append_component(std::string& target, std::string_view value);

/// Builds a complete content key for one typed predicate.
/// @param atom Validated predicate fields whose exact semantics define the key.
/// @return Versioned length-framed identity bytes.
[[nodiscard]] std::string atom_key(const ConditionAtom& atom);

} // namespace recode::core::condition_detail

export namespace recode::core {

/// Classifies whether a guard is exact, safely widened, or epistemically unknown.
enum class GuardPrecision : std::uint8_t {
    /// The expression is an exact summary of the represented path condition.
    exact,
    /// The expression admits extra paths but does not omit any represented path.
    necessary_overapproximation,
    /// No Boolean expression is known well enough to use as a path condition.
    unknown
};

/// Associates an optional Boolean expression with its context and confidence boundary.
struct GuardSummary final {
    /// Exact or widened condition expression; unknown summaries deliberately leave it absent.
    std::optional<ConditionExpressionId> expression;
    /// Precision state that prevents a widened expression from being treated as proof.
    GuardPrecision precision{GuardPrecision::unknown};
    /// Stable call or analysis context in which this path summary applies.
    ConditionContextRef context;
    /// Bounded reasons explaining unknown or widened precision.
    std::vector<std::string> reasons;

    /// Compares expression, precision, context, and reason provenance.
    friend bool operator==(const GuardSummary&, const GuardSummary&) = default;
};

/// Binds one exact native LOAD operation to the memory version supplying its observed bytes.
struct ConditionMemoryVersionBinding final {
    /// Graph-local native LOAD operation identity from the matching DFG.
    std::uint64_t load_operation_id{};
    /// Stable memory-version identity produced by a separate memory analysis.
    std::uint64_t memory_version_id{};

    /// Compares the exact load and memory-version binding.
    friend bool operator==(const ConditionMemoryVersionBinding&, const ConditionMemoryVersionBinding&) = default;
};

/// Reports a typed failure from condition construction or portable payload validation.
enum class ConditionDagFailure : std::uint8_t {
    /// An atom or guard summary violates its documented typed contract.
    invalid_expression,
    /// A Boolean operation references a node that is absent from its builder.
    unknown_reference,
    /// The configured expression-node or payload-byte limit was reached.
    budget_exceeded,
    /// Two different canonical expressions produced the same stable identifier.
    identity_collision,
    /// A condition payload is malformed, cyclic, or references an absent node.
    malformed_payload,
    /// A payload is valid JSON but not the canonical representation for its graph.
    noncanonical_payload
};

/// Names one condition DAG failure for diagnostics and deterministic reports.
/// @param failure Failure category to expose.
/// @return Stable lowercase spelling independent of compiler enum names.
[[nodiscard]] inline constexpr std::string_view condition_dag_failure_name(ConditionDagFailure failure) noexcept {
    switch (failure) {
        case ConditionDagFailure::invalid_expression:
            return "invalid_expression";
        case ConditionDagFailure::unknown_reference:
            return "unknown_reference";
        case ConditionDagFailure::budget_exceeded:
            return "budget_exceeded";
        case ConditionDagFailure::identity_collision:
            return "identity_collision";
        case ConditionDagFailure::malformed_payload:
            return "malformed_payload";
        case ConditionDagFailure::noncanonical_payload:
            return "noncanonical_payload";
    }
    return "invalid_expression";
}

/// Defines the expected result type for bounded condition construction and codecs.
template <class T> using ConditionDagResult = std::expected<T, ConditionDagFailure>;

/// Stores a complete immutable DAG rooted at one stable condition expression.
class ConditionExpressionDag final {
public:
    /// Returns the root expression that callers requested to freeze.
    /// @return Stable identity of the DAG's root node.
    [[nodiscard]] const ConditionExpressionId& root() const noexcept {
        return root_;
    }

    /// Returns nodes in deterministic stable-ID order.
    /// @return Immutable node collection reachable from the root.
    [[nodiscard]] const std::vector<ConditionExpressionNode>& nodes() const noexcept {
        return nodes_;
    }

    /// Finds one reachable node by its content-derived identity.
    /// @param id Stable condition node identity to look up.
    /// @return Pointer to the immutable node, or null when the ID is not in this DAG.
    [[nodiscard]] const ConditionExpressionNode* find(const ConditionExpressionId& id) const noexcept {
        const auto found = std::ranges::lower_bound(
            nodes_, id, {},
            [](const ConditionExpressionNode& node) -> const ConditionExpressionId& { return node.id; });
        return found != nodes_.end() && found->id == id ? &*found : nullptr;
    }

    /// Compares the root and complete canonical node collection.
    friend bool operator==(const ConditionExpressionDag&, const ConditionExpressionDag&) = default;

private:
    /// Constructs a DAG only after the builder has verified root reachability and immutable node identities.
    /// @param root_id Stable identity of the selected root.
    /// @param reachable_nodes Canonically ordered nodes reachable from root_id.
    ConditionExpressionDag(ConditionExpressionId root_id, std::vector<ConditionExpressionNode> reachable_nodes)
        : root_(std::move(root_id)), nodes_(std::move(reachable_nodes)) {}

    /// Stable root that gives this immutable graph its public meaning.
    ConditionExpressionId root_;
    /// Reachable nodes sorted by content ID for deterministic encoding and inspection.
    std::vector<ConditionExpressionNode> nodes_;

    /// Grants the only production constructor access to the canonical DAG representation.
    friend class ConditionDagBuilder;
};

/// Returns one bounded DFG-derived condition expression or a guard summary that remains unknown.
struct ConditionExpressionExtraction final {
    /// Exact DFG hypothesis that owns graph-local values referenced by this extraction.
    HypothesisId graph_id;
    /// DFG value ID supplied to the native CBRANCH condition input.
    std::uint32_t condition_value{};
    /// Optional complete DAG; absent when source capture is insufficient to make a guard expression.
    std::optional<ConditionExpressionDag> dag;
    /// Branch-condition summary whose expression, when present, is the DAG root.
    GuardSummary summary;

    /// Compares owner, source value, expression DAG, and precision summary.
    friend bool operator==(const ConditionExpressionExtraction&, const ConditionExpressionExtraction&) = default;
};

/// Preserves one CFG edge together with its normalized, context-specific guard summary.
struct ConditionEdgeGuardExtraction final {
    /// Native edge identity and raw CBRANCH facts from the matching High CFG.
    DecompilationHighControlFlowEdge edge;
    /// Complete normalized edge-condition DAG, absent when polarity is not safely known.
    std::optional<ConditionExpressionDag> dag;
    /// Exact, safe necessary overapproximation, or unknown edge guard for this context.
    GuardSummary summary;

    /// Compares the native edge, normalized expression, and precision summary.
    friend bool operator==(const ConditionEdgeGuardExtraction&, const ConditionEdgeGuardExtraction&) = default;
};

/// Stores a compact, replayable guard association for one exact edge in one native CFG/DFG pair.
struct ConditionEdgeGuardHypothesisPayload final {
    /// Exact CFG hypothesis containing the raw edge and polarity facts.
    HypothesisId cfg_id;
    /// Exact DFG hypothesis owning condition values and typed observations.
    HypothesisId dfg_id;
    /// Optional exact source-condition hypothesis needed to reconstruct the normalized expression.
    std::optional<HypothesisId> condition_hypothesis_id;
    /// Full edge identity, including parallel-edge ordinals and unmodified native condition flags.
    DecompilationHighControlFlowEdge edge;
    /// Normalized expression identity and precision; the full source DAG remains owned by the condition record.
    GuardSummary summary;

    /// Compares graph owners, source condition, edge identity, and normalized precision summary.
    friend bool operator==(const ConditionEdgeGuardHypothesisPayload&,
                           const ConditionEdgeGuardHypothesisPayload&) = default;
};

/// Verifies that every graph-local observation in one decoded extraction belongs to its exact DFG payload.
/// @param extraction Decoded condition extraction whose graph ID and observations are checked.
/// @param graph DFG payload owned by the hypothesis referenced by extraction.graph_id.
/// @return Success only when the source value and every typed atom operand exist with matching widths and kinds.
[[nodiscard]] ConditionDagResult<void>
validate_condition_expression_against_graph(const ConditionExpressionExtraction& extraction,
                                            const FunctionDataFlowGraphPayload& graph);

/// Builds and interns bounded immutable Boolean nodes before freezing one reachable DAG.
class ConditionDagBuilder final {
public:
    /// Creates a builder with a bounded number of distinct expression nodes.
    /// @param maximum_nodes Maximum interned nodes allowed, including constants; zero rejects all insertions.
    explicit ConditionDagBuilder(std::size_t maximum_nodes = condition_expression_max_node_count)
        : maximum_nodes_(std::min(maximum_nodes, condition_expression_max_node_count)) {}

    /// Returns the number of distinct nodes currently interned.
    /// @return Current builder node count, excluding duplicate expressions.
    [[nodiscard]] std::size_t size() const noexcept {
        return nodes_.size();
    }

    /// Returns or interns the canonical true constant.
    /// @return Stable condition reference, or an explicit node-budget/collision failure.
    [[nodiscard]] ConditionDagResult<ConditionExpressionId> true_expression() {
        return constant(true);
    }

    /// Returns or interns the canonical false constant.
    /// @return Stable condition reference, or an explicit node-budget/collision failure.
    [[nodiscard]] ConditionDagResult<ConditionExpressionId> false_expression() {
        return constant(false);
    }

    /// Interns a typed predicate after checking observation widths and opcode/domain agreement.
    /// @param value Typed nonzero or comparison atom whose operands name exact graph observations.
    /// @return Stable atom reference, or invalid_expression, budget_exceeded, or identity_collision.
    [[nodiscard]] ConditionDagResult<ConditionExpressionId> atom(ConditionAtom value) {
        if (!valid_atom(value))
            return std::unexpected(ConditionDagFailure::invalid_expression);
        const auto key = condition_detail::atom_key(value);
        ConditionExpressionNode node;
        node.kind = ConditionExpressionKind::atom;
        node.atom = std::move(value);
        return intern(key, std::move(node));
    }

    /// Negates a known expression while folding constants and repeated negation.
    /// @param child Existing node in this builder whose truth value is inverted.
    /// @return Canonical negation reference, or unknown_reference/budget_exceeded.
    [[nodiscard]] ConditionDagResult<ConditionExpressionId> negate(const ConditionExpressionId& child) {
        const auto* existing = find_node(child);
        if (existing == nullptr)
            return std::unexpected(ConditionDagFailure::unknown_reference);
        // These folds preserve the predicate exactly; only its direct Boolean wrapper changes.
        if (existing->kind == ConditionExpressionKind::constant)
            return constant(!existing->constant_value);
        if (existing->kind == ConditionExpressionKind::negate)
            return existing->children.front();

        ConditionExpressionNode node;
        node.kind = ConditionExpressionKind::negate;
        node.children.push_back(child);
        std::string key;
        condition_detail::append_component(key, "recode.condition-expression.v1");
        condition_detail::append_component(key, "not");
        condition_detail::append_component(key, child.value());
        return intern(std::move(key), std::move(node));
    }

    /// Creates a canonical conjunction, flattening only nested conjunctions.
    /// @param inputs Existing expressions whose truth is required simultaneously.
    /// @return Canonical conjunction, with constants/duplicates folded, or an explicit failure.
    [[nodiscard]] ConditionDagResult<ConditionExpressionId> all_of(std::span<const ConditionExpressionId> inputs) {
        return logical_group(ConditionExpressionKind::conjunction, inputs);
    }

    /// Creates a canonical disjunction while retaining each alternative route as a separate child.
    /// @param inputs Existing expressions that independently permit the represented condition.
    /// @return Canonical disjunction, with constants/duplicates folded, or an explicit failure.
    [[nodiscard]] ConditionDagResult<ConditionExpressionId> any_of(std::span<const ConditionExpressionId> inputs) {
        return logical_group(ConditionExpressionKind::disjunction, inputs);
    }

    /// Imports an already validated DAG into this bounded builder without changing its stable node identities.
    /// @param dag Immutable source DAG whose reachable nodes must fit this builder's configured budget.
    /// @return Imported root identity, or the source graph's validation, budget, or collision failure.
    [[nodiscard]] ConditionDagResult<ConditionExpressionId> import_expression(const ConditionExpressionDag& dag) {
        std::unordered_map<ConditionExpressionId, ConditionExpressionId> imported;
        std::vector<std::pair<ConditionExpressionId, bool>> pending{{dag.root(), false}};
        while (!pending.empty()) {
            const auto [id, expanded] = pending.back();
            pending.pop_back();
            // Shared descendants are imported once so the rebuilt graph preserves DAG sharing.
            if (imported.contains(id))
                continue;
            const auto* node = dag.find(id);
            if (node == nullptr)
                return std::unexpected(ConditionDagFailure::unknown_reference);
            if (!expanded) {
                // Rebuild in post-order because every Boolean operation requires its children first.
                pending.emplace_back(id, true);
                for (const auto& child : node->children) {
                    if (!imported.contains(child))
                        pending.emplace_back(child, false);
                }
                continue;
            }

            ConditionDagResult<ConditionExpressionId> rebuilt = std::unexpected(ConditionDagFailure::malformed_payload);
            switch (node->kind) {
                case ConditionExpressionKind::constant:
                    rebuilt = constant(node->constant_value);
                    break;
                case ConditionExpressionKind::atom:
                    if (node->atom)
                        rebuilt = atom(*node->atom);
                    break;
                case ConditionExpressionKind::negate: {
                    if (node->children.size() != 1U || !imported.contains(node->children.front()))
                        return std::unexpected(ConditionDagFailure::malformed_payload);
                    rebuilt = negate(imported.at(node->children.front()));
                    break;
                }
                case ConditionExpressionKind::conjunction:
                case ConditionExpressionKind::disjunction: {
                    std::vector<ConditionExpressionId> children;
                    children.reserve(node->children.size());
                    for (const auto& child : node->children) {
                        if (!imported.contains(child))
                            return std::unexpected(ConditionDagFailure::malformed_payload);
                        children.push_back(imported.at(child));
                    }
                    rebuilt = node->kind == ConditionExpressionKind::conjunction ? all_of(children) : any_of(children);
                    break;
                }
            }
            if (!rebuilt)
                return std::unexpected(rebuilt.error());
            // Stable IDs are semantic identities, so every valid import must reproduce its source ID exactly.
            if (*rebuilt != id)
                return std::unexpected(ConditionDagFailure::noncanonical_payload);
            imported.emplace(id, *rebuilt);
        }
        return imported.at(dag.root());
    }

    /// Freezes one root and discards unreachable builder nodes from the returned value.
    /// @param root Existing expression selected as the completed condition DAG root.
    /// @return Immutable reachable DAG, or unknown_reference when the root is not in this builder.
    [[nodiscard]] ConditionDagResult<ConditionExpressionDag> finish(const ConditionExpressionId& root) const {
        if (find_node(root) == nullptr)
            return std::unexpected(ConditionDagFailure::unknown_reference);
        std::vector<ConditionExpressionNode> reachable;
        std::unordered_set<ConditionExpressionId> visited;
        std::function<void(const ConditionExpressionId&)> visit = [&](const ConditionExpressionId& id) {
            if (!visited.insert(id).second)
                return;
            // Builder nodes are acyclic by construction, while visited still preserves DAG sharing.
            const auto* node = find_node(id);
            if (node == nullptr)
                return;
            for (const auto& child : node->children)
                visit(child);
            reachable.push_back(*node);
        };
        visit(root);
        std::ranges::sort(reachable, {}, [](const ConditionExpressionNode& node) { return node.id.value(); });
        return ConditionExpressionDag{root, std::move(reachable)};
    }

private:
    /// Retains one node and its full canonical key so truncated-hash collisions fail closed.
    struct StoredNode final {
        /// Canonical immutable node exposed to the builder and eventual DAG.
        ConditionExpressionNode node;
        /// Complete untruncated meaning bytes used to detect a stable-ID collision.
        std::string canonical_key;
    };

    /// Checks that an operand has a graph owner and a nonzero captured width.
    /// @param operand Exact value or versioned-memory observation to validate.
    /// @return True when the observation can safely participate in a typed atom identity.
    [[nodiscard]] static bool valid_operand(const ConditionOperandRef& operand) noexcept {
        return std::visit(
            [](const auto& observation) {
                return !observation.graph_id.empty() && observation.graph_id.value().size() <= 128U &&
                       observation.bit_width != 0U;
            },
            operand);
    }

    /// Checks atom shape without inferring unsupported comparison or memory semantics.
    /// @param value Candidate predicate fields supplied by a producer.
    /// @return True only when the opcode, domain, arity, graph IDs, and widths agree.
    [[nodiscard]] static bool valid_atom(const ConditionAtom& value) noexcept {
        if (!valid_operand(value.left))
            return false;
        if (value.kind == ConditionAtomKind::nonzero)
            return value.opcode == PcodeOpcode::unknown && value.comparison_domain == PcodeComparisonDomain::none &&
                   !value.right && value.comparison_width_bits == 0U;
        if (value.kind != ConditionAtomKind::comparison || value.comparison_width_bits == 0U)
            return false;
        const auto semantics = pcode_operation_semantics(value.opcode);
        if (semantics.kind != PcodeSemanticKind::comparison || semantics.comparison_domain != value.comparison_domain)
            return false;
        const bool unary_nan = value.opcode == PcodeOpcode::float_nan;
        return unary_nan ? !value.right : value.right && valid_operand(*value.right);
    }

    /// Finds a previously interned node without transferring ownership.
    /// @param id Stable expression identity requested from this builder.
    /// @return Pointer to the stored node, or null when the reference is foreign or absent.
    [[nodiscard]] const ConditionExpressionNode* find_node(const ConditionExpressionId& id) const noexcept {
        const auto found = nodes_.find(id);
        return found == nodes_.end() ? nullptr : &found->second.node;
    }

    /// Interns one canonical node and rejects both budget exhaustion and digest collisions.
    /// @param canonical_key Full versioned expression bytes used to derive the stable ID.
    /// @param node Node structure whose ID is assigned by this operation.
    /// @return Existing or newly assigned identity, or an explicit insertion failure.
    [[nodiscard]] ConditionDagResult<ConditionExpressionId> intern(std::string canonical_key,
                                                                   ConditionExpressionNode node) {
        const auto digest = hypothesis_digest_hex(canonical_key);
        if (digest.empty())
            return std::unexpected(ConditionDagFailure::identity_collision);
        const ConditionExpressionId id{"condition-sha256-v1-" + digest};
        const auto existing = nodes_.find(id);
        // The full key is retained because a stable digest is a lookup aid, not proof that inputs were equal.
        if (existing != nodes_.end())
            return existing->second.canonical_key == canonical_key
                       ? ConditionDagResult<ConditionExpressionId>{id}
                       : ConditionDagResult<ConditionExpressionId>{
                             std::unexpected(ConditionDagFailure::identity_collision)};
        if (nodes_.size() >= maximum_nodes_)
            return std::unexpected(ConditionDagFailure::budget_exceeded);
        node.id = id;
        nodes_.emplace(id, StoredNode{std::move(node), std::move(canonical_key)});
        return id;
    }

    /// Interns a true or false leaf using its versioned constant identity.
    /// @param value Boolean constant to represent.
    /// @return Stable constant reference or an explicit budget/collision failure.
    [[nodiscard]] ConditionDagResult<ConditionExpressionId> constant(bool value) {
        std::string key;
        condition_detail::append_component(key, "recode.condition-expression.v1");
        condition_detail::append_component(key, value ? "true" : "false");
        ConditionExpressionNode node;
        node.kind = ConditionExpressionKind::constant;
        node.constant_value = value;
        return intern(std::move(key), std::move(node));
    }

    /// Flattens same-kind logical nodes, folds constants, sorts identities, and interns the result.
    /// @param kind Required n-ary node kind, either conjunction or disjunction.
    /// @param inputs Existing child expressions to combine.
    /// @return Canonical logical group or an explicit invalid-reference/budget/collision failure.
    [[nodiscard]] ConditionDagResult<ConditionExpressionId>
    logical_group(ConditionExpressionKind kind, std::span<const ConditionExpressionId> inputs) {
        if (kind != ConditionExpressionKind::conjunction && kind != ConditionExpressionKind::disjunction)
            return std::unexpected(ConditionDagFailure::invalid_expression);
        std::vector<ConditionExpressionId> children;
        const bool is_conjunction = kind == ConditionExpressionKind::conjunction;
        for (const auto& input : inputs) {
            const auto* node = find_node(input);
            if (node == nullptr)
                return std::unexpected(ConditionDagFailure::unknown_reference);
            if (node->kind == ConditionExpressionKind::constant) {
                // False absorbs conjunction and true absorbs disjunction; the opposite constants are identities.
                if (node->constant_value != is_conjunction)
                    return constant(node->constant_value);
                continue;
            }
            // Flatten only an identical connective so an OR of path-specific AND clauses stays an OR.
            if (node->kind == kind)
                children.insert(children.end(), node->children.begin(), node->children.end());
            else
                children.push_back(input);
        }
        std::ranges::sort(children, {}, [](const ConditionExpressionId& id) { return id.value(); });
        children.erase(std::unique(children.begin(), children.end()), children.end());
        if (children.empty())
            return constant(is_conjunction);
        if (children.size() == 1U)
            return children.front();

        ConditionExpressionNode node;
        node.kind = kind;
        node.children = children;
        std::string key;
        condition_detail::append_component(key, "recode.condition-expression.v1");
        condition_detail::append_component(key, is_conjunction ? "and" : "or");
        condition_detail::append_component(key, std::to_string(children.size()));
        for (const auto& child : children)
            condition_detail::append_component(key, child.value());
        return intern(std::move(key), std::move(node));
    }

    /// Maximum number of unique nodes accepted by this one builder.
    std::size_t maximum_nodes_{};
    /// Stable-ID map for de-duplication and full-key collision checking.
    std::unordered_map<ConditionExpressionId, StoredNode> nodes_;
};

/// Verifies a guard's precision, context, bounded reasons, and expression ownership.
/// @param summary Guard summary whose uncertainty must remain explicit.
/// @param dag Immutable condition graph against which an optional expression is checked.
/// @return Success when exact/widened/unknown states satisfy their separate contracts.
[[nodiscard]] inline ConditionDagResult<void> validate_guard_summary(const GuardSummary& summary,
                                                                     const ConditionExpressionDag& dag) {
    if (summary.context.empty() || summary.context.value().size() > 128U || summary.reasons.size() > 32U)
        return std::unexpected(ConditionDagFailure::invalid_expression);
    for (const auto& reason : summary.reasons)
        if (reason.empty() || reason.size() > 256U)
            return std::unexpected(ConditionDagFailure::invalid_expression);
    // Unknown is epistemic state, never a Boolean leaf or a widened expression.
    if (summary.precision == GuardPrecision::unknown)
        return !summary.expression && !summary.reasons.empty()
                   ? ConditionDagResult<void>{}
                   : ConditionDagResult<void>{std::unexpected(ConditionDagFailure::invalid_expression)};
    if (summary.precision != GuardPrecision::exact && summary.precision != GuardPrecision::necessary_overapproximation)
        return std::unexpected(ConditionDagFailure::invalid_expression);
    return summary.expression && dag.find(*summary.expression) != nullptr
               ? ConditionDagResult<void>{}
               : ConditionDagResult<void>{std::unexpected(ConditionDagFailure::invalid_expression)};
}

/// Encodes the complete condition DAG as canonical compact UTF-8 JSON.
/// @param dag Immutable reachable condition graph to persist or transfer.
/// @return Deterministic JSON bytes, or invalid_expression for any unsupported structure.
[[nodiscard]] ConditionDagResult<std::string> encode_condition_expression_dag(const ConditionExpressionDag& dag);

/// Decodes and verifies a canonical condition DAG under explicit node and byte budgets.
/// @param encoded Canonical UTF-8 JSON bytes from a durable condition payload.
/// @param maximum_nodes Maximum unique DAG nodes the decoder may reconstruct.
/// @return Immutable validated DAG or a bounded parse/canonicality/resource failure.
[[nodiscard]] ConditionDagResult<ConditionExpressionDag>
decode_condition_expression_dag(std::string_view encoded, std::size_t maximum_nodes = 4096U);

/// Encodes a graph-owned expression extraction for use as an immutable hypothesis payload.
/// @param extraction DFG owner, source condition value, optional DAG, and explicit precision summary.
/// @return Canonical bounded JSON bytes, or invalid_expression for a mismatched/incomplete extraction.
[[nodiscard]] ConditionDagResult<std::string>
encode_condition_expression_extraction(const ConditionExpressionExtraction& extraction);

/// Decodes and validates one immutable condition-expression hypothesis payload.
/// @param encoded Canonical bounded JSON bytes from the hypothesis record.
/// @return Verified graph owner, condition value, DAG, and precision summary.
[[nodiscard]] ConditionDagResult<ConditionExpressionExtraction>
decode_condition_expression_extraction(std::string_view encoded);

/// Derives a typed expression from the exact value used by a native CBRANCH.
/// @param graph_id Stable DFG hypothesis identity that scopes every local value and operation.
/// @param graph Matching native SSA payload containing values and ordered P-Code operations.
/// @param condition_value Graph-local value ID captured from CBRANCH input one.
/// @param context Stable caller/analysis context in which the condition will later be summarized.
/// @param memory_versions Exact LOAD-to-memory-version bindings; a comparison over an unbound LOAD stays unknown.
/// @param maximum_nodes Maximum interned expression nodes before safe true widening.
/// @return Exact expression, necessary true overapproximation on budget, or an unknown summary; malformed graph
///         references and stable-ID collisions return a typed error.
[[nodiscard]] ConditionDagResult<ConditionExpressionExtraction>
extract_condition_expression(const HypothesisId& graph_id, const FunctionDataFlowGraphPayload& graph,
                             std::uint32_t condition_value, ConditionContextRef context,
                             std::span<const ConditionMemoryVersionBinding> memory_versions = {},
                             std::size_t maximum_nodes = condition_expression_max_node_count);

/// Normalizes one native High CFG edge to the exact CBRANCH condition value when the flags prove its polarity.
/// @param edge CFG edge carrying native condition state, true-output identity, and polarity metadata.
/// @param condition DFG-derived expression for the exact condition value, or null when no expression was captured.
/// @param context Stable analysis/call context in which this edge guard applies.
/// @param maximum_nodes Maximum DAG nodes allowed when importing and negating the condition expression.
/// @return Exact or safely widened edge guard, or an explicit unknown summary. Missing CBRANCH semantics widen to
///         necessary True rather than claiming an unconditional route; inconsistent identity returns
///         invalid_expression and resource exhaustion that cannot be widened returns budget_exceeded.
[[nodiscard]] ConditionDagResult<ConditionEdgeGuardExtraction>
derive_condition_edge_guard(const DecompilationHighControlFlowEdge& edge,
                            const ConditionExpressionExtraction* condition, ConditionContextRef context,
                            std::size_t maximum_nodes = condition_expression_max_node_count);

/// Encodes one edge-guard association without copying the source DAG into every outgoing edge record.
/// @param payload Exact CFG/DFG owners, optional source-condition hypothesis, raw edge and normalized summary.
/// @return Canonical bounded UTF-8 JSON, or invalid_expression for incomplete owner or precision fields.
[[nodiscard]] ConditionDagResult<std::string>
encode_condition_edge_guard_payload(const ConditionEdgeGuardHypothesisPayload& payload);

/// Decodes one canonical edge-guard association before store-side exact-owner and graph validation.
/// @param encoded Canonical UTF-8 JSON bytes from the immutable hypothesis record.
/// @return Verified edge guard payload or a bounded parse/canonicality/resource failure.
[[nodiscard]] ConditionDagResult<ConditionEdgeGuardHypothesisPayload>
decode_condition_edge_guard_payload(std::string_view encoded);

} // namespace recode::core

namespace recode::core::condition_detail {

using Json = nlohmann::json;

/// Appends a length-framed component so canonical keys cannot collide at field boundaries.
/// @param target Versioned canonical bytes being assembled.
/// @param value Exact component bytes to append.
void append_component(std::string& target, std::string_view value) {
    target += std::to_string(value.size());
    target.push_back(':');
    target.append(value);
}

/// Appends one graph-owned value or memory-version reference to an atom key.
/// @param target Canonical atom key under construction.
/// @param operand Exact observation reference and width to encode.
void append_operand_key(std::string& target, const ConditionOperandRef& operand) {
    std::visit(
        [&](const auto& observation) {
            using Observation = std::remove_cvref_t<decltype(observation)>;
            if constexpr (std::is_same_v<Observation, ConditionValueObservation>) {
                append_component(target, "value");
                append_component(target, observation.graph_id.value());
                append_component(target, std::to_string(observation.value_id));
            } else {
                append_component(target, "memory");
                append_component(target, observation.graph_id.value());
                append_component(target, std::to_string(observation.operation_id));
                append_component(target, std::to_string(observation.memory_version_id));
            }
            append_component(target, std::to_string(observation.bit_width));
        },
        operand);
}

/// Creates the complete stable identity key for one validated predicate atom.
/// @param atom Typed P-Code predicate with validated operand identities.
/// @return Versioned length-framed bytes that preserve opcode, domain, arity, and widths.
[[nodiscard]] std::string atom_key(const ConditionAtom& atom) {
    std::string key;
    append_component(key, "recode.condition-expression.v1");
    append_component(key, "atom");
    append_component(key, std::to_string(std::to_underlying(atom.kind)));
    append_component(key, std::to_string(std::to_underlying(atom.opcode)));
    append_component(key, std::to_string(std::to_underlying(atom.comparison_domain)));
    append_component(key, std::to_string(atom.comparison_width_bits));
    append_operand_key(key, atom.left);
    append_component(key, atom.right ? "right-present" : "right-absent");
    if (atom.right)
        append_operand_key(key, *atom.right);
    return key;
}

/// Returns the canonical stable spelling for a DAG node kind.
/// @param kind Node kind to serialize.
/// @return JSON spelling used by the v1 condition DAG codec.
[[nodiscard]] std::string_view node_kind_name(ConditionExpressionKind kind) noexcept {
    switch (kind) {
        case ConditionExpressionKind::constant:
            return "constant";
        case ConditionExpressionKind::atom:
            return "atom";
        case ConditionExpressionKind::negate:
            return "not";
        case ConditionExpressionKind::conjunction:
            return "and";
        case ConditionExpressionKind::disjunction:
            return "or";
    }
    return "invalid";
}

/// Returns the canonical stable spelling for a predicate atom kind.
/// @param kind Atom kind to serialize.
/// @return JSON spelling used by the v1 condition DAG codec.
[[nodiscard]] std::string_view atom_kind_name(ConditionAtomKind kind) noexcept {
    switch (kind) {
        case ConditionAtomKind::nonzero:
            return "nonzero";
        case ConditionAtomKind::comparison:
            return "comparison";
    }
    return "invalid";
}

/// Returns the canonical stable spelling for a comparison domain.
/// @param domain Original comparison interpretation to serialize.
/// @return Stable domain spelling shared with P-Code semantic reports.
[[nodiscard]] std::string_view comparison_domain_name(PcodeComparisonDomain domain) noexcept {
    return pcode_comparison_domain_name(domain);
}

/// Encodes one exact value or memory-version observation without dropping owner identity.
/// @param operand Exact operand reference carried by an atom.
/// @return Canonical JSON object for the selected observation kind.
[[nodiscard]] Json encode_operand(const ConditionOperandRef& operand) {
    Json result = Json::object();
    std::visit(
        [&](const auto& observation) {
            using Observation = std::remove_cvref_t<decltype(observation)>;
            result["graph"] = observation.graph_id.value();
            result["bitWidth"] = observation.bit_width;
            if constexpr (std::is_same_v<Observation, ConditionValueObservation>) {
                result["kind"] = "value";
                result["valueId"] = observation.value_id;
            } else {
                result["kind"] = "memory";
                result["operationId"] = observation.operation_id;
                result["memoryVersionId"] = observation.memory_version_id;
            }
        },
        operand);
    return result;
}

/// Encodes one typed comparison/nonzero atom in stable JSON field form.
/// @param atom Exact predicate metadata to serialize.
/// @return Canonical JSON object retaining opcode, domain, operands, and comparison width.
[[nodiscard]] Json encode_atom(const ConditionAtom& atom) {
    Json result;
    result["kind"] = atom_kind_name(atom.kind);
    result["opcode"] = std::to_underlying(atom.opcode);
    result["comparisonDomain"] = comparison_domain_name(atom.comparison_domain);
    result["left"] = encode_operand(atom.left);
    result["right"] = atom.right ? encode_operand(*atom.right) : Json(nullptr);
    result["comparisonWidthBits"] = atom.comparison_width_bits;
    return result;
}

/// Decodes an exact operand object while rejecting absent graph owners and zero widths.
/// @param encoded JSON value representing one graph value or memory-version observation.
/// @return Typed observation reference or malformed_payload.
[[nodiscard]] ConditionDagResult<ConditionOperandRef> decode_operand(const Json& encoded) {
    if (!encoded.is_object())
        return std::unexpected(ConditionDagFailure::malformed_payload);
    const auto kind = encoded.at("kind").get<std::string>();
    const HypothesisId graph_id{encoded.at("graph").get<std::string>()};
    const auto bit_width = encoded.at("bitWidth").get<std::uint32_t>();
    if (graph_id.empty() || bit_width == 0U)
        return std::unexpected(ConditionDagFailure::invalid_expression);
    if (kind == "value")
        return ConditionOperandRef{
            ConditionValueObservation{graph_id, encoded.at("valueId").get<std::uint32_t>(), bit_width}};
    if (kind == "memory")
        return ConditionOperandRef{ConditionMemoryObservation{graph_id, encoded.at("operationId").get<std::uint64_t>(),
                                                              encoded.at("memoryVersionId").get<std::uint64_t>(),
                                                              bit_width}};
    return std::unexpected(ConditionDagFailure::malformed_payload);
}

/// Decodes a predicate atom and leaves final opcode/domain validation to the builder.
/// @param encoded JSON value representing one nonzero or comparison atom.
/// @return Typed condition atom or malformed_payload for missing/invalid fields.
[[nodiscard]] ConditionDagResult<ConditionAtom> decode_atom(const Json& encoded) {
    if (!encoded.is_object())
        return std::unexpected(ConditionDagFailure::malformed_payload);
    ConditionAtom atom;
    const auto kind = encoded.at("kind").get<std::string>();
    if (kind == "nonzero")
        atom.kind = ConditionAtomKind::nonzero;
    else if (kind == "comparison")
        atom.kind = ConditionAtomKind::comparison;
    else
        return std::unexpected(ConditionDagFailure::malformed_payload);
    const auto opcode = encoded.at("opcode").get<std::uint16_t>();
    atom.opcode = static_cast<PcodeOpcode>(opcode);
    const auto domain = encoded.at("comparisonDomain").get<std::string>();
    if (domain == "none")
        atom.comparison_domain = PcodeComparisonDomain::none;
    else if (domain == "integer_bits")
        atom.comparison_domain = PcodeComparisonDomain::integer_bits;
    else if (domain == "unsigned_integer")
        atom.comparison_domain = PcodeComparisonDomain::unsigned_integer;
    else if (domain == "signed_integer")
        atom.comparison_domain = PcodeComparisonDomain::signed_integer;
    else if (domain == "floating_point")
        atom.comparison_domain = PcodeComparisonDomain::floating_point;
    else
        return std::unexpected(ConditionDagFailure::malformed_payload);
    auto left = decode_operand(encoded.at("left"));
    if (!left)
        return std::unexpected(left.error());
    atom.left = std::move(*left);
    if (!encoded.at("right").is_null()) {
        auto right = decode_operand(encoded.at("right"));
        if (!right)
            return std::unexpected(right.error());
        atom.right = std::move(*right);
    }
    atom.comparison_width_bits = encoded.at("comparisonWidthBits").get<std::uint32_t>();
    return atom;
}

} // namespace recode::core::condition_detail

namespace recode::core {

ConditionDagResult<ConditionExpressionExtraction>
extract_condition_expression(const HypothesisId& graph_id, const FunctionDataFlowGraphPayload& graph,
                             std::uint32_t condition_value, ConditionContextRef context,
                             std::span<const ConditionMemoryVersionBinding> memory_versions,
                             std::size_t maximum_nodes) {
    if (graph_id.empty() || context.empty() || context.value().size() > 128U)
        return std::unexpected(ConditionDagFailure::invalid_expression);

    std::unordered_map<std::uint32_t, const HighPcodeValue*> values;
    std::unordered_map<std::uint64_t, const HighPcodeOperation*> operations;
    std::unordered_map<std::uint32_t, const HighPcodeOperation*> definitions;
    for (const auto& value : graph.values)
        if (value.width_bytes == 0U || !values.emplace(value.id, &value).second)
            return std::unexpected(ConditionDagFailure::malformed_payload);
    for (const auto& operation : graph.operations) {
        if (!operations.emplace(operation.id, &operation).second)
            return std::unexpected(ConditionDagFailure::malformed_payload);
        if (operation.output_value && !definitions.emplace(*operation.output_value, &operation).second)
            return std::unexpected(ConditionDagFailure::malformed_payload);
    }
    if (!values.contains(condition_value))
        return std::unexpected(ConditionDagFailure::unknown_reference);
    for (const auto& [value_id, value] : values) {
        if (value->defining_operation) {
            const auto operation = operations.find(*value->defining_operation);
            if (operation == operations.end() || !operation->second->output_value ||
                *operation->second->output_value != value_id)
                return std::unexpected(ConditionDagFailure::malformed_payload);
        }
    }
    for (const auto& operation : graph.operations)
        for (const auto input : operation.input_values)
            if (!values.contains(input))
                return std::unexpected(ConditionDagFailure::malformed_payload);

    std::unordered_map<std::uint64_t, std::uint64_t> version_by_load;
    for (const auto& binding : memory_versions) {
        const auto operation = operations.find(binding.load_operation_id);
        if (operation == operations.end() || operation->second->opcode != "LOAD")
            return std::unexpected(ConditionDagFailure::malformed_payload);
        const auto [found, inserted] = version_by_load.emplace(binding.load_operation_id, binding.memory_version_id);
        if (!inserted && found->second != binding.memory_version_id)
            return std::unexpected(ConditionDagFailure::malformed_payload);
    }

    ConditionDagBuilder builder{maximum_nodes};
    std::unordered_map<std::uint32_t, ConditionExpressionId> completed_values;
    std::unordered_set<std::uint32_t> active_values;
    std::string unknown_reason;
    std::function<ConditionDagResult<std::optional<ConditionExpressionId>>(std::uint32_t)> derive;

    const auto operand_for_value =
        [&](std::uint32_t value_id) -> ConditionDagResult<std::optional<ConditionOperandRef>> {
        const auto value = values.find(value_id);
        if (value == values.end())
            return std::unexpected(ConditionDagFailure::malformed_payload);
        const std::uint64_t bit_width_wide = static_cast<std::uint64_t>(value->second->width_bytes) * 8U;
        if (bit_width_wide == 0U || bit_width_wide > std::numeric_limits<std::uint32_t>::max()) {
            unknown_reason = "condition value width exceeds the portable atom width";
            return std::optional<ConditionOperandRef>{};
        }
        const auto bit_width = static_cast<std::uint32_t>(bit_width_wide);
        const auto defining_operation = value->second->defining_operation;
        if (defining_operation) {
            const auto operation = operations.find(*defining_operation);
            if (operation == operations.end())
                return std::unexpected(ConditionDagFailure::malformed_payload);
            if (operation->second->opcode == "LOAD") {
                const auto version = version_by_load.find(*defining_operation);
                if (version == version_by_load.end()) {
                    unknown_reason = "condition depends on a LOAD without a bound memory version";
                    return std::optional<ConditionOperandRef>{};
                }
                return std::optional<ConditionOperandRef>{
                    ConditionMemoryObservation{graph_id, *defining_operation, version->second, bit_width}};
            }
        }
        return std::optional<ConditionOperandRef>{ConditionValueObservation{graph_id, value_id, bit_width}};
    };

    const auto opaque_nonzero =
        [&](std::uint32_t value_id) -> ConditionDagResult<std::optional<ConditionExpressionId>> {
        auto operand = operand_for_value(value_id);
        if (!operand)
            return std::unexpected(operand.error());
        if (!*operand)
            return std::optional<ConditionExpressionId>{};
        ConditionAtom atom;
        atom.left = std::move(**operand);
        auto expression = builder.atom(std::move(atom));
        if (!expression)
            return std::unexpected(expression.error());
        return std::optional<ConditionExpressionId>{std::move(*expression)};
    };

    derive = [&](std::uint32_t value_id) -> ConditionDagResult<std::optional<ConditionExpressionId>> {
        if (const auto cached = completed_values.find(value_id); cached != completed_values.end())
            return std::optional<ConditionExpressionId>{cached->second};
        const auto value = values.find(value_id);
        if (value == values.end())
            return std::unexpected(ConditionDagFailure::malformed_payload);
        if (!active_values.insert(value_id).second) {
            // Loop-carried or cyclic merges stay a value test; recursively expanding them could invent a fixed point.
            return opaque_nonzero(value_id);
        }

        ConditionDagResult<std::optional<ConditionExpressionId>> result =
            std::unexpected(ConditionDagFailure::malformed_payload);
        if (value->second->address_space == "const") {
            if (value->second->width_bytes > sizeof(std::uint64_t)) {
                unknown_reason = "wide constant exceeds the graph's preserved 64-bit constant field";
                result = std::optional<ConditionExpressionId>{};
            } else {
                // Native constant offsets can contain unused high bits, so interpret only the declared width.
                const auto constant_bits = value->second->width_bytes * 8U;
                const auto mask = constant_bits == 64U ? std::numeric_limits<std::uint64_t>::max()
                                                       : (std::uint64_t{1U} << constant_bits) - 1U;
                auto constant =
                    (value->second->offset & mask) != 0U ? builder.true_expression() : builder.false_expression();
                result =
                    constant
                        ? ConditionDagResult<std::optional<ConditionExpressionId>>{std::optional<ConditionExpressionId>{
                              std::move(*constant)}}
                        : ConditionDagResult<std::optional<ConditionExpressionId>>{std::unexpected(constant.error())};
            }
        } else if (!value->second->defining_operation) {
            result = opaque_nonzero(value_id);
        } else {
            const auto operation = operations.find(*value->second->defining_operation);
            if (operation == operations.end())
                return std::unexpected(ConditionDagFailure::malformed_payload);
            const auto& native_op = *operation->second;
            const auto opcode = native_op.opcode_value <= std::numeric_limits<std::uint16_t>::max()
                                    ? static_cast<PcodeOpcode>(native_op.opcode_value)
                                    : PcodeOpcode::unknown;
            const bool opcode_matches = pcode_opcode_name(opcode) == native_op.opcode && native_op.opcode != "UNKNOWN";
            const auto semantics = pcode_operation_semantics(native_op.opcode);
            if (native_op.opcode == "COPY" && native_op.input_values.size() == 1U) {
                const auto input = values.find(native_op.input_values.front());
                if (input == values.end())
                    return std::unexpected(ConditionDagFailure::malformed_payload);
                if (input->second->width_bytes == value->second->width_bytes)
                    result = derive(input->first);
                else
                    result = opaque_nonzero(value_id);
            } else if (opcode_matches && semantics.kind == PcodeSemanticKind::comparison) {
                const bool unary_nan = opcode == PcodeOpcode::float_nan;
                const std::size_t expected_inputs = unary_nan ? 1U : 2U;
                if (native_op.input_values.size() != expected_inputs) {
                    result = opaque_nonzero(value_id);
                } else {
                    auto left = operand_for_value(native_op.input_values[0]);
                    if (!left)
                        return std::unexpected(left.error());
                    std::optional<ConditionOperandRef> right_operand;
                    if (expected_inputs == 2U) {
                        auto right = operand_for_value(native_op.input_values[1]);
                        if (!right)
                            return std::unexpected(right.error());
                        if (!*left || !*right) {
                            result = std::optional<ConditionExpressionId>{};
                        } else if (std::visit([](const auto& lhs) { return lhs.bit_width; }, **left) !=
                                   std::visit([](const auto& rhs) { return rhs.bit_width; }, **right)) {
                            unknown_reason = "comparison operands have different widths";
                            result = std::optional<ConditionExpressionId>{};
                        } else {
                            right_operand = std::move(**right);
                        }
                    }
                    if (expected_inputs == 1U && !*left)
                        result = std::optional<ConditionExpressionId>{};
                    else if (*left && (expected_inputs == 1U || right_operand)) {
                        const auto comparison_width =
                            std::visit([](const auto& observation) { return observation.bit_width; }, **left);
                        ConditionAtom atom;
                        atom.kind = ConditionAtomKind::comparison;
                        atom.opcode = opcode;
                        atom.comparison_domain = semantics.comparison_domain;
                        atom.left = std::move(**left);
                        atom.right = std::move(right_operand);
                        atom.comparison_width_bits = comparison_width;
                        auto expression = builder.atom(std::move(atom));
                        result = expression ? ConditionDagResult<std::optional<ConditionExpressionId>>{std::optional<
                                                  ConditionExpressionId>{std::move(*expression)}}
                                            : ConditionDagResult<std::optional<ConditionExpressionId>>{
                                                  std::unexpected(expression.error())};
                    }
                }
            } else if ((native_op.opcode == "BOOL_NEGATE" && native_op.input_values.size() == 1U) ||
                       ((native_op.opcode == "BOOL_AND" || native_op.opcode == "BOOL_OR") &&
                        native_op.input_values.size() == 2U)) {
                std::vector<ConditionExpressionId> inputs;
                for (const auto input_value : native_op.input_values) {
                    auto input = derive(input_value);
                    if (!input)
                        return std::unexpected(input.error());
                    if (!*input) {
                        result = std::optional<ConditionExpressionId>{};
                        break;
                    }
                    inputs.push_back(**input);
                }
                if (inputs.size() == native_op.input_values.size()) {
                    if (native_op.opcode == "BOOL_NEGATE") {
                        auto negated = builder.negate(inputs.front());
                        result = negated ? ConditionDagResult<std::optional<ConditionExpressionId>>{std::optional<
                                               ConditionExpressionId>{std::move(*negated)}}
                                         : ConditionDagResult<std::optional<ConditionExpressionId>>{
                                               std::unexpected(negated.error())};
                    } else {
                        auto combined =
                            native_op.opcode == "BOOL_AND" ? builder.all_of(inputs) : builder.any_of(inputs);
                        result = combined ? ConditionDagResult<std::optional<ConditionExpressionId>>{std::optional<
                                                ConditionExpressionId>{std::move(*combined)}}
                                          : ConditionDagResult<std::optional<ConditionExpressionId>>{
                                                std::unexpected(combined.error())};
                    }
                }
            } else {
                // Unsupported producers remain exact opaque value tests; their internals are never guessed.
                result = opaque_nonzero(value_id);
            }
        }
        active_values.erase(value_id);
        if (!result)
            return std::unexpected(result.error());
        if (*result)
            completed_values.emplace(value_id, **result);
        return result;
    };

    auto root = derive(condition_value);
    if (!root) {
        if (root.error() != ConditionDagFailure::budget_exceeded)
            return std::unexpected(root.error());
        // True admits every route, so this explicit widened result is safe for may-reach queries but proves no fact.
        ConditionDagBuilder widened_builder{1U};
        auto widened_true = widened_builder.true_expression();
        if (!widened_true)
            return std::unexpected(widened_true.error());
        auto widened_dag = widened_builder.finish(*widened_true);
        if (!widened_dag)
            return std::unexpected(widened_dag.error());
        GuardSummary summary{*widened_true,
                             GuardPrecision::necessary_overapproximation,
                             std::move(context),
                             {"condition DAG node budget exceeded"}};
        return ConditionExpressionExtraction{graph_id, condition_value, std::move(*widened_dag), std::move(summary)};
    }
    if (!*root) {
        if (unknown_reason.empty())
            unknown_reason = "condition expression could not be represented with the captured facts";
        GuardSummary summary{std::nullopt, GuardPrecision::unknown, std::move(context), {std::move(unknown_reason)}};
        return ConditionExpressionExtraction{graph_id, condition_value, std::nullopt, std::move(summary)};
    }
    auto dag = builder.finish(**root);
    if (!dag)
        return std::unexpected(dag.error());
    GuardSummary summary{**root, GuardPrecision::exact, std::move(context), {}};
    return ConditionExpressionExtraction{graph_id, condition_value, std::move(*dag), std::move(summary)};
}

ConditionDagResult<void> validate_condition_expression_against_graph(const ConditionExpressionExtraction& extraction,
                                                                     const FunctionDataFlowGraphPayload& graph) {
    std::unordered_map<std::uint32_t, const HighPcodeValue*> values;
    std::unordered_map<std::uint64_t, const HighPcodeOperation*> operations;
    for (const auto& value : graph.values)
        if (!values.emplace(value.id, &value).second || value.width_bytes == 0U)
            return std::unexpected(ConditionDagFailure::malformed_payload);
    for (const auto& operation : graph.operations)
        if (!operations.emplace(operation.id, &operation).second)
            return std::unexpected(ConditionDagFailure::malformed_payload);

    const auto source = values.find(extraction.condition_value);
    if (extraction.graph_id.empty() || source == values.end())
        return std::unexpected(ConditionDagFailure::unknown_reference);
    const auto value_width_matches = [&](const ConditionValueObservation& observation) {
        const auto found = values.find(observation.value_id);
        return observation.graph_id == extraction.graph_id && found != values.end() &&
               static_cast<std::uint64_t>(found->second->width_bytes) * 8U == observation.bit_width;
    };
    const auto memory_width_matches = [&](const ConditionMemoryObservation& observation) {
        const auto found = operations.find(observation.operation_id);
        if (observation.graph_id != extraction.graph_id || found == operations.end() ||
            found->second->opcode != "LOAD" || !found->second->output_value)
            return false;
        const auto output = values.find(*found->second->output_value);
        return output != values.end() &&
               static_cast<std::uint64_t>(output->second->width_bytes) * 8U == observation.bit_width;
    };
    const auto operand_matches = [&](const ConditionOperandRef& operand) {
        return std::visit(
            [&](const auto& observation) {
                using Observation = std::remove_cvref_t<decltype(observation)>;
                if constexpr (std::is_same_v<Observation, ConditionValueObservation>)
                    return value_width_matches(observation);
                else
                    return memory_width_matches(observation);
            },
            operand);
    };

    // A widened true guard still belongs to its source DFG even though it contains no source atom.
    if (!extraction.dag)
        return extraction.summary.precision == GuardPrecision::unknown
                   ? ConditionDagResult<void>{}
                   : ConditionDagResult<void>{std::unexpected(ConditionDagFailure::invalid_expression)};
    for (const auto& node : extraction.dag->nodes())
        if (node.kind == ConditionExpressionKind::atom && (!node.atom || !operand_matches(node.atom->left) ||
                                                           (node.atom->right && !operand_matches(*node.atom->right))))
            return std::unexpected(ConditionDagFailure::unknown_reference);
    return {};
}

ConditionDagResult<std::string>
encode_condition_expression_extraction(const ConditionExpressionExtraction& extraction) {
    using condition_detail::Json;
    if (extraction.graph_id.empty() || extraction.graph_id.value().size() > 128U ||
        extraction.summary.context.empty() || extraction.summary.context.value().size() > 128U)
        return std::unexpected(ConditionDagFailure::invalid_expression);
    Json document;
    document["schema"] = "condition-expression-extraction.v1";
    document["graphId"] = extraction.graph_id.value();
    document["conditionValue"] = extraction.condition_value;
    Json summary;
    summary["precision"] = extraction.summary.precision == GuardPrecision::exact ? "exact"
                           : extraction.summary.precision == GuardPrecision::necessary_overapproximation
                               ? "necessaryOverapproximation"
                           : extraction.summary.precision == GuardPrecision::unknown ? "unknown"
                                                                                     : "invalid";
    summary["context"] = extraction.summary.context.value();
    summary["expression"] =
        extraction.summary.expression ? Json(extraction.summary.expression->value()) : Json(nullptr);
    summary["reasons"] = extraction.summary.reasons;
    document["summary"] = std::move(summary);
    if (extraction.dag) {
        if (const auto valid = validate_guard_summary(extraction.summary, *extraction.dag);
            !valid || extraction.summary.expression != extraction.dag->root())
            return std::unexpected(ConditionDagFailure::invalid_expression);
        const auto encoded_dag = encode_condition_expression_dag(*extraction.dag);
        if (!encoded_dag)
            return std::unexpected(encoded_dag.error());
        document["dag"] = Json::parse(*encoded_dag);
    } else {
        if (extraction.summary.precision != GuardPrecision::unknown || extraction.summary.expression ||
            extraction.summary.reasons.empty() || extraction.summary.reasons.size() > 32U ||
            std::ranges::any_of(extraction.summary.reasons,
                                [](const auto& reason) { return reason.empty() || reason.size() > 256U; }))
            return std::unexpected(ConditionDagFailure::invalid_expression);
        document["dag"] = nullptr;
    }
    const auto encoded = document.dump();
    return encoded.size() <= condition_expression_max_payload_bytes
               ? ConditionDagResult<std::string>{encoded}
               : ConditionDagResult<std::string>{std::unexpected(ConditionDagFailure::budget_exceeded)};
}

ConditionDagResult<ConditionExpressionExtraction> decode_condition_expression_extraction(std::string_view encoded) {
    using condition_detail::Json;
    if (encoded.size() > condition_expression_max_payload_bytes)
        return std::unexpected(ConditionDagFailure::budget_exceeded);
    try {
        const auto document = Json::parse(encoded);
        if (!document.is_object() || document.at("schema").get<std::string>() != "condition-expression-extraction.v1")
            return std::unexpected(ConditionDagFailure::malformed_payload);
        const HypothesisId graph_id{document.at("graphId").get<std::string>()};
        const auto condition_value = document.at("conditionValue").get<std::uint32_t>();
        const auto& encoded_summary = document.at("summary");
        const auto precision_name = encoded_summary.at("precision").get<std::string>();
        GuardPrecision precision;
        if (precision_name == "exact")
            precision = GuardPrecision::exact;
        else if (precision_name == "necessaryOverapproximation")
            precision = GuardPrecision::necessary_overapproximation;
        else if (precision_name == "unknown")
            precision = GuardPrecision::unknown;
        else
            return std::unexpected(ConditionDagFailure::malformed_payload);
        GuardSummary summary;
        summary.precision = precision;
        summary.context = ConditionContextRef{encoded_summary.at("context").get<std::string>()};
        if (!encoded_summary.at("expression").is_null())
            summary.expression = ConditionExpressionId{encoded_summary.at("expression").get<std::string>()};
        summary.reasons = encoded_summary.at("reasons").get<std::vector<std::string>>();
        std::optional<ConditionExpressionDag> dag;
        if (!document.at("dag").is_null()) {
            const auto encoded_dag = document.at("dag").dump();
            auto decoded_dag = decode_condition_expression_dag(encoded_dag);
            if (!decoded_dag)
                return std::unexpected(decoded_dag.error());
            dag = std::move(*decoded_dag);
        }
        ConditionExpressionExtraction result{graph_id, condition_value, std::move(dag), std::move(summary)};
        if (!result.dag) {
            if (result.summary.precision != GuardPrecision::unknown || result.summary.expression ||
                result.summary.reasons.empty() || result.graph_id.empty() || result.graph_id.value().size() > 128U ||
                result.summary.context.empty() || result.summary.context.value().size() > 128U)
                return std::unexpected(ConditionDagFailure::invalid_expression);
        } else if (const auto valid = validate_guard_summary(result.summary, *result.dag);
                   !valid || result.summary.expression != result.dag->root()) {
            return std::unexpected(ConditionDagFailure::invalid_expression);
        }
        const auto canonical = encode_condition_expression_extraction(result);
        if (!canonical || *canonical != encoded)
            return std::unexpected(ConditionDagFailure::noncanonical_payload);
        return result;
    } catch (const std::exception&) {
        return std::unexpected(ConditionDagFailure::malformed_payload);
    }
}

ConditionDagResult<std::string> encode_condition_expression_dag(const ConditionExpressionDag& dag) {
    using condition_detail::Json;
    Json document;
    document["schema"] = "condition-expression-dag.v1";
    document["root"] = dag.root().value();
    document["nodes"] = Json::array();
    if (dag.nodes().empty() || dag.nodes().size() > condition_expression_max_node_count ||
        dag.find(dag.root()) == nullptr)
        return std::unexpected(ConditionDagFailure::invalid_expression);
    for (const auto& node : dag.nodes()) {
        Json item;
        item["id"] = node.id.value();
        item["kind"] = condition_detail::node_kind_name(node.kind);
        switch (node.kind) {
            case ConditionExpressionKind::constant:
                item["value"] = node.constant_value;
                break;
            case ConditionExpressionKind::atom:
                if (!node.atom)
                    return std::unexpected(ConditionDagFailure::invalid_expression);
                item["atom"] = condition_detail::encode_atom(*node.atom);
                break;
            case ConditionExpressionKind::negate:
            case ConditionExpressionKind::conjunction:
            case ConditionExpressionKind::disjunction:
                item["children"] = Json::array();
                for (const auto& child : node.children)
                    item["children"].push_back(child.value());
                break;
        }
        document["nodes"].push_back(std::move(item));
    }
    auto encoded_json = document.dump();
    if (encoded_json.size() > condition_expression_max_payload_bytes)
        return std::unexpected(ConditionDagFailure::budget_exceeded);
    return encoded_json;
}

ConditionDagResult<ConditionExpressionDag> decode_condition_expression_dag(std::string_view encoded,
                                                                           std::size_t maximum_nodes) {
    using condition_detail::Json;
    if (encoded.size() > condition_expression_max_payload_bytes)
        return std::unexpected(ConditionDagFailure::budget_exceeded);
    try {
        const auto document = Json::parse(encoded);
        if (!document.is_object() || document.at("schema").get<std::string>() != "condition-expression-dag.v1" ||
            !document.at("root").is_string() || !document.at("nodes").is_array())
            return std::unexpected(ConditionDagFailure::malformed_payload);
        const auto& encoded_nodes = document.at("nodes");
        const auto bounded_node_count = std::min(maximum_nodes, condition_expression_max_node_count);
        if (encoded_nodes.size() > bounded_node_count || encoded_nodes.empty())
            return std::unexpected(ConditionDagFailure::budget_exceeded);
        std::unordered_map<std::string, Json> records;
        for (const auto& item : encoded_nodes) {
            if (!item.is_object() || !item.contains("id") || !item.at("id").is_string())
                return std::unexpected(ConditionDagFailure::malformed_payload);
            const auto id = item.at("id").get<std::string>();
            if (id.empty() || !records.emplace(id, item).second)
                return std::unexpected(ConditionDagFailure::malformed_payload);
        }

        ConditionDagBuilder builder{bounded_node_count};
        std::unordered_map<std::string, ConditionExpressionId> rebuilt;
        std::unordered_set<std::string> active;
        std::function<ConditionDagResult<ConditionExpressionId>(const std::string&)> rebuild;
        rebuild = [&](const std::string& encoded_id) -> ConditionDagResult<ConditionExpressionId> {
            if (const auto found = rebuilt.find(encoded_id); found != rebuilt.end())
                return found->second;
            const auto record = records.find(encoded_id);
            // A back-edge is malformed rather than a fixed point: expression IDs must describe a DAG.
            if (record == records.end() || !active.insert(encoded_id).second)
                return std::unexpected(ConditionDagFailure::malformed_payload);
            const auto& item = record->second;
            const auto kind = item.at("kind").get<std::string>();
            ConditionDagResult<ConditionExpressionId> result = std::unexpected(ConditionDagFailure::malformed_payload);
            if (kind == "constant") {
                const auto value = item.at("value").get<bool>();
                result = value ? builder.true_expression() : builder.false_expression();
            } else if (kind == "atom") {
                auto atom = condition_detail::decode_atom(item.at("atom"));
                result = atom ? builder.atom(std::move(*atom))
                              : ConditionDagResult<ConditionExpressionId>{std::unexpected(atom.error())};
            } else if (kind == "not" || kind == "and" || kind == "or") {
                const auto& children_json = item.at("children");
                if (!children_json.is_array() || children_json.empty()) {
                    active.erase(encoded_id);
                    return std::unexpected(ConditionDagFailure::malformed_payload);
                }
                std::vector<ConditionExpressionId> children;
                children.reserve(children_json.size());
                for (const auto& child_json : children_json) {
                    const auto child_text = child_json.get<std::string>();
                    auto child = rebuild(child_text);
                    if (!child) {
                        active.erase(encoded_id);
                        return std::unexpected(child.error());
                    }
                    children.push_back(std::move(*child));
                }
                if (kind == "not") {
                    if (children.size() != 1U) {
                        active.erase(encoded_id);
                        return std::unexpected(ConditionDagFailure::malformed_payload);
                    }
                    result = builder.negate(children.front());
                } else if (kind == "and") {
                    result = builder.all_of(children);
                } else {
                    result = builder.any_of(children);
                }
            }
            active.erase(encoded_id);
            if (!result)
                return std::unexpected(result.error());
            if (result->value() != encoded_id)
                return std::unexpected(ConditionDagFailure::noncanonical_payload);
            rebuilt.emplace(encoded_id, *result);
            return *result;
        };

        const auto root_text = document.at("root").get<std::string>();
        auto root = rebuild(root_text);
        if (!root)
            return std::unexpected(root.error());
        auto dag = builder.finish(*root);
        if (!dag)
            return std::unexpected(dag.error());
        const auto canonical = encode_condition_expression_dag(*dag);
        if (!canonical || *canonical != encoded)
            return std::unexpected(ConditionDagFailure::noncanonical_payload);
        return dag;
    } catch (const std::exception&) {
        return std::unexpected(ConditionDagFailure::malformed_payload);
    }
}

ConditionDagResult<ConditionEdgeGuardExtraction>
derive_condition_edge_guard(const DecompilationHighControlFlowEdge& edge,
                            const ConditionExpressionExtraction* condition, ConditionContextRef context,
                            std::size_t maximum_nodes) {
    if (context.empty() || context.value().size() > 128U)
        return std::unexpected(ConditionDagFailure::invalid_expression);

    const auto unknown_guard = [&](std::string reason) {
        return ConditionEdgeGuardExtraction{
            edge, std::nullopt, GuardSummary{std::nullopt, GuardPrecision::unknown, context, {std::move(reason)}}};
    };
    const auto widened_true_guard = [&](std::string reason) -> ConditionDagResult<ConditionEdgeGuardExtraction> {
        ConditionDagBuilder builder{maximum_nodes};
        const auto root = builder.true_expression();
        if (!root)
            return std::unexpected(root.error());
        const auto widened_dag = builder.finish(*root);
        if (!widened_dag)
            return std::unexpected(widened_dag.error());
        return ConditionEdgeGuardExtraction{
            edge, *widened_dag,
            GuardSummary{*root, GuardPrecision::necessary_overapproximation, context, {std::move(reason)}}};
    };

    // Unknown cannot be folded to true or false because a missing capture may hide a control dependency.
    if (edge.condition_state == DecompilationHighControlFlowConditionState::unknown)
        return unknown_guard("native CFG edge condition state is unknown");

    if (edge.condition_state == DecompilationHighControlFlowConditionState::no_condition) {
        // No captured CBRANCH does not prove an unconditional route: switches, indirect branches and missing
        // terminator capture can also arrive here. True is a safe may-reach widening, but not an exact guard.
        return widened_true_guard("edge has no captured CBRANCH condition; exact route semantics are unavailable");
    }

    if (edge.condition_state != DecompilationHighControlFlowConditionState::cbranch)
        return unknown_guard("native CFG edge uses an unsupported condition state");
    // Require all captured facts so an older/partial CFG row cannot manufacture an exact edge formula. The
    // fall-through flag is a completeness check; true-output identity and boolean_flip determine the formula.
    if (!condition || !edge.branch_condition_value || !edge.native_true_edge || !edge.condition_boolean_flip ||
        !edge.fallthrough_when_true)
        return unknown_guard("native CBRANCH condition or polarity facts are incomplete");
    if (condition->graph_id.empty() || condition->condition_value != *edge.branch_condition_value ||
        condition->summary.context != context)
        return std::unexpected(ConditionDagFailure::invalid_expression);
    if (condition->summary.precision == GuardPrecision::unknown) {
        if (condition->dag || condition->summary.expression)
            return std::unexpected(ConditionDagFailure::invalid_expression);
        return unknown_guard("source condition expression is unknown");
    }
    if ((condition->summary.precision != GuardPrecision::exact &&
         condition->summary.precision != GuardPrecision::necessary_overapproximation) ||
        !condition->dag || !condition->summary.expression)
        return std::unexpected(ConditionDagFailure::invalid_expression);
    if (condition->summary.expression != condition->dag->root())
        return std::unexpected(ConditionDagFailure::invalid_expression);

    // The native true output includes boolean_flip; invert only when both flags identify opposite truth conventions.
    const bool negate = *edge.native_true_edge == *edge.condition_boolean_flip;
    if (!negate) {
        return ConditionEdgeGuardExtraction{
            edge, *condition->dag,
            GuardSummary{condition->dag->root(), condition->summary.precision, context, condition->summary.reasons}};
    }

    // Complementing a widened superset would produce an unsafe subset, so this route must remain unknown.
    if (condition->summary.precision != GuardPrecision::exact)
        return unknown_guard("a widened condition cannot be safely negated into an edge overapproximation");

    ConditionDagBuilder builder{maximum_nodes};
    const auto imported_root = builder.import_expression(*condition->dag);
    if (!imported_root) {
        if (imported_root.error() == ConditionDagFailure::budget_exceeded)
            return widened_true_guard("branch-polarity construction exceeded the configured DAG budget");
        return std::unexpected(imported_root.error());
    }
    const auto negated_root = builder.negate(*imported_root);
    if (!negated_root) {
        if (negated_root.error() == ConditionDagFailure::budget_exceeded)
            return widened_true_guard("branch-polarity construction exceeded the configured DAG budget");
        return std::unexpected(negated_root.error());
    }
    const auto negated_dag = builder.finish(*negated_root);
    if (!negated_dag)
        return std::unexpected(negated_dag.error());
    return ConditionEdgeGuardExtraction{edge, *negated_dag,
                                        GuardSummary{*negated_root, GuardPrecision::exact, context, {}}};
}

ConditionDagResult<std::string>
encode_condition_edge_guard_payload(const ConditionEdgeGuardHypothesisPayload& payload) {
    using condition_detail::Json;
    const auto valid_id = [](const HypothesisId& id) { return !id.empty() && id.value().size() <= 128U; };
    if (!valid_id(payload.cfg_id) || !valid_id(payload.dfg_id) ||
        (payload.condition_hypothesis_id && !valid_id(*payload.condition_hypothesis_id)) ||
        payload.summary.context.empty() || payload.summary.context.value().size() > 128U ||
        payload.summary.reasons.size() > 32U || std::ranges::any_of(payload.summary.reasons, [](const auto& reason) {
            return reason.empty() || reason.size() > 256U;
        }))
        return std::unexpected(ConditionDagFailure::invalid_expression);
    if (payload.summary.precision == GuardPrecision::unknown) {
        if (payload.summary.expression || payload.summary.reasons.empty())
            return std::unexpected(ConditionDagFailure::invalid_expression);
    } else if ((payload.summary.precision != GuardPrecision::exact &&
                payload.summary.precision != GuardPrecision::necessary_overapproximation) ||
               !payload.summary.expression || payload.summary.expression->value().empty() ||
               payload.summary.expression->value().size() > 128U) {
        return std::unexpected(ConditionDagFailure::invalid_expression);
    }

    Json edge;
    edge["sourceBlock"] = payload.edge.source_block;
    edge["targetBlock"] = payload.edge.target_block;
    edge["outgoingOrdinal"] = payload.edge.outgoing_ordinal;
    edge["incomingOrdinal"] = payload.edge.incoming_ordinal;
    edge["backEdge"] = payload.edge.back_edge;
    edge["loopEdge"] = payload.edge.loop_edge;
    edge["irreducible"] = payload.edge.irreducible;
    edge["gotoEdge"] = payload.edge.goto_edge;
    edge["loopExit"] = payload.edge.loop_exit;
    edge["defaultSwitch"] = payload.edge.default_switch;
    switch (payload.edge.condition_state) {
        case DecompilationHighControlFlowConditionState::unknown:
            edge["conditionState"] = "unknown";
            break;
        case DecompilationHighControlFlowConditionState::no_condition:
            edge["conditionState"] = "noCondition";
            break;
        case DecompilationHighControlFlowConditionState::cbranch:
            edge["conditionState"] = "cbranch";
            break;
        default:
            return std::unexpected(ConditionDagFailure::invalid_expression);
    }
    edge["branchConditionValue"] =
        payload.edge.branch_condition_value ? Json(*payload.edge.branch_condition_value) : Json(nullptr);
    edge["nativeTrueEdge"] = payload.edge.native_true_edge ? Json(*payload.edge.native_true_edge) : Json(nullptr);
    edge["conditionBooleanFlip"] =
        payload.edge.condition_boolean_flip ? Json(*payload.edge.condition_boolean_flip) : Json(nullptr);
    edge["fallthroughWhenTrue"] =
        payload.edge.fallthrough_when_true ? Json(*payload.edge.fallthrough_when_true) : Json(nullptr);

    Json summary;
    summary["precision"] = payload.summary.precision == GuardPrecision::exact ? "exact"
                           : payload.summary.precision == GuardPrecision::necessary_overapproximation
                               ? "necessaryOverapproximation"
                               : "unknown";
    summary["context"] = payload.summary.context.value();
    summary["expression"] = payload.summary.expression ? Json(payload.summary.expression->value()) : Json(nullptr);
    summary["reasons"] = payload.summary.reasons;

    Json document;
    document["schema"] = "condition-edge-guard.v1";
    document["cfgId"] = payload.cfg_id.value();
    document["dfgId"] = payload.dfg_id.value();
    document["conditionHypothesisId"] =
        payload.condition_hypothesis_id ? Json(payload.condition_hypothesis_id->value()) : Json(nullptr);
    document["edge"] = std::move(edge);
    document["summary"] = std::move(summary);
    const auto encoded = document.dump();
    return encoded.size() <= condition_expression_max_payload_bytes
               ? ConditionDagResult<std::string>{encoded}
               : ConditionDagResult<std::string>{std::unexpected(ConditionDagFailure::budget_exceeded)};
}

ConditionDagResult<ConditionEdgeGuardHypothesisPayload> decode_condition_edge_guard_payload(std::string_view encoded) {
    using condition_detail::Json;
    if (encoded.size() > condition_expression_max_payload_bytes)
        return std::unexpected(ConditionDagFailure::budget_exceeded);
    try {
        const auto document = Json::parse(encoded);
        if (!document.is_object() || document.at("schema").get<std::string>() != "condition-edge-guard.v1")
            return std::unexpected(ConditionDagFailure::malformed_payload);
        const auto& encoded_edge = document.at("edge");
        DecompilationHighControlFlowEdge edge;
        edge.source_block = encoded_edge.at("sourceBlock").get<std::uint32_t>();
        edge.target_block = encoded_edge.at("targetBlock").get<std::uint32_t>();
        edge.outgoing_ordinal = encoded_edge.at("outgoingOrdinal").get<std::uint32_t>();
        edge.incoming_ordinal = encoded_edge.at("incomingOrdinal").get<std::uint32_t>();
        edge.back_edge = encoded_edge.at("backEdge").get<bool>();
        edge.loop_edge = encoded_edge.at("loopEdge").get<bool>();
        edge.irreducible = encoded_edge.at("irreducible").get<bool>();
        edge.goto_edge = encoded_edge.at("gotoEdge").get<bool>();
        edge.loop_exit = encoded_edge.at("loopExit").get<bool>();
        edge.default_switch = encoded_edge.at("defaultSwitch").get<bool>();
        const auto condition_state = encoded_edge.at("conditionState").get<std::string>();
        if (condition_state == "unknown")
            edge.condition_state = DecompilationHighControlFlowConditionState::unknown;
        else if (condition_state == "noCondition")
            edge.condition_state = DecompilationHighControlFlowConditionState::no_condition;
        else if (condition_state == "cbranch")
            edge.condition_state = DecompilationHighControlFlowConditionState::cbranch;
        else
            return std::unexpected(ConditionDagFailure::malformed_payload);
        const auto read_optional = [](const Json& value, auto& destination) {
            using Value = typename std::remove_reference_t<decltype(destination)>::value_type;
            if (value.is_null()) {
                destination.reset();
                return true;
            }
            try {
                destination = value.template get<Value>();
                return true;
            } catch (const std::exception&) {
                return false;
            }
        };
        if (!read_optional(encoded_edge.at("branchConditionValue"), edge.branch_condition_value) ||
            !read_optional(encoded_edge.at("nativeTrueEdge"), edge.native_true_edge) ||
            !read_optional(encoded_edge.at("conditionBooleanFlip"), edge.condition_boolean_flip) ||
            !read_optional(encoded_edge.at("fallthroughWhenTrue"), edge.fallthrough_when_true))
            return std::unexpected(ConditionDagFailure::malformed_payload);

        const auto& encoded_summary = document.at("summary");
        const auto precision_name = encoded_summary.at("precision").get<std::string>();
        GuardPrecision precision;
        if (precision_name == "exact")
            precision = GuardPrecision::exact;
        else if (precision_name == "necessaryOverapproximation")
            precision = GuardPrecision::necessary_overapproximation;
        else if (precision_name == "unknown")
            precision = GuardPrecision::unknown;
        else
            return std::unexpected(ConditionDagFailure::malformed_payload);
        GuardSummary summary;
        summary.precision = precision;
        summary.context = ConditionContextRef{encoded_summary.at("context").get<std::string>()};
        if (!encoded_summary.at("expression").is_null())
            summary.expression = ConditionExpressionId{encoded_summary.at("expression").get<std::string>()};
        summary.reasons = encoded_summary.at("reasons").get<std::vector<std::string>>();
        std::optional<HypothesisId> condition_hypothesis_id;
        if (!document.at("conditionHypothesisId").is_null())
            condition_hypothesis_id = HypothesisId{document.at("conditionHypothesisId").get<std::string>()};
        ConditionEdgeGuardHypothesisPayload result{HypothesisId{document.at("cfgId").get<std::string>()},
                                                   HypothesisId{document.at("dfgId").get<std::string>()},
                                                   std::move(condition_hypothesis_id), edge, std::move(summary)};
        const auto canonical = encode_condition_edge_guard_payload(result);
        if (!canonical)
            return std::unexpected(canonical.error());
        return *canonical == encoded ? ConditionDagResult<ConditionEdgeGuardHypothesisPayload>{std::move(result)}
                                     : ConditionDagResult<ConditionEdgeGuardHypothesisPayload>{
                                           std::unexpected(ConditionDagFailure::noncanonical_payload)};
    } catch (const std::exception&) {
        return std::unexpected(ConditionDagFailure::malformed_payload);
    }
}

} // namespace recode::core
