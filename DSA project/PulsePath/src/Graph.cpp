// ---------- Graph: city map nodes & undirected roads ----------

#include "Graph.h"
#include "Heap.h"

Graph::Graph() : nodeTotal(0), adjacency(nullptr), nodes(nullptr) {}

Graph::~Graph() {
    delete[] adjacency;
    delete[] nodes;
}

void Graph::reset(int newNodeCount) {
    delete[] adjacency;
    delete[] nodes;
    if (newNodeCount < 0) {
        newNodeCount = 0;
    }
    nodeTotal = newNodeCount;
    adjacency = new LinkedList<Road>[nodeTotal];
    nodes = new MapNode[nodeTotal];
}

bool Graph::isValidNode(int node) const {
    return node >= 0 && node < nodeTotal;
}

bool Graph::setNodeInfo(int node, const string& name, int x, int y) {
    if (!isValidNode(node)) {
        return false;
    }
    nodes[node].name = name;
    nodes[node].x = x;
    nodes[node].y = y;
    return true;
}

Road* Graph::findRoad(int from, int to) const {
    if (!isValidNode(from) || !isValidNode(to)) {
        return nullptr;
    }
    for (ListNode<Road>* current = adjacency[from].getHead();
         current != nullptr; current = current->next) {
        if (current->data.to == to) {
            return &current->data;
        }
    }
    return nullptr;
}

bool Graph::addRoad(int a, int b, int length) {
    if (!isValidNode(a) || !isValidNode(b)) {
        return false;
    }
    if (a == b || length <= 0) {
        return false;
    }
    if (findRoad(a, b) != nullptr) {
        return false;
    }
    adjacency[a].insertAtHead(Road(b, length));
    adjacency[b].insertAtHead(Road(a, length));
    return true;
}

bool Graph::roadExists(int a, int b) const {
    return findRoad(a, b) != nullptr;
}

int Graph::getRoadLength(int a, int b) const {
    Road* road = findRoad(a, b);
    if (road == nullptr) {
        return -1;
    }
    return road->length;
}

int Graph::getNodeCount() const {
    return nodeTotal;
}

int Graph::countRoads() const {
    int directedTotal = 0;
    for (int i = 0; i < nodeTotal; i++) {
        directedTotal += adjacency[i].size();
    }
    return directedTotal / 2;
}

const MapNode& Graph::getNodeInfo(int node) const {
    return nodes[node];
}

const LinkedList<Road>& Graph::getRoadsFrom(int node) const {
    return adjacency[node];
}
// ---------- ShortestPaths: stores Dijkstra distance & parent arrays ----------

ShortestPaths::ShortestPaths() : nodeTotal(0), source(-1), distance(nullptr), previous(nullptr) {}

ShortestPaths::~ShortestPaths() {
    delete[] distance;
    delete[] previous;
}

void ShortestPaths::prepare(int newNodeCount, int newSource) {
    delete[] distance;
    delete[] previous;
    if (newNodeCount < 0) {
        newNodeCount = 0;
    }
    nodeTotal = newNodeCount;
    source = newSource;
    distance = new int[nodeTotal];
    previous = new int[nodeTotal];
    for (int i = 0; i < nodeTotal; i++) {
        distance[i] = -1;
        previous[i] = -1;
    }
}

void ShortestPaths::setEntry(int node, int newDistance, int previousNode) {
    if (node >= 0 && node < nodeTotal) {
        distance[node] = newDistance;
        previous[node] = previousNode;
    }
}

int ShortestPaths::getSource() const {
    return source;
}

int ShortestPaths::getDistance(int node) const {
    if (node < 0 || node >= nodeTotal) {
        return -1;
    }
    return distance[node];
}

bool ShortestPaths::isReachable(int node) const {
    return getDistance(node) >= 0;
}

bool ShortestPaths::getPath(int node, LinkedList<int>& path) const {
    path.clear();
    if (!isReachable(node)) {
        return false;
    }
    // Walk back from the target to the source. Inserting at the head
    // puts the nodes in source-to-target order.
    int current = node;
    while (current != -1) {
        path.insertAtHead(current);
        current = previous[current];
    }
    return true;
}

// ---------- Dijkstra: min-heap shortest-path search from one source node ----------

struct DijkstraEntry {
    int node;
    int distance;

    DijkstraEntry() : node(0), distance(0) {}
    DijkstraEntry(int n, int d) : node(n), distance(d) {}

    // Smaller distance first. Equal distances: smaller node number first.
    bool hasHigherPriority(const DijkstraEntry& other) const {
        if (distance != other.distance) {
            return distance < other.distance;
        }
        return node < other.node;
    }
};

void Graph::findShortestPaths(int source, ShortestPaths& result) const {
    result.prepare(nodeTotal, source);
    if (!isValidNode(source)) {
        return;
    }

    Heap<DijkstraEntry> heap;
    result.setEntry(source, 0, -1);
    heap.insert(DijkstraEntry(source, 0));

    DijkstraEntry top;
    while (heap.removeTop(top)) {
        // An older, longer entry for a node that was already improved: skip it
        if (top.distance > result.getDistance(top.node)) {
            continue;
        }
        for (ListNode<Road>* current = adjacency[top.node].getHead();
             current != nullptr; current = current->next) {
            const Road& road = current->data;
            int newDistance = top.distance + road.length;
            int oldDistance = result.getDistance(road.to);
            if (oldDistance == -1 || newDistance < oldDistance) {
                result.setEntry(road.to, newDistance, top.node);
                heap.insert(DijkstraEntry(road.to, newDistance));
            }
        }
    }
}