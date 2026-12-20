// Ambulance entity: tracks unit ID, current map node, and availability.
#ifndef AMBULANCE_H
#define AMBULANCE_H

struct Ambulance {
    int id;
    int location;     // map node where the ambulance is now
    bool isFree;

    Ambulance() : id(0), location(0), isFree(true) {}
    Ambulance(int ambulanceId, int node) : id(ambulanceId), location(node), isFree(true) {}
};

#endif