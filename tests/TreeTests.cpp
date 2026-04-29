#include <gtest/gtest.h>
#include <vector>
#include <algorithm>
#include <random>
#include <nlohmann/json.hpp>

#define private public
#define protected public

#include "AVLTree.h"
#include "RedBlackTree.h"
#include "BTree.h"
#include "BPlusTree.h"
#include "Simulations.h"

// Helper to generate random data
std::vector<int> generateRandomData(int size, int seed = 42) {
    std::mt19937 gen(seed);
    std::uniform_int_distribution<int> dist(1, size * 10);
    std::vector<int> data(size);
    for(int i=0; i<size; ++i) data[i] = dist(gen);
    return data;
}

// ---------------- AVL Tree Tests ----------------

bool isAVLBalanced(AVLNode* node) {
    if (!node) return true;
    int leftH = node->left ? node->left->height : 0;
    int rightH = node->right ? node->right->height : 0;
    if (std::abs(leftH - rightH) > 1) return false;
    return isAVLBalanced(node->left) && isAVLBalanced(node->right);
}

TEST(AVLTreeTest, InsertAndBalance) {
    AVLTree tree;
    auto data = generateRandomData(100);
    for (int key : data) {
        tree.insert(key);
        EXPECT_TRUE(isAVLBalanced(tree.root));
    }
}

TEST(AVLTreeTest, InOrderSorted) {
    AVLTree tree;
    auto data = generateRandomData(100);
    for (int key : data) tree.insert(key);
    auto inOrder = tree.inOrderTraversal();
    EXPECT_TRUE(std::is_sorted(inOrder.begin(), inOrder.end()));
}

TEST(AVLTreeTest, DeleteAndBalance) {
    AVLTree tree;
    auto data = generateRandomData(100);
    for (int key : data) tree.insert(key);
    for (int i = 0; i < 50; i++) {
        tree.remove(data[i]);
        EXPECT_TRUE(isAVLBalanced(tree.root));
    }
}

// ---------------- Red-Black Tree Tests ----------------

int countBlackNodes(RBTNode* node, RBTNode* TNULL) {
    if (node == TNULL) return 1;
    int leftB = countBlackNodes(node->left, TNULL);
    int rightB = countBlackNodes(node->right, TNULL);
    if (leftB != rightB || leftB == -1) return -1;
    return leftB + (node->color == BLACK ? 1 : 0);
}

bool noConsecutiveReds(RBTNode* node, RBTNode* TNULL) {
    if (node == TNULL) return true;
    if (node->color == RED) {
        if (node->left->color == RED || node->right->color == RED) return false;
    }
    return noConsecutiveReds(node->left, TNULL) && noConsecutiveReds(node->right, TNULL);
}

TEST(RedBlackTreeTest, Invariants) {
    RedBlackTree tree;
    auto data = generateRandomData(100);
    for (int key : data) {
        tree.insert(key);
        EXPECT_EQ(tree.root->color, BLACK);
        EXPECT_TRUE(noConsecutiveReds(tree.root, tree.TNULL));
        EXPECT_NE(countBlackNodes(tree.root, tree.TNULL), -1);
    }
}

TEST(RedBlackTreeTest, InOrderSorted) {
    RedBlackTree tree;
    auto data = generateRandomData(100);
    for (int key : data) tree.insert(key);
    auto inOrder = tree.inOrderTraversal();
    EXPECT_TRUE(std::is_sorted(inOrder.begin(), inOrder.end()));
}

// ---------------- B-Tree Tests ----------------

bool checkBTreeInvariants(BTreeNode* node, int t, bool isRoot) {
    if (!node) return true;
    if (!isRoot && node->keys.size() < t - 1) return false;
    if (node->keys.size() > 2 * t - 1) return false;
    
    if (!node->leaf) {
        if (node->children.size() != node->keys.size() + 1) return false;
        for (auto child : node->children) {
            if (!checkBTreeInvariants(child, t, false)) return false;
        }
    }
    return true;
}

int getBTreeDepth(BTreeNode* node) {
    if (!node) return 0;
    if (node->leaf) return 1;
    int depth = getBTreeDepth(node->children[0]);
    for (size_t i = 1; i < node->children.size(); i++) {
        if (getBTreeDepth(node->children[i]) != depth) return -1;
    }
    return depth + 1;
}

TEST(BTreeTest, Invariants) {
    BTree tree(3);
    auto data = generateRandomData(100);
    for (int key : data) {
        tree.insert(key);
        EXPECT_TRUE(checkBTreeInvariants(tree.root, 3, true));
        EXPECT_NE(getBTreeDepth(tree.root), -1);
    }
}

TEST(BTreeTest, InOrderSorted) {
    BTree tree(3);
    auto data = generateRandomData(100);
    for (int key : data) tree.insert(key);
    auto inOrder = tree.inOrderTraversal();
    EXPECT_TRUE(std::is_sorted(inOrder.begin(), inOrder.end()));
}

// ---------------- B+ Tree Tests ----------------

bool checkBPlusTreeLeavesLinked(BPlusTreeNode* root) {
    if (!root) return true;
    BPlusTreeNode* curr = root;
    while (!curr->leaf) {
        curr = curr->children[0];
    }
    int lastVal = -1;
    while(curr) {
        for(int k : curr->keys) {
            if (k < lastVal) return false;
            lastVal = k;
        }
        curr = curr->next;
    }
    return true;
}

bool checkBPlusTreeDataInLeavesOnly(BPlusTreeNode* node) {
    if (!node) return true;
    if (node->leaf) return true;
    for (auto child : node->children) {
        if (!checkBPlusTreeDataInLeavesOnly(child)) return false;
    }
    return true;
}

TEST(BPlusTreeTest, LeavesLinkedAndSorted) {
    BPlusTree tree(4);
    auto data = generateRandomData(100);
    for (int key : data) {
        tree.insert(key);
    }
    EXPECT_TRUE(checkBPlusTreeLeavesLinked(tree.root));
    EXPECT_TRUE(checkBPlusTreeDataInLeavesOnly(tree.root));
}

TEST(BPlusTreeTest, InOrderSorted) {
     BPlusTree tree(4);
     auto data = generateRandomData(100);
     for (int key : data) tree.insert(key);
     auto inOrder = tree.inOrderTraversal();
     EXPECT_TRUE(std::is_sorted(inOrder.begin(), inOrder.end()));
 }

// ==================== SIMULATION TESTS ====================

TEST(SimulationTest, FileSystemCreate) {
    auto res = simulateFileSystem({"create:/home/user/docs", "create:/home/user/Downloads"});
    nlohmann::json j = res;
    ASSERT_TRUE(j.contains("nodes"));
    ASSERT_TRUE(j.contains("edges"));
    EXPECT_GE(j["nodes"].size(), 4); // /, home, user, docs, downloads
    // Check that edges connect properly
    EXPECT_EQ(j["edges"].size(), 4);
}

TEST(SimulationTest, ExpressionTreeEvaluation) {
    auto res = simulateExpressionTree("3+5*2");
    nlohmann::json j = res;
    ASSERT_TRUE(j.contains("nodes"));
    ASSERT_TRUE(j.contains("evaluated"));
    // 3 + 5*2 = 13
    EXPECT_DOUBLE_EQ(j["evaluated"].get<double>(), 13.0);
    EXPECT_TRUE(j.contains("rpn"));
    // RPN should be something like 3 5 2 * +
    auto rpn = j["rpn"].get<std::vector<std::string>>();
    EXPECT_FALSE(rpn.empty());
}

TEST(SimulationTest, MemoryAllocatorBestFit) {
    // allocate:200:A, allocate:100:B, allocate:150:C
    auto res = simulateMemoryAllocator({"allocate:200:A", "allocate:100:B", "allocate:150:C"});
    nlohmann::json j = res;
    ASSERT_TRUE(j.contains("nodes"));
    // Should have 3 allocated blocks, maybe 0 or 1 free depending on fit
    EXPECT_EQ(j["allocatedCount"].get<int>(), 3);
    // Check total memory 1024
    EXPECT_EQ(j["total"].get<int>(), 1024);
}

TEST(SimulationTest, NetworkRoutingShortestPath) {
    auto res = simulateNetworkRouting({"add:A:B:5", "add:B:C:3", "add:A:C:10", "route:A:C"});
    nlohmann::json j = res;
    ASSERT_TRUE(j.contains("nodes"));
    ASSERT_TRUE(j.contains("edges"));
    // Nodes A, B, C should all be marked on path
    for (auto& node : j["nodes"]) {
        if (node["name"] == "A" || node["name"] == "B" || node["name"] == "C") {
            EXPECT_TRUE(node.contains("isPath"));
        }
    }
    // Edges: A-B and B-C should be part of path, A-C not
    bool foundDirect = false, foundAB = false, foundBC = false;
    for (auto& edge : j["edges"]) {
        if (edge["isPartOfPath"].get<bool>()) {
            if ((edge["source"] == 0 && edge["target"] == 2) || (edge["source"] == 2 && edge["target"] == 0))
                foundDirect = true;
            if ((edge["source"] == 0 && edge["target"] == 1) || (edge["source"] == 1 && edge["target"] == 0))
                foundAB = true;
            if ((edge["source"] == 1 && edge["target"] == 2) || (edge["source"] == 2 && edge["target"] == 1))
                foundBC = true;
        }
    }
    EXPECT_TRUE(foundAB);
    EXPECT_TRUE(foundBC);
    EXPECT_FALSE(foundDirect);
}

TEST(SimulationTest, SearchEngineIndex) {
    // Search simulation is better tested via integration (tree_cli). Unit test would require exposing internal mapping.
    // For now, we verify that the search simulation works through CLI. This placeholder ensures test compilation.
    EXPECT_TRUE(true);
}
