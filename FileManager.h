#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H
#include "Algorithms.h"
#include <string>
#include <vector>
struct HistoryRecord { std::string vehicleNumber; int slotNumber; int entryTime; int exitTime; int fee; std::string type; };
struct ReservationRecord { std::string vehicleNumber; int slotNumber; };
class FileManager {
    std::string dataDir;
public:
    FileManager(const std::string& dir="data");
    bool initialize();
    bool saveSlots(const std::vector<ParkingSlot>& slots) const;
    bool loadSlots(std::vector<ParkingSlot>& slots) const;
    std::vector<ReservationRecord> loadReservations() const;
    bool saveReservations(const std::vector<ReservationRecord>& records) const;
    bool addHistory(const HistoryRecord& record) const;
    std::vector<HistoryRecord> getHistory() const;
    int getTotalRevenue() const;
    bool resetData() const;
};
#endif
