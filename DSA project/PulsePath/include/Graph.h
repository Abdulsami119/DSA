// Undirected weighted city map graph and Dijkstra ShortestPaths container.
#ifndef GRAPH_H
#define GRAPH_H

#include <string>
using namespace std;

#include "LinkedList.h"

struct Road {
    int to;
    int length;

    Road(int destination, int roadLength) : to(destination), length(roadLength) {}
};

struct MapNode {
    string name;
    int x;
    int y;

    MapNode() : name(""), x(0), y(0) {}
};

// The result of one Dijkstra run from a single source node.
// distance is -1 for unreachable nodes. previous is -1 when there is no previous node.
class ShortestPaths {
private:
    int nodeTotal;
    int source;
    int* distance;
    int* previous;

public:
    ShortestPaths();
    ~ShortestPaths();

    ShortestPaths(const ShortestPaths&) = delete;
    ShortestPaths& operator=(const ShortestPaths&) = delete;

    // Clears old results and marks every node unreachable
    void prepare(int newNodeCount, int newSource);
    void setEntry(int node, int newDistance, int previousNode);

    int getSource() const;
    int getDistance(int node) const;        // -1 if unreachable or invalid node
    bool isReachable(int node) const;

    // Fills path with the nodes from the source to the given node, in order.
    // Returns false (and leaves path empty) if the node is unreachable.
    bool getPath(int node, LinkedList<int>& path) const;
};

class Graph {
private:
    int nodeTotal;
    LinkedList<Road>* adjacency;
    MapNode* nodes;

    // Returns the road that goes from one node to another, or nullptr
    Road* findRoad(int from, int to) const;

public:
    Graph();
    ~Graph();

    // The graph owns arrays, so copying is not allowed
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    // Deletes the current map and creates the given number of empty nodes
    void reset(int newNodeCount);

    bool isValidNode(int node) const;
    bool setNodeInfo(int node, const string& name, int x, int y);

    // Adds a two-way road. Returns false for invalid input or a duplicate road.
    bool addRoad(int a, int b, int length);

    bool roadExists(int a, int b) const;
    int getRoadLength(int a, int b) const;   // -1 if there is no such road

    // Dijkstra from one source node, using a binary heap.
    void findShortestPaths(int source, ShortestPaths& result) const;

    int getNodeCount() const;
    int countRoads() const;                  // two-way roads

    // For walking over the map. The node number must be valid.
    const MapNode& getNodeInfo(int node) const;
    const LinkedList<Road>& getRoadsFrom(int node) const;
};

#endif