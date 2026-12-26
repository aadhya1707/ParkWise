#include "ParkingSystem.h"
#include <iostream>

int main() {
    ParkingSystem parkWise;
    if (!parkWise.initialize()) {
        std::cerr << "ParkWise could not initialize persistent file storage.\n";
        return 1;
    }
    parkWise.run();
    return 0;
}
