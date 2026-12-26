#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <vector>
#include <string>

struct ParkingSlot {
    int slotNumber;
    bool occupied;
    bool reserved;
    std::string vehicleNumber;
    int vehicleType; // 0=Car, 1=SUV, 2=Bike, 3=EV
    int distanceFromEntrance;
    int entryTime;
    int graphNode;
};
int greedyNearestSlot(const std::vector<ParkingSlot>& slots);
void mergeSortSlots(std::vector<ParkingSlot>& slots, int left, int right);
int binarySearchSlot(const std::vector<ParkingSlot>& slots, int slotNumber);
std::vector<int> dijkstraPath(int source, int destination, int& totalDistance);

#endif
