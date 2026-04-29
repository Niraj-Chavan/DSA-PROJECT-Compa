#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <memory>
#include <chrono>
#include <unordered_map>
#include <nlohmann/json.hpp>

#include "AVLTree.h"
#include "RedBlackTree.h"
#include "BTree.h"
#include "BPlusTree.h"
#include "Simulations.h" 

using json = nlohmann::json;

void fail(const std::string& message) {
    json response;
    response["status"] = "error";
    response["message"] = message;
    std::cout << response.dump() << std::endl;
    exit(1);
}

int main(int argc, char* argv[]) {
    std::string type = "";
    std::string input_file = "";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--type" && i + 1 < argc) {
            type = argv[++i];
        } else if (arg == "--input" && i + 1 < argc) {
            input_file = argv[++i];
        }
    }

    if (type.empty() || input_file.empty()) {
        fail("Usage: tree_cli --type <type> --input <input.json>");
    }

    std::ifstream f(input_file);
    if (!f.is_open()) {
        fail("Could not open input file: " + input_file);
    }

    json input_json;
    try {
        f >> input_json;
    } catch (const json::parse_error& e) {
        fail(std::string("Invalid JSON parsing: ") + e.what());
    }

    std::unique_ptr<SearchTree> tree = nullptr;
    if (type == "avl") {
        tree = std::make_unique<AVLTree>();
    } else if (type == "rb") {
        tree = std::make_unique<RedBlackTree>();
    } else if (type == "btree") {
        tree = std::make_unique<BTree>();
    } else if (type == "bplus") {
        tree = std::make_unique<BPlusTree>();
    }

    auto wrapMock = [](json mockTree, const std::vector<std::string>& logs = {}) {
        json response;
        response["status"] = "success";
        response["tree"] = mockTree;
        if (!logs.empty()) response["logs"] = logs;
        else response["logs"] = json::array();
        // Provide minimal metrics for simulations
        json metrics;
        metrics["time_ms"] = 0.0;
        metrics["comparisons"] = 0;
        metrics["rotations"] = 0;
        metrics["memoryBytes"] = 0;
        metrics["nodes"] = mockTree.value("nodes", json::array()).size();
        metrics["height"] = 0;
        response["metrics"] = metrics;
        return response;
    };

    std::vector<std::string> actions_vec;
    if (input_json.contains("actions") && input_json["actions"].is_array()) {
        for (const auto& a : input_json["actions"]) {
            actions_vec.push_back(a.get<std::string>());
        }
    }

    if (type == "fs" || type == "filesystem") {
        std::vector<std::string> fsLogs;
        for (const auto& a : actions_vec) {
            size_t c = a.find(':');
            if (c != std::string::npos) {
                std::string op = a.substr(0, c);
                std::string path = a.substr(c+1);
                fsLogs.push_back(op + " " + path);
            }
        }
        std::cout << wrapMock(simulateFileSystem(actions_vec), fsLogs).dump() << std::endl;
        return 0;
    } else if (type == "expr" || type == "expression") {
        std::string expr = actions_vec.empty() ? "" : actions_vec[0];
        if (expr.find("eval:") == 0) expr = expr.substr(5);
        std::vector<std::string> exprLogs = { "Parse: " + expr };
        std::cout << wrapMock(simulateExpressionTree(expr), exprLogs).dump() << std::endl;
        return 0;
    } else if (type == "memory") {
        std::vector<std::string> memLogs;
        for (const auto& a : actions_vec) {
            size_t c = a.find(':');
            if (c != std::string::npos) {
                std::string op = a.substr(0, c);
                std::string rest = a.substr(c+1);
                memLogs.push_back(op + " " + rest);
            }
        }
        std::cout << wrapMock(simulateMemoryAllocator(actions_vec), memLogs).dump() << std::endl;
        return 0;
    } else if (type == "network") {
        std::vector<std::string> netLogs;
        for (const auto& a : actions_vec) {
            size_t c = a.find(':');
            if (c != std::string::npos) {
                std::string op = a.substr(0, c);
                std::string rest = a.substr(c+1);
                netLogs.push_back(op + " " + rest);
            }
        }
        std::cout << wrapMock(simulateNetworkRouting(actions_vec), netLogs).dump() << std::endl;
        return 0;
    } else if (type == "search") {
        // Search Engine Simulation: hash strings to integer IDs, store in underlying AVL or RB tree
        std::string baseTree = "avl";
        if (input_json.contains("baseTree")) {
            baseTree = input_json["baseTree"].get<std::string>();
        }

        std::unique_ptr<SearchTree> tree = nullptr;
        if (baseTree == "avl") tree = std::make_unique<AVLTree>();
        else if (baseTree == "rb") tree = std::make_unique<RedBlackTree>();
        else fail("Unsupported base tree for search: " + baseTree);

        // Map keywords to integer IDs
        std::unordered_map<std::string, int> kwToId;
        std::vector<std::string> idToKw; // index 0 unused, IDs start at 1
        idToKw.push_back(""); // placeholder
        int nextId = 1;

        auto getId = [&](const std::string& kw) -> int {
            auto it = kwToId.find(kw);
            if (it != kwToId.end()) return it->second;
            int id = nextId++;
            kwToId[kw] = id;
            idToKw.push_back(kw);
            return id;
        };

        std::vector<std::string> logs;
        auto startTime = std::chrono::high_resolution_clock::now();

        for (const auto& action_json : input_json["actions"]) {
            std::string action_str = action_json.get<std::string>();
            size_t colon_pos = action_str.find(':');
            if (colon_pos == std::string::npos) fail("Invalid action: " + action_str);
            std::string op = action_str.substr(0, colon_pos);
            std::string kw = action_str.substr(colon_pos + 1);
            int id = getId(kw);

            if (op == "insert") {
                tree->insert(id);
                logs.push_back("Insert \"" + kw + "\"");
            } else if (op == "delete") {
                tree->remove(id);
                logs.push_back("Delete \"" + kw + "\"");
            } else if (op == "search") {
                bool found = tree->search(id);
                logs.push_back("Search \"" + kw + "\"" + (found ? " (Found)" : " (Not Found)"));
            } else {
                fail("Unknown operation: " + op);
            }
        }

        auto endTime = std::chrono::high_resolution_clock::now();
        auto durationMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

        tree->updateHeightAndMemory();
        auto metrics = tree->getMetrics();

        // Convert tree JSON and replace numeric keys with original keywords
        json treeJson = tree->toJson();
        for (auto& node : treeJson["nodes"]) {
            int numericKey = node["key"].get<int>();
            if (numericKey >= 1 && numericKey < (int)idToKw.size()) {
                node["key"] = idToKw[numericKey];
            }
        }

        json response;
        response["status"] = "success";
        response["tree"] = treeJson;
        json j_metrics;
        j_metrics["time_ms"] = durationMs;
        j_metrics["comparisons"] = metrics.comparisons;
        j_metrics["rotations"] = metrics.singleRotations + metrics.doubleRotations * 2;
        j_metrics["memoryBytes"] = metrics.memoryBytes;
        j_metrics["nodes"] = static_cast<long long>(tree->getNodeCount());
        j_metrics["height"] = metrics.maxHeight;
        response["metrics"] = j_metrics;
        response["logs"] = logs;

        std::cout << response.dump() << std::endl;
        return 0;
    } else if (type != "avl" && type != "rb" && type != "btree" && type != "bplus") {
        fail("Unknown tree/simulation type: " + type);
    }

    std::vector<std::string> logs;
    auto startTime = std::chrono::high_resolution_clock::now();

    if (input_json.contains("actions") && input_json["actions"].is_array()) {
        for (const auto& action_json : input_json["actions"]) {
            std::string action_str = action_json.get<std::string>();
            size_t colon_pos = action_str.find(':');
            if (colon_pos != std::string::npos) {
                std::string op = action_str.substr(0, colon_pos);
                int val = std::stoi(action_str.substr(colon_pos + 1));

                if (op == "insert") {
                    tree->insert(val);
                    logs.push_back("Insert " + std::to_string(val));
                } else if (op == "delete") {
                    tree->remove(val);
                    logs.push_back("Delete " + std::to_string(val));
                } else if (op == "search") {
                    bool found = tree->search(val);
                    logs.push_back("Search " + std::to_string(val) + (found ? " (Found)" : " (Not Found)"));
                } else {
                    fail("Unknown operation: " + op);
                }
            } else {
                 fail("Invalid action format: " + action_str);
            }
        }
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    auto durationMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

    tree->updateHeightAndMemory();
    auto metrics = tree->getMetrics();

    json response;
    response["status"] = "success";
    response["tree"] = tree->toJson();

    json j_metrics;
    j_metrics["time_ms"] = durationMs;
    j_metrics["comparisons"] = metrics.comparisons;
    j_metrics["rotations"] = metrics.singleRotations + metrics.doubleRotations * 2;
    j_metrics["memoryBytes"] = metrics.memoryBytes;
    j_metrics["nodes"] = static_cast<long long>(tree->getNodeCount());
    j_metrics["height"] = metrics.maxHeight;

    response["metrics"] = j_metrics;
    response["logs"] = logs;

    std::cout << response.dump() << std::endl;

    return 0;
}
