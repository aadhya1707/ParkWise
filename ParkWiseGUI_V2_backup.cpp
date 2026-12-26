#include "ParkWiseGUI.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

static ImVec4 C_BG(0.018f,0.026f,0.060f,1.0f);
static ImVec4 C_PANEL(0.035f,0.050f,0.105f,0.96f);
static ImVec4 C_PANEL2(0.050f,0.065f,0.135f,0.98f);
static ImVec4 C_PURPLE(0.55f,0.22f,1.00f,1.0f);
static ImVec4 C_CYAN(0.05f,0.92f,0.88f,1.0f);
static ImVec4 C_GREEN(0.18f,0.95f,0.48f,1.0f);
static ImVec4 C_RED(1.00f,0.27f,0.42f,1.0f);
static ImVec4 C_GOLD(1.00f,0.68f,0.22f,1.0f);
static ImVec4 C_MUTED(0.55f,0.62f,0.78f,1.0f);

static ImU32 U32(const ImVec4& c){ return ImGui::ColorConvertFloat4ToU32(c); }
static void Title(const char* t, const char* s){ ImGui::SetWindowFontScale(1.45f); ImGui::TextUnformatted(t); ImGui::SetWindowFontScale(1.0f); ImGui::TextColored(C_MUTED,"%s",s); }
static bool NeonButton(const char* label, const ImVec2& size, bool active=false){
    ImGui::PushStyleColor(ImGuiCol_Button, active ? ImVec4(0.40f,0.14f,0.78f,1) : ImVec4(0.06f,0.08f,0.16f,1));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.42f,0.18f,0.82f,1));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, C_PURPLE);
    bool r=ImGui::Button(label,size); ImGui::PopStyleColor(3); return r;
}

ParkWiseGUI::ParkWiseGUI():page(DASHBOARD),files("data"),selectedSlot(-1),routeCost(0),animation(0),noticeSuccess(true),reserveSlotNo(1),entryHour(10),exitHour(11),priorityLevel(1),algoTab(0){ vehicleInput[0]=0; reserveVehicle[0]=0; }

void ParkWiseGUI::initialize(){
    slots={{1,false,false,"",5,0,1},{2,false,false,"",8,0,1},{3,false,false,"",12,0,2},{4,false,false,"",15,0,2},{5,false,false,"",18,0,3},{6,false,false,"",22,0,3},{7,false,false,"",25,0,4},{8,false,false,"",30,0,4},{9,false,false,"",35,0,5},{10,false,false,"",40,0,5},{11,false,false,"",45,0,6},{12,false,false,"",50,0,6}};
    files.initialize(); files.loadSlots(slots); reservations=files.loadReservations(); save();
}
void ParkWiseGUI::save(){ files.saveSlots(slots); files.saveReservations(reservations); }
int ParkWiseGUI::findParked(const std::string& v) const { for(int i=0;i<(int)slots.size();++i) if(slots[i].occupied&&slots[i].vehicleNumber==v)return i; return -1; }
int ParkWiseGUI::reservationFor(const std::string& v) const { for(auto&r:reservations) if(r.vehicleNumber==v)return r.slotNumber; return -1; }
std::string ParkWiseGUI::reservedFor(int n) const { for(auto&r:reservations)if(r.slotNumber==n)return r.vehicleNumber; return ""; }
void ParkWiseGUI::selectRouteFor(int idx){ selectedSlot=idx; route=dijkstraPath(0,slots[idx].graphNode,routeCost); animation=0.0f; }

void ParkWiseGUI::allocateVehicle(const std::string& v,int hour,bool){
    if(v.empty()){notice="Enter a vehicle number first.";noticeSuccess=false;return;} if(hour<0||hour>23){notice="Entry hour must be 0-23.";noticeSuccess=false;return;} if(findParked(v)!=-1){notice="Vehicle is already parked.";noticeSuccess=false;return;}
    int idx=-1, rs=reservationFor(v);
    if(rs!=-1){ idx=binarySearchSlot(slots,rs); if(idx<0||slots[idx].occupied){notice="Reserved slot is unavailable.";noticeSuccess=false;return;} slots[idx].reserved=false; reservations.erase(std::remove_if(reservations.begin(),reservations.end(),[rs](const ReservationRecord&r){return r.slotNumber==rs;}),reservations.end()); }
    else idx=greedyNearestSlot(slots);
    if(idx<0){notice="Parking is full.";noticeSuccess=false;return;}
    slots[idx].occupied=true; slots[idx].vehicleNumber=v; slots[idx].entryTime=hour; save(); selectRouteFor(idx);
    notice="Allocated P"+std::to_string(slots[idx].slotNumber)+" using Greedy + Dijkstra."; noticeSuccess=true;
}
void ParkWiseGUI::exitVehicle(const std::string& v,int hour){
    int idx=findParked(v); if(idx<0){notice="Vehicle not found in parking.";noticeSuccess=false;return;} if(hour<0||hour>23){notice="Exit hour must be 0-23.";noticeSuccess=false;return;}
    int hrs=hour-slots[idx].entryTime; if(hrs<0)hrs+=24; if(hrs==0)hrs=1; int fee=hrs*20;
    files.addHistory({v,slots[idx].slotNumber,slots[idx].entryTime,hour,fee,"Normal"}); slots[idx].occupied=false; slots[idx].vehicleNumber=""; slots[idx].entryTime=0; save(); selectedSlot=-1; route.clear(); notice="Vehicle exited. Fee: Rs. "+std::to_string(fee); noticeSuccess=true;
}
void ParkWiseGUI::reserveVehicleSlot(const std::string& v,int n){
    if(v.empty()){notice="Enter vehicle number.";noticeSuccess=false;return;} if(findParked(v)!=-1||reservationFor(v)!=-1){notice="Vehicle already parked or reserved.";noticeSuccess=false;return;} int idx=binarySearchSlot(slots,n); if(idx<0||slots[idx].occupied||slots[idx].reserved){notice="Selected slot is unavailable.";noticeSuccess=false;return;}
    reservations.push_back({v,n}); slots[idx].reserved=true; save(); notice="P"+std::to_string(n)+" reserved for "+v+".";noticeSuccess=true;
}
void ParkWiseGUI::cancelReservation(int n){ int idx=binarySearchSlot(slots,n); if(idx<0||!slots[idx].reserved){notice="No reservation on this slot.";noticeSuccess=false;return;} reservations.erase(std::remove_if(reservations.begin(),reservations.end(),[n](const ReservationRecord&r){return r.slotNumber==n;}),reservations.end()); slots[idx].reserved=false;save();notice="Reservation cancelled for P"+std::to_string(n)+".";noticeSuccess=true; }

void ParkWiseGUI::drawSidebar(){
    ImGui::BeginChild("sidebar",ImVec2(215,0),true); ImGui::Dummy(ImVec2(0,8)); ImGui::SetWindowFontScale(1.65f); ImGui::Text("PARKWISE"); ImGui::SetWindowFontScale(1); ImGui::TextColored(C_MUTED,"Smart Parking System"); ImGui::Dummy(ImVec2(0,28));
    struct N{const char*n;Page p;}; N nav[]={{"  Dashboard",DASHBOARD},{"  Parking",PARKING},{"  Reserve",RESERVE},{"  Algorithms",ALGORITHMS},{"  History",HISTORY}};
    for(auto&x:nav){ if(NeonButton(x.n,ImVec2(-1,46),page==x.p))page=x.p; ImGui::Dummy(ImVec2(0,5)); }
    ImGui::Dummy(ImVec2(0,25)); ImGui::Separator(); ImGui::Dummy(ImVec2(0,12)); ImGui::TextColored(C_MUTED,"DAA Engine"); ImGui::BulletText("Greedy allocation"); ImGui::BulletText("Dijkstra routing"); ImGui::BulletText("Merge Sort"); ImGui::BulletText("Binary Search"); ImGui::BulletText("Priority Queue"); ImGui::EndChild();
}
void ParkWiseGUI::drawTopBar(){ ImGui::BeginChild("top",ImVec2(0,58),true); ImGui::SetCursorPosY(16); ImGui::TextColored(C_MUTED,"Parking Command Center"); ImGui::SameLine(ImGui::GetWindowWidth()-175); ImGui::TextColored(C_GREEN,"●  SYSTEM ONLINE"); ImGui::EndChild(); }
void ParkWiseGUI::drawNotice(){ if(notice.empty())return; ImGui::PushStyleColor(ImGuiCol_ChildBg,noticeSuccess?ImVec4(.03f,.16f,.11f,1):ImVec4(.20f,.05f,.08f,1)); ImGui::BeginChild("notice",ImVec2(0,42),true); ImGui::SetCursorPosY(11); ImGui::TextColored(noticeSuccess?C_GREEN:C_RED,"%s",notice.c_str()); ImGui::EndChild(); ImGui::PopStyleColor(); }

static void StatCard(const char* label,const std::string& value,const ImVec4& accent){
    ImGui::PushStyleColor(ImGuiCol_ChildBg,C_PANEL2); ImGui::BeginChild(label,ImVec2(155,88),true); ImGui::TextColored(accent,"%s",label); ImGui::SetWindowFontScale(1.65f); ImGui::Text("%s",value.c_str()); ImGui::SetWindowFontScale(1); ImGui::EndChild(); ImGui::PopStyleColor();
}
void ParkWiseGUI::drawStats(){ int occ=0,res=0; for(auto&s:slots){occ+=s.occupied;res+=s.reserved;} int avail=(int)slots.size()-occ-res; StatCard("AVAILABLE",std::to_string(avail),C_CYAN);ImGui::SameLine();StatCard("OCCUPIED",std::to_string(occ),C_RED);ImGui::SameLine();StatCard("RESERVED",std::to_string(res),C_PURPLE);ImGui::SameLine();StatCard("REVENUE","Rs. "+std::to_string(files.getTotalRevenue()),C_GOLD); }

void ParkWiseGUI::drawParkingMap(float width,float height,bool compact){
    ImGui::BeginChild(compact?"mapCompact":"map",ImVec2(width,height),true); ImGui::TextColored(C_CYAN,"LIVE PARKING FLOOR"); ImGui::SameLine(); ImGui::TextColored(C_MUTED,"  •  SMART ALLOCATION + ROUTING"); ImGui::Separator();
    ImVec2 p=ImGui::GetCursorScreenPos(); float w=ImGui::GetContentRegionAvail().x, h=ImGui::GetContentRegionAvail().y; ImDrawList*d=ImGui::GetWindowDrawList();
    d->AddRectFilled(p,ImVec2(p.x+w,p.y+h),IM_COL32(12,20,42,255),12); float margin=24, slotW=(w-2*margin-5*12)/6.0f, slotH=std::min(82.0f,h*0.26f); float topY=p.y+25, botY=p.y+h-slotH-25;
    d->AddRectFilled(ImVec2(p.x+margin,p.y+h*.43f),ImVec2(p.x+w-margin,p.y+h*.60f),IM_COL32(24,32,52,255),8);
    for(int k=0;k<8;k++){float x=p.x+margin+25+k*(w-2*margin-50)/7;d->AddLine(ImVec2(x,p.y+h*.515f),ImVec2(x+18,p.y+h*.515f),IM_COL32(150,165,190,150),3);}
    d->AddText(ImVec2(p.x+margin,p.y+h*.455f),U32(C_CYAN),"ENTRANCE  >"); d->AddText(ImVec2(p.x+w-margin-55,p.y+h*.455f),U32(C_CYAN),"EXIT  >");
    std::vector<ImVec2> centers(12);
    for(int i=0;i<12;i++){int row=i/6,col=i%6;float x=p.x+margin+col*(slotW+12),y=row?botY:topY;ImVec4 c=slots[i].occupied?C_RED:(slots[i].reserved?C_PURPLE:C_CYAN);if(i==selectedSlot){ float pulse=.70f+.30f*(float)std::sin(ImGui::GetTime()*5.0); c=ImVec4(.70f,.30f,1,pulse); } ImVec2 a(x,y),b(x+slotW,y+slotH);centers[i]=ImVec2((a.x+b.x)/2,(a.y+b.y)/2); d->AddRectFilled(a,b,IM_COL32(16,30,52,245),7);d->AddRect(a,b,U32(c),7.0f,ImDrawFlags_None,i==selectedSlot?4.0f:2.0f); char nm[8];std::snprintf(nm,8,"P%d",i+1); ImVec2 ts=ImGui::CalcTextSize(nm);d->AddText(ImVec2(centers[i].x-ts.x/2,b.y-24),IM_COL32_WHITE,nm); if(slots[i].occupied){d->AddCircleFilled(ImVec2(centers[i].x,centers[i].y-8),12,U32(C_RED));d->AddText(ImVec2(centers[i].x-8,centers[i].y-14),IM_COL32_WHITE,"CAR");} else if(slots[i].reserved){d->AddCircleFilled(ImVec2(centers[i].x,centers[i].y-8),10,U32(C_PURPLE));}}
    if(selectedSlot>=0){ animation=std::min(1.0f,animation+ImGui::GetIO().DeltaTime*.35f); ImVec2 start(p.x+margin+60,p.y+h*.515f), end=centers[selectedSlot]; ImVec2 mid1(start.x+(end.x-start.x)*.45f,start.y),mid2(mid1.x,end.y); ImVec2 pts[4]={start,mid1,mid2,end}; float seg[3],total=0;for(int i=0;i<3;i++){float dx=pts[i+1].x-pts[i].x,dy=pts[i+1].y-pts[i].y;seg[i]=std::sqrt(dx*dx+dy*dy);total+=seg[i];} float remain=animation*total;ImVec2 car=start;for(int i=0;i<3;i++){float take=std::min(remain,seg[i]);float t=seg[i]?take/seg[i]:0;ImVec2 q(pts[i].x+(pts[i+1].x-pts[i].x)*t,pts[i].y+(pts[i+1].y-pts[i].y)*t);d->AddLine(pts[i],q,U32(ImVec4(.55f,.22f,1,.18f)),12); d->AddLine(pts[i],q,U32(C_PURPLE),5);car=q;remain-=take;if(remain<=0)break;} d->AddCircleFilled(car,14,U32(ImVec4(.03f,.92f,.92f,.16f))); d->AddCircleFilled(car,9,U32(C_CYAN)); d->AddRectFilled(ImVec2(car.x-13,car.y-5),ImVec2(car.x+13,car.y+5),U32(C_CYAN),4); d->AddCircleFilled(ImVec2(car.x-8,car.y+6),3,IM_COL32(10,12,20,255)); d->AddCircleFilled(ImVec2(car.x+8,car.y+6),3,IM_COL32(10,12,20,255)); }
    ImGui::Dummy(ImVec2(w,h)); ImGui::EndChild();
}

void ParkWiseGUI::drawDashboard(){ Title("Dashboard","Real-time parking status, allocation & system insights"); ImGui::Dummy(ImVec2(0,10));drawStats();ImGui::Dummy(ImVec2(0,10));float avail=ImGui::GetContentRegionAvail().x;drawParkingMap(avail-315,455);ImGui::SameLine();ImGui::BeginChild("quick",ImVec2(300,455),true);ImGui::TextColored(C_PURPLE,"LIVE ALLOCATION"); ImGui::TextColored(C_MUTED,"Greedy selection + Dijkstra routing"); ImGui::Separator();ImGui::TextColored(C_MUTED,"Vehicle number"); ImGui::InputTextWithHint("##veh","e.g. UK07AB1234",vehicleInput,sizeof(vehicleInput));ImGui::SliderInt("Entry hour",&entryHour,0,23);if(NeonButton("FIND & ALLOCATE",ImVec2(-1,46),true))allocateVehicle(vehicleInput,entryHour);ImGui::Dummy(ImVec2(0,10));if(NeonButton("VEHICLE EXIT",ImVec2(-1,40)))exitVehicle(vehicleInput,exitHour);ImGui::SliderInt("Exit hour",&exitHour,0,23);ImGui::Dummy(ImVec2(0,18));ImGui::Separator();ImGui::TextColored(C_CYAN,"WHY THIS SLOT?"); ImGui::TextColored(C_MUTED,"Algorithm decision explained live");if(selectedSlot>=0){auto&s=slots[selectedSlot];ImGui::SetWindowFontScale(1.45f); ImGui::TextColored(C_PURPLE,"P%d",s.slotNumber); ImGui::SetWindowFontScale(1.0f);ImGui::Text("Distance: %d m",s.distanceFromEntrance);ImGui::Text("Allocation: Greedy O(n)");ImGui::Text("Route cost: %d",routeCost);ImGui::Text("Routing: Dijkstra O(V^2)");}else ImGui::TextColored(C_MUTED,"Allocate a vehicle to see\nalgorithm reasoning.");ImGui::EndChild(); }

void ParkWiseGUI::drawParking(){ Title("Parking","Allocate, exit and inspect the live parking floor");ImGui::Dummy(ImVec2(0,10));drawParkingMap(ImGui::GetContentRegionAvail().x,420);ImGui::Dummy(ImVec2(0,10));ImGui::BeginChild("parkcontrols",ImVec2(0,155),true);ImGui::InputTextWithHint("##pv","Vehicle number",vehicleInput,sizeof(vehicleInput));ImGui::SameLine();ImGui::SetNextItemWidth(180);ImGui::SliderInt("Entry",&entryHour,0,23);ImGui::SameLine();if(NeonButton("ALLOCATE",ImVec2(150,35),true))allocateVehicle(vehicleInput,entryHour);ImGui::InputTextWithHint("##exitv","Vehicle number for exit",vehicleInput,sizeof(vehicleInput));ImGui::SameLine();ImGui::SetNextItemWidth(180);ImGui::SliderInt("Exit",&exitHour,0,23);ImGui::SameLine();if(NeonButton("PROCESS EXIT",ImVec2(150,35)))exitVehicle(vehicleInput,exitHour);ImGui::EndChild(); }

void ParkWiseGUI::drawReserve(){ Title("Reservations","Reserve a specific parking slot for a vehicle");ImGui::Dummy(ImVec2(0,15));ImGui::BeginChild("reserveform",ImVec2(360,250),true);ImGui::TextColored(C_PURPLE,"NEW RESERVATION");ImGui::InputTextWithHint("##rv","Vehicle number",reserveVehicle,sizeof(reserveVehicle));ImGui::SliderInt("Slot",&reserveSlotNo,1,12);if(NeonButton("RESERVE SLOT",ImVec2(-1,44),true))reserveVehicleSlot(reserveVehicle,reserveSlotNo);if(NeonButton("CANCEL RESERVATION",ImVec2(-1,40)))cancelReservation(reserveSlotNo);ImGui::EndChild();ImGui::SameLine();ImGui::BeginChild("reslist",ImVec2(0,420),true);ImGui::TextColored(C_CYAN,"ACTIVE RESERVATIONS");if(reservations.empty())ImGui::TextColored(C_MUTED,"No active reservations.");for(auto&r:reservations){ImGui::Separator();ImGui::Text("P%d",r.slotNumber);ImGui::SameLine(90);ImGui::Text("%s",r.vehicleNumber.c_str());}ImGui::EndChild(); }

void ParkWiseGUI::drawAlgorithms(){ Title("Algorithms","Visual DAA components powering ParkWise");ImGui::Dummy(ImVec2(0,12));const char*tabs[]={"Greedy","Dijkstra","Merge Sort","Binary Search","Priority Queue"};for(int i=0;i<5;i++){if(i)ImGui::SameLine();if(NeonButton(tabs[i],ImVec2(125,38),algoTab==i))algoTab=i;}ImGui::Dummy(ImVec2(0,12));ImGui::BeginChild("algobody",ImVec2(0,470),true);
    if(algoTab==0){ImGui::TextColored(C_CYAN,"GREEDY - NEAREST AVAILABLE SLOT");ImGui::TextWrapped("ParkWise scans available slots and keeps the minimum entrance distance. It makes the locally optimal choice: the nearest free slot.");ImGui::Text("Time: O(n)   Extra space: O(1)");ImGui::Separator();std::vector<ParkingSlot>copy=slots;for(auto&s:copy)ImGui::Text("P%-2d  %2dm  %s",s.slotNumber,s.distanceFromEntrance,s.occupied?"Occupied":(s.reserved?"Reserved":"Candidate"));}
    else if(algoTab==1){ImGui::TextColored(C_PURPLE,"DIJKSTRA - SHORTEST ROUTE");ImGui::TextWrapped("After Greedy chooses a slot, Dijkstra finds the shortest route from Entrance to that slot's parking-zone node.");ImGui::Text("Matrix implementation: O(V^2)");ImGui::Dummy(ImVec2(0,10));if(selectedSlot>=0){ImGui::Text("Current destination: P%d | Route cost: %d",slots[selectedSlot].slotNumber,routeCost);ImGui::Text("Path: Entrance");for(size_t i=1;i<route.size();++i){ImGui::SameLine();ImGui::Text("-> J%d",route[i]);}}else ImGui::TextColored(C_MUTED,"Allocate a vehicle on Dashboard to generate a route.");}
    else if(algoTab==2){ImGui::TextColored(C_CYAN,"MERGE SORT - DISTANCE ORDERING");ImGui::Text("Time: O(n log n)   Space: O(n)");std::vector<ParkingSlot>c=slots;mergeSortSlots(c,0,(int)c.size()-1);ImGui::Separator();for(auto&s:c)ImGui::Text("P%-2d  %d m",s.slotNumber,s.distanceFromEntrance);}
    else if(algoTab==3){ImGui::TextColored(C_CYAN,"BINARY SEARCH - SLOT LOOKUP");ImGui::Text("Slots are maintained by slot number. Search complexity: O(log n).");ImGui::Separator();ImGui::Text("Example: search P7 -> index %d",binarySearchSlot(slots,7));}
    else {ImGui::TextColored(C_GOLD,"PRIORITY QUEUE / HEAP");ImGui::TextWrapped("Emergency (3), VIP (2), and Normal (1) requests are ordered by priority. Push/pop: O(log n), top: O(1).");static char qv[32]="";ImGui::InputTextWithHint("##qv","Vehicle number",qv,sizeof(qv));ImGui::SliderInt("Priority",&priorityLevel,1,3);if(NeonButton("ADD REQUEST",ImVec2(170,40),true)&&std::strlen(qv)){priorityQueue.push({qv,priorityLevel});qv[0]=0;}ImGui::SameLine();if(NeonButton("PROCESS TOP",ImVec2(170,40))&&!priorityQueue.empty()){auto q=priorityQueue.top();priorityQueue.pop();allocateVehicle(q.vehicle,entryHour,true);}ImGui::Text("Queued requests: %d",(int)priorityQueue.size());}
    ImGui::EndChild(); }

void ParkWiseGUI::drawHistory(){ Title("Parking History & Statistics","Persistent completed parking records");ImGui::Dummy(ImVec2(0,10));auto h=files.getHistory();int total=files.getTotalRevenue();double avg=0;for(auto&r:h){int d=r.exitTime-r.entryTime;if(d<0)d+=24;if(d==0)d=1;avg+=d;}if(!h.empty())avg/=h.size();StatCard("COMPLETED",std::to_string(h.size()),C_CYAN);ImGui::SameLine();StatCard("REVENUE","Rs. "+std::to_string(total),C_GOLD);ImGui::SameLine();char av[32];std::snprintf(av,32,"%.1f h",avg);StatCard("AVG DURATION",av,C_PURPLE);ImGui::Dummy(ImVec2(0,12));ImGui::BeginChild("histtable",ImVec2(0,420),true);if(ImGui::BeginTable("history",6,ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_Resizable)){const char*heads[]={"Vehicle","Slot","Entry","Exit","Fee","Type"};for(auto*x:heads)ImGui::TableSetupColumn(x);ImGui::TableHeadersRow();for(auto&r:h){ImGui::TableNextRow();ImGui::TableNextColumn();ImGui::Text("%s",r.vehicleNumber.c_str());ImGui::TableNextColumn();ImGui::Text("P%d",r.slotNumber);ImGui::TableNextColumn();ImGui::Text("%02d:00",r.entryTime);ImGui::TableNextColumn();ImGui::Text("%02d:00",r.exitTime);ImGui::TableNextColumn();ImGui::Text("Rs. %d",r.fee);ImGui::TableNextColumn();ImGui::Text("%s",r.type.c_str());}ImGui::EndTable();}ImGui::EndChild(); }

void ParkWiseGUI::draw(){
    ImGuiIO&io=ImGui::GetIO();ImGui::SetNextWindowPos(ImVec2(0,0));ImGui::SetNextWindowSize(io.DisplaySize);ImGui::PushStyleColor(ImGuiCol_WindowBg,C_BG);ImGui::Begin("ParkWiseRoot",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoCollapse);drawSidebar();ImGui::SameLine();ImGui::BeginGroup();drawTopBar();ImGui::Dummy(ImVec2(0,8));drawNotice();ImGui::BeginChild("content",ImVec2(0,0),false);if(page==DASHBOARD)drawDashboard();else if(page==PARKING)drawParking();else if(page==RESERVE)drawReserve();else if(page==ALGORITHMS)drawAlgorithms();else drawHistory();ImGui::EndChild();ImGui::EndGroup();ImGui::End();ImGui::PopStyleColor();
}
