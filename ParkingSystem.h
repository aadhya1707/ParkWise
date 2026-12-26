#ifndef PARKING_SYSTEM_H
#define PARKING_SYSTEM_H

#include "Algorithms.h"
#include "FileManager.h"
#include <queue>
#include <string>
#include <vector>

struct ParkingRequest {
    std::string vehicleNumber;
    int priority;
    std::string type;
    bool operator<(const ParkingRequest& other) const { return priority < other.priority; }
};

class ParkingSystem {
private:
    std::vector<ParkingSlot> slots;
    std::priority_queue<ParkingRequest> requests;
    FileManager files;
    std::vector<ReservationRecord> reservations;
    static const int RATE = 20;

    void saveAllSlots();
    void loadState();
    bool vehicleAlreadyParked(const std::string& vehicle) const;
    int parkedVehicleIndex(const std::string& vehicle) const;
    void printRouteForSlot(const ParkingSlot& slot) const;
    bool readHour(const std::string& prompt, int& hour) const;
public:
    bool initialize();
    void run();
    void displaySlots() const;
    void parkVehicle();
    void vehicleExit();
    void reserveSlot();
    void cancelReservation();
    void searchSlot() const;
    void sortedSlots() const;
    void addPriorityRequest();
    void processPriorityRequest();
    void showRoute();
    void statistics();
    void history();
    void algorithms() const;
};

#endif
