#ifndef PARKWISE_GUI_H
#define PARKWISE_GUI_H
#include "Algorithms.h"
#include "FileManager.h"
#include <queue>
#include <string>
#include <vector>

struct PriorityVehicle {
    std::string vehicle;
    int priority;
    bool operator<(const PriorityVehicle& o) const { return priority < o.priority; }
};

class ParkWiseGUI {
public:
    ParkWiseGUI();
    void initialize();
    void draw();
private:
    enum Page { DASHBOARD, PARKING, RESERVE, ALGORITHMS, HISTORY };
    Page page;
    FileManager files;
    std::vector<ParkingSlot> slots;
    std::vector<ReservationRecord> reservations;
    std::priority_queue<PriorityVehicle> priorityQueue;

    int selectedSlot;
    int routeCost;
    std::vector<int> route;
    float animation;

    bool allocationAnimating;
    int scanSlot;
    int pendingSlot;
    float scanTimer;
    std::string pendingVehicle;
    int pendingEntryHour;
    int pendingVehicleType;
    int pendingPriority;

    bool exitAnimating;
    int exitSlot;
    float exitAnimation;
    int pendingExitHour;
    int pendingExitFee;
    std::string pendingExitVehicle;

    float dijkstraViz;
    std::vector<std::string> activity;

    std::string notice;
    bool noticeSuccess;
    char vehicleInput[32];
    char reserveVehicle[32];
    int reserveSlotNo;
    int entryHour;
    int exitHour;
    int priorityLevel;
    int vehicleType;
    int algoTab;
    bool resetPopupRequested;

    void save();
    void addActivity(const std::string& text);
    const char* vehicleTypeName(int type) const;
    const char* priorityName(int priority) const;
    void drawSidebar();
    void drawTopBar();
    void drawDashboard();
    void drawParking();
    void drawReserve();
    void drawAlgorithms();
    void drawHistory();
    void drawParkingMap(float width, float height, bool compact=false);
    void drawStats();
    void drawNotice();
    void drawActivityTimeline();
    void drawDijkstraGraph();
    void drawResetPopup();
    void resetSystem();

    void allocateVehicle(const std::string& vehicle, int hour, bool fromPriority=false);
    void beginAllocation(const std::string& vehicle, int hour, int type, int priority);
    void updateAllocationAnimation();
    void commitAllocation();

    void exitVehicle(const std::string& vehicle, int hour);
    void finishExitAnimation();

    void reserveVehicleSlot(const std::string& vehicle, int slotNo);
    void cancelReservation(int slotNo);
    int findParked(const std::string& vehicle) const;
    int reservationFor(const std::string& vehicle) const;
    std::string reservedFor(int slotNo) const;
    void selectRouteFor(int slotIndex);
};
#endif
