#include "FileManager.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif
using namespace std;
FileManager::FileManager(const string& dir):dataDir(dir){}
bool FileManager::initialize(){
#ifdef _WIN32
    _mkdir(dataDir.c_str());
#else
    mkdir(dataDir.c_str(),0755);
#endif
    ofstream(dataDir+"/history.txt",ios::app).close();
    ofstream(dataDir+"/reservations.txt",ios::app).close();
    return true;
}
bool FileManager::saveSlots(const vector<ParkingSlot>& slots) const {
    ofstream f(dataDir+"/slots.txt");
    if(!f) return false;
    for(const auto& s:slots)
      f << s.slotNumber << '|' << s.occupied << '|' << s.reserved << '|' << s.vehicleNumber << '|' << s.vehicleType << '|' << s.entryTime << '\n';
    return true;
}
bool FileManager::loadSlots(vector<ParkingSlot>& slots) const {
    ifstream f(dataDir+"/slots.txt");
    if(!f) return false;
    string line;
    while(getline(f,line)){
        stringstream ss(line); string x; vector<string> p;
        while(getline(ss,x,'|')) p.push_back(x);

        // Backward compatible:
        // old = slot|occupied|reserved|vehicle|entryTime
        // new = slot|occupied|reserved|vehicle|vehicleType|entryTime
        if(p.size()!=5 && p.size()!=6) continue;

        int n=atoi(p[0].c_str());
        if(n<1 || n>(int)slots.size()) continue;

        auto& s=slots[n-1];
        s.occupied=atoi(p[1].c_str())!=0;
        s.reserved=atoi(p[2].c_str())!=0;
        s.vehicleNumber=p[3];

        if(p.size()==6){
            s.vehicleType=atoi(p[4].c_str());
            s.entryTime=atoi(p[5].c_str());
        } else {
            s.vehicleType=0; // old saves default to Car
            s.entryTime=atoi(p[4].c_str());
        }
    }
    return true;
}
vector<ReservationRecord> FileManager::loadReservations() const { vector<ReservationRecord> r; ifstream f(dataDir+"/reservations.txt"); string line; while(getline(f,line)){ size_t p=line.find('|'); if(p!=string::npos) r.push_back({line.substr(0,p),atoi(line.substr(p+1).c_str())}); } return r; }
bool FileManager::saveReservations(const vector<ReservationRecord>& r) const { ofstream f(dataDir+"/reservations.txt"); if(!f)return false; for(const auto&x:r)f<<x.vehicleNumber<<'|'<<x.slotNumber<<'\n'; return true; }
bool FileManager::addHistory(const HistoryRecord&r) const { ofstream f(dataDir+"/history.txt",ios::app); if(!f)return false; f<<r.vehicleNumber<<'|'<<r.slotNumber<<'|'<<r.entryTime<<'|'<<r.exitTime<<'|'<<r.fee<<'|'<<r.type<<'\n'; return true; }
vector<HistoryRecord> FileManager::getHistory() const { vector<HistoryRecord> out; ifstream f(dataDir+"/history.txt"); string line; while(getline(f,line)){ stringstream ss(line); string x; vector<string>p; while(getline(ss,x,'|'))p.push_back(x); if(p.size()==6)out.push_back({p[0],atoi(p[1].c_str()),atoi(p[2].c_str()),atoi(p[3].c_str()),atoi(p[4].c_str()),p[5]}); } return out; }
int FileManager::getTotalRevenue() const { int t=0; for(const auto&r:getHistory())t+=r.fee; return t; }

bool FileManager::resetData() const {
    ofstream slotsFile(dataDir+"/slots.txt",ios::trunc);
    ofstream reservationsFile(dataDir+"/reservations.txt",ios::trunc);
    ofstream historyFile(dataDir+"/history.txt",ios::trunc);
    return slotsFile.good() && reservationsFile.good() && historyFile.good();
}
