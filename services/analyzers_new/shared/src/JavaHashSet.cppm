// Module purpose: preserve Java HashSet's HashMap bucket traversal, including
// red-black tree bins, linked-chain ordering, resize splitting, and iterator
// removal. Tree ordering accelerates key lookup, while the linked chain remains
// the observable traversal contract used by the translated entry-point analyzer.
export module analyzers_new.JavaHashSet;
import std;

export namespace ghidra::util::datastruct {
/// Default Java object hash adapter. @tparam T Nullable shared identity handle with hashCode().
template<class T> struct JavaObjectHash {
    /// Preserve all signed hash bits and null's zero hash. @param value Java-like handle.
    /// @return Raw hashCode bits, before HashMap's spread operation.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    std::uint32_t operator()(const T& value) const { return value ? static_cast<std::uint32_t>(value->hashCode()) : 0; }
};

/// Java String hashing over UTF-16 code units, with native strings encoded as UTF-8.
template<> struct JavaObjectHash<std::string> {
    /// Decode valid UTF-8 and preserve Java's modulo-2^32 UTF-16 polynomial hash.
    /// @param value Native UTF-8 representation of a nonnull Java String.
    /// @return Raw signed-hash bits; malformed native UTF-8 fails rather than inventing a Java value.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java (HashSet<String>)
    std::uint32_t operator()(std::string_view value) const {
        std::uint32_t result = 0;
        for (std::size_t index = 0; index < value.size();) {
            const auto first = static_cast<unsigned char>(value[index++]);
            std::uint32_t point = first;
            unsigned remaining = 0;
            std::uint32_t minimum = 0;
            if ((first & 0xe0) == 0xc0) { point &= 0x1f; remaining = 1; minimum = 0x80; }
            else if ((first & 0xf0) == 0xe0) { point &= 0x0f; remaining = 2; minimum = 0x800; }
            else if ((first & 0xf8) == 0xf0) { point &= 7; remaining = 3; minimum = 0x10000; }
            else if (first >= 0x80) throw std::invalid_argument("Invalid UTF-8 Java String representation");
            while (remaining-- > 0) {
                if (index >= value.size()) throw std::invalid_argument("Truncated UTF-8 Java String representation");
                const auto next = static_cast<unsigned char>(value[index++]);
                if ((next & 0xc0) != 0x80) throw std::invalid_argument("Invalid UTF-8 continuation");
                point = (point << 6) | (next & 0x3f);
            }
            if (point < minimum || point > 0x10ffff || (point >= 0xd800 && point <= 0xdfff))
                throw std::invalid_argument("Noncanonical UTF-8 Java String representation");
            if (point >= 0x10000) {
                point -= 0x10000;
                result = 31 * result + (0xd800 + (point >> 10));
                result = 31 * result + (0xdc00 + (point & 0x3ff));
            } else result = 31 * result + point;
        }
        return result;
    }
};

/// Default Java identity-or-value equality. @tparam T Nullable handle exposing equals().
template<class T> struct JavaObjectEqual {
    /// Compare references first, then the requested key's equals method. @param a Lookup key.
    /// @param b Stored key. @return Java HashMap key equality, including null.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    bool operator()(const T& a, const T& b) const { return a == b || (a && b && a->equals(b)); }
};

/// UTF-8 canonical representations compare by value just as their corresponding Java Strings.
template<> struct JavaObjectEqual<std::string> {
    /// Compare decoded-value-equivalent canonical strings. @param a Lookup value. @param b Stored value.
    /// @return True for identical Java String contents.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java (HashSet<String>)
    bool operator()(const std::string& a, const std::string& b) const { return a == b; }
};

/// Source collection-order dependency, separate from address-set numeric ordering.
/// @tparam T Java-like key value. @tparam Hash Raw hashCode adapter. @tparam Equal Java equals adapter.
template<class T, class Hash = JavaObjectHash<T>, class Equal = JavaObjectEqual<T>>
class JavaHashSet {
    /// Treeification starts when adding the ninth node; smaller tables resize instead.
    static constexpr std::size_t TREEIFY_THRESHOLD = 8;
    /// Split tree bins at six nodes or fewer become ordinary linked bins.
    static constexpr std::size_t UNTREEIFY_THRESHOLD = 6;
    /// Tree nodes are worthwhile only after the backing table reaches this capacity.
    static constexpr std::size_t MIN_TREEIFY_CAPACITY = 64;

    /// HashMap list node; tree bins replace these nodes while preserving key identity.
    struct Node {
        /// Spread hash cached at insertion, including mutable-key behavior.
        std::uint32_t hash;
        /// Original key identity; equal insertions must not replace it.
        T key;
        /// Observable traversal successor, kept separate from red-black links.
        std::shared_ptr<Node> next;

        /// Retain a key and its stable bucket-chain successor.
        /// @param spread HashMap-spread hash cached when the key was inserted.
        /// @param value Original key value or nullable handle.
        /// @param successor Next node in the observable bucket traversal chain.
        Node(std::uint32_t spread, T value, std::shared_ptr<Node> successor)
            : hash(spread), key(std::move(value)), next(std::move(successor)) {}
        /// Permit safe discrimination between ordinary and tree-bin nodes.
        virtual ~Node() = default;
    };

    /// Tree-bin node; weak parent/previous links avoid ownership cycles while the table chain owns nodes.
    struct TreeNode final : Node {
        /// Red-black parent used to recover the root after iterator removal.
        std::weak_ptr<TreeNode> parent;
        /// Red-black left child.
        std::shared_ptr<TreeNode> left;
        /// Red-black right child.
        std::shared_ptr<TreeNode> right;
        /// Previous node in the bucket's doubly linked traversal chain.
        std::weak_ptr<TreeNode> prev;
        /// Red-black color; false denotes black and preserves root/balance invariants.
        bool red = false;

        /// Convert one linked node into a tree node without changing its successor.
        /// @param spread Cached spread hash.
        /// @param value Original key.
        /// @param successor Next node in HashMap traversal order.
        TreeNode(std::uint32_t spread, T value, std::shared_ptr<Node> successor)
            : Node(spread, std::move(value), std::move(successor)) {}
    };

    /// Power-of-two table allocated lazily by the first addition.
    std::vector<std::shared_ptr<Node>> table_;
    /// Original default load threshold; resize after insertion when size exceeds it.
    std::size_t threshold_ = 0;
    /// Number of distinct keys; Java collection size is a signed int.
    std::int32_t size_ = 0;
    /// Structural modification sequence for fail-fast iterators.
    std::uint32_t modCount_ = 0;
    /// Raw hash adapter; empty by default but supports instrumented fixtures.
    [[no_unique_address]] Hash hash_;
    /// Identity/value comparator consistent with the Java key contract.
    [[no_unique_address]] Equal equal_;

    /// Apply HashMap's unsigned high-bit spread. @param key Nullable lookup key. @return Spread hash.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.HashSet)
    std::uint32_t hash(const T& key) const { const auto value = hash_(key); return value ^ (value >> 16); }

    /// Decode a canonical UTF-8 string into Java's UTF-16 comparison units.
    /// @param value Native string bytes already subject to Java String hash validation.
    /// @return UTF-16 code units used by String.compareTo, including surrogate pairs.
    /// @throws invalid_argument when the native sequence cannot represent a Java String.
    static std::vector<std::uint16_t> toUtf16(std::string_view value) {
        std::vector<std::uint16_t> units;
        for (std::size_t index = 0; index < value.size();) {
            const auto first = static_cast<unsigned char>(value[index++]);
            std::uint32_t point = first;
            unsigned remaining = 0;
            std::uint32_t minimum = 0;
            if ((first & 0xe0) == 0xc0) { point &= 0x1f; remaining = 1; minimum = 0x80; }
            else if ((first & 0xf0) == 0xe0) { point &= 0x0f; remaining = 2; minimum = 0x800; }
            else if ((first & 0xf8) == 0xf0) { point &= 7; remaining = 3; minimum = 0x10000; }
            else if (first >= 0x80) throw std::invalid_argument("Invalid UTF-8 Java String representation");
            while (remaining-- > 0) {
                if (index >= value.size()) throw std::invalid_argument("Truncated UTF-8 Java String representation");
                const auto next = static_cast<unsigned char>(value[index++]);
                if ((next & 0xc0) != 0x80) throw std::invalid_argument("Invalid UTF-8 continuation");
                point = (point << 6) | (next & 0x3f);
            }
            if (point < minimum || point > 0x10ffff || (point >= 0xd800 && point <= 0xdfff))
                throw std::invalid_argument("Noncanonical UTF-8 Java String representation");
            if (point >= 0x10000) {
                point -= 0x10000;
                units.push_back(static_cast<std::uint16_t>(0xd800 + (point >> 10)));
                units.push_back(static_cast<std::uint16_t>(0xdc00 + (point & 0x3ff)));
            } else units.push_back(static_cast<std::uint16_t>(point));
        }
        return units;
    }

    /// Compare only key types with a faithful Java Comparable mapping.
    /// @param left Candidate key inserted into a tree bin.
    /// @param right Existing key of the same Java-comparable class.
    /// @return Java comparison sign, or empty when either value cannot be compared safely.
    /// HashMap consults Comparable only when spread hashes tie; other paths sort by hash alone.
    static std::optional<int> compareKeys(const T& left, const T& right) {
        if constexpr (std::same_as<T, std::string>) {
            const auto a = toUtf16(left);
            const auto b = toUtf16(right);
            const auto common = std::min(a.size(), b.size());
            for (std::size_t index = 0; index < common; ++index) {
                if (a[index] != b[index]) return a[index] < b[index] ? -1 : 1;
            }
            if (a.size() == b.size()) return 0;
            return a.size() < b.size() ? -1 : 1;
        } else if constexpr (requires(const T& a, const T& b) {
            { a->compareTo(b) } -> std::convertible_to<int>;
        }) {
            if (!left || !right) return std::nullopt;
            return left->compareTo(right);
        } else {
            return std::nullopt;
        }
    }

    /// Require an unambiguous same-hash order instead of substituting identityHashCode.
    /// @param left First key in a same-hash comparison.
    /// @param right Second key in a same-hash comparison.
    /// @return -1 or 1 for a supported nonzero comparison.
    /// @throws runtime_error when the source would need Object.identityHashCode tie ordering.
    static int treeDirection(const T& left, const T& right) {
        const auto comparison = compareKeys(left, right);
        if (!comparison || *comparison == 0)
            throw std::runtime_error("Java HashMap tree bin requires an unsupported equal-hash key tie-break");
        return *comparison < 0 ? -1 : 1;
    }

    /// Convert a known tree node pointer without silently accepting a mixed bin.
    /// @param node Linked node expected to be a TreeNode.
    /// @return Tree representation retaining the same object.
    /// @throws logic_error if an internal tree-bin invariant is broken.
    static std::shared_ptr<TreeNode> asTree(const std::shared_ptr<Node>& node) {
        auto tree = std::dynamic_pointer_cast<TreeNode>(node);
        if (node && !tree) throw std::logic_error("Mixed Java HashMap tree bin");
        return tree;
    }

    /// Recover the unique root through parent links even when it is not the bucket head.
    /// @param node Any node in a tree bin.
    /// @return Root with no parent.
    static std::shared_ptr<TreeNode> rootOf(std::shared_ptr<TreeNode> node) {
        while (node) {
            auto parent = node->parent.lock();
            if (!parent) return node;
            node = std::move(parent);
        }
        return nullptr;
    }

    /// Search by hash/equality, exploring both branches only when Comparable gives no direction.
    /// @param root Subtree root.
    /// @param spread Requested spread hash.
    /// @param key Lookup key.
    /// @return Matching node or null when absent.
    std::shared_ptr<TreeNode> findTreeNode(const std::shared_ptr<TreeNode>& root,
        std::uint32_t spread, const T& key) const {
        auto node = root;
        while (node) {
            if (node->hash > spread) node = node->left;
            else if (node->hash < spread) node = node->right;
            else if (equal_(key, node->key)) return node;
            else if (!node->left) node = node->right;
            else if (!node->right) node = node->left;
            else if (const auto comparison = compareKeys(key, node->key); comparison && *comparison != 0)
                node = *comparison < 0 ? node->left : node->right;
            else {
                // HashMap searches both branches for equal keys before applying its identity tie-break.
                if (auto found = findTreeNode(node->right, spread, key)) return found;
                node = node->left;
            }
        }
        return nullptr;
    }

    /// Move a balanced root to the bucket front while preserving every other chain position.
    /// @param root New red-black root.
    /// @sideeffect Rewires only the bucket's doubly linked traversal chain and table head.
    void moveRootToFront(const std::shared_ptr<TreeNode>& root) {
        if (!root || table_.empty()) return;
        const auto index = (table_.size() - 1) & root->hash;
        auto first = asTree(table_[index]);
        if (root == first) return;
        auto previous = root->prev.lock();
        auto successor = asTree(root->next);
        if (successor) successor->prev = previous;
        if (previous) previous->next = successor;
        if (first) first->prev = root;
        root->next = first;
        root->prev.reset();
        table_[index] = root;
    }

    /// Rotate a subtree left using the parent/child invariant from OpenJDK HashMap.
    /// @param root Current red-black root.
    /// @param pivot Node whose right child moves up.
    /// @return Possibly updated root.
    static std::shared_ptr<TreeNode> rotateLeft(std::shared_ptr<TreeNode> root,
        const std::shared_ptr<TreeNode>& pivot) {
        if (pivot && pivot->right) {
            auto raised = pivot->right;
            pivot->right = raised->left;
            if (pivot->right) pivot->right->parent = pivot;
            auto parent = pivot->parent.lock();
            raised->parent = parent;
            if (!parent) {
                root = raised;
                root->red = false;
            } else if (parent->left == pivot) parent->left = raised;
            else parent->right = raised;
            raised->left = pivot;
            pivot->parent = raised;
        }
        return root;
    }

    /// Rotate a subtree right using the parent/child invariant from OpenJDK HashMap.
    /// @param root Current red-black root.
    /// @param pivot Node whose left child moves up.
    /// @return Possibly updated root.
    static std::shared_ptr<TreeNode> rotateRight(std::shared_ptr<TreeNode> root,
        const std::shared_ptr<TreeNode>& pivot) {
        if (pivot && pivot->left) {
            auto raised = pivot->left;
            pivot->left = raised->right;
            if (pivot->left) pivot->left->parent = pivot;
            auto parent = pivot->parent.lock();
            raised->parent = parent;
            if (!parent) {
                root = raised;
                root->red = false;
            } else if (parent->right == pivot) parent->right = raised;
            else parent->left = raised;
            raised->right = pivot;
            pivot->parent = raised;
        }
        return root;
    }

    /// Restore red-black invariants after a leaf or replacement node is inserted.
    /// @param root Current red-black root.
    /// @param node Newly linked node.
    /// @return Rebalanced root.
    static std::shared_ptr<TreeNode> balanceInsertion(std::shared_ptr<TreeNode> root,
        const std::shared_ptr<TreeNode>& node) {
        auto current = node;
        current->red = true;
        for (;;) {
            auto parent = current->parent.lock();
            if (!parent) {
                current->red = false;
                return current;
            }
            auto grandparent = parent->parent.lock();
            if (!parent->red || !grandparent) return root;
            if (parent == grandparent->left) {
                auto uncle = grandparent->right;
                if (uncle && uncle->red) {
                    uncle->red = false;
                    parent->red = false;
                    grandparent->red = true;
                    // Recheck the next ancestor after recoloring the current subtree.
                    current = grandparent;
                } else {
                    // Convert an inner child to the outer case, then rotate the black-height violation up.
                    if (current == parent->right) {
                        root = rotateLeft(root, current = parent);
                        parent = current->parent.lock();
                        grandparent = parent ? parent->parent.lock() : nullptr;
                    }
                    if (parent) {
                        parent->red = false;
                        if (grandparent) {
                            grandparent->red = true;
                            root = rotateRight(root, grandparent);
                        }
                    }
                }
            } else {
                auto uncle = grandparent->left;
                if (uncle && uncle->red) {
                    uncle->red = false;
                    parent->red = false;
                    grandparent->red = true;
                    current = grandparent;
                } else {
                    // Mirror the left-parent case while preserving the source's rotation sequence.
                    if (current == parent->left) {
                        root = rotateRight(root, current = parent);
                        parent = current->parent.lock();
                        grandparent = parent ? parent->parent.lock() : nullptr;
                    }
                    if (parent) {
                        parent->red = false;
                        if (grandparent) {
                            grandparent->red = true;
                            root = rotateLeft(root, grandparent);
                        }
                    }
                }
            }
        }
    }

    /// Restore red-black invariants after removing a black node.
    /// @param root Current red-black root.
    /// @param node Replacement or detached leaf still carrying its parent link.
    /// @return Rebalanced root.
    static std::shared_ptr<TreeNode> balanceDeletion(std::shared_ptr<TreeNode> root,
        std::shared_ptr<TreeNode> node) {
        for (;;) {
            if (!node || node == root) return root;
            auto parent = node->parent.lock();
            if (!parent) {
                node->red = false;
                return node;
            }
            if (node->red) {
                node->red = false;
                return root;
            }
            if (node == parent->left) {
                auto sibling = parent->right;
                if (sibling && sibling->red) {
                    // Rotate a red sibling away so the remaining cases have a black sibling.
                    sibling->red = false;
                    parent->red = true;
                    root = rotateLeft(root, parent);
                    parent = node->parent.lock();
                    sibling = parent ? parent->right : nullptr;
                }
                if (!sibling) node = parent;
                else {
                    auto nearChild = sibling->left;
                    auto farChild = sibling->right;
                    if ((!farChild || !farChild->red) && (!nearChild || !nearChild->red)) {
                        // Recolor and propagate the missing black height to the parent.
                        sibling->red = true;
                        node = parent;
                    } else {
                        if (!farChild || !farChild->red) {
                            // Turn a near-red child into the far-red form handled by the final rotation.
                            if (nearChild) nearChild->red = false;
                            sibling->red = true;
                            root = rotateRight(root, sibling);
                            parent = node->parent.lock();
                            sibling = parent ? parent->right : nullptr;
                        }
                        if (sibling) {
                            sibling->red = parent && parent->red;
                            if (sibling->right) sibling->right->red = false;
                        }
                        if (parent) {
                            parent->red = false;
                            root = rotateLeft(root, parent);
                        }
                        node = root;
                    }
                }
            } else {
                auto sibling = parent->left;
                if (sibling && sibling->red) {
                    // Symmetric red-sibling rotation for a deficit on the right.
                    sibling->red = false;
                    parent->red = true;
                    root = rotateRight(root, parent);
                    parent = node->parent.lock();
                    sibling = parent ? parent->left : nullptr;
                }
                if (!sibling) node = parent;
                else {
                    auto nearChild = sibling->right;
                    auto farChild = sibling->left;
                    if ((!farChild || !farChild->red) && (!nearChild || !nearChild->red)) {
                        // Symmetric all-black sibling case bubbles the deficit upward.
                        sibling->red = true;
                        node = parent;
                    } else {
                        if (!farChild || !farChild->red) {
                            // Normalize the near-red configuration before rotating the parent.
                            if (nearChild) nearChild->red = false;
                            sibling->red = true;
                            root = rotateLeft(root, sibling);
                            parent = node->parent.lock();
                            sibling = parent ? parent->left : nullptr;
                        }
                        if (sibling) {
                            sibling->red = parent && parent->red;
                            if (sibling->left) sibling->left->red = false;
                        }
                        if (parent) {
                            parent->red = false;
                            root = rotateRight(root, parent);
                        }
                        node = root;
                    }
                }
            }
        }
    }

    /// Insert an ordinary bin's nodes into a red-black tree without changing chain order.
    /// @param first Tree-node head whose successor chain is already source ordered.
    /// @return Balanced root; the caller installs the bin before moving this root to the front.
    std::shared_ptr<TreeNode> treeify(const std::shared_ptr<TreeNode>& first) {
        std::shared_ptr<TreeNode> root;
        for (auto node = first; node;) {
            auto next = asTree(node->next);
            node->left.reset();
            node->right.reset();
            node->parent.reset();
            node->red = false;
            if (!root) root = node;
            else {
                auto parent = root;
                for (;;) {
                    const auto direction = node->hash == parent->hash
                        ? treeDirection(node->key, parent->key)
                        : (node->hash < parent->hash ? -1 : 1);
                    auto& child = direction <= 0 ? parent->left : parent->right;
                    if (!child) {
                        child = node;
                        node->parent = parent;
                        root = balanceInsertion(root, node);
                        break;
                    }
                    parent = child;
                }
            }
            node = std::move(next);
        }
        return root;
    }

    /// Replace tree nodes with ordinary nodes while preserving their linked traversal sequence.
    /// @param first Head of a tree-node chain.
    /// @return New ordinary-node chain with the same keys, hashes, and order.
    static std::shared_ptr<Node> untreeify(const std::shared_ptr<TreeNode>& first) {
        std::shared_ptr<Node> head;
        std::shared_ptr<Node> tail;
        for (auto node = first; node; node = asTree(node->next)) {
            auto replacement = std::make_shared<Node>(node->hash, node->key, nullptr);
            if (tail) tail->next = replacement;
            else head = replacement;
            tail = std::move(replacement);
        }
        return head;
    }

    /// Insert a new comparable key into an existing tree and splice it after its tree parent.
    /// @param first Any node in the tree bin; parent links recover its root.
    /// @param spread Cached hash for the new key.
    /// @param key New key, not equal to any key already in the set.
    /// @return True after insertion; false if an equal key was already present.
    /// @throws runtime_error for an ambiguous equal-hash comparison before changing links.
    bool putTreeVal(const std::shared_ptr<TreeNode>& first, std::uint32_t spread, const T& key) {
        auto root = rootOf(first);
        if (findTreeNode(root, spread, key)) return false;
        auto parent = root;
        for (;;) {
            const auto direction = spread == parent->hash
                ? treeDirection(key, parent->key)
                : (spread < parent->hash ? -1 : 1);
            auto& child = direction <= 0 ? parent->left : parent->right;
            if (!child) {
                auto successor = parent->next;
                auto node = std::make_shared<TreeNode>(spread, key, successor);
                child = node;
                node->parent = parent;
                node->prev = parent;
                parent->next = node;
                if (successor) asTree(successor)->prev = node;
                moveRootToFront(balanceInsertion(root, node));
                return true;
            }
            parent = child;
        }
    }

    /// Split a tree bin during power-of-two resize while retaining each side's chain order.
    /// @param first Old tree-bin head.
    /// @param index Old bucket index.
    /// @param bit Old table capacity, the one newly significant hash bit.
    void splitTreeBin(const std::shared_ptr<TreeNode>& first, std::size_t index, std::size_t bit) {
        std::shared_ptr<TreeNode> lowHead, lowTail, highHead, highTail;
        std::size_t lowCount = 0;
        std::size_t highCount = 0;
        // HashMap partitions only by the newly exposed capacity bit and keeps each subsequence stable.
        for (auto node = first; node;) {
            auto next = asTree(node->next);
            node->next.reset();
            if ((node->hash & bit) == 0) {
                node->prev = lowTail;
                if (lowTail) lowTail->next = node;
                else lowHead = node;
                lowTail = node;
                ++lowCount;
            } else {
                node->prev = highTail;
                if (highTail) highTail->next = node;
                else highHead = node;
                highTail = node;
                ++highCount;
            }
            node = std::move(next);
        }
        if (lowHead) {
            // Small split sides return to ordinary nodes; larger sides are retrained only when split.
            if (lowCount <= UNTREEIFY_THRESHOLD) table_[index] = untreeify(lowHead);
            else {
                table_[index] = lowHead;
                if (highHead) moveRootToFront(treeify(lowHead));
            }
        }
        if (highHead) {
            if (highCount <= UNTREEIFY_THRESHOLD) table_[index + bit] = untreeify(highHead);
            else {
                table_[index + bit] = highHead;
                if (lowHead) moveRootToFront(treeify(highHead));
            }
        }
    }

    /// Double capacity with Java's stable list/tree low-high splitting rules.
    /// @sideeffect Replaces table storage while preserving source bucket traversal semantics.
    void resize() {
        auto old = std::move(table_);
        const auto oldCapacity = old.size();
        if (oldCapacity >= (std::size_t{1} << 30)) {
            table_ = std::move(old);
            threshold_ = static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max());
            return;
        }
        const auto capacity = oldCapacity == 0 ? 16 : oldCapacity * 2;
        table_.resize(capacity);
        threshold_ = capacity - capacity / 4;
        for (std::size_t index = 0; index < oldCapacity; ++index) {
            auto entry = std::move(old[index]);
            if (!entry) continue;
            // A singleton tree node remains a TreeNode in the JDK; only multi-node bins split.
            if (!entry->next) {
                table_[entry->hash & (capacity - 1)] = std::move(entry);
                continue;
            }
            if (auto treeHead = std::dynamic_pointer_cast<TreeNode>(entry)) {
                splitTreeBin(treeHead, index, oldCapacity);
                continue;
            }
            std::shared_ptr<Node> lowHead, lowTail, highHead, highTail;
            // Ordinary list bins use stable low/high partitioning without sorting.
            while (entry) {
                auto next = std::move(entry->next);
                auto& head = (entry->hash & oldCapacity) == 0 ? lowHead : highHead;
                auto& tail = (entry->hash & oldCapacity) == 0 ? lowTail : highTail;
                if (tail) tail->next = entry;
                else head = entry;
                tail = std::move(entry);
                entry = std::move(next);
            }
            if (lowTail) table_[index] = std::move(lowHead);
            if (highTail) table_[index + oldCapacity] = std::move(highHead);
        }
    }

    /// Convert a linked bin into tree nodes, or resize when the current table is too small.
    /// @param index Bucket containing the colliding list.
    void treeifyBin(std::size_t index) {
        if (table_.size() < MIN_TREEIFY_CAPACITY) {
            // JDK HashMap grows undersized tables instead of paying for a tree bin.
            resize();
            return;
        }
        auto old = table_[index];
        if (!old) return;
        std::shared_ptr<TreeNode> head, tail;
        for (auto node = old; node; node = node->next) {
            auto replacement = std::make_shared<TreeNode>(node->hash, node->key, nullptr);
            replacement->prev = tail;
            if (tail) tail->next = replacement;
            else head = replacement;
            tail = replacement;
        }
        // Build the replacement topology off-table so unsupported comparison cannot expose a partial tree.
        auto root = treeify(head);
        table_[index] = head;
        moveRootToFront(root);
    }

    /// Remove one key and choose tree or list mutation according to Java's movable flag.
    /// @param key Lookup key.
    /// @param spread Cached spread hash (the iterator supplies the node's insertion-time hash).
    /// @param movable True for ordinary removal; false for Iterator.remove root-position semantics.
    /// @return True only for a structural removal.
    bool removeNode(const T& key, std::uint32_t spread, bool movable = true) {
        if (table_.empty()) return false;
        const auto index = (table_.size() - 1) & spread;
        auto first = table_[index];
        if (!first) return false;
        if (auto treeHead = std::dynamic_pointer_cast<TreeNode>(first)) {
            auto node = findTreeNode(rootOf(treeHead), spread, key);
            if (!node) return false;
            removeTreeNode(node, movable);
        } else {
            // Retain the predecessor-link location so unlinking needs no second traversal.
            auto* link = &table_[index];
            bool removed = false;
            while (*link) {
                const auto node = *link;
                if (node->hash == spread && equal_(key, node->key)) {
                    *link = node->next;
                    removed = true;
                    break;
                }
                link = &node->next;
            }
            if (!removed) return false;
        }
        --size_;
        ++modCount_;
        return true;
    }

    /// Delete a tree node, balancing links while honoring Iterator.remove's no-move contract.
    /// @param node Present target node.
    /// @param movable True permits root-to-front movement and shape-based untreeification.
    void removeTreeNode(const std::shared_ptr<TreeNode>& node, bool movable) {
        const auto index = (table_.size() - 1) & node->hash;
        auto first = asTree(table_[index]);
        auto root = first;
        auto successor = asTree(node->next);
        auto predecessor = node->prev.lock();
        // Unlink traversal order first; tree rotations must never replace key payloads or reorder the chain.
        if (!predecessor) {
            table_[index] = successor;
            first = successor;
        } else predecessor->next = successor;
        if (successor) successor->prev = predecessor;
        if (!first) return;
        root = rootOf(root);
        // Java's shape heuristic shrinks only ordinary removals; iterator removal keeps its tree topology.
        if (!root || (movable && (!root->right || !root->left || !root->left->left))) {
            table_[index] = untreeify(first);
            return;
        }

        auto target = node;
        auto left = target->left;
        auto right = target->right;
        std::shared_ptr<TreeNode> replacement;
        if (left && right) {
            // Swap tree linkages with the successor rather than key payloads pinned in the next chain.
            auto successorNode = right;
            while (successorNode->left) successorNode = successorNode->left;
            std::swap(successorNode->red, target->red);
            auto successorRight = successorNode->right;
            auto targetParent = target->parent.lock();
            if (successorNode == right) {
                target->parent = successorNode;
                successorNode->right = target;
            } else {
                auto successorParent = successorNode->parent.lock();
                target->parent = successorParent;
                if (successorParent->left == successorNode) successorParent->left = target;
                else successorParent->right = target;
                successorNode->right = right;
                right->parent = successorNode;
            }
            target->left.reset();
            target->right = successorRight;
            if (successorRight) successorRight->parent = target;
            successorNode->left = left;
            left->parent = successorNode;
            successorNode->parent = targetParent;
            if (!targetParent) root = successorNode;
            else if (target == targetParent->left) targetParent->left = successorNode;
            else targetParent->right = successorNode;
            replacement = successorRight ? successorRight : target;
        } else if (left) replacement = left;
        else if (right) replacement = right;
        else replacement = target;

        if (replacement != target) {
            auto targetParent = target->parent.lock();
            replacement->parent = targetParent;
            if (!targetParent) {
                root = replacement;
                root->red = false;
            } else if (target == targetParent->left) targetParent->left = replacement;
            else targetParent->right = replacement;
            target->left.reset();
            target->right.reset();
            target->parent.reset();
        }
        auto balancedRoot = target->red ? root : balanceDeletion(root, replacement);
        if (replacement == target) {
            auto targetParent = target->parent.lock();
            target->parent.reset();
            if (targetParent) {
                if (target == targetParent->left) targetParent->left.reset();
                else if (target == targetParent->right) targetParent->right.reset();
            }
        }
        if (movable) moveRootToFront(balancedRoot);
    }

public:
    /// Mutable Java iterator; only its own removal updates the expected modification sequence.
    class Iterator {
        /// Non-owning set; set lifetime must encompass iteration, as for Java's retained owner.
        JavaHashSet* owner_;
        /// Next cached node; hasNext deliberately does not perform the fail-fast check.
        std::shared_ptr<Node> next_;
        /// Last returned node; cleared by iterator.remove().
        std::shared_ptr<Node> current_;
        /// Index of the next bucket to scan.
        std::size_t index_ = 0;
        /// Modification sequence accepted by this iterator.
        std::uint32_t expectedModCount_;
    public:
        /// Snapshot the initial traversal cursor. @param owner Set retained by the caller.
        /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.HashSet.iterator)
        explicit Iterator(JavaHashSet& owner) : owner_(&owner), expectedModCount_(owner.modCount_) {
            if (owner.size_ > 0) while (index_ < owner.table_.size() && !(next_ = owner.table_[index_++])) {}
        }
        /// @return Whether a node remains; concurrent modification is checked by next(), not here.
        /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.Iterator.hasNext)
        bool hasNext() const { return static_cast<bool>(next_); }
        /// Advance in bucket order. @return Original key identity. @throws logic_error On concurrent modification.
        /// @throws out_of_range When exhausted, corresponding to NoSuchElementException.
        /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.Iterator.next)
        T next() {
            if (owner_->modCount_ != expectedModCount_) throw std::logic_error("ConcurrentModificationException");
            auto entry = next_;
            if (!entry) throw std::out_of_range("NoSuchElementException");
            next_ = entry->next;
            if (!next_) while (index_ < owner_->table_.size() && !(next_ = owner_->table_[index_++])) {}
            current_ = std::move(entry);
            return current_->key;
        }
        /// Remove exactly the last returned entry while preserving its precomputed next cursor.
        /// @throws logic_error Before next(), after repeated removal, or after external structural mutation.
        /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (HashMap iterator removeNode movable=false)
        void remove() {
            if (!current_) throw std::logic_error("IllegalStateException");
            if (owner_->modCount_ != expectedModCount_) throw std::logic_error("ConcurrentModificationException");
            const auto entry = std::move(current_);
            owner_->removeNode(entry->key, entry->hash, false);
            expectedModCount_ = owner_->modCount_;
        }
    };

    /// Construct the Java default lazy table with the default 0.75 load factor.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (new HashSet)
    JavaHashSet() = default;
    /// @return Number of distinct keys, including a possible null key.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.HashSet.size)
    std::int32_t size() const { return size_; }
    /// @return Whether no keys remain.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.HashSet.isEmpty)
    bool isEmpty() const { return size_ == 0; }
    /// Find a value using Java equality through either its list chain or red-black tree.
    /// @param key Nullable key. @return Whether it is present.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.HashSet.contains)
    bool contains(const T& key) const {
        if (table_.empty()) return false;
        const auto spread = hash(key);
        const auto first = table_[(table_.size() - 1) & spread];
        if (auto treeHead = std::dynamic_pointer_cast<TreeNode>(first))
            return static_cast<bool>(findTreeNode(rootOf(treeHead), spread, key));
        for (auto node = first; node; node = node->next)
            if (node->hash == spread && equal_(key, node->key)) return true;
        return false;
    }
    /// Insert without replacing an equal key's identity and follow Java's exact treeification count.
    /// @param key Nullable key handle.
    /// @return True only for a new key.
    /// @throws runtime_error when an equal-hash tree-bin tie has no supported Comparable order.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.HashSet.add)
    bool add(const T& key) {
        const auto spread = hash(key);
        if (table_.empty()) resize();
        const auto index = (table_.size() - 1) & spread;
        auto first = table_[index];
        if (!first) table_[index] = std::make_shared<Node>(spread, key, nullptr);
        else if (auto treeHead = std::dynamic_pointer_cast<TreeNode>(first)) {
            if (!putTreeVal(treeHead, spread, key)) return false;
        } else {
            std::size_t binCount = 0;
            auto node = first;
            for (;;) {
                if (node->hash == spread && equal_(key, node->key)) return false;
                ++binCount;
                if (!node->next) {
                    auto added = std::make_shared<Node>(spread, key, nullptr);
                    node->next = added;
                    // Eight existing nodes means this is the ninth; smaller tables resize instead.
                    const bool requestTreeify = binCount >= TREEIFY_THRESHOLD;
                    if (requestTreeify && table_.size() >= MIN_TREEIFY_CAPACITY) {
                        try {
                            treeifyBin(index);
                        } catch (...) {
                            // Restore the original chain when a non-comparable tie blocks treeification.
                            node->next.reset();
                            throw;
                        }
                    } else if (requestTreeify) treeifyBin(index);
                    break;
                }
                node = node->next;
            }
        }
        ++modCount_;
        ++size_;
        if (static_cast<std::size_t>(size_) > threshold_) resize();
        return true;
    }
    /// Add in the source collection's iteration order. @param values Other set; duplicate insertions are nonstructural.
    /// @return Whether this set changed.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.AbstractCollection.addAll)
    bool addAll(const JavaHashSet& values) {
        bool changed = false;
        auto iterator = values.iterator();
        while (iterator.hasNext()) changed = add(iterator.next()) || changed;
        return changed;
    }
    /// Remove a key using its current hash. @param key Nullable key. @return Whether removal occurred.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.HashSet.remove)
    bool remove(const T& key) { return removeNode(key, hash(key)); }
    /// Clear entries while retaining capacity and invalidating existing iterators even when empty.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.HashSet.clear)
    void clear() { ++modCount_; if (size_ > 0) { size_ = 0; for (auto& node : table_) node.reset(); } }
    /// Create source-compatible mutable iteration. @return Cursor borrowing this set for its lifetime.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java (java.util.HashSet.iterator)
    Iterator iterator() const { return Iterator(const_cast<JavaHashSet&>(*this)); }
};
}
