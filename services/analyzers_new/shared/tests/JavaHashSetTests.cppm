// Module purpose: compare JavaHashSet's collision-bin transitions against
// OpenJDK HashMap traversal contracts, including tree ordering, iterator
// deletion without root movement, resize splitting, and unsupported tie safety.
module;
#include <gtest/gtest.h>

export module analyzers_new_java_hash_set_tests;
import std;
import analyzers_new.JavaHashSet;

namespace ghidra::util::datastruct::tests {

/// Generate distinct Java Strings with one Java hash by composing the Aa/BB collision blocks.
/// @return Sixteen canonical UTF-8 strings in binary-composition insertion order.
std::vector<std::string> collidingStrings() {
    std::vector<std::string> keys;
    for (int value = 0; value < 16; ++value) {
        std::string key;
        for (int bit = 5; bit >= 0; --bit)
            key += (value & (1 << bit)) == 0 ? "Aa" : "BB";
        keys.push_back(std::move(key));
    }
    return keys;
}

/// Extract insertion-family indices from a string set's actual Java-compatible traversal order.
/// @param set Set to iterate without mutation.
/// @param keys Distinct collision strings used to interpret returned values.
/// @return Indices corresponding to each key in the observed traversal order.
/// @throws logic_error if iteration exposes a key outside the generated collision family.
std::vector<int> collisionIndices(JavaHashSet<std::string>& set, const std::vector<std::string>& keys) {
    std::vector<int> result;
    auto iterator = set.iterator();
    while (iterator.hasNext()) {
        const auto key = iterator.next();
        const auto found = std::ranges::find(keys, key);
        if (found == keys.end()) throw std::logic_error("Unexpected key in JavaHashSet test traversal");
        result.push_back(static_cast<int>(found - keys.begin()));
    }
    return result;
}

/// Comparable test key with explicit Java hash and equality semantics for resize-split scenarios.
struct ComparableKey {
    /// Stable unique value used by equals and compareTo.
    int id;
    /// Raw Java hash chosen to control bucket and resize split bits.
    std::uint32_t rawHash;

    /// Return the configured raw Java hash value.
    /// @return Hash bits before HashMap spreading.
    int hashCode() const { return static_cast<int>(rawHash); }
    /// Compare Java value identity, not shared-pointer identity.
    /// @param other Candidate key handle.
    /// @return True when both handles carry the same id.
    bool equals(const std::shared_ptr<ComparableKey>& other) const { return other && id == other->id; }
    /// Supply the source Comparable ordering used for equal-hash tree nodes.
    /// @param other Same-class key handle.
    /// @return Negative, zero, or positive according to id order.
    int compareTo(const std::shared_ptr<ComparableKey>& other) const {
        return id < other->id ? -1 : (id > other->id ? 1 : 0);
    }
};

/// Key type deliberately lacking Comparable so an identityHashCode-dependent tree tie is rejected.
struct OpaqueKey {
    /// Stable value equality identifier.
    int id;

    /// Return the common raw hash that forces all keys into one bin.
    /// @return Constant Java hash bits.
    int hashCode() const { return 0x1357; }
    /// Compare value identity while preserving distinct colliding instances.
    /// @param other Candidate key handle.
    /// @return True when both handles carry the same id.
    bool equals(const std::shared_ptr<OpaqueKey>& other) const { return other && id == other->id; }
};

/// Verify Java String treeification order against the JAVA_HOME HashMap oracle.
TEST(JavaHashSetTest, TreeBinStringTraversalMatchesOpenJdk) {
    JavaHashSet<std::string> set;
    const auto keys = collidingStrings();
    for (int index = 0; index < 12; ++index) ASSERT_TRUE(set.add(keys[index]));

    EXPECT_EQ(collisionIndices(set, keys), (std::vector<int>{3, 0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11}));
    EXPECT_EQ(set.size(), 12);
    EXPECT_TRUE(set.contains(keys[8]));
    EXPECT_FALSE(set.add(keys[8]));
}

/// Verify Iterator.remove keeps the cached chain cursor and movable=false root position before later insertion.
TEST(JavaHashSetTest, IteratorRemovalDoesNotMoveTreeRoot) {
    JavaHashSet<std::string> set;
    const auto keys = collidingStrings();
    for (int index = 0; index < 12; ++index) ASSERT_TRUE(set.add(keys[index]));

    auto iterator = set.iterator();
    ASSERT_TRUE(iterator.hasNext());
    EXPECT_EQ(iterator.next(), keys[3]);
    iterator.remove();
    std::vector<int> remaining;
    while (iterator.hasNext()) {
        const auto key = iterator.next();
        remaining.push_back(static_cast<int>(std::ranges::find(keys, key) - keys.begin()));
    }
    EXPECT_EQ(remaining, (std::vector<int>{0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11}));

    ASSERT_TRUE(set.add(keys[12]));
    EXPECT_EQ(collisionIndices(set, keys), (std::vector<int>{4, 0, 1, 2, 5, 6, 7, 8, 9, 10, 11, 12}));
}

/// Verify ordinary tree removal reaches OpenJDK's shape-based untreeification without changing chain order.
TEST(JavaHashSetTest, RemovalAndUntreeificationPreserveTraversal) {
    JavaHashSet<std::string> set;
    const auto keys = collidingStrings();
    for (int index = 0; index < 12; ++index) ASSERT_TRUE(set.add(keys[index]));
    for (const int index : {3, 7, 0, 4, 5, 6, 8, 9, 10, 11}) ASSERT_TRUE(set.remove(keys[index]));

    EXPECT_EQ(collisionIndices(set, keys), (std::vector<int>{2, 1}));
    EXPECT_EQ(set.size(), 2);
    EXPECT_TRUE(set.contains(keys[1]));
    EXPECT_FALSE(set.contains(keys[3]));
}

/// Verify a tree split retains two comparable subtrees and their JDK bucket traversal after resize.
TEST(JavaHashSetTest, TreeBinSplitMatchesOpenJdkTraversal) {
    JavaHashSet<std::shared_ptr<ComparableKey>> set;
    for (int id = 0; id < 14; ++id) {
        const auto rawHash = static_cast<std::uint32_t>(id < 7 ? 5 : 69);
        ASSERT_TRUE(set.add(std::make_shared<ComparableKey>(ComparableKey{id, rawHash})));
    }
    int filler = 0;
    for (std::uint32_t rawHash = 0; filler < 35; ++rawHash) {
        if (rawHash == 5) continue;
        ASSERT_TRUE(set.add(std::make_shared<ComparableKey>(ComparableKey{100 + filler, rawHash})));
        ++filler;
    }

    std::vector<int> actual;
    auto iterator = set.iterator();
    while (iterator.hasNext()) actual.push_back(iterator.next()->id);
    std::vector<int> expected{100, 101, 102, 103, 104, 1, 3, 0, 2, 4, 5, 6};
    for (int id = 105; id <= 134; ++id) expected.push_back(id);
    for (int id : {8, 7, 9, 10, 11, 12, 13}) expected.push_back(id);
    EXPECT_EQ(actual, expected);
    EXPECT_EQ(set.size(), 49);
}

/// Verify resize untreeifies split sides at the JDK's six-node boundary while retaining each subsequence.
TEST(JavaHashSetTest, TreeBinSplitUntreeifiesSmallPartitions) {
    JavaHashSet<std::shared_ptr<ComparableKey>> set;
    for (int id = 0; id < 12; ++id) {
        const auto rawHash = static_cast<std::uint32_t>(id < 6 ? 5 : 69);
        ASSERT_TRUE(set.add(std::make_shared<ComparableKey>(ComparableKey{id, rawHash})));
    }
    int filler = 0;
    for (std::uint32_t rawHash = 0; filler < 37; ++rawHash) {
        if (rawHash == 5) continue;
        ASSERT_TRUE(set.add(std::make_shared<ComparableKey>(ComparableKey{100 + filler, rawHash})));
        ++filler;
    }

    std::vector<int> actual;
    auto iterator = set.iterator();
    while (iterator.hasNext()) actual.push_back(iterator.next()->id);
    std::vector<int> expected{100, 101, 102, 103, 104, 3, 0, 1, 2, 4, 5};
    for (int id = 105; id <= 136; ++id) expected.push_back(id);
    for (int id = 6; id <= 11; ++id) expected.push_back(id);
    EXPECT_EQ(actual, expected);
    EXPECT_EQ(set.size(), 49);
}

/// Verify unsupported equal-hash tie ordering fails before inserting or corrupting the colliding list.
TEST(JavaHashSetTest, RejectsUnsupportedTreeTieWithoutMutation) {
    JavaHashSet<std::shared_ptr<OpaqueKey>> set;
    std::vector<std::shared_ptr<OpaqueKey>> keys;
    for (int id = 0; id < 10; ++id) {
        keys.push_back(std::make_shared<OpaqueKey>(OpaqueKey{id}));
        ASSERT_TRUE(set.add(keys.back()));
    }

    const auto unsupported = std::make_shared<OpaqueKey>(OpaqueKey{10});
    EXPECT_THROW(set.add(unsupported), std::runtime_error);
    EXPECT_EQ(set.size(), 10);
    EXPECT_TRUE(set.contains(keys.front()));
    EXPECT_FALSE(set.contains(unsupported));
}

}
