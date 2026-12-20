#include <iostream>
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

std::string neighborsToString(const Graph& graph, int node) {
    std::stringstream out;
    bool first = true;
    for (ListNode<Road>* current = graph.getRoadsFrom(node).getHead();
         current != nullptr; current = current->next) {
        if (!first) {
            out << " ";
        }
        out << current->data.to;
        first = false;
    }
    return out.str();
}

// Map used by both tests:  0-1 (4), 1-2 (3), 0-2 (10), 2-3 (5), node 4 has no roads
void testBuildingGraph(Graph& graph) {
    std::cout << "--- Building the graph ---" << std::endl;
    check(graph.getNodeCount() == 0 && !graph.isValidNode(0), "new graph has no nodes");

    graph.reset(5);
    check(graph.getNodeCount() == 5 && graph.countRoads() == 0, "reset creates 5 nodes, no roads");
    check(graph.isValidNode(0) && graph.isValidNode(4) && !graph.isValidNode(5)
          && !graph.isValidNode(-1), "valid node numbers are 0 to 4");

    check(graph.setNodeInfo(0, "Central", 100, 200) && graph.getNodeInfo(0).name == "Central"
          && graph.getNodeInfo(0).x == 100 && graph.getNodeInfo(0).y == 200,
          "setNodeInfo stores name and coordinates");
    check(!graph.setNodeInfo(7, "Nowhere", 0, 0), "setNodeInfo rejects an invalid node");

    check(graph.addRoad(0, 1, 4) && graph.roadExists(0, 1) && graph.roadExists(1, 0)
          && graph.getRoadLength(0, 1) == 4 && graph.getRoadLength(1, 0) == 4
          && graph.countRoads() == 1, "road 0-1 is stored in both directions");

    graph.addRoad(1, 2, 3);
    graph.addRoad(0, 2, 10);
    graph.addRoad(2, 3, 5);
    check(graph.countRoads() == 4, "four roads added");

    check(!graph.addRoad(0, 9, 5) && !graph.addRoad(-1, 2, 5), "roads with invalid nodes are rejected");
    check(!graph.addRoad(3, 4, 0) && !graph.addRoad(3, 4, -5), "zero and negative lengths are rejected");
    check(!graph.addRoad(3, 3, 5), "a road from a node to itself is rejected");
    check(!graph.addRoad(0, 1, 9) && !graph.addRoad(1, 0, 9) && graph.getRoadLength(0, 1) == 4,
          "duplicate road is rejected in either direction");
    check(graph.countRoads() == 4, "rejected roads did not change the map");
    check(graph.getRoadLength(0, 3) == -1, "getRoadLength gives -1 for a missing road");

    check(neighborsToString(graph, 2) == "3 0 1", "neighbors of node 2 are in head-insert order: 3 0 1");
    check(graph.getRoadsFrom(4).isEmpty(), "node 4 has no roads");

    graph.reset(3);
    check(graph.getNodeCount() == 3 && graph.countRoads() == 0 && !graph.roadExists(0, 1),
          "reset removes all old nodes and roads");
}

int main() {
    Graph graph;
    testBuildingGraph(graph);
    std::cout << std::endl;
    std::cout << "Passed: " << passed << ", Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
}