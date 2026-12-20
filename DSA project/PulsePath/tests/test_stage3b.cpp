#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include "Graph.h"

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        std::cout << "[PASS] " << name << std::endl;
        passed++;
    } else {
        std::cout << "[FAIL] " << name << std::endl;
        failed++;
    }
}

// Test-only loader: assumes the file is well formed
bool loadMapForTest(Graph& graph, const std::string& fileName) {
    std::ifstream file(fileName.c_str());
    if (!file) {
        return false;
    }
    int nodeCount = 0;
    if (!(file >> nodeCount)) {
        return false;
    }
    graph.reset(nodeCount);
    for (int i = 0; i < nodeCount; i++) {
        int id, x, y;
        std::string name;
        if (!(file >> id >> name >> x >> y)) {
            return false;
        }
        graph.setNodeInfo(id, name, x, y);
    }
    int roadCount = 0;
    if (!(file >> roadCount)) {
        return false;
    }
    for (int i = 0; i < roadCount; i++) {
        int a, b, length;
        if (!(file >> a >> b >> length)) {
            return false;
        }
        graph.addRoad(a, b, length);
    }
    return true;
}

std::string pathToString(const ShortestPaths& result, int node) {
    LinkedList<int> path;
    if (!result.getPath(node, path)) {
        return "";
    }
    std::stringstream out;
    for (ListNode<int>* current = path.getHead(); current != nullptr; current = current->next) {
        if (current != path.getHead()) {
            out << " ";
        }
        out << current->data;
    }
    return out.str();
}

// Adds up the road lengths along the path. Returns -1 if there is no path.
int pathLength(const Graph& graph, const ShortestPaths& result, int node) {
    LinkedList<int> path;
    if (!result.getPath(node, path)) {
        return -1;
    }
    int total = 0;
    for (ListNode<int>* current = path.getHead(); current->next != nullptr; current = current->next) {
        total += graph.getRoadLength(current->data, current->next->data);
    }
    return total;
}

int countReachable(const ShortestPaths& result, int nodeTotal) {
    int total = 0;
    for (int i = 0; i < nodeTotal; i++) {
        if (result.isReachable(i)) {
            total++;
        }
    }
    return total;
}

bool distancesMatch(const ShortestPaths& result, const int* expected, int nodeTotal) {
    for (int i = 0; i < nodeTotal; i++) {
        if (result.getDistance(i) != expected[i]) {
            return false;
        }
    }
    return true;
}

// Shortest distances from node 0, calculated by hand with every road open
const int expectedFromCentral[18] = {0, 6, 5, 11, 5, 4, 5, 4, 8, 11, 10, 16, 10, 10, 11, 10, 12, 19};

bool testLoadMap(Graph& graph) {
    std::cout << "--- Sample city map ---" << std::endl;
    bool loaded = loadMapForTest(graph, "data/city_map.txt");
    check(loaded, "data/city_map.txt loads");
    if (!loaded) {
        return false;
    }
    check(graph.getNodeCount() == 18 && graph.countRoads() == 31, "map has 18 nodes and 31 roads");
    check(graph.getNodeInfo(0).name == "Central_Square" && graph.getNodeInfo(0).x == 400
          && graph.getNodeInfo(0).y == 300, "node 0 is Central_Square at 400, 300");
    bool allNamed = true;
    for (int i = 0; i < graph.getNodeCount(); i++) {
        if (graph.getNodeInfo(i).name == "") {
            allNamed = false;
        }
    }
    check(allNamed, "every node has a name");
    return true;
}

void testDistances(Graph& graph, ShortestPaths& result) {
    std::cout << "--- Distances from node 0 ---" << std::endl;
    graph.findShortestPaths(0, result);
    check(distancesMatch(result, expectedFromCentral, 18), "all 18 distances match the hand-calculated list");
    check(result.getSource() == 0 && result.getDistance(0) == 0, "the source has distance 0");
    check(pathToString(result, 8) == "0 7 8", "path to node 8 is 0 7 8");
    check(pathToString(result, 17) == "0 6 9 17", "path to node 17 is 0 6 9 17");
    check(pathToString(result, 0) == "0", "path to the source is just the source");

    bool sumsMatch = true;
    for (int i = 0; i < 18; i++) {
        if (pathLength(graph, result, i) != result.getDistance(i)) {
            sumsMatch = false;
        }
    }
    check(sumsMatch, "for every node, road lengths along the path add up to the distance");

    check(graph.getRoadLength(0, 3) == 20 && result.getDistance(3) == 11 && pathToString(result, 3) == "0 2 3",
          "distance is road length, not hops: 0 to 3 is 11 via node 2, not 20 direct");
    check(result.getDistance(2) == 5 && result.getDistance(4) == 5 && result.getDistance(6) == 5,
          "nodes 2, 4 and 6 are all 5 away (equal-distance case)");

    graph.findShortestPaths(17, result);
    check(result.getDistance(0) == 19 && result.getDistance(9) == 8 && result.getDistance(17) == 0,
          "roads are two-way: from 17 the distance to 0 is also 19");
}

void testInvalidQueries(Graph& graph, ShortestPaths& result) {
    std::cout << "--- Invalid queries ---" << std::endl;
    LinkedList<int> path;
    path.insertAtHead(5);

    graph.findShortestPaths(99, result);
    int reachableFromInvalid = countReachable(result, 18);
    graph.findShortestPaths(-1, result);
    check(reachableFromInvalid == 0 && countReachable(result, 18) == 0, "an invalid source reaches nothing");

    graph.findShortestPaths(0, result);
    check(!result.getPath(99, path) && !result.isReachable(-1) && result.getDistance(99) == -1
          && path.isEmpty(), "invalid node numbers are never reachable");
}

int main() {
    Graph graph;
    ShortestPaths result;
    if (testLoadMap(graph)) {
        testDistances(graph, result);
        testInvalidQueries(graph, result);
    }
    std::cout << std::endl;
    std::cout << "Passed: " << passed << ", Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
}