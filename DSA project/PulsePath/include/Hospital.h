// Hospital entity: tracks facility ID, map node, and total/available beds.
#ifndef HOSPITAL_H
#define HOSPITAL_H

struct Hospital {
    int id;
    int location;        // map node
    int totalBeds;       // fixed capacity
    int availableBeds;

    Hospital() : id(0), location(0), totalBeds(0), availableBeds(0) {}
    Hospital(int hospitalId, int node, int total, int available)
        : id(hospitalId), location(node), totalBeds(total), availableBeds(available) {}

    bool hasFreeBed() const {
        return availableBeds > 0;
    }
};

#endif