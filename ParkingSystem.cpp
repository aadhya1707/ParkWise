#include "ParkingSystem.h"
#include <iostream>
#include <iomanip>
#include <limits>
#include <algorithm>

using namespace std;

bool ParkingSystem::initialize() {
    slots = {
        {1,false,false,"",5,0,1}, {2,false,false,"",8,0,1},
        {3,false,false,"",12,0,2}, {4,false,false,"",15,0,2},
        {5,false,false,"",18,0,3}, {6,false,false,"",22,0,3},
        {7,false,false,"",25,0,4}, {8,false,false,"",30,0,4},
        {9,false,false,"",35,0,5}, {10,false,false,"",40,0,5},
        {11,false,false,"",45,0,6}, {12,false,false,"",50,0,6}
    };
    files.initialize();
    loadState();
    saveAllSlots();
    return true;
}

void ParkingSystem::loadState() {
    files.loadSlots(slots);
    reservations = files.loadReservations();
}

void ParkingSystem::saveAllSlots() { files.saveSlots(slots); }

bool ParkingSystem::vehicleAlreadyParked(const string& v) const {
    return parkedVehicleIndex(v) != -1;
}

int ParkingSystem::parkedVehicleIndex(const string& v) const {
    for (int i = 0; i < static_cast<int>(slots.size()); ++i)
        if (slots[i].occupied && slots[i].vehicleNumber == v) return i;
    return -1;
}

bool ParkingSystem::readHour(const string& prompt, int& hour) const {
    cout << prompt;
    if (!(cin >> hour) || hour < 0 || hour > 23) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid hour. Enter a value from 0 to 23.\n";
        return false;
    }
    return true;
}

void ParkingSystem::printRouteForSlot(const ParkingSlot& slot) const {
    int distance = 0;
    vector<int> path = dijkstraPath(0, slot.graphNode, distance);
    cout << "Shortest route: ";
    for (size_t i = 0; i < path.size(); ++i) {
        cout << (path[i] == 0 ? "Entrance" : "J" + to_string(path[i]));
        if (i + 1 < path.size()) cout << " -> ";
    }
    cout << " -> P" << slot.slotNumber << "  (graph cost " << distance << ")\n";
}

void ParkingSystem::displaySlots() const {
    cout << "\nPARKWISE - LIVE PARKING STATUS\n";
    cout << left << setw(8) << "Slot" << setw(12) << "Distance" << setw(14) << "Status" << "Vehicle/Reservation\n";
    cout << "-----------------------------------------------------------\n";
    for (const auto& s : slots) {
        string status = s.occupied ? "Occupied" : (s.reserved ? "Reserved" : "Available");
        string who = s.occupied ? s.vehicleNumber : (s.reserved ? ([&](){ for (const auto& r: reservations) if(r.slotNumber==s.slotNumber) return r.vehicleNumber; return string(""); })() : "-");
        cout << left << setw(8) << ("P" + to_string(s.slotNumber)) << setw(12) << (to_string(s.distanceFromEntrance) + " m") << setw(14) << status << who << "\n";
    }
}

void ParkingSystem::parkVehicle() {
    string vehicle;
    int hour;
    cout << "Vehicle number: "; cin >> vehicle;
    if (vehicleAlreadyParked(vehicle)) { cout << "Vehicle is already parked.\n"; return; }
    if (!readHour("Entry hour (0-23): ", hour)) return;

    int reservedSlot = -1; for (const auto& r : reservations) if (r.vehicleNumber == vehicle) { reservedSlot = r.slotNumber; break; }
    int index = -1;
    if (reservedSlot != -1) {
        index = binarySearchSlot(slots, reservedSlot);
        if (index == -1 || slots[index].occupied) { cout << "Reserved slot is unavailable.\n"; return; }
        slots[index].reserved = false;
        reservations.erase(remove_if(reservations.begin(), reservations.end(), [reservedSlot](const ReservationRecord& r){return r.slotNumber==reservedSlot;}), reservations.end()); files.saveReservations(reservations);
        cout << "Reservation recognized.\n";
    } else {
        index = greedyNearestSlot(slots);
    }

    if (index == -1) { cout << "Parking is full.\n"; return; }
    slots[index].occupied = true;
    slots[index].vehicleNumber = vehicle;
    slots[index].entryTime = hour;
    saveAllSlots();

    cout << "Allocated P" << slots[index].slotNumber << " using Greedy nearest-slot allocation.\n";
    printRouteForSlot(slots[index]);
}

void ParkingSystem::vehicleExit() {
    string vehicle; int exitHour;
    cout << "Vehicle number: "; cin >> vehicle;
    int index = parkedVehicleIndex(vehicle);
    if (index == -1) { cout << "Vehicle not found.\n"; return; }
    if (!readHour("Exit hour (0-23): ", exitHour)) return;
    int hours = exitHour - slots[index].entryTime;
    if (hours < 0) hours += 24;
    if (hours == 0) hours = 1;
    int fee = hours * RATE;

    HistoryRecord r{vehicle, slots[index].slotNumber, slots[index].entryTime, exitHour, fee, "Normal"};
    files.addHistory(r);
    cout << "Receipt: P" << r.slotNumber << ", " << hours << " hour(s), Rs. " << fee << "\n";
    slots[index].occupied = false;
    slots[index].vehicleNumber.clear();
    slots[index].entryTime = 0;
    saveAllSlots();
}

void ParkingSystem::reserveSlot() {
    string vehicle; int number;
    cout << "Vehicle number: "; cin >> vehicle;
    if (vehicleAlreadyParked(vehicle) || ([&](){ for(const auto& r: reservations) if(r.vehicleNumber==vehicle) return true; return false; })()) { cout << "Vehicle already parked/reserved.\n"; return; }
    cout << "Slot number: P"; cin >> number;
    int index = binarySearchSlot(slots, number);
    if (index == -1) { cout << "Invalid slot.\n"; return; }
    if (slots[index].occupied || slots[index].reserved) { cout << "Slot unavailable.\n"; return; }
    reservations.push_back({vehicle, number});
    if (!files.saveReservations(reservations)) { reservations.pop_back(); cout << "Reservation could not be saved.\n"; return; }
    slots[index].reserved = true;
    saveAllSlots();
    cout << "P" << number << " reserved for " << vehicle << ".\n";
}

void ParkingSystem::cancelReservation() {
    int number; cout << "Slot number: P"; cin >> number;
    int index = binarySearchSlot(slots, number);
    if (index == -1 || !slots[index].reserved) { cout << "No reservation found.\n"; return; }
    reservations.erase(remove_if(reservations.begin(), reservations.end(), [number](const ReservationRecord& r){return r.slotNumber==number;}), reservations.end());
    files.saveReservations(reservations);
    slots[index].reserved = false;
    saveAllSlots();
    cout << "Reservation cancelled.\n";
}

void ParkingSystem::searchSlot() const {
    int number; cout << "Slot number: P"; cin >> number;
    int index = binarySearchSlot(slots, number);
    if (index == -1) { cout << "Slot not found.\n"; return; }
    cout << "P" << number << " found using Binary Search O(log n). Status: "
         << (slots[index].occupied ? "Occupied" : (slots[index].reserved ? "Reserved" : "Available")) << "\n";
}

void ParkingSystem::sortedSlots() const {
    vector<ParkingSlot> copy = slots;
    mergeSortSlots(copy, 0, static_cast<int>(copy.size()) - 1);
    cout << "\nSlots sorted by distance using Merge Sort O(n log n):\n";
    for (const auto& s : copy) cout << "P" << s.slotNumber << " - " << s.distanceFromEntrance << " m\n";
}

void ParkingSystem::addPriorityRequest() {
    ParkingRequest r;
    cout << "Vehicle number: "; cin >> r.vehicleNumber;
    cout << "Priority (1 Normal, 2 VIP, 3 Emergency): "; cin >> r.priority;
    if (r.priority < 1 || r.priority > 3) { cout << "Invalid priority.\n"; return; }
    r.type = r.priority == 3 ? "Emergency" : (r.priority == 2 ? "VIP" : "Normal");
    requests.push(r);
    cout << r.type << " request added to Heap/Priority Queue.\n";
}

void ParkingSystem::processPriorityRequest() {
    if (requests.empty()) { cout << "Priority queue is empty.\n"; return; }
    ParkingRequest r = requests.top(); requests.pop();
    if (vehicleAlreadyParked(r.vehicleNumber)) { cout << "Vehicle already parked.\n"; return; }
    int hour; if (!readHour("Entry hour (0-23): ", hour)) { requests.push(r); return; }
    int index = greedyNearestSlot(slots);
    if (index == -1) { cout << "Parking full. Request kept in queue.\n"; requests.push(r); return; }
    slots[index].occupied = true; slots[index].vehicleNumber = r.vehicleNumber; slots[index].entryTime = hour;
    saveAllSlots();
    cout << r.type << " vehicle allocated P" << slots[index].slotNumber << ".\n";
    printRouteForSlot(slots[index]);
}

void ParkingSystem::showRoute() {
    int number; cout << "Destination slot: P"; cin >> number;
    int index = binarySearchSlot(slots, number);
    if (index == -1) { cout << "Invalid slot.\n"; return; }
    printRouteForSlot(slots[index]);
    cout << "Algorithm: Dijkstra shortest path, matrix implementation O(V^2).\n";
}

void ParkingSystem::statistics() {
    int occupied = 0, reserved = 0;
    for (const auto& s : slots) { if (s.occupied) ++occupied; if (s.reserved) ++reserved; }
    int available = static_cast<int>(slots.size()) - occupied - reserved;
    vector<HistoryRecord> h = files.getHistory();
    double avg = 0.0;
    for (const auto& r : h) { int duration = r.exitTime - r.entryTime; if (duration < 0) duration += 24; if (duration == 0) duration = 1; avg += duration; }
    if (!h.empty()) avg /= h.size();
    cout << "\nTotal slots: " << slots.size() << "\nOccupied: " << occupied << "\nReserved: " << reserved
         << "\nAvailable: " << available << "\nVehicles completed: " << h.size()
         << "\nAverage parking duration: " << fixed << setprecision(1) << avg << " hour(s)"
         << "\nTotal revenue: Rs. " << files.getTotalRevenue() << "\n";
}

void ParkingSystem::history() {
    vector<HistoryRecord> h = files.getHistory();
    cout << "\nPARKING HISTORY\n-----------------------------------------------------------\n";
    if (h.empty()) { cout << "No completed parking records yet.\n"; return; }
    for (const auto& r : h) cout << r.vehicleNumber << " | P" << r.slotNumber << " | " << r.entryTime << ":00-" << r.exitTime << ":00 | Rs. " << r.fee << " | " << r.type << "\n";
}

void ParkingSystem::algorithms() const {
    cout << "\nDAA COMPONENTS\n"
         << "Greedy          : nearest available slot             O(n)\n"
         << "Merge Sort      : sort slots by distance             O(n log n)\n"
         << "Binary Search   : find slot in sorted slot numbers   O(log n)\n"
         << "Priority Queue  : VIP/Emergency request ordering     O(log n) push/pop\n"
         << "Dijkstra        : shortest route to allocated zone   O(V^2) here\n";
}

void ParkingSystem::run() {
    int choice = 0;
    do {
        cout << "\n================ PARKWISE ================\n"
             << "1. View slots\n2. Park vehicle\n3. Vehicle exit\n4. Reserve slot\n5. Cancel reservation\n"
             << "6. Search slot\n7. Sort slots by distance\n8. Add priority vehicle\n9. Process priority vehicle\n"
             << "10. Find shortest route\n11. Statistics\n12. Parking history\n13. DAA information\n14. Exit\nChoice: ";
        if (!(cin >> choice)) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); choice = 0; }
        switch (choice) {
            case 1: displaySlots(); break; case 2: parkVehicle(); break; case 3: vehicleExit(); break;
            case 4: reserveSlot(); break; case 5: cancelReservation(); break; case 6: searchSlot(); break;
            case 7: sortedSlots(); break; case 8: addPriorityRequest(); break; case 9: processPriorityRequest(); break;
            case 10: showRoute(); break; case 11: statistics(); break; case 12: history(); break;
            case 13: algorithms(); break; case 14: cout << "ParkWise closed. Data remains saved in the data folder.\n"; break;
            default: cout << "Invalid choice.\n";
        }
    } while (choice != 14);
}
