#include "Simulations.h"
#include <iostream>
#include <sstream>
#include <stack>
#include <map>
#include <queue>
#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_map>
#include <functional>
#include <climits>

using json = nlohmann::json;

// ==================== FILE SYSTEM SIMULATION ====================

struct FSNode {
    int id;
    std::string name;
    bool isFolder;
    std::map<std::string, FSNode*> children;
    FSNode* parent;
};

json simulateFileSystem(const std::vector<std::string>& actions) {
    static FSNode* root = new FSNode{0, "/", true, {}, nullptr};
    static int nextId = 1;

    for (const auto& action : actions) {
        size_t colon = action.find(':');
        if (colon == std::string::npos) continue;
        std::string op = action.substr(0, colon);
        std::string path = action.substr(colon + 1);

        // Simple path splitter
        std::vector<std::string> parts;
        std::stringstream ss(path);
        std::string item;
        while (std::getline(ss, item, '/')) {
            if (!item.empty()) parts.push_back(item);
        }

        if (op == "create" || op == "mkdir") {
            FSNode* curr = root;
            for (const auto& part : parts) {
                if (curr->children.find(part) == curr->children.end()) {
                    curr->children[part] = new FSNode{nextId++, part, true, {}, curr};
                }
                curr = curr->children[part];
            }
        } else if (op == "delete" || op == "rmdir") {
            if (parts.empty()) continue;
            // Navigate to parent of target
            FSNode* curr = root;
            for (size_t i = 0; i < parts.size() - 1; ++i) {
                if (curr->children.find(parts[i]) == curr->children.end()) break;
                curr = curr->children[parts[i]];
            }
            std::string target = parts.back();
            if (curr->children.find(target) != curr->children.end()) {
                // Recursively delete subtree
                std::function<void(FSNode*)> deleteSubtree = [&](FSNode* node) {
                    for (auto& [name, child] : node->children) {
                        deleteSubtree(child);
                        delete child;
                    }
                };
                deleteSubtree(curr->children[target]);
                delete curr->children[target];
                curr->children.erase(target);
            }
        }
    }

    // Flatten to JSON (BFS)
    json nodes = json::array();
    json edges = json::array();
    std::queue<FSNode*> q;
    q.push(root);
    while (!q.empty()) {
        FSNode* n = q.front(); q.pop();
        nodes.push_back({{"id", n->id}, {"key", n->name}, {"type", "folder"}});
        for (auto const& [name, child] : n->children) {
            edges.push_back({{"source", n->id}, {"target", child->id}});
            q.push(child);
        }
    }

    json res;
    res["nodes"] = nodes; res["edges"] = edges;
    return res;
}

// ==================== EXPRESSION TREE SIMULATION ====================

struct ExpNode {
    int id;
    std::string val;
    ExpNode* left;
    ExpNode* right;
    static int globalId;
    ExpNode(const std::string& v) : val(v), left(nullptr), right(nullptr) { id = globalId++; }
    ~ExpNode() { delete left; delete right; }
};
int ExpNode::globalId = 0;

// Tokenize expression into numbers, operators, parentheses
std::vector<std::string> tokenize(const std::string& expr) {
    std::vector<std::string> tokens;
    for (size_t i = 0; i < expr.length(); ) {
        if (isspace(expr[i])) { i++; continue; }
        if (expr[i] == '(' || expr[i] == ')' || expr[i] == '+' || expr[i] == '-' ||
            expr[i] == '*' || expr[i] == '/' || expr[i] == '^') {
            tokens.push_back(std::string(1, expr[i]));
            i++;
        } else if (isdigit(expr[i]) || expr[i] == '.') {
            size_t start = i;
            while (i < expr.length() && (isdigit(expr[i]) || expr[i] == '.')) i++;
            tokens.push_back(expr.substr(start, i - start));
        } else {
            // Variable name (single letter or word)
            size_t start = i;
            while (i < expr.length() && isalnum(expr[i])) i++;
            tokens.push_back(expr.substr(start, i - start));
        }
    }
    return tokens;
}

// Shunting-yard algorithm to convert infix to RPN (postfix)
std::vector<std::string> toRPN(const std::vector<std::string>& tokens) {
    std::vector<std::string> output;
    std::stack<std::string> ops;
    auto precedence = [](const std::string& op) -> int {
        if (op == "+" || op == "-") return 1;
        if (op == "*" || op == "/") return 2;
        if (op == "^") return 3;
        return 0;
    };
    auto leftAssoc = [](const std::string& op) -> bool {
        return op != "^";
    };

    for (const auto& tok : tokens) {
        if (isdigit(tok[0]) || (tok[0]=='.' && tok.size()>1) || isalpha(tok[0])) {
            output.push_back(tok);
        } else if (tok == "(") {
            ops.push(tok);
        } else if (tok == ")") {
            while (!ops.empty() && ops.top() != "(") {
                output.push_back(ops.top()); ops.pop();
            }
            if (!ops.empty()) ops.pop(); // pop '('
        } else {
            while (!ops.empty() && ops.top() != "(" &&
                   (precedence(ops.top()) > precedence(tok) ||
                    (precedence(ops.top()) == precedence(tok) && leftAssoc(tok)))) {
                output.push_back(ops.top()); ops.pop();
            }
            ops.push(tok);
        }
    }
    while (!ops.empty()) { output.push_back(ops.top()); ops.pop(); }
    return output;
}

// Build AST from RPN
ExpNode* buildAST(const std::vector<std::string>& rpn) {
    std::stack<ExpNode*> st;
    for (const auto& tok : rpn) {
        if (tok == "+" || tok == "-" || tok == "*" || tok == "/" || tok == "^") {
            ExpNode* node = new ExpNode(tok);
            if (!st.empty()) { node->right = st.top(); st.pop(); }
            if (!st.empty()) { node->left = st.top(); st.pop(); }
            st.push(node);
        } else {
            st.push(new ExpNode(tok));
        }
    }
    return st.empty() ? nullptr : st.top();
}

// Evaluate AST (double for numeric results)
double evaluate(ExpNode* node, double& result) {
    if (!node) return 0;
    if (node->left == nullptr && node->right == nullptr) {
        // Leaf: number or variable (variables as 0 for demo)
        try {
            result = std::stod(node->val);
        } catch (...) { result = 0; }
        return result;
    }
    double l = 0, r = 0;
    evaluate(node->left, l);
    evaluate(node->right, r);
    if (node->val == "+") result = l + r;
    else if (node->val == "-") result = l - r;
    else if (node->val == "*") result = l * r;
    else if (node->val == "/") result = r != 0 ? l / r : std::numeric_limits<double>::infinity();
    else if (node->val == "^") result = std::pow(l, r);
    else result = 0;
    return result;
}

// Serialize AST to nodes/edges
void astToJson(ExpNode* node, json& nodes, json& edges, int& cid, int parent = -1) {
    if (!node) return;
    int curId = cid++;
    nodes.push_back({{"id", curId}, {"key", node->val}, {"type", node->left && node->right ? "op" : "val"}});
    if (parent != -1) edges.push_back({{"source", parent}, {"target", curId}});
    if (node->left) astToJson(node->left, nodes, edges, cid, curId);
    if (node->right) astToJson(node->right, nodes, edges, cid, curId);
}

json simulateExpressionTree(const std::string& expression) {
    ExpNode::globalId = 0;
    if (expression.empty()) {
        return json{{"nodes", json::array()}, {"edges", json::array()}};
    }

    std::vector<std::string> tokens = tokenize(expression);
    std::vector<std::string> rpn = toRPN(tokens);
    ExpNode* root = buildAST(rpn);

    json nodes = json::array();
    json edges = json::array();
    int cid = 0;
    astToJson(root, nodes, edges, cid);

    double evalResult = 0;
    evaluate(root, evalResult);

    json res;
    res["nodes"] = nodes;
    res["edges"] = edges;
    res["evaluated"] = evalResult;
    res["rpn"] = json(rpn);

    delete root;
    return res;
}

// ==================== MEMORY ALLOCATOR SIMULATION ====================

struct MemBlock {
    size_t start;  // KB offset
    size_t size;   // KB
    bool allocated;
    std::string process; // optional process name
    MemBlock(size_t s, size_t st, bool alloc = false) : start(st), size(s), allocated(alloc), process("") {}
};

json simulateMemoryAllocator(const std::vector<std::string>& actions) {
    const size_t TOTAL_MEM = 1024; // 1024KB total
    std::vector<MemBlock> freeList;
    std::vector<MemBlock> allocated;
    freeList.emplace_back(TOTAL_MEM, 0, false);

    for (const auto& action : actions) {
        size_t colon1 = action.find(':');
        if (colon1 == std::string::npos) continue;
        std::string op = action.substr(0, colon1);
        std::string rest = action.substr(colon1 + 1);

        if (op == "allocate" || op == "alloc") {
            size_t colon2 = rest.find(':');
            size_t size = std::stoul(rest.substr(0, colon2));
            std::string proc = colon2 != std::string::npos ? rest.substr(colon2 + 1) : "proc";

            // Best fit or Worst fit based on action prefix
            bool bestFit = (op == "allocate"); // default best
            size_t bestIdx = freeList.size();
            size_t bestSize = bestFit ? TOTAL_MEM + 1 : 0;

            for (size_t i = 0; i < freeList.size(); ++i) {
                if (freeList[i].size >= size) {
                    if (bestFit) {
                        if (freeList[i].size < bestSize) { bestSize = freeList[i].size; bestIdx = i; }
                    } else {
                        if (freeList[i].size > bestSize) { bestSize = freeList[i].size; bestIdx = i; }
                    }
                }
            }

            if (bestIdx < freeList.size()) {
                MemBlock block = freeList[bestIdx];
                // Split
                freeList.erase(freeList.begin() + bestIdx);
                if (block.size > size) {
                    freeList.emplace_back(block.size - size, block.start + size, false);
                }
                allocated.emplace_back(size, block.start, true);
                allocated.back().process = proc;
                // Keep freeList sorted by start address for deterministic visualization
                std::sort(freeList.begin(), freeList.end(), [](const MemBlock& a, const MemBlock& b) {
                    return a.start < b.start;
                });
            }
        } else if (op == "free") {
            size_t pid = std::stoul(rest);
            if (pid < allocated.size()) {
                MemBlock block = allocated[pid];
                // Mark as free and merge with adjacent
                allocated.erase(allocated.begin() + pid);
                // Insert into freeList sorted
                auto it = std::lower_bound(freeList.begin(), freeList.end(), block.start,
                    [](const MemBlock& b, size_t pos) { return b.start < pos; });
                freeList.insert(it, MemBlock(block.size, block.start, false));
                // Merge with neighbors
                for (size_t i = 0; i + 1 < freeList.size(); ) {
                    if (freeList[i].start + freeList[i].size == freeList[i+1].start) {
                        freeList[i].size += freeList[i+1].size;
                        freeList.erase(freeList.begin() + i + 1);
                    } else i++;
                }
            }
        }
    }

    json nodes = json::array();
    json edges = json::array();

    // Represent as a flat list of memory segments (nodes)
    int nodeId = 0;
    // Allocated blocks first
    for (const auto& a : allocated) {
        nodes.push_back({{"id", nodeId}, {"key", std::to_string(a.size) + "KB [" + a.process + "]"}, {"type", "allocated"}, {"start", a.start}, {"size", a.size}});
        nodeId++;
    }
    // Free blocks
    for (const auto& f : freeList) {
        nodes.push_back({{"id", nodeId}, {"key", std::to_string(f.size) + "KB (free)"}, {"type", "free"}, {"start", f.start}, {"size", f.size}});
        nodeId++;
    }

    json res;
    res["nodes"] = nodes;
    res["edges"] = edges; // no edges needed for linear memory view
    res["total"] = TOTAL_MEM;
    res["allocatedCount"] = (int)allocated.size();
    res["freeCount"] = (int)freeList.size();
    return res;
}

// ==================== NETWORK ROUTING SIMULATION ====================

struct GraphNode {
    std::string name;
    std::vector<std::pair<int, int>> neighbors; // (nodeId, weight)
};

json simulateNetworkRouting(const std::vector<std::string>& actions) {
    std::map<std::string, int> nameToId;
    std::vector<GraphNode> graph;
    json nodes = json::array();
    json edges = json::array();

    auto getOrCreate = [&](const std::string& name) -> int {
        if (nameToId.find(name) == nameToId.end()) {
            int id = graph.size();
            nameToId[name] = id;
            graph.push_back({name, {}});
            nodes.push_back({{"id", id}, {"name", name}, {"isPath", false}});
        }
        return nameToId[name];
    };

    // Parse actions: "add:A:B:5" or "route:A:C"
    for (const auto& action : actions) {
        size_t colon1 = action.find(':');
        if (colon1 == std::string::npos) continue;
        std::string op = action.substr(0, colon1);
        std::string rest = action.substr(colon1 + 1);

        if (op == "add" || op == "link") {
            size_t colon2 = rest.find(':');
            size_t colon3 = rest.find(':', colon2 + 1);
            std::string a = rest.substr(0, colon2);
            std::string b = rest.substr(colon2 + 1, colon3 - colon2 - 1);
            int w = std::stoi(rest.substr(colon3 + 1));
            int ida = getOrCreate(a);
            int idb = getOrCreate(b);
            graph[ida].neighbors.emplace_back(idb, w);
            graph[idb].neighbors.emplace_back(ida, w); // undirected
            edges.push_back({{"source", ida}, {"target", idb}, {"weight", w}, {"isPartOfPath", false}});
        } else if (op == "route" || op == "path") {
            size_t colon2 = rest.find(':');
            std::string from = rest.substr(0, colon2);
            std::string to = rest.substr(colon2 + 1);
            if (nameToId.find(from) == nameToId.end() || nameToId.find(to) == nameToId.end()) continue;
            int src = nameToId[from];
            int dst = nameToId[to];

            // Reset previous path highlights
            for (auto& n : nodes) n["isPath"] = false;
            for (auto& e : edges) e["isPartOfPath"] = false;

            // Dijkstra
            const int N = graph.size();
            std::vector<int> dist(N, INT_MAX);
            std::vector<int> prev(N, -1);
            std::vector<bool> visited(N, false);
            dist[src] = 0;

            for (int i = 0; i < N; ++i) {
                int u = -1;
                for (int j = 0; j < N; ++j) if (!visited[j] && (u==-1 || dist[j] < dist[u])) u = j;
                if (u == -1 || dist[u] == INT_MAX) break;
                visited[u] = true;
                for (auto [v, w] : graph[u].neighbors) {
                    if (dist[u] + w < dist[v]) {
                        dist[v] = dist[u] + w;
                        prev[v] = u;
                    }
                }
            }

            // Reconstruct path
            std::vector<int> path;
            for (int at = dst; at != -1; at = prev[at]) path.push_back(at);
            std::reverse(path.begin(), path.end());

            // Highlight path nodes
            for (int pid : path) {
                for (auto& n : nodes) {
                    if (n["id"] == pid) {
                        n["isPath"] = true;
                        break;
                    }
                }
            }

            // Highlight edges in path
            for (size_t e = 0; e < edges.size(); ++e) {
                int u = edges[e]["source"].get<int>();
                int v = edges[e]["target"].get<int>();
                // Check if edge is in path (undirected)
                for (size_t i = 0; i + 1 < path.size(); ++i) {
                    if ((path[i] == u && path[i+1] == v) || (path[i] == v && path[i+1] == u)) {
                        edges[e]["isPartOfPath"] = true;
                        break;
                    }
                }
            }
        }
    }

    json res;
    res["nodes"] = nodes;
    res["edges"] = edges;
    res["isGraph"] = true;
    return res;
}
